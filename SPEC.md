# LING Specification

**Purpose:** LING reads a project manifest and builds a compact, shared symbol index that answers editor (LSP), agent (MCP), and CLI queries from one language-agnostic daemon.
**Target End-User:** Software engineers using terminal editors (such as Neovim), AI coding agents using MCP harnesses, and build or analysis scripts calling the CLI.
**Core Workflow:** Start `ling` from an editor, an MCP harness, or the CLI; the shared daemon discovers units through language plugins, parses syntax, automatically builds semantic indexes in the background, and answers code-navigation queries with zero build-folder locks.

## Technology Stack

- **Language:** C++17 (`project-info.md:52`).
- **Framework:** JAM (JRENG Architectural Modules) (`project-info.md:59`).
- **Platform:** macOS 11.0+ (`x86_64` and `arm64`), Linux, and Windows (`MSVC` / `clang-cl`) (`project-info.md:54-58`).
- **Build System:** CAST (`cast cast/spell.md`) (`AGENTS.md`).
- **Dependencies:** Core links JAM modules only. Compiler front-ends (such as `libclang`) load exclusively inside external language plugin libraries (`build/liblanguage.dylib` on macOS, `build/liblanguage.so` on Linux, `build/language.dll` on Windows).

## Core Principles

1. **Strict Language Agnosticism:** The `ling` core engine contains zero knowledge of CMake, Ninja, `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `cLang`, `cLang.md`, `modules.md`, `MODULE_AVAILABLE_`, or any specific language, compiler, or build tool.
2. **Plugin Ownership of Build Systems:** Every language plugin owns its build-system discovery, lane selection, language-specific configuration files, and build-artifact validation behind the `jam::LanguageInterface` ABI.
3. **Zero Build-Folder Locking:** LING never holds open OS directory descriptors on build output directories (such as `Builds/`). Clean builds and directory deletions succeed at all times on Windows, macOS, and Linux.
4. **Automatic Syntactic-to-Semantic Indexing:** Completing syntactic parsing for a workspace immediately schedules background semantic indexing for every discovered unit without waiting for editor `didOpen` or a first MCP call.
5. **Cross-Platform Parity:** Memory allocation, index mapping, cache layout, watching rules, and worker lifecycle follow one uniform architecture across macOS, Linux, and Windows.
6. **Compact, Shared, Bounded Cache:** On-disk caches stay compact, deduplicate shared framework and system headers across simultaneous projects, store normalized inheritance edges instead of flattened completions, avoid eager unused hover text, and purge obsolete format versions automatically.
7. **Single Daemon Truth:** One shared daemon per build hash answers LSP, MCP, and CLI clients from the same validated index.

## Architecture Constraints

### Required

- Core communicates with every compiled language exclusively through `jam::LanguageInterface` (`ling_get_language`).
- Core validates only generic Markdown manifest structure (`## index`, `## root`, `## toolchain` table shape, `## daemon`, `## source glob`, `## layout glob`, `## binary`).
- Core passes raw `## toolchain` rows, the optional `--<word>` lane selector, and opaque configuration tables to each language plugin.
- File watchers watch declared source roots only.
- File watchers close dead OS directory descriptors immediately when the OS reports `ERROR_ACCESS_DENIED` or `ERROR_INVALID_HANDLE` on Windows.
- Build-artifact staleness checks read file modification times on demand without holding directory watches on build output folders.
- `SymbolDocument::open()` maps `.symbols` files read-only through `jam::MemoryMappedFile` on every platform.
- Inherited completions derive from stored base-class graph edges at query time instead of duplicating base members into every derived class on disk.
- Shared framework and system headers deduplicate across translation units and across simultaneous projects so `N` projects do not store `N` duplicate copies.
- Startup cache preparation deletes `.symbols` files whose `formatVersion` differs from the current binary layout version.
- Live LSP, MCP, and CLI requests preempt background semantic jobs through priority promotion.
- Worker concurrency and idle memory stay bounded on every platform.
- `ToolRelay` (`ling --mcp`) connects to `ling daemon` lazily on the first tool call and never auto-respawns a killed daemon inside `ToolClient::connectionLost()`.
- `LINGModel::defaultTimeoutMs` defaults to `0`, exiting `ling daemon` immediately when zero clients remain unless a manifest declares a positive `## daemon` `timeout`.
- `ling --stop` stops the running daemon cleanly and removes its port file.

### Forbidden

