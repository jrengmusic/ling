# RFC — `.symbols` swap file parent directory is never created
Date: 29 Nov 2026
Status: Ready for COUNSELOR handoff
Author: MACHINIST
Targets: `ling/Source/Processor.cpp` (`addIndexJob`, `addJob`, `addJobs`, `IndexJob`), `ling/Source/LINGModel.cpp` (`getSwapFile`)

## Problem Statement

ARCHITECT works on the project `tit`. nvim often shows this error from the ling LSP client (quoted verbatim):

> ling: -32803: /Users/jreng/Documents/Poems/dev/tit/Source/Main.cpp: swap file not written: /Users/jreng/Documents/Poems/dev/tit/.cache/ling/f511b7292c3b0a4a/Source/Main.cpp_tempebb4a511.symbols: No such file or directory

ARCHITECT asked: "why my nvim often show this? wrong config? ling defects?"

Answer from the evidence below: this is a ling defect. It is not an nvim configuration defect.

The index job writes a `.symbols` swap file into a directory that no code path creates. The write fails with "No such file or directory". The error reaches the client as LSP error `-32803`.

## Research Summary

### R1 — nvim configuration is not the cause

- `~/.config/nvim/lua/lsp/servers.lua:35` builds the command `{ 'ling', 'project-info.md' }`.
- `servers.lua:37-41` appends `--<argument>` when the project has a built configuration.
- `servers.lua:43-45` starts the server with `cwd = root`.
- nvim sets no cache path, no swap path, and no ling option about directories.

### R2 — Where the message comes from

- `ling/Source/generated/Text.h:42`: `failSwapWrite` is the text `swap file not written`.
- `ling/Source/SymbolDocument.cpp:429-444`: `SymbolDocument::Builder::writeSwapFile` opens a `juce::FileOutputStream` on `swapFile`. When the open fails, it returns `failSwapWrite` + separator + `swapFile.getFullPathName()` + separator + the system error text.
- The path in the error ends with `_tempebb4a511.symbols`. That is the name of a `juce::TemporaryFile`. It is not the final swap file name.
- `ling/Source/Processor.cpp:1069-1070` (`IndexJob`): `temporary = std::make_unique<juce::TemporaryFile> (symbolSwapFile);` then `builder.writeSwapFile (temporary->getFile(), ...)`.
- A `juce::FileOutputStream` does not create parent directories. A missing parent directory gives "No such file or directory".

### R3 — How the `.symbols` path is built

`ling/Source/LINGModel.cpp:168-196` (`getSwapFile`):

- Line 189: `relativeName` is the file path relative to the root, with the extension added.
- Line 190: `swapDirectory` is the root's `Id::swap` property.
- Lines 192-193: for the extension `files::lingSwap`, the result is `swapDirectory/relativeName`.
- Line 195: for any other extension (the `.symbols` case), the result is `swapDirectory/<projectName>/relativeName`.
- `<projectName>` is `getProjectName (manifest, toolchainArgument)` (`LINGModel.cpp:38-48`). It is the Wyhash of the manifest path, a newline, and the toolchain argument, in hex.
- `ling/Source/Manifest.cpp:36`: for a project root, the swap folder is `<project>/.cache/ling` (`files::lingCache`, `generated/Generated.cpp:158`).

For `tit/Source/Main.cpp` the `.symbols` path is therefore `tit/.cache/ling/<projectName>/Source/Main.cpp_temp….symbols`. This matches the error text. `<projectName>` is `f511b7292c3b0a4a`.

### R4 — Which code creates directories

Search: `saw find "writeSwapFile|createDirectory|getParentDirectory" ling/Source -r`. The directory creations relevant to project swap files are:

- `Processor.cpp:718` (`Processor::addJobs`): `LINGModel::getCacheDirectory (manifest, toolchainArgument).createDirectory();`
  - `LINGModel.cpp:117-119`: this overload returns `getCacheDirectory().getChildFile (<projectName>)`.
  - `LINGModel.cpp:66-71`: `getCacheDirectory()` is `~/.cache/ling` on macOS.
  - So line 718 creates `~/.cache/ling/<projectName>`. It does not create `<project>/.cache/ling/<projectName>`.
- `Processor.cpp:1191` (`Processor::addJob`): `swapFile.getParentDirectory().createDirectory();`
  - `swapFile` here comes from `model.getSwapFile (path, files::lingSwap)` (line 1186).
  - For `lingSwap`, `getSwapFile` returns `<swap>/relativeName` (R3). Line 1191 creates `<project>/.cache/ling/Source/`.
  - It does not create `<project>/.cache/ling/<projectName>/Source/`.
