# PLAN: ling JUCE-Free Cutover and Declared MCP Guidance

**RFC:** `RFC-mcp-usage-guidance.md` (consumed in Part F / Step 36.2); Grand Scheme Stage 6 (`jam/PLAN-jam-clean-room-juce.md:53,1287-1348`)
**Date:** 2026-12-20
**BLESSED Compliance:** verified

## Overview

This plan detaches `ling` and its carried language libraries from JUCE across Parts A through F. It removes hardcoded framework names from `ling` via the `## root` manifest table (`R25`) and drops `user` from framework folder names across `dev/`. Part F folds in `RFC-mcp-usage-guidance.md` so `ling --mcp` declares server `instructions` and tool-trigger descriptions while remaining lazy loaded.

## Status (2026-12-22)

This section gives the state of the work. The steps below stay as ARCHITECT locked them.

| Part / Gate | State | Evidence |
|---|---|---|
| Parts A, B, C | Done on macOS | `carol/SPRINT-LOG.md` Sprint 27, commit `74fd354` |
| Part D (Step 36.1a) | Done on macOS. `cast` is not committed | `git-status` of `cast` |
| Part E (Step 36.1b) | Done. `scout` and `end` are not committed | `git-status` of `scout` and `end` |
| Part F (Step 36.2) | Done on macOS | `Source/HELP.md`, `cast/tools.cast`, `Source/tools.json` |
| G1 | Done | Two recordings of the JUCE build are identical |
| G3 | Done. `cast/` keeps the `CAST_` variables that the locked rename uses (`CAST_MODULE_PATH`) | `cast/cmake.cast` |
| G4 | Done | Debug: 44 pass, 0 fail. Parity passes. `--profile` builds clean |
| G5 | Done. ARCHITECT accepted the runtime: "as long it's stable, reliable for AGENTS to explore according to protocol, acceptable for now". Later runtime work is iteration | Sprint 27 |
| G6 | Done | Release: 44 pass, 0 fail, with no banner stripping |
| G7 | Done. ARCHITECT installed the signed Release | `ling 0.0.1 (74fd354)`, SHA-256 `28fcbf05e36d741b04545467d1e44a8cf5768eaeb4a96bed029ac32f35a930a9` |
| G8 | Done for the installed binary: 44 pass, 0 fail, and parity passes. A live MCP session gives correct answers. Open: the `caroline` daemon and older sessions run the old build until they restart | `~/.local/bin/ling` |
| Windows | Open: no build ran | — |

Differences from the locked steps:

1. Parts D, E and F ran before Gate G8. The steps place them after it.
2. The sprint added work that no step names. The first JUCE-free build was slower than the JUCE build, so `jam_CodecDeflate`, the index order in `Processor`, the document load in `Index`, and the file cache of the C++ library changed.
3. `kuassa/user_modules` was test data only. The KANJUT sync stays in Stage 13. ARCHITECT stopped more index runs on it. Its last parity run passed before the final Release build.
4. The sprint shares `jam` with the `eve` session (Stage 8). `jam` `0e07d4861` holds the work of both.
## Stage Metadata and Grand Scheme Reconciliation

### 1. Origin
- **Stage:** Stage 6 — `ling` (`jam/PLAN-jam-clean-room-juce.md:53,1287-1348`; `jam/TODO-jam-clean-room-juce.md:103,172-182`).
- **Parts:** Split from two parts (`A`, `B`) into six parts (`A` through `F`) under the 36-file `@Auditor` ceiling (`jam/PLAN-jam-clean-room-juce.md:67`).
- **Steps:** `36.0` (Bun suite + G1), `32.1` (Layer 5 `jam_core` thread stack), `35a` (leaf/language sources), `34` (state), `35b` (engine/protocol sources), `35.1a` (`## root` engine), `32` (`jam_profiler` compile), `33` (tables + `language/core`), `35.1b` (`## root` manifests), `36` (G3–G8 cutover), `36.1a` / `36.1b` (drop `user`), `36.2` (declared MCP guidance).
- **Contract Rows Used:** Table P rows `P1`, `P2`, `P3`, `P4`, `P6`, `P8`, `P9`, `P10`, `P11`, `P12`, `P13`, `P15`, `P16`; Table T rows `T1`, `T2`, `T3`, `T4`, `T7`, `T8`, `T9`, `T12`, `T13`, `T14`, `T15`, `T17`; Table D row `D5`; Table R row `R25`; Rulings `13`, `18`, `20`, `22`, `24`, `25`, `27`, `30`.

### 2. Difference (Code vs. Grand Scheme)
1. **Missing Capability in `jam_core` (Gap Rule, `jam/PLAN-jam-clean-room-juce.md:79-91`):** `Processor.cpp:10-17` sets `workerStackSizeBytes { 8 << 20 }` (`8 MiB`) on worker threads so `libclang` AST recursion does not overflow macOS 512 KiB default secondary pthread stacks. `jam::Thread` wraps `std::thread` (`jam_Thread.h:188`), which cannot set thread stack size and breaks Table P row `P12`. `jam::ThreadPool` defines `ThreadPoolOptions` (`jam_ThreadPool.h:169-179`) without `Options` builders or a `ThreadPool (const Options&)` constructor. Step `32.1` fixes both at the owner in `jam_core`.
2. **Superseded `jam_cryptography` Note in Step 34 (`jam/PLAN-jam-clean-room-juce.md:1301` vs. `:1315`):** Step 34 states that `LINGModel.cpp:158` moves to `Codec::Sha256` and links `jam_cryptography`. `LINGModel.cpp:158` lives inside `LINGModel::getPatchedDirectory` (`LINGModel.cpp:141-165`), which Step `35.1` deletes. Every remaining hash in `ling` uses `jam::Wyhash` (`LINGModel.cpp:45,56,200`, `Processor.cpp:98,800,979`, `LibraryLanguage.cpp:90`). Under MANIFESTO **L** (YAGNI), `ling` deletes `getPatchedDirectory` and does not link `jam_cryptography`.
3. **Part Count Under the 36-File Rule (`jam/PLAN-jam-clean-room-juce.md:53,67`):** Stage 6 touches 43 C++ files in `ling/Source/`, `help/HelpFrames.cpp`, `cast/source.cast`, `language/core`, Bun conformance tests, `## root` manifests across `dev/`, and `@module-path` renames across `dev/`. Splitting at object-family boundaries produces Parts `A` (`34` files), `B` (`30` files), `C` (`31` files), `D` (`26` files), `E` (`35` files), and `F` (`5` files; `Source/tools.json` is `cast`-generated).

### 3. Fresh Reads
- **Contract:** `MANIFESTO.md`, `CODING.md`, `NAMES.md`, `CAROL.md` (`user:telecaster` `references/contract/*`).
- **Grand Scheme & RFC:** `jam/PLAN-jam-clean-room-juce.md:50-435,725-810,1285-1355`, `jam/TODO-jam-clean-room-juce.md:1-443`, `ling/RFC-mcp-usage-guidance.md:1-150`.
- **JUCE Reference Headers & Native Sources:** `juce_ValueTree.h:40-150`, `juce_Thread.h:55-145,200-310`, `juce_Thread.cpp:1-120`, `juce_Threads_mac.mm:1-140`, `juce_Threads_windows.cpp:1-140`, `juce_ThreadPool.h:110-275`, `juce_ThreadPool.cpp:1-120`, `juce_InterprocessConnection.h:40-130`, `juce_TemporaryFile.h:40-110`, `juce_ZipFile.h:40-115`.
- **JAM Owners:** `jam/modules.md:1-180`, `jam_Properties.{h:1-221,cpp:1-260}`, `jam_PropertyValue.h:1-38`, `jam_PropertyConvert.h:1-140`, `jam_Model.{h:1-97,cpp:1-160}`, `jam_Parameters.h:1-160`, `jam_Thread.{h:1-202,cpp:1-212}`, `jam_Thread_posix.cpp:1-110`, `jam_Thread_windows.cpp:1-58`, `jam_ThreadPool.{h:1-261,cpp:1-444}`, `jam_ThreadPoolJobs.h:1-140`, `jam_DynamicLibrary.h:1-70`, `jam_Strings.{h:1-420,cpp:1-90}`, `jam_String.h:1-120`, `jam_InterprocessConnection.h:1-130`, `jam_InterprocessConnectionServer.h:1-49`, `jam_TemporaryFile.h:1-46`, `jam_MemoryMappedFile.h:1-100`, `jam_ZipFile.h:1-120`, `jam_Profiler.h:1-120`, `jam_ModelContextServer.{h:1-120,cpp:440-495}`.
- **Nearest JAM Sibling (`saw` Stage 5 & `language/page`):** `saw/project-info.md:1-150`, `saw/cast/{spell.md:1-165,cmake.cast:1-120}`, `saw/help/HelpFrames.cpp:1-69`, `saw/test/{run.test.ts:1-120,lanes.ts:1-200}`, `ling/language/page/{project-info.md:1-100,cast/spell.md:1-57,cast/cmake.cast:1-96}`.
- **Target (`ling`):** `ling/project-info.md`, `ling/profile-info.md`, `ling/languageBundle.cmake`, `ling/cast/*`, all 43 `ling/Source/*` files, `ling/Source/tools.json`, `ling/Source/HELP.md`, `ling/help/HelpFrames.cpp`, `ling/language/{page,core,cLang,tokens}/*`, and `ling/test/*`.

### 11. Rollback
- Pristine `ling` remains untouched at `/Users/jreng/Documents/Poems/dev/jam/cli-backup/ling` (SHA-256 `b282a10ea01e468e3f555dc288737884fdd3aee73c317db5b3b6349b259f3b6b`).
- `~/.local/bin/ling` stays untouched until Gate G7 after ARCHITECT signs off on G5 and G6 passes (`jam/PLAN-jam-clean-room-juce.md:729-733`).
- If an installed regression occurs after G7, copy `/Users/jreng/Documents/Poems/dev/jam/cli-backup/ling` back to `~/.local/bin/ling`, delete `~/.cache/ling/*.port`, and restart MCP clients.

