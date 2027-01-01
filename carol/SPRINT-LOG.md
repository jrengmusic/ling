# SPRINT-LOG.md

**Project:** ling  
**Repository:** /Users/jreng/Documents/Poems/dev/ling  
**Started:** 2026-11-10

**Purpose:** Long-term context memory across sessions. Tracks completed work, debts paid, and debts deferred to the inter-sprint ledger (`DEBT.md`). Written by PRIMARY agents only when ARCHITECT explicitly requests.

---

## 📖 Notation Reference

**[N]** = Sprint Number (e.g., `1`, `2`, `3`...)

**Sprint:** A discrete unit of work completed by one or more agents, ending with ARCHITECT approval ("done", "good", "commit")

---

## ⚠️ CRITICAL RULES

**AGENTS BUILD CODE FOR ARCHITECT TO TEST**
- Agents build/modify code ONLY when ARCHITECT explicitly requests
- ARCHITECT tests and provides feedback

**AGENTS NEVER RUN GIT COMMANDS WITHOUT ARCHITECT'S EXPLICIT INSTRUCTION**
- Write code changes without running git commands
- Agent runs git ONLY when user explicitly requests
- Never autonomous git operations
- One exception: `git log` for a history question that bears on the task (CAROL.md Git)
- **When committing:** Always stage ALL changes with `git add -A` before commit
  - ❌ DON'T selectively stage files (agents forget/miss files)
  - ✅ DO `git add -A` to capture every modified file

**SPRINT-LOG WRITTEN BY PRIMARY AGENTS ONLY**
- **COUNSELOR** writes to SPRINT-LOG
- Only when user explicitly says: `"log sprint"`
- No intermediate summary files
- No automatic logging after every task
- Latest sprint at top, keep last 5 entries

**NAMING RULE (CODE VOCABULARY)**
- All identifiers must obey project-specific naming conventions (see NAMES.md)
- Variable names: semantic + precise (not `temp`, `data`, `x`)
- Function names: verb-noun pattern (initRepository, detectCanonBranch)
- Struct fields: domain-specific terminology (not generic `value`, `item`, `entry`)
- Type names: PascalCase, clear intent (CanonBranchConfig, not BranchData)

**BEFORE CODING: ALWAYS SEARCH EXISTING PATTERNS**
- ❌ NEVER invent new states, enums, or utility functions without checking if they exist
- ✅ Always grep/search the codebase first for existing patterns
- ✅ Check types, constants, and error handling patterns before creating new ones
- **Methodology:** Read → Understand → Find SSOT → Use existing pattern

**TRUST THE LIBRARY, DON'T REINVENT**
- ❌ NEVER create custom helpers for things the library/framework already does
- ✅ Trust the library/framework - it's battle-tested

**FAIL-FAST RULE (CRITICAL)**
- ❌ NEVER silently ignore errors (no error suppression)
- ❌ NEVER use fallback values that mask failures
- ❌ NEVER return empty strings/zero values when operations fail
- ❌ NEVER use early returns
- ✅ ALWAYS check error returns explicitly
- ✅ ALWAYS return errors to caller or log + fail fast

**⚠️ NEVER REMOVE THESE RULES**
- Rules at top of SPRINT-LOG.md are immutable
- If rules need update: ADD new rules, don't erase old ones

---

## Quick Reference

### For Agents

**When user says:** `"log sprint"`

1. **Check:** Did I (PRIMARY agent) complete work this session?
2. **If YES:** Write sprint block to SPRINT-LOG.md (latest first)
3. **Include:** Files modified, changes made, alignment check, debts paid, debts deferred
4. **Hygiene:** After writing the SPRINT-LOG entry, drain paid debts from project-root `DEBT.md` via `carol debt clear <id>` for each ID under *Debts Paid*. Receipt first, then clean the books.

### For User

**Activate PRIMARY:**
```
"@CAROL.md COUNSELOR: Rock 'n Roll"
```

**Log completed work:**
```
"log sprint"
```

**Invoke subagent:**
```
"@oracle analyze this"
"@engineer scaffold that"
"@auditor verify this"
```

**Available Agents:**
- **PRIMARY:** COUNSELOR (domain specific strategic analysis)
- **Subagents:** Pathfinder, Engineer, Auditor, Librarian

---

<!-- SPRINT HISTORY STARTS BELOW -->
<!-- Latest sprint at top, oldest at bottom -->
<!-- Keep last 5 sprints, rotate older to git history -->

## SPRINT HISTORY

<!-- The entry format is in /log (commands/log.md). It is the only source. -->
<!-- Sprint entries go here, written by PRIMARY agents -->

