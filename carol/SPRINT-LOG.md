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

## Sprint 28: No silent gap between syntactic and semantic answers, and `impact` from the index alone ✅

**Date:** 2026-12-25
**Duration:** not measured (2026-12-24 to 2026-12-25, several sessions)

### Agents Participated
- Primary: CONDUCTOR (Claude Code) — wrote and executed the plan of this sprint (12 steps), validated each step, resolved the audit, measured the result, and wrote the doxygen text.
- Subagents: `@Engineer` (`cLang`, `Query`, `Index`, `Processor`, `jam`, tests), `@Auditor` (two plan reviews and six code slices, A to F), Instrumentalist (builds and `scout`), Housekeeper (module discovery and git evidence).

### Files Modified (51 in `ling`, without `docs/`)
- `Source/Processor.h`, `Source/Processor.cpp` — `isRequestReady` lets a request that reads symbols wait for the index when a compiler unit in its scope is already semantic. `addParseJobs (request)` and `isFileStale` compare the time of each file at the request. `isOutside` finds a request for a file that is not in the project. The index job writes the declaration around each use. `Id::isRequested` has one rule for its end.
- `Source/SymbolDocument.h`, `Source/SymbolDocument.cpp` — new `DeclarationEntry` table and new `uses` table. `SymbolRecord` names its declaration. Format version 4. `isValidBuffer` checks each position.
- `Source/Index.h`, `Source/Index.cpp` — `getRecords`, `getNameRecords`, `getDeclaration`, `hasUse`, `hasSemanticSymbols`, `hasSymbolFiles`, `unitRows`, `failedDocuments`, and `getCharacter` for a text without a tree. A number for each tree gives the use order.
- `Source/Query.h`, `Source/Query.cpp` — `impact` reads only the index, and answers `{tier, affected, total}`. An MCP array answer is `{tier, result}`. `rename` gives an error when the tree of one file cannot be read.
- `Source/Language.h`, `Source/Language.cpp`, `Source/LibraryLanguage.*`, `Source/BuiltInLanguage.h`, `Source/languages/HtmlLanguage.*`, `Source/languages/MarkdownLanguage.*` — one rule for the declaration around a use, and one shared `getSymbols` and `getParsed`. The declarations that the compiler skips come from the parse.
- `Source/LINGModel.*`, `Source/Server.*`, `Source/Main.cpp`, `Source/Manifest.cpp`, `Source/Client.*`, `Source/Operation.*`, `Source/ToolRelay.cpp` — `LINGModel::getTree`, `LINGModel::getExecutableHash`, `Client::setMessage (text)`, the MCP mark on a request row, and the connection of a running relay to the daemon of a new build.
- `language/cLang/cast/language.cast`, `language/cLang/cast/construction.md`, `language/cLang/cast/spell.md`, `language/cLang/Source/language.cpp` — in a folder with no manifest, `cLang` finds the units of each module: the module source, each source that it does not include, and the `.c` sources. It reads the `searchpaths` of a module, and the declaration block `BEGIN_JAM_MODULE_DECLARATION`. Each unit gets all files that it includes. The compiler and the SDK path are searched at the same time.
- `cast/readiness.md`, `cast/identifiers.md`, `cast/text.md`, `project-info.md`, `CMakeLists.txt`, `Source/generated/*`, `Source/tools.json`, `language/core/CMakeLists.txt`, `language/page/project-info.md`, `language/page/CMakeLists.txt` — the scope of each word, new identifiers and messages, the module tables, and the generated output.
- `Source/HELP.md`, `README.md`, `CLAUDE.md` — state the present behavior.
- `docs/xml/*`, `docs/tagfile.xml` — regenerated.
- `PLAN-ling-juce-free.md`, `mcp-samples.md` — deleted. The plan is complete on macOS.
- `test/`, `benchmark/` (gitignored) — a case for each defect and for each audit correction, and seven `scout` pairs against `d6e251a`.
- `caroline`: `Source/lanes/explore.md`, `Source/outputs.md` — the project explorer reads the answer shape `{tier, result}`.
- `jam`: `jam_Socket_posix.cpp`, `jam_Socket_windows.cpp`, `jam_StreamingSocket.*`, `jam_InterprocessTransport.*`, `jam_InterprocessConnection.cpp`, `jam_ThreadPoolJobs.h` — `disconnect` ends the wait of its reader thread with a socket shutdown, and only unfinished jobs count against the number of threads. ARCHITECT gave these files to the `jam` session, which owns and commits them.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **An answer mixed two tiers with no mark.** After an edit, `findReferences` gave 1 of 43 places and stated nothing. A request that reads symbols now waits for the index of its scope. While no unit in the scope is semantic, it still answers from the parse.
- **A syntactic array looked like a complete one.** Each MCP array answer now states its tier.
- **`impact` did not state what it left out.** The answer now has `total`. `affected` holds the first 64 declarations.
- **`impact` with a total was 24 % slower than `d6e251a`.** The query read the tree of each file only to find the declaration around a use. The index now stores this one time, when the symbols are created.
- **Lost and wrong index jobs.** Two requests at one time, moved unit rows, an undone edit and a header edit in a buffer could leave a request without an answer or a file without symbols. Tests G-01 to G-12.
- **A relay did not answer after an install.** `ling --mcp` and `ling <manifest>` kept the hash of their own build and looked for the port file of that build. The client now takes the name from the executable on the disk at each connection attempt (`LINGModel::getExecutableHash`). Test G-25. A relay of a build before this one needs one restart after the install. Later installs do not need it.
- **A definition in another `.cpp` was absent.** `goToDefinition`, `typeDefinition`, `prepareCallHierarchy` and `outgoingCalls` looked only at the file and its includes. Their scope is now the project (`cast/readiness.md`), as for `findReferences`. They wait for the complete index, and one failed unit gives them error `-32803`. Test G-31.
- **An answer came from the old text until the watcher reported the edit.** The daemon now compares the time of each file in the scope when the request arrives, and parses a changed file before it answers. The unit list still follows the build files through the watcher, because a build writes them in steps. Test G-20.
- **A damaged saved tree gave the same error until the next edit.** The failed read now removes the time of the file from its row, so the next request parses the file again. Test G-30.
- **A request for a file outside the project waited for the complete index and gave an empty answer.** The command line and MCP now get error `-32803` with `<path>: file outside the project` at once. An editor gets one message when it opens the file. Test G-32.
- **The column of a definition outside the project was a byte column.** `Index::getCharacter (source, line, column, encoding)` counts it from the text of the file in the encoding of the client. Test G-33.
- **A folder with no manifest had gaps.** Files that a module includes had symbols but no tree and no owner, so `rename` left out their edits with no message. Sources that the module source does not include had no unit. `jam` has 62 units of 45 modules now, and 13 before. Tests G-24, G-26 and G-27.
- **A compiled file lost the declarations that the compiler does not report.** The text in an `#if` region that no command selects, and the entries of a linkage block, now come from the parse. Test G-29.
- **Post-code audit.** Slices A to F gave 94 findings, 9 of them High. Each one is resolved. The corrections that change behavior:
  - The stamp of a unit holds the hash of its language library and the paths of the files that it owns, so a new owner of a header indexes it again (G-16).
  - A column after the end of a line names nothing (G-17). `isValidBuffer` rejects a damaged symbol file (V-10, V-11).
  - The words that read no compiler symbol answer also when a unit cannot index (G-19).
  - A glob row with an extension in upper case reports its files, and they stop no request (G-23).
  - `SymbolDocument::Builder` joins the records of one symbol at one name into one record.
  - `switchSourceHeader` gives `null` when the counterpart is not in the project, and ignores the case of the extension.
  - A command that gets an error reply prints its message on stderr (W-03).
  - `cLang` ends an outline entry in the file of its name.
  - `Processor::addDocument` reads `Index::unitRows` in place of a search over all units. The workers destroy the trees, and not the message thread. `rename` reads its trees on the workers.
