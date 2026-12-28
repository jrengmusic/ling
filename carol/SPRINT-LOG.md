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

## Sprint 28: No silent gap between syntactic and semantic answers, and `impact` from the index alone (not closed: three regressions)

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
- **A folder with no manifest had gaps.** Files that a module includes had symbols but no tree and no owner, so `rename` left out their edits with no message. Sources that the module source does not include had no unit. `jam` has 47 units (62 source files) of 45 modules now, and 13 units before. Tests G-24, G-26 and G-27.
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
| `jam-cold` | 16,328 ms for 13 units | 29,910 ms for 47 units (62 source files) |

- **Three regressions, resolved in Sprint 29.** The cold index of `jam` takes 29.9 s, and the limit is 16.3 s (`d6e251a`). The daemon uses 4.6 to 5.0 GB on `jam`, and the limit is 3.6 GB (build 14). The time check of the files at each project request adds 123 ms to 20 `impact` calls (517 ms to 640 ms) and 126 ms to the narrow ones (362 ms to 488 ms).
- **Verification.** Build 22 (`--no-sign`) is clean, with no error and no warning. The suite gives 83 pass and 0 fail on it. ARCHITECT built and installed `ling` build 14 and `caroline` on 2026-12-24, and the project explorer of `caroline` gives a correct answer through it.
- **Facts for later sessions.** `jam_gui_basics` is in `## help modules`, because only the help renderer draws with it. `jam_style` and `jam_graphics` stay in `## modules`, because `Index::getDecodedText` uses `jam::AnsiDocument`. A new parse for a finished row must come after `parseJobs.removeJob`, because `setJob` can put it in the place of the finished job (`Processor::handleAsyncUpdate`).

### State for Continuation
- None. Sprint 29 resolved the three regressions that `f085066` holds, and its test P-01 checks time and memory.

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
