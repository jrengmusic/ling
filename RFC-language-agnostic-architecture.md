# RFC — Language-Agnostic Core, Compact Shared Indexing, Non-Locking Watchers, and Automatic Semantic Indexing
Date: 2027-01-01
Status: Ready for CONDUCTOR handoff
Author: CONDUCTOR
Targets: D:/Poems/dev/ling, D:/Poems/dev/jam (jam_events, jam_syntax_tree)

## Problem Statement

Seven architectural defects block `ling` from operating as a fast, language-agnostic LSP, MCP, and CLI daemon.

ARCHITECT stated the defects verbatim in this session:

1. Build-folder locking on Windows:
   > "why ling hold ling? why hold Builds? Builds is not source code, what to index?"
   > "how are we supposed to clean build, when the build path locked by lsp?"
   > "i cant even delete Builds. THIS IS BULLSHIT"
2. Hardcoded CMake, Ninja, and `cLang` coupling in the `ling` core engine:
   > "so hardcode compile_commands.json ninja on ling engine? ALSO FUCKING WRONG"
   > "all the above with assumptions we always use ninja? cmake?"
3. Performance, RAM footprint, and multi-gigabyte on-disk index bloat:
   > "this is fucking garbage. ling is language agnostic:
   > - it's fucking slow
   > - it bloats memory
   > - it creates index GARBAGE, literally garbage, MULTI GIGABYTES more than the source code. when working on dozens of project simulataneously it could create hundreds of GB index
   > - all the above with assumptions we always use ninja? cmake?"
4. Missing specification and architecture contract:
   > "why reframe architecture? this is not documented anywhere? as the SPEC? as the contract?"
5. No automatic semantic indexing after syntactic parsing:
   > "4 also wrong. because i need to open vim just to force ling build index. why not syntactic index building instantly also trigger immediately semantic index building? so when agents call from harness, it MUST NEVER FAILED"
6. Prior hard constraint recorded in Sprint 32 (`RFC-daemon-memory-footprint.md:16`):
   > "why windows and mac have different memory management for libclang? ling is language agnostic, must not hardcode anything to its core engine. and libclang is crossplatform no? why memory management branched?"
7. SSOT module cache ruling (verbatim):
   > "why symbols cache must be duplicated per project? when project shared lots of SSOT modules? why not module is module, project is project. module cache shared"
   > "this should be added to RFC. design index by /contract. SSOT, no duplication, no copy."
8. Daemon lifecycle friction across session restarts (verbatim):
   > "i restarted this session, why i still need manually killed ling instances related to ling?"
   > "this is only cause frictions. BAD DESIGN"

This RFC compiles verified codebase facts, disk measurements, runtime measurements, and all settled decisions alongside `SPEC.md` for ORACLE and CONDUCTOR planning.

## Research Summary

### 1. Missing Governing Documents (`SPEC.md` and `ARCHITECTURE.md`)

A directory listing of `D:/Poems/dev/ling/` showed no `SPEC.md` and no `ARCHITECTURE.md` at the project root. Only `AGENTS.md`, `README.md`, `RELEASE.md`, `Source/HELP.md`, `project-info.md`, `profile-info.md`, `DEBT.md`, and `carol/SPRINT-LOG.md` existed.

`SPEC.md` is now written at `D:/Poems/dev/ling/SPEC.md` (9 features). `ARCHITECTURE.md` still needs authorship after implementation settles.

### 2. Hardcoded CMake, Ninja, `cLang`, and JUCE-Module Coupling in `ling` Core

The `ling` core engine embeds CMake, Ninja, `cLang`, and JUCE/JAM module rules in three core locations.

**Generated core constants (`cast/files.md:11-45`):**
- `buildLog = .ninja_log` (`cast/files.md:11`).
- `compilerManifest = compile_commands.json` (`cast/files.md:12`).
- `defaultLanguage = cLang` (`cast/files.md:15`).
- `dependencyRecord = .ninja_deps` (`cast/files.md:16`).
- `flagBuildDirectory = -B` (`cast/files.md:17`).
- `flagDependencyDirectory = -C` (`cast/files.md:18`).
- `ninjaCommand = ninja` (`cast/files.md:19`).
- `sourceDirectoryVariable = ${CMAKE_CURRENT_SOURCE_DIR}` (`cast/files.md:38`).
- `cLangConfig = cLang.md` (`cast/files.md:40`).
- `moduleAvailableSuffix = MODULE_AVAILABLE_` (`cast/files.md:41`).
- `moduleDeclarationBeginPrefix = BEGIN_` (`cast/files.md:42`).
- `moduleDeclarationEndPrefix = END_` (`cast/files.md:43`).
- `moduleDeclarationSuffix = _MODULE_DECLARATION` (`cast/files.md:44`).
- `modulesManifest = modules.md` (`cast/files.md:45`).

