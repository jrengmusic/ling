/**
 * @file Index.h
 * @brief The tables that answer a question about a symbol without a search.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "LINGModel.h"
#include "SymbolDocument.h"
#include "Language.h"
#include "SwapValidator.h"

/**
 * @class Index
 * @brief Finds each declaration and each use of a symbol with one lookup.
 *
 * A question such as "who calls this function" crosses files. The index answers it from two maps, `declarations` and
 * `references`, which go from a symbol number to a sorted list of places. A place is a path index and a pointer to a
 * record in a mapped symbol file, so the tables hold no copy of a name or a position.
 *
 * The data of one file has two tiers. The parse gives a syntactic document at once: names and outline, from the text
 * alone. The compiler front end later gives a semantic document of a whole unit: types, overloads and uses in other
 * files. A semantic document replaces a syntactic one, and never the reverse. An answer thus improves with time but
 * does not get worse.
 *
 * A syntax tree is large, and most files are not read again after the index. The index keeps only the hash of each
 * source file, and reads a tree from its swap file when a query needs it. At most `maxCachedDocuments` trees from the
 * disk stay in memory.
 *
 * `Processor` writes the index and `Query` reads it, both on the message thread.
 *
 * @code{.cpp}
 * const Index::DocumentScope documentScope { index };
 *
 * if (const auto entry { index.references.find (symbol) }; entry != index.references.end())
 * {
 *     const auto& [key, occurrences] { *entry };
 *
 *     index.applyToOccurrences (occurrences, [&index] (int pathIndex, const jam::Document& document, const jam::Document::Element&, int, const SymbolDocument::SymbolRecord& record)
 *     {
 *         printUse (index.paths.getView (pathIndex), document, record.line, record.column);
 *     });
 * }
 * @endcode
 *
 * @see SymbolDocument, Processor, Query
 */
class Index
{
public:
    /**
     * @struct UnitOwners
     * @brief Decides which unit gives the symbols of a header.
     *
     * Many units include the same header, and each one would give the same symbols again. One unit owns the header, and
     * the others skip it. This makes the index smaller and its result independent of the order of the jobs.
     *
     * The table does not change after `Index::addUnitRows()` builds it. The index jobs share it with a pointer, so a
     * worker can read it while the message thread builds the next one.
     */
    struct UnitOwners
    {
        /** @brief Row index for a path that no unit owns. */
        static constexpr int noRow { -1 };

        /**
         * @brief Gives a path to a unit when no unit has it. The first owner stays.
         *
         * @param path     Full path of the file.
         * @param unitRow  Row of the unit in the `files` tree.
         */
        void addIfAbsent (std::string_view path, int unitRow);
        /**
         * @brief Returns the unit that owns a file.
         *
         * @param path  Full path of the file.
         * @return Row of the unit in the `files` tree, or `noRow`.
         */
        int getRow (std::string_view path) const;
        /**
         * @brief Tells whether a unit must skip the symbols of a file.
         *
         * A language library asks this for each file that it enters, so it does no work for a header that is not its own.
         * On Windows the function first makes the path canonical, because a compiler can write it in more than one form.
         *
         * @param recordPath  Path of the file, as the compiler gives it.
         * @param unitRow     Row of the unit that asks.
         * @return `true` when another unit owns the file, or when no unit owns it and it is outside the roots.
         */
        bool isForeign (const char* recordPath, int unitRow) const;

        /** @brief Maps the full path of a file to the row of its unit. */
        jam::HashMap<jam::String, int> rows;
        /** @brief Root folders of the project. A file outside them, with no owner, is a system header. */
        jam::Array<jam::File> roots;
    };

