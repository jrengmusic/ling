/**
 * @file Processor.h
 * @brief The engine of ling: it keeps the index current and answers the requests.
 */
#pragma once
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
 * the property that it needs:
 *
 * - A command of `isSyntaxCommand()` reads no compiler symbol. It waits for the parse only.
 * - A command of `isStrictCommand()` waits for the index, because a partial answer would be wrong: a rename must change
 *   every use.
 * - Each other command can answer from the parse, but only while no unit in its scope has compiler symbols. A symbol has
 *   one number from the parse and another one from the compiler. With both in the index, an answer would leave out uses
 *   and say nothing, so the request then waits for the index of its scope. The answer tells its tier.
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
    /**
     * @brief Tells whether the text of a unit can still change, because a parse of one of its files is not complete.
     *
     * An index job before the end of the parse would use the hash of the old text, and run two times.
     *
     * @param unit       Row of the unit.
     * @param unitIndex  Index of that row in the `files` tree.
     * @param rowIndex   Row of the parse that the caller handles now. It counts as complete. `Index::UnitOwners::noRow` excludes nothing.
     * @return `true` when at least one file of `unit` still has an unfinished parse job.
     */
    bool hasParseJob (const jam::Properties& unit, int unitIndex, int rowIndex) const;
    /**
     * @brief Checks whether a unit already has a running or queued index job.
     *
     * Prevents duplicate front-end runs when multiple requests or edits touch the same unit.
     *
     * @param unitRow  Zero-based row index of the unit in the `files` tree.
     * @return `true` when `indexJobs` or `nextIndexJobs` holds a job for `unitRow`.
     */
    bool hasIndexJob (int unitRow) const;
    /**
     * @brief Checks whether an editor holds an open buffer for the unit or one of its dependencies.
     *
     * Active editor units re-index immediately after each edit without waiting for an explicit query.
     *
     * @param unit  Unit row in the `files` tree.
     * @return `true` when the unit path or any dependency path has a row in `Id::buffers`.
     */
    bool hasOpenBuffer (const jam::Properties& unit) const;
    /**
     * @brief Finds the unit row that owns a file path.
     *
     * Maps a header to its chosen translation unit so single-file queries locate semantic bindings.
     *
     * @param path  Full file path to look up.
     * @return Owning unit row in the `files` tree, or an invalid `jam::Properties` when no unit owns `path`.
     */
    jam::Properties getUnit (std::string_view path) const;
    /**
     * @brief Packs the compiler arguments of a unit into one contiguous null-terminated byte array.
     *
     * Workers take ownership of the flat buffer by move. Call `getArgumentPointers()` on the worker to build an `argv` view
     * without copying string bytes.
     *
     * @param unit  Unit row holding `Id::arguments`.
     * @return Contiguous buffer of null-terminated UTF-8 argument strings.
     */
    jam::Array<char> getArguments (const jam::Properties& unit) const;
    /**
     * @brief Appends one null-terminated argument string to a flat argument buffer.
     *
     * @param arguments  Destination buffer built for `getArgumentPointers()`.
     * @param argument   UTF-8 argument text without a trailing null byte.
     */
    static void addArgument (jam::Array<char>& arguments, std::string_view argument);
    /**
     * @brief Builds an `argv` pointer array over a null-delimited argument buffer.
     *
     * Each pointer addresses storage inside `arguments` directly. Do not mutate or reallocate `arguments` while the
     * pointers remain in use.
     *
     * @param arguments  Flat null-delimited buffer from `getArguments()` or `getConfig()`.
     * @return Ordered pointers to the start of each null-terminated argument.
     */
    static jam::Array<const char*> getArgumentPointers (const jam::Array<char>& arguments);
    /**
     * @brief Packs the model's `Id::config` rows into one flat argument buffer and per-row counts.
     *
     * Language front ends run on worker threads and cannot read `LINGModel`. This snapshot transfers every configuration
     * row in two flat arrays.
     *
     * @return Pair of the null-delimited argument bytes and the argument count of each row.
     */
    std::pair<jam::Array<char>, jam::Array<int>> getConfig() const;
    /**
     * @brief Computes a hash over every input that determines the semantic symbols of a unit.
     *
     * Folds the compiler arguments, the language library hash, the source hash of each dependency, and the owned file
     * paths. Owned paths matter because a unit skips foreign headers. When ownership shifts, the new owner must re-index
     * even if source text and flags stay unchanged.
     *
     * @param unit       Unit row in the `files` tree.
     * @param unitIndex  Zero-based row index of `unit` in the `files` tree.
     * @param arguments  Packed compiler arguments from `getArguments()`.
     * @return 64-bit input hash before `getUnitStamp()` folds in build-output presence.
     */
    int64_t getUnitHash (const jam::Properties& unit, int unitIndex, const jam::Array<char>& arguments) const;
    /**
     * @brief Returns the binary hash of the loaded language library for a family.
     *
     * Invalidates cached syntax and symbol swap files when a language plugin changes on disk.
     *
     * @param family  Language family identifier.
     * @return 64-bit hash of the loaded library binary, or `0` when the family has no library.
     */
    int64_t getLanguageHash (int family) const;
    /**
     * @brief Adds to the hash of a unit whether its build output exists.
     *
     * A precompiled header is the output of its unit. When it is deleted, the unit must run again, although no input changed.
     *
     * @param unitHash  Result of `getUnitHash()`.
     * @param output    Build output of the unit. It does not exist for a unit without an output.
     * @return Stamp of the symbol file.
     */
    static int64_t getUnitStamp (int64_t unitHash, const jam::File& output);
    /** @brief Connects each command, property and tree type to its function. Called one time, by the constructors. */
    void registerEvents();
    /**
     * @brief Answers one request, or gives it an error.
     *
     * A request whose file has no readable tree gets an error that names the file. An empty answer would tell the user
     * that nothing is there. The function also writes the tier of the answer on the request.
     *
     * @param request  Row that is ready, from a connection of the model.
     */
    void runRequest (jam::Properties& request);
    /**
     * @brief Tells whether an answer to a request would be correct now.
     *
     * The class text gives the rule for each type of command. A project with no files is never ready: the daemon tells its
     * clients that there is nothing to ask (`LINGModel::hasEmptyFiles()`).
     *
     * @param request  Row with the command and the file.
     * @return `true` when the index holds current data for the scope of `request`.
     */
    bool isRequestReady (const jam::Properties& request) const;
    /**
     * @brief Checks whether every row in the scope of a request sets a readiness property.
     *
     * @param request            Row with the command and the file.
     * @param readinessProperty  `Id::isParsed` or `Id::isIndexed`.
     * @return `true` when every row in the scope of `request` sets `readinessProperty` to `true`.
     */
    bool hasReadyRows (const jam::Properties& request, const jam::Identifier& readinessProperty) const;
    /**
     * @brief Checks whether every unit in the scope of a request holds current semantic symbols.
     *
     * Testing `Id::isIndexed` alone is insufficient because an active parse can invalidate its unit upon completion. This
     * check also requires that no unit in scope waits on a pending parse job.
     *
     * @param request  Request row holding the command and target file.
     * @return `true` when every unit in scope holds semantic symbols and has no pending parse.
     */
    bool isRequestIndexed (const jam::Properties& request) const;
    /**
     * @brief Checks whether any unit in the scope of a request already holds compiler symbols.
     *
     * Syntactic and semantic passes assign different symbol identifiers. Once one unit in scope holds semantic symbols,
     * answering from syntactic bindings omits cross-tier matches.
     *
     * @param request  Request row holding the command and target file.
     * @return `true` when at least one unit in scope sets `Id::isIndexed`.
     */
    bool hasSemanticUnit (const jam::Properties& request) const;
    /**
     * @brief Checks whether any active connection waits for the given command.
     *
     * Allows `ParseJob` to retain parsed syntax trees in memory only while an active structural query needs them.
     *
     * @param command  Command identifier to match across connection children.
     * @return `true` when at least one unanswered request row matches `command`.
     */
    bool hasPendingRequest (const jam::Identifier& command) const;
    /**
     * @brief Checks whether a command requires full semantic indexing across its scope.
     *
     * Commands such as rename or impact cannot degrade to syntactic approximations because partial results corrupt caller
     * edits or blast-radius reports.
     *
     * @param command  Command identifier to classify.
     * @return `true` when `command` must wait for semantic symbols.
     */
    static bool isStrictCommand (const jam::Identifier& command);
    /**
     * @brief Checks whether a command answers strictly from the syntax tree and source text.
     *
     * Syntax commands never wait for compiler indexing and continue to work when a unit fails to compile.
     *
     * @param command  Command identifier to classify.
     * @return `true` when `command` reads only syntactic state.
     */
    static bool isSyntaxCommand (const jam::Identifier& command);
    /**
     * @brief Tells whether a request names a file that is not in the project.
     *
     * No work can make such a request ready, so it gets its answer at once and does not wait for the index. While the search
     * for the units runs, the list of files is not complete, and no file counts as outside.
     *
     * @param request  Row with the command and the file. A search by name is never outside.
     * @return `true` when unit discovery is complete and the request targets a path outside the project.
     */
    bool isOutside (const jam::Properties& request) const;
    /**
     * @brief Returns how far a request looks, so that a question about one file does not wait for the project.
     *
     * The table `map::Readiness` holds the scope of each command:
     *
     * - `Id::file`: the unit that owns the file.
     * - `Id::dependencies`: that unit, and the owner of each file that it includes. A completion needs it, because the unit
     *   that owns an included header holds the members of its types.
     * - `Id::files`: the project. A command that follows a symbol to its definition or to its uses needs it, because these
     *   can be in a unit that the file does not include.
     *
     * @param request  Request row holding the command and optional target file.
     * @return Scope of the command. A file without a row gives `Id::files`, because no row holds its readiness.
     */
    jam::Identifier getScope (const jam::Properties& request) const;
    /**
     * @brief Collects the unit row indices required to answer a request.
     *
     * Provides the single source of truth for request readiness, error reporting, and on-demand job scheduling.
     *
     * @param request  Request row holding the command and optional target file.
     * @return Unit row indices in the `files` tree, or an empty array when the target file lies outside the project.
     */
    jam::Array<int> getUnitRows (const jam::Properties& request) const;
    /**
     * @brief Collects the unit rows in the scope of a request that failed semantic indexing.
     *
     * @param request  Request row to inspect.
     * @return Row indices in `getUnitRows (request)` that carry a non-empty `Id::message`.
     */
    jam::Array<int> getFailedRows (const jam::Properties& request) const;
    /**
     * @brief Formats the diagnostic messages of failed rows into one newline-separated string.
     *
     * @param rows  File or unit row indices carrying `Id::message`.
     * @return Formatted failure report with each row's path prefix.
     */
    jam::String getMessage (const jam::Array<int>& rows) const;
    /**
     * @brief Returns the blocking error message for a request, if any.
     *
     * Reports empty projects, files outside the project, syntax failures, or compiler failures on strict commands before
     * `runRequest()` executes.
     *
     * @param request  Request row to validate.
     * @return Human-readable error message, or an empty string when `request` can proceed.
     */
    jam::String getRequestError (const jam::Properties& request) const;
    /**
     * @brief Hoists the queued parse and index jobs needed by a request to the front of the thread pool.
     *
     * Keeps interactive queries responsive while background jobs wait in the queue.
     *
     * @param request  Pending request row whose scope jobs take priority.
     */
    void moveRequestJobsToFront (const jam::Properties& request);
    /**
     * @brief Answers each request that is ready.
     *
     * It first collects the ready requests, because an answer changes the rows of a connection. An edit in that list can
     * make a later request wait again, so the function tests each one a second time.
     */
    void runRequests();
    /**
     * @brief Appends a synthetic diagnostics request to each LSP editor connection after a file updates.
     *
     * Pushes fresh compiler or parse diagnostics to connected editors without waiting for the client to poll.
     *
     * @param file  Updated file row in the `files` tree.
     */
    void addDiagnosticRequests (const jam::Properties& file);
    /**
     * @brief Updates `Id::isIndexed` and `Id::isParsed` on one file row from active job and index state.
     *
     * Writes `Id::isIndexed` before `Id::isParsed`. Changing `Id::isParsed` triggers request evaluation, so listeners must
     * already see the updated `Id::isIndexed` value.
     *
     * @param rowIndex  Zero-based row index in the `files` tree.
     */
    void setIndexed (int rowIndex);
    /**
     * @brief Recomputes readiness flags for a unit row and every dependency file that the unit owns.
     *
     * @param unit       Unit row in the `files` tree.
     * @param unitIndex  Zero-based row index of `unit` in the `files` tree.
     */
    void setUnitIndexed (const jam::Properties& unit, int unitIndex);
    /**
     * @brief Recomputes project-wide readiness flags on the `files` tree root and updates job counters.
     *
     * Drives project-scoped queries (`Id::files`) and status display counters on `LINGModel`.
     */
    void setIndexed();

    /**
     * @brief Dispatches newly appended model subtrees (`files`, `request`, `language`, `toolchain`) through `childEvents`.
     *
     * @param parentTree              Parent `jam::Properties` node that received a child.
     * @param childWhichHasBeenAdded  Newly appended child tree.
     */
    void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;
    /**
     * @brief Releases open editor buffers and unneeded unit demand when a connection or request row disappears.
     *
     * Editors that disconnect without sending close notifications leave buffer entries behind. Removing a connection drops
     * its buffer claims so `ling` resumes reading disk text.
     *
     * @param parentTree                    Parent `jam::Properties` node from which a child left.
     * @param childWhichHasBeenRemoved      Removed child tree.
     * @param indexFromWhichChildWasRemoved Former zero-based child index in `parentTree`.
     */
    void childRemoved (jam::Properties& parentTree, jam::Properties& childWhichHasBeenRemoved, int indexFromWhichChildWasRemoved) override;
    /**
     * @brief Clears `Id::isRequested` on every unit that no active request or queued job needs.
     *
     * Edits re-index every unit marked `Id::isRequested`. Clearing that mark when queries finish prevents one project-wide
     * query from forcing full-project re-indexing on every later edit.
     */
    void clearUnusedRequests();
    /**
     * @brief Registers built-in languages and scans user language plugin directories into the `languages` tree.
     */
    void addLanguages();
    /**
     * @brief Registers built-in languages that need no shared library in deterministic extension order.
     *
     * @return Next unassigned language family identifier for external language plugins.
     */
    int addBuiltInLanguages();
    /**
     * @brief Resets index tables for a newly discovered `files` tree and queues a parse job for every recognized file.
     *
     * Preserves cached semantic bindings for unchanged units. Clears `nextIndexJobs` because queued unit row indices belong
     * to the old `files` tree.
     *
     * @param files  Newly installed `Id::files` tree on `LINGModel`.
     */
    void addJobs (const jam::Properties& files);
    /**
     * @brief Dispatches model property mutations (`path`, `hash`, readiness flags) through `propertyEvents`.
     *
     * @param tree      `jam::Properties` row whose property changed.
     * @param property  Identifier of the changed property.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
    /**
     * @brief Queues a `ParseJob` for one file row, reading open buffer text when present.
     *
     * Supersedes any active or queued parse job for the same `rowIndex`.
     *
     * @param row       File row in the `files` tree.
     * @param rowIndex  Zero-based row index of `row` in the `files` tree.
     */
    void addJob (const jam::Properties& row, int rowIndex);

    /**
     * @struct ParseJob
     * @brief Gives the syntax tree of one file, from its swap file when the text did not change.
     *
     * The job writes the swap file, so the tree itself is not needed after it. The worker destroys the tree, because the
     * destruction of each tree of a project on the message thread is a wait for the user. The job keeps the tree in two
     * cases: for an open buffer, whose text is not on the disk, and for a request that reads all trees.
     */
    struct ParseJob : public jam::ThreadPoolJob
    {
        /**
         * @brief Takes all inputs of the parse, so the worker reads nothing of the processor.
         *
         * @param ownerToUse             Processor that gets the result.
         * @param rowIndexToUse          Row of the file in the `files` tree.
         * @param pathToUse              Full path of the file.
         * @param swapFileToUse          File for the tree. An open buffer does not write it.
         * @param languageToUse          Language of the file.
         * @param languageHashToUse      Hash of the language library.
         * @param familyToUse            Family number of the language.
         * @param bufferToUse            Text of the open buffer, or `std::nullopt` to read the disk.
         * @param isDocumentNeededToUse  `true` when a waiting request reads the tree, so the job must not destroy it.
         */
        ParseJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, const jam::File& swapFileToUse, std::shared_ptr<const Language> languageToUse, int64_t languageHashToUse, int familyToUse, std::optional<jam::String> bufferToUse, bool isDocumentNeededToUse);
        /**
         * @brief Loads a valid syntax swap file or parses the source text on a worker thread.
         *
         * Deletes any stale swap file when the source file no longer exists on disk.
         *
         * @return `jobHasFinished` after publishing completion to `owner`.
         */
        JobStatus runJob() override;
        /**
         * @brief Parses UTF-8 source text into `document` and syntactic `symbols`, recording diagnostics in `result`.
         *
         * @param view  Decoded UTF-8 source text to parse.
         */
        void parseText (std::string_view view);

        Processor& owner;///< Processor that gets the result.
        int rowIndex { 0 };///< Row of the file when the job started. `addDocument()` compares the path, because a new tree can move the row.
        jam::String path;///< Full path of the file.
        jam::File swapFile;///< File for the tree.
        std::shared_ptr<const Language> language;///< Language of the file. The pointer keeps a replaced library loaded.
        int64_t languageHash { 0 };///< Hash of the language library.
        int family { 0 };///< Family number of the language.
        int64_t sourceHash { 0 };///< Hash of the text. Zero when the job has no tree for the text.
        std::optional<jam::String> buffer;///< Text of the open buffer.
        bool isDocumentNeeded { false };///< Keeps the tree of a file on the disk in memory after the job.
        std::unique_ptr<jam::Document> document;///< Syntax tree, when the job keeps it.
        std::unique_ptr<SymbolDocument> symbols;///< Symbols from the text alone.
        jam::Result result { jam::Result::ok() };///< Failure of the parse or of the swap file.
        jam::Time modificationTime;///< Time of the file before the read. A later change makes the result stale.
        std::atomic<bool> isFinished { false };///< Publishes the result. See `jam::ThreadPoolJobs`.
    };

    /**
     * @struct IndexJob
     * @brief Collects the symbols of one unit from the compiler front end, or reads them from its symbol file.
     *
     * The language library is C code behind function pointers. Each static function of this struct is one of its callbacks,
     * and `context` is the job.
     *
     * A last step connects each use to the declaration around it, and adds the declarations that the compiler skipped
     * (`addDeclarations()`). This needs the syntax tree of each file, so it runs here on the worker. A query about the blast
     * radius then reads no tree to find the callers.
     *
     * The worker serializes symbols into a temporary file beside the content-addressed `<stem>.<hash>.symbols` target.
     * The message thread then unmaps older views, installs the swap file, and prunes stale siblings.
     */
    struct IndexJob : public jam::ThreadPoolJob
    {
        /**
         * @brief Takes all inputs of the unit, so the worker reads nothing of the processor.
         *
         * @param ownerToUse           Processor that gets the result.
         * @param rowIndexToUse        Row of the unit in the `files` tree.
         * @param pathToUse            Full path of the source file.
         * @param directoryToUse       Working folder of the compiler. A relative path of the compiler starts there.
         * @param argumentsToUse       Block from `getArguments()`.
         * @param configArgumentsToUse  Flattened configuration argument block moved into this job.
         * @param configCountsToUse     Argument count for each configuration row moved into this job.
         * @param unitHashToUse        Result of `getUnitHash()`.
         * @param outputToUse          Build output of the unit.
         * @param symbolSwapFileToUse  Base unhashed `.symbols` swap path from `LINGModel::getOrCreateSwapFile()`.
         * @param languageHashToUse    Hash of the language library.
         * @param languageToUse        Language of the unit.
         * @param familyToUse          Family number of the language.
         * @param bufferPathsToUse     Path of each open buffer.
         * @param bufferTextsToUse     Text of each open buffer, in the same order.
         * @param unitOwnersToUse      Owner of each file at the start of the job.
         * @param documentJobsToUse    For each file that the unit owns, the job that reads its tree.
         */
        IndexJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, std::string_view directoryToUse, jam::Array<char> argumentsToUse, jam::Array<char> configArgumentsToUse, jam::Array<int> configCountsToUse, int64_t unitHashToUse, const jam::File& outputToUse, const jam::File& symbolSwapFileToUse, int64_t languageHashToUse, std::shared_ptr<const Language> languageToUse, int familyToUse, jam::Array<jam::String> bufferPathsToUse, jam::Array<jam::String> bufferTextsToUse, std::shared_ptr<const Index::UnitOwners> unitOwnersToUse, jam::HashMap<jam::String, std::unique_ptr<Index::DocumentJob>> documentJobsToUse);
        /**
         * @brief Opens the content-addressed `.symbols` swap file when valid, or runs the compiler front end.
         *
         * Resolves `<stem>.<hash>.symbols` through `LINGModel::getSwapFile()` before falling back to `addSymbols()`.
         *
         * @return `jobHasFinished` after publishing completion to `owner`.
         */
        JobStatus runJob() override;
        /**
         * @brief Runs the compiler front end and stores what it gives.
         *
         * The stamp is computed again after the run, because the run can create the output of the unit.
         */
        void addSymbols();
        /**
         * @brief Gives each symbol record the declaration around it.
         *
         * It takes one tree after the other and drops each one before the next, so a unit with many headers does not hold
         * all of them.
         *
         * @return `false` when the tree of an owned file is not available, for example because the file changed during the
         *         job. The symbols then stay in memory and no symbol file is written: a file on the disk is always complete.
         */
        bool addDeclarations();
        /**
         * @brief Gets the syntax tree of one owned file.
         *
         * The compiler read the text of an open buffer, so the tree must come from the same text and not from the disk.
         *
         * @param documentJob   Job that holds the inputs of the read. It gets the tree.
         * @param documentPath  Full path of the file.
         */
        void setDocument (Index::DocumentJob& documentJob, std::string_view documentPath);

        /**
         * @brief C callback that records one symbol declaration or reference emitted by the language front end.
         *
         * @param context      Opaque pointer to the active `IndexJob`.
         * @param recordPath   File path reported by the compiler front end.
         * @param line         One-based line number (`> 0`).
         * @param column       One-based UTF-8 byte column (`> 0`).
         * @param symbol       Stable 64-bit cross-unit symbol identifier.
         * @param nameLength   Identifier length in bytes.
         * @param role         Bitmask of `SymbolDocument::Role` flags.
         * @param type         `SymbolDocument::SymbolType` classification.
         * @param hover        Unit-wide hover index returned by `addHover()`, or `SymbolDocument::noHover`.
         * @param typeSymbols  Optional array of 64-bit symbol identifiers for go-to-type-definition targets.
         * @param typeCount    Number of entries in `typeSymbols`.
         */
        static void addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount);
        /**
         * @brief C callback that interns hover markdown and optional definition coordinates in the unit-wide hover table.
         *
         * Ignores `recordPath` because `SymbolDocument::Builder::addHover()` deduplicates hover entries across all files in
         * the unit. Keeps `recordPath` in the signature to satisfy `jam::LanguageCallbacks`.
         *
         * @param context         Opaque pointer to the active `IndexJob`.
         * @param recordPath      File path passed by the C callback ABI; unused.
         * @param text            Null-terminated hover text.
         * @param definitionPath  Null-terminated definition file path, or `nullptr` when unavailable.
         * @param line            One-based definition start line.
         * @param column          One-based definition start byte column.
         * @param endLine         One-based definition end line.
         * @param endColumn       One-based definition end byte column.
         * @return Unit-wide hover index for `addSymbol()`, or `SymbolDocument::noHover` when empty.
         */
        static int addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn);
        /**
         * @brief C callback that records one editor inlay hint at a source position.
         *
         * @param context       Opaque pointer to the active `IndexJob`.
         * @param recordPath    File path reported by the compiler front end.
         * @param line          One-based line number.
         * @param column        One-based UTF-8 byte column.
         * @param label         Null-terminated hint label text.
         * @param type          Inlay hint category code.
         * @param paddingLeft   Non-zero to insert leading space before the hint.
         * @param paddingRight  Non-zero to insert trailing space after the hint.
         */
        static void addInlayHint (void* context, const char* recordPath, int line, int column, const char* label, int type, int paddingLeft, int paddingRight);
        /**
         * @brief C callback that records one compiler warning or error span.
         *
         * @param context     Opaque pointer to the active `IndexJob`.
         * @param recordPath  File path reported by the compiler front end.
         * @param line        One-based start line.
         * @param column      One-based start byte column.
         * @param endLine     One-based end line.
         * @param endColumn   One-based end byte column.
         * @param severity    Diagnostic severity code.
         * @param message     Null-terminated diagnostic text.
         */
        static void addDiagnostic (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int severity, const char* message);
        /**
         * @brief C callback that deduplicates and records one document outline node.
         *
         * Language front ends can report the same declaration multiple times. Folding the eight key fields deduplicates
         * storage while returning a distinct slot handle for child parenting.
         *
         * @param context          Opaque pointer to the active `IndexJob`.
         * @param recordPath       File path reported by the compiler front end.
         * @param line             One-based start line.
         * @param column           One-based start byte column.
         * @param endLine          One-based end line.
         * @param endColumn        One-based end byte column.
         * @param nameLength       Unqualified identifier byte length.
         * @param qualifierLength  Qualifier prefix byte length.
         * @param type             `SymbolDocument::SymbolType` classification.
         * @param parent           Slot handle returned by an enclosing `addOutline()` call, or `-1` at root scope.
         * @return Slot handle that nested declarations pass as `parent`.
         */
        static int addOutline (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int nameLength, int qualifierLength, int type, int parent);
        /**
         * @brief C callback that records one scope member for code completion, ignoring duplicate `(scopeSymbol, symbol)` pairs.
         *
         * @param context      Opaque pointer to the active `IndexJob`.
         * @param recordPath   File path reported by the compiler front end.
         * @param scopeSymbol  64-bit symbol identifier of the enclosing scope, or `0` for global scope.
         * @param symbol       64-bit symbol identifier of the completion candidate.
         * @param label        Null-terminated display label.
         * @param insertText   Null-terminated text to insert upon acceptance.
         * @param type         `SymbolDocument::SymbolType` classification.
         */
        static void addCompletion (void* context, const char* recordPath, unsigned long long scopeSymbol, unsigned long long symbol, const char* label, const char* insertText, int type);
        /**
         * @brief C callback that records a compiler-suggested text replacement for the preceding diagnostic.
         *
         * @param context     Opaque pointer to the active `IndexJob`.
         * @param recordPath  File path reported by the compiler front end.
         * @param line        One-based replacement start line.
         * @param column      One-based replacement start byte column.
         * @param endLine     One-based replacement end line.
         * @param endColumn   One-based replacement end byte column.
         * @param text        Null-terminated replacement string.
         */
        static void addFixIt (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, const char* text);
        /**
         * @brief C callback that marks the `IndexJob` as failed with an error message from the language front end.
         *
         * @param context      Opaque pointer to the active `IndexJob`.
         * @param messageText  Null-terminated error description.
         */
        static void addMessage (void* context, const char* messageText);

        /** @brief Number of fields folded to test whether two outline entries match. */
        static constexpr int outlineFieldCount { 8 };

        /**
         * @brief Resolves an `addOutline()` slot handle to its stored per-file outline index.
         *
         * @param parent     Slot handle passed to `addOutline()`, or `-1` for top-level declarations.
         * @param pathIndex  Builder file index of the child outline entry.
         * @return Stored outline index within `pathIndex`, or `SymbolDocument::noParent` when the parent lives in another file.
         */
        int getOutlineParent (int parent, int pathIndex) const;
        /**
         * @brief Checks whether another translation unit owns `recordPath` so the front end can skip its declarations.
         *
         * Resolves relative include paths against `directory` before querying `Index::UnitOwners::isForeign()`.
         *
         * @param recordPath  Null-terminated path reported by the compiler front end.
         * @return `true` when another unit owns `recordPath`.
         */
        bool isForeign (const char* recordPath) const;

        Processor& owner;///< Processor that gets the result.
        int rowIndex { 0 };///< Row of the unit when the job started.
        jam::String path;///< Full path of the source file.
        jam::String directory;///< Working folder of the compiler.
        jam::Array<char> arguments;///< Block from `getArguments()`.
        jam::Array<char> configArguments;///< Flattened configuration arguments from `getConfig()`.
        jam::Array<int> configCounts;///< Number of arguments of each configuration row.
        int64_t unitHash { 0 };///< Hash of the inputs, without the output.
        jam::File output;///< Build output of the unit.
        int64_t hash { 0 };///< Stamp of the symbols.
        jam::File symbolSwapFile;///< Base unhashed `.symbols` swap path; combine with `hash` via `LINGModel::getSwapFile (symbolSwapFile, hash)`.
        int64_t languageHash { 0 };///< Hash of the language library.
        std::shared_ptr<const Language> language;///< Language of the unit.
        int family { 0 };///< Family number of the language.
        jam::Array<jam::String> bufferPaths;///< Path of each open buffer.
        jam::Array<jam::String> bufferTexts;///< Text of each open buffer. `setDocument()` moves the text out after the compiler read it.
        std::shared_ptr<const Index::UnitOwners> unitOwners;///< Owner of each file at the start of the job.
        jam::HashMap<jam::String, std::unique_ptr<Index::DocumentJob>> documentJobs;///< Reads of the owned files, by full path.
        SymbolDocument::Builder builder;///< Symbols during the run.
        std::unique_ptr<SymbolDocument> symbols;///< Result from the symbol file, or from memory when a tree was not available.
        jam::Array<std::pair<int, int>> outlineSlots;///< For each number that `addOutline()` returned: the file and the stored entry.
        jam::HashMap<int64_t, int> outlineKeys;///< Stored entry for the hash of its fields.
        jam::HashSet<int64_t> completionKeys;///< Hash of each stored pair of scope and symbol.
        jam::Result result { jam::Result::ok() };///< Failure of the job.
        std::unique_ptr<jam::TemporaryFile> temporary;///< New symbol file, when the job wrote one.
        std::atomic<bool> isFinished { false };///< Publishes the result. See `jam::ThreadPoolJobs`.
    };

    /**
     * @struct UnitsJob
     * @brief Asks each language which files the project has and how the compiler reads them.
     *
     * The job can run a compiler driver and read each include line of the project, so it is not for the message thread. Its
     * rows become the `files` tree in `setUnitsJobs()`.
     */
    struct UnitsJob : public jam::ThreadPoolJob
    {
        /**
         * @struct FileRow
         * @brief One file of the project. It is a unit when it has `arguments`. Without them it is a file that a unit names.
         */
        struct FileRow
        {
            /** @brief Family number of a file whose extension no language knows. */
            static constexpr int noFamily { -1 };

            /** @brief Full path of the file. */
            jam::String path;
            /** @brief Family number of the language, or `noFamily` when no language knows the extension. Such a file gets no job. */
            int family { noFamily };
            /** @brief Working folder of the compiler. */
            jam::String directory;
            /** @brief Build output of the unit. Other units can need it, such as a precompiled header. */
            jam::String output;
            /** @brief Compiler command of the unit. */
            std::optional<jam::Strings> arguments;
            /** @brief Rows of the files that the unit includes, inside the roots. */
            jam::Array<int> dependencies;
            /** @brief Rows of the units whose output this unit reads. They must be indexed first. */
            jam::Array<int> prerequisites;
            /** @brief Size of the file in bytes, from the time when the row was made. */
            int64_t size { 0 };
            /** @brief Result of `getParsedSize()` for a unit, or zero for a file that is no unit. */
            int64_t parsedSize { 0 };
        };

        /**
         * @brief Takes all inputs, so the worker reads nothing of the processor.
         *
         * @param ownerToUse           Processor that gets the result.
         * @param argumentsToUse       Commands of the toolchain table, one after the other, in the form of `getArguments()`.
         * @param argumentCountsToUse  Number of arguments of each command.
         * @param configArgumentsToUse  Flattened configuration argument block moved into this job.
         * @param configCountsToUse     Argument count for each configuration row moved into this job.
         * @param directoryToUse       Project folder.
         * @param cacheDirectoryToUse  Cache folder of the project, for the output of a prerequisite.
         * @param languagesToUse       Languages by family number.
         * @param familiesToUse        Family number by extension, without the dot.
         * @param rootsToUse           Folders of the project.
         * @param buildFilesToUse      Build files that the manifest names.
         * @param messagesToUse        Failures that exist before the job.
         */
        UnitsJob (Processor& ownerToUse, jam::Array<char> argumentsToUse, jam::Array<int> argumentCountsToUse, jam::Array<char> configArgumentsToUse, jam::Array<int> configCountsToUse, std::string_view directoryToUse, std::string_view cacheDirectoryToUse, jam::HashMap<int, std::shared_ptr<const Language>> languagesToUse, jam::HashMap<jam::String, int> familiesToUse, jam::Array<jam::File> rootsToUse, jam::Strings buildFilesToUse, jam::Strings messagesToUse);
        /**
         * @brief Queries each registered language for translation units and build files on a worker thread.
         *
         * Catches exceptions and converts them into user-facing diagnostic strings in `messages`.
         *
         * @return `jobHasFinished` after publishing completion to `owner`.
         */
        JobStatus runJob() override;

        /**
         * @brief C callback that registers one discovered translation unit, its compiler flags, dependencies, and prerequisites.
         *
         * Deduplicates shared headers so every included path occupies at most one entry in `fileRows`.
         *
         * @param context            Opaque pointer to the active `UnitsJob`.
         * @param path               Null-terminated source file path of the unit.
         * @param directory          Null-terminated compiler working directory.
         * @param output             Null-terminated build output path (for example a PCH), or empty string.
         * @param arguments          Array of null-terminated compiler arguments.
         * @param argumentCount      Number of entries in `arguments`.
         * @param dependencies       Array of null-terminated included file paths.
         * @param dependencyCount    Number of entries in `dependencies`.
         * @param prerequisites      Array of null-terminated prerequisite unit paths.
         * @param prerequisiteCount  Number of entries in `prerequisites`.
         */
        static void addUnit (void* context, const char* path, const char* directory, const char* output, const char* const* arguments, int argumentCount, const char* const* dependencies, int dependencyCount, const char* const* prerequisites, int prerequisiteCount);
        /**
         * @brief C callback that registers a build-system file whose modification triggers unit rediscovery.
         *
         * @param context  Opaque pointer to the active `UnitsJob`.
         * @param path     Null-terminated path of the watched build file.
         */
        static void addBuildFile (void* context, const char* path);
        /**
         * @brief C callback that appends a deduplicated toolchain discovery warning or error to `messages`.
         *
         * @param context  Opaque pointer to the active `UnitsJob`.
         * @param text     Null-terminated diagnostic message.
         */
        static void addMessage (void* context, const char* text);

        /**
         * @brief Returns the `fileRows` index for `path`, appending a new `FileRow` when absent.
         *
         * Assigns `family` on creation when the file extension maps to no known language family.
         *
         * @param path    Normalized full file path.
         * @param family  Fallback language family identifier from the calling language plugin.
         * @return Zero-based index into `fileRows`.
         */
        int getOrCreatePathIndex (std::string_view path, int family);
        /**
         * @brief Resolves an array of paths into `fileRows` indices without filtering against project roots.
         *
         * Used for prerequisite units such as generated precompiled headers that reside in build or cache folders outside `roots`.
         *
         * @param filePaths      Array of null-terminated file paths.
         * @param filePathCount  Number of entries in `filePaths`.
         * @param family         Fallback language family identifier.
         * @return Zero-based `fileRows` indices for every path.
         */
        jam::Array<int> getOrCreatePathIndices (const char* const* filePaths, int filePathCount, int family);
        /**
         * @brief Resolves included paths that reside inside project `roots` into `fileRows` indices.
         *
         * Skips external system and SDK headers so `ling` tracks and parses only project-owned files.
         *
         * @param filePaths      Array of null-terminated included paths.
         * @param filePathCount  Number of entries in `filePaths`.
         * @param family         Fallback language family identifier.
         * @return Zero-based `fileRows` indices for in-root dependencies.
         */
        jam::Array<int> getOrCreateDependencyIndices (const char* const* filePaths, int filePathCount, int family);
        /**
         * @brief Returns the number of bytes that the compiler reads for a unit, as an estimate of the time of its index job.
         *
         * `addIndexJobs()` starts the longest job first. A long job that starts last keeps one worker busy while all others
         * have no work.
         *
         * A file that a prerequisite already includes does not count, because the compiler takes it from the precompiled
         * output of that prerequisite.
         *
         * @param unit  Entry of `fileRows`. Call the function after the last `addUnit()`, because it reads the sizes of the
         *              other entries.
         * @return Size of the unit and of the included files that it reads as text, in bytes.
         */
        int64_t getParsedSize (const FileRow& unit) const;

        Processor& owner;///< Processor that gets the result.
        jam::Array<char> arguments;///< Commands of the toolchain table.
        jam::Array<int> argumentCounts;///< Number of arguments of each command.
        jam::Array<char> configArguments;///< Flattened configuration arguments from `getConfig()`.
        jam::Array<int> configCounts;///< Number of arguments of each configuration row.
        jam::String directory;///< Project folder.
        jam::String cacheDirectory;///< Cache folder of the project.
        jam::HashMap<int, std::shared_ptr<const Language>> languages;///< Languages by family number.
        jam::HashMap<jam::String, int> families;///< Family number by extension.
        jam::Array<jam::File> roots;///< Folders of the project.
        jam::Array<FileRow> fileRows;///< Result: one entry for each file.
        jam::Strings paths;///< Path of each entry of `fileRows`, for the search.
        jam::Strings buildFiles;///< Result: files that start a new job when they change.
        jam::Strings messages;///< Result: failures for the user.
        std::atomic<bool> isFinished { false };///< Publishes the result. See `jam::ThreadPoolJobs`.
    };

    /**
     * @struct FileTimesJob
     * @brief Reads the disk times of a part of the file rows, so that the freshness test of a project uses all workers.
     *
     * A request about the project tests each file for a change. One thread would read thousands of times, one after the
     * other, while the user waits.
     *
     * The caller waits for the result, and workers can be busy with long index jobs. So the caller does the work that no
     * worker started: it takes each job out of the pool and runs it. For a job that a worker completed, that second run
     * has no effect.
     *
     * @code{.cpp}
     * FileTimesJob job { index, jam::Range<int> { 0, FileTimesJob::maximumRowCount } };
     *
     * pool.addJob (&job, false);
     * pool.removeJob (&job, false, jam::ThreadPoolJobs<FileTimesJob>::waitForJob);
     * job.runJob();
     * readTimes (job.modificationTimes);
     * @endcode
     *
     * @see addParseJobs, Index::getModificationTime
     */
    struct FileTimesJob final : public jam::ThreadPoolJob
    {
        /**
         * @brief Creates a job for some rows of the `files` tree.
         *
         * @param indexToUse  Index with the path of each row. It must outlive the job, and its paths must not change while
         *                    the job runs.
         * @param rowsToUse   Rows to read, at most `maximumRowCount`.
         */
        FileTimesJob (const Index& indexToUse, jam::Range<int> rowsToUse);
        /**
         * @brief Reads modification timestamps for `rows` once.
         *
         * Repeat calls are no-ops so the waiting thread can run a job that a worker already finished.
         *
         * @return `jobHasFinished`.
         */
        JobStatus runJob() override;

        /** @brief Rows of one job. A smaller number gives more work to the pool, and a larger one leaves workers without work at the end. */
        static constexpr int maximumRowCount { 128 };

        const Index& index;///< Index with the path of each row.
        jam::Range<int> rows;///< Rows to read.
        jam::Array<int64_t> modificationTimes;///< Time of each row in milliseconds, in the order of `rows`. Empty before the run.
    };

    /**
     * @brief Stages a new `IndexJob` in `nextIndexJobs` for a unit row.
     *
     * Signals any running `IndexJob` for `rowIndex` to exit early because its inputs are stale. `addIndexJobs()` dispatches
     * the staged job once any prior run finishes.
     *
     * @param row       Unit row in the `files` tree.
     * @param rowIndex  Zero-based row index of `row` in the `files` tree.
     */
    void addIndexJob (jam::Properties row, int rowIndex);
    /**
     * @brief Dispatches ready jobs from `nextIndexJobs` under the semantic concurrency cap and requests missing prerequisites.
     *
     * Caps active `IndexJob` runs in `indexJobs` to `clip (poolThreads - 2, 1, 6)`. Reserving two pool threads keeps
     * `ParseJob` workers responsive and bounds peak compiler front-end memory.
     *
     * Sorts ready units by `Id::isRequested`, then prerequisite producers, then descending `Id::parsedSize` to avoid
     * long-pole tail latency. When requests cover every unit and `parseJobs` is non-empty, dispatches only prerequisite
     * producers so syntactic parses finish first.
     */
    void addIndexJobs();
    /**
     * @brief Parses each file in the scope of a request again when its text changed on the disk.
     *
     * The file watcher reports a change only after its coalesce time. A client that writes a file and then asks about it
     * would get an answer from the old text. The scope of one file here also holds the files that its unit includes, because
     * their text decides its symbols. Call the function before `addIndexJobs()`, so the index job waits for the new text.
     *
     * @param request  Row with the command and the file. The file must be in the project; test `isOutside()` first.
     */
    void addParseJobs (const jam::Properties& request);
    /**
     * @brief Marks every unit in the scope of `request` as `Id::isRequested` and stages jobs for unindexed or stale units.
     *
     * @param request  Pending request row whose scope requires semantic symbols.
     */
    void addIndexJobs (const jam::Properties& request);
    /**
     * @brief Requests every unindexed, failed, or stale prerequisite unit required by `unit`.
     *
     * @param files             `Id::files` tree holding all file and unit rows.
     * @param unit              Consumer unit row whose `Id::prerequisites` need semantic symbols.
     * @param finishedRowIndex  Row index of a parse completing right now, or `Index::UnitOwners::noRow`.
     */
    void addPrerequisiteJobs (const jam::Properties& files, const jam::Properties& unit, int finishedRowIndex);
    /**
     * @brief Marks a unit row as `Id::isRequested` and stages its `IndexJob` once all its files finish parsing.
     *
     * While a parse remains active, setting `Id::isRequested` suffices because `updateUnitOnEdit()` stages the job after
     * the final parse finishes.
     *
     * @param unitRow           Zero-based row index of the unit in the `files` tree.
     * @param finishedRowIndex  Row index of a parse completing right now, or `Index::UnitOwners::noRow`.
     */
    void requestUnit (int unitRow, int finishedRowIndex);
    /**
     * @brief Installs semantic bindings or temporary `.symbols` files from a completed `IndexJob` onto `Index` and records unit errors.
     *
     * @param job  Completed `IndexJob` harvested on the message thread.
     */
    void addBindings (IndexJob& job);
    /**
     * @brief Harvests completed discovery, parse, and index jobs on the message thread, dispatches queued work, and updates readiness.
     */
    void handleAsyncUpdate() override;
    /**
     * @brief Schedules a fresh `ParseJob` when a file changes on disk or in an open editor buffer.
     *
     * @param file  Changed file row in the `files` tree.
     */
    void setFile (const jam::Properties& file);
    /**
     * @brief Stores the text of an open file. From now on ling reads this text, and not the disk.
     *
     * The path also goes on the connection. The text stays while at least one connection has the file open, so two
     * editors with the same file do not take the text from each other. A file outside the project gives a message to the
     * user, because no request about it can have an answer.
     *
     * @param request  Row with the file and `Id::text`. Its parent must be the connection.
     */
    void setBuffer (jam::Properties& request);
    /**
     * @brief Closes a file for one connection.
     *
     * ling reads the disk again only when no other connection has the file open.
     *
     * @param request  Row with the file. Its parent must be the connection.
     */
    void removeBuffer (jam::Properties& request);
    /**
     * @brief Triggers re-parsing for an updated buffer path and completes the buffer command.
     *
     * Removes notification rows sent by LSP editors without a reply, or writes a JSON `null` result for request-response
     * clients.
     *
     * @param request  Buffer open, change, or close request row.
     */
    void setBufferChange (jam::Properties& request);
    /**
     * @brief Returns the files that a connection has open, so that the end of the connection can close them.
     *
     * @param connection  Row of the connection. It can be a row that the model already removed.
     * @return Full paths. Empty for a client that opened no file.
     */
    static jam::Strings getBufferPaths (const jam::Properties& connection);
    /**
     * @brief Removes the text of a file when no connection has the file open.
     *
     * First remove the path from the connection, or the connection from the model. Then call `sendFileChangeMessage()`, so
     * that ling parses the text on the disk.
     *
     * @param path  Full path of the file.
     */
    void removeUnusedBuffer (std::string_view path);
    /**
     * @brief Reports a file as changed, so that a buffer change and a disk change start the same work.
     *
     * The message is the one that `LINGModel` sends for a change on the disk. The listener is `setFile()`.
     *
     * @param path  Full path of the file. A file with no row has no effect.
     */
    void sendFileChangeMessage (std::string_view path);
    /**
     * @brief Re-queues parse jobs for every file belonging to a reloaded language family.
     *
     * @param languageRow  Row in the `languages` tree whose `Id::hash` changed.
     */
    void setLanguageHash (const jam::Properties& languageRow);
    /**
     * @brief Loads or reloads the shared library of a language row.
     *
     * Prefers a user-built plugin over the bundled binary and loads a temporary copy so rebuilds can overwrite the original
     * file.
     *
     * @param languageRow  Row in the `languages` tree describing the plugin folder.
     */
    void setLanguage (jam::Properties languageRow);
    /**
     * @brief Commits the syntax tree and syntactic symbols of a finished `ParseJob` to `Index` and refreshes dependent units.
     *
     * Discards the parse output when the file changed on disk after reading, when unit rediscovery shifted row indices, or
     * when the language library reloaded. `handleAsyncUpdate()` removes the finished job slot before scheduling a
     * replacement parse so `setJob()` never overwrites the new job.
     *
     * @param job  Completed `ParseJob` harvested on the message thread.
     */
    void addDocument (ParseJob& job);
    /**
     * @brief Tells whether the disk holds another text of a file than the index.
     *
     * The function tests the times for a difference and not for an order, because a checkout of an old revision can give a
     * file an older time. A file with a parse in progress is not stale: `addDocument()` compares the time after that parse.
     *
     * @param file              Row of the file.
     * @param rowIndex          Index of that row in the `files` tree.
     * @param modificationTime  Time of the file on the disk in milliseconds, from `Index::getModificationTime()`. The caller
     *                          reads it, so that a request about the project can read all times on the workers.
     */
    bool isFileStale (const jam::Properties& file, int rowIndex, int64_t modificationTime) const;
    /**
     * @brief Checks whether a unit's installed semantic symbols no longer match its current inputs or owned files.
     *
     * @param unit       Unit row in the `files` tree.
     * @param unitIndex  Zero-based row index of `unit` in the `files` tree.
     * @return `true` when the stamp changed or an owned file lacks bindings from `unit`.
     */
    bool isUnitStale (const jam::Properties& unit, int unitIndex) const;
    /**
     * @brief Prepares a new index of a unit after an edit of one of its files.
     *
     * Only an active unit gets it: one that a request needs, that has symbols or a job, or that is open in the editor. The
     * index of all others stays a job for the first question about them.
     *
     * @param unit              Row of the unit.
     * @param unitIndex         Index of that row in the `files` tree.
     * @param finishedRowIndex  Row of the parse that the caller handles now.
     */
    void updateUnitOnEdit (const jam::Properties& unit, int unitIndex, int finishedRowIndex);
    /** @brief Starts the search for the units again. A job that runs gets the exit signal. */
    void addUnitsJob();
    /**
     * @brief Snapshots model roots, languages, and toolchain arguments into a new `UnitsJob`.
     *
     * @param toolchain  Toolchain row from the model.
     * @return Configured `UnitsJob` ready for `unitsJobs`.
     */
    std::unique_ptr<UnitsJob> getUnitsJob (const jam::Properties& toolchain);
    /**
     * @brief Builds a new `Id::files` tree from completed `UnitsJob` results.
     */
    void setUnitsJobs();
    /**
     * @brief Installs a rebuilt `Id::files` tree on `LINGModel` and publishes discovery diagnostics.
     *
     * Triggers `addJobs()` synchronously through `childAdded()` listener dispatch.
     *
     * @param files  Newly assembled `Id::files` tree.
     */
    void setFiles (const jam::Properties& files);

    /** @brief Model of the project. All persistent state is there. */
    LINGModel& model;
    /** @brief Tables that answer the requests. */
    Index index;
    /** @brief Writes the answers. */
    Query query;
    /** @brief Parses, by file row. */
    jam::ThreadPoolJobs<ParseJob> parseJobs;
    /** @brief Active semantic index jobs running in `pool`, keyed by unit row and capped by `addIndexJobs()`. */
    jam::HashMap<int, std::unique_ptr<IndexJob>> indexJobs;
    /** @brief Index jobs that wait: for a prerequisite, or for the end of an old job of the same unit. */
    jam::HashMap<int, std::unique_ptr<IndexJob>> nextIndexJobs;
    /** @brief Searches for the units, by the row of the toolchain. */
    jam::ThreadPoolJobs<UnitsJob> unitsJobs;
    /** @brief Worker pool of a process with one project, or `nullptr` with a shared pool. */
    std::unique_ptr<jam::ThreadPool> ownedPool;
    /** @brief Worker pool in use: `ownedPool` or the shared one. */
    std::reference_wrapper<jam::ThreadPool> pool;
    /** @brief Commands with an answer from the index. */
    Events events;
    /** @brief Commands that change the text of an open file. They need no symbol. */
    Events bufferEvents;
    /** @brief Reactions to a changed property. */
    Events propertyEvents;
    /** @brief Reactions to a new row, by the type of the row. */
    Events childEvents;

    JAM_DECLARE_NON_COPYABLE (Processor)
};