### 12. Tracker Lines (`jam/TODO-jam-clean-room-juce.md`)
- Line `103`: Update Stage 6 parts column from `A [ ] B [ ]` to `A [ ] B [ ] C [ ] D [ ] E [ ] F [ ]` and check off each part at its `/log`.
- Lines `172-182`: Update Stage 6 steps (`Step 32` compile check, `Step 32.1`, `Step 33`, `Step 34`, `Step 35`, `Step 35.1`, `Step 36`, `Step 36.1`, `Step 36.2`).
- Line `441`: Check off `[x] R25 — Framework names in the ling engine. Step 35.1` at Part C `/log`.

## Framework Inventory

### Layer 1: API
| Owner / Header | Citation | Signature / Capability | Step |
|---|---|---|---|
| `jam::Model` | `jam_data_structures/model/jam_Model.h:32-71` | `Model (const Identifier&)`, `getProperties()`, `getParameters()`, `addInt`, `addText`, `storeValue`, `getValue`, `setValue` | 34, 35b |
| `jam::Parameters::Attachment` | `jam_data_structures/model/jam_Parameters.h:51-74` | `Attachment (Parameters&, const Identifier& group, const Identifier& id, FixedSizeFunction<..., void (const PropertyValue&)>)` | 34, 35b |
| `jam::Properties` | `jam_data_structures/values/jam_Properties.h:31-206` | `Listener` (`propertyChanged`, `childAdded`, `childRemoved`), `getOrCreate`, `setProperty`, `getProperty`, `writeToStream`, `readFromData` | 34, 35a, 35b |
| `jam::PropertyValue` / `PropertyConvert` | `jam_core/containers/jam_PropertyValue.h:1-38`, `jam_PropertyConvert.h:1-140` | Closed variant (`int`, `int64_t`, `double`, `bool`, `String`, `Strings`, `std::shared_ptr<const MemoryBlock>`); typed conversion helpers | 34, 35a, 35b |
| `jam::File` / `jam::File::Watcher` | `jam_core/files/jam_File.h:1-792` | Path resolution, `findChildFiles`, `loadFileAsString`, `loadFileAsData`, `replaceWithData`, `Watcher::Listener::fileChanged` | 33, 34, 35a, 35b |
| `jam::TemporaryFile` | `jam_core/files/jam_TemporaryFile.h:1-46` | Atomic temp-to-target swap write (`getFile()`, `getTargetFile()`, `overwriteTargetFileWithTemporary()`) | 35b |
| `jam::MemoryMappedFile` | `jam_core/files/jam_MemoryMappedFile.h:1-100` | Read-only mmap (`AccessMode::readOnly`, `getData()`, `getSize()`) for swap validation and B-tree `SymbolDocument` pages | 35a, 35b |
| `jam::ZipFile` / `jam::MemoryInputStream` | `jam_core/zip/jam_ZipFile.h:1-120`, `jam_core/streams/jam_MemoryInputStream.h:1-80` | `ZipFile (std::unique_ptr<InputStream>)`, `uncompressTo` for built-in language bundle extraction | 35b |
| `jam::DynamicLibrary` | `jam_core/threads/jam_DynamicLibrary.h:17-70` | RAII `dlopen`/`LoadLibraryW` (`DynamicLibrary (std::string_view)`, `getFunction`) | 33, 35a |
| `jam::Thread` / `jam::ThreadPool` / `jam::ThreadPoolJob` | `jam_core/threads/jam_Thread.h:25-200`, `jam_ThreadPool.h:91-260` | Background threads, `WaitableEvent`, `ThreadPoolJobs<JobType>` | 32.1, 34, 35b |
| `jam::InterprocessConnection` / `InterprocessConnectionServer` | `jam_events/interprocess/jam_InterprocessConnection.h:20-124`, `jam_InterprocessConnectionServer.h:8-46` | Loopback framed binary IPC (`beginWaitingForSocket`, `connectToSocket`, `sendMessage`, `disconnect (timeoutMs, Notify::no)`) | 35b |
| `jam::AsyncUpdater` / `jam::Timer` / `jam::ApplicationBase` | `jam_events/broadcasters/jam_AsyncUpdater.h:1-47`, `jam_Timer.h:1-90`, `jam_ApplicationBase.h:1-108` | Message-thread coalescing, idle daemon/workspace timers, `START_JAM_APPLICATION`, `quit()` | 34, 35b |
| `jam::IPAddress` / `jam::URL` | `jam_core/network/jam_IPAddress.h:1-80`, `jam_URL.h:1-140` | `IPAddress::local().toString()`, `URL (File)` and `URL::getLocalFile()` for `file://` LSP URIs | 35b |
| `jam::Codec::Utf8` / `jam::Codec::Utf16` | `jam_core/text/jam_Utf8.h:1-120`, `jam_Utf16.h:1-100` | Codepoint decode and UTF-16 code-unit width calculation for LSP UTF-8/UTF-16 column conversion | 35b |
| `jam::JsonWriter` / `jam::JsonDocument` | `jam_core/json/jam_JsonWriter.h:1-280`, `jam_JsonDocument.h:1-220` | Zero-allocation JSON serialization (`JsonWriter::Encoding::utf8`) and arena-backed JSON/JSON-Schema parsing | 35a, 35b |
| `jam::ModelContextServer` | `jam_model_context_protocol/server/jam_ModelContextServer.h:20-90`, `.cpp:442-489` | Three-argument constructor reading `tools` and optional top-level `instructions` from `tools.json` | 35b, 36.2 |
| `jam::Profiler` | `jam_profiler/profiler/jam_Profiler.h:1-120` | `JAM_PROFILE_SESSION`, `JAM_PROFILE_SCOPE` in `ling --profile` lane | 32, 36 |

### Layer 2: Pattern Usage
| Pattern | Exemplar Citation | Rule Applied in `ling` | Step |
|---|---|---|---|
| Zero-JUCE CLI build tables | `saw/project-info.md:1-150`, `saw/cast/{spell.md:1-165,cmake.cast:1-120}` | Include `../jam/cast/jam.cast`; generate `<jam.h>` only; delete `Source/JuceHeader.h` and `juce.cast` | 33 |
| Zero-JUCE carried dylib tables | `ling/language/page/{project-info.md:1-100,cast/spell.md:1-57,cast/cmake.cast:1-96}` | Link JAM modules directly through `jam.cast` without `JuceHeader.h` | 33 |
| Pure-JAM `HelpFrames.cpp` | `saw/help/HelpFrames.cpp:21-69` | Use `<jam.h>`, `jam::ApplicationBase`, `START_JAM_APPLICATION`, `jam::MarkdownHelp` | 35b |
| Dirty-driven `Model` + `Parameters::Attachment` | `jam_data_structures/model/jam_Model.h:20-30`, `jam_Parameters.h:20-28` | Register slots via `model.addInt` / `model.addText`, publish via `model.storeValue`, observe via `Parameters::Attachment` | 34, 35b |
| Zero-Lua Bun TypeScript conformance suite | `saw/test/{run.test.ts:1-120,lanes.ts:1-200}` | Run CLI, LSP stdio, and MCP stdio lanes via `bun test` with Debug banner stripping in G4 and byte-exact G6 | 36.0, 36, 36.2 |
| Declared MCP server `instructions` (`HELP.md` SSOT) | `jam_model_context_protocol/server/jam_ModelContextServer.cpp:482-486`, `cast/SPEC.md:662,1248` | Store MCP `instructions` and 14 tool rows in `Source/HELP.md`; generate `Source/tools.json` (`[no-banner]`) via `cast/tools.cast` + `cast/spell.md`; keep 3-arg `ModelContextServer` constructor | 36.2 |

### Layer 3: Names
| Family | Source Citation | Approved Identifiers | Step |
|---|---|---|---|
| Manifest tables read by `ling` | `ling/cast/identifiers.md:1-120`, `jam/PLAN-jam-clean-room-juce.md:1314-1319` | `## root` (`Id::root`, columns `name`, `value`, `description`); delete `jucePath`, `juceVersion`, `patch`, `submodule`, `userModule` | 35.1a, 35.1b |
| Framework folder keys & variables | `jam/PLAN-jam-clean-room-juce.md:1328-1335` | `@module-path`, `modulePath`, `CAST_MODULE_PATH` (replacing `@user-module`, `userModulePath`, `CAST_USER_MODULE_PATH`) | 36.1a, 36.1b |
| `Properties::Listener` callbacks | `jam_data_structures/values/jam_Properties.h:42-48` | `propertyChanged`, `childAdded`, `childRemoved`, `childOrderChanged`, `parentChanged`, `propertiesRedirected` | 34, 35b |
| `ThreadPool` configuration | `jam_core/threads/jam_ThreadPool.h:169-179`, `juce_ThreadPool.h:166-226` | `ThreadPoolOptions`, `ThreadPool::Options`, `withThreadName`, `withNumberOfThreads`, `withThreadStackSizeBytes`, `withDesiredThreadPriority` | 32.1, 34, 35b |
| MCP discovery guidance | `jam/cast/model_context_protocol.md:174`, `RFC-mcp-usage-guidance.md:130-133` | `instructions`, `description`, `tools` | 36.2 |

