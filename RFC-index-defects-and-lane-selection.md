# RFC — ling index defects (TIT goToDefinition) and automatic lane selection
Date: 2026-11-29
Status: open
Author: MACHINIST
Targets: TELECASTER (debug and fix in the ling repo)

## Problem Statement

ARCHITECT's report: "why i cant goto definition from TITView to jam::TerminalView? always no locations found. wrong config? ling defect?"

In the TIT project, ling returns no definition for `jam::TerminalView` at `tit/Source/TITView.h:9` (`class TITView : public jam::TerminalView`). The same lookup kind works in END.

The session found four ling engine defects and one ling toolchain defect. The toolchain defect is fixed. The engine defects are open. This RFC gives the evidence, the defects, the trace procedure, and the open questions.

ARCHITECT's rulings that govern the lane rule, verbatim:

- "ling mcp should be DETERMINISTIC"
- "why cant all set to  be automatic? search available build first, otherwise default to debug?"
- "not only agy but for all harness including claude code and opencode."
- "prirority in order - newest build - the only available - debug"
- "fix the toolchain, ling language bundle should be indentical to END-EVE pluginBundle"

## Research Summary

### 1. Ruled out

1. `.clangd` is not in the path. No clangd runs. nvim attaches only ling for C/C++ (`~/.config/nvim/lua/lsp/servers.lua:4`). No code writes or reads `.clangd` (`~/.config/nvim/lua/core/project/cast.lua:6`). The 17 `.clangd` files under `~/Documents/Poems/dev/*/` are stale output. The stale root `tit/compile_commands.json` (Nov 16, target `titc`) is also not read: ling reads `<-B dir>/compile_commands.json` from the `cmake -B` toolchain row (`language/cLang/Source/language.cpp:7103-7111`).
2. The nvim configuration is correct. `lingCmd` starts `ling project-info.md --<argument>` with `cwd = root` (`servers.lua:33-46`). The argument is the built configuration (`~/.config/nvim/lua/core/project.lua:254-260`). The live process is `ling project-info.md --debug` (PID 12156). JAM files map to the TIT root through the user-module root (`project.lua:269-277`). A raw LSP session without nvim gives the same empty result (section 3).
3. The universal (two-arch) build is not the cause. See section 5, experiment A2/B2.

### 2. Process model (confirmed, not a defect)

`ling --help`: "ling <manifest> [--<word>] starts the server. The server speaks LSP over stdio. The server connects to the shared daemon." and "Each daemon name runs one daemon." Observed processes: `ling daemon` (PID 94300), `ling project-info.md --debug` (PID 12156, nvim), and two `ling --mcp` front ends. One daemon holds all indexes. Each client has its own stdio front end.

`ling --help`: "ling --mcp sends each request that names a file to the daemon of the manifest above that file. That manifest has the file name of the command line manifest." The word comes from the command line only.

### 3. Live TIT workspace: every request is empty, with no failure report

Command (TIT root, nvim lane): `ling documentSymbol project-info.md --debug Source/TITView.h`, and the same for `hover`, `goToDefinition` (9 29), `workspaceSymbol TerminalView`, `diagnostics`.

Result: `{"jsonrpc":"2.0","id":null,"result":[]}` (hover: `null`), for `Source/TITView.h`, `Source/TITView.cpp`, `Source/Main.cpp`, `Source/TITProcessor.cpp`, `Source/generated/Generated.cpp`, `jam/jam_tui/view/jam_TerminalView.h`, `jam/jam_tui/jam_tui.cpp`, `jam/jam_core/jam_core.mm`, and both PCH producer units. The same holds with no word.

Raw LSP session (`ling project-info.md --debug`, framed JSON-RPC over stdin, output in the MACHINIST scratch file `tit-lsp.out`): `initialize` succeeds; `textDocument/documentSymbol` returns `[]`; `$/progress` `ling/index` sends `{"kind":"end"}`; `textDocument/definition` returns `[]`. No `ling/noPort`. No error `-32803`. No diagnostics.