- Hardcoding any build tool (`cmake`, `ninja`, `make`, `cargo`, `meson`, `xcodebuild`) or build artifact (`compile_commands.json`, `.ninja_deps`, `.ninja_log`, `-B`, `-C`, `${CMAKE_CURRENT_SOURCE_DIR}`) in `ling` core (`Source/` or `cast/`).
- Hardcoding any language name, config filename, or module macro convention (`cLang`, `cLang.md`, `modules.md`, `MODULE_AVAILABLE_`, `BEGIN_*_MODULE_DECLARATION`, `END_*_MODULE_DECLARATION`) in `ling` core.
- Watching `Builds/`, build-artifact parent directories, or generated build subdirectories with `jam::FileWatcher`.
- Branching `libclang` or index memory architecture between macOS, Linux, and Windows.
- Gating semantic indexing behind editor `didOpen` (`hasOpenBuffer`), requiring Neovim to warm the index, or leaving MCP agents blocked on unstarted background indexing.
- Writing multi-gigabyte duplicated per-project symbol caches or flattening inherited completions into every derived class on disk.
- Leaving obsolete `.symbols` format files on disk across upgrades.
- Eagerly spawning `ling daemon` at `ling --mcp` startup before any tool call, auto-respawning a killed daemon in `ToolClient::connectionLost()`, or retaining an idle daemon for `60000` ms by default with zero clients.

## State Model

LING maintains four state layers inside the shared daemon:

| State Layer | Source of Truth | Persistence | Transitions |
|---|---|---|---|
| **Daemon Lifecycle** | Build-hash port file (`<cache>/<daemon name>.port`) | Ephemeral file in `~/.cache/ling` (`<userHomeDirectory>/.cache/ling` on all platforms) | `stopped` -> `starting` -> `listening` -> `stopping` (zero clients under default `timeout = 0`, declared idle timeout expiry, `ling --stop`, or executable mtime change) -> `stopped` (deletes port file) |
| **Workspace Discovery** | Project manifest file and language plugin `addUnits` output | In-memory `LINGModel` tree per `(manifest path, lane word)` | `empty` -> `validating` -> `units-loaded` (or `zero-units` -> `ling/noPort`, or `failed` with plugin error text) |
| **Unit Index Tier** | Content-addressed `.symbols` cache and `.swap` syntax cache | Read-only memory-mapped files on disk; rebuilt when content hash or mtime changes | `none` -> `parsing` -> `syntactic` -> `indexing` (triggered automatically) -> `semantic` (or `failed`, retried on next request) |
| **Connection Buffer Overlay** | Per-connection `didOpen` / `didChange` / `setBuffer` text | In-memory only, scoped to one client connection | `disk-backed` -> `overlay-active` -> `disk-backed` (on `didClose`, `removeBuffer`, or client disconnect) |

---

## Feature: Command Line Interface and Daemon Lifecycle

### End-User Flow (Happy Path)

1. User runs one `ling` command from a shell, editor, or MCP harness.
2. For `ling` or `ling --help`, LING prints the help guide and exits `0`.
3. For `ling --version`, LING prints `ling <version> (<commit>)` and exits `0`.
4. For `ling daemon`, LING checks `<cache>/<daemon name>.port`; if no daemon answers, LING binds a local TCP port, writes the port file, and listens until zero clients remain (default timeout `0` ms, or the manifest `## daemon` `timeout` when declared), `ling --stop` arrives, or the executable changes.
5. For `ling <manifest>` or `ling <operation> <manifest> ...`, the client connects to the running daemon for its build hash, starting one automatically if none answers. For `ling --mcp <manifest>`, the server starts without spawning a daemon and connects lazily on the first tool call.
6. When the `ling` executable changes on disk, the old daemon exits and removes its port file; the next client starts a daemon from the new executable.
7. For `ling --stop`, LING connects to the running daemon for its build hash, requests clean shutdown, removes its port file, and exits `0` (or exits `0` cleanly when no daemon runs).

**UI Display:** On an interactive terminal, `ling` clears the screen before printing help text.
**End-User Input:** Command-line arguments (`--help`, `--version`, `--build <folder>`, `--stop`, `daemon`, `--mcp <manifest> [--<word>]`, `<manifest> [--<word>]`, or `<operation> <manifest> [--<word>] <arguments>`).
**System Response:**
- Success: Help text (`--help`), `ling <version> (<commit>)` (`--version`), JSON-RPC 2.0 on stdout (CLI operation), or stdio protocol session (LSP/MCP). Exit code `0`.
- Failure: `ling: <argument>: <message>` on stderr. Exit code `1`.

### Edge Cases