### Layer 4: Synthesis
| Replaced JUCE Combination | JAM Synthesis | Citation | Step |
|---|---|---|---|
| `juce::ValueTree` + `juce::var` (`Array<var>` of strings) | `jam::Properties` + `jam::PropertyValue { jam::Strings }` (`Id::extensions`, `Id::buildFiles`, `Id::arguments`) | `jam_Properties.h:89-97`, `jam_PropertyValue.h:18-32` | 34, 35a, 35b |
| `juce::ValueTree` + `Array<var>` of `int` row indices (`Id::dependencies`, `Id::prerequisites`) | `jam::PropertyValue { std::make_shared<const jam::MemoryBlock> }` storing packed `int32_t` indices, borrowed via `jam::Span<const int>` | `jam_PropertyValue.h:25`, `jam_Span.h:11-50` (Table P `P9`, `P10`) | 35b |
| `juce::ValueTree` + `juce::MemoryBlock` (`Id::result`) | `jam::PropertyValue { std::make_shared<const jam::MemoryBlock> (std::move (json)) }` | `jam_PropertyValue.h:25`, `jam_MemoryBlock.h:24-90` | 35b |
| Old `Model::createAndAddParameter` + `Model::ParameterAttachment` (`Relay.h:281,284`, `Server.h:132,134`) | `model.addInt` / `model.addText` + `jam::Parameters::Attachment` + `model.storeValue` | `jam_Model.h:50-66`, `jam_Parameters.h:51-74` (Table D `D5`) | 34, 35b |
| `std::shared_ptr<juce::ThreadPool>` shared between `Server` and `Processor` (`Server.h:203`, `Processor.h:41`) | `Server` owns `jam::ThreadPool pool`; `Processor` owns `std::unique_ptr<jam::ThreadPool> ownedPool` and binds `std::reference_wrapper<jam::ThreadPool> pool` | `jam/PLAN-jam-clean-room-juce.md:156,169,183` (Table P `P9`, Table T `T4`) | 35b |
| `juce::CharPointer_UTF8` + `juce::CharPointer_UTF16` column walk (`Index.cpp:496-532`) | `jam::Codec::Utf8::getDecoded` + `jam::Codec::Utf16::getEncodedSize` | `jam_Utf8.h:35-70`, `jam_Utf16.h:30-60` (Table P `P13`) | 35b |
| `juce::StringArray` + `jam::Array<int>` in `ling::Texts` (`language/core/cast/core.cast:553-593`) | `jam::Array<jam::String> texts` + `jam::HashSet<jam::String> present` so `getPointer()` returns stable null-terminated `c_str()` and `contains()` is $O(1)$ | `jam_String.h:19,104`, `jam_Strings.cpp:47-56` (Table P `P1`, `P3`, `P13`) | 33 |

### Layer 5: Extend / Extract
| Module / Files | Gap Proven | Extension | Step |
|---|---|---|---|
| `jam_core/threads/{jam_Thread.h,jam_Thread.cpp,jam_ThreadPool.h,jam_ThreadPool.cpp}`, `jam_core/native/{jam_Thread_posix.cpp,jam_Thread_windows.cpp}` | `Processor.cpp:10-17` requires 8 MiB worker thread stacks (`workerStackSizeBytes { 8 << 20 }`) for `libclang`. `jam::Thread` uses `std::thread` (`jam_Thread.h:188`), breaking Table P `P12` and ignoring `osDefaultStackSize` (`jam_Thread.h:112`). `ThreadPoolOptions` (`jam_ThreadPool.h:169-179`) has no `Options` builders or `ThreadPool (const Options&)` constructor. | Replace `std::thread` in `jam::Thread` with native `pthread_t` + `pthread_attr_setstacksize` on POSIX (`juce_Threads_mac.mm:129-134`) and `HANDLE` via `_beginthreadex` on Windows (`juce_Threads_windows.cpp:90-112`). Add `Thread (String threadName, size_t threadStackSize = osDefaultStackSize)` and `startThread (Priority)`. Add `using Options = ThreadPoolOptions`, `withThreadName`, `withNumberOfThreads`, `withThreadStackSizeBytes`, `withDesiredThreadPriority`, and `explicit ThreadPool (const Options&)` (`juce_ThreadPool.h:166-246`). | 32.1 |

### Layer 6: Absence
| Domain Logic in `ling` | Checked Modules | Proof of Absence | Step |
|---|---|---|---|
| LSP 3.17 wire methods, semantic-token delta encoding, call-hierarchy & 2-hop `impact` graph queries, and mmap B-tree `SymbolDocument` swap layout | `jam_core`, `jam_data_structures`, `jam_syntax_tree`, `jam_model_context_protocol` | JAM owns generic `Document` syntax trees and MCP transport (`jam/modules.md:1-180`), not C++/LSP symbol indexing or LSP JSON-RPC methods (`Query`, `Index`, `SymbolDocument`, `Relay`). | 35a, 35b |
| ABI-isolated C++17 `std::` types at `ling_LanguageCore.h` (`core.cast:1-277`) and standalone `tokens.cast` (`tokens.cast:1-81`) | `ling/language/{core,cLang,tokens}` | `ling_language_clang` (`libclang` consumer) and `ling_language_tokens` compile as standalone ABI-isolated dylibs that do not include `<jam.h>` (`Table P` Rule 2 external dylib boundary); `core.cast` `.cpp` implementation uses 100% JAM primitives. | 33 |

## Grand Scheme Tables

### 4. Type Table
| JUCE Type (`file:line`) | JAM Type | JAM File | Module | Members Used | Contract Rows | Failure Result | Users in `ling` |
|---|---|---|---|---|---|---|---|
| `juce::ValueTree` (`juce_ValueTree.h:46`) | `jam::Properties` | `jam_Properties.h` | `jam_data_structures` | `Listener`, `getOrCreate`, `getChildWithName`, `setProperty`, `getProperty`, `appendChild`, `removeChild`, `writeToStream`, `readFromData` | `P9`, `T9` | Invalid `!isValid()` tree | `LINGModel`, `Manifest`, `Processor`, `Index`, `Query`, `Connection`, `Server`, `Client`, `Operation`, `Relay`, `ToolClient`, `ToolRelay`, `Language` |
| `juce::var` (`juce_var.h:49`) | `jam::PropertyValue` | `jam_PropertyValue.h` | `jam_core` | Variant constructors, `PropertyConvert::toInt/toInt64/toBool/toString`, `std::get_if<Strings>`, `std::get_if<std::shared_ptr<const MemoryBlock>>` | `P9`, `P10`, `T9` | Default/monostate value | Same as `Properties` + `Main.cpp` |
| `juce::Identifier` (`juce_Identifier.h:39`) | `jam::Identifier` | `jam_Identifier.h` | `jam_core` | `Identifier::toType`, equality, `toString()` | `P13` | Empty identifier | All `Source/*` |
| `juce::File` (`juce_File.h:48`) | `jam::File` | `jam_File.h` | `jam_core` | `getChildFile`, `getParentDirectory`, `getSpecialLocation`, `findChildFiles`, `loadFileAsString`, `loadFileAsData`, `replaceWithData`, `createDirectory` | `P13`, `T1`, `T12` | Empty `File{}` / `Result::fail` | `LINGModel`, `Manifest`, `Validator`, `Processor`, `Index`, `Query`, `Server`, `Client`, `Relay`, `ToolRelay`, `LibraryLanguage`, `Main`, `core.cast` |
| `juce::TemporaryFile` (`juce_TemporaryFile.h:45`) | `jam::TemporaryFile` | `jam_TemporaryFile.h` | `jam_core` | `getFile`, `getTargetFile`, `overwriteTargetFileWithTemporary` | `T13` | `false` on atomic rename failure | `Processor.cpp:611,1102`, `Index.h:181`, `Index.cpp:344` |
| `juce::MemoryMappedFile` (`juce_MemoryMappedFile.h:41`) | `jam::MemoryMappedFile` | `jam_MemoryMappedFile.h` | `jam_core` | `AccessMode::readOnly`, `getData`, `getSize` | `T13` | `getData() == nullptr` | `SwapValidator.{h,cpp}`, `SymbolDocument.{h,cpp}`, `Index.cpp` |
| `juce::ZipFile` (`juce_ZipFile.h:46`) | `jam::ZipFile` | `jam_ZipFile.h` | `jam_core` | `ZipFile (std::unique_ptr<InputStream>)`, `uncompressTo` | `T3`, `T4` | `Result::fail` | `Processor.cpp:622-625` |
| `juce::DynamicLibrary` (`juce_DynamicLibrary.h:41`) | `jam::DynamicLibrary` | `jam_DynamicLibrary.h` | `jam_core` | `DynamicLibrary (std::string_view)`, `getFunction` | `T12` | `nullptr` symbol | `LibraryLanguage.{h,cpp}`, `core.cast:787-802` |
| `juce::Thread` (`juce_Thread.h:57`) | `jam::Thread` | `jam_Thread.h` | `jam_core` | `Thread (String, size_t)`, `Priority`, `startThread`, `stopThread`, `sleep` | `P12`, `T13` | `false` if thread launch fails | `ThreadPool::Worker`, `Client.cpp` |
| `juce::ThreadPool` / `ThreadPoolJob` (`juce_ThreadPool.h:114`) | `jam::ThreadPool` / `jam::ThreadPoolJob` | `jam_ThreadPool.h` | `jam_core` | `Options`, `addJob`, `removeJob`, `moveJobToFront`, `waitForAllJobs` | `P12` | Job skipped/cancelled | `Manifest`, `Processor`, `Server` |
| `juce::WaitableEvent` (`juce_WaitableEvent.h:41`) | `jam::WaitableEvent` | `jam_WaitableEvent.h` | `jam_core` | `signal`, `wait` | `P12` | Timeout `false` | `StdioClientProbe.cpp`, `core.cast:762` |
| `juce::InterprocessConnection` / `Server` (`juce_InterprocessConnection.h:45`) | `jam::InterprocessConnection` / `InterprocessConnectionServer` | `jam_InterprocessConnection.h`, `jam_InterprocessConnectionServer.h` | `jam_events` | `beginWaitingForSocket`, `connectToSocket`, `sendMessage`, `disconnect`, `createConnectionObject` | `T13` | `false` / `connectionLost()` | `Connection`, `Server`, `Client`, `ToolClient` |
| `juce::AsyncUpdater` / `Timer` (`juce_AsyncUpdater.h:41`, `juce_Timer.h:44`) | `jam::AsyncUpdater` / `jam::Timer` | `jam_AsyncUpdater.h`, `jam_Timer.h` | `jam_events` | `triggerAsyncUpdate`, `handleAsyncUpdate`, `startTimer`, `stopTimer`, `timerCallback` | `P12` | Coalesced on message loop | `Manifest`, `Processor`, `Server`, `Client` |
| `juce::JUCEApplicationBase` (`juce_ApplicationBase.h:47`) | `jam::ApplicationBase` | `jam_ApplicationBase.h` | `jam_events` | `initialise`, `shutdown`, `quit`, `setApplicationReturnValue`, `START_JAM_APPLICATION` | `P9` | Non-zero exit code | `Main.cpp`, `help/HelpFrames.cpp` |
| `juce::IPAddress` / `juce::URL` (`juce_IPAddress.h:41`, `juce_URL.h:47`) | `jam::IPAddress` / `jam::URL` | `jam_IPAddress.h`, `jam_URL.h` | `jam_core` | `IPAddress::local()`, `URL (File)`, `URL (String).getLocalFile()` | `T1`, `T12` | Empty file / loopback fallback | `Server.cpp:126`, `Client.cpp:56`, `Query.cpp:180`, `Relay.cpp:401` |

