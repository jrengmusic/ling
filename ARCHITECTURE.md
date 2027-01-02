# LING - Architecture

**Status:** EVOLVING
**Last Updated:** 2027-01-02
**Version:** 0.0.1

## Document Scope

This document maps the implemented codebase of `ling` (`D:/Poems/dev/ling`).
The codebase is the single source of truth.
SSOT order is codebase, then `ARCHITECTURE.md`, then `SPEC.md`.
When this document differs from the code, this document is wrong.

## Project Overview

`ling` is a language-agnostic LSP server, MCP server, shared indexer daemon, and CLI tool (`AGENTS.md:6`).
Core code uses C++17 and links JAM modules only (`project-info.md:52`, `project-info.md:96-105`).
Compiler front-ends load only inside external shared language libraries behind `jam::LanguageInterface` (`SPEC.md:13`, `D:/Poems/dev/jam/jam_syntax_tree/document/jam_LanguageInterface.h:68-193`).
Build lanes and generated vocabulary tables are driven by `cast` (`project-info.md:202-234`, `cast/spell.md:70-115`).

## Module Structure

| Module | Location | Responsibility | Dependencies |
| --- | --- | --- | --- |
| Application Entry | `Source/Main.cpp:254-526` | Dispatches CLI commands, `--stop`, `--mcp`, `--build`, `--index-worker:`, and LSP relay after switching long-lived processes to `jam::File::getTempDirectory()`. | `Server`, `Relay`, `ToolRelay`, `Operation`, `IndexWorker`, `LINGModel`, `jam_events` |
| Shared Daemon | `Source/Server.h:46-251`, `Source/Server.cpp:1-299`, `Source/Connection.cpp:36-74` | Owns TCP listener, `Workspace` table, `Connection` ownership, and `jam::DaemonServer` lock, port-file, idle-drain, and executable-watch lifecycle. | `LINGModel`, `Processor`, `Manifest`, `Query`, `Connection`, `jam_events` |
| Workspace Model | `Source/LINGModel.cpp:20-546` | Holds all workspace state in `jam::Properties` and `jam::Parameters`, source-only watches, and cache paths. | `jam_data_structures`, `jam_core`, `SymbolDocument` |
| Manifest & Validation | `Source/Manifest.h:34-177`, `Source/Manifest.cpp:41-274`, `Source/Validator.cpp:1-150` | Loads Markdown manifests or directory workspaces on a worker thread and validates generic table structure. | `LINGModel`, `jam_markdown` |
| Processing Engine | `Source/Processor.h:104-978`, `Source/Processor.cpp:75-2203` | Runs unit discovery, syntax parse jobs, automatic semantic indexing dispatch, and query routing. | `LINGModel`, `Index`, `Query`, `IndexCoordinator`, `Language` |
| Isolated Semantic Workers | `Source/IndexCoordinator.h:6-72`, `Source/IndexCoordinator.cpp:1-300`, `Source/IndexWorker.h:9-76`, `Source/IndexWorker.cpp:1-436` | Spawns on-demand child worker processes over `jam::NamedPipe` and reclaims idle workers after `2000 ms`. | `jam_events`, `LibraryLanguage`, `Processor`, `SymbolDocument` |
| Binary Index & Query | `Source/SymbolDocument.h:37-1043`, `Source/SymbolDocument.cpp:1-1230`, `Source/Index.h:955-975`, `Source/Index.cpp:929-1002`, `Source/Query.h:1692-1702`, `Source/Query.cpp:1-1653` | Stores v7 read-only memory-mapped symbol documents with `BaseEdge` inheritance and answers LSP/MCP queries. | `jam_core`, `jam_fuzzy`, `Language` |
| Language Front-End Bridge | `Source/BuiltInLanguage.h:290-300`, `Source/LibraryLanguage.cpp:85-140` | Wraps built-in JAM syntax languages and dynamically loaded shared language plugins. | `jam_syntax_tree`, `SymbolDocument` |
| Client & MCP Relay | `Source/Client.h:50-236`, `Source/Client.cpp:20-53`, `Source/ToolClient.h:22-100`, `Source/ToolClient.cpp:1-94`, `Source/ToolRelay.cpp:25-96`, `Source/Relay.cpp:76-78,319-340`, `Source/Operation.h:29-79`, `Source/Operation.cpp:1-74` | Connects CLI, LSP, and lazy MCP stdio relays to the shared daemon via `jam::DaemonClient` while preserving launch `workingDirectory` for relative paths. | `LINGModel`, `Query`, `jam_events`, `jam_model_context_protocol` |
| Language Core Facade | `language/core/project-info.md:32-41`, `language/core/cast/core.cast:277-309,839-921` | Exposes ABI-stable C++ wrappers over `jam_core`, `jam_document`, `jam_web`, and `jam_markdown` for plugins. | `jam_core`, `jam_document`, `jam_web`, `jam_markdown` |
| C/C++ Plugin (`cLang`) | `language/cLang/cast/language.cast:1-9001`, `language/cLang/cast/construction.md:385-630` | Owns `compile_commands.json`, `.ninja_deps`, `.ninja_log`, `cLang.md`, `modules.md`, and `libclang` AST passes. | `languageCore`, `jam_LanguageInterface.h` |