- **Second daemon with same build hash:** User runs `ling daemon` while a daemon of the same build hash runs -> Second instance exits immediately with code `0`.
- **Bare manifest name in subdirectory:** User passes `project-info.md` from a nested subfolder -> LING walks up parent folders and selects the nearest parent holding `project-info.md`.
- **Manifest file absent in all ancestors:** No ancestor folder holds the named manifest -> LING opens the working folder as the workspace and queries each language plugin with zero toolchain rows.
- **Workspace idle expiration:** Last client disconnects from a workspace -> Workspace closes immediately under the default `timeout` (`0` ms), or after the manifest's declared `## daemon` `timeout`; daemon exits immediately after its last workspace closes with zero clients.
- **Executable replaced while running:** User rebuilds or installs a new `ling` binary -> Running daemon detects executable change, closes workspaces, deletes its port file, and exits cleanly.
- **Manual daemon stop or kill:** User runs `ling --stop` or terminates `ling daemon` -> Running daemon exits and deletes its port file; idle `ling --mcp` processes do not respawn `ling daemon` until a new tool call arrives.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Missing path argument | `"ling: <path>: not found"` | Prints to stderr and exits `1`. |
| Unknown flag or extra argument | `"ling: <arg>: unknown flag"` | Prints to stderr and exits `1`. |
| Daemon fails to start | `"ling: <arg>: daemon did not start"` | Prints to stderr and exits `1`. |
| Daemon socket closes mid-request | `"ling: <arg>: daemon connection lost"` | Prints to stderr and exits `1`. |
| Workspace has zero units | `"no daemon for manifest"` | Daemon sends `ling/noPort`; LSP returns `null`, MCP returns tool error, CLI prints `result: null` and exits `0`. |

### Acceptance Criteria

- [ ] `ling`, `ling --help`, and `ling --version` exit `0` with exact formatted output.
- [ ] Running `ling daemon` twice for the same build hash leaves one active daemon and exits the second with `0`.
- [ ] Replacing the `ling` executable causes the old daemon to exit and delete its port file cleanly.
- [ ] Disconnecting the last client exits `ling daemon` immediately by default (`timeout = 0`) with zero lingering background processes.
- [ ] Running `ling --stop` stops the running daemon cleanly and deletes its port file.
- [ ] All stderr failures follow `ling: <argument>: <message>` with exact strings from `cast/text.md`.

---

## Feature: Language-Agnostic Manifest and Build Discovery

### End-User Flow (Happy Path)

1. Daemon opens a workspace for `(manifest path, optional --<word> lane)`.
2. Core parses the Markdown manifest and resolves `@alias` cells against `## index` using generic path resolution.
3. Core validates generic table syntax: `## index`, `## root`, `## toolchain` (`command` and `flag` columns), `## daemon` (`timeout` non-negative integer and `coalesce` positive integer), `## source glob`, `## layout glob`, and `## binary`.
4. Core invokes each registered language plugin's `addUnits` callback with the raw `## toolchain` rows, the requested `--<word>` lane (empty if omitted), workspace paths, cache directory, and opaque configuration tables.
5. Each language plugin selects its active lane, reads its own user or repository configuration files, validates its own build artifacts, and emits compilation units, dependencies, prerequisites, and build-file paths via callbacks.
6. Built-in languages match files from `## source glob`, `## layout glob`, and `## binary` rows by lowercase extension.

**End-User Input:** Project manifest Markdown file and optional `--<word>` lane flag.
**System Response:**
- Success: Workspace populates `Id::files` with discovered compilation units and built-in language files.
- Failure: Validation error or plugin error text stored on workspace; affected requests return JSON-RPC error `-32803` with exact failure text.

### Edge Cases

- **Non-CMake/Non-Ninja project:** Manifest defines Cargo, Meson, Bazel, SwiftPM, Make, or custom toolchain rows -> Core passes rows verbatim to language plugins without rejecting commands or flags.
- **Directory workspace with no manifest:** No manifest exists in working directory or ancestors -> Core invokes each language plugin with zero toolchain rows; each plugin discovers units by its own language rules.
- **Unknown `--<word>` lane:** User passes `--<word>` that matches no `## toolchain` row -> Fails with `"<word>: toolchain argument not declared"`.
- **Plugin reports missing build:** Language plugin finds no build metadata for selected lane -> Plugin emits its failure message via `addMessage`; core attaches that message to the workspace while still indexing built-in glob files.
- **Invalid `## daemon` numbers:** `timeout` is negative or non-integer, or `coalesce` is zero, negative, or non-integer -> Validation rejects manifest before starting jobs.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Undeclared `@alias` in manifest | `"unknown index alias"` | Fails manifest validation; emits location and text. |
| Missing required column in `root`/`glob`/`binary` | `"pattern column not declared"` | Fails manifest validation; emits location and text. |
| Empty required cell in `root`/`glob`/`binary` | `"pattern value is empty"` | Fails manifest validation; emits location and text. |
| Missing `command` or `flag` column in `## toolchain` | `"toolchain column not declared"` | Fails manifest validation; emits location and text. |
| Undeclared `--<word>` argument | `"<word>: toolchain argument not declared"` | Rejects workspace lane; emits error. |
| Invalid `## daemon` `timeout` cell | `"daemon timeout must be a non-negative integer"` | Fails manifest validation. |
| Invalid `## daemon` `coalesce` cell | `"daemon coalesce must be a positive integer"` | Fails manifest validation. |
| Language plugin build-artifact failure | Plugin-supplied message via `addMessage` | Emits JSON-RPC `-32803` on queries requiring compiler units; glob units still load. |

### Acceptance Criteria