### 5. Storage Table
| Owner (`file:line`) | Member / Work Buffer | Primitive | Table P Row | Access Pattern |
|---|---|---|---|---|
| `LINGModel` (`LINGModel.h:15`) | `jam::Model` (`properties` + `parameters`) | `jam::Properties` + `jam::Parameters` | `P9`, `P11` | Message-thread tree SSOT + lock-free overlay/stdio slots |
| `Manifest` (`Manifest.h:159`) | `manifestJobs` | `jam::ThreadPoolJobs<ManifestJob>` | `P12` | Single-slot active/queued manifest reader job |
| `Processor` (`Processor.h:41`, `.cpp`) | `ownedPool`, `pool`, `events`, `parseJobs`, `indexJobs`, `unitsJobs`, `requestedUnits` | `std::unique_ptr<jam::ThreadPool>` + `std::reference_wrapper<jam::ThreadPool>`, `jam::Function::Map`, `jam::ThreadPoolJobs`, `jam::HashSet<int>` | `P3`, `P6`, `P12`, `T4` | Direct command dispatch; per-row background job tracking |
| `Processor` (`Processor.h:126,142`) | `getArguments`, `getArgumentPointers`, `dependencies` row bytes | `jam::Array<char>`, `jam::Array<const char*>`, `std::shared_ptr<const jam::MemoryBlock>` + `jam::Span<const int>` | `P1`, `P9`, `P10` | Contiguous `libclang` argv assembly; zero-copy packed row index spans |
| `Index` (`Index.h:56-60`, `220+`) | `paths`, `pathOrder`, `sourceHashes`, `documents`, `cachedDocuments`, `symbolDocuments`, `completions`, `declarations`, `references`, `languages` | `jam::Strings`, `jam::Array`, `jam::HashMap`, `jam::Owner<Language>` | `P1`, `P2`, `P3`, `P13` | Flat hot-path symbol lookup outside `Properties`; LRU pinned by `DocumentScope` |
| `Query` (`Query.h:16`, `.cpp`) | Fuzzy workspace-symbol scorer scratch + JSON output | `jam::FuzzyScorer` / `jam::MemoryBlock` -> `std::shared_ptr<const jam::MemoryBlock>` | `P1`, `P9`, `P10` | Zero-copy read of `const Index&`; single serialized JSON-RPC payload per request |
| `Connection` (`Connection.h:20-22,86-90`) | `onAttach`, `onDetach`, `state` | `jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, ...>`, `jam::Properties` | `P6`, `P9` | Zero-heap connection callbacks; message-thread request subtree |
| `Server` (`Server.h:203-207`) | `pool`, `workspaces`, `connections` | `jam::ThreadPool`, `jam::HashMap<jam::String, std::unique_ptr<Workspace>>`, `jam::Owner<Connection>` | `P2`, `P3`, `P12` | Shared worker pool across active project workspaces; RAII client socket ownership |
| `Relay` (`Relay.h:272-278`) | `operations`, `requestMethods`, `notificationMethods` | `jam::SharedInstance<map::Operations>`, `jam::Function::Map` | `P6`, `P9` | Table-driven LSP method routing without branch chains |
| `ToolRelay` (`ToolRelay.h:104-107`) | `server`, `clients` | `jam::ModelContextServer`, `jam::HashMap<jam::String, std::unique_ptr<ToolClient>>` | `P3` | Multi-manifest MCP tool routing keyed by canonical manifest path |
| `ling::Texts` (`language/core/cast/core.cast:553`) | `texts`, `present` | `jam::Array<jam::String>` + `jam::HashSet<jam::String>` | `P1`, `P3`, `P13` | Null-terminated `c_str()` stability for `libclang` and $O(1)$ `contains()` |

### 6. Thread Table
| Shared State / Channel | Writer Thread | Reader Thread | Mechanism | Table P / D Row |
|---|---|---|---|---|
| `Id::overlay` (`Id::message`, `Id::jobCount`, `Id::pendingJobCount`) | Pool worker threads or message thread (`LINGModel::setMessage`, `Processor::updateOverlay`) | Message thread (`Main`, `Server::Workspace`) | `model.storeValue(...)` into lock-free `jam::Parameters`; `Parameters::Attachment` + `Model` 120 Hz `AsyncUpdater` | `P11`, `D5` |
| `Id::messages` (`Id::numMessages`, `Id::isOpen`) in `Relay` | `jam::StdioServer` `SerialContext` reader lane (`Relay.cpp:88-99`) | Message thread (`Relay::propertyChanged`) | `model.storeValue(...)` on `Parameters`; `Model` dirty `AsyncUpdater` flushes onto `Properties` on message thread | `P11`, `D5` |
| `ManifestJob`, `UnitsJob`, `ParseJob`, `IndexJob` outputs | `Manifest::pool` (1 thread) and `Processor::pool` (`N` 8 MiB threads) | Message thread (`handleAsyncUpdate`) | Worker populates job-owned members (`Properties`, `SymbolDocument`, `TemporaryFile`), sets `std::atomic<bool> isFinished { release }`, calls `triggerAsyncUpdate()`; message thread reads with `acquire` and mutates `Model`/`Index` | `P12` |
| `InterprocessConnection` frames | Socket reader thread inside `jam::InterprocessConnection` | Message thread (`callbacksOnMessageThread = true`) | Internal `AsyncUpdater` queue inside `jam::InterprocessConnection` (`jam_InterprocessConnection.h:15-18,38`) | `P12` |
| `StdioClientProbe` probe response | `StdioClient` reader thread | Probe caller thread (`Main.cpp`) | `jam::WaitableEvent` (`StdioClientProbe.cpp`) | `P12` |

### 7. Call-Site Table (Representative High-Frequency Replacements Across All 44 C++ Files)
| File:Line | Old Call / Type | New Call / Type |
|---|---|---|
| `Source/*.{h,cpp}`, `help/HelpFrames.cpp`, `cast/source.cast:2` | `#include <JuceHeader.h>` | `#include <jam.h>` |
| `Source/*.h` | `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (T)` / `JUCE_DECLARE_NON_COPYABLE (T)` | `JAM_DECLARE_NON_COPYABLE (T)` |
| `Source/*.{h,cpp}` | `#if JUCE_WINDOWS` / `#if JUCE_MAC` / `jassert (...)` / `juce::int64` | `#if JAM_WINDOWS` / `#if JAM_MAC` / `EXPECT (...)` / `int64_t` |
| `LINGModel.h:15-17,200`, `LINGModel.cpp:6-135` | `jam::Model` with `model.state` (`juce::ValueTree`), `valueTreePropertyChanged`, `valueTreeChildAdded` | `jam::Model { Id::ling }`, `getProperties()`, `jam::Properties::Listener` (`propertyChanged`, `childAdded`), `model.storeValue` |
| `LINGModel.h:155`, `LINGModel.cpp:141-165` | `LINGModel::getPatchedDirectory` (`juce::SHA256`) | Deleted (`R25`; zero callers remain after Step `35.1a`) |
| `Manifest.h:15-16,161`, `Manifest.cpp:20-260` | `juce::ValueTree::Listener`, `juce::AsyncUpdater`, `juce::ThreadPool::Options`, `getUserModules`, `getPatchFiles` | `jam::Properties::Listener`, `jam::AsyncUpdater`, `jam::ThreadPool::Options`, `Manifest::getRoots` reading `## root` (`R25`) |
| `Processor.h:23-24,41,64`, `Processor.cpp:10-25,540-546,611-625` | `std::shared_ptr<juce::ThreadPool>`, `juce::ZipFile { stream }`, `juce::TemporaryFile`, `model.getParameter` | `std::unique_ptr<jam::ThreadPool>` + `std::reference_wrapper<jam::ThreadPool>`, `jam::ZipFile { std::make_unique<jam::MemoryInputStream> (...) }`, `jam::TemporaryFile`, `model.storeValue` / `model.getParameters().load<int>` |
| `Index.h:181`, `Index.cpp:344,496-532` | `juce::Result`, `juce::TemporaryFile`, `juce::MemoryMappedFile::readOnly`, `juce::CharPointer_UTF8/UTF16` | `jam::Result`, `jam::TemporaryFile`, `jam::MemoryMappedFile::AccessMode::readOnly`, `jam::Codec::Utf8::getDecoded` + `jam::Codec::Utf16::getEncodedSize` |
| `Query.h:24-180`, `Query.cpp:25,180` | `juce::ValueTree& request`, `juce::JSON::Encoding::utf8`, `juce::URL (file)` | `jam::Properties& request`, `jam::JsonWriter::Encoding::utf8`, `jam::URL { file }` |
| `Connection.h:15-22`, `Connection.cpp:1-95` | `juce::InterprocessConnection`, `std::function` (`Attach`, `Detach`), `ValueTree::readFromData` | `jam::InterprocessConnection`, `jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, ...>`, `jam::Properties::readFromData` |
| `Server.h:19-20,132-134,203`, `Server.cpp:6-40,126` | `juce::InterprocessConnectionServer`, `jam::Model::ParameterAttachment`, `std::shared_ptr<juce::ThreadPool>`, `juce::IPAddress::local()` | `jam::InterprocessConnectionServer`, `jam::Parameters::Attachment`, `jam::ThreadPool pool`, `jam::IPAddress::local()` |
| `Relay.h:19,266,281,284`, `Relay.cpp:88-99,401` | `createAndAddParameter`, `Array<var>`, `juce::URL (uri).getLocalFile()` | `model.addInt` + `model.storeValue`, `jam::Strings`, `jam::URL { uri }.getLocalFile()` |
| `Main.cpp:202,208,509,522`, `help/HelpFrames.cpp` | `juce::JUCEApplicationBase`, `START_JUCE_APPLICATION`, `Model::ParameterAttachment` | `jam::ApplicationBase`, `START_JAM_APPLICATION`, `jam::Parameters::Attachment` |
| `language/core/cast/core.cast:281,555,675,762,789,806` | `<juce_core/juce_core.h>`, `juce::StringArray`, `jassert`, `juce::WaitableEvent`, `juce::DynamicLibrary`, `juce::File` | `<jam.h>`, `jam::Array<jam::String>` + `jam::HashSet<jam::String>`, `EXPECT`, `jam::WaitableEvent`, `jam::DynamicLibrary`, `jam::File` |