## Layer Separation Rules

| Caller | Target | Allowed | Forbidden | Citation |
| --- | --- | --- | --- | --- |
| Core (`Source/`) | Language plugins | Calls through `jam::LanguageInterface` callbacks and `Language` base class. | Hardcoding CMake, Ninja, `cLang`, `cLang.md`, or `modules.md`. | `SPEC.md:17,29`, `Source/Processor.cpp:1946-1960` |
| `Processor` | `IndexWorker` | Sends serialized `jam::Properties` `Id::request` via `IndexCoordinator`. | Linking or invoking `libclang` inside the daemon process. | `Source/IndexCoordinator.cpp:117-155`, `Source/IndexWorker.cpp:386-400` |
| `LINGModel` | `jam::FileWatcher` | Watches declared `## root` source directories and `Id::language` directories. | Watching `Builds/` or `Id::buildFiles` parent directories. | `Source/LINGModel.cpp:26-72` |
| `ToolRelay` / `ToolClient` | `Server` | Connects lazily on the first tool call (`requests.getNumChildren() == 1`). | Spawning daemon at startup or reconnecting inside `connectionLost()`. | `Source/ToolClient.cpp:11-17,64-70`, `Source/ToolRelay.cpp:43-59` |
| `InterprocessConnection` | `InterprocessTransport` | Reads frame status from transport return value (`0` timeout, `< 0` disconnect). | Inspecting `transport->getPipe()` to branch socket vs pipe policy. | `D:/Poems/dev/jam/jam_events/interprocess/jam_InterprocessTransport.cpp:129-141`, `D:/Poems/dev/jam/jam_events/interprocess/jam_InterprocessConnection.cpp:172-186` |

## Design Patterns in Use

### Lock-Free `jam::Parameters::Attachment` Reactive Wiring
- **Used for:** Delivering asynchronous worker/model updates to the message thread without polling or 120 Hz UI throttle (`MANIFESTO.md` E).
- **Location:** `Source/Server.cpp:6-7`, `D:/Poems/dev/jam/jam_model_context_protocol/server/jam_ModelContextServer.cpp:11-12`, `D:/Poems/dev/jam/jam_model_context_protocol/client/jam_ModelContextClient.h:188-210`.
- **Real code (`Source/Server.cpp:6-7`):**
  ```cpp
  , message { model.getParameters(), jam::Identifier::toType (Id::overlay), Id::message, [this] (const jam::PropertyValue& text) { onMessageChanged (text); } }
  , progress { model.getParameters(), jam::Identifier::toType (Id::overlay), Id::numPendingJobs, [this] (const jam::PropertyValue& pendingValue) { onProgressChanged (pendingValue); } }
  ```
- **Key insight:** Attachments dispatch directly on parameter change without waiting for `jam::Model`'s flush timer.

### `jam::ThreadPoolJobs<Job>` Keyed Background Jobs
- **Used for:** Owning cancellable background jobs by integer row key with message-thread harvest (`MANIFESTO.md` B).
- **Location:** `Source/Manifest.h:171`, `Source/Processor.h:961,963`, `Source/IndexWorker.h:73`.
- **Real code (`Source/IndexWorker.cpp:398`):**
  ```cpp
  jobs.setJob (pool, workerJobRow, std::make_unique<WorkerJob> (*this, tree, std::move (language)));
  ```
