# RFC — Bound ling Daemon Memory Footprint and Unify Cross-Platform Mapping
Date: 2026-12-31
Status: open
Author: CONDUCTOR
Targets: D:/Poems/dev/ling

## Problem Statement

ARCHITECT observed `ling.exe daemon` holding `1.3G` RAM across `40` threads while idle (`0.0` CPU) on Windows:

> "why is ling using so much memory?
>    34256 ling             C:\Users\jreng\.local\bin\ling.exe daemon                                                                                     40 jreng       1.3G   0.0"

> "so it's ling defects? why LSP need ~2GB of RAM?"

> "why windows and mac have different memory management for libclang? ling is language agnostic, must not hardcode anything to its core engine. and libclang is crossplatform no? why memory management branched?"

> "write RFC at ling repo to fix it."

Four concrete defects drive this memory footprint:

1. `SymbolDocument::open()` branches on `#if JAM_WINDOWS` (`Source/SymbolDocument.cpp:903-913`). Windows loads every `.symbols` file into private heap memory (`jam::MemoryBlock`), while macOS uses `jam::MemoryMappedFile`.
2. `Processor::addIndexJobs()` (`Source/Processor.cpp:1603-1613`) schedules semantic `IndexJob` work onto the full `Server::pool` (`getNumCpus() - 2` threads, `8 MiB` stack per thread, `Source/LINGModel.cpp:95-101`, `Source/Processor.cpp:17-20`). High-core machines parse dozens of heavy translation units in parallel inside one process.
3. `language/cLang` stores a permanent `thread_local IndexSession` per worker thread (`language/cLang/cast/language.cast:543-564`). Each worker keeps a live `CXIndex` until daemon exit.
4. `language/cLang` appends every seen precompiled header to a process-global `static std::vector` that never evicts entries (`language/cLang/cast/language.cast:4708-4721`).

`ling` core is language-agnostic. Every core change must stay generic and hold zero knowledge of `libclang` or C++. Every `libclang` change stays inside `language/cLang`.

## Research Summary

### 1. Platform branching audit

- `ling` core holds zero `libclang` references. All `libclang` calls live in the decoupled plugin `language/cLang/cast/language.cast`.
- `language/cLang/cast/language.cast` contains only three `#ifdef _WIN32` blocks:
  - Dynamic library loader (`language/cLang/cast/language.cast:76`).
  - `_putenv_s` vs `setenv` for `LIBCLANG_NOTHREADS=1` (`language/cLang/cast/language.cast:537`).
  - DLL export attribute on `ling_get_language` (`language/cLang/cast/language.cast:8295`).
- `cLang` contains no platform branch in its `libclang` memory management. The idle heap retention difference between Windows and macOS is OS allocator behavior (Windows UCRT heap vs macOS `libmalloc`), not a `cLang` branch.
- The only `#if JAM_WINDOWS` memory branch in `ling` is `SymbolDocument::open()` (`Source/SymbolDocument.cpp:903-913`):
  - `#if JAM_WINDOWS`: calls `swapFile.loadFileAsData()` and wraps the buffer in `jam::MemoryBlock owned`.
  - `#else`: maps the file read-only with `jam::MemoryMappedFile`.
- `Source/Index.h:291` records the reason for the Windows mapping problem: `"The old symbols are removed first, because Windows does not replace a file that is mapped."`
- `D:/Poems/dev/jam/jam_core/native/jam_MemoryMappedFile_windows.cpp:19` already opens mapped files with `FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE`. However, Windows still rejects `MoveFileExW` overwrite or `DeleteFileW` on a path that holds an active `MapViewOfFile` section in any process (such as `IndexJob` reading a swap file while another workspace or `pruneOrphanedCache` deletes or overwrites that same filename).

### 2. Measured `.symbols` file sizes on disk

Measured with `saw count` on 2026-12-31 across active workspaces on this machine:

| Workspace | File | Size (bytes) | Size (MB) |
| :--- | :--- | ---: | ---: |
| `end` | `D:/Poems/dev/end/.cache/ling/2449c4f9ccc7318a/Builds/Release/CMakeFiles/END.dir/cmake_pch.cxx.symbols` | 128,129,760 | 128.1 |
| `ling` | `D:/Poems/dev/ling/.cache/ling/8181fc4909b6cda7/Builds/Release/CMakeFiles/ling.dir/cmake_pch.cxx.symbols` | 92,719,462 | 92.7 |
| `jam` (for `eve`, 5 of 34 modules) | `jam_gui_basics.cpp.symbols`, `jam_graphics.cpp.symbols`, `jam_core.cpp.symbols`, `jam_terminal.cpp.symbols`, `jam_markdown.cpp.symbols` | 87,692,321 | 87.7 |
| `eve` (2 app TUs) | `EmptyView.cpp.symbols`, `EmptyTerminalProcessor.cpp.symbols` | 1,167,330 | 1.2 |
| `AppData/Local/ling` (3 fallback TUs) | `404b1e0ca18cc447.symbols`, `489a196bd799c43f.symbols`, `503c81f7f01dbe25.symbols` | 145,960 | 0.1 |

On Windows, every byte of every open `.symbols` file is copied into private heap RAM inside `Index::symbolDocuments` (`Source/Index.h:704`). A single workspace (`end` or `eve`) copies 150–300+ MB of symbol buffers into private heap before any query runs.

### 3. Validation page-fault cost on open

- `SymbolDocument::isValidBuffer()` (`Source/SymbolDocument.cpp:778-899`) walks every `FileEntry`, `SymbolRecord`, `OutlineEntry`, `CompletionRecord`, `HoverEntry`, `InlayHintEntry`, `DiagnosticEntry`, `FixItEntry`, and `DeclarationEntry` when opening a file.
- Even under `jam::MemoryMappedFile`, that eager full-table loop faults every page of a 128 MB `.symbols` file into the working set on open.

### 4. Thread pool and semantic indexing concurrency

- `LINGModel::getDefaultThreads()` (`Source/LINGModel.cpp:95-101`) computes `max(2, getNumCpus() - 2)`.
- `Processor::getPoolOptions()` (`Source/Processor.cpp:15-21`) assigns `workerStackSizeBytes { 8 << 20 }` (`8 MiB`) to every pool thread.
- `Server` owns one shared `jam::ThreadPool pool` (`Source/Server.h:167`). On a 32-logical-CPU machine, `Server::pool` creates 30 worker threads (`240 MiB` stack address space) and pushes total daemon threads to `40`.
- `Processor::addIndexJobs()` (`Source/Processor.cpp:1603-1613`) queues every ready `IndexJob` into `Server::pool` with no separate concurrency bound. All 30 workers can execute heavy semantic indexing (`language->index(...)`, `Source/Processor.cpp:1292`) at the same time.
- In `language/cLang`, each concurrent `IndexJob` runs `libclang.parseTranslationUnit2FullArgv` or `libclang.indexSourceFileFullArgv` (`language/cLang/cast/language.cast:8101-8104`). Each in-flight Clang AST allocates tens to hundreds of megabytes simultaneously. Combined across 20–30 workers, peak heap spikes past 1–2 GB and remains resident in the Windows process working set after `disposeTranslationUnit` runs.

### 5. Unbounded lifetime of plugin state

