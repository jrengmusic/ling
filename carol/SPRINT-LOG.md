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

## Sprint 26: Instantaneous syntactic indexing buffer, atomic semantic promotion, and 1-call impact ✅

**Date:** 2026-12-02
**Duration:** 01:15

### Agents Participated
- Primary: ORACLE / TELECASTER — benchmarked `codegraph` 1.6.7 vs `ling` on `jam` and `caroline`, extracted clean-room isomorphic patterns (provenance tier, single-pass syntactic extraction, bounded 2-hop impact BFS), implemented Layer-1 syntactic indexing with atomic Layer-2 semantic promotion under `MANIFESTO.md`/`CODING.md`/`NAMES.md`, built via `cast cast/spell.md --no-sign` with zero warnings, verified `test/mcp.lua` and cold stale-index promotion, and logged Sprint 26.

### Files Modified (19 total)
- `Source/SymbolDocument.h:22-30,90,418-420`, `Source/SymbolDocument.cpp:305,400,451,488` — added `SymbolDocument::Tier` (`none`, `syntactic`, `semantic`), repurposed `Header::reserved` to `Header::tier`, bumped `currentFormatVersion` to `3`, and added `getTier()`.
- `Source/Index.h:280-288,522-527`, `Source/Index.cpp:10-14,264-340,636-646` — enforced monotonic promotion in `Index::addBindings` (`addSyntacticBindings` never downgrades `Tier::semantic`; `addSemanticBindings` atomically replaces `Tier::syntactic` and frees superseded single-file syntactic buffers), retained syntactic documents in `isUnitRetained`, and added `Index::getTier`.
- `Source/LibraryLanguage.h:122-135`, `Source/LibraryLanguage.cpp:10-19,93-218` — implemented single-pass `LibraryLanguage::getSymbols` and wired `LibraryLanguage::parse` to emit `Tier::syntactic` records and outlines with `SyntacticGroup::symbol` vs `SyntacticGroup::callable` Wyhash disambiguation.
- `Source/Processor.h:170-177`, `Source/Processor.cpp:181,197-201,346-384,485-558,1470-1490` — added `isStrictCommand` lookup table, split `isRequestReady` into fast-lane (`Id::isParsed`) vs strict-lane (`Id::isIndexed`), wired `Id::isParsed` property updates and `Id::impact` event dispatch, and restricted `isUnitStale` / `updateUnitOnDiskEdit` / `setIndexed` semantic checks to `Tier::semantic`.
- `Source/Query.h:216-223,609-630`, `Source/Query.cpp:1441-1551` — added `Query::impact` (bounded 2-hop transitive BFS over `Index::references`, max 64 affected declarations, returning `{tier, affected}` with `tier` read from SSOT `files[Id::isIndexed]`).
- `Source/ToolRelay.cpp:31`, `Source/tools.json:287-318` — registered `impact` MCP tool (14 total tools).
- `cast/identifiers.md`, `cast/parameters.md`, `cast/readiness.md`, `Source/generated/*` — added `affected`, `impact`, `isParsed`, `semantic`, `syntactic`, `tier` identifiers and `Id::impact` parameter/readiness entries.
- `test/baseline/mcp.txt` (gitignored) — updated expected MCP tool count from `13` to `14`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **>60 s stale-index block on read-only queries:** `Processor::isRequestReady` previously blocked all navigation queries until full `libclang` `IndexJob` passes completed. Added single-pass `Tier::syntactic` extraction in `LibraryLanguage::getSymbols` (already called by `ParseJob`), split readiness into fast-lane (`Id::isParsed`) vs strict-lane (`Id::isIndexed`), and enforced monotonic promotion in `Index::addBindings` so `Tier::semantic` atomically replaces `Tier::syntactic` with zero shadow store. Verified on cold stale-index `ling`: `goToDefinition` answered in `97.1 ms`, `impact` answered in `16.0 ms` (`tier="syntactic"`), and background `IndexJob` promoted to `tier="semantic"` in `6.0 s` (`8.9 ms` query, `7/7` unique declarations).
- **Constructor-vs-type shadowing in syntactic mode:** Separated syntactic `Wyhash` symbol IDs into `SyntacticGroup::symbol` vs `SyntacticGroup::callable` so constructors never shadow class/struct types.
- **Multi-hop caller traversal overhead:** Added 1-call `impact` MCP tool executing a deterministic 2-hop BFS over `Index::references` bounded to 64 affected declarations.
- **Verification:** `cast cast/spell.md --no-sign` exited `0` with zero compiler and zero linker warnings; `nvim --headless -l test/mcp.lua` passed (`14` tools).

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 25: Enforce Validator contract, automatic lane selection, plain-language errors, and deterministic indexing ✅