    /**
     * @struct DocumentScope
     * @brief Keeps every syntax tree in memory while a query holds pointers into the trees.
     *
     * A query that reads many files would otherwise drop the first tree while it reads the last one. Create one scope
     * before the first call to `getOrCreateDocument()`, and use no element after its end. Scopes can nest.
     *
     * @code{.cpp}
     * const Index::DocumentScope documentScope { index };
     *
     * const auto [element, tokenIndex] { index.getElement (occurrence) };
     * // element stays valid until the end of the block
     * @endcode
     */
    struct DocumentScope
    {
        /**
         * @brief Stops the removal of trees from memory.
         *
         * @param indexToUse  Index that the query reads.
         */
        explicit DocumentScope (const Index& indexToUse);
        /** @brief Permits the removal again, and removes the trees over the limit when this is the outer scope. */
        ~DocumentScope();
        /** @brief Index that the scope protects. */
        const Index& index;
        JAM_DECLARE_NON_COPYABLE (DocumentScope)
    };

    /**
     * @brief Creates an empty index.
     *
     * @param modelToUse  Model that holds the `files` tree and gives the paths of the swap files. It must outlive the index.
     */
    explicit Index (LINGModel& modelToUse);

    /**
     * @brief Calls a function for each document, sorted by the bytes of the path.
     *
     * The order does not depend on the jobs, so two runs on the same project give the same report. Each tree is read
     * from the disk when it is not in memory.
     *
     * @tparam Function  Callable with the signature `void (std::string_view, const jam::Document&, const Index&)`.
     * @param function   Called one time for each document. The path stays valid only during the call.
     */
    template<typename Function>
    void applyToDocuments (const Function& function) const
    {
        for (const auto pathIndex : pathOrder)
            if (sourceHashes.contains (pathIndex))
                if (const auto* document { getOrCreateDocument (pathIndex) }; document != nullptr)
                    function (paths.getView (pathIndex), *document, *this);
    }

    /**
     * @brief Removes what a new `files` tree does not name, and keeps the rest.
     *
     * A change of the build files replaces the whole tree, but most units stay the same. Their symbols stay in the index,
     * so the daemon does not index them again. Call `addPathRows()` and `addUnitRows()` first.
     *
     * @param files  New `files` tree.
     */
    void removeDocuments (const jam::Properties& files);

    /**
     * @brief Reports on the model that the index is complete.
     *
     * Sets `Id::documents` to the number of documents. A listener gets a message each time, also when the number is the
     * same, because it marks the end of the work.
     */
    void setDocuments();

    /**
     * @brief Stores the syntax tree of an open editor buffer, or removes a file.
     *
     * The text of a buffer is not on the disk, so its tree cannot be read again. It stays in memory and does not count
     * for `maxCachedDocuments`. Use `addSourceHash()` for a file on the disk.
     *
     * @param path        Full path of the file.
     * @param document    Syntax tree. `nullptr` removes the file from the index.
     * @param sourceHash  Hash of the text. Zero when `document` is `nullptr`.
     */
    void addDocument (std::string_view path, std::unique_ptr<jam::Document> document, int64_t sourceHash);

    /**
     * @brief Records that the swap file of a source file is current.
     *
     * The index reads the tree later, when a query needs it. The symbols of an older text are removed, because their
     * positions are no longer correct.
     *
     * @param path        Full path of the file.
     * @param sourceHash  Hash of the bytes on the disk.
     */
    void addSourceHash (std::string_view path, int64_t sourceHash);

    /**
     * @brief Returns the syntax tree of a file, and reads it from the swap file when it is not in memory.
     *
     * The function is `const`, because the set of trees in memory is not part of the answer. A file that changed on the
     * disk after the last parse gives `nullptr`, because the stored positions do not match its text.
     *
     * @param pathIndex  Index of the path in `paths`.
     * @return The tree, or `nullptr`. It stays valid until the next call, or until the end of the outer `DocumentScope`.
     */
    const jam::Document* getOrCreateDocument (int pathIndex) const;
    /**
     * @brief Reads the syntax tree of each file with a declaration, on all workers at the same time.
     *
     * A symbol search reads the name of every declaration from the text, so it needs every tree. One read after the other
     * takes most of the time of the first search. The function reads them in parallel and returns when all are in memory.
     * It runs a read itself when no worker has started it, so it also ends when the pool is busy with other work.
     *
     * Call it only inside a `DocumentScope`. Without one, the trees over the limit would leave memory before the search.
     *
     * @code{.cpp}
     * const Index::DocumentScope documentScope { index };
     *
     * index.addCachedDocuments (pool);
     * query.workspaceSymbol (request, index);
     * @endcode
     *
     * @param pool  Worker pool for the reads.
     */
    void addCachedDocuments (jam::ThreadPool& pool) const;