- `getIndexSession()` (`language/cLang/cast/language.cast:558-564`) keeps a `thread_local IndexSession` (`CXIndex`) on every worker thread. Because `Server::pool` threads live until daemon exit, every `CXIndex` stays alive even when all workspaces are idle or closed.
- `getOrCreatePrecompiledHeader()` (`language/cLang/cast/language.cast:4705-4724`) stores `std::shared_ptr<const PrecompiledHeader>` in `static std::vector` `headers`. Entries hold `files`, `includers`, `selfContainedFiles`, `skippedNames`, and `readWords` (`language/cLang/cast/language.cast:4219-4225`). The vector has no size bound and never evicts entries when a `Workspace` closes.
- `Index::loadedLanguages` (`Source/Index.h:688`) keeps every loaded language DLL resident for the daemon lifetime.
- `Server::workspaces` (`Source/Server.h:168`, `Source/Server.cpp:150-162`) keeps every connected project's `Workspace` (`Index::symbolDocuments`, `declarations`, `references`, `completions`, `symbolFiles`, and up to `maxCachedDocuments { 64 }` syntax trees, `Source/Index.h:695-708,954-956`) resident together, plus `defaultTimeoutMs { 60000 }` (`Source/LINGModel.h:65`) after the last client disconnects.

## Principles and Rationale

### BLESSED pillar mapping

- **Bounds (B):** Bound semantic `IndexJob` concurrency, bound the `cLang` `PrecompiledHeader` cache size, and eliminate unbounded heap copies of `.symbols` files on Windows.
- **Lean (L):** One cross-platform `SymbolDocument::open()` path (`jam::MemoryMappedFile`) removes the `#if JAM_WINDOWS` divergence and cuts duplicate private-heap copies.
- **Explicit (E):** Make `IndexJob` concurrency and cache bounds explicit, named constants (or manifest-configured values) rather than implicit consequences of CPU core count.
- **SSOT (S):** Keep one immutable `.symbols` storage mechanism across macOS, Linux, and Windows. Content-addressed swap filenames (`<stem>.<hash>.symbols`) make each immutable snapshot self-identifying without in-place overwrite races.
- **Stateless (S):** Avoid long-lived mutable `thread_local` `CXIndex` handles when a thread is idle, or scope `CXIndex` lifetime to active indexing work.
- **Encapsulation (E):** Keep `ling` core 100% language-agnostic. `ling` core bounds generic `IndexJob` concurrency and maps generic `SymbolDocument` files. `language/cLang` alone manages `CXIndex` lifetime and `PrecompiledHeader` cache eviction.
- **Deterministic (D):** Same inputs produce the same `.symbols` filename and the same indexed tables on all platforms, regardless of OS file-locking semantics.

### Considered and rejected

1. **Hardcode `libclang` or C++ thread limits in `ling` core:** Rejected. Violates Encapsulation and ARCHITECT's explicit constraint (`"ling is language agnostic, must not hardcode anything to its core engine"`).
2. **Keep `#if JAM_WINDOWS` heap loading in `SymbolDocument::open()`:** Rejected. Violates SSOT and Bounds. Forces 150–300+ MB of private RAM per workspace on Windows when `jam::MemoryMappedFile` already exists cross-platform.
3. **Skip `SymbolDocument` validation entirely:** Rejected. Violates Bounds (`SymbolDocument.h:21` and `SymbolDocument.cpp:778` must defend against corrupt or truncated cache files). Any validation change must preserve integrity (for example, checksum verification or keeping validation intact once `mmap` + concurrency caps are measured).
4. **Spawn a separate subprocess per `IndexJob` to reclaim allocator pages immediately:** Not selected as default in this RFC because it adds IPC and process-spawn overhead on every unit; listed as an option only if bounded in-process concurrency does not meet peak/idle RSS targets.

## Scaffold

### 1. Cross-platform immutable `.symbols` mapping in `ling` core (removes `#if JAM_WINDOWS`)

Use content-addressed swap filenames (or immutable `<unit>.<hash>.symbols` files) so a writer never overwrites an open mapped file in place:

```cpp
// Source/SymbolDocument.cpp — single cross-platform path, no #if JAM_WINDOWS
std::unique_ptr<SymbolDocument> SymbolDocument::open (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family)
{
    auto mapped { std::make_unique<jam::MemoryMappedFile> (swapFile, jam::MemoryMappedFile::AccessMode::readOnly) };

    if (mapped->isValid()
        and isValidBuffer (static_cast<const uint8_t*> (mapped->getData()), mapped->getSize(), hash, languageHash, family))
        return std::make_unique<SymbolDocument> (Access {}, std::move (mapped));

    return nullptr;
}
```