- **Key insight:** Ownership stays inside `std::unique_ptr` with zero raw `new` or manual deletion.

### `jam::Function::Map` Direct Table Dispatch
- **Used for:** Replacing >3-branch imperative command chains with O(1) lookup tables (`MANIFESTO.md` L).
- **Location:** `Source/Server.cpp:245-273`, `Source/Connection.cpp:39-63`, `Source/Processor.cpp:199-210`.
- **Real code (`Source/Connection.cpp:68-71`):**
  ```cpp
  if (handlers.contains (type))
      handlers.get (type, *this, tree);
  else
      state.appendChild (tree);
  ```
- **Key insight:** Adding a message type adds one map entry without modifying control flow.

### Zero-Copy `jam::Properties` IPC Trees
- **Used for:** Carrying requests, cancellations, and results across sockets and named pipes with zero fake-carrier structs (`MANIFESTO.md` E).
- **Location:** `Source/Connection.cpp:65`, `Source/IndexCoordinator.cpp:121-124,267`, `Source/IndexWorker.cpp:388,413`.
- **Real code (`Source/IndexCoordinator.cpp:267`):**
  ```cpp
  const auto tree { jam::Properties::readFromData (message.getData(), message.getSize()) };
  ```
- **Key insight:** Wire format and in-memory Model value tree share one representation.

## Interface Contracts

### `jam::LanguageInterface` Plugin ABI
- **Between:** `ling` core (`Processor`, `IndexWorker`, `LibraryLanguage`) and compiled language shared libraries (`cLang`).
- **Call sites:** `Source/IndexWorker.cpp:91-100,263-279`, `Source/LibraryLanguage.cpp:100-139`.
- **Signature:** `LanguageAddUnits` and `LanguageIndex` with `LanguageCallbacks` (`D:/Poems/dev/jam/jam_syntax_tree/document/jam_LanguageInterface.h:68-193`).
- **Preconditions:** Plugin exports `ling_get_language` resolving all required `LanguageEntry` pointers.
- **Postconditions:** Zero return indicates valid emission via callbacks; nonzero return supplies cause via `addMessage`.
- **Concurrency:** `LanguageIndex` runs inside an isolated `IndexWorker` child process on its worker pool thread.

### `IndexCoordinator` <-> `IndexWorker` Pipe Protocol
- **Between:** `Processor` (`IndexCoordinator`) and `ling --indexWorker:<uid>` (`IndexWorker`).
- **Call sites:** `Source/IndexCoordinator.cpp:117-155,233-281`, `Source/IndexWorker.cpp:381-416`.
- **Preconditions:** Worker sends `Id::indexWorker` handshake from `handleConnectionMade()` before coordinator sends `Id::request`.
- **Postconditions:** Worker replies with `Id::result` carrying `Id::swap` path (disk `.symbols`) or `Id::result` shared `MemoryBlock` (overlay buffers), or `Id::cancel` / `Id::message`.
- **Errors:** Disconnected worker triggers `handleSlotDisconnected()`, emits `failUnitIndex` for its active job, and retires the slot.
- **Concurrency:** Pipe reads run on `InterprocessConnection` reader thread; coordinator callbacks and `WorkerJob` harvest run on the message thread.

### `SymbolDocument` v7 Binary Cache
- **Between:** `IndexWorker` / `Processor` (`Builder`) and `Index` / `Query` (`open`, `read`).
- **Call sites:** `Source/IndexWorker.cpp:137-159`, `Source/Processor.cpp:1284,1473,1781,1790`, `Source/SymbolDocument.cpp:916-946,1072-1086`.
- **Preconditions:** Buffer passes `isValidBuffer()` verifying magic, `formatVersion == 7`, all 13 `*Padding == 0`, section bounds, hash, `languageHash`, and `family`.
- **Postconditions:** `open()` maps `.symbols` read-only via `jam::MemoryMappedFile`; `read()` retains `std::shared_ptr<const jam::MemoryBlock>` with zero byte copy.

## Data Flow