**Manifest parsing and lane selection (`Source/Manifest.cpp:59-132,175-268`):**
- `getLaneBuildDirectory()` (`Source/Manifest.cpp:59-70`) checks `command == Id::cmake` and parses `-B`.
- `getLaneBuildFiles()` (`Source/Manifest.cpp:72-90`) emits `compile_commands.json`, `.ninja_deps`, and `.ninja_log` from every `cmake` lane.
- `getBuildTime()` and `getToolchainArgument()` (`Source/Manifest.cpp:92-132`) pick the active lane from `compile_commands.json` and `.ninja_log` mtimes, or fall back to `debugLane`.
- `addDocumentConfig()` (`Source/Manifest.cpp:175-214`) extracts five `cLang`-specific tables: `moduleDeclarations`, `modulePaths`, `platformMacros`, `ignoredMacros`, and `ignoredUnits`.
- `addModulesManifestConfig()` (`Source/Manifest.cpp:216-259`) parses `modules.md` and synthesizes `BEGIN_<prefix>_MODULE_DECLARATION`, `END_<prefix>_MODULE_DECLARATION`, and `<prefix>MODULE_AVAILABLE_`.
- `ManifestJob::runJob()` (`Source/Manifest.cpp:265-268`) hardcodes loading `~/.config/ling/cLang.md` and adds it to `buildFiles`.

**Manifest validation (`Source/Validator.cpp:52-64,93-121,123-141,245-263`):**
- `addToolchainRowFailures()` (`Source/Validator.cpp:52-64`) enforces that `ninja` rows carry `-C`.
- `isValidRowBuild()` (`Source/Validator.cpp:93-121`) validates that `cmake -B` contains JSON `compile_commands.json` and `ninja -C` contains `.ninja_deps`.
- `Validator::addRules()` (`Source/Validator.cpp:123-141`) validates `Id::cmake` and `Id::modulePaths` aliases directly in core.
- `Validator::isValidBuild()` (`Source/Validator.cpp:245-263`) blocks workspace loading when those CMake or Ninja artifacts are absent.

**Existing plugin boundary (`D:/Poems/dev/jam/jam_syntax_tree/document/jam_LanguageInterface.h:86-91,171-185`):**
- `LanguageAddUnits` already receives raw toolchain rows (`arguments`, `argumentCounts`, `rowCount`), `directory`, `cacheDirectory`, and raw `configArguments`/`configCounts`/`configRowCount`.
- `LanguageCallbacks` already provides `addUnit`, `addBuildFile`, and `addMessage`.
- However, `Manifest.cpp` and `Validator.cpp` pre-interpret toolchain lanes, CMake/Ninja files, and `cLang` tables before calling `LanguageAddUnits`.

### 3. Build-Folder Locking on Windows (`jam::FileWatcher` + `LINGModel`)

Deleting `D:/Poems/dev/ling/Builds/` on Windows failed with `Builds/Release` locked by the running `ling` daemon.

**Root cause 1 — `ling` watches build directories (`Source/LINGModel.cpp:14-60`):**
- `PropertiesListener::propertyChanged()` (`Source/LINGModel.cpp:16-17`) watches the entire project directory recursively (`getProjectDirectory(manifest)`).
- `PropertiesListener::childAdded()` (`Source/LINGModel.cpp:37-45`) calls `addWatchedFolder()` on every file parent directory in `Id::files`. Generated files inside `Builds/Release/CMakeFiles/...` place watches directly inside `Builds/`.
- `PropertiesListener::childAdded()` (`Source/LINGModel.cpp:47-55`) calls `addWatchedFolder()` on the parent directory of every `Id::buildFiles` path (`Builds/Release`).