- `Processor::addIndexJob` (`Processor.cpp:1198-1227`) builds the `.symbols` swap path at line 1224 with `model.getSwapFile (path, files::lingSymbols)`. It creates no directory.
- `IndexJob` (`Processor.cpp:1069-1070`) writes to that path with no directory creation.

No other `createDirectory` call in `ling/Source` covers `<swap>/<projectName>/<relative parent>`.

### R5 — Observed state on this machine (29 Nov 2026, 05:38)

Commands run and results:

1. `ls -la ~/Documents/Poems/dev/tit/.cache/ling`
   - Entries: `Builds`, `Source`, `ce59236357596c8d`, `help`.
   - There is no `f511b7292c3b0a4a` entry.
2. `ls -la ~/Documents/Poems/dev/tit/.cache/ling/f511b7292c3b0a4a`
   - Result: `No such file or directory`.
3. `ls ~/Documents/Poems/dev/tit/.cache/ling/Source`
   - Result: 37 entries. The one checked, `Main.cpp.swap`, is a `.swap` file. These are the files that line 1191 supports.
4. `ls -laR ~/.cache/ling/f511b7292c3b0a4a`
   - Result: one file, `8752186925303550367.pch` (105 MB). This is the project hash directory that line 718 creates. The `.pch` file is in the home cache. No `.symbols` file is in it.
5. `ls -laR ~/Documents/Poems/dev/tit/.cache/ling/ce59236357596c8d`
   - Result: `Source/HELP.md.swap`, dated 24 Nov. This is an older layout. A `.swap` file is inside a hash directory there.
6. `ps -axo pid,lstart,command` filtered for `ling`
   - Three live processes: `ling daemon` (pid 90087, started 05:33:11), `ling --mcp …/tit/project-info.md` (pid 90086, 05:33:11), and the nvim client `ling project-info.md --debug` (pid 90546, 05:36:29).
7. `~/.local/bin/ling` is dated 28 Nov 23:28. The last ling commit, `1cb1879`, is dated 28 Nov 20:07. The ling working tree has 2 uncommitted files (`git status --short | wc -l` = 2). The binary is newer than HEAD, so the source read in R2 to R4 can differ from the binary. This RFC does not state which working-tree files differ.

### R6 — What the evidence supports and what it does not

Supported:

- The `.symbols` path needs the directory `<project>/.cache/ling/<projectName>/<relative parent>`.
- The code in R4 creates no such directory.
- On 29 Nov 05:38 that directory does not exist under `tit/.cache/ling`, although ling is running and has indexed `tit`.

Not shown by any run:

- Whether the failure is deterministic (every index job of a project root fails) or intermittent. ARCHITECT's word is "often".
- Whether any `.symbols` file was ever written under `tit/.cache/ling/<projectName>/`. No such directory exists now, which suggests none was.
- Whether another process (the daemon, the `--mcp` instance, a tit build or clean step, or a configuration switch that changes `<projectName>`) removes a directory that once existed. The only `deleteRecursively` in `ling/Source` is `Processor.cpp:609`. It prunes language directories under `~/.cache/ling`. It does not touch `<project>/.cache/ling`.
- The `toolchainArgument` effect: `<projectName>` changes when the argument changes (`LINGModel.cpp:45`), so a configuration switch selects a different `<projectName>` directory.

## Principles and Rationale

- **E — Explicit / fail fast.** A write to a path whose parent is not guaranteed is a precondition that nobody asserts. The failure now surfaces late, as an LSP error to the user.
- **S — SSOT.** The `.swap` path and the `.symbols` path come from one function, `getSwapFile`. The directory for one of them is created in `addJob`. The directory for the other is created nowhere. The knowledge "this path needs this directory" is split from the knowledge of the path.
- **B — Bound.** The owner of a path must own the existence of its parent. Today `Processor::addJobs:718` creates a directory in a different tree (`~/.cache/ling`) from the tree that `getSwapFile` writes to (`<swap>`).
- **D — Deterministic.** The same index job must give the same result on every run. A job whose success depends on a directory that another job created is non-deterministic.
- Considered and rejected: a retry or a "create and try again" loop in the nvim client or in `IndexJob`. It admits that the precondition can be false. The MANIFESTO Guard Rule and NAMES.md Rule 6 (`ensure`) reject it.
- Considered and rejected: a change to `servers.lua`. R1 shows that nvim passes no path.