### 9. Tests Table (Written in Step 36.0 Before Engine Edits, Ruling 22 / 30)
| Lane / Case Group | Input / Fixture | Expected Result | Reference Source |
|---|---|---|---|
| MCP discovery & schema (`mcp`) | `server/discover`, `tools/list`, and all 14 `tools/call` operations against isolated `test/probe.c` + manifest | Exact match against `test/baseline/mcp.txt` (updated in Step `36.2` only for `instructions` and tool `description` prefixes) | Legacy `test/mcp.lua` + `test/baseline/mcp.txt` |
| CLI & daemon lifecycle (`methods`) | All 14 CLI verbs, `--status`, `--stop`, invalid flags, recursive child invocation (`T-04`), multi-client attach/detach | Exact exit codes, JSON payloads, and `stderr` (stripping `^JAM v0\.0\.1\r?\n` in G4 Debug; byte-exact in G6 Release) | Legacy `test/methods.lua` |
| Built-in grammars (`builtin`) | `test/builtin/*.{css,html,json,md,mmd,xml}` + carried `page` / `tokens` grammars | Document symbols, folding/selection ranges, and semantic tokens match `test/expected/*` | Legacy `test/builtin.lua` |
| LSP buffer, hover, inlay, refs, text objects (`lsp`) | `initialize`, `didOpen`, `didChange`, `didClose`, `hover`, `inlayHint`, `findReferences`, `impact`, `selectionRange`, `semanticTokens`, `semanticTokens/range`, `ling/textObject` | Exact match against `test/*-positions.json`, `test/end-symbols.json`, and pristine `jam/cli-backup/ling` transcript | Legacy `test/{lsp,buffer,hover,inlay,refs,keymaps,compare}.lua` |
| Manifest `## root` (`roots`, added in Part C) | (a) Two-root manifest with custom `@framework` alias; (b) manifest with no `## root` table | (a) Indexes both folders and resolves cross-root `goToDefinition`; (b) indexes project folder only | Step `35.1` (`jam/PLAN-jam-clean-room-juce.md:1320`) |
| Production index parity (`Step 36`) | Pristine `ling` vs. candidate `ling` on `jam`, `cast`, and `kuassa/user_modules` with isolated cache dirs + `scout` index timing | Equal query answers across all three production indexes; candidate index time not slower than pristine | Step `36` (`jam/PLAN-jam-clean-room-juce.md:1324-1326`) |

### 10. Audit Slices Table (`<= 6` Files per Slice, `<= 6` Slices per Part)
| Part | Hand-Edited Count | Slice 1 | Slice 2 | Slice 3 | Slice 4 | Slice 5 | Slice 6 |
|---|---|---|---|---|---|---|---|
| **Part A** | `34` | `test/{run.test.ts,lanes.ts,lsp-client.ts,cases.ts}` (4) | `jam_Thread.{h,cpp}`, `jam_Thread_posix.cpp`, `jam_Thread_windows.cpp`, `jam_ThreadPool.{h,cpp}` (6) | `Language.h`, `BuiltInLanguage.h`, `LibraryLanguage.{h,cpp}`, `Legend.{h,cpp}` (6) | `SwapValidator.{h,cpp}`, `SchemaSuite.{h,cpp}`, `StdioClientProbe.{h,cpp}` (6) | `languages/{Css,Html,Json}Language.{h,cpp}` (6) | `languages/{Markdown,Mermaid,Xml}Language.{h,cpp}` (6) |
| **Part B** | `30` | `LINGModel.{h,cpp}`, `Manifest.{h,cpp}`, `Validator.{h,cpp}` (6) | `SymbolDocument.{h,cpp}`, `Index.{h,cpp}`, `Query.{h,cpp}` (6) | `Processor.{h,cpp}`, `Connection.{h,cpp}`, `Server.{h,cpp}` (6) | `Client.{h,cpp}`, `Operation.{h,cpp}`, `Relay.{h,cpp}` (6) | `ToolClient.{h,cpp}`, `ToolRelay.{h,cpp}`, `Main.cpp`, `help/HelpFrames.cpp` (6) | — |
| **Part C** | `31` | `project-info.md`, `Source/HELP.md`, `cast/{spell.md,cmake.cast,source.cast,files.md}` (6) | `cast/identifiers.md`, `language/core/{project-info.md,cast/spell.md,cast/cmake.cast,cast/core.cast}` (5) | `language/{cLang,tokens}/project-info.md`, `{caroline,whatdbg,cast,tit}/project-info.md` (6) | `{saw,scout,eve,end,ggwp,stamp}/project-info.md` (6) | `archetype/{app,cli,plugin,plugin-only}/project-info.md` (4) | `archetype/{app,cli,plugin,plugin-only}/init.cast` (4) |
| **Part D** | `26` | `jam/cast/{jam.cast,juce.cast}`, `ling/{project-info.md,cast/cmake.cast}` (4) | `{caroline,whatdbg,cast}/{project-info.md,cast/cmake.cast}` (6) | `{tit,saw}/{project-info.md,cast/cmake.cast}`, `cast/test/{project-info.md,cast/cmake.cast}` (6) | `{cast/test/bundle,tit/test}/{project-info.md,cast/cmake.cast}` (4) | `ling/language/{page,core}/{project-info.md,cast/cmake.cast}`, `ling/language/{cLang,tokens}/project-info.md` (6) | — |
| **Part E** | `35` | `{scout,eve,eve/cygwinPTY}/{project-info.md,cast/cmake.cast}` (6) | `{end,ggwp,stamp}/{project-info.md,cast/cmake.cast}` (6) | `js/conformance/{project-info.md,cast/cmake.cast}`, `archetype/ARCHETYPE.md`, `archetype/app/{init.cast,project-info.md,cast/cmake.cast}` (6) | `archetype/{cli,plugin}/{init.cast,project-info.md,cast/cmake.cast}` (6) | `archetype/plugin-only/{init.cast,project-info.md,cast/cmake.cast}`, `sandbox/{project-info.md,cast/cmake.cast}` (5) | `sandbox/{module-canary,plugin-canary,paint}/{project-info.md,cast/cmake.cast}` (6) |
| **Part F** | `5` | `Source/HELP.md`, `cast/spell.md`, `cast/tools.cast`, `test/cases.ts`, `test/baseline/mcp.txt` (5; `Source/tools.json` generated by `cast`) | — | — | — | — | — |

## Validation Gate

Each step is validated by CONDUCTOR before proceeding to the next — against
MANIFESTO.md (BLESSED), NAMES.md, CODING.md, and the locked PLAN decisions
(no deviation, no scope drift). @Auditor runs ONCE per part — never per step — after ARCHITECT's
runtime report (or after the final code step and one verification build, under explicit `no gate`),
sliced per the Audit Slices Table (`<= 6` files per slice, `<= 3` concurrent). Canary Gates G1 through G8
(`jam/PLAN-jam-clean-room-juce.md:748-804`) govern Part C and Part F cutovers. `~/.local/bin/ling`
is never touched before Gate G7 on ARCHITECT's explicit word.

## Steps

### Part A — Zero-Lua Conformance Suite, `jam_core` Thread Stack Extension, and Leaf/Language Sources (`34` files)

### Step 36.0: Port `ling/test` from Lua to Bun TypeScript and Pass Gate G1
**Scope:** Create `ling/test/{run.test.ts,lanes.ts,lsp-client.ts,cases.ts}`; delete `ling/test/{mcp,lsp,methods,builtin,compare,buffer,hover,inlay,keymaps,refs}.lua`. Keep all non-Lua fixture files (`test/probe.c`, `test/builtin/*`, `test/baseline/*`, `test/config/*`, `test/expected/*`, `test/*-positions.json`, `test/end-symbols.json`).
**Action:** Delete the 10 legacy `.lua` test scripts first. Write a zero-Lua Bun TypeScript conformance suite following `saw/test/{run.test.ts,lanes.ts}` that runs against an explicit `LING_BINARY` path and isolated `HOME` / cache folder. Cover every case from the 10 deleted Lua scripts, moving `ling/textObject`, `textDocument/selectionRange`, `textDocument/semanticTokens/full`, and `textDocument/semanticTokens/range` into direct LSP stdio JSON-RPC tests. Support Debug banner stripping (`^JAM v0\.0\.1\r?\n` on `stderr`, including recursive child invocations) when `LING_STRIP_DEBUG_BANNER=1`, and byte-exact `stderr` comparison when unset. Run Gate G1 against pristine `/Users/jreng/Documents/Poems/dev/jam/cli-backup/ling`.
**Inventory:** Layer 2 row "Zero-Lua Bun TypeScript conformance suite"; Ruling 22 and Ruling 30.
**Validation:** `saw find` confirms zero `.lua` files in `ling/test/`. `bun test` passes 100% of cases against `/Users/jreng/Documents/Poems/dev/jam/cli-backup/ling` with isolated cache directories and zero `~/.local/bin/ling` mutations.