## Sprint 33: Language-agnostic architecture, process-isolated semantic indexing, and shared root symbol cache ✅

**Date:** 2027-01-01
**Duration:** not measured

### Agents Participated
- Primary: CONDUCTOR (agy) — authored `RFC-language-agnostic-architecture.md` and `SPEC.md`, executed the 10-step `PLAN-language-agnostic-architecture.md`, validated all 142 adversary findings (`F1`–`F142`), resolved 131 validated findings plus 4 runtime DCF violations (`C1`–`C4`), verified the comprehensive Doxygen pass and final builds, and logged the sprint.
- Adversary: ORACLE (`telecaster-gemini`) — independent code-mode adversary audit (`F1`–`F142`) and comprehensive post-audit Doxygen pass across all 6 `jam` headers and 16 `ling` files.
- Subagents: `@Engineer` (implementation of `jam` primitives, `IndexWorker`, `IndexCoordinator`, `Processor`, `Server`, `LINGModel`, `SymbolDocument`, `Index`, `Query`, `languageCore`, `cLang`, Bun conformance suite, and audit fixes), Housekeeper (`caroline --mcp` UMI discovery, git evidence, and git commit/push), Instrumentalist (`caroline --mcp` `cast` Release and Doxygen builds).

### Files Modified (17 `jam` files + 176 `ling` files including regenerated `docs/` and `generated/`)
- `D:/Poems/dev/jam/jam_core/network/jam_NamedPipe.{h,cpp}`, `jam_core/native/jam_NamedPipe_{posix,windows}.cpp` — added thread-safe `NamedPipe::shutdown()`, POSIX `descriptorLock` + non-blocking `FD_CLOEXEC` self-pipe wake + `POLLERR`/`POLLHUP`/`POLLNVAL` checks + unified `transfer()`, Windows `handleLock` + RAII `NamedPipeEvent` + `CancelIoEx`, and updated Doxygen.
- `D:/Poems/dev/jam/jam_events/interprocess/jam_Interprocess{Transport,Connection}.{h,cpp}` — wired `InterprocessTransport::shutdown()` to `pipe->shutdown()`, returned `errorResult` on 0-byte socket peer EOF, removed pipe-pointer branching from `readOneFrame()`, and updated Doxygen.
- `D:/Poems/dev/jam/jam_model_context_protocol/server/jam_ModelContextServer.{h,cpp}` — switched stdio wakeups to lock-free `jam::Parameters::Attachment` (`numMessagesAttachment`, `isOpenAttachment`), renamed `setMessages()`, drained input before `onInputClosed()`, and updated Doxygen.
- `D:/Poems/dev/jam/jam_core/jam_core.cpp`, `jam_core/threads/jam_DynamicLibrary.h`, `jam_core/native/jam_DynamicLibrary_{posix,windows}.cpp`, `jam_events/files/jam_FileWatcher.h`, `jam_syntax_tree/document/jam_LanguageInterface.h` — aligned `jam_DynamicLibrary` platform headers, added `addBase`, `addConfigRow`, `addCompletion` `flags`, and `argumentCount`/`rootCount` in `jam_LanguageInterface.h`, and updated Doxygen across all 6 headers.
- `D:/Poems/dev/jam/jam_graphics/fonts/jam_SimpleShapedText.cpp:358-360` — replaced C++20 captured structured binding (`[consumedSpan, visualSpan]`) with C++17 `cellSpan` plus `const int` locals to clear `-Wc++20-extensions` warnings.
- `D:/Poems/dev/jam/RFC-daemon-lifecycle.md` — authored unified JAM daemon lifecycle and lock-free binary install RFC (`Status: Ready for CONDUCTOR handoff`, `0` open questions).
- `Source/IndexWorker.{h,cpp}`, `Source/IndexCoordinator.{h,cpp}` — added out-of-process semantic worker (`ling --indexWorker:<uid>`) and coordinator over `jam::Properties` named-pipe IPC with `workerIdleTimeoutMs { 2000 }`, `stop()`, and non-re-entrant `cancelSlots()`.
- `Source/Processor.{h,cpp}`, `Source/SymbolDocument.{h,cpp}`, `Source/Index.{h,cpp}`, `Source/Query.{h,cpp}` — moved semantic indexing to `IndexCoordinator` with automatic background dispatch, bumped `.symbols` format version with `BaseEdge` inheritance and `privateCompletionFlag` visibility, added zero-copy `SymbolDocument::read(shared_ptr<const MemoryBlock>)` and `isCurrentFormatVersion()`, captured pre-read `UnitsJob` timestamps, and split completion base-scope traversal.
- `Source/Server.{h,cpp}`, `Source/Connection.{h,cpp}`, `Source/Client.{h,cpp}`, `Source/ToolClient.{h,cpp}`, `Source/ToolRelay.cpp`, `Source/Operation.{h,cpp}`, `Source/Main.cpp` — switched `Server` to `jam::AsyncUpdater`, two-phase `50 ms` idle `.port` drain, `addPendingConnections()`, `stopAndQuit()`, `ling --stop` control message, lazy MCP connect without auto-respawn on `connectionLost()`, and `runDaemon()` lock polling across drain windows.
- `Source/LINGModel.{h,cpp}`, `Source/Manifest.{h,cpp}`, `Source/Validator.{h,cpp}`, `Source/LibraryLanguage.cpp`, `Source/BuiltInLanguage.h` — added shared root `.cache/ling` deduplication, `prepareProjectCaches()`, `pruneOrphanedCache()`, `pruneStaleSwapFiles()` format-version pruning, `Manifest::addConfigRows()`, `defaultTimeoutMs = 0`, and `Validator` daemon bounds (`timeout >= 0`, `coalesce >= 1`).
- `cast/{scopes,identifiers,spell}.md`, `cast/cmake.cast`, `project-info.md`, `CMakeLists.txt`, `gh.cmake`, `Source/generated/*` — replaced `cast/readiness.md` with `cast/scopes.md`, added Linux build/pack parity, and regenerated all cast tables and headers.
- `language/core/{cast/core.cast,project-info.md,CMakeLists.txt,Source/ling_LanguageCore.{h,cpp}}`, `language/cLang/{cast/{language.cast,cmake.cast,construction.md},CMakeLists.txt,Source/language.cpp}` — exposed `JsonDocument::isValidArray` and `MarkdownDocument` in `languageCore`, removed hand-rolled parsers from `cLang`, added direct `BaseEdge` and foreign base completion emission, cleared non-PCH output paths in `addPrerequisites` for cross-project `.symbols` deduplication, and added Linux library paths.
- `SPEC.md`, `RFC-language-agnostic-architecture.md`, `ARCHITECTURE.md`, `AGENTS.md`, `README.md`, `Source/HELP.md`, `docs/tagfile.xml`, `docs/xml/*` — wrote product `SPEC.md`, `RFC-language-agnostic-architecture.md`, and `ARCHITECTURE.md`, synced all prose docs, and regenerated Doxygen XML with zero warnings.
- `test/{lifecycle,manifest,performance,cases,lanes}.ts`, `test/{lifecycle-support,lifecycle-cache,lifecycle-ondemand,lifecycle-inheritance,toolchain-lane}.test.ts` — split lifecycle and toolchain suites, replaced sleeps with deterministic polling, and added tests for shared root `.symbols` deduplication, diamond inheritance, `privateCompletionFlag`, lazy MCP, mid-session daemon stop, and idle worker exit.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **Out-of-process semantic indexing and RAM footprint:** Moved `LibraryLanguage::index` into isolated `IndexWorker` subprocesses managed by `IndexCoordinator` (`Source/IndexCoordinator.{h,cpp}`, `Source/IndexWorker.{h,cpp}`) with `2000 ms` idle worker reclamation and automatic background semantic indexing after parse completion (`Source/Processor.cpp`). Peak `P-01` daemon RSS dropped from `321,093,632 B` (`~306 MiB`) to `32,690,176 B` (`~31.2 MiB`, `-90%`), with `P-01` cold index `2825 ms` and `impact` `80 ms`.
- **Zero build-folder locks and shared root symbol cache:** Removed directory watches on build output folders, tracked build files via timestamps (`UnitsJob::manifestTime`, `UnitsJob::buildFileTimes`), and stripped non-PCH `-o`/`/Fo` output paths in `cLang` (`language/cLang/cast/language.cast:4610-4629`) so shared `## root` modules deduplicate to a single `.symbols` file across projects.
- **Language-agnostic daemon, lazy MCP, and clean shutdown:** Replaced hardcoded build-tool assumptions with plugin `Id::config` tables (`Source/Manifest.cpp`, `language/core/cast/core.cast`), renamed `cast/readiness.md` to `cast/scopes.md` per `NAMES.md`, removed MCP auto-respawn in `ToolClient::connectionLost()` (`Source/ToolClient.cpp`), added `ling --stop` (`Source/Main.cpp`, `Source/Connection.cpp`), and fixed idle `.port` drain races (`Source/Server.cpp`).
- **Adversary audit (`F1`–`F142`) and runtime DCF fixes (`C1`–`C4`):** Resolved 131 validated audit findings and rejected 11 with file:line and Lean-ladder citations (`F17`, `F49`, `F50`, `F53`, `F54`, `F89`, `F102`, `F105`, `F112`, `F121`, `F136`). Fixed four post-audit runtime DCF violations: `C1` (`Source/HELP.md:449,459` cache and `addHover` sync), `C2` (`Source/Server.cpp:124-132,175-196,273-305` `addPendingConnections()` and `50 ms` drain), `C3` (`Source/Processor.cpp:1912-1917,1971-2029` pre-read `UnitsJob` timestamps fixing `G-41`), and `C4` (`Source/IndexCoordinator.cpp:26-29,155-188` `stop()` and non-re-entrant `cancelSlots()` fixing `G-19`->`G-20` crash).
- **Post-commit follow-up (`jam`):** Fixed two C++20 structured-binding capture warnings in `jam_SimpleShapedText.cpp:358-360`, diagnosed Windows directory-lock and `.old` install failures across `jam`/`caroline`/`ling`, and authored `D:/Poems/dev/jam/RFC-daemon-lifecycle.md` (`Status: Ready for CONDUCTOR handoff`, `0` open questions).
- **Verification:** `cast cast/spell.md --no-sign` (Instrumentalist job `5203051661261588563`, `0` errors, `0` warnings); `cast cast/spell.md --doxygen` (`CAST: jam doxygen` and `CAST: doxygen`, `0` errors, `0` warnings); full Bun conformance suite sequential across all 9 files passed `118/118` (`2,664` assertions, `0` fail, `0` lingering `Builds/Release/ling.exe` processes).
### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 32: Reduce ling daemon memory footprint and symbol cache size ✅