- [ ] `Source/` and runtime `cast/` specs (`cast/files.md`, `cast/identifiers.md`, `cast/scopes.md`, `cast/text.md`) in `ling` core contain zero references to `cmake`, `ninja`, `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `-B`, `-C`, `${CMAKE_CURRENT_SOURCE_DIR}`, `cLang`, `cLang.md`, `modules.md`, or `MODULE_AVAILABLE_`.
- [ ] Each language plugin owns lane auto-selection, build-artifact validation, and language-specific config files.
- [ ] Adding a new language or build system requires zero changes to `ling` core source files.
- [ ] Generic manifest validation rejects malformed tables with exact diagnostic strings.

---

## Feature: Built-In and Plugin Language System

### End-User Flow (Happy Path)

1. On startup, the daemon registers the six built-in languages (`md`, `mmd`, `json`, `css`, `xml`, `html`) from `cast/language.md`.
2. Daemon scans `~/.config/ling/language/` for every subfolder containing `construction.md`.
3. For each language folder, the daemon reads `## extensions` from `construction.md` and loads its compiled shared library (`build/liblanguage.dylib` on macOS, `build/liblanguage.so` on Linux, `build/language.dll` on Windows).
4. Daemon resolves `ling_get_language` and validates all required `LanguageEntry` entries.
5. When a user runs `ling --build <folder>`, LING invokes `cast` on the folder's `spell.md` to build the language library and exits with the exit code of `cast`.

**End-User Input:** Language folders in `~/.config/ling/language/<name>/` or `ling --build <folder>`.
**System Response:**
- Success: Language registers its file extensions, lexer tables, syntax builder, unit discovery, and semantic indexer.
- Failure: `"language library did not load"` or `"no extensions table in the construction file"`.

### Edge Cases

- **Missing `## extensions` table:** A `construction.md` lacks `## extensions` or leaves it empty -> Fails with `"no extensions table in the construction file"`.
- **Missing or broken shared library:** Library fails to open or omits a required `LanguageEntry` -> Reports `"language library did not load"`.
- **Unknown platform macro value in plugin config:** Platform cell is not `mac`, `windows`, or `linux` -> Reports `"unknown platform"`.
- **Carried plugin fallback:** When a packaged language plugin has no user-built library in `~/.config/ling/language/`, LING loads its carried library bundle without hardcoding language semantics into core.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Shared library fails to load or misses entry | `"language library did not load"` | Rejects language registration and emits error. |
| `construction.md` lacks `## extensions` | `"no extensions table in the construction file"` | Rejects language folder and emits error. |
| Unknown platform identifier | `"unknown platform"` | Reports validation error. |
| `ling --build <folder>` fails in `cast` | `cast` diagnostic output | Exits with the exact exit code returned by `cast`. |

### Acceptance Criteria

- [ ] Built-in languages (`md`, `mmd`, `json`, `css`, `xml`, `html`) parse declarations and references without compiler indexing.
- [ ] External language plugins load dynamically through `ling_get_language` on macOS, Linux, and Windows.
- [ ] `ling --build <folder>` compiles a language plugin through `cast` and propagates its exit code.

---

## Feature: Non-Locking File Watching and Staleness Detection

### End-User Flow (Happy Path)

1. Workspace registers file watches exclusively on declared source roots and source directories outside build output folders.
2. Daemon merges rapid edits to the same source file within the `## daemon` `coalesce` window (default `1000` ms) and schedules incremental re-parsing and re-indexing.
3. Daemon never registers any `jam::FileWatcher` watch on build directories (such as `Builds/`) or on `Id::buildFiles` parent directories.
4. When any request arrives, the daemon compares on-disk modification times of files and build artifacts in request scope against indexed timestamps and refreshes stale units before answering.
5. On Windows, if a watched directory is deleted externally, `jam::FileWatcher` closes the OS directory descriptor immediately on `ERROR_ACCESS_DENIED` or `ERROR_INVALID_HANDLE` and removes the dead watch entry.

**End-User Input:** File edits, clean builds (`rm -rf Builds`), or directory deletions while the daemon runs.
**System Response:**
- Success: External tools delete `Builds/` cleanly with zero sharing violations; changed source files re-index automatically; rebuilt build manifests refresh on demand.
- Failure: If a file changes mid-request before its syntax tree loads, returns JSON-RPC `-32801` with `"<path>: no current syntax tree - the file changed"`.

### Edge Cases