When a unit re-indexes with a new `hash`:
1. The worker writes `<stem>.<newHash>.symbols` via `jam::TemporaryFile` and moves it atomically to its new unique path (zero conflict with any open mapping of `<stem>.<oldHash>.symbols`).
2. On the message thread, `Index::addBindings()` removes bindings, erases the old `SymbolDocument` (unmapping `<stem>.<oldHash>.symbols`), opens `<stem>.<newHash>.symbols`, and deletes `<stem>.<oldHash>.symbols` once unmapped (best-effort on Windows if another process maps it; `pruneOrphanedCache` cleans stale hashes later).

### 2. Generic semantic `IndexJob` concurrency cap in `ling` core (language-agnostic)

Separate heavy `IndexJob` dispatch from lightweight `ParseJob` / `DocumentJob` parallelism in `Source/Processor.h` and `Source/Processor.cpp`:

```cpp
// Source/Processor.h — generic concurrency cap, zero language-specific knowledge
static constexpr int maxConcurrentIndexJobs { 4 }; // exact default settled by Open Question 2
int activeIndexJobCount { 0 };
```

In `Processor::addIndexJobs()` (`Source/Processor.cpp:1603-1613`), submit at most `maxConcurrentIndexJobs - activeIndexJobCount` jobs from `nextIndexJobs` to `pool` at one time. When an `IndexJob` completes in `handleAsyncUpdate()`, decrement `activeIndexJobCount` and dispatch the next ready job. Lightweight `ParseJob` and `DocumentJob` tasks continue using the full `pool`.

### 3. Bounded `cLang` session and PCH cache lifetime (`language/cLang/cast/language.cast`)

Inside `language/cLang` only:
- Bound `getOrCreatePrecompiledHeader()` cache to a fixed capacity (LRU eviction) instead of an unbounded `static std::vector` (`language/cLang/cast/language.cast:4708`).
- Scope `CXIndex` lifetime per `index()` call (or evict idle `IndexSession` handles) instead of retaining one permanent `thread_local CXIndex` per thread in `Server::pool` (`language/cLang/cast/language.cast:558-564`).

## BLESSED Compliance Checklist

- [ ] Bounds — `IndexJob` concurrency, `PrecompiledHeader` cache size, and mapped `.symbols` RSS are all explicitly bounded.
- [ ] Lean — One `SymbolDocument::open()` implementation across all platforms; no `#if JAM_WINDOWS` heap fallback.
- [ ] Explicit — Concurrency and cache limits are named constants or validated manifest settings.
- [ ] SSOT — Immutable hash-named `.symbols` files are the single cache representation on macOS, Linux, and Windows.
- [ ] Stateless — No permanent idle `thread_local CXIndex` handles retained on daemon worker threads.
- [ ] Encapsulation — `ling` core stays 100% language-agnostic; all `libclang` resource management stays inside `language/cLang`.
- [ ] Deterministic — Cache naming, indexing order, and symbol output remain identical across platforms.

## Open Questions

1. **How should `SymbolDocument` eliminate the Windows `#if JAM_WINDOWS` heap fallback (`Source/SymbolDocument.cpp:903-913`)?** *(Settled by: ARCHITECT)*
   - **Option A (Recommended — SSOT, Deterministic):** Content-addressed `.symbols` filenames (`<stem>.<hash>.symbols`) with `jam::MemoryMappedFile` on all platforms. Writers create a new path per hash and delete the old file only after unmapping it; `pruneOrphanedCache` sweeps leftovers.
   - **Option B:** Keep fixed `<stem>.symbols` filenames and use `jam::MemoryMappedFile` on all platforms by guaranteeing every mapping in the daemon is erased before `overwriteTargetFileWithTemporary()`, accepting a retry or failure when two daemon processes share the same cache folder.

