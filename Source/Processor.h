#pragma once
/**
 * @file Processor.h
 * @brief The engine of ling: it keeps the index current and answers the requests.
 */
#include <jam.h>
#include "generated/Generated.h"
#include "LINGModel.h"
#include "Index.h"
#include "Query.h"
#include "Language.h"

/**
 * @class Processor
 * @brief Builds only the part of the index that the requests need, and answers each request when that part is ready.
 *
 * An index of all units of a large project takes long, and most requests touch few units. The processor therefore
 * parses every file, which is fast, and indexes a unit only when a request needs it.
 *
 * It has no function for a request. Append an `Id::request` row to a connection of the model, and the processor
 * writes `Id::result` on the row. In between it works in three steps, and each step is one type of worker job:
 *
 * 1. `UnitsJob` asks each language for the translation units of the toolchain. The result is the `files` tree: one
 *    row for each file, with the compiler arguments, the dependencies and the prerequisites of each unit.
 * 2. `ParseJob` builds the syntax tree of one file, or reads it from a swap file.
 * 3. `IndexJob` runs the compiler front end on one unit and collects its symbols, or reads them from a swap file.
 *
 * Each file row has the properties `Id::isParsed` and `Id::isIndexed`. A request runs when the rows that it needs have
 * the property that it needs. The commands of `isStrictCommand()` wait for `Id::isIndexed`, because a partial answer
 * would be wrong: a rename must change every use. All others wait for `Id::isParsed` only.
 *
 * All state changes run on the message thread. A job holds a copy or a shared pointer of what it reads, and gives its
 * result back through `handleAsyncUpdate()`, so the index needs no lock.
 *
 * @code{.cpp}
 * LINGModel model;
 * Processor processor { model };
 * Manifest manifest { model };
 *
 * model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
 * connection.appendChild (request);
 * @endcode
 *
 * @see Index, Query, Language
 */