- **Full `Builds/` deletion during active LSP/MCP session on Windows:** User or script deletes `Builds/` while daemon is indexing or idle -> Deletion succeeds immediately with zero locked folders or delete-pending OS descriptors.
- **Watched source subfolder deleted externally on Windows:** User removes a source subdirectory -> `jam::FileWatcher` closes the OS descriptor at once; parent folder deletion succeeds immediately.
- **Build manifest regenerated after clean build:** User cleans and rebuilds project -> Next request detects updated build-artifact mtime on demand, re-runs `addUnits`, and indexes updated units.
- **Concurrent source mutation during query:** File changes on disk after request arrives and syntax tree is not resident -> Returns `-32801` `"<path>: no current syntax tree - the file changed"` so client retries cleanly.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Source file changes mid-request without resident syntax tree | `"<path>: no current syntax tree - the file changed"` | Returns JSON-RPC error `-32801`. |
| Syntax swap file damaged or missing | No user error | Re-parses file, writes valid swap file, and answers request. |
| Swap file cannot be written | `"swap file not written"` | Reports error; does not corrupt existing cache file. |

### Acceptance Criteria

- [ ] Deleting `Builds/` while the `ling` daemon is running succeeds on Windows, macOS, and Linux with zero locked files or folders.
- [ ] `LINGModel` registers zero watches on `Id::buildFiles` directories or build output folders.
- [ ] `jam_FileWatcher_windows.cpp` closes the OS directory descriptor and removes the watch source immediately when `ReadDirectoryChangesW` fails with `ERROR_ACCESS_DENIED` or `ERROR_INVALID_HANDLE`.
- [ ] Rebuilding after `rm -rf Builds` refreshes the daemon's unit list without restarting the daemon.

---

## Feature: Automatic Two-Tier Indexing Pipeline (Syntactic to Semantic)

### End-User Flow (Happy Path)

1. Workspace loads its unit list from language plugins and built-in glob tables.
2. Daemon queues syntactic `ParseJob`s for all workspace files so syntactic operations (`semanticTokens`, `selectionRange`, `textObject`, `switchSourceHeader`, `documentSymbol`) answer rapidly.
3. As soon as syntactic parsing completes for a discovered compilation unit (or immediately after `addJobs()` completes for units with valid compile arguments), the daemon automatically enqueues its semantic `IndexJob` in the background.
4. No editor `didOpen` (`hasOpenBuffer`), no Neovim session, and no prior query is required to trigger semantic indexing.
5. While background semantic indexing runs, any incoming LSP, MCP, or CLI query promotes its required units to the front of the job queue (`moveRequestJobsToFront()`) so live queries never wait behind unrelated background units.
6. When a source file changes on disk or in an editor buffer, the daemon re-parses the file and automatically schedules semantic re-indexing for affected units.

**End-User Input:** Opening a workspace via LSP, MCP (`ling --mcp`), or CLI.
**System Response:**
- Success: Syntactic results become available first; semantic symbols populate automatically across all units; LSP clients receive `ling/index` work-done progress (`Indexing` with `<done>/<total>`).
- Failure: Failed units record `"<path>: <message>"`; next request needing that unit retries it once before returning JSON-RPC `-32803`.

### Edge Cases

- **Cold workspace opened exclusively by an MCP agent (no Neovim):** Agent launches `ling --mcp project-info.md` and calls navigation or semantic tools -> Background semantic indexing starts immediately upon workspace attach; navigation queries answer immediately from `Tier::syntactic` while upgrading to `Tier::semantic` as each unit finishes, and semantic-only queries (`hover`, `completion`, `inlayHint`, `diagnostics`, `typeDefinition`, `codeAction`, `rename`) preempt only their target unit via `moveRequestJobsToFront()`.
- **Unit fails indexing transiently (e.g., header edit in progress):** Request needing that unit retries semantic indexing; if it succeeds, normal results return; if it fails again, returns `-32803` with one `<path>: <message>` line per failed unit.
- **Syntax-only operations during failed compile:** `switchSourceHeader`, `selectionRange`, `textObject`, `semanticTokens`, and `semanticTokensRange` succeed even while a compilation unit fails semantic indexing.
- **Unsaved editor buffer:** Client sends `didOpen`/`didChange` or `setBuffer` -> Overlay applies exclusively to that connection; disconnecting restores disk text and triggers re-parse and re-index.
- **Multi-platform `#if` branches:** Language plugins may emit symbols across inactive conditional regions using plugin-owned rules while core remains agnostic of `#if` syntax.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Syntax parse fails | `"file did not parse"` | Marks file parse failure and reports error. |
| Semantic unit index returns nonzero | `"unit index failed"` plus plugin cause via `addMessage` | Retries once on next request; returns JSON-RPC `-32803` with `<path>: <message>` if still failing. |
| Request targets file outside project | `"<path>: file outside the project"` | Returns JSON-RPC `-32803` on CLI/MCP; returns empty answer plus one `window/showMessage` on LSP open. |

### Acceptance Criteria

- [ ] Starting `ling --mcp <manifest>` with no editor open automatically runs syntactic parsing followed immediately by semantic indexing for every discovered compilation unit.
- [ ] Cold MCP tool calls (`goToDefinition`, `findReferences`, `impact`, `prepareCallHierarchy`, `workspaceSymbol`) succeed without opening Neovim.
- [ ] Incoming live queries preempt queued background semantic jobs and finish before unrelated units.
- [ ] All 25 operations obey their indexing scope in `cast/scopes.md` (`file`, `dependencies`, or `files`).