### Step 32.1: Extend `jam::Thread` and `jam::ThreadPool` with Native Stack Size and `Options` (Layer 5 Gap Fix)
**Scope:** `jam/jam_core/threads/{jam_Thread.h,jam_Thread.cpp,jam_ThreadPool.h,jam_ThreadPool.cpp}`, `jam/jam_core/native/{jam_Thread_posix.cpp,jam_Thread_windows.cpp}`.
**Action:** Delete `std::thread worker` from `jam::Thread` (`jam_Thread.h:188`). Replace thread creation and joining with native OS handles: `pthread_t` with `pthread_attr_init` and `pthread_attr_setstacksize` (clamped to `PTHREAD_STACK_MIN` when non-zero) in `jam_Thread_posix.cpp` (`juce_Threads_mac.mm:129-134`), and `HANDLE` via `_beginthreadex` passing `stackSize` in `jam_Thread_windows.cpp` (`juce_Threads_windows.cpp:90-112`). Add `explicit Thread (String threadName, size_t threadStackSize = osDefaultStackSize)` and `bool startThread (Priority newPriority)` (`juce_Thread.h:68,125`). In `jam_ThreadPool.{h,cpp}`, alias `using Options = ThreadPoolOptions`, add fluent `withThreadName`, `withNumberOfThreads`, `withThreadStackSizeBytes`, and `withDesiredThreadPriority` builders on `ThreadPoolOptions`, pass `options.threadStackSizeBytes` and `options.desiredThreadPriority` into `Worker`, and add `explicit ThreadPool (const Options& options)` (`juce_ThreadPool.h:166-246`).
**Inventory:** Layer 1 row `jam::Thread` / `jam::ThreadPool`; Layer 3 row `ThreadPool` configuration; Layer 5 row `jam_core/threads/*`; Table P row `P12`.
**Validation:** Zero `std::thread` owning member remains in `jam_Thread.h` (`jam::Thread::launch` static helper may delegate to a detached native thread handle so `jam_Thread.h` holds zero `<thread>` dependency). Already-free JAM CLI consumers (`caroline`, `whatdbg`, `cast`, `tit`, `saw`) build clean in Debug with zero warnings (Gap Rule item 5, Ruling 24). Doxygen passes on `jam_Thread.h` and `jam_ThreadPool.h` with zero warnings.

### Step 35a: Migrate `ling` Leaf Utilities and Built-In Language Sources to JAM
**Scope:** `ling/Source/{Language.h,BuiltInLanguage.h,LibraryLanguage.h,LibraryLanguage.cpp,Legend.h,Legend.cpp,SwapValidator.h,SwapValidator.cpp,SchemaSuite.h,SchemaSuite.cpp,StdioClientProbe.h,StdioClientProbe.cpp}` and `ling/Source/languages/{CssLanguage.h,CssLanguage.cpp,HtmlLanguage.h,HtmlLanguage.cpp,JsonLanguage.h,JsonLanguage.cpp,MarkdownLanguage.h,MarkdownLanguage.cpp,MermaidLanguage.h,MermaidLanguage.cpp,XmlLanguage.h,XmlLanguage.cpp}` (`24` files).
**Action:** Delete `#include <JuceHeader.h>` and all `juce::` symbols in these 24 leaf files first. Include `<jam.h>` in each top-level header. Migrate `Language` and `LibraryLanguage` from `juce::ValueTree`, `juce::File`, `juce::DynamicLibrary`, and `juce::int64` to `jam::Properties`, `jam::File`, `jam::DynamicLibrary`, and `int64_t`. Migrate `SwapValidator` from `juce::MemoryMappedFile` and `juce::File` to `jam::MemoryMappedFile` (`AccessMode::readOnly`) and `jam::File`. Migrate `StdioClientProbe` to `jam::WaitableEvent`. Migrate `Legend`, `SchemaSuite`, and all six `Source/languages/*Language.{h,cpp}` units to `<jam.h>`, `jam::Properties`, `jam::Strings`, `EXPECT`, and `JAM_DECLARE_NON_COPYABLE`.
**Inventory:** Layer 1 rows `jam::Properties`, `jam::File`, `jam::MemoryMappedFile`, `jam::DynamicLibrary`, `jam::WaitableEvent`; Layer 4 row `Properties` + `Strings`; Layer 6 row 1.
**Validation:** Zero `juce::`, `JUCE_`, `JuceHeader.h`, `jassert`, or owning STL containers exist across all 24 leaf files. Every non-template function body lives in its `.cpp` file (`CODING.md`).

### Part B — State, Engine, Index, Query, and Daemon/Relay Protocol Sources (`30` files)

### Step 34: Migrate `LINGModel`, `Manifest`, and `Validator` State and Remove Engine Framework Names (`R25` Engine Side)
**Scope:** `ling/Source/{LINGModel.h,LINGModel.cpp,Manifest.h,Manifest.cpp,Validator.h,Validator.cpp}` (`6` files).
**Action:** Delete `#include <JuceHeader.h>`, `juce::ValueTree`, `juce::var`, `juce::ThreadPool`, and `LINGModel::getPatchedDirectory` (`LINGModel.h:155`, `LINGModel.cpp:141-165`) first. Initialize `LINGModel` from `jam::Model { Id::ling }`, add `jam::Properties::Listener` (`propertyChanged`, `childAdded`), register `Id::overlay` slots (`Id::message`, `Id::jobCount`, `Id::pendingJobCount`) with `addText` and `addInt`, and publish `setMessage` through `storeValue`. Return move-only `jam::Array<jam::File>` using parenthesized initialization (`auto folders (...)`) per `CODING.md`. In `Manifest` and `Validator`, implement Step `35.1` (`R25`): walk `manifest.getTables (Id::root)` (`name`, `value`, `description`, resolving `@` aliases against `## index`), return only the project folder when `## root` is absent, delete `getUserModules`, `getPatchFiles`, `${CAST_USER_MODULE_PATH}` substitution, and all `juceVersion` / `jucePath` / `userModule` reads, and validate `## root` columns and `@` aliases in `Validator`.
**Inventory:** Layer 1 rows `jam::Model`, `jam::Properties`, `jam::File`, `jam::ThreadPool`; Layer 2 row "Dirty-driven `Model`"; Layer 3 row "Manifest tables read by `ling`"; Table R row `R25`.
**Validation:** No concrete object lives inside `LINGModel` (`MANIFESTO` **E**). Zero `juce::`, `JUCE_`, `user-module`, `juceVersion`, `jucePath`, or `CAST_` text remains in `LINGModel.*`, `Manifest.*`, or `Validator.*`.

### Step 35b: Migrate `SymbolDocument`, `Index`, `Query`, `Processor`, Daemon IPC, Relays, `Main`, and `HelpFrames`
**Scope:** `ling/Source/{SymbolDocument.h,SymbolDocument.cpp,Index.h,Index.cpp,Query.h,Query.cpp,Processor.h,Processor.cpp,Connection.h,Connection.cpp,Server.h,Server.cpp,Client.h,Client.cpp,Operation.h,Operation.cpp,Relay.h,Relay.cpp,ToolClient.h,ToolClient.cpp,ToolRelay.h,ToolRelay.cpp,Main.cpp}` and `ling/help/HelpFrames.cpp` (`24` files).
**Action:** Delete all `#include <JuceHeader.h>` and `juce::` references across all 24 files first.
1. **`SymbolDocument`, `Index`, `Query`:** Replace `juce::MemoryMappedFile`, `juce::TemporaryFile`, `juce::Result`, `juce::ValueTree`, `juce::URL`, `juce::JSON::Encoding::utf8`, and `juce::CharPointer_UTF8/UTF16` with `jam::MemoryMappedFile`, `jam::TemporaryFile`, `jam::Result`, `jam::Properties`, `jam::URL`, `jam::JsonWriter::Encoding::utf8`, and `jam::Codec::Utf8::getDecoded` + `jam::Codec::Utf16::getEncodedSize`. Keep hot index tables out of `Properties` in flat `Index` storage. Store serialized `Id::result` payloads as `std::make_shared<const jam::MemoryBlock> (std::move (json))`.
2. **`Processor` and `Server`:** Replace `std::shared_ptr<juce::ThreadPool>` with `jam::ThreadPool pool` owned by `Server`, and `std::unique_ptr<jam::ThreadPool> ownedPool` + `std::reference_wrapper<jam::ThreadPool> pool` in `Processor` (constructors `explicit Processor (LINGModel&)` and `Processor (LINGModel&, jam::ThreadPool&)`). Store `Id::dependencies` and `Id::prerequisites` row indices as packed `int32_t` bytes in `std::shared_ptr<const jam::MemoryBlock>`, read zero-copy via `jam::Span<const int>`. Replace `juce::ZipFile` in `Processor::getOrCreateLanguages` with `jam::ZipFile { std::make_unique<jam::MemoryInputStream> (...) }`. Replace `Model::ParameterAttachment` in `Server::Workspace` and `Processor::updateOverlay` with `jam::Parameters::Attachment` and `model.storeValue`.
3. **`Connection`, `Client`, `Operation`, `Relay`, `ToolClient`, `ToolRelay`, `Main`, `HelpFrames`:** Migrate IPC classes to `jam::InterprocessConnection` and `jam::InterprocessConnectionServer` using `jam::Properties::writeToStream` and `jam::Properties::readFromData`. Replace `std::function` in `Connection::{Attach,Detach}` with `jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, ...>`. Migrate `Relay.h:281,284` from `createAndAddParameter` to `model.addInt` + `model.storeValue` on `Id::messages` (`Id::numMessages`, `Id::isOpen`). Migrate `Main.cpp` and `help/HelpFrames.cpp` to `jam::ApplicationBase` and `START_JAM_APPLICATION` following `saw/help/HelpFrames.cpp:21-69`.
**Inventory:** Layer 1 all rows; Layer 2 rows `HelpFrames.cpp` and `Model` + `Parameters::Attachment`; Layer 4 all synthesis rows; Table P rows `P1`–`P13`; Table T rows `T4`, `T9`, `T13`; Table D row `D5`.
**Validation:** Zero `juce::`, `JUCE_`, `JuceHeader.h`, `jassert`, `std::function`, or owning STL containers exist anywhere in `ling/Source/` or `ling/help/`.

