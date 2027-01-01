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
 * files. A semantic document replaces a syntactic one, and never the reverse, so the data of one file does not get worse.
 * This is not true for a list over many files. The parse and the compiler give different numbers to one symbol, so while
 * only some units are semantic, a list can lose the uses that it had before. `Processor` therefore holds back a question
 * about symbols in that time.
 *
 * A syntax tree is large, and most files are not read again after the index. The index keeps only the hash of each
 * source file, and reads a tree from its swap file when a query needs it. At most `maxCachedDocuments` trees from the
 * disk stay in memory.
 *
 * `Processor` writes the index and `Query` reads it, both on the message thread. A worker only runs a `DocumentJob` or
 * reads the shared `UnitOwners`.
 *
 * @code{.cpp}
 * const Index::DocumentScope documentScope { index, pool };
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
     * @brief One place of a symbol: the index of its path in `paths`, and its record.
     *
     * The record stays in the symbol file of its unit, so a place holds no copy. The pointer is valid until the symbols of
     * the unit change, so use it only inside one request.
     */
    using Occurrence = std::pair<int, const SymbolDocument::SymbolRecord*>;
    /** @brief Places of one symbol, sorted by path and position. The order lets `applyToOccurrences()` find the places of one file with a binary search. */
    using Occurrences = jam::Array<Occurrence>;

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
         * @param fileRow  Row of the file in the `files` tree.
         * @param unitRow  Row of the unit in the `files` tree.
         */
        void addIfAbsent (std::string_view path, int fileRow, int unitRow);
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
         * @param file     File to test, as the compiler reports it.
         * @param unitRow  Row of the unit that asks.
         * @return `true` when another unit owns `file`, or when no unit owns `file` and it lies outside `roots`.
         */
        bool isForeign (const jam::File& file, int unitRow) const;

        /** @brief Maps the full path of a file to the row of its unit. */
        jam::HashMap<jam::String, int> rows;
        /**
         * @brief Maps the row of a unit to the rows of the files that it owns.
         *
         * It is the reverse of `rows`. The stamp of a unit holds the paths of these files, because a unit that gets one
         * more header must be indexed again, although its own text and command did not change.
         */
        jam::HashMap<int, jam::Array<int>> files;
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
     * The outer scope removes the trees over the limit at its end. It gives them to a worker, because the destruction of
     * some hundred large trees takes longer than most answers, and the message thread must serve the next request.
     *
     * @code{.cpp}
     * const Index::DocumentScope documentScope { index, pool };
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
         * @param poolToUse   Worker pool that destroys the removed trees. It must outlive the scope.
         */
        DocumentScope (const Index& indexToUse, jam::ThreadPool& poolToUse);
        /** @brief Permits the removal again. The outer scope gives the trees over the limit to a worker. */
        ~DocumentScope();
        /** @brief Index that the scope protects. */
        const Index& index;
        /** @brief Worker pool that destroys the removed trees. */
        jam::ThreadPool& pool;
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
     * @brief Records that a swap file is current, and keeps the tree that the parse already made.
     *
     * Use it in place of `addSourceHash()` when a waiting request reads all trees, such as a symbol search. That request
     * would otherwise read again from the disk what a worker had in memory a moment before. The tree counts for
     * `maxCachedDocuments`, so the end of the next outer `DocumentScope` can remove it.
     *
     * @param path        Full path of the file.
     * @param document    Syntax tree. It must not be `nullptr`.
     * @param sourceHash  Hash of the bytes on the disk.
     */
    void addCachedDocument (std::string_view path, std::unique_ptr<jam::Document> document, int64_t sourceHash);

    /**
     * @brief Returns the syntax tree of a file, and reads it from the swap file when it is not in memory.
     *
     * The function is `const`, because the set of trees in memory is not part of the answer. A file that changed on the
     * disk after the last parse gives `nullptr`, because the stored positions do not match its text. Inside one
     * `DocumentScope`, a read that failed is not tried again.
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
     * const Index::DocumentScope documentScope { index, pool };
     *
     * index.addCachedDocuments (pool);
     * query.workspaceSymbol (request, index);
     * @endcode
     *
     * @param pool  Worker pool for the reads.
     */
    void addCachedDocuments (jam::ThreadPool& pool) const;
    /**
     * @brief Reads the syntax tree of each file that names one symbol, on all workers at the same time.
     *
     * A rename needs the tree of each place, and a common symbol is in hundreds of files. Use this overload when the
     * question is about one symbol, because it reads no other file.
     *
     * Call it only inside a `DocumentScope`.
     *
     * @param pool    Worker pool for the reads.
     * @param symbol  Key in `declarations` and `references`. A symbol with no entry reads nothing.
     */
    void addCachedDocuments (jam::ThreadPool& pool, int64_t symbol) const;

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
     * @brief Installs a content-addressed `.symbols` file, maps it read-only, and prunes superseded siblings.
     *
     * Unmaps and removes the unit's previous `SymbolDocument` first so the process holds at most one mapped snapshot
     * per unit. Moves `temporary` onto its `<stem>.<hash>.symbols` target path, maps the target file through
     * `readSwapFile()`, binds its symbols, and calls `LINGModel::pruneStaleSwapFiles()`.
     *
     * Ignores a rename failure before `readSwapFile()` deliberately. Because the target file name encodes `hash`, a
     * rename that fails on Windows when another process already wrote and mapped that exact file leaves identical
     * bytes on disk. `readSwapFile()` validates those bytes in full.
     *
     * @param rowIndex      Row of the unit in the `files` tree.
     * @param temporary     Completed temporary file targeting `LINGModel::getSwapFile (baseSwapFile, hash)`.
     * @param hash          Expected 64-bit stamp of the unit inputs and build output.
     * @param languageHash  Expected hash of the language library.
     * @param family        Language family number of the unit.
     * @return `jam::Result::ok()` when the target `.symbols` file maps and validates, or a failure naming the target path.
     * @see LINGModel::getSwapFile, LINGModel::pruneStaleSwapFiles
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
     * @brief Returns the named element of an entry of `declarations` or `references`.
     *
     * @param occurrence  Path index and record.
     * @return Element and index of its name token, or `{ nullptr, -1 }` when the tree is not available.
     */
    std::pair<const jam::Document::Element*, int> getElement (const Occurrence& occurrence) const;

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
     * @brief Returns the length of a text in the units of the editor.
     *
     * Use it for a text that is a name or a part of one line, with no position in a document.
     *
     * @param text      Text in UTF-8.
     * @param encoding  Name from `lsp::PositionEncodingType`.
     * @return Length in units of `encoding`.
     */
    static int getCharacter (std::string_view text, std::string_view encoding);

    /**
     * @brief Converts a byte column to a column for the editor, in a text that has no syntax tree.
     *
     * The compiler can name a position in a file outside the project, such as a system header. ling holds no tree and thus no
     * line table of that file. A line after the end of the text gives 0.
     *
     * @param source    Complete text of the file, with the bytes that the compiler counted.
     * @param line      Line, from 1.
     * @param column    Byte column, from 1.
     * @param encoding  Name from `lsp::PositionEncodingType`.
     * @return Column, from 0, in units of `encoding`.
     */
    static int getCharacter (std::string_view source, int line, int column, std::string_view encoding);

    /**
     * @brief Converts a column from the editor to a byte column.
     *
     * It is the reverse of `getCharacter()`. An editor can send a position that is older than the text. A column after the
     * end of its line gives the end of that line, so it never names a symbol of the next line. A line after the end of the
     * text gives `column` without a change, because no record is there.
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
     * @brief Tells whether a language runs background semantic indexing beyond `parse()`.
     *
     * A built-in language such as markdown gives all its symbols with the parse.
     *
     * @param family  Family number of the language.
     * @return `false` also when the language is not loaded.
     */
    bool hasIndex (int family) const;
    /**
     * @brief Tells whether the compiler gave the symbols of a unit.
     *
     * @param unitPathIndex  Path index of the unit.
     * @return `false` when the unit has no symbols, or only the symbols of its parse.
     */
    bool hasSemanticSymbols (int unitPathIndex) const;
    /**
     * @brief Tells whether each file that a unit owns still has semantic symbols.
     *
     * A header can lose its symbols while the unit keeps its stamp, for example after an edit and its reversal. The unit
     * then looks current, but it must be indexed again.
     *
     * @param unitRow        Row of the unit in the `files` tree.
     * @param unitPathIndex  Path index of the unit. The unit must have a symbol document.
     * @return `true` when no owned file misses its symbols.
     */
    bool hasSymbolFiles (int unitRow, int unitPathIndex) const;

    /**
     * @brief Returns the symbol type that the editor shows for an element.
     *
     * @param document  Syntax tree of the file.
     * @param element   Element with a declaration role.
     * @return Value from `lsp::SymbolType`.
     */
    int getSymbolType (const jam::Document& document, const jam::Document::Element& element) const;

    /**
     * @brief Returns the records that start in a range of one line.
     *
     * The records of a file are sorted by position, so two binary searches find them and nothing is copied.
     *
     * @param pathIndex  Path of the file.
     * @param line       Line, from 1.
     * @param column     Byte column of the start, from 1.
     * @param length     Length of the range in bytes.
     * @return Records in the order of their positions. The span is valid until the symbols of the unit change.
     */
    jam::Span<const SymbolDocument::SymbolRecord> getRecords (int pathIndex, int line, int column, int length) const;
    /**
     * @brief Returns the records that name an element, without the records inside its name.
     *
     * One token of the grammar can hold more than one name of the compiler. For example, the token of a qualified name
     * also holds its class. A question about the element is a question about the record that covers the whole token. When
     * no record covers it, the function returns all records in the token.
     *
     * @param pathIndex   Path of the file.
     * @param document    Syntax tree of the file.
     * @param element     Element that holds the name.
     * @param tokenIndex  Index of the name token of the element.
     * @return Records of the name, or an empty span when the file has no symbol there.
     */
    jam::Span<const SymbolDocument::SymbolRecord> getNameRecords (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex) const;
    /**
     * @brief Returns the declaration whose text holds a place, such as the function that makes a call.
     *
     * The index job stores this relation, so the blast radius of a symbol needs no syntax tree.
     *
     * @param occurrence  Path index and record, from `declarations` or `references`.
     * @return The declaration, or `nullptr` for a place outside each declaration. The index owns it.
     */
    const SymbolDocument::DeclarationEntry* getDeclaration (const Occurrence& occurrence) const;
    /**
     * @brief Returns the symbols that the declaration around a place uses, so that a query can test one declaration for many symbols.
     *
     * The index job stores the list, so the test needs no syntax tree.
     *
     * @param occurrence  Path index and record, from `declarations` or `references`.
     * @return Symbol numbers, sorted and with no duplicate, for a binary search. Empty for a place outside each declaration.
     *         The span is valid until the symbols of the unit change.
     * @see getDeclaration
     */
    jam::Span<const int64_t> getUses (const Occurrence& occurrence) const;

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
        const auto& token { element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex) };

        for (const auto& record : getRecords (pathIndex, static_cast<int> (document.getLineNumber (token.offset())), static_cast<int> (document.getColumnNumber (token.offset())), static_cast<int> (token.length())))
            function (record);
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
    void applyToOccurrences (const Occurrences& occurrences,
                             jam::Range<int> range,
                             const Function& function) const
    {
        for (auto occurrence { occurrences.begin() + range.getStart() }; occurrence != occurrences.begin() + range.getEnd(); ++occurrence)
        {
            const auto& [pathIndex, record] { *occurrence };

            if (const auto* document { getOrCreateDocument (pathIndex) }; document != nullptr)
                if (const auto [element, tokenIndex] { Language::getElement (*document, record->line, record->column) }; element != nullptr)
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
    void applyToOccurrences (const Occurrences& occurrences,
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
    void applyToOccurrences (const Occurrences& occurrences,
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
    jam::HashMap<int64_t, Occurrences> declarations;

    /** @brief Uses of each symbol that are not a declaration, sorted by path and position. The pointers go into `symbolDocuments`. */
    jam::HashMap<int64_t, Occurrences> references;

    /** @brief Members of each scope symbol. `SymbolDocument::noSymbol` is the global scope. */
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::CompletionRecord*>>> completions;

    /** @brief Direct base-class edges of each derived class symbol, sorted by path index. Pointers address `symbolDocuments`. */
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::BaseEdge*>>> bases;

    /** @brief Symbols of each unit, by the path index of the unit. */
    jam::HashMap<int, std::unique_ptr<SymbolDocument>> symbolDocuments;

    /** @brief For each file with symbols: the path index of its unit, and its entry in the symbols of that unit. */
    jam::HashMap<int, std::pair<int, const SymbolDocument::FileEntry*>> symbolFiles;

    /** @brief Owner of each file. The index jobs share the current table. */
    std::shared_ptr<const UnitOwners> unitOwners { std::make_shared<const UnitOwners>() };

    /** @brief Maps a file name without its extension to its rows. It finds the source file of a header. */
    jam::HashMap<jam::String, jam::Array<int>> stemRows;

    /**
     * @brief For each row of the `files` tree, the rows of the units that use the file. A unit uses its own source file.
     *
     * An edit of a header makes some units stale. This list finds them without a search in the dependencies of each unit.
     */
    jam::Array<jam::Array<int>> unitRows;

    /**
     * @brief For each row of the `files` tree, the index of its path in `paths`.
     *
     * The readiness of a project and the test for changed files go over all rows. This list saves them the search for the
     * path of each row. `addPathRows()` builds it.
     */
    jam::Array<int> rowPaths;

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

    /**
     * @brief Reads the time of a file from the disk, so that a request does not get an answer from an old text.
     *
     * The function reads `rowPaths` and `paths` and changes nothing. Workers can call it at the same time, while the message
     * thread waits for them and adds no path.
     *
     * @param rowIndex  Row of the file in the `files` tree.
     * @return Time in milliseconds, to compare with `Id::modificationTime` of the row.
     */
    int64_t getModificationTime (int rowIndex) const;

    /**
     * @struct DocumentJob
     * @brief Gets the syntax tree of one file from the disk, on a worker or on the message thread.
     *
     * It holds a copy of each input, so a worker does not read the model or the index. `addCachedDocument()` takes the
     * result on the message thread.
     *
     * The swap file is only a faster source for the tree. When it is absent or damaged, the job parses the source file and
     * writes the swap file again, so a damaged cache does not take the answer from the user.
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

        /**
         * @brief Reads the tree, or parses the source file when its swap file is not usable.
         *
         * A second call has no effect, so the caller can run a job that the pool did not start. Produces no tree when
         * the text on disk no longer matches `hash`, because stored positions belong to another text.
         *
         * @return `JobStatus::jobHasFinished`.
         */
        JobStatus runJob() override;

        int pathIndex;///< Index of the path in `paths`.
        jam::File file;///< Source file.
        jam::File swapFile;///< Swap file of the syntax tree. The job writes it again when it is not usable.
        std::shared_ptr<const Language> language;///< Language that reads the tree.
        int64_t hash;///< Hash that the source file must have.
        int64_t languageHash;///< Hash of the language library.
        int family;///< Family number of the language.
        std::unique_ptr<jam::Document> document;///< Result, or `nullptr` when the file changed or cannot be parsed.
        jam::Result result { jam::Result::ok() };///< Failure of the parse or of the write, for the message to the user.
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

private:
    /**
     * @brief Tells whether a record comes before another one in the same file.
     *
     * @param record       First record.
     * @param otherRecord  Second record.
     * @return `true` when the position of `record` is lower.
     */
    static bool isRecordBefore (const SymbolDocument::SymbolRecord& record, const SymbolDocument::SymbolRecord& otherRecord);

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

    /** @brief Path indices in the order of the path bytes, for reports that do not depend on the jobs. */
    jam::Array<int> pathOrder;

    /**
     * @brief Tells whether the symbols of a unit are still correct for a new `files` tree.
     *
     * The owner of a header can change with the tree. A unit that lost a header would leave the symbols of that header in
     * two places, so the unit goes away and is indexed again.
     *
     * @param unitPathIndex  Path index of the unit in `paths`.
     * @param files          New `files` tree.
     * @return `true` for a syntactic unit whose path is in `pathRows`, and for a semantic unit that keeps its command and each of its files.
     */
    bool isUnitRetained (int unitPathIndex, const jam::Properties& files) const;

    /**
     * @brief Installs parse-tier symbols when neither the unit nor the file already holds semantic symbols.
     *
     * Prevents an asynchronous `ParseJob` finish from downgrading compiler symbols that arrived earlier.
     *
     * @param unitPathIndex   Path index of the parsed file in `paths`.
     * @param symbolDocument  Syntactic symbol document that `symbolDocuments` adopts when accepted.
     */
    void addSyntacticBindings (int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument);

    /**
     * @brief Installs compiler-tier symbols for every file that `rowIndex` owns and drops replaced syntactic documents.
     *
     * @param rowIndex        Row of the translation unit in the `files` tree.
     * @param unitPathIndex   Path index of the translation unit in `paths`.
     * @param symbolDocument  Semantic symbol document that `symbolDocuments` adopts.
     */
    void addSemanticBindings (int rowIndex, int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument);

    /**
     * @brief Unbinds every record pointer into a unit's `SymbolDocument` before unmapping or replacing it.
     *
     * @param unitPathIndex  Path index of the unit in `paths`.
     */
    void removeBindings (int unitPathIndex);

    /**
     * @brief Removes one file's entries from `completions`, `bases`, `declarations`, and `references`.
     *
     * @pre `symbolFiles` contains `pathIndex`.
     * @param pathIndex  Path index of the file in `paths`.
     */
    void removeSymbols (int pathIndex);
    /**
     * @brief Removes the symbols of a file when its text changed.
     *
     * The positions of the old symbols point into the old text. An answer from them would name the wrong place, so the file
     * has no symbols until its parse or its unit gives new ones.
     *
     * @param pathIndex   Path of the file.
     * @param sourceHash  Hash of the new text. An equal hash changes nothing.
     */
    void removeSymbolFile (int pathIndex, int64_t sourceHash);

    /**
     * @brief Erases one file's contiguous occurrence slice for `symbol` and drops empty map keys.
     *
     * @param symbols    `declarations` or `references` table to update.
     * @param symbol     64-bit symbol identifier.
     * @param pathIndex  Path index of the file in `paths`.
     */
    void removeOccurrences (jam::HashMap<int64_t, Occurrences>& symbols,
                            int64_t symbol,
                            int pathIndex);

    /**
     * @brief Erases one file's completion slices across every scope that `file` touches.
     *
     * @param pathIndex       Path index of the file in `paths`.
     * @param symbolDocument  Document owning `file`.
     * @param file            File entry that gave the completions.
     */
    void removeCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /**
     * @brief Batches one file's completion records by scope and inserts each block in path-sorted order.
     *
     * Grouping per scope first searches each scope's occurrence list once instead of once per member.
     *
     * @param pathIndex       Path index of the file in `paths`.
     * @param symbolDocument  Document owning `file`.
     * @param file            File entry that supplies the completions.
     */
    void addCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /**
     * @brief Erases one file's base-class edges across every derived class symbol declared in `file`.
     *
     * @param pathIndex       Path index of the file in `paths`.
     * @param symbolDocument  Document owning `file`.
     * @param file            File entry whose base edges are being removed.
     */
    void removeBases (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /**
     * @brief Groups one file's base-class edges by derived symbol and inserts each slice in path-sorted order.
     *
     * @param pathIndex       Path index of the file in `paths`.
     * @param symbolDocument  Document owning `file`.
     * @param file            File entry supplying the base edges.
     */
    void addBases (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /**
     * @brief Removes every `(pathIndex, Record*)` slice contributed by `records` from a keyed index map.
     *
     * Deduplicates keys extracted by `getKey` first so each affected bucket in `target` undergoes one binary-searched
     * range erase, deleting empty buckets afterward.
     *
     * @tparam Record     Mapped record type (`CompletionRecord` or `BaseEdge`).
     * @tparam GetKey     Callable extracting the `int64_t` map key from a `const Record&`.
     * @param target      Index map (`completions` or `bases`) to prune.
     * @param pathIndex   Path index of the file in `paths`.
     * @param records     File-scoped record span from `SymbolDocument`.
     * @param getKey      Key extractor for `Record`.
     */
    template <typename Record, typename GetKey>
    void removeIndexedRecords (jam::HashMap<int64_t, jam::Array<std::pair<int, const Record*>>>& target,
                               int pathIndex,
                               jam::Span<const Record> records,
                               const GetKey& getKey);

    /**
     * @brief Groups `records` by `getKey` and inserts each `(pathIndex, Record*)` block into `target` in path-sorted order.
     *
     * Batching per key locates each bucket's insertion point once via `getPathRange()` rather than once per record.
     *
     * @tparam Record     Mapped record type (`CompletionRecord` or `BaseEdge`).
     * @tparam GetKey     Callable extracting the `int64_t` map key from a `const Record&`.
     * @param target      Index map (`completions` or `bases`) receiving the pointers.
     * @param pathIndex   Path index of the file in `paths`.
     * @param records     File-scoped record span from `SymbolDocument`.
     * @param getKey      Key extractor for `Record`.
     */
    template <typename Record, typename GetKey>
    void addIndexedRecords (jam::HashMap<int64_t, jam::Array<std::pair<int, const Record*>>>& target,
                            int pathIndex,
                            jam::Span<const Record> records,
                            const GetKey& getKey);

    /**
     * @brief Inserts one file's completions, bases, declarations, and references into the index tables.
     * Call `removeSymbols()` first when `symbolFiles` already binds `pathIndex`.
     *
     * @param pathIndex       Path index of the file in `paths`.
     * @param symbolDocument  Document owning `file`.
     * @param file            File entry that supplies the records.
     */
    void addSymbols (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file);

    /**
     * @brief Inserts pre-grouped per-symbol occurrence blocks at `pathIndex`'s sorted position.
     *
     * @param symbols    `declarations` or `references` table receiving the blocks.
     * @param pathIndex  Path index of the file in `paths`.
     * @param blocks     Per-symbol occurrence slices from one file.
     */
    void addOccurrences (jam::HashMap<int64_t, Occurrences>& symbols,
                         int pathIndex,
                         const jam::HashMap<int64_t, Occurrences>& blocks);
    /**
     * @brief Returns the index of a path, and gives the path an index when it is new.
     *
     * No path is ever removed. An index is thus valid for the life of the object, and each table can use it as a key.
     *
     * @param path  Full path of the file.
     * @return Index in `paths`.
     */
    int getOrCreatePathIndex (std::string_view path);

    /**
     * @brief Runs the reads on the pool, and takes each result on the calling thread.
     *
     * The loop starts with the last job. When the pool did not start it, `removeJob()` takes it back and the caller runs
     * it. The caller thus works from the end while the workers work from the start, and it never only waits.
     *
     * @param pool  Worker pool for the reads.
     * @param jobs  Reads to run. Each one is complete when the function returns.
     */
    void runDocumentJobs (jam::ThreadPool& pool, const jam::Array<std::unique_ptr<DocumentJob>>& jobs) const;

    /**
     * @brief Takes the tree of a finished job into memory, and shows a failure of the job to the user.
     *
     * A job with no tree means that the file changed or cannot be parsed. Its path goes into `failedDocuments`, and its row
     * loses the time of the file. The next request then sees a stale file and parses it again.
     *
     * @param job  Finished job. The function takes its tree.
     */
    void addCachedDocument (DocumentJob& job) const;
    /**
     * @brief Stores a disk-backed syntax tree in `documents` and stamps `cachedDocuments` with a fresh LRU tick.
     *
     * @param pathIndex  Path index of the file in `paths`.
     * @param document   Non-null syntax tree to retain under `maxCachedDocuments` eviction.
     */
    void addCachedDocument (int pathIndex, std::unique_ptr<jam::Document> document) const;
    /**
     * @brief Removes the trees over `maxCachedDocuments`, the one with the oldest use first.
     *
     * It returns the trees and does not destroy them, so the caller selects the thread that pays for the destruction.
     * It also makes `failedDocuments` empty, so the next request reads a failed tree again.
     *
     * @return Removed trees. The list is empty inside a `DocumentScope`.
     */
    jam::Array<std::unique_ptr<jam::Document>> evictCachedDocuments() const;

    /** @brief Number of trees from the disk that stay in memory between two requests. */
    static constexpr int maxCachedDocuments { 64 };
    /** @brief Syntax trees in memory, by path index: each open buffer, and the files of the last queries. */
    mutable jam::HashMap<int, std::unique_ptr<jam::Document>> documents;
    /** @brief Trees from the disk, by path index, with the number of the last use. An open buffer is not in the map. */
    mutable jam::HashMap<int, int64_t> cachedDocuments;
    /**
     * @brief Path indices of the trees that the present request could not read.
     *
     * A query asks for the tree of one file again for each record in it. Without this set, a file that cannot be read costs
     * one read for each record. `evictCachedDocuments()` makes the set empty, so the next request reads the file again.
     */
    mutable jam::HashSet<int> failedDocuments;
    /** @brief Number of the last use of a tree. A larger number is a later use, so no list needs a new order after a use. */
    mutable int64_t numDocumentUses { 0 };
    /** @brief Number of open `DocumentScope` objects. */
    mutable int evictionLockDepth { 0 };

    JAM_DECLARE_NON_COPYABLE (Index)
};