**Date:** 2027-01-01
**Duration:** not measured

### Agents Participated
- Primary: CONDUCTOR (agy) — authored and executed `PLAN-daemon-memory-footprint.md` Steps 1–8, verified all edits against CONTRACT, validated adversary findings `F1`–`F20` (17 resolved, 3 rejected), ran builds and conformance tests, and logged the sprint.
- Adversary: ORACLE (telecaster, Gemini Web) — independent 3-slice code audit (`F1`–`F20`) and comprehensive 21-item post-audit Doxygen pass (`cast cast/spell.md --doxygen` clean).
- Subagents: `@Librarian` (verified `libclang` `CIndexer` layout and `getClangResourcesPath` race), pre-plan `@Auditor` (Goldfish review of `PLAN-daemon-memory-footprint.md`), `@Engineer` (implementation Steps 1–8, 17 audit fixes, binary `.symbols` profiling, and Bun conformance test runs), Housekeeper (`caroline --mcp` UMI discovery and read-only git evidence), Instrumentalist (`caroline --mcp` `cast` Release builds).

### Files Modified (17 source/test/doc files + regenerated `docs/`)
- `Source/LINGModel.h:67-75,264,300`, `Source/LINGModel.cpp:30,95-102,264-295,355,426-469` — clamped `getDefaultThreads()` to `2..8`, added content-addressed `getSwapFile (swapFile, hash)`, shared `isLowerHex` via `jam::Codec::Hex::getNibble`, `pruneStaleSwapFiles()`, and named `failCacheLock` constant.
- `Source/SymbolDocument.h:17-850`, `Source/SymbolDocument.cpp:13-1151` — removed `#if JAM_WINDOWS` private-heap fallback in `open()` to unify `jam::MemoryMappedFile` cross-platform; bumped `currentFormatVersion` to `6`; deduplicated `stringPool` and document-wide `HoverEntry`; block-compressed hover text via `jam::Codec::Deflate` (`Format::zlib`, `hoverBlockSize { 32768u }`, `hoverCompressionLevel { 1 }`) with on-demand `getHoverText()`.
- `Source/Query.cpp:16-22,144,411-421,595-619` — updated `getHoverDefinition()` to `getHovers()`, updated `hover()` to `getHoverText()`, cleaned hover bindings and `jam::Utilities::ignoreUnused`.
- `Source/Index.h:287-300`, `Source/Index.cpp:94,518-537` — switched `readSwapFile()` to `mapped.isValid()`, unmapped existing unit document before installing immutable `<stem>.<hash>.symbols`, and pruned stale siblings via `LINGModel::pruneStaleSwapFiles()`.
- `Source/Processor.h:461,631-639`, `Source/Processor.cpp:1249-1301,1381-1382,1604-1622` — wired content-addressed `.symbols` paths in `IndexJob`, dropped unused `fileIndex` in `addHover`, and capped concurrent semantic `IndexJob` dispatch to `clip(poolThreads - 2, 1, 6)` using `indexJobs.size()`.
- `Source/Client.h:55-141`, `Source/Client.cpp:20-81,120-124` — deferred `FileWatcher` folder creation and listener setup into `startWatching()` only when `connectToDaemon()` fails.
- `Source/HELP.md:88` — updated `.symbols` cache path documentation to `<relative path>.<hash>.symbols`.
- `language/cLang/cast/language.cast:4705-4736`, `language/cLang/Source/language.cpp` — bounded `getOrCreatePrecompiledHeader()` with `maxCachedHeaders { 8 }` LRU eviction via `std::rotate`.
- `test/lanes.ts:45-51,454-455,499-520` — converted Windows/Linux `maxRSS` from KiB to bytes and extracted named `netstat*` constants.
- `test/lifecycle.test.ts:68,1488-1571`, `test/manifest.test.ts:148-173`, `test/run.test.ts:1058` — updated content-addressed `.symbols` assertions, added live-edit hash-pruning test, isolated `V-10`/`V-11` first daemon pass for Windows `MemoryMappedFile`, and normalized Windows path separator assertion.
- `docs/tagfile.xml`, `docs/xml/*` — regenerated Doxygen XML and tagfile across all 5 updated headers (`0` errors, `0` warnings).

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **Windows daemon RAM footprint and cross-platform mapping:** Removed `#if JAM_WINDOWS` private-heap `.symbols` loading (`Source/SymbolDocument.cpp:1011-1020`) in favor of content-addressed `<stem>.<hash>.symbols` mapped via `jam::MemoryMappedFile` on all platforms, clamped default worker threads to `2..8` (`Source/LINGModel.cpp:95-102`), capped semantic `IndexJob` concurrency to `clip(poolThreads - 2, 1, 6)` (`Source/Processor.cpp:1604-1607`), and bounded `cLang` PCH cache to `maxCachedHeaders { 8 }` (`language/cLang/cast/language.cast:4705-4736`). Peak `P-01` daemon RSS dropped from `448,266,240 B` (`427.5 MiB`) to `317,599,744–321,093,632 B` (`~303–306 MiB`, `-29%`).
- **On-disk `.symbols` size reduction:** Deduplicated `stringPool` and document-wide `HoverEntry` and block-compressed hover text with `jam::Codec::Deflate` in format version `6` (`Source/SymbolDocument.cpp:205-239,601-761,1121-1140`). Synthetic A/B `.symbols` total size dropped `-38.5%` (`35,590 B -> 21,881 B`) and text payload dropped `-85.3%` (`15,374 B -> 2,255 B`) with zero idle heap decompression cost.
- **Warm CLI overhead and Windows test defects:** Deferred `Client::watcher` setup to `Client::startWatching()` (`Source/Client.cpp:37-81`), fixed KiB-to-byte `maxRSS` scaling (`test/lanes.ts:454-455`), isolated `V-10`/`V-11` daemon passes (`test/manifest.test.ts:148-173`), and normalized forward slashes (`test/run.test.ts:1058`).
- **Adversary audit (`F1`–`F20`):** Resolved 17 findings (`F1`–`F12`, `F14`–`F16`, `F19`, `F20`) and rejected 3 with code citations (`F13`: `jam_Model.h:231-269` async `storeValue()` vs synchronous `setValue()` before `quit()`; `F17`: `Processor.h:287-291` `clearUnusedRequests()` invariant; `F18`: `AGENTS.md` out of scope and cross-platform).
- **Verification:** `cast cast/spell.md --no-sign` (`jobId: 5528355840027152647`, `0` errors, `0` warnings); `cast cast/spell.md --doxygen` (`0` errors, `0` warnings); `bun test test/carried.test.ts test/manifest.test.ts test/run.test.ts test/lifecycle.test.ts` passed `109/109` (`1,845` assertions); `P-01` cold index `2,785 ms` (`< 3,000 ms`) and peak memory `321,093,632 B` (`< 600 MB`), with `impact` `755 ms` bounded by the Windows `CreateProcess` floor (`475–623 ms` for 20x `--version`).

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 31: Move cLang framework rules from compiled C++ to manifest configuration tables ✅