### Part C — Zero-JUCE Build Tables, Carried Languages, `## root` Manifests, `jam_profiler` Compile, and Gates G3–G8 (`31` files)

### Step 32 & Step 33: Zero-JUCE Build Tables for `ling` and Carried Languages, Plus `jam_profiler` Compile Lane
**Scope:** `ling/{project-info.md,Source/HELP.md}`, `ling/cast/{spell.md,cmake.cast,source.cast,files.md,identifiers.md}`, `ling/language/core/{project-info.md,cast/spell.md,cast/cmake.cast,cast/core.cast}`, `ling/language/{cLang,tokens}/project-info.md`; delete `ling/Source/JuceHeader.h` and `ling/language/core/Source/JuceHeader.h` (`13` hand-edited files; `ling/profile-info.md` and `language/{cLang,tokens}/cast/cmake.cast` hold zero `juce` text).
**Action:** Delete `ling/Source/JuceHeader.h` and `ling/language/core/Source/JuceHeader.h` first.
1. Rewrite `ling/project-info.md`, `ling/cast/spell.md`, `ling/cast/cmake.cast`, and `ling/cast/source.cast:2` (`#include <jam.h>`) on `../jam/cast/jam.cast` following `saw/{project-info.md,cast/spell.md,cast/cmake.cast}`. Preserve the `languageBundle.cmake` pre-build target (`ling/project-info.md:262,272,280`) and `jam_profiler` (`:140`) for the `profile-info.md` `--profile` lane. Replace retired Stage 1 entries (`jam_json`, `jam_subprocess`, `jam_gui`) with `jam_core` and `jam_gui_basics`. Remove all `juce_*` modules, `JUCE_*` macros, and `juce.cast` includes; do not add `jam_cryptography`.
2. In `ling/cast/identifiers.md` and `ling/cast/files.md`, delete `jucePath`, `juceVersion`, `patch`, `submodule`, `userModule`, `castJuceCache`, `castJuceLocalCache`, `userModulePathVariable`, and `userModulesInfo` (`R25`). Document `## root` in `ling/Source/HELP.md`.
3. Migrate `ling/language/core/{project-info.md,cast/spell.md,cast/cmake.cast,cast/core.cast}` to `jam.cast` and `<jam.h>` (`jam_core` only). In `core.cast`, replace `juce::StringArray` in `Texts::Implementation` with `jam::Array<jam::String> texts` + `jam::HashSet<jam::String> present` (preserving null-terminated `getPointer()`), and replace `jassert`, `juce::WaitableEvent`, `juce::DynamicLibrary`, and `juce::File` with `EXPECT`, `jam::WaitableEvent`, `jam::DynamicLibrary`, and `jam::File`. Remove `@juce-path` and `JUCE` wording from `language/{cLang,tokens}/project-info.md` while keeping their external dylib C++17 ABI headers and `cLang`'s `BEGIN_JUCE_MODULE_DECLARATION` standalone module-header unit-discovery parser (`language.cast:2542-2676`, required for indexing `kuassa/user_modules`) intact.
**Inventory:** Layer 1 row `jam::Profiler`; Layer 2 rows "Zero-JUCE CLI build tables" and "Zero-JUCE carried dylib tables"; Layer 3 row "Manifest tables read by `ling`"; Layer 4 row `ling::Texts`; Layer 6 row 2.
**Validation:** `cast` regenerates `CMakeLists.txt` and `Source/generated/*` with zero `juce` text. All four language libraries (`page`, `core`, `cLang`, `tokens`), `ling` (`Builds/Debug`), and `ling --profile` (`jam_profiler` verification) compile and link with zero warnings.

### Step 35.1b: Add `## root` Manifest Tables Across Indexed Projects and Archetypes
**Scope:** `{caroline,whatdbg,cast,tit,saw,scout,eve,end,ggwp,stamp}/project-info.md` (`10`), `archetype/{app,cli,plugin,plugin-only}/project-info.md` (`4`), and `archetype/{app,cli,plugin,plugin-only}/init.cast` (`4`) (`18` files; `ling/project-info.md` already includes `## root` in Step `33`).
**Action:** Add a `## root` table (`name`, `value`, `description`) containing the `jam` row (`@user-module`, renamed to `@module-path` in Part D/E) to each indexed project `project-info.md` and archetype manifest template so the new `ling` indexes framework headers alongside each project (`jam/PLAN-jam-clean-room-juce.md:1314-1318`). In `eve/project-info.md:495`, `end/project-info.md:405,424,426,428`, and `archetype/{plugin,plugin-only}/{project-info.md,init.cast}`, replace `${CAST_USER_MODULE_PATH}/...` in `## layout glob` and `## include` rows with `${CMAKE_CURRENT_SOURCE_DIR}/../jam/...` (`jam/PLAN-jam-clean-room-juce.md:1316`) so `Manifest::getFolder` (`Manifest.cpp:42-47`) resolves them without hardcoded framework variable names. Do not regenerate or build frozen projects (`scout`, `eve`, `end`, `ggwp`, `stamp`) per Ruling 25.
**Inventory:** Layer 3 row "Manifest tables read by `ling`"; Table R row `R25`.
**Validation:** Candidate `ling` indexes `jam` + project sources cleanly on `ling`, `jam`, `saw`, and `cast`, plus the two-root and zero-root conformance test fixtures.

### Step 36: Execute Canary Gates G3 through G8 for `ling` Cutover
**Scope:** `ling` Debug, Profile, unsigned Release, and signed Release builds; `jam/TODO-jam-clean-room-juce.md`.
**Action:**
1. **G3 (Static Contract Gate):** Verify zero `juce::`, `JUCE_`, `JuceHeader.h`, `user-module`, `juceVersion`, `jucePath`, or `CAST_` in `ling/Source/`, `ling/help/`, `ling/cast/`, `ling/project-info.md`, `ling/profile-info.md`, and `ling/language/core/`; verify zero owning STL containers outside the Layer 6 external dylib ABI boundary (`core.cast` header and `tokens.cast`).
2. **G4 (Debug Conformance & Profile Check):** Run `LING_STRIP_DEBUG_BANNER=1 bun test` against `Builds/Debug/ling` with isolated cache directories. Compare answers against pristine `jam/cli-backup/ling` on `jam`, `cast`, and `kuassa/user_modules` indexes. Run `ling --profile` to verify `jam_profiler` sample output format and measure index time with pristine `scout` (`jam/PLAN-jam-clean-room-juce.md:1291,1326`).
3. **G5 (Runtime Gate & `@Auditor`):** Stop for ARCHITECT's runtime test report, then run `@Auditor` across Slices C1–C6 (plus any un-audited changes) and resolve findings, followed by Doxygen verification with zero warnings.
4. **G6 (Unsigned Release Parity):** Build `Builds/Release/ling` (`--no-sign`) and run `bun test` with **no** banner stripping; verify byte-exact parity against pristine G1 baselines and zero leaks/assertions.
5. **G7 & G8 (Signed Install & Post-Install Check):** On ARCHITECT's explicit word only, build signed Release, install to `~/.local/bin/ling`, verify binary hash, rerun `bun test` against `~/.local/bin/ling`, and restart MCP clients (`jam/PLAN-jam-clean-room-juce.md:795-804`).
**Inventory:** Layer 1 row `jam::Profiler`; Layer 2 row "Zero-Lua Bun TypeScript conformance suite"; Gates G3–G8.
**Validation:** All Bun conformance tests and all three production index comparisons (`jam`, `cast`, `kuassa/user_modules`) pass in Debug, unsigned Release, and installed signed Release; `scout` confirms non-regressing index time.

### Part D — Step 36.1a: Drop `user` from Shared JAM Blocks and Already-Free Repositories (`26` files)

### Step 36.1a: Rename `@user-module`, `userModulePath`, and `CAST_USER_MODULE_PATH` in JAM Blocks and Free Projects
**Scope:** `jam/cast/{jam.cast,juce.cast}` (`2`), `ling/{project-info.md,cast/cmake.cast}` (`2`), `{caroline,whatdbg,cast,tit,saw}/{project-info.md,cast/cmake.cast}` (`10`), `{cast/test,cast/test/bundle,tit/test}/{project-info.md,cast/cmake.cast}` (`6`), `ling/language/{page,core}/{project-info.md,cast/cmake.cast}` (`4`), and `ling/language/{cLang,tokens}/project-info.md` (`2`) (`26` files).
**Action:** Execute only after Step `36` Gate G8 installs the new `ling` (`jam/PLAN-jam-clean-room-juce.md:1330`). Rename `@user-module` to `@module-path`, `userModulePath` to `modulePath`, `userModule` include rows to `modulePath`, and `CAST_USER_MODULE_PATH` to `CAST_MODULE_PATH` across all 26 files. Regenerate `CMakeLists.txt` via `cast` and run clean Debug verification builds (no foreign test suites, Ruling 24) on the already-free projects (`ling`, `caroline`, `whatdbg`, `cast`, `tit`, `saw`).
**Inventory:** Layer 2 row "Zero-JUCE CLI build tables"; Layer 3 row "Framework folder keys & variables".
**Validation:** `saw find` returns zero `user-module`, `userModule`, or `USER_MODULE` matches across all 26 files and their generated `CMakeLists.txt` files. Each regenerated `CMakeLists.txt` differs only in the renamed variable, and all 6 already-free projects build clean in Debug.