    /**
     * @brief Adds the symbols of one unit to the tables.
     *
     * A syntactic document has no effect when the unit has semantic symbols. A semantic document replaces all symbols of
     * the unit, and covers each file that the unit owns.
     *
     * @param rowIndex        Row of the unit in the `files` tree.
     * @param symbolDocument  Symbols of the unit. The index keeps it, because the tables point into it.
     */
    void addBindings (int rowIndex, std::unique_ptr<SymbolDocument> symbolDocument);

    /**
     * @brief Moves a new symbol file to its place and adds its symbols to the tables.
     *
     * A worker writes the file under a temporary name. The move is one step, so another process never reads a file that is
     * not complete. The old symbols are removed first, because Windows does not replace a file that is mapped.
     *
     * @param rowIndex      Row of the unit in the `files` tree.
     * @param temporary     File that the worker wrote.
     * @param hash          Hash of the inputs of the unit.
     * @param languageHash  Hash of the language library.
     * @param family        Family number of the language.
     * @return Success, or a failure with the path when the move or the read fails.
     */
    jam::Result addBindings (int rowIndex, const jam::TemporaryFile& temporary, int64_t hash, int64_t languageHash, int family);

    /**
     * @brief Builds the maps from a path, and from a file name without its extension, to a row.
     *
     * @param files  New `files` tree.
     */
    void addPathRows (const jam::Properties& files);

    /**
     * @brief Selects the owner of each header.
     *
     * Each unit owns its own source file. A header goes to the first unit of this order that includes it:
     * 1. A unit in the folder of the header or above it.
     * 2. A unit that no other unit needs, and that needs no other unit.
     * 3. A unit that other units need first, such as a precompiled header.
     * 4. A unit that needs another unit first.
     *
     * A unit with a precompiled header comes last, because its compiler does not enter the headers in it again.
     *
     * @param files  New `files` tree.
     */
    void addUnitRows (const jam::Properties& files);

    /**
     * @brief Returns the named element at a position of the text.
     *
     * An element can have more than one name token, such as a qualified name, so the result also tells which one.
     *
     * @param document  Syntax tree of the file.
     * @param line      Line, from 1.
     * @param column    Byte column, from 1. Convert an editor column with `getByteColumn()` first.
     * @return Element and index of its name token, or `{ nullptr, -1 }`.
     */
    static std::pair<const jam::Document::Element*, int>
    getElement (const jam::Document& document, int line, int column);

    /**
     * @brief Returns the named element of an entry of `declarations` or `references`.
     *
     * @param occurrence  Path index and record.
     * @return Element and index of its name token, or `{ nullptr, -1 }` when the tree is not available.
     */
    std::pair<const jam::Document::Element*, int> getElement (const std::pair<int, const SymbolDocument::SymbolRecord*>& occurrence) const;

    /**
     * @brief Tells whether a record comes before another one in the same file.
     *
     * @param record       First record.
     * @param otherRecord  Second record.
     * @return `true` when the position of `record` is lower.
     */
    static bool isRecordBefore (const SymbolDocument::SymbolRecord& record, const SymbolDocument::SymbolRecord& otherRecord);

