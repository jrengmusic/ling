/**
 * @file IndexWorker.h
 * @brief Isolated child-process worker executing language-plugin semantic indexing off the daemon process.
 */
#pragma once

#include <jam.h>
#include "generated/Generated.h"
#include "LibraryLanguage.h"
#include "Processor.h"
#include "SymbolDocument.h"

/**
 * @class IndexWorker
 * @brief Child-process semantic indexing endpoint hosting `LibraryLanguage::index` over a named pipe.
 *
 * Compiler front-ends retain large AST and allocator arenas inside the process that invokes them.
 * Running semantic passes inside `IndexWorker` (`ling --indexWorker:<uid>`) isolates plugin faults
 * from `Server` and returns all native heap pages to the OS when `IndexCoordinator` closes idle
 * worker slots.
 *
 * On pipe connection (`handleConnectionMade()`), sends an `Id::indexWorker` `jam::Properties`
 * handshake frame to `IndexCoordinator`. Each incoming `Id::request` frame schedules one
 * `WorkerJob` at `workerJobRow` on the single-threaded `pool`. `handleAsyncUpdate()` transmits
 * the completed `Id::result` frame back to the coordinator and releases the job. When the pipe
 * closes (`handleConnectionLost()`), cancels active work and quits the worker event loop.
 *
 * Instantiate `IndexWorker` only in child-worker CLI startup (`Application::startWorker`).
 * Daemon workspaces schedule semantic jobs through `IndexCoordinator`.
 *
 * @code{.cpp}
 * auto worker { std::make_unique<IndexWorker>() };
 * if (worker->initialiseFromCommandLine (commandLine, Id::indexWorker.toString()))
 *     activeWorker = std::move (worker);
 * @endcode
 *
 * @see IndexCoordinator, LibraryLanguage, SymbolDocument, Processor
 */