---

## Feature: Compact Cross-Project Shared Index Cache and Bounded Memory

### End-User Flow (Happy Path)

1. On workspace cache preparation, the daemon scans the cache directory and deletes obsolete `.symbols` files whose `formatVersion` does not match `currentFormatVersion`.
2. When semantic indexing finishes a unit, the daemon writes an immutable, content-addressed binary `.symbols` representation with explicit alignment padding and deterministic bytes.
3. Inherited class completions store compact `(derivedSymbol, baseSymbol)` base-class edges instead of copying base-class members into every derived class; `Query` traverses base edges at completion query time with cycle protection.
4. Module caches follow SSOT (module is module, project is project): each declared `## root` owns one shared `.symbols` cache directly under `<root>/.cache/ling/` with no `<projectName>` subfolder, and consumer projects index only their own files while referencing shared root caches via `isForeign` with zero duplication and zero copy.
5. Hover text avoids eager serialization of unused per-occurrence formatted markdown across every included header.
6. Daemon opens `.symbols` files via read-only `jam::MemoryMappedFile` on both macOS, Linux, and Windows with zero copies and validates all table bounds once inside `SymbolDocument::open()`.
7. Semantic indexing worker concurrency and idle memory stay bounded; idle workers release `libclang` and allocator memory back to the OS through one cross-platform strategy.

**End-User Input:** Indexing one or dozens of simultaneous projects (such as `jam`, `end`, `ling`, `saw`, `cast`, `tit`, `scout`, `whatdbg`).
**System Response:**
- Success: On-disk index cache stays a fraction of source size (never multi-gigabyte copies); daemon RSS stays bounded under load and drops when idle.
- Failure: Obsolete or corrupt swap files trigger transparent re-indexing or emit exact diagnostics (`"swap of another version: remove the swap folder and build again"`, `"swap record incomplete"`, `"swap file not written"`).

### Edge Cases

- **Upgrade from older `.symbols` format (e.g., v1 or v5 to current):** Daemon encounters old-version `.symbols` files -> Automatically purges obsolete files during cache preparation and writes current-version files.
- **20+ simultaneous projects sharing `jam` and `JUCE` headers:** Projects index concurrently -> Shared framework headers exist once in the content-addressed shared store instead of 20 full copies on disk.
- **Multiple inheritance or diamond inheritance in completions:** Derived class inherits from multiple or cyclic base paths -> Query traversal visits each base symbol at most once and emits deduplicated completions.
- **Corrupted `.symbols` file on disk:** `SymbolDocument::open()` rejects buffer in `isValidBuffer()` -> Daemon discards corrupt file, re-indexes unit cleanly, and replaces it atomically.
- **Idle daemon after indexing large PCH:** All clients become idle -> Daemon releases idle semantic-indexer memory back to the OS identically on macOS, Linux, and Windows.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Legacy `.symbols` format detected on startup | No user error | Automatically purges obsolete `.symbols` files during cache preparation. |
| Unsupported version during direct swap read | `"swap of another version: remove the swap folder and build again"` | Rejects invalid swap file. |
| Truncated or missing field in swap record | `"swap record incomplete"` | Rejects corrupt buffer and triggers rebuild. |
| Atomic swap write fails | `"swap file not written"` | Preserves previous file and reports failure. |

### Acceptance Criteria

- [ ] `SymbolDocument::open()` uses read-only `jam::MemoryMappedFile` identically on macOS, Linux, and Windows with zero platform branches.
- [ ] Inherited completions are stored as base-class edges and traversed at query time (zero flattened base-member duplication on disk).
- [ ] Shared framework and system headers deduplicate across simultaneous projects without per-project multi-hundred-MB duplication.
- [ ] Startup cache preparation automatically purges `.symbols` files from obsolete format versions.
- [ ] Total on-disk cache across a multi-project workspace (such as `jam` + `end` + `ling`) never exceeds source size by multiples (no multi-gigabyte bloat).
- [ ] Idle daemon memory reclamation uses one cross-platform mechanism with zero macOS-vs-Windows `libclang` branching.

---

## Feature: Language Server Protocol (LSP) Server

### End-User Flow (Happy Path)

1. Editor starts `ling <manifest> [--<word>]` over stdio.
2. Editor sends `initialize`; LING negotiates UTF-8 or UTF-16 position encoding (preferring UTF-8 when client advertises it) and returns server capabilities.
3. Editor sends `textDocument/didOpen`, `textDocument/didChange`, `textDocument/didClose`, and LSP requests (`definition`, `references`, `hover`, `documentSymbol`, `workspace/symbol`, `completion`, `implementation`, `prepareCallHierarchy`, `incomingCalls`, `outgoingCalls`, `switchSourceHeader`, `inlayHint`, `semanticTokens/full`, `semanticTokens/range`, `selectionRange`, `ling/textObject`, `documentHighlight`, `rename`, `codeAction`, `typeDefinition`).
4. Daemon pushes `textDocument/publishDiagnostics` and `$/progress` (`ling/index`, `Indexing`) notifications.
5. Editor sends `shutdown` then `exit`; server exits `0`.