### Workspace Discovery to Background Semantic Indexing
- **Trigger:** Client attaches to a `(manifest, toolchainArgument)` workspace (`Source/Server.cpp:185-196`).
- **Path:** `Manifest::ManifestJob` parses manifest (`Source/Manifest.cpp:95-117`) -> `LINGModel` updates `Id::toolchain` and `Id::roots` -> `Processor::UnitsJob` invokes plugin `addUnits` -> `LINGModel::PropertiesListener::childAdded` registers source-only folder watches (`Source/LINGModel.cpp:26-72`) -> `Processor` runs `ParseJob`s -> `Processor::addIndexJob()` checks warm `.symbols` cache or queues cold rows in `pendingIndexRows` (`Source/Processor.cpp:1268-1300`) -> `Processor::addIndexJobs()` builds `Id::request` once at dispatch time and submits to `IndexCoordinator` (`Source/Processor.cpp:1464-1502`).
- **Transformations:** `-o` / `/Fo` flags are stripped from `unitArguments` in `cLang` (`language/cLang/cast/language.cast:4517-4520`) so shared modules hash identically across projects.
- **Failure modes:** Missing build artifacts emit plugin diagnostic via `Id::message`; failed units retry on next request.

### Lazy MCP Query Execution
- **Trigger:** Agent sends MCP `tools/call` over stdio to `ling --mcp <manifest>`.
- **Path:** `jam::ModelContextServer` `numMessagesAttachment` drains stdio (`D:/Poems/dev/jam/jam_model_context_protocol/server/jam_ModelContextServer.cpp:11-12,277`) -> `ToolRelay` resolves manifest workspace -> `ToolClient::addRequest()` connects lazily when `requests.getNumChildren() == 1` (`Source/ToolClient.cpp:11-17`) -> `Server` routes request to `Workspace` `Processor` -> `Query` writes JSON-RPC response -> `ToolClient::handleReply()` returns MCP tool response (`Source/ToolClient.cpp:43-62`).
- **Failure modes:** Daemon stop or crash invokes `ToolClient::connectionLost()`, failing all `pendingRequests` with `failDaemonLost` without auto-respawning (`Source/ToolClient.cpp:64-70`).

## State Management

- **Owner:** `LINGModel` (`Source/LINGModel.cpp:74-90`) holds all persistent workspace state (`Id::files`, `Id::roots`, `Id::connections`, `Id::buffers`, `Id::config`, `Id::buildFiles`, `Id::overlay` `numJobs`/`numPendingJobs`/`message`).
- **Persistence:** Ephemeral daemon port file in `<userHomeDirectory>/.cache/ling/<daemon>.port` managed by `jam::DaemonServer` (`Source/Server.cpp:135-138`); content-addressed `.swap` and v7 `.symbols` caches stored flat under each declared `<root>/.cache/ling/` (`Source/LINGModel.cpp:256-271`, `Source/LINGModel.cpp:412-446`).
- **Who mutates:** Message-thread handlers in `Manifest`, `Processor`, and `Server::Workspace`.
- **Propagation:** `jam::Properties::Listener` (`LINGModel`, `Processor`, `Server::Workspace`) and `jam::Parameters::Attachment` (`Server::Workspace`, `ModelContextServer`).
- **Concurrency:** Model mutations happen exclusively on the message thread; cross-process cache cleanup uses RAII `jam::InterProcessLock` in `applyWithCacheLock` (`Source/LINGModel.cpp:307-315`).

## Threading Model

- **Message thread:** Runs `Server`, `Connection`, `LINGModel`, `Manifest::handleAsyncUpdate`, `Processor`, `IndexCoordinator`, `Query`, `ToolRelay`, and `IndexWorker::handleAsyncUpdate`.
- **Socket accept thread:** `InterprocessConnectionServer::acceptLoop()` calls `Server::createConnectionObject()`, which moves `std::unique_ptr<Connection>` into `pendingConnections` under `pendingLock` and calls thread-safe `triggerAsyncUpdate()` (`Source/Server.cpp:140-183`).
- **IPC reader threads:** `InterprocessConnection::ReaderThread` polls socket or `NamedPipe` and posts decoded frames via `AsyncUpdater` (`D:/Poems/dev/jam/jam_events/interprocess/jam_InterprocessConnection.cpp:155-187`).
- **Daemon worker pool:** Shared `jam::ThreadPool` in `Server` runs `UnitsJob`, `ParseJob`, and `FileTimesJob` (`Source/Server.h:244`, `Source/Processor.cpp:1495-1516`).
- **Worker child process thread:** Each `IndexWorker` runs a 1-thread `jam::ThreadPool` configured with `Processor::getPoolOptions (1)` (`Source/IndexWorker.cpp:370-373`).