## Scaffold

Existing structure. Nothing new is written in this RFC.

```cpp
// Processor.cpp:1183-1196 — addJob creates the parent of the .swap path only
const auto swapFile { model.getSwapFile (juce::File { row[Id::path].toString() }, files::lingSwap) };
...
swapFile.getParentDirectory().createDirectory();
```

```cpp
// Processor.cpp:1224 — addIndexJob passes the .symbols path with no directory creation
model.getSwapFile (juce::File { row[Id::path].toString() }, files::lingSymbols)
```

```cpp
// LINGModel.cpp:192-195 — the two paths differ by the projectName directory
if (juce::String (extension).compare (files::lingSwap) == 0)
    return swapDirectory.getChildFile (relativeName);

return swapDirectory.getChildFile (jam::Strings::fromView (getProjectName (manifest, jam::Strings::getView (toolchainArgument)))).getChildFile (relativeName);
```

```cpp
// Processor.cpp:718 — creates ~/.cache/ling/<projectName>, a different tree
LINGModel::getCacheDirectory (juce::File { manifest }, jam::Strings::getView (toolchainArgument)).createDirectory();
```

## BLESSED Compliance Checklist

- [ ] Bounds — the owner of the `.symbols` path owns its parent directory
- [ ] Lean — one creation point, no retry loop
- [ ] Explicit — the precondition is asserted or created at one place
- [ ] SSOT — path and directory come from one owner
- [ ] Stateless — no flag that remembers whether a directory was created
- [ ] Encapsulation — `IndexJob` and `Builder` do not learn the cache layout
- [ ] Deterministic — a job gives the same result whether or not another job ran first

## Open Questions

1. **Where does the directory creation live?** Decision: which unit owns the parent directory of the `.symbols` path. Options:
   - (a) `Processor::addIndexJob`, next to `getSwapFile` (`Processor.cpp:1224`), the same shape as `addJob:1191`. Traceable to `Processor.cpp:1191`.
   - (b) `LINGModel::getSwapFile` itself, so that every caller receives a path with an existing parent. Traceable to MANIFESTO S (path and directory from one owner). `getSwapFile` is `const` and is a `get` today (NAMES.md Rule 1 Verb Contract). A creating version is `getOrCreate…`. The COUNSELOR settles the name per NAMES.md Rule -1.
   - (c) `IndexJob` before `TemporaryFile` (`Processor.cpp:1069`). Runs on a pool thread. Traceable to the place of the failing write.
   Settled by: COUNSELOR with ARCHITECT.
2. **Is `Processor.cpp:718` correct?** It creates `~/.cache/ling/<projectName>`. The `.pch` file lives there (R5 item 4). Decision: whether that call is the intended owner of the home-cache tree only, or whether it was meant to create the swap tree. Settled by: ARCHITECT (project history).
3. **Deterministic or intermittent?** R6 lists this as unproven. Decision: reproduce before the fix, or fix from the code evidence alone. Suggested run: delete `tit/.cache/ling`, start nvim on `tit/Source/Main.cpp`, and read the LSP log. Settled by: COUNSELOR.
4. **Who removed or never created `tit/.cache/ling/f511b7292c3b0a4a`?** Decision: whether to look for a second defect (a build step, a clean step, a second ling instance, or a configuration switch). Settled by: ARCHITECT.
5. **Binary against source.** `~/.local/bin/ling` is newer than HEAD and the tree has 2 uncommitted files (R5 item 7). Decision: confirm that the fix target is the source that built the running binary. Settled by: COUNSELOR.
6. **Error text.** The error shows the temporary file name. Decision: whether the message should show the final swap path. A message change is ARCHITECT's decision. Settled by: ARCHITECT.

## Handoff Notes

- Surface: ling source. This is COUNSELOR's or TELECASTER's surface. MACHINIST wrote this RFC and changed no ling file.
- No nvim change is needed or proposed (R1).
- Tools: nvim client log and `~/.cache/ling/daemon.log` (260 bytes, last written 21 Nov, so it does not carry this error).
- Fix check: after the fix, `tit/.cache/ling/<projectName>/Source/Main.cpp….symbols` must exist after one index pass, and the `-32803` error must not appear.
- Verification commands used here: `ls`, `ps`, `saw find`, `saw excerpt`/`read`. No git command mutated any repository.