**Date:** 2026-11-29
**Duration:** 03:30

### Agents Participated
- Primary: TELECASTER — diagnosed `RFC-index-defects-and-lane-selection.md` defects, implemented full `Validator` manifest/build rule set and automatic lane selection, fixed duplicate `goToDefinition`, stale-index race, mid-session watcher death, and silent empty errors, authored 49-case Pandoc-grid `test/COVERAGE.md` (41/49 verified green), ran full `MANIFESTO.md`/`CODING.md`/`NAMES.md` audit, resolved 3 audit findings (DRY `Validator::getFlagValue`, Lean 30/3 decomposition of `Validator::isValidBuild`, `Validator::addRules`, and `Manifest` `getToolchainArgument`), completed zero-warning Doxygen pass across all 6 modified headers, rebuilt Debug and Release (`~/.local/bin/ling`), and logged Sprint 25.

### Files Modified (17 total)
- `Source/Validator.h`, `Source/Validator.cpp` — added `@alias` index rule, pattern-table column/empty rules, `ninja -C` flag rule, shared `Validator::getFlagValue`, and `Validator::isValidBuild` (explicit lane + `compile_commands.json` JSON parse + `.ninja_deps` existence).
- `Source/Manifest.h`, `Source/Manifest.cpp` — added automatic lane selection (newest `.ninja_log` with `compile_commands.json`, else `debug`, else default), always attaches all lane `Id::buildFiles`, and delegates build/lane validation to `Validator::isValidBuild`.
- `Source/Processor.h`, `Source/Processor.cpp` — added `Processor::getRequestError` to surface `files[Id::message]` instead of silent `[]`, fixed `Processor::setIndexed` stale-index race (`hasNoIndexPending` required), extracted `Processor::addPrerequisiteJobs`, proactively re-indexed active indexed units on disk edits in `Processor::updateUnitOnDiskEdit`, and carried/deduplicated `buildFiles` and `messages` in `Processor::UnitsJob`.
- `Source/Query.h` — deduplicated resolved `record.symbol` identifiers in `Query::applyToDeclarations` using `jam::HashSet<juce::int64>`.
- `Source/LINGModel.h`, `Source/LINGModel.cpp` — walked missing `Id::buildFiles` parents up to nearest existing ancestor directory before `watcher.addFolder`.
- `Source/Server.h`, `Source/Server.cpp` — gated `ling/noPort` in `hasEmptyFiles()` and `valueTreeChildAdded()` on absence of `files[Id::message]`.
- `Source/HELP.md` — documented automatic lane selection.
- `cast/files.md`, `cast/text.md`, `Source/generated/*` — added build-file identifiers and plain-language diagnostic strings.
- `language/cLang/cast/construction.md`, `language/cLang/cast/language.cast`, `language/cLang/Source/language.cpp` — always register `compile_commands.json` and `.ninja_deps` via `callbacks.addBuildFile`, skip `ninja -t deps` when `unitRows.size() == 0`, and emit plain-language build diagnostics.
- `test/COVERAGE.md` — created 49-case Pandoc-grid QC/QA coverage matrix covering Validator, lane selection, LSP features, staleness, watcher recovery, and error reporting.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **Duplicate `goToDefinition` locations:** Multiple `SymbolRecord` entries for the same `record.symbol` visited declarations twice in `Query::applyToDeclarations`. Deduplicated `record.symbol` with `jam::HashSet<juce::int64>` (`Source/Query.h:424-439`).
- **Stale-index silent `[]` race:** `Processor::setIndexed` (`Source/Processor.cpp:470`) marked files indexed while an `IndexJob` was pending whenever old symbols existed, letting queries read stale line numbers. Required `hasNoIndexPending` before `isIndexed` becomes `true`, and proactively re-indexed already-indexed units on disk edits (`Source/Processor.cpp:1444-1459`).
- **Mid-session watcher death and silent unbuilt errors:** `language.cast` skipped `callbacks.addBuildFile` on missing/corrupt DBs and `LINGModel::valueTreeChildAdded` passed missing build directories to `watcher.addFolder`. Always register all lane `Id::buildFiles`, walk up to nearest existing parent directory (`Source/LINGModel.cpp:251-257`), validate build readiness once in `Validator::isValidBuild`, and surface `files[Id::message]` on unindexed requests (`Source/Processor.cpp:329-342`) while skipping `ling/noPort` (`Source/Server.cpp:89-96`).
- **Automatic deterministic lane selection:** When no explicit `--<lane>` is given, `Manifest` picks the newest built lane by `.ninja_log` mtime (requiring `compile_commands.json`), else `debug`, else default (`Source/Manifest.cpp:253-300`).
- **Verification:** Rebuilt Debug (`Builds/Debug/ling_artefacts/Debug/ling`) and Release (`/Users/jreng/.local/bin/ling`, 74,487,144 bytes, 2026-11-29 15:57). Verified `ling goToDefinition .../tit/project-info.md .../tit/Source/TITView.h 11 29` returns single `jam_TerminalView.h:7` location (`rc=0`), `nvim --headless -l test/mcp.lua "$(command -v ling)" ./project-info.md` exits `PASS`, `41 / 49` cases in `test/COVERAGE.md` verified green, and Doxygen reports zero warnings across all 6 modified headers.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 24: Establish swap file parent directory invariant in LINGModel::getOrCreateSwapFile ✅