- **Times, median, `d6e251a` against the last tree:**

| Benchmark | `d6e251a` | Last tree |
|---|---|---|
| `jam-impact`, 20 calls | 4,898 ms | 640 ms |
| `jam-impact-narrow`, 20 calls | 4,827 ms | 488 ms |
| `jam-warm` | 837 ms | 802 ms |
| `cast-warm` | 498 ms | 277 ms |
| `user-modules-warm` | 384 ms | 357 ms |
| `cast-cold` | 9,630 ms | 9,563 ms |
| `jam-cold` | 16,328 ms for 13 units | 29,910 ms for 62 units |

- **Two costs, both measured.** The time check costs 6 ms for each project request on `jam`. The complete index of `jam` takes 0.48 s for each unit against 1.26 s before, but it has 49 more units, so the first complete index takes longer. The daemon uses 4.6 to 5.0 GB on `jam`, and 3.6 GB with fewer units.
- **Verification.** Build 22 (`--no-sign`) is clean, with no error and no warning. The suite gives 83 pass and 0 fail on it. ARCHITECT built and installed `ling` build 14 and `caroline` on 2026-12-24, and the project explorer of `caroline` gives a correct answer through it.
- **Facts for later sessions.** `jam_gui_basics` is in `## help modules`, because only the help renderer draws with it. `jam_style` and `jam_graphics` stay in `## modules`, because `Index::getDecodedText` uses `jam::AnsiDocument`. A new parse for a finished row must come after `parseJobs.removeJob`, because `setJob` can put it in the place of the finished job (`Processor::handleAsyncUpdate`).

### State for Continuation
- None — sprint fully closed, nothing open.