## Dependency Graph

```mermaid
flowchart TD
    Main["Main"] --> Server["Server"]
    Main --> Relay["Relay / ToolRelay / Operation"]
    Main --> IndexWorker["IndexWorker"]
    Server --> Workspace["Server::Workspace"]
    Workspace --> LINGModel["LINGModel"]
    Workspace --> Manifest["Manifest"]
    Workspace --> Processor["Processor"]
    Processor --> Index["Index"]
    Processor --> Query["Query"]
    Processor --> IndexCoordinator["IndexCoordinator"]
    Index --> SymbolDocument["SymbolDocument"]
    Query --> Index
    IndexCoordinator -. NamedPipe IPC .-> IndexWorker
    IndexWorker --> LibraryLanguage["LibraryLanguage"]
    IndexWorker --> SymbolDocument
    LibraryLanguage -. DynamicLibrary ABI .-> cLang["cLang Plugin"]
    cLang --> languageCore["languageCore"]
```

- **Allowed:** Top-down ownership from `Main` -> `Server` -> `Workspace` -> `Processor` -> `Index`/`Query`/`IndexCoordinator`; plugin calls only across `jam::LanguageInterface`.
- **Forbidden:** Core `Source/` depending on `cLang`, CMake, Ninja, or `libclang`; `Index` or `Query` mutating `LINGModel`.
- **Violation detection:** `cast cast/spell.md --no-sign` enforces link isolation because `ling` links zero plugin or `libclang` targets (`project-info.md:91-105`).

## File Structure

- `Source/`: Core C++17 daemon, client relays, query engine, and binary symbol store. One class per header/source pair (`CODING.md`).
- `Source/generated/`: Cast-generated identifiers, file names, LSP tables, text diagnostics, and scope maps (`cast/scopes.md`).
- `cast/`: Codegen tables (`identifiers.md`, `scopes.md`, `files.md`, `text.md`, `lsp.md`, `language.md`) and `spell.md`/`cmake.cast`.
- `language/core/`: Static `languageCore` wrapper library exposing JAM containers, Markdown, and JSON to language plugins.
- `language/cLang/`: Carried C/C++ language plugin source (`language.cast`, `construction.md`, `cmake.cast`, `spell.md`).
- `test/`: Bun conformance, manifest, toolchain-lane, lifecycle, cache, on-demand, inheritance, and performance suites.

## Key Design Decisions

- **Language-agnostic core:** ARCHITECT ruled *"ling is language agnostic"* and *"hardcode compile_commands.json ninja on ling engine? ALSO FUCKING WRONG"*. All build-tool and C++ logic lives in `language/cLang/cast/language.cast`, while `Source/` uses generic `jam::LanguageInterface` callbacks.
- **Zero build-directory watching:** ARCHITECT ruled *"why hold Builds? Builds is not source code, what to index?"* and *"how are we supposed to clean build, when the build path locked by lsp?"*. `LINGModel` watches declared `## root` source folders only and excludes `Id::buildFiles` parents (`Source/LINGModel.cpp:26-64`), while `jam_FileWatcher_windows.cpp` releases dead directory handles immediately.
- **SSOT shared root caches:** ARCHITECT ruled *"module is module, project is project. module cache shared"* and *"SSOT, no duplication, no copy"*. `.symbols` caches live flat under `<root>/.cache/ling/` (`Source/LINGModel.cpp:256-264`), `cLang` strips `-o`/`/Fo` from hashed compile arguments (`language/cLang/cast/language.cast:4517-4520`), and v7 `SymbolDocument` stores normalized `BaseEdge` rows instead of flattened inherited completions (`Source/SymbolDocument.h:94-96`).
- **Automatic syntactic-to-semantic indexing:** ARCHITECT ruled *"why not syntactic index building instantly also trigger immediately semantic index building? so when agents call from harness, it MUST NEVER FAILED"*. `Processor` schedules semantic indexing automatically without requiring editor `didOpen` (`Source/Processor.cpp:1268-1300`).
- **On-demand daemon and isolated workers:** ARCHITECT ruled *"why i still need manually killed ling instances related to ling?"*. `LINGModel::defaultTimeoutMs` defaults to `0`, `jam::DaemonServer` drains and unlinks `.port` (`Source/Server.cpp:109-121`), `ling --stop` stops the daemon (`Source/Main.cpp:385-414`), `ToolClient` connects lazily without auto-respawn (`Source/ToolClient.cpp:11-17,64-70`), and `IndexCoordinator` exits idle `IndexWorker` children after `2000 ms` (`Source/IndexCoordinator.h:12`, `Source/IndexCoordinator.cpp:205-214`).
- **Scope vocabulary naming:** ARCHITECT ruled on `readiness.md`: *"i dont like the name. it's vague. it violates NAMES"*. The table is `cast/scopes.md` generating `map::Scopes`, matching `Processor::getScope` (`Source/Processor.cpp:342-357`).