**Date:** 2026-12-28
**Duration:** not measured

### Agents Participated
- Primary: CONDUCTOR (Telecaster) — executed Steps 1–7 of `PLAN-manifest-language-config.md`, ran release build and test verification, orchestrated 3-slice `/audit`, validated findings against CONTRACT, landed audit and Doxygen patches, synced root docs, verified `ninja doxygen`, and logged the sprint.
- Subagents: `@Engineer` (implementation patches, 7-fix audit patch, post-audit Doxygen pass), `@Auditor` (3 slices: ABI/Language, Model/Validator/Manifest, Processor/cLang/HELP).

### Files Modified (29 source/test/config files + generated/docs)
- `../jam/jam_syntax_tree/document/jam_LanguageInterface.h` — added `configArguments`, `configCounts`, `configRowCount` to `LanguageIndex` and `LanguageAddUnits`.
- `cast/files.md`, `cast/identifiers.md`, `cast/text.md`, `Source/generated/*` — declared five config table identifiers, column/platform identifiers, `unknownPlatform` diagnostic, and `userLanguageConfig` / `modulesManifest` filenames.
- `Source/Language.h`, `Source/BuiltInLanguage.h`, `Source/LibraryLanguage.h`, `Source/LibraryLanguage.cpp` — forwarded config row arguments through `index` and `addUnits`.
- `Source/LINGModel.h`, `Source/LINGModel.cpp` — added `getLanguageExtensions (text, origin)`, watched `~/.config/ling` for user config changes, and normalized watched folder registration.
- `Source/Validator.cpp` — validated required columns, non-empty values, `@alias` resolution in `module paths`, and `mac`/`windows`/`linux` values in `platform macros`.
- `Source/Manifest.h`, `Source/Manifest.cpp` — loaded, validated, and merged language config rows across user `~/.config/ling/*.md`, `modules/manifest.md`, and project manifest in `addDocumentConfig` / `setToolchain`.
- `Source/Processor.h`, `Source/Processor.cpp` — flattened `Id::config` rows via `getConfig()`, forwarded config to `UnitsJob` and `IndexJob`, included config in `getUnitHash()`, and scanned carried `cLang` extensions when user language folder is absent.
- `language/cLang/cast/construction.md`, `language/cLang/cast/spell.md`, `language/cLang/cast/language.cast`, `language/tokens/cast/tokens.cast` — removed all JUCE tables and hard-coded framework logic from `cLang`, parsed runtime config rows in `index` and `addUnits`, unified `SharedHeader` via `addModuleAvailable`, guarded empty config rows, and named `ToolchainValue::ignoredMacroFlag`.
- `project-info.md`, `Source/HELP.md` — documented the five language config tables, `unknown platform` diagnostic, and updated `pattern column not declared`.
- `test/fixtures.ts`, `test/lanes.ts`, `test/manifest.test.ts`, `test/lifecycle.test.ts`, `test/performance.test.ts`, `test/parity.test.ts` — added manifest validation, hot-reload recovery, carried `cLang`, and runtime config conformance tests.
- `~/.config/ling/cLang.md`, `~/.config/.gitignore` — installed user JUCE config tables and removed stale `~/.config/ling/language/cLang`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **Framework coupling in `cLang`:** Removed all hard-coded JUCE module, macro, and unit rules from compiled `cLang` code and drove them from runtime Markdown config tables (`module declarations`, `module paths`, `platform macros`, `ignored macros`, `ignored units`) merged from `~/.config/ling/*.md`, `modules/manifest.md`, and the project manifest.
- **Audit findings resolved:** Replaced duplicated `moduleDeclarations` scan in `SharedHeader` with `addModuleAvailable` (restoring `define` flag emission), guarded `rowArgumentCount > 0` in `addUnits`, replaced magic literal `1` with `ToolchainValue::ignoredMacroFlag`, extracted `addRows` helper in `Manifest.cpp`, cleaned `LINGModel.cpp` helper/alias, and updated `Source/HELP.md`.
- **Verification:** `cast cast/spell.md --no-sign` exited `0` (0 errors, 0 warnings); `bun test test/manifest.test.ts` passed (`21/21`); `bun test test/lifecycle.test.ts` config/module suite passed (`11/11`, full suite `64/64` pre-audit); `test/performance.test.ts` passed (`cold index 847 ms`, `impact 178 ms`, `peak 262.7 MB`); `ninja -C Builds/Release doxygen` exited `0` with zero warnings.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None
## Sprint 30: Cap MCP array answers at 1 MiB and refuse oversized replies ✅