    /**
     * @brief Tells whether a place comes before another one, by the path and then by the position.
     *
     * It is the order of every answer with more than one file.
     *
     * @param leftPathIndex   Path of the first place.
     * @param left            Record of the first place.
     * @param rightPathIndex  Path of the second place.
     * @param right           Record of the second place.
     * @return `true` when the first place is lower.
     */
    bool isOccurrenceBefore (int leftPathIndex, const SymbolDocument::SymbolRecord& left, int rightPathIndex, const SymbolDocument::SymbolRecord& right) const;

    /**
     * @brief Returns the part of a list of places that is in one file.
     *
     * The lists are sorted by path, so a binary search finds the part. For a file with no place, the range is empty and
     * starts where the file belongs, so the result is also the position for an insertion.
     *
     * @tparam Record      Record type: a symbol or a completion.
     * @param occurrences  Sorted list of places.
     * @param pathIndex    Path of the file.
     * @return Range of indices in `occurrences`.
     */
    template<typename Record>
    jam::Range<int> getPathRange (const jam::Array<std::pair<int, const Record*>>& occurrences, int pathIndex) const
    {
        const auto isPathBefore { [this] (const std::pair<int, const Record*>& left, const std::pair<int, const Record*>& right)
        {
            const auto& [leftPathIndex, leftRecord] { left };
            const auto& [rightPathIndex, rightRecord] { right };

            return paths.getView (leftPathIndex).compare (paths.getView (rightPathIndex)) < 0;
        } };
        const std::pair<int, const Record*> probe { pathIndex, nullptr };
        const auto [first, last] { std::equal_range (occurrences.begin(), occurrences.end(), probe, isPathBefore) };

        return { static_cast<int> (std::distance (occurrences.begin(), first)), static_cast<int> (std::distance (occurrences.begin(), last)) };
    }

    /**
     * @brief Returns the symbols that cover a file.
     *
     * @param pathIndex  Path of the file. `symbolFiles` must contain it; test `getTier()` first.
     * @return Symbols of the unit that owns the file.
     */
    const SymbolDocument& getSymbolDocument (int pathIndex) const;

    /**
     * @brief Tells how much the index knows about a file.
     *
     * @param pathIndex  Path of the file.
     * @return `syntactic` from the text alone, `semantic` for final records, or `none`.
     */
    SymbolDocument::Tier getTier (int pathIndex) const noexcept;

    /**
     * @brief Converts a byte offset to a column for the editor.
     *
     * The index counts bytes. An editor can count UTF-16 units, so the two differ on each line with text that is not ASCII.
     *
     * @param document  Syntax tree of the file.
     * @param offset    Byte offset in the text.
     * @param encoding  Name from `lsp::PositionEncodingType`.
     * @return Column, from 0, in units of `encoding`.
     */
    static int getCharacter (const jam::Document& document,
                             size_t offset,
                             std::string_view encoding);

    /**
     * @brief Converts a column from the editor to a byte column.
     *
     * It is the reverse of `getCharacter()`. A column after the end of the line gives the end of the text.
     *
     * @param document  Syntax tree of the file.
     * @param line      Line, from 1.
     * @param column    Column, from 1, in units of `encoding`.
     * @param encoding  Name from `lsp::PositionEncodingType`.
     * @return Byte column, from 1.
     */
    static int getByteColumn (const jam::Document& document,
                              int line,
                              int column,
                              std::string_view encoding);

    /**
     * @brief Tells whether an element has a role, such as a declaration or a reference.
     *
     * The language of the document decides, because an element identifier has no meaning outside its language.
     *
     * @param document  Syntax tree of the file.
     * @param element   Element to test.
     * @param role      Bits from `jam::LanguageRole`.
     * @return `true` when the element has one of the roles.
     */
    bool hasRole (const jam::Document& document, const jam::Document::Element& element, int role) const;
    /**
     * @brief Tells whether a language has a compiler front end, so that its units need an `IndexJob`.
     *
     * A built-in language such as markdown gives all its symbols with the parse.
     *
     * @param family  Family number of the language.
     * @return `false` also when the language is not loaded.
     */
    bool hasIndex (int family) const;

