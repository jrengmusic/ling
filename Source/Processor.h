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
     */
    bool hasParseJob (const jam::Properties& unit, int unitIndex, int rowIndex) const;
    /** @brief Tells whether a unit has an index job that runs or waits. */
    bool hasIndexJob (int unitRow) const;
    /** @brief Tells whether the user edits the unit or one of its dependencies, so its symbols must follow each edit. */
    bool hasOpenBuffer (const jam::Properties& unit) const;
    /** @brief Returns the row of the unit that owns a file, or an invalid tree when no unit owns it. */
    jam::Properties getUnit (std::string_view path) const;
    /**
     * @brief Returns the compiler arguments of a unit in one block, with a null character after each one.
     *
     * A job moves the block to its thread, and `getArgumentPointers()` makes the `argv` form from it with no copy of the
     * text.
     */
    jam::Array<char> getArguments (const jam::Properties& unit) const;
    /** @brief Appends one argument to a block of `getArguments()`. */
    static void addArgument (jam::Array<char>& arguments, std::string_view argument);
    /** @brief Returns the start of each argument in a block. The pointers are valid while the block does not change. */
    static jam::Array<const char*> getArgumentPointers (const jam::Array<char>& arguments);
    /** @brief Flattens the model's `Id::config` rows into a null-delimited argument block and per-row counts for language calls. */
    std::pair<jam::Array<char>, jam::Array<int>> getConfig() const;
    /**
     * @brief Returns one number for all inputs that decide the symbols of a unit.
     *
     * The inputs are the arguments, the text of each file, the language library and the paths of the files that the unit
     * owns. The owned files count, because a unit skips the symbols of a file that another unit owns. When the owner
     * goes away, the new owner has the same text and the same arguments, but it needs a new index.
     */
    int64_t getUnitHash (const jam::Properties& unit, int unitIndex, const jam::Array<char>& arguments) const;
    /** @brief Returns the hash of the language library of a family. A new library can give other symbols for the same text. */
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
     */
    bool isRequestReady (const jam::Properties& request) const;
    /**
     * @brief Tells whether each file in the scope of a request has a property.
     *
     * @param request            Row with the command and the file.
     * @param readinessProperty  `Id::isParsed` or `Id::isIndexed`.
     */
    bool hasReadyRows (const jam::Properties& request, const jam::Identifier& readinessProperty) const;
    /**
     * @brief Tells whether the compiler symbols in the scope of a request are complete and belong to the present text.
     *
     * The property `Id::isIndexed` alone is not enough. A parse that is not complete can make a unit stale a moment later,
     * so the function also requires that no unit in the scope waits for a parse.
     */
    bool isRequestIndexed (const jam::Properties& request) const;
    /** @brief Tells whether at least one unit in the scope of a request has compiler symbols, so an answer from the parse would mix two tiers. */
    bool hasSemanticUnit (const jam::Properties& request) const;
    /** @brief Tells whether a connection waits for an answer to a command. A parse job keeps its tree in memory only for a request that reads it. */
    bool hasPendingRequest (const jam::Identifier& command) const;
    /** @brief Tells whether a command needs the index of each unit in its scope, because a partial answer would be wrong. */
    static bool isStrictCommand (const jam::Identifier& command);
    /** @brief Tells whether a command reads only the text and its tree. Such a command also works when a unit does not compile. */
    static bool isSyntaxCommand (const jam::Identifier& command);
    /**
     * @brief Tells whether a request names a file that is not in the project.
     *
     * No work can make such a request ready, so it gets its answer at once and does not wait for the index. While the search
     * for the units runs, the list of files is not complete, and no file counts as outside.
     *
     * @param request  Row with the command and the file. A search by name is never outside.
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
     * @return Scope of the command. A file without a row gives `Id::files`, because no row holds its readiness.
     */
    jam::Identifier getScope (const jam::Properties& request) const;
    /** @brief Returns the rows of the units in the scope of a request. It is the one source for what a request needs. A file outside the project needs none. */
    jam::Array<int> getUnitRows (const jam::Properties& request) const;
    /** @brief Returns the units in the scope of a request that did not index. */
    jam::Array<int> getFailedRows (const jam::Properties& request) const;
    /** @brief Returns the failure of each row, one line for each, with the path first. */
    jam::String getMessage (const jam::Array<int>& rows) const;
    /** @brief Returns why a request can have no correct answer, or an empty text when it can. */
    jam::String getRequestError (const jam::Properties& request) const;
    /** @brief Moves the jobs that a request waits for before all others, so that the user does not wait for the rest of the project. */
    void moveRequestJobsToFront (const jam::Properties& request);
    /**
     * @brief Answers each request that is ready.
     *
     * It first collects the ready requests, because an answer changes the rows of a connection. An edit in that list can
     * make a later request wait again, so the function tests each one a second time.
     */
    void runRequests();
    /** @brief Adds a request for diagnostics to each connection of an editor, so that the errors of a file appear with no question. */
    void addDiagnosticRequests (const jam::Properties& file);
    /**
     * @brief Sets `Id::isParsed` and `Id::isIndexed` of one file from its jobs and the symbols of its unit.
     *
     * `Id::isIndexed` is set first. The change of `Id::isParsed` can run a request, and that request must not see an old
     * value of the other property.
     */
    void setIndexed (int rowIndex);
    /** @brief Sets the readiness of a unit and of each header that it owns. */
    void setUnitIndexed (const jam::Properties& unit, int unitIndex);
    /** @brief Sets the readiness of the project, for a request with the scope `Id::files`, and the job counts for the display. */
    void setIndexed();

    /** @brief Runs the function of `childEvents` for a new row: files, a request, a language or a toolchain. */
    void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;
    /**
     * @brief Ends the need for units when a request or its connection goes away.
     *
     * An editor that ends without a close notification leaves its open buffers. A removed connection therefore also
     * gives up its buffers, and ling reads these files from the disk again.
     */
    void childRemoved (jam::Properties& parentTree, jam::Properties& childWhichHasBeenRemoved, int indexFromWhichChildWasRemoved) override;
    /**
     * @brief Removes `Id::isRequested` from each unit that no request and no waiting job needs.
     *
     * A unit with the property is indexed again after each edit. Without the end of the need, one question about the
     * project would make each later edit index the project. This function is the only place that ends the need.
     */
    void clearUnusedRequests();
    /** @brief Adds the built-in languages, then one row for each language folder of the user. */
    void addLanguages();
    /** @brief Adds the languages that need no library, in the order of their extensions, so that a family number is the same in each run. Returns the next free number. */
    int addBuiltInLanguages();
    /**
     * @brief Starts the work for a new `files` tree: the tables of the index, then a parse of each file with a language.
     *
     * The symbols of a unit that did not change stay in the index. The waiting index jobs are dropped, because their row
     * numbers belong to the old tree.
     */
    void addJobs (const jam::Properties& files);
    /** @brief Runs the function of `propertyEvents` for a changed property: a path, a hash or a readiness. */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
    /** @brief Adds a parse of one file, from its open buffer when it has one. The new job replaces a job of the same file. */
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
        /** @brief Reads or parses the file. A file that is not on the disk any more also loses its swap file. */
        JobStatus runJob() override;
        /** @brief Parses a text into `document` and `symbols`, and writes a failure into `result`. */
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
     * The job writes the symbols to a temporary file. The message thread moves it to its place, because the old file can
     * be mapped.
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
         * @param symbolSwapFileToUse  File for the symbols.
         * @param languageHashToUse    Hash of the language library.
         * @param languageToUse        Language of the unit.
         * @param familyToUse          Family number of the language.
         * @param bufferPathsToUse     Path of each open buffer.
         * @param bufferTextsToUse     Text of each open buffer, in the same order.
         * @param unitOwnersToUse      Owner of each file at the start of the job.
         * @param documentJobsToUse    For each file that the unit owns, the job that reads its tree.
         */
        IndexJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, std::string_view directoryToUse, jam::Array<char> argumentsToUse, jam::Array<char> configArgumentsToUse, jam::Array<int> configCountsToUse, int64_t unitHashToUse, const jam::File& outputToUse, const jam::File& symbolSwapFileToUse, int64_t languageHashToUse, std::shared_ptr<const Language> languageToUse, int familyToUse, jam::Array<jam::String> bufferPathsToUse, jam::Array<jam::String> bufferTextsToUse, std::shared_ptr<const Index::UnitOwners> unitOwnersToUse, jam::HashMap<jam::String, std::unique_ptr<Index::DocumentJob>> documentJobsToUse);
        /** @brief Reads the symbol file when its stamp is current, or runs the compiler front end. */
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

        /** @brief Stores one use or one declaration. `symbol` is the same number for a name in each unit. `typeSymbols` holds the symbols of its type, for a jump to the type. */
        static void addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount);
        /** @brief Stores the hover text of a symbol, and returns the number that `addSymbol()` gives for `hover`. Many uses share one text. */
        static int addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn);
        /** @brief Stores a hint that the editor shows in the text, such as the name of a parameter. */
        static void addInlayHint (void* context, const char* recordPath, int line, int column, const char* label, int type, int paddingLeft, int paddingRight);
        /** @brief Stores a warning or an error of the compiler. */
        static void addDiagnostic (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int severity, const char* message);
        /**
         * @brief Stores one entry of the outline of a file, and returns the number that a child gives for `parent`.
         *
         * A language library can give one declaration more than one time. The function
         * stores it one time, and gives each copy its own number.
         */
        static int addOutline (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int nameLength, int qualifierLength, int type, int parent);
        /** @brief Stores a member of a scope for the completion. A second copy of the pair of scope and symbol has no effect. */
        static void addCompletion (void* context, const char* recordPath, unsigned long long scopeSymbol, unsigned long long symbol, const char* label, const char* insertText, int type);
        /** @brief Stores the correction that the compiler proposes for a diagnostic. */
        static void addFixIt (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, const char* text);
        /** @brief Makes the job fail with the text of the language library. */
        static void addMessage (void* context, const char* messageText);

        /** @brief Number of fields that make two outline entries equal. */
        static constexpr int outlineFieldCount { 8 };

        /** @brief Returns the stored entry for the number of a parent, or `SymbolDocument::noParent` when the parent is in another file. */
        int getOutlineParent (int parent, int pathIndex) const;
        /** @brief Tells the language library to skip a file that another unit gives. A relative path starts at `directory`, because the compiler gives the path of a relative include search folder in that form. See `Index::UnitOwners::isForeign()`. */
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
        jam::File symbolSwapFile;///< File for the symbols.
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
        /** @brief Asks each language in turn. An exception ends the search and becomes a message for the user. */
        JobStatus runJob() override;

        /** @brief Stores one unit. A header that more than one unit names gets one row. */
        static void addUnit (void* context, const char* path, const char* directory, const char* output, const char* const* arguments, int argumentCount, const char* const* dependencies, int dependencyCount, const char* const* prerequisites, int prerequisiteCount);
        /** @brief Stores a file that decides the list of units. A change of it starts a new job. */
        static void addBuildFile (void* context, const char* path);
        /** @brief Stores a failure for the user, one time for each text. */
        static void addMessage (void* context, const char* text);

        /** @brief Returns the row of a path, and adds the row when it is new. The first caller decides the family. */
        int getOrCreatePathIndex (std::string_view path, int family);
        /** @brief Returns the row of each path. Use it for prerequisites, which can be outside the roots. */
        jam::Array<int> getOrCreatePathIndices (const char* const* filePaths, int filePathCount, int family);
        /** @brief Returns the row of each path inside the roots. A system header gets no row, because ling does not index it as a file of the project. */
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
        /** @brief Reads the times. A second call has no effect, so the caller can run a job that a worker possibly completed. */
        JobStatus runJob() override;

        /** @brief Rows of one job. A smaller number gives more work to the pool, and a larger one leaves workers without work at the end. */
        static constexpr int maximumRowCount { 128 };

        const Index& index;///< Index with the path of each row.
        jam::Range<int> rows;///< Rows to read.
        jam::Array<int64_t> modificationTimes;///< Time of each row in milliseconds, in the order of `rows`. Empty before the run.
    };

    /**
     * @brief Prepares an index job for a unit. `addIndexJobs()` starts it.
     *
     * A job that runs for the same unit gets the exit signal, because its text is old. The new job starts after its end.
     */
    void addIndexJob (jam::Properties row, int rowIndex);
    /**
     * @brief Starts each waiting index job whose prerequisites are indexed, and requests the prerequisites of the others.
     *
     * The unit that a request needs starts first, then a unit that others need, then the unit with the largest
     * `Id::parsedSize`, because a long job that starts last keeps one worker busy while the others have no work. While a
     * parse is not complete and all units are requested, only a prerequisite starts: the parse of each file is short, and
     * an early answer needs all of them.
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
    /** @brief Marks each unit in the scope of a request as needed, and prepares the job of each one that is not current. */
    void addIndexJobs (const jam::Properties& request);
    /** @brief Requests each prerequisite of a unit that is not current. `finishedRowIndex` is the parse that the caller handles now, as in `hasParseJob()`. */
    void addPrerequisiteJobs (const jam::Properties& files, const jam::Properties& unit, int finishedRowIndex);
    /**
     * @brief Marks a unit as needed, and prepares its job when no file of it waits for a parse.
     *
     * With a pending parse the mark is enough: `updateUnitOnEdit()` prepares the job after the last parse.
     */
    void requestUnit (int unitRow, int finishedRowIndex);
    /** @brief Gives the symbols of a finished job to the index, and stores a failure on the row of the unit. */
    void addBindings (IndexJob& job);
    /** @brief Takes the result of each finished job, starts the next jobs, and updates the readiness. The requests run from the change of the readiness. */
    void handleAsyncUpdate() override;
    /** @brief Parses a file again after its text changed on the disk or in the editor. */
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
    /** @brief Starts the parse after a buffer change, and ends the request. An editor sends a notification and gets no answer; another client gets null. */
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
    /** @brief Parses each file of a language again, because a new library can give another tree. */
    void setLanguageHash (const jam::Properties& languageRow);
    /**
     * @brief Loads the library of a language.
     *
     * A library that the user built comes before the one in the executable. ling loads a copy of it, so the build can write
     * the original file at any time.
     */
    void setLanguage (jam::Properties languageRow);
    /**
     * @brief Gives the tree and the symbols of a finished parse to the index, and updates the units that use the file.
     *
     * The result is dropped when the file changed after the read, when a new `files` tree moved the row, or when the
     * language was loaded again. For a file that changed, `handleAsyncUpdate()` then adds a new parse, after it removed the
     * old job: `setJob()` can put the new job in the place of the old one, and the removal would then take the new job.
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
    /** @brief Tells whether the symbols of a unit belong to other inputs than the present ones, or whether an owned file lost its symbols. */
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
    /** @brief Collects the inputs of the search from the model. */
    std::unique_ptr<UnitsJob> getUnitsJob (const jam::Properties& toolchain);
    /** @brief Makes the `files` tree from a finished search. */
    void setUnitsJobs();
    /** @brief Replaces the `files` tree of the model, and shows its message to the user. The model then calls `addJobs()` as a listener. */
    void setFiles (const jam::Properties& files);

    /** @brief Model of the project. All persistent state is there. */
    LINGModel& model;
    /** @brief Tables that answer the requests. */
    Index index;
    /** @brief Writes the answers. */
    Query query;
    /** @brief Parses, by file row. */
    jam::ThreadPoolJobs<ParseJob> parseJobs;
    /** @brief Index jobs in the pool, by unit row. */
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