**Date:** 2026-12-28
**Duration:** not measured (2026-12-27 to 2026-12-28)

### Agents Participated
- Primary: CONDUCTOR (Claude Code) — planned and implemented the MCP answer size cap, `jam` server refusal guard, `HELP.md` updates, and conformance tests G-51 to G-53.
- Primary: CONDUCTOR (Telecaster) — took over session, ran release build and full conformance suite, orchestrated 3-slice audit, landed test and Doxygen patches, verified `ninja doxygen`, and logged the sprint.
- Subagents: `@Auditor` (3 slices: Query, MCP/docs, tests), `@Engineer` (G-51 assertion fixes, post-audit Doxygen pass).

### Files Modified (8 tracked source/build files + regenerated `docs/` + 4 `jam` files)
- `Source/Query.h:680` — added `maxResultBytes`, `Query::Entries`, `getRunEnd`, `getSubtreeEnd`, and updated Doxygen comments.
- `Source/Query.cpp` — capped MCP array answers at 1 MiB with `{tier, result, total}` while keeping CLI and LSP answers unlimited (`Entries::noLimit`).
- `Source/HELP.md` and `Source/tools.json` — documented `total`, 1 MiB cap, `documentSymbol` depth count, and `^name$`/`^name`/`name$` query syntax; regenerated `tools.json` via `cast`.
- `CMakeLists.txt`, `language/core/CMakeLists.txt`, `language/page/CMakeLists.txt`, `language/cLang/Source/language.cpp` — regenerated by `cast` from updated `jam` codegen.
- `docs/` — regenerated Doxygen XML and tagfile with zero warnings (`ninja -C Builds/Release doxygen`).
- `test/lifecycle.test.ts` (gitignored) — added G-51, G-52, G-53, updated UTF-8 byte-length and non-empty result assertions, and aligned MCP expectations.
- `../jam/cast/model_context_protocol.md`, `../jam/generated/jam_ModelContextProtocol.h:109`, `../jam/jam_model_context_protocol/server/jam_ModelContextServer.h:162`, `../jam/jam_model_context_protocol/server/jam_ModelContextServer.cpp:177` — added `oversizedResult` error message and refused oversized `structuredContent` replies via `sendToolError`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Bounded MCP array responses in `ling` at 1 MiB (`maxResultBytes`) with exact `total` counts so broad queries no longer overflow the MCP client line limit.
- Added server-side oversized-reply refusal in `jam` (`ModelContextServer::sendResponse`) using `ModelContextClient::maximumLineBytes / JsonWriter::maximumEscapeLength`.
- Resolved Auditor test findings in `test/lifecycle.test.ts` (UTF-8 `Buffer.byteLength` and non-empty `> 0` assertions) and updated all affected Doxygen comments with zero warnings.