### Debts Paid
- None

### Debts Deferred
- None

## Sprint 27: JUCE-free cutover of ling, declared MCP guidance, and a faster index than the JUCE build ✅

**Date:** 2026-12-22
**Duration:** not measured (2026-12-21 to 2026-12-22, several sessions)

### Agents Participated
- Primary: CONDUCTOR (agy, Claude Code) — executed `PLAN-ling-juce-free.md` Parts A to F, validated each step, resolved both adversary audits, wrote the doxygen text by hand on ARCHITECT's direction, and ran the conformance test.
- Adversary: ORACLE — two independent code audits: `F1` to `F122` and `F1` to `F120`.
- Subagents: `@Engineer` (implementation and audit fixes), `@Auditor` (the slices of the closure audit), Housekeeper (git evidence), Instrumentalist (builds, `scout`, `whatdbg`).

### Files Modified (249 in `ling`)
- `Source/*.{h,cpp}`, `Source/languages/*`, `help/HelpFrames.cpp` — moved from JUCE to JAM. `Source/Language.cpp` is new.
- `Source/Processor.cpp:1264-1349` — new index order: shared precompiled headers first, then parse jobs, then the other units.
- `Source/Index.cpp:69-663`, `Source/Index.h` — workers load the symbol documents of a warm start. A stored hash guards each swap file.
- `Source/Relay.cpp:81-351`, `Source/Client.cpp`, `Source/Server.cpp` — each request gets an answer, also when the daemon stops or the project has no units. Each error text appears one time.
- `language/cLang/cast/language.cast:3101-6224` — keeps the libclang file contents for one unit, and uses one index action for one pass.
- `language/core/*` — `jam_core` only. `language/core/Source/JuceHeader.h` is deleted.
- `Source/HELP.md`, `cast/tools.cast` (new), `Source/tools.json` — `HELP.md` is the one source of the MCP guidance.
- `project-info.md`, `cast/*`, `CMakeLists.txt`, `Source/generated/*` — zero JUCE build tables, the `## root` table, `@module-path`, and a `doxygen` lane.
- `docs/xml/*` — regenerated with zero warnings.
- `test/`, `benchmark/` (gitignored) — the Bun TypeScript suite replaces the Lua scripts. `scout` manifests compare `ling` with the JUCE build.
- `jam`: `jam_Thread.*`, `jam_ThreadPool.*`, `jam_CodecDeflate.*`, `cast/jam.cast`, `modules.md` — native thread stack size, a faster inflate and CRC-32, and shared `doxygen` and `bundle` blocks. `jam` commit `0e07d4861` holds them.
- `caroline`, `cast`, `saw`, `tit`, `whatdbg`, `scout`, `end`, `ggwp`, `stamp`: `project-info.md` and `cast/cmake.cast` — `CAST_MODULE_PATH` and the `## root` table.

### Alignment Check
- [x] BLESSED principles followed
- [x] NAMES.md adhered
- [x] MANIFESTO.md principles applied

### Problems Solved
- **The first JUCE-free build was slower than the JUCE build.** libclang read the same system headers again for each lookup, the warm start loaded the documents one after the other, inflate was slow, and the index order starved the parse jobs. All four are corrected. `scout` medians against the JUCE build: `jam` cold 17.42 s against 23.28 s, `jam` warm 0.97 s against 1.47 s, `cast` cold 10.58 s against 11.10 s, `cast` warm 0.50 s against 0.58 s.
- **The index depended on the thread schedule.** One libclang index action lived across units. Each pass now has its own action.
- **Requests without an answer.** A lost daemon, a project with no units and a full input buffer now give an error.
- **Adversary audits.** All 120 findings of the closure audit are resolved.
- **Verification.** `--no-sign`, `--debug`, `--profile`, `--schema` and `--doxygen` build with no error and no warning. The suite gives 44 pass, 0 fail on Release and on Debug. Parity with the JUCE build passes on `jam` and `cast`.

### State for Continuation
- All gates of `PLAN-ling-juce-free.md` are done on macOS. ARCHITECT installed the signed Release `ling 0.0.1 (74fd354)`. The suite gives 44 pass, 0 fail on the installed binary. The `caroline` daemon and older sessions use the old `ling` until they restart.
- No Windows build ran.
- The Stage 6 update of `jam/TODO-jam-clean-room-juce.md` is not committed, because the `jam` tree holds live edits of the `eve` session. The next commit of that session takes it.
- The candidate `.symbols` files of `user_modules` are 2 % smaller than those of the JUCE build. The cause is not proved. ARCHITECT stopped work on that index.
- Next: MACHINIST shortens `LING_SEARCH_GATE` and `LING_READ_GATE` in `~/.carol/claude/hooks/saw-gate.mjs` (PLAN Step 36.2).

### Debts Paid
- None

### Debts Deferred
- None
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