**Date:** 2026-11-29
**Duration:** 00:20

### Agents Participated
- Primary: TELECASTER — verified `RFC-symbols-swap-parent-directory.md`, traced regression to `def7b81`, implemented `LINGModel::getOrCreateSwapFile`, updated `Processor::addJob` and `Processor::addIndexJob`, ran solo contract audit, verified runtime fix on cold cache directory, added Doxygen block, and logged Sprint 24.

### Files Modified (3 total)
- `Source/LINGModel.h:166-176` — declare `LINGModel::getOrCreateSwapFile` and add Doxygen documentation.
- `Source/LINGModel.cpp:206-213` — implement `LINGModel::getOrCreateSwapFile` to create the swap parent directory and assert `wasOk()`, keeping `getSwapFile` read-only.
- `Source/Processor.cpp:1186,1222` — switch `Processor::addJob` and `Processor::addIndexJob` to `model.getOrCreateSwapFile` and remove manual `createDirectory()` from `Processor::addJob`.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **Missing `.symbols` swap parent directory (`-32803: swap file not written: ...: No such file or directory`):** Commit `def7b81` moved `files::lingSwap` to `<swap>/<relative>` while `files::lingSymbols` stayed under `<swap>/<projectName>/<relative>`. `Processor::addJob` created the parent directory for `.swap` only, so `.symbols` writes failed deterministically for any new `<projectName>` hash or subdirectory. Added `LINGModel::getOrCreateSwapFile` on the path owner (`LINGModel`'s existing `get` / `getOrCreate` family) and switched both write callers to it. Verified `~/.local/bin/ling` (built 2026-11-29 05:59) creates `tit/.cache/ling/f511b7292c3b0a4a/Source/{Main,TITView}.cpp.symbols`, and verified cold deletion of `.cache/ling/d66d8864576bde42` followed by `ling documentSymbol project-info.md Source/Client.cpp` exits 0 and writes `.cache/ling/d66d8864576bde42/Source/Client.cpp.symbols` (1,209,185 bytes). Doxygen check on `Source/LINGModel.h` produces zero warnings for `getOrCreateSwapFile`.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 23: Restore repeated-reference goToDefinition by removing suppressRedundantReferences ✅

**Date:** 2026-11-27
**Duration:** 00:15

### Agents Participated
- Primary: COUNSELOR — reproduced `goToDefinition` failures on `Client.cpp:14:15` and `Client.cpp:23:30`, traced the root cause to `IndexOptionFlags::suppressRedundantReferences`, validated the fix, and logged Sprint 23.
- Subagents: `@Pathfinder` (Neovim LSP config inspection, CLI probes, `benchmark/mcp.md` rebuild and verification, git status collection), `@Engineer` (`language/cLang/language.cast:415` fix).

### Files Modified (1 total)
- `language/cLang/language.cast:415` — removed `IndexOptionFlags::suppressRedundantReferences` from `indexOptions` while keeping `indexImplicitTemplateInstantiations` removed so `libclang` emits every reference inside a lexical scope.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- `goToDefinition` returned empty results on repeated references inside the same function or constructor initializer (`Source/Client.cpp:14:15` `: juce::InterprocessConnection (true)` and `Source/Client.cpp:23:30` `LINGModel::coalesceMs`) because `IndexOptionFlags::suppressRedundantReferences` (`CXIndexOpt_SuppressRedundantRefs`) dropped them. Removed the flag at `language/cLang/language.cast:415`, rebuilt `/Users/jreng/.local/bin/ling` via `benchmark/mcp.md` (`exitCode 0`, `epoch` `6.01 s`), and verified both positions return their definitions (`juce_InterprocessConnection.h:64` and `Source/LINGModel.h:13`).

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 22: Demand-driven indexing, resource confinement, shared daemon, and cold-build efficiency ✅

**Date:** 2026-11-27
**Duration:** 08:30

### Agents Participated
- Primary: COUNSELOR — planned Parts 1–4, validated each step against CONTRACT, diagnosed cold-build bottlenecks and runtime defects via `scout` and `whatdbg`, validated all 7 `@Auditor` DCF fixes and the post-audit Doxygen pass.
- Subagents: `@Pathfinder` (codebase discovery, `scout` profiling and MCP accuracy runs, Doxygen pass across 13 headers), `@Engineer` (Parts 1–4 implementation, 7 audit fixes, cold-build optimizations, `addOwnedContainers` cycle fix, `setIndexed` hang fix), `@Auditor` (single sprint-end contract sweep).

### Files Modified (37 source/config files + regenerated `docs/xml/` + plan/RFC)
- `Source/SymbolDocument.h`, `Source/SymbolDocument.cpp` — bumped binary format to v2, sorted `SymbolRecord` at creation, added `getHash()`.
- `Source/Index.h`, `Source/Index.cpp` — removed `Index::records`, added lifetime-stable `unitPathIndex` keying, incremental `removeDocuments()`, `UnitOwners` with `roots` and local-directory ownership pass, bounded LRU document cache (`maxCachedDocuments = 64`) with `DocumentScope`.
- `Source/LINGModel.h`, `Source/LINGModel.cpp` — added `getDefaultThreads()`, `defaultCoalesceMs`, binary-hash `getDaemonName()`, `isWithinRoots()`, and shared `.swap` paths inside roots.
- `Source/Manifest.h`, `Source/Manifest.cpp` — added configurable `coalesce` in `## daemon` and updated default thread count.
- `Source/Processor.h`, `Source/Processor.cpp` — added demand-driven `requestUnit()`/`requestAllUnits()`, non-destructive background rebuilds, shared `ThreadPool` injection, burst normal-priority worker pool, root-scoped `UnitsJob`, and `hasIndex()` check in `setIndexed (int)`.
- `Source/Query.h`, `Source/Query.cpp` — added `appendHoverDefinition()` fallback for external SDK definitions and `DocumentScope` pinning.
- `Source/Server.h`, `Source/Server.cpp` — implemented multi-workspace `Server::Workspace` registry sharing one `ThreadPool` with per-workspace idle eviction.
- `Source/Client.h`, `Source/Client.cpp`, `Source/Connection.h`, `Source/Connection.cpp`, `Source/Operation.h`, `Source/Operation.cpp`, `Source/Relay.h`, `Source/Relay.cpp`, `Source/ToolClient.h`, `Source/ToolClient.cpp`, `Source/ToolRelay.h`, `Source/ToolRelay.cpp` — routed clients to the binary-hashed shared daemon and sent workspace manifest metadata on attach.
- `Source/Main.cpp`, `Source/Validator.cpp`, `Source/HELP.md`, `cast/identifiers.md`, `cast/text.md`, `Source/generated/*` — updated daemon lock, CLI/profiler startup, `Id::coalesce`, help text, and `runDaemon` Doxygen block.
- `language/cLang/language.cast`, `language/cLang/construction.md` — pruned foreign callbacks/outlines/macros/completions, added lazy `addForeignBaseCompletions()`, fixed `addOwnedContainers()` include-cycle loop, removed `indexImplicitTemplateInstantiations`, added `suppressRedundantReferences`, and set `LIBCLANG_NOTHREADS=1`.
- `PLAN-demand-driven-indexing-and-efficiency.md` — marked Steps 1.1–5.2 complete.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- Cold index build exceeded 9 minutes on `end` due to unrooted JUCE headers returning `isForeign == false`, eager foreign completions, `Nexus.cpp` stealing module headers, and `indexImplicitTemplateInstantiations` taking 50.7% CPU. Fixed root containment in `UnitOwners::isForeign`, added local-directory header ownership, pruned foreign callbacks with lazy base completions, tuned `indexOptions`, and scaled worker pool to `max(2, cpus - 2)`. Verified cold build dropped to `34.08 s` (>16x faster), warm build dropped to `1.34 s` (`-90.0%` vs `13.36 s` baseline), and `.symbols` disk size dropped >10x.
- `IndexContext::addOwnedContainers()` looped infinitely on cyclic includes (`whatdbg` trace on PID `61569`). Guarded traversal with `not ownedContainers.contains (includers.at (current))` (`language/cLang/language.cast:3219`).
- Failed `ParseJob` on `hasIndex() == false` files (such as `Source/tools.json`) left `files[Id::isIndexed]` permanently `false`, hanging `scope == Id::files` requests. Fixed `Processor::setIndexed (int)` (`Source/Processor.cpp:446-456`); verified `--debug` failed-toolchain probe exits `0` in `3 s`.
- Resolved all 7 `@Auditor` DCF findings and completed the post-audit Doxygen pass across all 13 modified headers and `Source/Main.cpp:406-413`.

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None