2. **How should `ling` core bound heavy semantic `IndexJob` concurrency (`Source/Processor.cpp:1603-1613`)?** *(Settled by: ARCHITECT)*
   - **Option A (Recommended — Bounds, Encapsulation):** Add a generic `IndexJob` concurrency limit in `Processor` (for example `min(4, poolThreads)` or `max(2, getNumCpus() / 4)`) so `ParseJob`/`DocumentJob` stay wide while heavy semantic indexing stays memory-bounded across all languages.
   - **Option B:** Cap `Server::pool` total thread count directly in `LINGModel::getDefaultThreads()` (`Source/LINGModel.cpp:95-101`, for example `clamp(getNumCpus() - 2, 2, 8)`), reducing both `8 MiB` thread stacks and peak indexing parallelism together.
   - **Option C:** Combine Option A with an optional `## daemon` `threads` row in `project-info.md` (`Source/HELP.md:316`).

3. **How should `language/cLang` manage `CXIndex` lifetime (`language/cLang/cast/language.cast:558-564`)?** *(Settled by: ARCHITECT)*
   - **Option A (Recommended — Stateless, Bounds):** Create and dispose `CXIndex` per `indexSource()` invocation (stack RAII) so `libclang` holds zero state on idle worker threads. Measure latency impact with `test/performance.test.ts` (`cold index`, `peak`).
   - **Option B:** Keep a bounded pool of `CXIndex` sessions (sized to the `IndexJob` concurrency cap) rather than `thread_local`, disposing sessions after an idle period.
   - **Option C:** Run `cLang` semantic indexing in a bounded worker subprocess (or recycled worker process) so the OS reclaims 100% of LLVM/Clang UCRT heap pages on worker recycle.

4. **Should `SymbolDocument::isValidBuffer()` (`Source/SymbolDocument.cpp:778-899`) keep eager full-table scanning or switch to a header checksum + lazy bounds checks?** *(Settled by: ARCHITECT)*
   - **Option A:** Keep full-table validation in `isValidBuffer()` first, measure Windows RSS after unifying `MemoryMappedFile` + capping `IndexJob` concurrency, and only touch validation if page-faulted working set remains high.
   - **Option B:** Store a `Wyhash` digest over the payload in `SymbolDocument::Header` (format version bump) or validate per-file ranges on first access so `open()` touches only header/file-table pages for unread units.

5. **What capacity cap should `getOrCreatePrecompiledHeader()` use (`language/cLang/cast/language.cast:4708`)?** *(Settled by: CONDUCTOR, unless ARCHITECT sets a specific number)*
   - **Option A (Recommended — Bounds):** Fixed small LRU cap (for example `maxCachedHeaders { 8 }` or `16`) inside `cLang`.
   - **Option B:** Scope `PrecompiledHeader` cache lifetime to one workspace/session via callback context rather than a process-global static vector.

## Handoff Notes

- **Target repository:** `D:/Poems/dev/ling` (do not mix with the active `eve`/`jam`/`end` sprint).
- **Baseline benchmark already exists:** `D:/Poems/dev/ling/carol/SPRINT-LOG.md:147` records the macOS Sprint 31 benchmark (`bun test test/performance.test.ts`: `cold index 847 ms`, `impact 178 ms`, `peak 262.7 MB`). Run `test/performance.test.ts` on Windows before and after changes to verify both latency and peak/idle RSS.
- **ARCHITECT's hard constraint:** `ling` core must remain strictly language-agnostic. No `libclang`, Clang, or C++ special cases in `Source/`. All `libclang` changes belong in `language/cLang/cast/language.cast` (regenerated via `cast`).
- **Existing `jam::MemoryMappedFile` on Windows:** `D:/Poems/dev/jam/jam_core/native/jam_MemoryMappedFile_windows.cpp:19` already sets `FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE`; no `jam` change is required for read-only mapping.
- **Do not touch `D:/Poems/dev/eve` from this RFC.** Return to `eve` separately for ARCHITECT's runtime test and `/log`.