Control: END, `ling documentSymbol project-info.md --debug Source/Main.cpp` returns the full symbol tree. END header lookups resolve into JAM:

- `ling goToDefinition project-info.md --debug Source/config/ConfigDirectory.h 30 37` gives `jam/jam_data_structures/model/jam_Model.h` line 37.
- `ling goToDefinition project-info.md --debug Source/ui/TabView.h 22 29` gives `jam/jam_gui/layout/jam_MatrixComponent.h` line 21.

Both answers list the same location two times.

TIT build state at the time: `tit/Builds/Debug/compile_commands.json` lists `Source/TITView.cpp` (output `CMakeFiles/tit.dir/Source/TITView.cpp.o`). `ninja -C Builds/Debug -t deps CMakeFiles/tit.dir/Source/TITView.cpp.o` lists `/Users/jreng/Documents/Poems/dev/tit/Source/TITView.h` and `/Users/jreng/Documents/Poems/dev/jam/jam_tui/view/jam_TerminalView.h` (record VALID, #deps 1887). `Builds/Release` does not exist.

### 4. The help contract that the live result breaks

`ling --help`:

- "A workspace with zero units sends a ling/noPort notification to its connected clients and closes the workspace. Then the LSP server answers each operation with a null result, and ling --mcp answers with a tool error (no daemon for manifest: <manifest>)."
- "A request waits until the files that it needs are indexed."
- "A request that needs a failed unit runs the index of that unit again. When the unit fails again, the request gets error -32803. The error message holds one line <path>: <message> for each failed unit."

The live TIT workspace answers at once with `[]`, sends no `noPort`, and returns no `-32803`. The no-word lane points at `Builds/Release`, which has no `compile_commands.json`. The no-word requests also return `[]` with no error. Through the agy MCP server, `goToDefinition` timed out after 3 minutes and `hover` returned `null`.

### 5. Experiments on fresh scratch copies (no change to TIT)

Scratch root: `/Users/jreng/.gemini/antigravity-cli/brain/d6e1073f-a170-4090-9d9e-d8636c81b1f2/scratch/`. Each copy holds TIT's `project-info.md` and `Builds/Debug/{compile_commands.json,build.ninja,.ninja_deps,.ninja_log,CMakeFiles/rules.ninja}`. The manifest path differs, so each copy is a fresh ling project. Queries name absolute TIT source paths.

1. A, B, C (copies without the ninja files): the first request prints `ling: documentSymbol: "ninja" "-C" "<copy>/Builds/Debug" -t deps: toolchain command failed`. These runs prove that ling runs `ninja -C <build> -t deps` to map headers to units (`language.cpp:7223-7248`). They are not valid for the arch question.
2. A2 (universal database, unchanged) and B2 (single arch: 100 `-arch x86_64 -arch arm64` collapsed to `-arch arm64`, 17 `-Xarch_x86_64 -include<path>` removed, 17 `-Xarch_arm64` removed; only the x86_64 PCH producer entry stays, and no consumer references it). Both give identical results:
   - First request prints `ling: documentSymbol: /Users/jreng/Documents/Poems/dev/tit/help/HelpFrames.cpp: dependencies not found`.
   - `documentSymbol` on `TITView.cpp` returns `TITView::TITView`, `TITView::paint`, `TITView::resized`, `TITView::keyPressed`, `TITView::fileChanged`, and more.
   - `documentSymbol` on `TITView.h` returns `[]`.
   - `goToDefinition` on `TITView.h` 9 29 returns `[]`.
   - Conclusion: arch is not the cause.
3. A3 (A2 with the `help/HelpFrames.cpp` entry deleted from the database): the first request prints `ling: documentSymbol: /Users/jreng/Documents/Poems/dev/jam/jam_subprocess/jam_subprocess.cpp: dependencies not found`. `TITView.h` still returns `[]`. So more than one unit fails the dependency match, and the CLI prints one message only.
4. Prepared and never queried: `trace-1`, `trace-2`, `trace-3` (copies of A2). The first request on each runs the unit list and the dependency step again.

ninja records for the two named units are VALID:

- `CMakeFiles/tit_HelpFrames.dir/help/HelpFrames.cpp.o: #deps 1875, deps mtime 1795929158786366203 (VALID)`
- `CMakeFiles/tit.dir/Users/jreng/Documents/Poems/dev/jam/jam_subprocess/jam_subprocess.cpp.o: #deps 1504, deps mtime 1795929161922391011 (VALID)`
- `CMakeFiles/tit_HelpFrames.dir/Users/jreng/Documents/Poems/dev/jam/jam_subprocess/jam_subprocess.cpp.o: #deps 1504 ... (VALID)`

### 6. What is different about TIT

- Targets in `tit/Builds/Debug/compile_commands.json`, in order: `tit` (database lines 1-148), `tit_HelpDocuments`, `tit_HelpFrames` (it compiles every JUCE and JAM module source again, plus `help/HelpFrames.cpp`), `tit_BinaryData`. END has `END`, `END_BinaryData`, `jam_vulkan_ShaderData`. whatdbg has `whatdbg`, `whatdbg_BinaryData`.
- ling keeps the first database entry for each source path: `if (not paths.contains (path))` (`language.cpp:7074`).
- TIT is the only universal build (100 two-arch pairs, 17 `-Xarch_arm64`). Section 5 rules this out as the cause.

### 7. Relevant code (cLang `language.cpp`)

- `addUnitCommands` 7101-7128: opens `<-B dir>/compile_commands.json`, calls `addUnitCommand` per entry.
- `addUnitCommand` 7065-7099: ignore list (`getIgnoredUnits` 3154-3167), dedupe by source path (7074), arguments, `setArchitecture` (6982-7008), `setPrecompiledHeader` (7010-7037), `setToolchain` (7039-7050), unit output = unit directory / `-o` value (7086-7089).
- `addOutputs` 7130-7139; `setCachePath` 7148-7164; `addPrerequisites` 7166-7189 (rewrites producer outputs to cache paths).
- `addRecord` 7191-7221: `unitOutput` = build directory / text before `: #deps` (7199-7200); `isUnit = outputs.contains (unitOutput)` (7201).
- `addDependencies` 7223-7248: runs `ninja -C <build> -t deps`; 7238-7240 add `<path>: dependencies not found` for each unit with no entry in `dependencies`.

### 8. Trace blocker (resolved by the toolchain fix)

- whatdbg `attach` to PID 94300 failed with `Failed to attach`. Cause: `codesign -dv ~/.local/bin/ling` shows `flags=0x10000(runtime)` (hardened runtime). The only entitlement is `com.apple.security.cs.disable-library-validation`. There is no `get-task-allow`.
- The live daemon loaded `~/.cache/ling/language/8e4801f16f13a163a7f9db73b72dceb82db52a9bcd700454b367e4efbe3c018e/cLang/liblanguage.dylib` (from `lsof -p 94300`).
- `Builds/Debug/ling_artefacts/Debug/ling` (ARCHITECT's Debug build) is ad-hoc signed: `flags=0x20002(adhoc,linker-signed)`. whatdbg can launch it.
- Its carried cLang library `Builds/language/cLang/liblanguage.dylib` (12:58) had no debug map: `nm -ap` showed zero `OSO` entries. Cause: the ling `debug` row ran `cmake -P languageBundle.cmake` with no lane, so cLang built its default lane (`-DCMAKE_BUILD_TYPE=Release`, no `-g`).

### 9. Toolchain fix applied in this session (ling repo)

Pattern copied from END: `end/project-info.md:124` `-DCAST_LANE=debug -P pluginBundle.cmake`, `:132` `-DCAST_LANE=no-sign ...`, `end/profile-info.md:6` `-DCAST_LANE=profile ...`; `end/pluginBundle.cmake:17-19` forwards `--vst-<lane>`; EVE declares `vst-debug`, `vst-no-sign`, `vst-profile`.

Edits:

1. `ling/project-info.md:276`: `-DCAST_LANE=debug -P languageBundle.cmake`.
2. `ling/project-info.md:284`: `-DCAST_LANE=no-sign -P languageBundle.cmake`.
3. `ling/profile-info.md:6`: `-DCAST_LANE=profile -P languageBundle.cmake` (was `symbols`).
4. `language/{core,cLang,page,tokens}/project-info.md` lanes: default (unchanged), `debug` (new, `-DCMAKE_BUILD_TYPE=Debug`, universal, same build folder), `no-sign` (new, same flags as default; the language CMakeLists have no `CAST_SIGN`), `profile` (renamed from `symbols`, Release plus `-g`).

`languageBundle.cmake` (written by cast from `ling/cast/cmake.cast:505-510`) is unchanged. `list(TRANSFORM CAST_LANE PREPEND "--" ...)` gives no argument for an empty lane and `--<lane>` otherwise.

Not yet built after the edit. A full ling `debug` lane build now builds the four language libraries as Debug.

### 10. Harness configuration (no defect today)

- nvim: passes `--<argument>` (section 1).
- agy: `~/.carol/agy/mcp_config.json:3-6` starts `ling --mcp project-info.md` (no word).
- Claude Code: `~/.carol/.claude-plugin/plugin.json:15-18` starts the LSP server `ling project-info.md` (no word).
- Lane need per project (built `-B` folders with `compile_commands.json` at the time): Release only: cast, ggwp, scout, stamp. Debug only: tit, end, jreng-filter-strip. eve: Debug, Profile, Replay. saw, whatdbg: Debug and Release.
- So no fixed word in any harness works for all projects. With no word, tit, end, eve, jreng-filter-strip resolve to a folder that does not exist. With `--debug`, cast, ggwp, scout, stamp do.

## Principles and Rationale

- Deterministic (ARCHITECT: "ling mcp should be DETERMINISTIC"): the lane rule lives in ling, one rule for every client. Today the only rule is nvim's `getBuiltConfiguration`, which depends on nvim selection state that ling cannot see.
- Explicit: a failed unit or a missing compile database must surface as `-32803` or `ling/noPort` per `ling --help`. A silent `[]` hides the failure (defect D1).
- SSOT: harnesses pass no word; ling resolves the lane from the manifest and the build folders.
- Considered and rejected:
  - A fixed word in the agy, Claude Code, and OpenCode configs. Rejected by the lane table in section 10.
  - The universal-arch hypothesis. Rejected by experiment A2/B2.
  - Attaching to the release daemon. Blocked by hardened runtime (section 8).

## Scaffold

Trace procedure for TELECASTER (whatdbg MCP, no raw lldb):

1. ARCHITECT builds the ling `debug` lane (section 9 makes the language libraries Debug).
2. Confirm the debug map: `nm -ap <ling>/Builds/language/cLang/liblanguage.dylib` shows `OSO` entries for `language.cpp.o`.
3. whatdbg `launch` `<ling>/Builds/Debug/ling_artefacts/Debug/ling` with argument `daemon`. Its daemon name is a hash of its build, so it runs beside the release daemon (PID 94300). Do not stop PID 94300 or PID 12156 (ARCHITECT's nvim).
4. `setBreakpoints` on `<ling>/language/cLang/Source/language.cpp` lines 7074, 7201, 7240. `configurationDone`. `continue`.
5. Trigger once, with the Debug front end so it reaches the Debug daemon: `cd <scratch>/trace-1 && <debug ling> documentSymbol project-info.md --debug /Users/jreng/Documents/Poems/dev/tit/Source/TITView.cpp`.
6. Record: `buildDirectory` and `commandLine` in `addDependencies`; `output->size()` against the byte size of the same ninja command from the shell; for the `HelpFrames.cpp` and `tit.dir/.../jam_subprocess.cpp` records, `unitOutput` against the key stored in `outputs`; the full list of units that reach 7240.
7. Then trace the header path for `TITView.h` (owned by `TITView.cpp` in ninja deps) to the point where it returns no symbols.
8. Live-state defect: query the live TIT workspace and a fresh copy with the same database. Find why the live workspace returns `[]` for `TITView.cpp` while the fresh copy returns its symbols.

Defects to fix:

- D1: Silent empty results. A missing `compile_commands.json` (no-word lane on TIT) and units with dependency failures give `[]` with no `noPort` and no `-32803`, against the `ling --help` contract (section 4). The CLI prints only one `dependencies not found` line (section 5.3).
- D2: Dependency match. `addRecord`/`addDependencies` report `dependencies not found` for units that ninja records as VALID (section 5). Header lookups in TIT return `[]`. Leading suspect: TIT's several targets that compile the same sources, with the first-entry dedupe at 7074. Not proven; the trace decides.
- D3: Stale live workspace. The live TIT workspace returns `[]` for `TITView.cpp`; a fresh copy of the same database returns its symbols (sections 3 and 5.2).
- D4: Lane selection. ling has no lane rule. ARCHITECT's rule: "prirority in order - newest build - the only available - debug", for every harness. When ling has the rule, harnesses pass no word.
- Note: END definition answers list each location two times (section 3).

## BLESSED Compliance Checklist
- [ ] Bounds  - [ ] Lean  - [x] Explicit (D1 makes failures visible)  - [x] SSOT (D4 puts the lane rule in ling)
- [ ] Stateless  - [ ] Encapsulation  - [x] Deterministic (D4)

The open boxes depend on the fix design, which the trace decides.

## Open Questions

1. Meaning of "newest build" (D4). Options: the modification time of `<-B dir>/compile_commands.json`; or of `<-B dir>/.ninja_log`. ARCHITECT settles.
2. Order of "newest build" and "the only available" (D4). When exactly one lane has a build, it is also the newest. Does "the only available" cover a different case, for example a lane whose folder holds `build.ninja` but no `compile_commands.json`? ARCHITECT settles.
3. Fallback when no lane has a build and the manifest has no `debug` lane (D4). Options: the default lane; or a tool error that names the manifest. ARCHITECT settles.
4. nvim after D4 ships. `servers.lua:33-46` and the restart autocmd (`servers.lua:72-89`) pass and track `--<argument>`. Options: remove the word so nvim uses ling's rule like every other harness; or keep the explicit word as an override. ARCHITECT settles. MACHINIST edits `~/.config`.
5. Surface for dependency failures (D1). Options: one `-32803` message with one line per failed unit, as `ling --help` states; or a diagnostic per unit. ARCHITECT settles.
6. Ownership when the same source appears in several targets (D2), if the trace confirms the dedupe. Options: keep the first entry and match ninja records of every target that compiles it; or prefer the target that owns the requested file. ARCHITECT settles.
7. Stale workspace refresh (D3). What signal must drop and rebuild a workspace (database change, `.ninja_deps` change, a dependency failure)? ARCHITECT settles after the trace.

## Handoff Notes

- Live processes: `ling daemon` PID 94300 (release, hardened runtime) and nvim's `ling project-info.md --debug` PID 12156. Do not stop them.
- Scratch copies (section 5) are in the MACHINIST scratch folder. `trace-1`..`trace-3` are unqueried. `arch-A2`, `arch-B2`, `arch-A3` are already indexed.
- ling cache: `~/.cache/ling/<project hash>/` holds `.swap`, `.symbols`, and `.pch` files. Two port files exist: `71aa6dd01ecae261.port` (Nov 27) and `ec7bdcdc401c82f7.port` (Nov 29 06:00); one daemon runs. The Nov 27 file is probably from an earlier ling build (not confirmed).
- `~/.config/ling/language/cLang/` holds `construction.md`, `language.cast`, `spell.md` (Nov 21) and no `build/` folder, so no override is active.
- Other stale items seen, not in scope: 17 `.clangd` files under `~/Documents/Poems/dev/*/`; `tit/compile_commands.json` (Nov 16); `~/.config/WINDOWS-SETUP.md:298` mentions a removed `clangd.lua` writer. ARCHITECT decides.
- Session rules that held: file work through the saw MCP server; no git; builds only by ARCHITECT.