### Part E — Step 36.1b: Drop `user` from Upcoming Frozen Repositories, Archetypes, and Active Sandboxes (`35` files)

### Step 36.1b: Rename `@user-module`, `userModulePath`, and `CAST_USER_MODULE_PATH` in Remaining `dev/` Manifests
**Scope:** `{scout,eve,eve/cygwinPTY,end,ggwp,stamp,js/conformance}/{project-info.md,cast/cmake.cast}` (`14`), `archetype/ARCHETYPE.md` + `archetype/{app,cli,plugin,plugin-only}/{init.cast,project-info.md,cast/cmake.cast}` (`13`), and `sandbox/{project-info.md,cast/cmake.cast}` + `sandbox/{module-canary,plugin-canary,paint}/{project-info.md,cast/cmake.cast}` (`8`) (`35` files; historical benchmark logs under `sandbox/engineer/{runs,replay}` and `cast/test/baseline` snapshots stay untouched).
**Action:** Rename `@user-module` to `@module-path`, `userModulePath` to `modulePath`, `userModule` include rows to `modulePath`, and `CAST_USER_MODULE_PATH` to `CAST_MODULE_PATH` across all 35 files. Do not regenerate or build frozen upcoming repositories (`scout`, `eve`, `end`, `ggwp`, `stamp`), which regenerate `CMakeLists.txt` in their own stages (`jam/PLAN-jam-clean-room-juce.md:1332`, Ruling 25).
**Inventory:** Layer 3 row "Framework folder keys & variables".
**Validation:** `saw find` confirms zero `user-module`, `userModule`, or `USER_MODULE` matches across every active project manifest, `cast/cmake.cast`, and `archetype/` file in `dev/`.

### Part F — Step 36.2: Declared MCP Usage Guidance (`RFC-mcp-usage-guidance.md` Fold-In, `5` files)

### Step 36.2: Author MCP Guidance in `Source/HELP.md` and Generate `Source/tools.json` via `cast`
**Scope:** `ling/Source/HELP.md`, `ling/cast/spell.md`, `ling/cast/tools.cast` (new), `ling/test/cases.ts`, `ling/test/baseline/mcp.txt`, and `cast`-generated `ling/Source/tools.json`; verify `ling/Source/ToolRelay.h:104` unchanged; delete `ling/RFC-mcp-usage-guidance.md` at Part F `/log`.
**Action:** Execute after Step `36` Gate G8 (`jam/PLAN-jam-clean-room-juce.md:1339`). Consume `ling/RFC-mcp-usage-guidance.md:1-150` under ARCHITECT's locked rulings:
1. **`Source/HELP.md` as Single Source of Truth:** Add MCP guidance tables to `Source/HELP.md` (`## instructions` and `## tools` with columns `name`, `title`, `shape`, `description`, plus `impact` in `## Operation Words`). Wire `@help` (`../Source/HELP.md`) and `@tools` (`tools.cast`, using `[no-banner]` per `cast/SPEC.md:662,1248`) in `ling/cast/spell.md` to generate `ling/Source/tools.json` during every `cast cast/spell.md` build step before `cast --binary` embeds `lingTools`. Preserve all existing `inputSchema` parameter descriptions (`file`, `line`, `column`, `query`) and `readOnlyHint: true` annotations verbatim.
2. **Locked Server `instructions` Text (`< 4,096` chars, Ruling 27):** Populate `instructions` from `Source/HELP.md` with the 6-line RFC scaffold plus one sentence mapping the remaining 5 tools, ending without naming `saw`:
   - `ling answers questions about C++ source from the compiler AST: definitions, references, implementations, call paths and blast radius.`
   - `Use ling for a name. A text search on C++ source does not prove absence and does not give the blast radius.`
   - `Start with workspaceSymbol: it gives the position of a name. All other tools take a position (file, line and column, each from 1) or a file.`
   - `goToDefinition gives the definition. findReferences gives the uses. goToImplementation gives the implementations of a virtual function. impact gives the blast radius.`
   - `prepareCallHierarchy, then incomingCalls or outgoingCalls, gives the call paths. documentSymbol gives the symbols and lines of one file.`
   - `hover gives the declaration and comment. completion gives completions before the cursor. switchSourceHeader gives the counterpart file. inlayHint gives parameter hints. diagnostics gives compiler diagnostics.`
   - `Then read only the lines that ling gives.`
   Keep `ToolRelay.h:104` on the 3-argument `jam::ModelContextServer` constructor (`jam_ModelContextServer.cpp:482-486`).
3. **Tool `"description"` Prefixes:** In `Source/HELP.md` `## tools`, start each of the 14 tool descriptions with when to call the tool, followed by its exact return-shape clause (`RFC-mcp-usage-guidance.md:66,97-109`), without repeating the server-wide call-order block (`MANIFESTO` **L**, **S**).
4. **Suite & Cutover (Gates G4–G8):** Re-record only the `server/discover` and `tools/list` expectations in `test/baseline/mcp.txt` / `test/cases.ts`; leave every query-answer assertion unchanged. Run Gates G4 through G8 (Debug suite, ARCHITECT runtime check + `@Auditor`, unsigned Release byte-exact suite, signed Release install on ARCHITECT's word, `~/.local/bin/ling` suite, and index parity on `jam`, `cast`, and `kuassa/user_modules`). At Part F `/log`, delete `ling/RFC-mcp-usage-guidance.md` and hand off shortening `LING_SEARCH_GATE` and `LING_READ_GATE` (`~/.carol/claude/hooks/saw-gate.mjs:77-78`) to MACHINIST (`jam/PLAN-jam-clean-room-juce.md:1345`).
**Inventory:** Layer 1 row `jam::ModelContextServer`; Layer 2 rows "Declared MCP server `instructions` (`HELP.md` SSOT)" and "Zero-Lua Bun TypeScript conformance suite"; Layer 3 row "MCP discovery guidance"; Ruling 27.
**Validation:** `cast cast/spell.md` generates `Source/tools.json` cleanly from `Source/HELP.md`; `server/discover` returns `"instructions"` under 4,096 characters containing all 14 tools and ending without naming `saw`; `tools/list` returns all 14 tools with leading trigger phrases and non-empty parameter descriptions (`saw json` check returns empty missing-description list); all Bun suite lanes and `jam` / `cast` / `kuassa/user_modules` parity checks pass across G4–G8.

## BLESSED Alignment

- **B — Bound:** Each subsystem owns its lifetime via RAII (`jam::Owner<Connection>`, `jam::Owner<Language>`, `jam::TemporaryFile`, `jam::DynamicLibrary`, `jam::ThreadPool`), `LINGModel` owns run state, and `ling` ships its MCP guidance inside its binary (`BinaryData::getString (files::lingTools)`).
- **L — Lean:** Dead JUCE patch-directory hashing (`LINGModel::getPatchedDirectory`) and unused `jam_cryptography` linkage are deleted instead of ported; shared MCP call-order guidance lives once in `instructions` rather than repeating across 14 tool descriptions; each part stays `<= 35` hand-edited files.
- **E — Explicit:** Native worker stack size (`8 MiB`) is configured explicitly through `jam::ThreadPool::Options`; indexed roots come explicitly from `## root` instead of hardcoded framework names (`R25`); MCP call order (`workspaceSymbol` -> position tool) is declared in `server/discover`.
- **S — Single Source of Truth:** `LINGModel` (`jam::Properties` + `jam::Parameters`) is the sole state owner while `Index` owns derived hot lookup tables; `## root` is the sole root-discovery contract; `Source/HELP.md` is the single source generating `Source/tools.json` via `cast` while CAROL hooks shrink to denial + citation.
- **S — Stateless:** `Query`, `Validator`, `Legend`, `SwapValidator`, and built-in `Language` implementations hold no mutable session state; `Query` reads `const Index&` in place and writes one immutable `MemoryBlock` result per request.
- **E — Encapsulation:** Move-only `jam::Array`, `jam::HashMap`, and `jam::MemoryBlock` eliminate hidden copies in transit (`jam::Span<const int>` borrows packed dependency row indices); agents learn `ling` MCP usage from `server/discover` and `tools/list` without calling `--help`.
- **D — Deterministic:** Versioned swap files, Wyhash daemon isolation, native 8 MiB worker thread stacks, and zero-Lua Bun conformance tests produce identical answers across pristine, Debug, unsigned Release, and installed signed Release binaries.

## Risks / Open Questions

None — all Decision-Gate questions are locked by ARCHITECT (2026-12-21):

- **Locked Ruling 1 (MCP Guidance SSOT, `RFC` OQ 2):** `"Store MCP guidance in Source/HELP.md and generate Source/tools.json from it during the build"`
- **Locked Ruling 2 (Reader Tool Name in `instructions`, `RFC` OQ 4):** `"End instructions with \"Then read only the lines that ling gives.\" without naming saw"`
- **Locked Ruling 3 (`instructions` and Tool Description Wording, `RFC` OQ 3):** `"Use the RFC 6-line instructions plus one sentence mapping hover, completion, switchSourceHeader, inlayHint, and diagnostics, and lead all 14 tool descriptions with when to call them"`
- **Locked Ruling 4 (Stage 6 Grand Scheme Reconciliations):** `"Approve Step 32.1 native stack-sized jam::Thread + ThreadPool::Options, omit jam_cryptography in ling, and run Stage 6 as Parts A through F"`