**Root cause 2 — `jam::FileWatcher` on Windows leaks directory handles on deletion (`D:/Poems/dev/jam/jam_events/native/jam_FileWatcher_windows.cpp:73-150`):**
- `openDirectoryHandle()` (`jam_FileWatcher_windows.cpp:133-144`) opens each watched directory via `CreateFileW(..., FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, ..., FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED)`.
- `read()` (`jam_FileWatcher_windows.cpp:78-88`) calls `ReadDirectoryChangesW(..., bWatchSubtree = TRUE, ...)`.
- When a watched directory or child tree is deleted, `ReadDirectoryChangesW` fails with `ERROR_ACCESS_DENIED` or `ERROR_INVALID_HANDLE` (`jam_FileWatcher_windows.cpp:82-86`).
- `jam::FileWatcher` does not close `directory` (`directory.reset()`) and does not remove the dead `Source` from its source list.
- On Windows NTFS, an open handle to a watched directory keeps deleted directories in a delete-pending state. Deleting the parent (`Builds/`) fails until the daemon process exits.

**Existing staleness path (`Source/Processor.cpp:1855-1856` and `Source/HELP.md:66-67`):**
- `ling` already validates file and unit hashes on demand against disk mtimes and content.
- Watching `Builds/` is not required to detect a fresh build.

### 4. Multi-Gigabyte Disk Index Bloat and Memory Footprint

**Measured on-disk `.symbols` caches on this Windows machine (before re-indexing under Sprint 32 v6):**

| Repository cache | Files | Total size | Largest files |
|---|---:|---:|---|
| `D:/Poems/dev/jam/.cache/ling` (v1) | 104 | `934,719,072` B (`891.4 MiB`) | `jam_gui.cpp.symbols` (`76.4 MB`: 596 files, 336,146 symbols, 187,018 completions, 210,688 hovers); `jam_plugin_bootstrap.cpp.symbols` (`73.0 MB`) |
| `D:/Poems/dev/end/.cache/ling` (v1) | 20 | `193,237,108` B (`184.3 MiB`) | `cmake_pch.cxx.symbols` (`128.1 MB`: 1,457 files, 537,092 symbols, 344,293 completions, 335,499 hovers, 55,738 inlayHints); `ENDLookAndFeel.cpp.symbols` (`62.0 MB`) |
| `D:/Poems/dev/ling/.cache/ling` (v5) | 33 | `7,574,591` B (`7.57 MB`) | Breakdown: `stringPool` `56.11%` (`hoverText` `3.36 MB`, `hoverPath` `663 KB` with `98.5%` duplicates), `symbols` `24.51%`, `hovers` `6.72%`, `completions` `3.14%` |

**Sprint 32 (`3a0b46e`) improvements (v6 format):**
- Unified `SymbolDocument::open()` on `jam::MemoryMappedFile` across macOS and Windows.
- Added `stringPool` deduplication, document-wide `HoverEntry` deduplication, and 32 KiB zlib-compressed hover blocks (`Source/SymbolDocument.h:17-23,70-121`).
- Clamped worker threads to `2..8` and concurrent `IndexJob`s to `clip(poolThreads - 2, 1, 6)`.
- Measured on `ling` fixtures: `-38.5%` total `.symbols` size (`-85.3%` text payload); `P-01` peak daemon RSS fell from `448 MB` to `318–321 MB` (`-29%`).

**Five structural bloat causes that remain after Sprint 32:**

1. **Flattened inherited completions (`language/cLang/cast/language.cast:5662-5703`):**
   - `addInheritedCompletions()` recursively copies every non-private completion of every base class into every derived class.
   - In `end`'s `cmake_pch.cxx.symbols`, this produces `344,293` `CompletionRecord` structs (`13.8 MB` of fixed-width records before strings).
   - Storing `(derivedSymbol, baseSymbol)` inheritance edges once and walking bases at completion-query time reduces storage from $O(\text{classes} \times \text{depth} \times \text{members})$ to $O(\text{members} + \text{edges})$.

2. **Eager per-occurrence hover materialization (`Source/SymbolDocument.h:93-95,116-121`):**
   - Every translation unit serializes `HoverEntry` structs and formatted hover text for every symbol in every included header (`335,499` hovers = `10.7 MB` struct array alone in `cmake_pch.cxx.symbols`, plus compressed hover blocks).
   - Storing minimal hover metadata or generating hover text on demand from the declaration site and doc-comment spans avoids writing hundreds of thousands of unused hover strings.