### State for Continuation
- `Builds/Release/ling` built via `cast cast/spell.md --no-sign` and verified (`bun test`: 104 pass, 0 fail; G-51 re-verified after audit fix; `P-01` cold index 806 ms, 20x `impact` 127 ms, peak memory 263,979,008 bytes).
- `~/.local/bin/ling` still holds the 2026-12-27 binary; run a signed install build when ready to deploy.
- `PLAN-mcp-answer-limit.md` deleted; `DEBT.md` is empty. Changes in `ling` and `jam` are uncommitted.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 29: Cold index performance: the three regressions of Sprint 28 resolved ✅

**Date:** 2026-12-26
**Duration:** not measured (2026-12-25 to 2026-12-26)

### Agents Participated
- Primary: CONDUCTOR (Claude Code) — wrote and executed the plan of this sprint (8 steps), validated each step, resolved the audit, compared the answers and the totals, and wrote the doxygen text.
- Subagents: `@Engineer` (code, tests, `scout` pairs), `@Auditor` (six code slices, A to F), Instrumentalist (builds and `scout`), Housekeeper (git evidence).

### Files Modified (36 in `ling`, without `docs/`)
- `language/cLang/cast/language.cast`, `language/cLang/cast/construction.md`, `language/cLang/cast/spell.md`, `language/cLang/Source/language.cpp` — the modules of a folder with no manifest share precompiled headers (`SharedHeader`, `getSharedHeaders`), so the compiler reads a common header one time. Extra passes read the `#if` regions that the command of a unit does not select (`Source/HELP.md`, Operation Words).
- `language/core/cast/core.cast`, `language/core/Source/ling_LanguageCore.h`, `language/core/Source/ling_LanguageCore.cpp` — `Texts` keeps a hash of each text and not a second copy. `Subprocess::getOutput` uses `jam::ChildProcess`. New `File::replaceWithText`. `Words::resize` and `TextMap::set` are removed.
- `Source/Processor.h`, `Source/Processor.cpp` — new `FileTimesJob` reads the file times on all workers. `UnitsJob::getParsedSize` gives the size of a unit, and the largest unit starts first.
- `Source/Index.h`, `Source/Index.cpp` — `getUses`, `getModificationTime`, and one name for the pair of path and record (`Occurrence`, `Occurrences`).
- `Source/Query.h`, `Source/Query.cpp` — `impact` searches the stored use list of a declaration. `incomingCalls` counts a call one time when a name has more than one record.
- `Source/SymbolDocument.h`, `Source/SymbolDocument.cpp` — `Builder` connects a name with no compiler record to its declaration (`addName`, `addInnerName`, `addNamedUse`, `addNamedSymbols`).
- `Source/Language.h`, `Source/Language.cpp`, `Source/LibraryLanguage.cpp` — `addLinkedSymbols` and `addNamedUses` add the uses that the compiler does not report.
- `Source/LINGModel.h`, `Source/LINGModel.cpp` — `pathRows` finds the row of a changed file with one lookup. `getExecutableHash` uses the size and the time of the executable and does not read the file. `getLanguageExtensions` parses only the extension table.
- `Source/Main.cpp`, `Source/Manifest.cpp`, `Source/Server.cpp`, `Source/Server.h` — a manifest that is not valid and a missing argument give an error. One loop reads the pattern tables. `hasEmptyFiles` is now in `LINGModel`.
- `cast/identifiers.md`, `cast/readiness.md`, `cast/text.md`, `Source/generated/*` — `completion` waits for the units that own its dependencies. Messages are corrected, and unused identifiers are removed.
- `Source/HELP.md`, `README.md`, `CLAUDE.md`, `DEBT.md` — state the present behavior.
- `carol/SPRINT-LOG.md` — four false lines of the Sprint 28 entry are corrected: `jam` has 62 source files in 47 units, and the regressions are resolved.
- `docs/xml/*`, `docs/tagfile.xml` — regenerated.
- `PLAN-cold-index-performance.md` — deleted, because the plan is complete. It was never in git.
- `test/`, `benchmark/` (gitignored) — new test P-01, cases for the audit corrections, and the `scout` manifests.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **Three regressions of Sprint 28.** The cold index, the daemon memory and `impact` are under their limits. Medians:

| Total | This sprint | Baseline or limit |
|---|---|---|
| `jam` cold | 13.91 s, and 15.19 s with less free memory | 24.30 s baseline in the same hour, 15.80 s limit |
| Daemon memory on `jam` | 3.26 GB (3.14 to 3.32 GB) | 3.64 GB baseline, 3.6 GB limit |
| `impact`, 20 calls | 503 ms | 517 ms limit |
| `impact` narrow, 20 calls | 326 ms | 362 ms limit |
| `jam` warm | 747 ms | 808 ms baseline, 802 ms limit |
| `cast` warm | 246 ms | 277 ms limit |
| `user_modules` warm | 304 ms | 357 ms limit |
| `cast` cold | 6,701 ms | 9,563 ms limit |

- **Memory pressure changes `jam` warm.** The value 747 ms applies when all memory of the daemon is resident. With less free memory, runs gave 793 to 894 ms.
- **Answers against the baseline.** 1,132,831 uses kept an answer and 438 have none now. The groups that were read are false old hits or moved positions. For hover, 1,595,572 texts are equal, 5,556 changed, 77,314 exist only before and 187,324 exist only after. The changed texts that were read are corrections.
- **Post-code audit.** Slice A gave 9 findings, B 15, C 12, D 14, E 9, and F 30 (16 for documents and 14 for tests). B15 and E9 are withdrawn after a read. Each other finding is resolved.
- **A rejected design.** Rows with `JAM_` names in `platformMacros` or `ignoredConditionMacros` put framework names into the language tables. `ling` is language agnostic.
- **Verification.** The last build (`--no-sign`) started on a clean `jam` `a2f749ac2` and has no error and no warning. The suite gives 101 pass and 0 fail on it. P-01 gives 802 ms cold, 140 ms for 20 `impact` calls and a peak of 264,011,776 bytes. The totals in the table come from the build before it, with the `jam` files of that time. P-01 gave 803 ms, 138 ms and 262,651,904 bytes on that build.
- **P-01 limits.** 3,000 ms cold, 200 ms for 20 `impact` calls, and 600,000,000 bytes, on a generated project of 48 modules (`test/performance.test.ts`).
- **Doxygen.** The lane ends with no warning. One earlier run ended with a bus error in `commentscanYYlex` of the `doxygen` program while it read `jam`. This Mac holds 12 such crash reports since 2026-12-20. A new run was clean.
- **Facts for later sessions.** The installed `ling` is an older build and does not hold this sprint. All builds, tests and totals of this sprint ran on macOS.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