**End-User Input:** JSON-RPC 2.0 LSP messages over stdio.
**System Response:**
- Success: Valid LSP JSON-RPC 2.0 responses and notifications using negotiated encoding; code actions use title `"apply fix-it"`.
- Failure: Standard JSON-RPC error codes (`-32002`, `-32600`, `-32601`, `-32801`, `-32803`).

### Edge Cases

- **Request before `initialize`:** Client sends an operation before `initialize` -> Returns JSON-RPC error `-32002`.
- **Request after `shutdown`:** Client sends an operation after `shutdown` -> Returns JSON-RPC error `-32600`.
- **Unknown LSP method:** Client sends an unsupported method name -> Returns JSON-RPC error `-32601`.
- **File outside project opened in editor:** Editor opens an external file -> Returns empty result and sends one `window/showMessage` containing `"<path>: file outside the project"`.
- **Daemon disconnects while editor runs:** Daemon restarts on binary update -> Server detects disconnect and reports error cleanly.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Request before `initialize` | JSON-RPC error `-32002` | Rejects request. |
| Request after `shutdown` | JSON-RPC error `-32600` | Rejects request. |
| Unknown method | JSON-RPC error `-32601` | Rejects request. |
| File outside project | `window/showMessage` `"<path>: file outside the project"` | Returns empty result for operation. |
| Failed unit or missing build | JSON-RPC error `-32803` with failure text | Reports exact plugin or unit error text. |

### Acceptance Criteria

- [ ] All 20+ LSP methods and notifications in `Source/HELP.md:229-255` return spec-compliant JSON-RPC 2.0 results.
- [ ] Position encoding negotiates UTF-8 when offered and falls back to UTF-16 otherwise.
- [ ] Unsaved buffer overlays stay isolated per connection and clear automatically on disconnect.
- [ ] Lifecycle error codes `-32002`, `-32600`, and `-32601` enforce strict protocol order.

---

## Feature: Model Context Protocol (MCP) Server

### End-User Flow (Happy Path)

1. AI agent harness starts `ling --mcp <manifest> [--<word>]` over stdio (MCP revision `2026-07-28`).
2. `ling --mcp` does not connect to or spawn `ling daemon` at startup; it connects lazily on the first tool call, opening the target workspace and triggering automatic syntactic and semantic indexing on demand.
3. Agent calls any of the 14 exposed MCP tools (`goToDefinition`, `findReferences`, `hover`, `completion`, `goToImplementation`, `prepareCallHierarchy`, `incomingCalls`, `outgoingCalls`, `impact`, `documentSymbol`, `switchSourceHeader`, `inlayHint`, `diagnostics`, `workspaceSymbol`).
4. For any tool call naming a file path, `ling --mcp` routes the request to the nearest ancestor folder above that file holding the manifest filename, opening that workspace automatically if not yet open; if no ancestor holds it, `ling --mcp` routes to the command-line manifest.
5. `workspaceSymbol` always routes to the command-line manifest.
6. `ling --mcp` runs until stdin closes and exits `0`.

**End-User Input:** MCP JSON-RPC tool calls over stdio.
**System Response:**
- Success: Structured MCP tool response containing semantic AST results.
- Failure: MCP tool error carrying exact error text (`"no daemon for manifest: <manifest>"`, `"<path>: file outside the project"`, or `"<path>: <message>"`).

### Edge Cases

- **Daemon stops or restarts mid-session (e.g., `ling --stop`, rebuild, or manual kill):** Running daemon exits -> `ling --mcp` fails in-flight requests with `"daemon connection lost"` and stays idle without respawning `ling daemon`; the next tool call connects to or starts the daemon on demand.
- **Cross-repo file query:** Agent started `ling --mcp project-info.md` in `ling` and queries a file in `../jam` -> `ling --mcp` discovers `jam/project-info.md`, opens its workspace, triggers automatic indexing, and answers from `jam`'s index.
- **Cold workspace query with zero editors open:** Agent queries immediately after harness startup -> Daemon promotes queried unit ahead of background indexing and returns semantic results without failing.
- **Zero-unit manifest:** Manifest yields zero indexable files -> Returns MCP tool error `"no daemon for manifest: <manifest>"`.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Manifest has zero indexable units | MCP tool error `"no daemon for manifest: <manifest>"` | Disconnects workspace and returns tool error. |
| File outside project | MCP tool error `"<path>: file outside the project"` | Returns tool error without blocking on full index. |
| Unit index or build failure | MCP tool error `"<path>: <message>"` | Returns exact failure text from plugin or unit. |
| Daemon connection lost | MCP tool error `"daemon connection lost"` | Fails in-flight requests and stays idle without auto-respawn; next tool call reconnects on demand. |