class Processor : public jam::Properties::Listener,
                  public jam::AsyncUpdater
{
public:
    /** @brief Maps a command, a property or a tree type to the function that acts on it. */
    using Events = jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (jam::Properties&)>;

    /**
     * @brief Creates a processor with its own worker pool, for a process with one project.
     *
     * @param newModel  Model of the run. It must outlive the processor.
     */
    explicit Processor (LINGModel& newModel);

    /**
     * @brief Creates a processor that uses the worker pool of the caller.
     *
     * The daemon serves more than one project. With one pool, all projects together use the number of threads that is
     * correct for the machine.
     *
     * @param newModel    Model of the project. It must outlive the processor.
     * @param sharedPool  Worker pool with the options from `getPoolOptions()`. It must outlive the processor.
     */
    Processor (LINGModel& newModel, jam::ThreadPool& sharedPool);

    /** @brief Stops listening, and waits for each job that runs. A shared pool keeps the jobs of its other users. */
    ~Processor() override;

    /**
     * @brief Returns the folder of the language libraries that the executable carries, and unpacks them on the first call.
     *
     * The system can load a library only from a file. The name of the folder is a hash of the libraries, so a build with
     * other libraries gets a new folder. The function then deletes the older folders.
     *
     * @return Folder with one child folder for each language.
     */
    static jam::File getOrCreateLanguages();

    /**
     * @brief Returns the options of a worker pool that can run the compiler front end.
     *
     * A parser calls itself for each nested expression and template. The default stack of a thread can be too small for
     * that, so each worker gets a stack of 8 MiB.
     *
     * @code{.cpp}
     * jam::ThreadPool pool { Processor::getPoolOptions (LINGModel::getDefaultThreads()) };
     * @endcode
     *
     * @param threadCount  Number of workers.
     * @return Options for the constructor of `jam::ThreadPool`.
     */
    static jam::ThreadPool::Options getPoolOptions (int threadCount);

    /**
     * @brief Calls a function for each document of the index, for a report about the complete project.
     *
     * @code{.cpp}
     * processor.applyToDocuments ([] (std::string_view path, const jam::Document& document, const Index& index)
     * {
     *     printDocument (path, document, index);
     * });
     * @endcode
     *
     * @tparam Function  Callable with the signature `void (std::string_view, const jam::Document&, const Index&)`.
     * @param function   Called one time for each document.
     */
    template <typename Function>
    void applyToDocuments (const Function& function) const
    {
        index.applyToDocuments (function);
    }

    /**
     * @brief Indexes every unit, with no request.
     *
     * A profile run uses it to measure the complete index. The daemon does not, because it indexes on demand.
     */
    void requestAllUnits();

private:
    /** @brief Returns whether `unit` is a translation unit that is row `rowIndex` or lists it as a dependency. */
    static bool hasDependency (const jam::Properties& unit, int unitIndex, int rowIndex);
    /** @brief Returns whether `unit` or one of its dependencies, other than `rowIndex`, has a pending `ParseJob`. */
    bool hasParseJob (const jam::Properties& unit, int unitIndex, int rowIndex) const;
    /** @brief Returns whether `unit` or one of its dependencies has an open in-memory buffer. */
    bool hasOpenBuffer (const jam::Properties& unit) const;
    /** @brief Returns the translation-unit row that owns `path`, or an invalid tree when no unit owns it. */
    jam::Properties getUnit (std::string_view path) const;
    /** @brief Builds the null-delimited argument buffer for indexing `unit`. */
    jam::Array<char> getArguments (const jam::Properties& unit) const;
    /** @brief Appends a null-terminated argument string to `arguments`. */
    static void addArgument (jam::Array<char>& arguments, std::string_view argument);
    /** @brief Returns pointers to each null-terminated entry in `arguments`. */
    static jam::Array<const char*> getArgumentPointers (const jam::Array<char>& arguments);
    /** @brief Computes the content/argument hash for `unit`. */
    int64_t getUnitHash (const jam::Properties& unit, int unitIndex, const jam::Array<char>& arguments) const;
    /** @brief Folds the unit hash with whether the `Id::output` file of `unit` exists. */
    int64_t getUnitStamp (const jam::Properties& unit, int unitIndex, const jam::Array<char>& arguments) const;
    /**
     * @brief Connects each command, property and tree type to its function. Called one time, by the constructors.
     */
    void registerEvents();
    /** @brief Dispatches a single ready request row through `events` or `bufferEvents`. */
    void runRequest (jam::Properties& request);
    /** @brief Returns whether all required indexing/parsing work for `request` is complete. */
    bool isRequestReady (const jam::Properties& request) const;
    /** @brief Returns whether `command` needs the index of each unit in its scope, because a partial answer would be wrong. */
    static bool isStrictCommand (const jam::Identifier& command);
    /** @brief Resolves the effective query scope identifier for `request`. */
    jam::Identifier getScope (const jam::Properties& request) const;
    /** @brief Collects translation-unit row indices referenced by `request`. */
    jam::Array<int> getUnitRows (const jam::Properties& request) const;
    /** @brief Collects row indices that failed indexing or parsing for `request`. */
    jam::Array<int> getFailedRows (const jam::Properties& request) const;
    /** @brief Joins error/diagnostic messages associated with `rows`. */
    jam::String getMessage (const jam::Array<int>& rows) const;
    /** @brief Returns the failure message for `request`, if any. */
    jam::String getRequestError (const jam::Properties& request) const;
    /** @brief Prioritizes background jobs needed to satisfy `request`. */
    void moveRequestJobsToFront (const jam::Properties& request);
    /** @brief Runs all pending requests that are ready. */
    void runRequests();
    /** @brief Enqueues diagnostic update requests for `file`. */
    void addDiagnosticRequests (const jam::Properties& file);
    /** @brief Sets `Id::isParsed` and `Id::isIndexed` on the file row at `rowIndex` from its pending jobs and unit symbols. */
    void setIndexed (int rowIndex);
    /** @brief Sets the readiness of `unit` (at `unitIndex`) and of each dependency row that it owns. */
    void setUnitIndexed (const jam::Properties& unit, int unitIndex);
    /** @brief Sets the readiness of the `files` child and the overlay job counts from all rows and pending jobs. */
    void setIndexed();

    /** @brief Handles new children added under `parentTree`. */
    void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;
    /** @brief Handles children removed from `parentTree`. */
    void childRemoved (jam::Properties& parentTree, jam::Properties& childWhichHasBeenRemoved, int indexFromWhichChildWasRemoved) override;
    /** @brief Removes `Id::isRequested` from each file row that no pending request or queued `IndexJob` needs. */
    void clearUnusedRequests();
    /** @brief Loads built-in and configured language definitions. */
    void addLanguages();
    /** @brief Registers built-in languages and returns the count added. */
    int addBuiltInLanguages();
    /** @brief Enqueues parse jobs for eligible rows in `files`. */
    void addJobs (const jam::Properties& files);
    /** @brief Reacts to tracked property changes on `tree`. */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
    /** @brief Enqueues a parse job for `row` at `rowIndex`. */
    void addJob (const jam::Properties& row, int rowIndex);

    /**
     * @struct ParseJob
     * @brief Worker job running syntactic parse (or swap-file load) and optional inline `SymbolDocument`.
     */
    struct ParseJob : public jam::ThreadPoolJob
    {
        /** @brief Constructs a parse job for one file row (from disk, swap file, or open buffer). */
        ParseJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, const jam::File& swapFileToUse, std::shared_ptr<const Language> languageToUse, int64_t languageHashToUse, int familyToUse, std::optional<jam::String> bufferToUse);
        /** @brief Executes the parse or swap-file load on a worker thread and flags `isFinished`. */
        JobStatus runJob() override;
        /** @brief Parses UTF-8 source text into `document` and optional `symbols`. */
        void parseText (std::string_view view);

        Processor& owner;
        int rowIndex { 0 };
        jam::String path;
        jam::File swapFile;
        std::shared_ptr<const Language> language;
        int64_t languageHash { 0 };
        int family { 0 };
        int64_t sourceHash { 0 };
        std::optional<jam::String> buffer;
        std::unique_ptr<jam::Document> document;
        std::unique_ptr<SymbolDocument> symbols;
        jam::Result result { jam::Result::ok() };
        jam::Time modificationTime;
        std::atomic<bool> isFinished { false };
    };

    /**
     * @struct IndexJob
     * @brief Worker job running semantic unit indexing via `Language::index()` callbacks.
     *
     * Builds a `SymbolDocument` from the language plugin's C-ABI callbacks and writes the result
     * atomically via `jam::TemporaryFile`.
     */
    struct IndexJob : public jam::ThreadPoolJob
    {
        /** @brief Constructs a semantic indexing job for a single translation unit. */
        IndexJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, std::string_view directoryToUse, jam::Array<char> argumentsToUse, int64_t hashToUse, const jam::File& symbolSwapFileToUse, int64_t languageHashToUse, std::shared_ptr<const Language> languageToUse, int familyToUse, jam::Array<jam::String> bufferPathsToUse, jam::Array<jam::String> bufferTextsToUse, std::shared_ptr<const Index::UnitOwners> unitOwnersToUse);
        /** @brief Reads the symbol swap file, or indexes the unit into a temporary file, on a worker thread, and flags `isFinished`. */
        JobStatus runJob() override;
        /** @brief Invokes `Language::index()` with the static C-ABI callback table to populate `builder`. */
        void addSymbols();

        /** @brief C-ABI callback recording a symbol reference/definition and optional type symbols. */
        static void addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount);
        /** @brief C-ABI callback recording hover text and definition range; returns hover slot index. */
        static int addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn);
        /** @brief C-ABI callback recording an inlay hint entry. */
        static void addInlayHint (void* context, const char* recordPath, int line, int column, const char* label, int type, int paddingLeft, int paddingRight);
        /** @brief C-ABI callback recording a diagnostic entry. */
        static void addDiagnostic (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int severity, const char* message);
        /** @brief C-ABI callback recording a document outline node; returns outline slot index. */
        static int addOutline (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int nameLength, int qualifierLength, int type, int parent);
        /** @brief C-ABI callback recording a code-completion item. */
        static void addCompletion (void* context, const char* recordPath, unsigned long long scopeSymbol, unsigned long long symbol, const char* label, const char* insertText, int type);
        /** @brief C-ABI callback recording a fix-it text replacement edit. */
        static void addFixIt (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, const char* text);
        /** @brief C-ABI callback that sets `result` to a unit index failure with `messageText`. */
        static void addMessage (void* context, const char* messageText);

        /** @brief Number of outline fields hashed into the outline deduplication key. */
        static constexpr int outlineFieldCount { 8 };

        /** @brief Maps a raw outline parent index to its remapped slot for `pathIndex`. */
        int getOutlineParent (int parent, int pathIndex) const;
        /** @brief Returns whether another unit owns `recordPath`, or no unit owns it and it lies outside the roots. */
        bool isForeign (const char* recordPath) const;

        Processor& owner;
        int rowIndex { 0 };
        jam::String path;
        jam::String directory;
        jam::Array<char> arguments;
        int64_t hash { 0 };
        jam::File symbolSwapFile;
        int64_t languageHash { 0 };
        std::shared_ptr<const Language> language;
        int family { 0 };
        jam::Array<jam::String> bufferPaths;
        jam::Array<jam::String> bufferTexts;
        std::shared_ptr<const Index::UnitOwners> unitOwners;
        SymbolDocument::Builder builder;
        std::unique_ptr<SymbolDocument> symbols;
        jam::Array<std::pair<int, int>> outlineSlots;
        jam::HashMap<int64_t, int> outlineKeys;
        jam::HashSet<int64_t> completionKeys;
        jam::Result result { jam::Result::ok() };
        std::unique_ptr<jam::TemporaryFile> temporary;
        std::atomic<bool> isFinished { false };
    };

    /**
     * @struct UnitsJob
     * @brief Worker job discovering translation units via `Language::addUnits()` callbacks.
     *
     * Collects deduplicated `FileRow` entries with dependency and prerequisite row indices.
     */
    struct UnitsJob : public jam::ThreadPoolJob
    {
        /**
         * @struct FileRow
         * @brief Deduplicated translation-unit or dependency entry discovered by `UnitsJob`.
         */
        struct FileRow
        {
            /** @brief Canonical source file path for this row. */
            jam::String path;
            /** @brief Language family index, or `-1` when unassigned. */
            int family { -1 };
            /** @brief Working directory used when indexing this translation unit. */
            jam::String directory;
            /** @brief Build output artifact path associated with this translation unit. */
            jam::String output;
            /** @brief Compiler driver argument list when this row represents a translation unit. */
            std::optional<jam::Strings> arguments;
            /** @brief Indices into `fileRows` of header or source dependencies within workspace roots. */
            jam::Array<int> dependencies;
            /** @brief Indices into `fileRows` of prerequisite files that must be built or indexed first. */
            jam::Array<int> prerequisites;
        };

        /** @brief Constructs a translation-unit discovery job for a toolchain configuration. */
        UnitsJob (Processor& ownerToUse, jam::Array<char> argumentsToUse, jam::Array<int> argumentCountsToUse, std::string_view directoryToUse, std::string_view cacheDirectoryToUse, jam::HashMap<int, std::shared_ptr<const Language>> languagesToUse, jam::HashMap<jam::String, int> familiesToUse, jam::Array<jam::File> rootsToUse, jam::Strings buildFilesToUse, jam::Strings messagesToUse);
        /** @brief Runs `Language::addUnits()` discovery on a worker thread and flags `isFinished`. */
        JobStatus runJob() override;

        /** @brief C-ABI callback registering a discovered translation unit with its arguments and edges. */
        static void addUnit (void* context, const char* path, const char* directory, const char* output, const char* const* arguments, int argumentCount, const char* const* dependencies, int dependencyCount, const char* const* prerequisites, int prerequisiteCount);
        /** @brief C-ABI callback recording a build-system file watched for re-discovery. */
        static void addBuildFile (void* context, const char* path);
        /** @brief C-ABI callback appending a discovery diagnostic or status message. */
        static void addMessage (void* context, const char* text);

        /** @brief Returns the existing or newly created `fileRows` index for `path`. */
        int getOrCreatePathIndex (std::string_view path, int family);
        /** @brief Maps an array of file paths to `fileRows` indices. */
        jam::Array<int> getOrCreatePathIndices (const char* const* filePaths, int filePathCount, int family);
        /** @brief Maps dependency paths within workspace roots to `fileRows` indices. */
        jam::Array<int> getOrCreateDependencyIndices (const char* const* filePaths, int filePathCount, int family);
        /** @brief Returns whether `file` resides within any configured root directory. */
        bool isWithinRoots (const jam::File& file) const;

        Processor& owner;
        jam::Array<char> arguments;
        jam::Array<int> argumentCounts;
        jam::String directory;
        jam::String cacheDirectory;
        jam::HashMap<int, std::shared_ptr<const Language>> languages;
        jam::HashMap<jam::String, int> families;
        jam::Array<jam::File> roots;
        jam::Array<FileRow> fileRows;
        jam::Strings paths;
        jam::Strings buildFiles;
        jam::Strings messages;
        std::atomic<bool> isFinished { false };
    };

    /** @brief Sentinel row index indicating no matching file or unit row. */
    static constexpr int noRow { -1 };

    /** @brief Enqueues or queues a replacement `IndexJob` for `row` at `rowIndex`. */
    void addIndexJob (jam::Properties row, int rowIndex);
    /** @brief Starts each queued `IndexJob` whose prerequisites are indexed, and requests the prerequisites of the others. */
    void addIndexJobs();
    /** @brief Schedules semantic index jobs required by `request`. */
    void addIndexJobs (const jam::Properties& request);
    /** @brief Schedules prerequisite jobs declared by `unit`. */
    void addPrerequisiteJobs (const jam::Properties& files, const jam::Properties& unit);
    /** @brief Requests semantic indexing for the unit at `unitRow`. */
    void requestUnit (int unitRow);
    /** @brief Merges finished `IndexJob` symbols into `index`. */
    void addBindings (IndexJob& job);
    /** @brief Drains completed background jobs and dispatches ready requests on the message thread. */
    void handleAsyncUpdate() override;
    /** @brief Enqueues a parse job for the updated `file` row when its language is loaded. */
    void setFile (const jam::Properties& file);
    /** @brief Applies a `setBuffer` event to update an in-memory buffer. */
    void setBuffer (jam::Properties& request);
    /** @brief Applies a `removeBuffer` event to close an in-memory buffer. */
    void removeBuffer (jam::Properties& request);
    /** @brief Sends a `path` change for the file row of the buffer, then removes `request` or answers it with null. */
    void setBufferChange (jam::Properties& request);
    /** @brief Enqueues a parse job for each file row of the family of `languageRow`. */
    void setLanguageHash (const jam::Properties& languageRow);
    /** @brief Loads or reloads a language plugin described by `languageRow`. */
    void setLanguage (jam::Properties languageRow);
    /** @brief Commits a finished `ParseJob` document and optional inline symbols into `index`. */
    void addDocument (ParseJob& job);
    /** @brief Returns whether `unit` needs semantic re-indexing. */
    bool isUnitStale (const jam::Properties& unit, int unitIndex) const;
    /** @brief Queues an `IndexJob` for `unit` after a disk edit when the unit is stale, active, and has no pending parse. */
    void updateUnitOnDiskEdit (const jam::Properties& unit, int unitIndex, int finishedRowIndex);
    /** @brief Starts translation-unit discovery for the active toolchain. */
    void addUnitsJob();
    /** @brief Builds a `UnitsJob` configured for `toolchain`. */
    std::unique_ptr<UnitsJob> getUnitsJob (const jam::Properties& toolchain);
    /** @brief Applies completed `UnitsJob` results to the model file rows. */
    void setUnitsJobs();
    /** @brief Replaces the `files` child of the model with `files` and reports its message. */
    void setFiles (const jam::Properties& files);

    LINGModel& model;
    Index index;
    Query query;
    jam::ThreadPoolJobs<ParseJob> parseJobs;
    jam::HashMap<int, std::unique_ptr<IndexJob>> indexJobs;
    jam::HashMap<int, std::unique_ptr<IndexJob>> nextIndexJobs;
    jam::ThreadPoolJobs<UnitsJob> unitsJobs;
    std::unique_ptr<jam::ThreadPool> ownedPool;
    std::reference_wrapper<jam::ThreadPool> pool;
    Events events;
    Events bufferEvents;
    Events propertyEvents;
    Events childEvents;

    JAM_DECLARE_NON_COPYABLE (Processor)
};