    /**
     * @brief Returns the symbol type that the editor shows for an element.
     *
     * @param document  Syntax tree of the file.
     * @param element   Element with a declaration role.
     * @return Value from `lsp::SymbolType`.
     */
    int getSymbolType (const jam::Document& document, const jam::Document::Element& element) const;

    /**
     * @brief Calls a function for each symbol record on one name of the text.
     *
     * One name can have more than one record. For example, a constructor call names the class and the constructor.
     *
     * @code{.cpp}
     * jam::Array<int64_t> symbols;
     *
     * index.applyToRecords (pathIndex, document, *element, tokenIndex, [&symbols] (const SymbolDocument::SymbolRecord& record)
     * {
     *     symbols.addIfNotAlreadyThere (record.symbol);
     * });
     * @endcode
     *
     * @tparam Function   Callable with the signature `void (const SymbolDocument::SymbolRecord&)`.
     * @param pathIndex   Path of the file.
     * @param document    Syntax tree of the file.
     * @param element     Element that holds the name.
     * @param tokenIndex  Index of the name token of the element.
     * @param function    Called for each record that starts in the token.
     */
    template<typename Function>
    void applyToRecords (int pathIndex,
                         const jam::Document& document,
                         const jam::Document::Element& element,
                         int tokenIndex,
                         const Function& function) const
    {
        if (const auto stored { symbolFiles.find (pathIndex) }; stored != symbolFiles.end())
        {
            const auto& [storedPathIndex, unitFile] { *stored };
            const auto& [unitPathIndex, file] { unitFile };
            const auto fileSymbols { symbolDocuments.at (unitPathIndex)->getSymbols (*file) };
            const auto& token { element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex) };
            const auto line { static_cast<int> (document.getLineNumber (token.offset())) };
            const auto column { static_cast<int> (document.getColumnNumber (token.offset())) };
            const auto endColumn { column + static_cast<int> (document.getView (token).size()) };
            const auto recordPosition { [] (const SymbolDocument::SymbolRecord& record)
            {
                return std::make_pair (record.line, record.column);
            } };
            const auto firstRecord { std::lower_bound (fileSymbols.begin(), fileSymbols.end(), std::make_pair (line, column),
                [&recordPosition] (const SymbolDocument::SymbolRecord& record, const std::pair<int, int>& position)
                {
                    return recordPosition (record) < position;
                }) };

            for (auto record { firstRecord }; record != fileSymbols.end() and recordPosition (*record) < std::make_pair (line, endColumn); ++record)
                function (*record);
        }
    }

    /**
     * @brief Calls a function for a part of a list of places, with the element of each place.
     *
     * A place whose tree is not available or whose position has no name is left out.
     *
     * @tparam Function    Callable with the signature `void (int, const jam::Document&, const jam::Document::Element&, int, const SymbolDocument::SymbolRecord&)`: path index, tree, element, name token, record.
     * @param occurrences  List from `declarations` or `references`.
     * @param range        Indices in the list.
     * @param function     Called for each place.
     */
    template<typename Function>
    void applyToOccurrences (const jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>& occurrences,
                             jam::Range<int> range,
                             const Function& function) const
    {
        for (auto occurrence { occurrences.begin() + range.getStart() }; occurrence != occurrences.begin() + range.getEnd(); ++occurrence)
        {
            const auto& [pathIndex, record] { *occurrence };

            if (const auto* document { getOrCreateDocument (pathIndex) }; document != nullptr)
                if (const auto [element, tokenIndex] { getElement (*document, record->line, record->column) }; element != nullptr)
                    function (pathIndex, *document, *element, tokenIndex, *record);
        }
    }

    /**
     * @brief Calls a function for each place of a list.
     *
     * @tparam Function    Callable with the signature of the overload with a range.
     * @param occurrences  List from `declarations` or `references`.
     * @param function     Called for each place.
     */
    template<typename Function>
    void applyToOccurrences (const jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>& occurrences,
                             const Function& function) const
    {
        applyToOccurrences (occurrences, jam::Range<int> { 0, occurrences.size() }, function);
    }

    /**
     * @brief Calls a function for each place of a list that is in one file.
     *
     * @tparam Function    Callable with the signature of the overload with a range.
     * @param occurrences  List from `declarations` or `references`.
     * @param pathIndex    Path of the file.
     * @param function     Called for each place.
     */
    template<typename Function>
    void applyToOccurrences (const jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>& occurrences,
                             int pathIndex,
                             const Function& function) const
    {
        applyToOccurrences (occurrences, getPathRange (occurrences, pathIndex), function);
    }

    /**
     * @brief Reads a syntax tree from its swap file.
     *
     * It saves the parse of a file that did not change. The stamp in the swap file must match the text, the language and
     * the version of ling. Another process can damage a cache file, so the function checks the structure before the use.
     *
     * @param swapFile      File to read. It can be absent.
     * @param sourceText    Text of the source file. The tokens of the tree point into it.
     * @param language      Language that reads the tree.
     * @param hash          Hash of the source file.
     * @param languageHash  Hash of the language library.
     * @param family        Family number of the language.
     * @return The tree, or `nullptr` when the caller must parse the text.
     */
    static std::unique_ptr<jam::Document>
    readSwapFile (const jam::File& swapFile,
                  std::string_view sourceText,
                  const std::shared_ptr<const Language>& language,
                  int64_t hash,
                  int64_t languageHash,
                  int family);

    /**
     * @brief Maps the symbol file of a unit.
     *
     * @param swapFile      File to map. It can be absent.
     * @param hash          Hash of the inputs of the unit.
     * @param languageHash  Hash of the language library.
     * @param family        Family number of the language.
     * @return The symbols, or `nullptr` when the unit must be indexed.
     */
    static std::unique_ptr<SymbolDocument>
    readSwapFile (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family);

    /**
     * @brief Returns the text of a file without terminal escape sequences.
     *
     * A log or a captured terminal page can hold them, and no language knows them. Move the text in: a file without an
     * escape character comes back with no copy.
     *
     * @param text  Text of the file.
     * @return Plain text.
     */
    static jam::String getDecodedText (jam::String text);

    /**
     * @brief Writes a syntax tree to its swap file, for the next start of ling.
     *
     * @param swapFile      File to replace. Its folder must exist.
     * @param document      Syntax tree. The function adds the stamp to its root.
     * @param hash          Hash of the source file.
     * @param languageHash  Hash of the language library.
     * @param family        Family number of the language.
     * @return Success, or a failure that names the cause.
     */
    static jam::Result writeSwapFile (const jam::File& swapFile,
                                       jam::Document& document,
                                       int64_t hash,
                                       int64_t languageHash,
                                       int family);

    /**
     * @brief Marks a syntax tree with everything that must match before it is used again.
     *
     * Use it for the tree of an open buffer, which has no swap file. The queries read the family from the root.
     *
     * @param document      Syntax tree.
     * @param hash          Hash of the source text.
     * @param languageHash  Hash of the language library.
     * @param family        Family number of the language.
     */
    static void addStamp (jam::Document& document, int64_t hash, int64_t languageHash, int family);

    /** @brief Model of the project. */
    LINGModel& model;

    /** @brief Every path that the index has seen. The position of a path never changes, so all tables use it as the key. */
    jam::Strings paths;

    /** @brief Path indices in the order of the path bytes, for reports that do not depend on the jobs. */
    jam::Array<int> pathOrder;

    /** @brief Hash of the current text of each parsed file, by path index. */
    jam::HashMap<int, int64_t> sourceHashes;

    /** @brief Current language of each family number. */
    jam::HashMap<int, std::shared_ptr<const Language>> languages;

    /** @brief Every library language that was loaded. A replaced library stays loaded, because a worker thread that ran its code can still use it. */
    jam::Array<std::shared_ptr<const Language>> loadedLanguages;

    /**
     * @brief Declarations of each symbol, sorted by path and position.
     *
     * The pointers go into `symbolDocuments`. Remove the entries of a document before the document.
     */
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>> declarations;

    /** @brief Uses of each symbol that are not a declaration, sorted by path and position. The pointers go into `symbolDocuments`. */
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>> references;

    /** @brief Members of each scope symbol. `SymbolDocument::noSymbol` is the global scope. */
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::CompletionRecord*>>> completions;

    /** @brief Symbols of each unit, by the path index of the unit. */
    jam::HashMap<int, std::unique_ptr<SymbolDocument>> symbolDocuments;

    /** @brief For each file with symbols: the path index of its unit, and its entry in the symbols of that unit. */
    jam::HashMap<int, std::pair<int, const SymbolDocument::FileEntry*>> symbolFiles;

    /** @brief Owner of each file. The index jobs share the current table. */
    std::shared_ptr<const UnitOwners> unitOwners { std::make_shared<const UnitOwners>() };

    /** @brief Maps a full path to its row in the `files` tree. */
    jam::HashMap<jam::String, int> pathRows;

    /** @brief Maps a file name without its extension to its rows. It finds the source file of a header. */
    jam::HashMap<jam::String, jam::Array<int>> stemRows;

    /**
     * @brief Reads a list of row indices from a property without a copy.
     *
     * A unit of a large project has thousands of dependencies, so the property holds them as one shared block.
     *
     * @code{.cpp}
     * const auto value { unit.getProperty (Id::dependencies) }; // keeps the block alive
     *
     * for (const auto rowIndex : Index::getIntSpan (value))
     *     addRow (rowIndex);
     * @endcode
     *
     * @param value  Property value. It must outlive the span, so do not pass a temporary.
     * @return The indices, or an empty span when the property is not set.
     */
    static jam::Span<const int> getIntSpan (const jam::PropertyValue& value) noexcept;