### Acceptance Criteria

- [ ] All 14 MCP tools in `Source/tools.json` return valid semantic results over MCP revision `2026-07-28`.
- [ ] Starting `ling --mcp` on a cold repository never requires opening Neovim before MCP tools succeed.
- [ ] Cross-repository file queries route automatically to the matching ancestor manifest workspace.
- [ ] Starting `ling --mcp` spawns zero daemon processes before the first tool call, never auto-respawns a killed daemon while idle, and exits `0` when stdin closes.

---

## Feature: Single-Shot CLI Query Operations

### End-User Flow (Happy Path)

1. User or script runs `ling <operation> <manifest> [--<word>] <arguments>` where `<operation>` is one of the 25 operation words (`goToDefinition`, `findReferences`, `hover`, `documentSymbol`, `workspaceSymbol`, `completion`, `goToImplementation`, `prepareCallHierarchy`, `incomingCalls`, `outgoingCalls`, `switchSourceHeader`, `inlayHint`, `diagnostics`, `publishDiagnostics`, `setBuffer`, `removeBuffer`, `semanticTokens`, `semanticTokensRange`, `selectionRange`, `textObject`, `documentHighlight`, `rename`, `codeAction`, `typeDefinition`, `impact`).
2. Position and range arguments accept 1-based line and column values; relative file paths resolve against the working folder.
3. Client sends the request to the shared daemon (starting it if absent).
4. Client prints one JSON-RPC 2.0 response (`"jsonrpc":"2.0"`, `"id":null`, `"result":...`) with 0-based positions to stdout and exits `0` (or `1` on error).

**End-User Input:** Operation word, manifest path, optional `--<word>`, and operation arguments (`file`, `position`, `range`, or `query`).
**System Response:**
- Success: Single JSON-RPC 2.0 object on stdout; exit code `0`.
- Failure: JSON-RPC error response or stderr diagnostic; exit code `1`.

### Edge Cases

- **`impact` fan-out bound:** Symbol has more than 64 2-hop callers or referencing declarations -> `affected` array holds the first `64` entries deterministically.
- **`publishDiagnostics` streaming:** User runs `ling publishDiagnostics ...` -> Emits diagnostic notifications continuously until terminated.
- **Zero-unit workspace:** Manifest yields zero units -> Prints JSON-RPC response with `"result":null` and exits `0`.
- **Windows CLI spawn latency vs daemon RPC latency:** Daemon query benchmarks isolate daemon RPC/MCP latency from OS process-spawn time (`CreateProcess`), while CLI startup carries its own platform-documented budget.

### Error Handling

| Error Condition | End-User Sees | System Action |
|---|---|---|
| Response contains JSON-RPC error | JSON-RPC error payload on stdout | Exits `1`. |
| Invalid arguments or missing manifest | `"ling: <arg>: <message>"` on stderr | Exits `1`. |
| File outside project | JSON-RPC error `-32803` `"<path>: file outside the project"` | Prints error response and exits `1`. |

### Acceptance Criteria

- [ ] All 25 operation words execute against the shared daemon and output valid JSON-RPC 2.0 with 0-based positions.
- [ ] `impact` returns deterministic 2-hop callers and referencing declarations capped at `64` entries.
- [ ] Daemon query latency benchmarks measure persistent RPC/MCP latency separately from OS process-spawn overhead.

---

## Success Criteria

An end-user can:
- [ ] Delete `Builds/` at any time on Windows, macOS, and Linux while `ling` is running with zero locked files or folders.
- [ ] Use `ling` with any language plugin and any build system (CMake, Ninja, Cargo, Meson, Make, custom) without modifying `ling` core.
- [ ] Start `ling --mcp <manifest>` in an AI agent harness on a cold repository and immediately query symbols without opening Neovim.
- [ ] Work across dozens of simultaneous projects sharing JAM and JUCE headers without generating multi-gigabyte duplicated index caches.
- [ ] Query any LSP method, MCP tool, or CLI operation from one shared daemon with deterministic, up-to-date semantic results.

The system:
- [ ] Contains zero CMake, Ninja, `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `cLang`, `cLang.md`, `modules.md`, or `MODULE_AVAILABLE_` coupling in `ling` core.
- [ ] Uses one cross-platform memory-mapping, caching, watching, and worker memory-reclamation architecture on macOS, Linux, and Windows.
- [ ] Automatically transitions every workspace from syntactic parsing to background semantic indexing with live-query preemption.
- [ ] Automatically purges obsolete `.symbols` format versions on cache preparation and keeps on-disk caches compact and bounded.
- [ ] Passes all conformance, lifecycle, manifest, carried-language, non-locking, and performance tests cleanly on macOS, Linux, and Windows.