3. **Per-project duplication of shared `## root` modules (`Source/LINGModel.cpp:253-256`, `Source/Processor.cpp:1249-1302`):**
   - `LINGModel::getSwapFile()` already shares `.swap` files directly under `<root>/.cache/ling/<relative>.swap` (`Source/LINGModel.cpp:253-254`), but nests `.symbols` under `getProjectName(manifest, toolchainArgument)` (`Source/LINGModel.cpp:256`).
   - Consumer units (`cmake_pch.cxx`: `1,457` files) also re-emit included module headers into their own `.symbols` files instead of referencing the shared module root cache through `isForeign` (`Source/Processor.cpp:1289`).
   - Across `N` projects (20+ projects in ARCHITECT's workspace), identical module symbols are stored `N` times on disk and mapped `N` times in RAM.

4. **Unpruned legacy cache files and unbounded cache growth:**
   - Old `formatVersion=1` `.symbols` files (`935 MB` in `jam`, `193 MB` in `end`) stay on disk indefinitely until each unit is re-indexed.
   - `ling` performs no startup sweep of obsolete format versions.

5. **Idle daemon RAM retention:**
   - After Sprint 32, `P-01` daemon RSS remains `318–321 MB` because in-process worker threads hold `libclang` `llvm::ManagedStatic` allocations and Windows UCRT heap arenas even when idle.

### 5. No Automatic Syntactic-to-Semantic Indexing Without Neovim (`Processor.cpp`)

**Observed control flow:**
- `Processor::addJobs()` (`Source/Processor.cpp:894-928`) queues syntactic `ParseJob`s only (`Source/Processor.cpp:907`). It queues `IndexJob`s only for active requests already waiting in `Id::connections` (`Source/Processor.cpp:913-923`).
- `Processor::updateUnitOnEdit()` (`Source/Processor.cpp:1859-1874`) computes:
  ```cpp
  const bool isActiveUnit {
      jam::PropertyConvert::toBool (unit.getProperty (Id::isRequested))
      or hasIndexJob (unitIndex)
      or hasOpenBuffer (unit)
      or index.hasSemanticSymbols (unitPathIndex)
  };
  ```
  (`Source/Processor.cpp:1865`). It queues an `IndexJob` only when `isActiveUnit` is `true` (`Source/Processor.cpp:1870-1873`).
- `Processor::requestAllUnits()` (`Source/Processor.cpp:1748-1757`) exists, but its only caller in the codebase is `#if JAM_USING_PROFILER` in `Source/Main.cpp:493-498`.
- Normal daemon workspaces (`Server::Workspace`, `Source/Server.cpp:3-91`) never call `requestAllUnits()`.

**Consequence:**
- When `ling --mcp` starts on a repository with no Neovim buffer open, the daemon completes syntactic `ParseJob`s and goes idle with zero semantic `IndexJob`s running.
- ARCHITECT must open Neovim to trigger `didOpen` (`hasOpenBuffer == true`) so semantic indexing starts.

### 6. Windows `P-01` CLI Spawn Floor (`test/performance.test.ts:11`)

Measured on this Windows host with `bun test`:
- `20x Builds/Release/ling.exe --version`: `475–623 ms` (`24–31 ms` per process spawn).
- `20x saw.exe --version`: `607 ms` (`30 ms` per process spawn).
- `20x ling impact` (CLI): `709–755 ms` (improved from `795 ms` pre-Sprint 32).
- `test/performance.test.ts:11` sets `impactLimitMs = 200` for 20 sequential CLI spawns, which is below the Windows `CreateProcess` floor even for `--version`.

### 7. Detached Zombie Daemon and Eager MCP Spawn/Respawn

Verified in code:
- `Source/Client.cpp:45-49` launches `ling daemon` through `jam::ChildProcess::startDetached()`. On Windows (`D:/Poems/dev/jam/jam_core/native/jam_ChildProcess_windows.cpp:335-350`), `startDetached()` passes `DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP | CREATE_BREAKAWAY_FROM_JOB`, so restarting a harness session does not stop the daemon.
- `Source/Server.cpp:73-79` keeps every workspace and daemon alive for `LINGModel::defaultTimeoutMs` (`60000` ms, `Source/LINGModel.h:70`) after the last client disconnects.
- `Source/ToolRelay.cpp:54-57` calls `getOrCreateClient(manifestFile)` eagerly at `ling --mcp` startup before any tool call, cancelling the 60-second timer (`Source/Server.cpp:56,152`) or spawning a new daemon on every session restart.
- `Source/ToolClient.cpp:53-60` calls `reconnect()` inside `connectionLost()`, immediately respawning a detached `ling daemon` whenever the user kills it while any `ling --mcp` process runs.
- `Source/Main.cpp:299-311` registers no stop command to shut down a running daemon cleanly.

## Principles and Rationale

| BLESSED Pillar | Current Violation | Required Architectural Direction |
|---|---|---|
| **B — Bounds** | Unbounded `.symbols` cache growth (`935 MB` in `jam`, `193 MB` in `end`); unbounded `O(classes * depth * members)` completion flattening; unbounded watch handles on Windows; `318–321 MB` idle `libclang` retention. | Bounded cache with automatic legacy-version purge; bounded `BaseEdge` graph for inheritance; watch source roots only; isolated short-lived indexer worker process returns 100% of `libclang` memory on idle. |
| **L — Lean** | Duplicated module headers across `N` projects; `335,499` eagerly serialized hover strings per PCH; CMake/Ninja/JUCE rules duplicated in core and `cLang`. | Module-is-module, project-is-project SSOT `.symbols` cache; minimal hover metadata; thin language-agnostic core with zero build-system code. |
| **E — Explicit** | Implicit reliance on Neovim `didOpen` to start semantic indexing; implicit fallback to `debug` CMake/Ninja lane; `P-01` conflating OS process spawn with daemon query latency. | Explicit `SPEC.md` contract; explicit two-tier transition (`Tier::syntactic` -> automatic background `Tier::semantic`); explicit plugin ABI; persistent RPC latency benchmark. |
| **S — SSOT** | Build-system discovery split between `Manifest.cpp`, `Validator.cpp`, `cast/files.md`, and `cLang`; identical module symbols stored in `N` project caches. | Language plugin owns 100% of build-system discovery, lane selection, and validation; each `## root` owns one shared `.symbols` cache with zero duplication and zero copy. |
| **S — Stateless** | Dead Windows `FileWatcher` handles persist after directory deletion; idle worker threads retain `libclang` `ManagedStatic` heap state. | Release watch descriptors immediately on delete error; exit idle semantic indexer worker process cleanly; request-time mtime check with zero polling timers on `Builds/`. |
| **E — Encapsulation** | `ling` core inspects `cmake`, `-B`, `ninja`, `-C`, `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `cLang.md`, `modules.md`, and `MODULE_AVAILABLE_`. | Core passes opaque manifest tables and requested lane across `jam::LanguageInterface`; core never names a compiler, build tool, or language. |
| **D — Deterministic** | Cold MCP workspaces never start semantic indexing unless Neovim ran first; Windows `Builds/` delete fails depending on watch order; stale v1 caches coexist with v6. | Syntactic completion always triggers background semantic indexing with target-unit preemption; deterministic cache key and cleanup; zero locks on build folders. |

### Considered and Rejected Approaches

1. **Adding Windows-only workarounds or `handle.exe` checks for `Builds/` locks.**
   - Violates **E (Explicit)** and **D (Deterministic)** plus ARCHITECT's cross-platform parity constraint.
2. **Keeping CMake/Ninja parsing in `Manifest.cpp` behind a flag or adding more build tools (Cargo, Meson, Bazel, Xcode) into `ling` core.**
   - Violates **E (Encapsulation)**, **L (Lean)**, and **S (SSOT)**.
3. **Keeping lazy semantic indexing triggered only by editor `didOpen` or blocking all queries on full-workspace semantic indexing.**
   - Lazy gating violates **D (Deterministic)** and requires Neovim. Blocking navigation queries on full-workspace semantic indexing defeats `Tier::syntactic` (`Source/HELP.md:260-265`).
4. **Compressing flattened completions and full hover dumps harder without fixing the data model, or duplicating module caches per project.**
   - Violates **B (Bounds)**, **L (Lean)**, and **S (SSOT)**.
5. **Keeping `libclang` in-process inside the long-lived daemon and relying on OS allocator reclamation.**
   - Violates **B (Bounds)** and **S (Stateless)**: Sprint 32 measured `318–321 MB` persistent RSS from `llvm::ManagedStatic` and UCRT heap retention even after tearing down `CXIndex`.
6. **Keeping eager `ling --mcp` daemon startup, automatic respawn in `ToolClient::connectionLost()`, and `60000` ms default zero-client retention.**
   - Violates **B (Bounds)**, **E (Explicit)**, and **D (Deterministic)**: causes lingering daemon processes across session restarts and defeats manual daemon termination.

## Scaffold

The six structural surfaces below reflect the exact current types in `jam` and `ling` and all settled architectural decisions.

### 1. Language-Agnostic Core Boundary (`jam_LanguageInterface.h`)

Current core (`Manifest.cpp:59-268`, `Validator.cpp:52-263`) parses `cmake`, `ninja`, `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `cLang.md`, and `modules.md`.

`jam::LanguageInterface.h:171-185` already defines `LanguageAddUnits`:

```cpp
// Existing signature in D:/Poems/dev/jam/jam_syntax_tree/document/jam_LanguageInterface.h:185
using LanguageAddUnits = int (
    const char* const* arguments,
    const int* argumentCounts,
    int rowCount,
    const char* directory,
    const char* cacheDirectory,
    const char* const* configArguments,
    const int* configCounts,
    int configRowCount,
    const LanguageCallbacks& callbacks);
```

Settled design:
- Extend `LanguageAddUnits` as the single discovery entry point (pass requested lane and generic manifest tables).
- Remove `buildLog`, `compilerManifest`, `dependencyRecord`, `flagBuildDirectory`, `flagDependencyDirectory`, `ninjaCommand`, `sourceDirectoryVariable`, `cLangConfig`, `moduleAvailableSuffix`, `moduleDeclarationBeginPrefix`, `moduleDeclarationEndPrefix`, `moduleDeclarationSuffix`, and `modulesManifest` from `cast/files.md`.
- `Manifest.cpp` passes generic `## toolchain` rows, requested lane argument (empty if omitted), and opaque config tables directly to each registered language plugin's `LanguageAddUnits`.
- Each language plugin owns lane auto-selection, build-file discovery, language-specific config file loading (e.g., `~/.config/ling/<language>.md`, `modules.md`), and build validation via `callbacks.addMessage()`.
- `Validator.cpp` validates only generic Markdown manifest structure (`## toolchain` table shape, path aliases, glob syntax, `## daemon` positive integers).

### 2. Non-Locking Watcher Contract (`LINGModel.cpp` + `jam_FileWatcher_windows.cpp`)

Settled design:
- In `D:/Poems/dev/ling/Source/LINGModel.cpp:31-56`: never watch `Id::buildFiles` parent directories (`LINGModel.cpp:47-55`), never watch `Builds/` or generated build directories outside declared source roots (`LINGModel.cpp:37-45`), and use zero background polling timers on build folders.
- Check build-artifact modification times on demand when requests arrive (`Source/Processor.cpp:1855-1856`).
- In `D:/Poems/dev/jam/jam_events/native/jam_FileWatcher_windows.cpp:73-89`: when `ReadDirectoryChangesW` returns `FALSE` with `ERROR_ACCESS_DENIED` or `ERROR_INVALID_HANDLE`, close the OS directory descriptor immediately (`directory.reset()`) and remove the dead `Source` from `sources`.

### 3. Compact SSOT Module Index Layout (`LINGModel.cpp` + `SymbolDocument.h` + `language.cast`)

ARCHITECT ruling (verbatim):
> "why symbols cache must be duplicated per project? when project shared lots of SSOT modules? why not module is module, project is project. module cache shared"
> "this should be added to RFC. design index by /contract. SSOT, no duplication, no copy."

Settled SSOT design (zero duplication, zero copy):
- Remove `getProjectName(manifest, toolchainArgument)` nesting from `LINGModel::getSwapFile()` (`Source/LINGModel.cpp:256`): each declared `## root` owns one shared `.symbols` cache directly under `<root>/.cache/ling/<relative>.<hash>.symbols` (matching `.swap` sharing on `Source/LINGModel.cpp:253-254` — module is module, project is project).
- Consumer projects index only their own files and reference shared module root `.symbols` caches through `callbacks.isForeign` (`Source/Processor.cpp:1289`), keyed by file content and active compile defines — never copying shared module symbols into consumer `.symbols` files.
- Replace flattened inherited completions (`language/cLang/cast/language.cast:5662-5703`) with a `BaseEdge { int64_t derivedSymbol; int64_t baseSymbol; }` table in `SymbolDocument`; `Query` walks base edges at completion query time with cycle detection.
- Replace eager hover text serialization (`Source/SymbolDocument.h:93-95,116-121`) with compact declaration-pointer metadata or on-demand extraction from source and comment spans.
- Purge `.symbols` files whose `Header::formatVersion != currentFormatVersion` during `LINGModel::prepareProjectCaches()`.

### 4. Automatic Syntactic-to-Semantic Pipeline (`Processor.cpp`)

Two-tier automatic pipeline (`Source/SymbolDocument.h:52-60`, `Source/HELP.md:260-265`):
- Workspace load (`Processor::addJobs()`, `Source/Processor.cpp:894-928`) queues syntactic `ParseJob`s first so navigation queries (`goToDefinition`, `findReferences`, `workspaceSymbol`, `documentSymbol`, `impact`, call hierarchy, `semanticTokens`, `selectionRange`, `textObject`, `switchSourceHeader`) answer immediately from `Tier::syntactic`.
- As soon as syntactic parsing completes (or immediately upon `addJobs()` for units with valid `Id::arguments`), `Processor` automatically enqueues background semantic `IndexJob`s for every discovered unit without waiting for `didOpen` or Neovim.
- Semantic-only queries (`hover`, `completion`, `inlayHint`, `diagnostics`, `typeDefinition`, `codeAction`, `rename`) preempt only their target unit via `moveRequestJobsToFront()` (`Source/Processor.cpp:921`).
- As each background `IndexJob` finishes, its `Tier::semantic` index replaces `Tier::syntactic` automatically.

### 5. Cross-Platform Idle Memory Reclamation and `P-01` Benchmarks

- **Idle daemon RAM (`MANIFESTO.md` Bounds, Stateless, SSOT):** Run semantic indexing in short-lived isolated indexer worker child process(es) that write `.symbols` files to disk and exit after an idle timeout, returning 100% of `libclang` `llvm::ManagedStatic` and allocator arenas to the OS identically on macOS and Windows.
- **Performance benchmark (`SPEC.md`, `MANIFESTO.md` Explicit, Deterministic):** Measure daemon RPC/MCP query latency in `P-01` over a persistent connection, separate from OS `CreateProcess` CLI spawn overhead (`475–623 ms` for 20x `--version` on Windows).

### 6. On-Demand Shared Daemon Lifecycle (`ToolRelay.cpp`, `ToolClient.cpp`, `Server.cpp`, `LINGModel.h`, `Main.cpp`)

Settled ARCHITECT ruling (verbatim): **On-demand shared daemon: lazy MCP connect on first call, exit immediately at zero clients (default timeout 0), no respawn on kill, and explicit stop command.**
- `ToolRelay::start()` (`Source/ToolRelay.cpp:54-58`) starts the MCP stdio server only and does not call `getOrCreateClient(manifestFile)` until the first tool call arrives.
- `ToolClient::connectionLost()` (`Source/ToolClient.cpp:53-60`) fails pending requests with `text::Diagnostics::failDaemonLost` and clears `pendingRequests` without calling `reconnect()`; the next tool call connects to or starts the daemon on demand.
- `LINGModel::defaultTimeoutMs` (`Source/LINGModel.h:70`) changes from `60000` to `0`, and `Server::Workspace::removeConnection()` (`Source/Server.cpp:73-79`) closes the workspace immediately when `timeout == 0` (removing the workspace and exiting the daemon at once when zero workspaces and zero clients remain). Manifest `## daemon` `timeout` validation accepts non-negative integers so projects can opt into a positive keep-alive explicitly.
- `Main.cpp` (`Application::addCommands()`, `Source/Main.cpp:299-311`) adds `ling --stop` to send a clean shutdown command to the running daemon for the current build hash and remove its port file.

## BLESSED Compliance Checklist
- [x] Bounds  - [x] Lean  - [x] Explicit  - [x] SSOT
- [x] Stateless  - [x] Encapsulation  - [x] Deterministic

## Open Questions

None.

## Handoff Notes

- **Baseline state:** `D:/Poems/dev/ling` is clean on `main` at commit `3a0b46e` (Sprint 32 pushed to `origin/main`).
- **Governing spec written:** `D:/Poems/dev/ling/SPEC.md` (9 features, written per ARCHITECT directive `"write SPEC now"`).
- **Decisions locked in this session:**
  1. **Spec & Plan ordering (ARCHITECT):** Write `SPEC.md` and the first `PLAN-*.md` in parallel (`SPEC.md` now written at project root).
  2. **Language-plugin ABI (ARCHITECT; `MANIFESTO.md` Encapsulation + SSOT):** Extend `LanguageAddUnits` as the single discovery entry point; pass requested lane and generic manifest tables; each language plugin owns lane auto-selection, config file loading, and build validation.
  3. **Build-artifact staleness (ARCHITECT; `MANIFESTO.md` Stateless + Deterministic):** Never watch `Builds/` or `Id::buildFiles` directories; check build-artifact mtimes on demand at request time only (zero watches, zero timers); close dead Windows descriptors immediately in `jam_FileWatcher_windows.cpp` on `ERROR_ACCESS_DENIED` / `ERROR_INVALID_HANDLE`.
  4. **SSOT module index (ARCHITECT; `MANIFESTO.md` Bounds + Lean + SSOT):** Module is module, project is project — `<root>/.cache/ling/` shared per `## root` with no `<projectName>` subfolder, consumer projects reference shared module caches via `isForeign` with zero duplication and zero copy, `BaseEdge` replaces flattened completions, hover avoids eager unused serialization, obsolete format versions purge on startup.
  5. **Two-tier automatic indexing (`Source/HELP.md:260-265`, `Source/SymbolDocument.h:52-60`):** Syntactic tier answers navigation immediately while background semantic `IndexJob`s start automatically on workspace load; semantic-only queries preempt only their target unit via `moveRequestJobsToFront()`; `Tier::semantic` upgrades `Tier::syntactic` as each unit finishes.
  6. **Cross-platform idle RAM (`MANIFESTO.md` Bounds + Stateless + SSOT):** Short-lived isolated indexer worker child process(es) exit after idle timeout, returning 100% of `libclang` `llvm::ManagedStatic` and allocator memory to the OS identically on macOS and Windows.
  7. **`P-01` benchmark methodology (`SPEC.md`, `MANIFESTO.md` Explicit + Deterministic):** Measure persistent daemon RPC/MCP latency separately from OS `CreateProcess` CLI startup overhead.
  8. **On-demand shared daemon lifecycle (ARCHITECT; `MANIFESTO.md` Bounds + Explicit + Deterministic):** Lazy MCP connect on first tool call, immediate exit at zero clients (`defaultTimeoutMs = 0`), no automatic respawn on kill in `ToolClient::connectionLost()`, and explicit `ling --stop` command.
- **Sprint 32 deliverables already in `3a0b46e`:**
  - Unified `SymbolDocument::open()` on `jam::MemoryMappedFile` across macOS and Windows.
  - Format version `6`: `stringPool` deduplication, document-wide `HoverEntry` deduplication, and 32 KiB zlib-compressed hover blocks.
  - Worker pool clamped to `2..8`; concurrent `IndexJob`s capped at `clip(poolThreads - 2, 1, 6)`.
  - `cLang` `PrecompiledHeader` LRU capped at `8`.
  - Conformance suite (`carried`, `manifest`, `run`, `lifecycle`) verified at `109 pass, 0 fail` (`1,845` assertions).
  - Full Doxygen pass completed by telecaster (`cast cast/spell.md --doxygen` clean).
- **Local workspace state on this Windows host:**
  - ARCHITECT attempted to delete `D:/Poems/dev/ling/Builds/`. All files inside `Builds/` were removed; only the empty `Builds/Release` directory remained locked by the pre-Sprint 32 installed daemon (`C:\Users\jreng\.local\bin\ling.exe`, `a0178b0`, PID `56656`).
  - Because `Builds/Release/compile_commands.json` was removed, `ling` MCP cannot index `ling` until rebuilt.
- **Cross-repo coordination:**
  - Fixing Windows directory-handle retention touches `D:/Poems/dev/jam/jam_events/native/jam_FileWatcher_windows.cpp`.
  - Any `jam::LanguageInterface` ABI change touches `D:/Poems/dev/jam/jam_syntax_tree/document/jam_LanguageInterface.h` and its callers in `ling` and `language/*`.
- **Hard constraints from ARCHITECT (non-negotiable):**
  - `ling` core MUST be 100% language-agnostic and build-system-agnostic (zero CMake, Ninja, `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `cLang`, or JUCE module knowledge in core).
  - `ling` MUST NEVER lock `Builds/` or prevent clean builds on Windows or macOS.
  - Memory management and caching architecture MUST be cross-platform (no Windows-vs-macOS `libclang` branching).
  - Syntactic indexing completion MUST automatically trigger semantic indexing with zero need to open Neovim, so agent MCP calls never fail on cold workspaces.
  - On-disk cache MUST follow SSOT (module is module, project is project; zero duplication, zero copy) and stay compact across dozens of simultaneous projects.
  - Daemon lifecycle MUST be strictly on-demand: lazy MCP connect on first call, immediate exit at zero clients by default (`timeout = 0`), zero auto-respawn on kill, and explicit `ling --stop`.