## Anti-Patterns Avoided

- **Watching build output folders:** Causes Windows sharing violations blocking `rm -rf Builds`. Avoided by excluding `Id::buildFiles` parent directories in `Source/LINGModel.cpp:42-64`.
- **Flattening inherited completions per derived class:** Multiplies disk cache size across framework headers. Avoided by storing direct `BaseEdge` edges (`language/cLang/cast/language.cast:6310-6321`) and traversing them at query time (`Source/Query.cpp:888-915`).
- **Throttled `Properties::Listener` on MCP stdio:** Adds a `15.625 ms` Windows timer floor per MCP message. Avoided by using `jam::Parameters::Attachment` in `jam_ModelContextServer.cpp:11-12`.
- **Fake-carrier structs across IPC hops:** Duplicates `jam::Properties` fields and copies owned/foreign path sets per queued job. Avoided by passing `jam::Properties` directly and queuing row indices in `pendingIndexRows` (`Source/Processor.h:962`, `Source/IndexCoordinator.cpp:117-155`).

## Extension Points

- **Adding a new language plugin:**
  1. Create a language folder under `~/.config/ling/language/<name>/` with `construction.md` (`## extensions`), `spell.md`, and `language.cast` (`Source/HELP.md:360-363`).
  2. Export `ling_get_language` implementing `jam::LanguageInterface` (`D:/Poems/dev/jam/jam_syntax_tree/document/jam_LanguageInterface.h:68-193`).
  3. Build with `ling --build <folder>` (`Source/Main.cpp:376-383`). Zero changes to `ling` core are required (`SPEC.md:158`).
- **Adding a new manifest config table for a plugin:**
  1. Add any non-core Markdown table to `project-info.md`.
  2. `Manifest::addConfigRows()` forwards non-core tables generically (`Source/Manifest.cpp:255-274`).
  3. The language plugin reads and validates its rows inside `addUnits`.

## Known Limitations

- **Parity baseline test (`test/parity.test.ts`):** Requires an external baseline binary at `D:/Poems/dev/jam/cli-backup/ling.exe` to execute; skipped when that external binary is absent.
- **Linux runtime verification:** Linux CMake, `dlfcn.h`, `NamedPipe` self-pipe wake, and `libclang.so` paths are implemented and statically verified, but runtime tests execute on Windows and macOS hosts.

## Glossary

| Term | Definition |
| --- | --- |
| Scope | Indexing breadth required by an operation (`Id::file`, `Id::dependencies`, or `Id::files`) defined in `cast/scopes.md`. |
| Swap File | Content-addressed binary cache file on disk (`.swap` for syntax `jam::Document`, `.symbols` for `SymbolDocument`). |
| `BaseEdge` | Direct `(derivedSymbol, baseSymbol)` inheritance link stored in v7 `SymbolDocument` and traversed in `Query`. |
| `IndexWorker` | On-demand child process hosting `libclang` so semantic indexing memory returns to the OS on idle exit. |
| Lane | Named build configuration column in `## toolchain` selected by `--<word>` or newest `.ninja_log`. |

## Open Questions

None.