class IndexWorker : public jam::ChildProcessWorker,
                    public jam::AsyncUpdater
{
public:
    /** @brief Constructs the worker endpoint with a single-thread `pool` sized via `Processor::getPoolOptions (1)`. */
    IndexWorker();

    /** @brief Stops any running `WorkerJob` and cancels pending async harvest notifications before teardown. */
    ~IndexWorker() override;

    /**
     * @brief Decodes a coordinator `jam::Properties` frame (`Id::request` or `Id::cancel`) on the pipe reader thread.
     * @param message Binary `jam::Properties` payload received from `IndexCoordinator`.
     */
    void handleMessageFromCoordinator (const jam::MemoryBlock& message) override;

    /** @brief Sends the `Id::indexWorker` readiness handshake frame to `IndexCoordinator` once the pipe connects. */
    void handleConnectionMade() override;

    /** @brief Aborts active indexing work and calls `jam::ApplicationBase::quit()` when the coordinator closes the pipe. */
    void handleConnectionLost() override;

private:
    /**
     * @class WorkerJob
     * @brief Background `ThreadPoolJob` running one `LibraryLanguage::index` pass and serializing its `SymbolDocument`.
     *
     * Streams C ABI callbacks from the loaded language plugin into `SymbolDocument::Builder`,
     * links declaration indices from syntax `jam::Document` trees, and either writes a
     * content-addressed `.symbols` file atomically (`Id::swap`) or attaches an in-memory
     * `jam::MemoryBlock` (`Id::result`) when unsaved editor overlay buffers override disk files.
     *
     * @code{.cpp}
     * jobs.setJob (pool, workerJobRow, std::make_unique<WorkerJob> (*this, requestTree, std::move (language)));
     * @endcode
     */
    class WorkerJob final : public jam::ThreadPoolJob
    {
    public:
        /**
         * @brief Captures the request tree, loaded language plugin, unit working directory, and ownership path sets.
         * @param ownerToUse Owning `IndexWorker` notified via `AsyncUpdater` on completion.
         * @param requestToUse Decoded `Id::request` `jam::Properties` payload from `IndexCoordinator`.
         * @param languageToUse Shared loaded language plugin, or `nullptr` if loading failed.
         */
        WorkerJob (IndexWorker& ownerToUse,
                   jam::Properties requestToUse,
                   std::shared_ptr<const LibraryLanguage> languageToUse);

        /**
         * @brief Executes `runLanguageIndex()` on `pool` and marks this job finished on `owner`.
         * @return `jam::ThreadPoolJob::jobHasFinished`.
         */
        jam::ThreadPoolJob::JobStatus runJob() override;

        /** @brief Outgoing `Id::result` `jam::Properties` tree populated on `pool` and read on the message thread after `isFinished`. */
        jam::Properties reply;
        /** @brief Atomic completion latch required by `jam::ThreadPoolJobs<WorkerJob>::setFinished()`. */
        std::atomic<bool> isFinished { false };

    private:
        /**
         * @brief Packs null-terminated C argument, buffer, and config arrays, invokes `language->index`, and stamps `finalHash`.
         * @param buffers `Id::buffers` child tree holding unsaved editor overlay texts.
         * @param languageInfo `Id::language` child tree carrying plugin binary path and `Id::hash`.
         */
        void runLanguageIndex (const jam::Properties& buffers, const jam::Properties& languageInfo);

        /**
         * @brief Sorts emitted records, links syntax declarations, and writes `.symbols` to disk or `reply` memory.
         * @param buffers `Id::buffers` child tree (non-empty forces in-memory serialization without touching disk cache).
         * @param languageInfo `Id::language` child tree carrying the plugin binary hash.
         * @param finalHash Content and output-stamp hash identifying the resulting `SymbolDocument`.
         */
        void finalizeResult (const jam::Properties& buffers, const jam::Properties& languageInfo, int64_t finalHash);

        /**
         * @brief Normalizes builder file paths and populates declaration and use indices from syntax `jam::Document` trees.
         * @param buffers Unsaved editor overlay buffers overriding disk files.
         * @param documents `Id::documents` child tree mapping file paths to source hashes and `.swap` paths.
         * @param languageHash Hash of the loaded language plugin binary.
         * @param family Zero-based language family identifier.
         * @return `true` when every referenced `documentInfo` entry loaded a valid syntax `jam::Document`.
         */
        bool addDeclarations (const jam::Properties& buffers, const jam::Properties& documents, int64_t languageHash, int family);

        /**
         * @brief Loads or parses the syntax `jam::Document` for one file from overlay `buffers`, `.swap` cache, or disk.
         * @param buffers Unsaved editor overlay buffers checked first.
         * @param documentInfo `Id::documents` row holding `Id::path`, `Id::hash`, and `Id::swap`.
         * @param languageHash Language binary hash validated against `.swap` headers.
         * @param family Language family validated against `.swap` headers.
         * @return Parsed syntax `jam::Document`, or `nullptr` if the disk file disappeared or changed mid-pass.
         */
        std::unique_ptr<jam::Document> loadDocument (const jam::Properties& buffers, const jam::Properties& documentInfo, int64_t languageHash, int family) const;

        /**
         * @brief Determines whether another compilation unit or an external system directory owns `recordPath`.
         * @param recordPath File path reported by the language plugin (relative to `directory` or absolute).
         * @return `true` when `recordPath` is not in `ownedPaths` and either belongs to `foreignPaths` or lies outside `roots`.
         */
        bool isForeign (const char* recordPath) const;

        /**
         * @brief Resolves a plugin outline slot index to its per-file `SymbolDocument` parent outline index.
         * @param parent Slot index returned by an earlier `addOutline` call, or negative for top-level.
         * @param pathIndex Builder file index of the child outline record.
         * @return Per-file parent outline index, or `SymbolDocument::noParent` when top-level or cross-file.
         */
        int getOutlineParent (int parent, int pathIndex) const;

        /** @brief Populates the `jam::LanguageCallbacks` C function table bound to `this` `WorkerJob`. @return Callback table for `LanguageIndex`. */
        jam::LanguageCallbacks makeCallbacks();

        /**
         * @brief C callback forwarding one symbol occurrence into `SymbolDocument::Builder::addSymbol`.
         *
         * @param context      Opaque pointer to the active `WorkerJob`.
         * @param recordPath   Null-terminated source path owning the occurrence.
         * @param line         1-based source line.
         * @param column       1-based byte column.
         * @param symbol       64-bit symbol identifier.
         * @param nameLength   Byte length of the symbol token.
         * @param role         Bitmask of `jam::LanguageRole` flags.
         * @param type         Plugin token type identifier.
         * @param hover        Unit-wide hover index from `addHover()`, or `noHover`.
         * @param typeSymbols  Optional array of associated type symbol identifiers.
         * @param typeCount    Number of entries in `typeSymbols`.
         */
        static void addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount);
        /**
         * @brief C callback forwarding hover documentation into `SymbolDocument::Builder::addHover`.
         *
         * @param context         Opaque pointer to the active `WorkerJob`.
         * @param recordPath      Null-terminated source path requesting the hover entry (unused for unit-wide interning).
         * @param text            Null-terminated UTF-8 hover signature text.
         * @param definitionPath  Null-terminated canonical definition file path, or empty string.
         * @param line            1-based definition start line.
         * @param column          1-based definition start byte column.
         * @param endLine         1-based definition end line.
         * @param endColumn       1-based definition end byte column.
         * @return Unit-wide hover index, or `noHover` when cancelled.
         */
        static int addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn);
        /**
         * @brief C callback forwarding one inlay hint into `SymbolDocument::Builder::addInlayHint`.
         *
         * @param context       Opaque pointer to the active `WorkerJob`.
         * @param recordPath    Null-terminated source path owning the hint.
         * @param line          1-based anchor line.
         * @param column        1-based anchor byte column.
         * @param label         Null-terminated hint display text.
         * @param type          LSP inlay hint kind.
         * @param paddingLeft   Non-zero when leading space padding is requested.
         * @param paddingRight  Non-zero when trailing space padding is requested.
         */
        static void addInlayHint (void* context, const char* recordPath, int line, int column, const char* label, int type, int paddingLeft, int paddingRight);
        /**
         * @brief C callback forwarding one compiler diagnostic into `SymbolDocument::Builder::addDiagnostic`.
         *
         * @param context     Opaque pointer to the active `WorkerJob`.
         * @param recordPath  Null-terminated source path owning the diagnostic.
         * @param line        1-based start line.
         * @param column      1-based start byte column.
         * @param endLine     1-based end line.
         * @param endColumn   1-based end byte column.
         * @param severity    LSP diagnostic severity level.
         * @param message     Null-terminated diagnostic message text.
         */
        static void addDiagnostic (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int severity, const char* message);
        /**
         * @brief C callback deduplicating and recording an outline node in `builder`.
         *
         * @param context          Opaque pointer to the active `WorkerJob`.
         * @param recordPath       Null-terminated source path owning the declaration.
         * @param line             1-based start line.
         * @param column           1-based start byte column.
         * @param endLine          1-based end line.
         * @param endColumn        1-based end byte column.
         * @param nameLength       Byte length of the unqualified declaration name.
         * @param qualifierLength  Byte length of any leading scope qualifier.
         * @param type             Plugin token type mapped to an LSP `SymbolKind`.
         * @param parent           Handle returned by an enclosing `addOutline()` call, or `noParent`.
         * @return Handle into `outlineSlots` for child `parent` references, or `noParent` when skipped.
         */
        static int addOutline (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int nameLength, int qualifierLength, int type, int parent);
        /**
         * @brief C callback deduplicating `(scopeSymbol, symbol)` and forwarding one completion item.
         *
         * @param context      Opaque pointer to the active `WorkerJob`.
         * @param recordPath   Null-terminated source path owning the completion candidate.
         * @param scopeSymbol  Enclosing scope symbol identifier, or `0` for global scope.
         * @param symbol       Candidate member symbol identifier.
         * @param label        Null-terminated completion label.
         * @param insertText   Null-terminated insertion text or snippet.
         * @param type         Plugin token type mapped to an LSP `CompletionItemKind`.
         * @param flags        Visibility bitmask (`SymbolDocument::privateCompletionFlag`).
         */
        static void addCompletion (void* context, const char* recordPath, unsigned long long scopeSymbol, unsigned long long symbol, const char* label, const char* insertText, int type, int flags);
        /**
         * @brief C callback forwarding one compiler fix-it replacement into `SymbolDocument::Builder::addFixIt`.
         *
         * @param context     Opaque pointer to the active `WorkerJob`.
         * @param recordPath  Null-terminated source path owning the fix-it.
         * @param line        1-based start line.
         * @param column      1-based start byte column.
         * @param endLine     1-based end line.
         * @param endColumn   1-based end byte column.
         * @param text        Null-terminated replacement text.
         */
        static void addFixIt (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, const char* text);
        /**
         * @brief C callback forwarding one direct `(derivedSymbol, baseSymbol)` inheritance edge into `builder`.
         *
         * @param context        Opaque pointer to the active `WorkerJob`.
         * @param recordPath     Null-terminated source path declaring the derived class.
         * @param derivedSymbol  Symbol identifier of the derived class.
         * @param baseSymbol     Symbol identifier of the direct base class.
         */
        static void addBase (void* context, const char* recordPath, unsigned long long derivedSymbol, unsigned long long baseSymbol);
        /**
         * @brief C callback capturing the plugin's failure diagnostic text into `result`.
         *
         * @param context      Opaque pointer to the active `WorkerJob`.
         * @param messageText  Null-terminated error message text.
         */
        static void addMessage (void* context, const char* messageText);

        /** @brief Owning `IndexWorker` woken via `AsyncUpdater` when `runJob()` completes. */
        IndexWorker& owner;
        /** @brief Immutable `Id::request` `jam::Properties` tree describing the compilation unit and workspace paths. */
        jam::Properties request;
        /** @brief Loaded shared language plugin executing `index`, `parse`, and `addDeclarations`. */
        std::shared_ptr<const LibraryLanguage> language;
        /** @brief Working directory of the compilation unit used to normalize relative file paths. */
        jam::String directory;
        /** @brief Canonical file paths owned by this compilation unit (`Id::dependencies`). */
        jam::HashSet<jam::String> ownedPaths;
        /** @brief Canonical file paths owned by prerequisite units (`Id::prerequisites`). */
        jam::HashSet<jam::String> foreignPaths;
        /** @brief Declared workspace `## root` directories bounding project file ownership. */
        jam::Array<jam::File> roots;
        /** @brief Accumulator serializing v7 `SymbolDocument` sections for this unit. */
        SymbolDocument::Builder builder;
        /** @brief Deduplication map from folded 8-field outline hashes to per-file outline indices. */
        jam::HashMap<int64_t, int> outlineKeys;
        /** @brief Maps plugin-visible outline handles to `(fileIndex, outlineIndex)` pairs. */
        jam::Array<std::pair<int, int>> outlineSlots;
        /** @brief Deduplication set of folded `(scopeSymbol, symbol)` keys within this unit pass. */
        jam::HashSet<int64_t> completionKeys;
        /** @brief Latest failure diagnostic recorded by `addMessage` or `.symbols` swap write. */
        jam::Result result { jam::Result::ok() };
    };

    /** @brief Harvests finished `jobs` on the message thread and sends each `job.reply` frame to `IndexCoordinator`. */
    void handleAsyncUpdate() override;

    /**
     * @brief Looks up or dynamically loads and caches the `LibraryLanguage` binary at `libraryPath`.
     * @param libraryPath Full filesystem path to the extracted shared language plugin.
     * @return Shared `LibraryLanguage` wrapper, or `nullptr` if loading fails.
     */
    std::shared_ptr<const LibraryLanguage> getOrLoadLanguage (const jam::String& libraryPath);

    /** @brief Fixed single-slot key in `jobs` because each `IndexWorker` executes one unit at a time. */
    static constexpr int workerJobRow { 0 };

    /** @brief Cache of loaded `LibraryLanguage` plugins keyed by full shared-library path. */
    jam::HashMap<jam::String, std::shared_ptr<const LibraryLanguage>> languages;
    /** @brief Single-thread worker pool sized with `Processor::getPoolOptions (1)` (`8 MiB` stack). */
    jam::ThreadPool pool;
    /** @brief Keyed RAII job table owning the active `WorkerJob` on `pool`. */
    jam::ThreadPoolJobs<WorkerJob> jobs;

    JAM_DECLARE_NON_COPYABLE (IndexWorker)
};