private:
    /**
     * @brief Tells whether bindings for @p unitPathIndex remain valid against @p files and @c unitOwners.
     *
     * @param unitPathIndex  Path index of the unit in @c paths.
     * @param files          Current files child tree.
     * @return @c true for a syntactic unit whose path is still in @c pathRows, or a semantic unit that keeps its arguments and still owns every bound file.
     */
    bool isUnitRetained (int unitPathIndex, const jam::Properties& files) const;

    /** @brief Binds a single-file syntactic SymbolDocument without downgrading an existing semantic binding. */
    void addSyntacticBindings (int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument);

    /** @brief Binds a semantic SymbolDocument to each owned file and erases the syntactic documents of other units that it replaces. */
    void addSemanticBindings (int rowIndex, int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument);

    /** @brief Unregisters all symbolFiles and symbol tables contributed by unit @p unitPathIndex. */
    void removeBindings (int unitPathIndex);

    /** @brief Removes completions, declarations, and references registered for @p pathIndex. */
    void removeSymbols (int pathIndex);
    /**
     * @brief Evicts stale cached symbol data for `pathIndex` when its stored source hash differs from `sourceHash`.
     *
     * Looks up `pathIndex` in `sourceHashes`; if found with a different hash and present in
     * `symbolFiles`, calls `removeSymbols(pathIndex)` and erases `pathIndex` from `symbolFiles`.
     *
     * @param pathIndex   File path table index to check.
     * @param sourceHash  Current content hash of the source file.
     */
    void removeSymbolFile (int pathIndex, int64_t sourceHash);

    /** @brief Removes all occurrences for @p pathIndex from @p symbols under @p symbol. */
    void removeOccurrences (jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>>& symbols,
                            int64_t symbol,
                            int pathIndex);

    /** @brief Removes completion records contributed by @p file at @p pathIndex from completions. */
    void removeCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /** @brief Registers all completion records of @p file at @p pathIndex into completions. */
    void addCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /** @brief Populates completions, declarations, and references from @p file at @p pathIndex. */
    void addSymbols (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /** @brief Inserts per-symbol @p blocks for @p pathIndex into @p symbols in path byte order. */
    void addOccurrences (jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>>& symbols,
                         int pathIndex,
                         const jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>>& blocks);

    /**
     * @brief Returns the index of @p path in paths, inserting it into paths and pathOrder when absent.
     *
     * Nothing removes entries from paths, so each pathIndex stays valid for the
     * lifetime of the Index.
     *
     * @param path  Source path string.
     * @return Stable pathIndex in paths.
     */
    int getOrCreatePathIndex (std::string_view path);

    /**
     * @struct DocumentJob
     * @brief Reads one syntax tree from its swap file, on a worker or on the message thread.
     *
     * It holds a copy of each input, so a worker does not read the model or the index. `addCachedDocument()` takes the
     * result on the message thread.
     */
    struct DocumentJob final : jam::ThreadPoolJob
    {
        /**
         * @brief Collects the inputs of one read.
         *
         * @param pathIndexToUse     Index of the path in `paths`.
         * @param fileToUse          Source file.
         * @param swapFileToUse      Swap file of the syntax tree.
         * @param languageToUse      Language that reads the tree.
         * @param hashToUse          Hash that the source file must have.
         * @param languageHashToUse  Hash of the language library.
         * @param familyToUse        Family number of the language.
         */
        DocumentJob (int pathIndexToUse,
                     const jam::File& fileToUse,
                     const jam::File& swapFileToUse,
                     std::shared_ptr<const Language> languageToUse,
                     int64_t hashToUse,
                     int64_t languageHashToUse,
                     int familyToUse);

        /** @brief Reads the tree. A second call has no effect, so the caller can run a job that the pool did not start. */
        JobStatus runJob() override;
        /** @brief Returns the tree, or `nullptr` when the source file changed or its swap file is not valid. */
        std::unique_ptr<jam::Document> getDocument();

        int pathIndex;///< Index of the path in `paths`.
        jam::File file;///< Source file.
        jam::File swapFile;///< Swap file of the syntax tree.
        std::shared_ptr<const Language> language;///< Language that reads the tree.
        int64_t hash;///< Hash that the source file must have.
        int64_t languageHash;///< Hash of the language library.
        int family;///< Family number of the language.
        std::unique_ptr<jam::Document> document;///< Result of the read.
        jam::Result result { jam::Result::ok() };///< Failure of the read, for the message to the user.
        bool isFinished { false };///< Prevents a second read. The end of the wait in the pool orders the access.
    };

    /**
     * @brief Collects the inputs to read the syntax tree of a file.
     *
     * @param pathIndex   Path of the file.
     * @param storedHash  Hash of the file in `sourceHashes`.
     * @return The job, or `nullptr` when the file has no row or no loaded language.
     */
    std::unique_ptr<DocumentJob> getDocumentJob (int pathIndex, int64_t storedHash) const;
    /** @brief Removes a file from the list of trees that can leave memory. */
    void removeCachedDocument (int pathIndex) const;
    /** @brief Takes the tree of a finished job into memory, and reports its failure to the user. */
    void addCachedDocument (DocumentJob& job) const;
    /** @brief Removes the trees over `maxCachedDocuments`, the one with the oldest use first. Has no effect inside a `DocumentScope`. */
    void evictCachedDocuments() const;

    /** @brief Number of trees from the disk that stay in memory between two requests. */
    static constexpr int maxCachedDocuments { 64 };
    /** @brief Syntax trees in memory, by path index: each open buffer, and the files of the last queries. */
    mutable jam::HashMap<int, std::unique_ptr<jam::Document>> documents;
    /** @brief Trees from the disk, the oldest use first. An open buffer is not in the list. */
    mutable jam::Array<int> cachedDocuments;
    /** @brief Number of open `DocumentScope` objects. */
    mutable int evictionLockDepth { 0 };

    JAM_DECLARE_NON_COPYABLE (Index)
};
