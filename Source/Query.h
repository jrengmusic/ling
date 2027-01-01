/**
 * @file Query.h
 * @brief The answers of ling: one function for each command.
 */
#pragma once
#include "Index.h"

/**
 * @class Query
 * @brief Answers a request from an index that exists already.
 *
 * `Processor` decides when the index is ready for a request, and `Query` gives the answer. This separation keeps each
 * lookup simple: it starts no job, and it waits for nothing.
 *
 * Each command takes the request row and the index, so `Processor` calls them through one table. Only `rename()` also
 * takes the worker pool, because it can need the trees of very many files. The request row carries everything:
 * the arguments, the folder of the client in `Id::directory` and the position encoding of the client. The function
 * writes the complete JSON-RPC message to `Id::result` of the same row.
 *
 * The JSON is built one time, from the documents in place. A project can have thousands of references to one name, so a
 * lookup writes each result at once. Only `workspaceSymbol()` collects its results first, because it sorts them.
 *
 * An empty answer is not an error. A position with no name gives an empty array or `null`, as LSP requires.
 *
 * Lines and columns count from 1 in a request, and from 0 in an answer. The columns are in the encoding of the client.
 *
 * @code{.cpp}
 * if (Query::isValidRequest (request))
 *     query.goToDefinition (request, index);
 * else
 *     Query::setError (request, lsp::ErrorCodes::InvalidParams);
 * @endcode
 *
 * @see Processor, Index
 */
class Query
{
public:
    /** @brief Creates a query. One object answers all requests of a processor. */
    Query() = default;

    /**
     * @brief Answers where a name comes from: each declaration of it, in all files.
     *
     * A header of the system is often not in the index as a file of its own. The hover entry still gives the place of the
     * definition, so the answer uses it when the index has no declaration.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void goToDefinition (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers where a name is used. The declarations are part of the answer.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void findReferences (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers where a name occurs in its own file, so that an editor can mark each place.
     *
     * An editor asks this for each move of the cursor. The answer therefore reads the occurrences of one file only.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void documentHighlight (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the edits that give a symbol a new name in all files.
     *
     * ling changes no file. The answer is a `WorkspaceEdit`, and the client applies it. The answer is `null` when the
     * position has no symbol.
     *
     * A constructor has the name of its class. At a constructor name, the class gets the new name, because a new name for the
     * constructor alone does not compile.
     *
     * The processor holds this request until the index is complete, because a use that is not in the index would keep the
     * old name. For the same reason the answer is an error, and no edit, when ling cannot read the tree of one of the files.
     * The error names the file.
     *
     * @param request  Request row with a file and a position. `Id::newName` gives the new name.
     * @param index    Index of the project.
     * @param pool     Workers that load the trees of all files with the name at the same time.
     */
    void rename (jam::Properties& request, const Index& index, jam::ThreadPool& pool) const;

    /**
     * @brief Answers where the type of a variable, a parameter or a function result is defined.
     *
     * A type can have many forward declarations and one definition. The answer is the definition, or the first
     * declaration when the index has no definition.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void typeDefinition (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the corrections that the compiler proposes in a range.
     *
     * @param request  Request row with a file, a start position and an end position.
     * @param index    Index of the project.
     */
    void codeAction (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers what a name is: its signature and the text of its definition.
     *
     * The signature comes from the compiler. The definition is read from its file, so the index does not hold a second
     * copy of the source. The answer is `null` when the name has no signature.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void hover (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the outline of a file: each declaration, and in it the declarations that it contains.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     */
    void documentSymbol (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the other file of a pair, such as the source file of a header.
     *
     * The answer is the URI of the file, or `null` when there is none.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     */
    void switchSourceHeader (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the text that an editor shows between the code, such as the type behind an `auto`.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     */
    void inlayHint (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the color class of each token in a file.
     *
     * A use of a name gets the class of its declaration, so a parameter has one color in the complete function. The
     * grammar alone cannot give that. LSP asks for each position as a difference from the token before it.
     *
     * The answer is `null` when ling does not hold the file.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     */
    void semanticTokens (jam::Properties& request, const Index& index) const;

    /**
     * @brief Gives the answer of `semanticTokens()` for a part of a file.
     *
     * An editor asks for the lines that it shows first, so that a large file has its colors at once.
     *
     * @param request  Request row with a file, a start position and an end position.
     * @param index    Index of the project.
     */
    void semanticTokensRange (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the steps of a selection that grows: the token, the element around it, and so on to the file.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void selectionRange (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the range of the function, class, loop or conditional around a position.
     *
     * This is an addition to LSP. A modal editor uses it for a command such as "delete the function". `Id::type` names
     * the object. `Id::scope` is `inner` for the body only, and each other value gives the complete object. The answer is
     * `null` when no such object is around the position.
     *
     * @param request  Request row with a file and a position, `Id::type` and `Id::scope`.
     * @param index    Index of the project.
     */
    void textObject (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the errors and the warnings of the compiler in a file.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     */
    void diagnostics (jam::Properties& request, const Index& index) const;

    /**
     * @brief Writes the errors and the warnings of a file as a notification.
     *
     * An editor does not ask for diagnostics. The server sends them when they change, so the message has a method and no
     * id.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     */
    void publishDiagnostics (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the declarations whose name is similar to a text, the best match first.
     *
     * Use it when only a name is known, and not a position. Each other command needs a position, so this is the first
     * step of most searches. The query `procBuf` finds `processBuffer`.
     *
     * @param request  Request row with the text to find.
     * @param index    Index of the project.
     */
    void workspaceSymbol (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the names that can complete a name before the cursor.
     *
     * The cursor is after the last typed character, so the lookup reads the character before it. The prefix is the part of
     * the name before the cursor. The text after the cursor does not limit the answer, because the user can go back into a
     * name to change its end.
     *
     * Only the names of the correct scope are in the answer: the members of the object before a dot, the names of the scope
     * before `::`, or the names of all scopes around the position.
     *
     * @param request  Request row with a file and the position of the cursor.
     * @param index    Index of the project.
     */
    void completion (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the classes that derive from a class, or with the members that have the same name in them.
     *
     * The answer includes the classes that derive indirectly. Each implementation is in the answer one time, also when more
     * than one declaration at the position leads to it.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void goToImplementation (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the function at a position, as the start of a call hierarchy.
     *
     * LSP splits a call hierarchy into steps. The client sends an item of this answer back in `incomingCalls()` and in
     * `outgoingCalls()`.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void prepareCallHierarchy (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the callers of a function, and with the place of each call in them.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void incomingCalls (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the functions that a function calls, and with the place of each call.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void outgoingCalls (jam::Properties& request, const Index& index) const;

    /**
     * @brief Answers with the declarations that a change of a symbol can break.
     *
     * Use it before a change. `findReferences()` gives each place of use. This answer gives the declarations that contain
     * those places, with `depth` 1, and then the declarations that use them, with `depth` 2. It stops after two steps,
     * because a longer list says only that everything depends on everything.
     *
     * The member `affected` holds at most 64 declarations. The member `total` counts all of them, so a caller sees that the
     * list is not complete.
     *
     * The member `tier` is `semantic` when the index is complete for this request, and `syntactic` when only the parse is
     * ready. Trust a short `syntactic` list less, because uses can be missing.
     *
     * @param request  Request row with a file and a position.
     * @param index    Index of the project.
     */
    void impact (jam::Properties& request, const Index& index) const;

    /**
     * @brief Returns the number of the file that a request names.
     *
     * @param request  Request row with a file.
     * @param index    Index of the project.
     * @return Index in `Index::paths`, or -1 when ling does not hold the file.
     */
    int getPathIndex (const jam::Properties& request, const Index& index) const;

    /**
     * @brief Returns the file that a request names.
     *
     * A user types a relative path in the folder of the client. The daemon runs in a different folder, so the request
     * carries the folder of the client.
     *
     * @param request  Request row with a file.
     * @return File in the folder `Id::directory`, or the file itself when the path is absolute.
     */
    static jam::File getFile (const jam::Properties& request);

    /**
     * @brief Writes the protocol version, which is the first member of each JSON-RPC message.
     *
     * @tparam Buffer  `jam::String` or `jam::MemoryBlock`.
     * @param json     Members of the message.
     */
    template <typename Buffer>
    static void appendJsonRpc (Buffer& json)
    {
        jam::JsonWriter::appendKey (json, lsp::Member::jsonrpc);
        jam::JsonWriter::appendString (json, lsp::Message::jsonrpc);
    }

    /**
     * @brief Writes the protocol version and the method, which start each request and each notification.
     *
     * @tparam Buffer  `jam::String` or `jam::MemoryBlock`.
     * @param json     Members of the message.
     * @param method   Method name from `lsp::Method`.
     */
    template <typename Buffer>
    static void appendJsonRpc (Buffer& json, std::string_view method)
    {
        appendJsonRpc (json);
        jam::JsonWriter::appendKey (json, lsp::Member::method);
        jam::JsonWriter::appendString (json, method);
    }

    /**
     * @brief Writes the protocol version and the id of a request, which start each answer.
     *
     * A request with no id gets the id `null`.
     *
     * @tparam Buffer  `jam::String` or `jam::MemoryBlock`.
     * @param json     Members of the message.
     * @param request  Request row that gets the answer.
     */
    template <typename Buffer>
    static void appendJsonRpc (Buffer& json, const jam::Properties& request)
    {
        appendJsonRpc (json);
        jam::JsonWriter::appendKey (json, lsp::Member::id);

        if (request.hasProperty (Id::id))
            jam::String::appendBytes (json, jam::PropertyConvert::toString (request.getProperty (Id::id)));
        else
            jam::JsonWriter::appendNull (json);
    }

    /**
     * @brief Answers a request with an error that has the name of its command as the message.
     *
     * @param request  Request row that gets the answer.
     * @param code     Number from `lsp::ErrorCodes`.
     */
    static void setError (jam::Properties& request, int code);

    /**
     * @brief Answers a request with an error.
     *
     * A client waits for an answer to each id. Send an error and not silence, or the client waits for ever. A request
     * with no id gets the id `null`.
     *
     * @param request      Request row that gets the answer.
     * @param code         Number from `lsp::ErrorCodes`.
     * @param messageText  Message for the user.
     */
    static void setError (jam::Properties& request, int code, std::string_view messageText);

    /**
     * @brief Answers a request with the error `ContentModified` for a file whose syntax tree cannot be read.
     *
     * Without a tree there is no name at a position. An empty answer would tell the user that the name has no use.
     *
     * @param request  Request row that gets the answer.
     * @param path     Full path of the file. It is a part of the message.
     */
    static void setDocumentError (jam::Properties& request, std::string_view path);

    /**
     * @brief Answers a request with a result.
     *
     * The callable writes the value directly into the message, so a large result is not built first and copied then.
     *
     * @code{.cpp}
     * Query::setResult (request, [] (jam::MemoryBlock& message)
     * {
     *     jam::JsonWriter::appendNull (message);
     * });
     * @endcode
     *
     * @tparam Function    Callable with the signature `void (jam::MemoryBlock&)`.
     * @param request      Request row that gets the answer.
     * @param appendValue  Writes the JSON value of the member `result`.
     */
    template <typename Function>
    static void setResult (jam::Properties& request, const Function& appendValue)
    {
        jam::MemoryBlock json;

        jam::JsonWriter::appendObject (json, [&request, &appendValue] (jam::MemoryBlock& message)
        {
            appendJsonRpc (message, request);

            jam::JsonWriter::appendKey (message, lsp::Member::result);
            appendValue (message);
        });

        request.setProperty (Id::result, std::make_shared<const jam::MemoryBlock> (std::move (json)));
    }

    /**
     * @brief Tells whether a request has a known command and the arguments of that command.
     *
     * Call it before a command of this class. The commands read their arguments with no further test.
     *
     * @param request  Request row.
     * @return `true` when the number of arguments is correct, and each line and each column is 1 or more.
     */
    static bool isValidRequest (const jam::Properties& request);

    /**
     * @brief Returns the command of a request in the form that the tables use as a key.
     *
     * @param request  Request row.
     * @return Command, or an empty identifier when the request has none.
     */
    static jam::Identifier getCommand (const jam::Properties& request);

    /**
     * @brief Returns the arguments that a command needs.
     *
     * @param operation  Command.
     * @return `Id::position`, `Id::range`, `Id::file` or `Id::query`. An empty identifier when the command is unknown.
     */
    static jam::Identifier getArgumentShape (const jam::Identifier& operation);

private:
    /** @brief The index of the file argument of a request. The line and the column follow it. */
    static constexpr int fileIndex { 0 };
    static constexpr int lineIndex { 1 };///< Index of the 1-based start line argument in position/range requests.
    static constexpr int columnIndex { 2 };///< Index of the 1-based start column argument in position/range requests.
    static constexpr int endLineIndex { 3 };///< Index of the 1-based end line argument in range requests.
    static constexpr int endColumnIndex { 4 };///< Index of the 1-based end column argument in range requests.

    /** @brief Whether the fuzzy patterns that the lookups parse normalize diacritics. */
    static constexpr bool shouldNormalize { true };

    /**
     * @brief Extracts the positional `Id::arguments` array from a validated request property row.
     *
     * @param request  Request property tree populated by `Processor` or the CLI/MCP router.
     * @return Positional string arguments stored under `Id::arguments`.
     */
    static jam::Strings getRequestArguments (const jam::Properties& request);

    /**
     * @brief Returns the negotiated LSP column encoding (`Id::positionEncoding`) attached to @p request.
     *
     * @param request  Request property tree carrying client encoding metadata.
     * @return Encoding identifier (such as UTF-8 or UTF-16) used to convert byte offsets into column coordinates.
     */
    static jam::String getPositionEncoding (const jam::Properties& request);

    /**
     * @brief Resolves the owning `SymbolDocument`, `HoverEntry`, and target file path for a hover-bearing symbol record.
     *
     * Looks up `index.symbolFiles[pathIndex]` to locate the translation unit's memory-mapped `SymbolDocument`,
     * indexes its per-file hover table via `hoverRecord.hover`, and slices the definition path directly from the
     * document's string pool without heap allocation.
     *
     * @param index        Index holding `symbolFiles` and memory-mapped `symbolDocuments`.
     * @param pathIndex    Indexed file slot owning @p hoverRecord.
     * @param hoverRecord  Symbol occurrence whose `hover` index is valid (`>= 0`).
     * @return Tuple of `(symbolDocument, hoverEntry, definitionFilePath)`.
     */
    static std::tuple<const SymbolDocument*, const SymbolDocument::HoverEntry*, std::string_view> getHoverDefinition (const Index& index, int pathIndex, const SymbolDocument::SymbolRecord& hoverRecord);

    /**
     * @brief Resolves the first indexed counterpart file for @p file using its language's counterpart extensions.
     *
     * Checks the same directory first, then falls back to stem matches across @p index.
     *
     * @param file   Source or header file whose counterpart is sought.
     * @param index  The index that holds the language map, paths, and stem rows.
     * @return Matching counterpart file, or an empty jam::File when none is indexed.
     */
    static jam::File getCounterpart (const jam::File& file, const Index& index);

    /**
     * @brief Calls @p function for each declaration occurrence of @p symbol in index.declarations.
     *
     * @tparam Function  Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param symbol     64-bit symbol identifier.
     * @param function   Callable invoked for each declaration occurrence.
     * @param index      The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToSymbolDeclarations (int64_t symbol, const Function& function, const Index& index) const
    {
        index.applyToOccurrences (getOccurrences (index.declarations, symbol), [&function] (int declarationIndex, const jam::Document& declarationDocument, const jam::Document::Element& declaration, int declarationTokenIndex, const SymbolDocument::SymbolRecord&)
        {
            function (declarationIndex, declarationDocument, declaration, declarationTokenIndex);
        });
    }

    /**
     * @brief Resolves symbol records at (@p element, @p tokenIndex) and visits each unique symbol's declarations once.
     *
     * Deduplicates resolved @c record.symbol identifiers before invoking applyToSymbolDeclarations().
     *
     * @tparam Function   Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param pathIndex   Path index of @p document in @p index.
     * @param document    Parsed document containing @p element.
     * @param element     Element whose declarations are visited.
     * @param tokenIndex  Index inside @p element's Id::nameTokens.
     * @param function    Callable invoked for each declaration occurrence.
     * @param index       The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToDeclarations (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Function& function, const Index& index) const
    {
        jam::HashSet<int64_t> seenSymbols;

        for (const auto& record : index.getNameRecords (pathIndex, document, element, tokenIndex))
            if (const auto [seenEntry, isAdded] { seenSymbols.insert (record.symbol) }; isAdded)
                applyToSymbolDeclarations (record.symbol, function, index);
    }

    /**
     * @brief Calls @p function for each candidate completion scope symbol visible at (@p element, @p tokenIndex).
     *
     * Inspects a preceding qualifier token, the receiver before a member access, or
     * enclosing declaration ancestors plus the global root SymbolDocument::noSymbol.
     *
     * @tparam Function   Callable taking (int64_t scopeSymbol).
     * @param pathIndex   Path index of @p document in @p index.
     * @param document    Parsed document containing @p element.
     * @param element     Element at the completion position.
     * @param tokenIndex  Index inside @p element's Id::nameTokens.
     * @param function    Callable invoked with each scope symbol identifier.
     * @param index       The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToScopeSymbols (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Function& function, const Index& index) const
    {
        const auto applyToScope { [&function, &index, pathIndex] (const SymbolDocument::SymbolRecord& record)
        {
            const auto symbol { record.symbol };

            if (index.completions.contains (symbol))
                function (symbol);
            else
                for (const auto typeSymbol : index.getSymbolDocument (pathIndex).getTypeSymbols (record))
                    function (typeSymbol);
        } };

        if (tokenIndex > 0)
        {
            index.applyToRecords (pathIndex, document, element, tokenIndex - 1, applyToScope);
        }
        else
        {
            if (index.hasRole (document, element, jam::LanguageRole::member))
            {
                const auto [objectElement, objectTokenIndex] { document.getPreviousNameToken (element.get<jam::Document::Tokens> (Id::nameTokens)->at (0).offset()) };

                if (objectElement != nullptr)
                    index.applyToRecords (pathIndex, document, *objectElement, objectTokenIndex, applyToScope);
            }
            else
            {
                function (SymbolDocument::noSymbol);

                for (const auto* ancestor { element.parent }; ancestor != nullptr and ancestor->parent != nullptr; ancestor = ancestor->parent)
                    if (index.hasRole (document, *ancestor, jam::LanguageRole::declaration))
                        for (int nameTokenIndex { 0 }; nameTokenIndex < ancestor->get<jam::Document::Tokens> (Id::nameTokens)->size(); ++nameTokenIndex)
                            index.applyToRecords (pathIndex, document, *ancestor, nameTokenIndex, [&function] (const SymbolDocument::SymbolRecord& record) { function (record.symbol); });
            }
        }
    }

    /**
     * @brief Calls @p function for all declaration and reference occurrences of @p symbol across the index.
     *
     * @tparam Function  Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param symbol     64-bit symbol identifier.
     * @param function   Callable invoked for each occurrence.
     * @param index      The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToSymbolOccurrences (int64_t symbol, const Function& function, const Index& index) const
    {
        applyToSymbolDeclarations (symbol, function, index);

        index.applyToOccurrences (getOccurrences (index.references, symbol), [&function] (int referenceIndex, const jam::Document& referenceDocument, const jam::Document::Element& reference, int referenceTokenIndex, const SymbolDocument::SymbolRecord&)
        {
            function (referenceIndex, referenceDocument, reference, referenceTokenIndex);
        });
    }

    /**
     * @brief Calls @p function for all declaration and reference occurrences of @p symbol within @p pathIndex.
     *
     * @tparam Function  Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param symbol     64-bit symbol identifier.
     * @param pathIndex  Path index restricting which file's occurrences are visited.
     * @param function   Callable invoked for each matching occurrence.
     * @param index      The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToSymbolOccurrences (int64_t symbol, int pathIndex, const Function& function, const Index& index) const
    {
        const auto applyToName { [&function] (int occurrenceIndex, const jam::Document& occurrenceDocument, const jam::Document::Element& occurrence, int occurrenceTokenIndex, const SymbolDocument::SymbolRecord&)
        {
            function (occurrenceIndex, occurrenceDocument, occurrence, occurrenceTokenIndex);
        } };

        index.applyToOccurrences (getOccurrences (index.declarations, symbol), pathIndex, applyToName);
        index.applyToOccurrences (getOccurrences (index.references, symbol), pathIndex, applyToName);
    }

    /**
     * @brief Resolves @p file to its SymbolDocument, FileEntry, and stored jam::Document and invokes @p function.
     *
     * @tparam Function  Callable taking (const SymbolDocument&, const SymbolDocument::FileEntry&, const jam::Document&).
     * @param file       Canonical file path to look up in @p index.
     * @param function   Callable invoked when both symbol file and parsed document exist.
     * @param index      The index that holds the documents and symbol bindings.
     */
    template <typename Function>
    static void applyToSymbolFile (const jam::File& file, const Function& function, const Index& index)
    {
        const auto pathIndex { index.paths.indexOf (file.getFullPathName()) };

        if (const auto entry { index.symbolFiles.find (pathIndex) }; entry != index.symbolFiles.end())
        {
            const auto& [filePathIndex, unitFile] { *entry };
            const auto& [unitPathIndex, symbolFile] { unitFile };

            if (const auto* document { index.getOrCreateDocument (pathIndex) }; document != nullptr)
                function (*index.symbolDocuments.at (unitPathIndex), *symbolFile, *document);
        }
    }

    /**
     * @brief Calls @p function for the element covering the 1-based position of @p request.
     *
     * @tparam Function      Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param request        The request row whose arguments give file, line, and column.
     * @param function       Callable invoked when a stored document and matching element exist.
     * @param index          The index that holds the documents and the symbol maps.
     * @param encoding       Negotiated LSP position encoding (UTF-8 or UTF-16).
     * @param columnOffset   Byte-column adjustment added before element lookup (completion passes -1).
     */
    template <typename Function>
    void applyToPosition (jam::Properties& request, const Function& function, const Index& index, std::string_view encoding, int columnOffset = 0) const
    {
        const auto argumentsValue { request.getProperty (Id::arguments) };
        const auto& arguments { std::get<jam::Strings> (argumentsValue) };
        const int line { arguments.at (lineIndex).getIntValue() };
        const int column { arguments.at (columnIndex).getIntValue() };
        const auto pathIndex { getPathIndex (request, index) };

        if (const auto* document { index.getOrCreateDocument (pathIndex) }; document != nullptr)
        {
            const auto byteColumn { Index::getByteColumn (*document, line, column, encoding) + columnOffset };

            if (byteColumn > 0)
            {
                if (const auto [element, tokenIndex] { Language::getElement (*document, line, byteColumn) }; element != nullptr)
                    function (pathIndex, *document, *element, tokenIndex);
            }
        }
    }

    /**
     * @brief Writes a document-scoped JSON-RPC result onto @p request, or JSON null when the document is absent.
     *
     * @tparam Function  Callable taking (jam::MemoryBlock& message, int pathIndex, const jam::Document&, std::string_view encoding).
     * @param request    The request row receiving Id::result.
     * @param index      The index that holds the documents and path table.
     * @param function   Callable writing the JSON result value when the document exists.
     */
    template <typename Function>
    void applyToDocument (jam::Properties& request, const Index& index, const Function& function) const
    {
        const auto encodingText { jam::PropertyConvert::toString (request.getProperty (Id::positionEncoding)) };
        const std::string_view encoding { encodingText };
        const auto pathIndex { getPathIndex (request, index) };

        setResult (request, [&index, pathIndex, encoding, &function] (jam::MemoryBlock& message)
        {
            if (const auto* document { index.getOrCreateDocument (pathIndex) }; document != nullptr)
                function (message, pathIndex, *document, encoding);
            else
                jam::JsonWriter::appendNull (message);
        });
    }

    /**
     * @brief Byte limit for the JSON array written by an MCP request.
     */
    static constexpr size_t maxResultBytes { 1024 * 1024 };

    /**
     * @brief Collects JSON array elements up to a byte limit and counts all entries.
     *
     * When the buffer reaches the limit, `add()` skips writing and adds only to the total count.
     */
    class Entries
    {
    public:
        /**
         * @brief Sentinel limit that writes every entry without truncation.
         */
        static constexpr size_t noLimit { std::numeric_limits<size_t>::max() };

        /**
         * @brief Creates an entry writer over an output buffer.
         *
         * @param newJson   JSON array buffer that receives comma-separated elements.
         * @param newLimit  Maximum buffer size in bytes before `add()` stops writing.
         */
        explicit Entries (jam::MemoryBlock& newJson, size_t newLimit = noLimit);

        /**
         * @brief Appends one element when the buffer is below its limit, and updates the total count.
         *
         * @tparam Function     Callable taking (jam::MemoryBlock& json).
         * @param appendValue   Callable that writes one JSON element into the buffer.
         * @param numEntries    Number of entries added to the total when the buffer is full.
         */
        template <typename Function>
        void add (const Function& appendValue, int numEntries = 1)
        {
            if (json.getSize() < limit)
            {
                jam::JsonWriter::appendSeparator (json);
                appendValue (json);
                ++total;
            }
            else
            {
                total += numEntries;
            }
        }

        /**
         * @brief Returns the total number of entries seen, including entries skipped past the limit.
         *
         * @return Total entry count.
         */
        int getTotal() const noexcept;

    private:
        jam::MemoryBlock& json;///< Destination JSON array buffer receiving serialized entries while below `limit`.
        const size_t limit;///< Maximum byte threshold on `json` before `add()` switches to count-only truncation.
        int total { 0 };///< Total logical entries observed across all `add()` calls, including truncated entries.

        JAM_DECLARE_NON_COPYABLE (Entries)
    };

    /**
     * @brief Answers a request with a JSON array.
     *
     * An LSP client gets the array alone, as LSP requires. A request from the MCP server (`Id::mcp`) gets an object with the
     * members `tier`, `result`, and `total` capped at `maxResultBytes`, because a list from the parse alone looks the same as
     * a complete one.
     *
     * @tparam Function  Callable taking (Entries& entries, std::string_view encoding).
     * @param request    The request row receiving Id::result.
     * @param function   Callable appending JSON array elements into entries.
     */
    template <typename Function>
    void applyToArrayResult (jam::Properties& request, const Function& function) const
    {
        const auto encodingText { jam::PropertyConvert::toString (request.getProperty (Id::positionEncoding)) };
        const std::string_view encoding { encodingText };
        const auto appendEntries { [encoding, &function] (jam::MemoryBlock& json, size_t limit)
        {
            Entries entries { json, limit };

            jam::JsonWriter::appendArray (json, [encoding, &function, &entries] (jam::MemoryBlock&)
            {
                function (entries, encoding);
            });

            return entries.getTotal();
        } };

        setResult (request, [&request, &appendEntries] (jam::MemoryBlock& message)
        {
            if (request.hasProperty (Id::mcp))
            {
                jam::JsonWriter::appendObject (message, [&request, &appendEntries] (jam::MemoryBlock& members)
                {
                    jam::JsonWriter::appendKey (members, Id::tier);
                    jam::JsonWriter::appendString (members, jam::PropertyConvert::toString (request.getProperty (Id::tier)));

                    jam::JsonWriter::appendKey (members, Id::result);
                    const auto total { appendEntries (members, maxResultBytes) };

                    jam::JsonWriter::appendKey (members, Id::total);
                    jam::String::appendDecimal (members, total);
                });
            }
            else
            {
                appendEntries (message, Entries::noLimit);
            }
        });
    }

    /**
     * @brief Calls @p function for each function declaration at the position of @p request.
     *
     * Filters declarations at the position to those carrying jam::LanguageRole::function.
     *
     * @tparam Function  Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param request    The request row whose arguments give the position.
     * @param function   Callable invoked for each function declaration.
     * @param index      The index that holds the documents and the symbol maps.
     * @param encoding   Negotiated LSP position encoding (UTF-8 or UTF-16).
     */
    template <typename Function>
    void applyToFunctions (jam::Properties& request, const Function& function, const Index& index, std::string_view encoding) const
    {
        applyToPosition (request, [this, &function, &index] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            applyToDeclarations (pathIndex, document, element, tokenIndex, [&function, &index] (int declarationIndex, const jam::Document& declarationDocument, const jam::Document::Element& declaration, int declarationTokenIndex)
            {
                if (index.hasRole (declarationDocument, declaration, jam::LanguageRole::function))
                    function (declarationIndex, declarationDocument, declaration, declarationTokenIndex);
            }, index);
        }, index, encoding);
    }

    /**
     * @brief Calls @p function for each derived-class or overridden-member implementation of @p declaration.
     *
     * A class declaration visits all derived classes; a member with a non-null,
     * non-root class parent visits matching-name declarations inside each derived class.
     *
     * @tparam Function    Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param pathIndex    Path index of the document containing @p declaration.
     * @param document     Parsed document containing @p declaration.
     * @param declaration  The declaration whose implementations are visited.
     * @param function     Callable invoked for each implementation declaration.
     * @param index        The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToImplementations (int pathIndex, const jam::Document& document, const jam::Document::Element& declaration, const Function& function, const Index& index) const
    {
        if (index.hasRole (document, declaration, jam::LanguageRole::classToken))
        {
            index.applyToRecords (pathIndex, document, declaration, Language::getLastTokenIndex (declaration), [this, &function, &index] (const SymbolDocument::SymbolRecord& record)
            {
                applyToDerived (record.symbol, function, index);
            });
        }
        else if (declaration.parent != nullptr and declaration.parent != document.getRoot() and index.hasRole (document, *declaration.parent, jam::LanguageRole::classToken))
        {
            const auto memberName { document.getView (declaration.get<jam::Document::Tokens> (Id::nameTokens)->last()) };

            index.applyToRecords (pathIndex, document, *declaration.parent, Language::getLastTokenIndex (*declaration.parent), [this, &function, &index, memberName] (const SymbolDocument::SymbolRecord& record)
            {
                applyToDerived (record.symbol, [this, &function, &index, memberName] (int derivedIndex, const jam::Document& derivedDocument, const jam::Document::Element& derived, int)
                {
                    for (const auto* child : derived)
                    {
                        if (index.hasRole (derivedDocument, *child, jam::LanguageRole::declaration)
                            and derivedDocument.getView (child->get<jam::Document::Tokens> (Id::nameTokens)->last()).compare (memberName) == 0)
                            applyToDeclarations (derivedIndex, derivedDocument, *child, Language::getLastTokenIndex (*child), function, index);
                    }
                }, index);
            });
        }
    }

    /**
     * @brief Traverses the inheritance hierarchy rooted at class @p symbol, invoking @p function for each derived class.
     *
     * @tparam Function  Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param symbol     Base class symbol identifier.
     * @param function   Callable invoked once per unique derived class.
     * @param index      The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToDerived (int64_t symbol, const Function& function, const Index& index) const
    {
        jam::HashSet<int64_t> knownSymbols;

        knownSymbols.insert (symbol);
        applyToDerivedFrom (symbol, function, knownSymbols, index);
    }

    /**
     * @brief Recursively visits classes referencing @p symbol with jam::LanguageRole::base, guarding cycles via @p knownSymbols.
     *
     * @tparam Function     Callable taking (int pathIndex, const jam::Document&, const jam::Document::Element&, int tokenIndex).
     * @param symbol        Current base class symbol identifier.
     * @param function      Callable invoked for each newly discovered derived class.
     * @param knownSymbols  Set of already visited class symbol identifiers.
     * @param index         The index that holds the documents and the symbol maps.
     */
    template <typename Function>
    void applyToDerivedFrom (int64_t symbol, const Function& function, jam::HashSet<int64_t>& knownSymbols, const Index& index) const
    {
        index.applyToOccurrences (getOccurrences (index.references, symbol), [this, &function, &index, &knownSymbols] (int referenceIndex, const jam::Document& referenceDocument, const jam::Document::Element& reference, int, const SymbolDocument::SymbolRecord& record)
        {
            if ((record.role & jam::LanguageRole::base) != 0)
            {
                index.applyToRecords (referenceIndex, referenceDocument, *reference.parent, Language::getLastTokenIndex (*reference.parent), [this, &function, &index, &knownSymbols, referenceIndex, &referenceDocument, &reference] (const SymbolDocument::SymbolRecord& derivedRecord)
                {
                    const auto derivedSymbol { derivedRecord.symbol };

                    if (auto [knownEntry, isAdded] { knownSymbols.insert (derivedSymbol) }; isAdded)
                    {
                        function (referenceIndex, referenceDocument, *reference.parent, Language::getLastTokenIndex (*reference.parent));
                        applyToDerivedFrom (derivedSymbol, function, knownSymbols, index);
                    }
                });
            }
        });
    }

    /**
     * @brief Calls a function for each declaration that uses one of the symbols. A declaration comes one time.
     *
     * A declaration can use two of the symbols. It then counts for the first one only. The uses in the index give this test,
     * so the query keeps no list of the declarations that it has seen.
     *
     * @tparam Function  Callable with the signature `void (int pathIndex, const SymbolDocument::DeclarationEntry&)`.
     * @param symbols    Records of the symbols.
     * @param function   Receives each declaration.
     * @param index      Index of the project.
     */
    template <typename Function>
    void applyToUsers (jam::Span<const SymbolDocument::SymbolRecord> symbols, const Function& function, const Index& index) const
    {
        for (size_t symbolIndex { 0 }; symbolIndex < symbols.size(); ++symbolIndex)
        {
            for (const auto& occurrence : getOccurrences (index.references, symbols.at (symbolIndex).symbol))
            {
                const auto userIndex { getOccurrencePath (occurrence) };

                if (const auto* user { index.getDeclaration (occurrence) }; user != nullptr and (symbolIndex == 0 or not isAffected (symbols.first (symbolIndex), index.getUses (occurrence))))
                    function (userIndex, *user);
            }
        }
    }

    /**
     * @brief Calls a function for each declaration that uses an affected declaration, and that no other call gives.
     *
     * A declaration that uses one of the first symbols is already in the first step. A declaration that uses two affected
     * declarations counts for the one with the smaller symbol number.
     *
     * @tparam Function  Callable with the signature `void (int pathIndex, const SymbolDocument::DeclarationEntry&)`.
     * @param symbols    Records of the symbols of the first step.
     * @param affected   Record of a declaration that uses one of `symbols`.
     * @param function   Receives each declaration.
     * @param index      Index of the project.
     */
    template <typename Function>
    void applyToNextUsers (jam::Span<const SymbolDocument::SymbolRecord> symbols, const SymbolDocument::SymbolRecord& affected, const Function& function, const Index& index) const
    {
        applyToUsers (jam::Span<const SymbolDocument::SymbolRecord> { &affected, 1 }, [symbols, &affected, &function, &index] (int userIndex, const SymbolDocument::DeclarationEntry& user)
        {
            const auto uses { index.getSymbolDocument (userIndex).getUses (user) };

            if (not isAffected (symbols, uses)
                and std::none_of (uses.begin(), std::lower_bound (uses.begin(), uses.end(), affected.symbol), [symbols, &index] (int64_t symbol)
                {
                    return getAffectedDeclaration (symbols, symbol, index) != nullptr;
                }))
                function (userIndex, user);
        }, index);
    }

    /**
     * @brief Calls a function for each declaration that a change of the symbols can break, the nearest first.
     *
     * It reads only the index and no syntax tree, so the function can count more declarations than it writes.
     *
     * @code{.cpp}
     * applyToAffected (symbols, [&total] (int pathIndex, const SymbolDocument::DeclarationEntry& declaration, int depth)
     * {
     *     ++total;
     * }, index);
     * @endcode
     *
     * @tparam Function  Callable with the signature `void (int pathIndex, const SymbolDocument::DeclarationEntry&, int depth)`.
     * @param symbols    Records of the symbols at the position of the request.
     * @param function   Receives each declaration. `depth` is 1 for a user of a symbol, and 2 for a user of that user.
     * @param index      Index of the project.
     */
    template <typename Function>
    void applyToAffected (jam::Span<const SymbolDocument::SymbolRecord> symbols, const Function& function, const Index& index) const
    {
        static constexpr int userDepth { 1 };
        static constexpr int nextUserDepth { 2 };

        applyToUsers (symbols, [&function] (int userIndex, const SymbolDocument::DeclarationEntry& user)
        {
            function (userIndex, user, userDepth);
        }, index);

        applyToUsers (symbols, [this, symbols, &function, &index] (int userIndex, const SymbolDocument::DeclarationEntry& user)
        {
            for (const auto& record : index.getRecords (userIndex, user.line, user.column, user.nameLength))
            {
                const bool isAsked { std::any_of (symbols.begin(), symbols.end(), [&record] (const SymbolDocument::SymbolRecord& symbol)
                {
                    return symbol.symbol == record.symbol;
                }) };

                if (not isAsked and (record.role & jam::LanguageRole::declaration) != 0 and getAffectedDeclaration (symbols, record.symbol, index) == &record)
                {
                    applyToNextUsers (symbols, record, [&function] (int nextUserIndex, const SymbolDocument::DeclarationEntry& nextUser)
                    {
                        function (nextUserIndex, nextUser, nextUserDepth);
                    }, index);
                }
            }
        }, index);
    }

    /**
     * @brief Tells whether one element token comes before another in deterministic result order.
     *
     * Orders by path string first, then by the byte offset of the specified name token.
     *
     * @param pathIndex        The path index of @p element.
     * @param element          The first element.
     * @param tokenIndex       Name-token index in @p element.
     * @param otherPathIndex   The path index of @p otherElement.
     * @param otherElement     The second element.
     * @param otherTokenIndex  Name-token index in @p otherElement.
     * @param index            The index that holds the documents and path table.
     * @return @c true when the first element comes before the second.
     */
    bool isBefore (int pathIndex, const jam::Document::Element& element, int tokenIndex, int otherPathIndex, const jam::Document::Element& otherElement, int otherTokenIndex, const Index& index) const;

    /** @brief The scored declarations of one lookup: the score, the index of the path, and the element. */
    using Matches = jam::Array<std::tuple<int, int, const jam::Document::Element*>>;

    /** @brief A single indexed symbol occurrence pairing a path index with its SymbolRecord. */
    using Occurrence = Index::Occurrence;

    /** @brief Ordered list of indexed symbol occurrences. */
    using Occurrences = Index::Occurrences;

    /**
     * @brief Returns the occurrence slice stored under @p symbol in @p map, or an empty slice when absent.
     *
     * @param map     Declarations or references occurrence map on Index.
     * @param symbol  64-bit symbol identifier.
     * @return Const reference to the matching Occurrences array or a shared empty array.
     */
    static const Occurrences& getOccurrences (const jam::HashMap<int64_t, Occurrences>& map, int64_t symbol);

    /**
     * @brief Extracts the path index from an Occurrence pair.
     *
     * @param occurrence  Occurrence pair (pathIndex, SymbolRecord*).
     * @return Path index in Index::paths.
     */
    static int getOccurrencePath (const Occurrence& occurrence);

    /**
     * @brief Finds an occurrence in a file whose syntax tree cannot be read.
     *
     * `rename()` calls it before the first edit, because an answer with a part of the edits would break the code.
     *
     * @param occurrences  Occurrences of one symbol.
     * @param index        Index of the project.
     * @return First such occurrence, or `nullptr` when each file has a tree.
     */
    static const Occurrence* getMissingOccurrence (const Occurrences& occurrences, const Index& index);

    /**
     * @brief Finds the first record with a hover entry. One name can have more than one record, and not each has an entry.
     *
     * @param records  Records of one name.
     * @return Record, or `nullptr` when none has an entry.
     */
    static const SymbolDocument::SymbolRecord* getHoverRecord (jam::Span<const SymbolDocument::SymbolRecord> records);

    /**
     * @brief Tells whether an earlier step of the same answer already covers a place.
     *
     * One name can have more than one symbol, and a command looks up the places of each one. A place that names two of them
     * would then be in the answer two times. A command passes the symbols that it completed, and leaves out the place when
     * the result is `true`. It thus needs no list of the places in the answer.
     *
     * @param pathIndex   Path of the file.
     * @param document    Tree of the file.
     * @param element     Element that holds the name.
     * @param tokenIndex  Index of the name token of the element.
     * @param symbols     Records of the symbols that the command completed. Empty for the first symbol.
     * @param index       Index of the project.
     * @return `true` when a record of the name has one of the symbols.
     */
    static bool hasSymbol (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, jam::Span<const SymbolDocument::SymbolRecord> symbols, const Index& index);

    /**
     * @brief Orders two occurrences by ascending path byte order, then by (line, column).
     *
     * @param index  The index providing path comparison and ordering.
     * @param left   Left occurrence pair.
     * @param right  Right occurrence pair.
     * @return @c true when @p left precedes @p right.
     */
    static bool isOccurrenceBefore (const Index& index, const Occurrence& left, const Occurrence& right);

    /**
     * @brief Writes the edit that gives one place the new name.
     *
     * The edit replaces the text of the record, and not the token of the tree. One token can hold more than the name of the
     * symbol, and the rest of it must stay.
     *
     * @pre The tree of the file is available. `rename()` tests this with `getMissingOccurrence()`.
     *
     * @param edits       Array that receives the edit.
     * @param index       Index of the project.
     * @param occurrence  Place of the symbol. A place with no name in the tree or with no name length gets no edit.
     * @param newName     New name.
     * @param encoding    Position encoding of the client.
     */
    static void appendOccurrenceEdit (jam::MemoryBlock& edits, const Index& index, const Occurrence& occurrence, std::string_view newName, std::string_view encoding);

    /**
     * @brief Finds the call at a place of a symbol, because a call hierarchy leaves out the uses that are no call.
     *
     * A call outside each declaration has no caller, so it does not count.
     *
     * @param index           Index of the project.
     * @param occurrence      Use of the function.
     * @param earlierSymbols  Records of the symbols whose calls are already in the answer. Refer to `hasSymbol()`.
     * @return Element of the call and index of its name token, or `{ nullptr, -1 }` when the place is no call for the answer.
     */
    static std::pair<const jam::Document::Element*, int> getCallReference (const Index& index, const Occurrence& occurrence, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols);

    /**
     * @brief Finds the element that makes a call, as the start of a run of calls with one caller.
     *
     * @param index           Index of the project.
     * @param occurrence      Use of the function.
     * @param earlierSymbols  Records of the symbols whose calls are already in the answer. Refer to `hasSymbol()`.
     * @return Element around the call, or `nullptr` when the place is no call for the answer.
     */
    static const jam::Document::Element* getCaller (const Index& index, const Occurrence& occurrence, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols);

    /**
     * @brief Tells whether a declaration uses one of the symbols.
     *
     * It does one binary search for each symbol, so the blast radius of a symbol needs no list of the declarations that it
     * already counted.
     *
     * @param symbols  Records of the symbols.
     * @param uses     Symbols that the declaration uses, from `Index::getUses()`. They are sorted.
     * @return `true` when it uses at least one.
     */
    static bool isAffected (jam::Span<const SymbolDocument::SymbolRecord> symbols, jam::Span<const int64_t> uses);

    /**
     * @brief Finds the first declaration of a symbol that uses one of the other symbols.
     *
     * A function has a declaration in a header and a definition in a source file, and both have one symbol. The first
     * affected one stands for the symbol, so `applyToAffected()` follows its users one time.
     *
     * @param symbols  Records of the symbols that can change.
     * @param symbol   Symbol number of the declaration.
     * @param index    Index of the project.
     * @return Record of the declaration, or `nullptr` when a change of `symbols` does not affect the symbol.
     */
    static const SymbolDocument::SymbolRecord* getAffectedDeclaration (jam::Span<const SymbolDocument::SymbolRecord> symbols, int64_t symbol, const Index& index);

    /**
     * @brief Writes one declaration of the answer of `impact()`.
     *
     * @param entries      Array that receives the entry.
     * @param path         Full path of the file.
     * @param document     Tree of the file.
     * @param declaration  Declaration in the tree.
     * @param depth        Number of steps from the symbol of the request.
     * @param index        Index of the project.
     * @param encoding     Position encoding of the client.
     */
    static void appendAffected (jam::MemoryBlock& entries, std::string_view path, const jam::Document& document, const jam::Document::Element& declaration, int depth, const Index& index, std::string_view encoding);

    /**
     * @brief Finds the end of a contiguous run of calls from one caller.
     *
     * @param index           Index of the project.
     * @param references      Uses of the function.
     * @param runStart        First call of the run in `references`.
     * @param caller          Result of `getCaller()` for that call.
     * @param earlierSymbols  Records of the same name whose calls are already in the answer. Refer to `hasSymbol()`.
     * @return Position in `references` after the run.
     */
    static int getRunEnd (const Index& index, const Occurrences& references, int runStart, const jam::Document::Element& caller, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols);

    /**
     * @brief Writes the callers of one symbol, one entry for each caller.
     *
     * The uses of a symbol are sorted by position, so the calls of one caller are next to each other. One pass finds each
     * run, and the function keeps no list of the callers.
     *
     * @param entries         Array that receives the callers.
     * @param symbol          Symbol of the function.
     * @param earlierSymbols  Records of the same name whose calls are already in the answer. Refer to `hasSymbol()`.
     * @param index           Index of the project.
     * @param encoding        Position encoding of the client.
     */
    static void appendIncomingRuns (Entries& entries, int64_t symbol, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols, const Index& index, std::string_view encoding);

    /**
     * @brief Writes one caller and the ranges of its calls.
     *
     * @param json            Buffer that receives the caller object.
     * @param index           Index of the project.
     * @param references      Uses of the function.
     * @param run             Range of the caller's calls in `references`.
     * @param caller          Result of `getCaller()` for that call.
     * @param earlierSymbols  Records of the same name whose calls are already in the answer. Refer to `hasSymbol()`.
     * @param encoding        Position encoding of the client.
     */
    static void appendIncomingRun (jam::MemoryBlock& json, const Index& index, const Occurrences& references, jam::Range<int> run, const jam::Document::Element& caller, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols, std::string_view encoding);

    /**
     * @brief Writes the range of each call in a run.
     *
     * @param ranges          Array that receives the ranges.
     * @param index           Index of the project.
     * @param references      Uses of the function.
     * @param run             Range of the caller's calls in `references`.
     * @param document        Tree of the file with the caller.
     * @param earlierSymbols  Records of the same name whose calls are already in the answer. Refer to `hasSymbol()`.
     * @param encoding        Position encoding of the client.
     */
    static void appendCallRanges (jam::MemoryBlock& ranges, const Index& index, const Occurrences& references, jam::Range<int> run, const jam::Document& document, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols, std::string_view encoding);

    /**
     * @brief Returns the first outline slot index after an entry and its descendants.
     *
     * @param outlines      Contiguous outline table for the file.
     * @param outlineIndex  Slot index of the subtree root entry.
     * @return Next outline slot index after the subtree.
     */
    static int getSubtreeEnd (jam::Span<const SymbolDocument::OutlineEntry> outlines, int outlineIndex);

    /**
     * @brief Appends sibling DocumentSymbol entries whose outline parent equals @p parentIndex.
     *
     * @param entries       Array receiving DocumentSymbol objects.
     * @param document      Parsed document matching @p outlines.
     * @param outlines      Contiguous outline table for the file.
     * @param parentIndex   Outline slot index of the enclosing parent, or SymbolDocument::noParent.
     * @param outlineIndex  First candidate slot index in @p outlines.
     * @param encoding      Negotiated LSP position encoding.
     */
    static void appendOutlines (Entries& entries, const jam::Document& document, jam::Span<const SymbolDocument::OutlineEntry> outlines, int parentIndex, int outlineIndex, std::string_view encoding);

    /**
     * @brief Appends the DocumentSymbol fields and recursive children array for @p outlineIndex.
     *
     * @param entries       Array receiving DocumentSymbol objects.
     * @param json          JSON object members buffer.
     * @param document      Parsed document matching @p outlines.
     * @param outlines      Contiguous outline table for the file.
     * @param outlineIndex  Slot index of the outline entry to emit.
     * @param encoding      Negotiated LSP position encoding.
     */
    static void appendOutline (Entries& entries, jam::MemoryBlock& json, const jam::Document& document, jam::Span<const SymbolDocument::OutlineEntry> outlines, int outlineIndex, std::string_view encoding);

    /**
     * @brief Reads the request range arguments and appends matching fix-it CodeAction objects for @p file.
     *
     * @param entries    Array receiving CodeAction objects.
     * @param file       Target source file.
     * @param index      The index holding symbol files and documents.
     * @param arguments  Request arguments holding 1-based start and end line/column coordinates.
     * @param encoding   Negotiated LSP position encoding.
     */
    static void appendFileCodeActions (Entries& entries, const jam::File& file, const Index& index, const jam::Strings& arguments, std::string_view encoding);

    /**
     * @brief Appends quick-fix CodeAction objects for fix-its overlapping the byte span [@p rangeStart, @p rangeEnd].
     *
     * @param entries         Array receiving CodeAction objects.
     * @param file            Source file owning the fix-its.
     * @param document        Parsed document matching @p symbolFile.
     * @param symbolDocument  SymbolDocument owning the fix-it entries and string pool.
     * @param symbolFile      FileEntry slice for @p file.
     * @param rangeStart      Start byte offset of the requested range.
     * @param rangeEnd        End byte offset of the requested range.
     * @param encoding        Negotiated LSP position encoding.
     */
    static void appendFixItActions (Entries& entries, const jam::File& file, const jam::Document& document, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& symbolFile, size_t rangeStart, size_t rangeEnd, std::string_view encoding);

    /**
     * @brief Appends one QuickFix CodeAction object replacing @p range in @p file with @p newText.
     *
     * @param json      JSON object buffer receiving the CodeAction.
     * @param file      Source file receiving the edit.
     * @param document  Parsed document used to convert byte offsets to LSP positions.
     * @param range     Byte token span replaced by the fix-it.
     * @param newText   Replacement text string.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendCodeAction (jam::MemoryBlock& json, const jam::File& file, const jam::Document& document, const jam::Document::Token& range, std::string_view newText, std::string_view encoding);

    /**
     * @brief Appends fuzzy-matched `CompletionItem` entries from `scopeSymbol` and its transitive base classes.
     *
     * Walks `Index::bases` breadth-first starting at `scopeSymbol`, suppressing inherited private members
     * (`SymbolDocument::privateCompletionFlag`) and deduplicating overridden member symbols across the hierarchy.
     *
     * @param entries      Array receiving `CompletionItem` objects.
     * @param scopeSymbol  Root scope symbol identifier keying `index.completions`.
     * @param pattern      Parsed fuzzy prefix pattern.
     * @param language     Language backend mapping completion item kinds.
     * @param index        Index holding `completions`, `bases`, and `SymbolDocument` instances.
     */
    void appendScopeCompletions (Entries& entries, int64_t scopeSymbol, const jam::Fuzzy::Pattern& pattern, const Language& language, const Index& index) const;

    /**
     * @brief Appends one LSP CompletionItem object for @p completion.
     *
     * @param json            JSON array buffer receiving the item.
     * @param symbolDocument  SymbolDocument owning @p completion's string pool slices.
     * @param completion      Completion record to serialize.
     * @param language        Language backend mapping @p completion.type to LSP CompletionItemKind.
     */
    static void appendCompletionItem (jam::MemoryBlock& json, const SymbolDocument& symbolDocument, const SymbolDocument::CompletionRecord& completion, const Language& language);

    /**
     * @brief Returns the declaration's token type for semantic highlighting of a reference, or @p element's own type.
     *
     * @param pathIndex   Path index of @p document.
     * @param document    Parsed document containing @p element.
     * @param element     Element being classified.
     * @param tokenIndex  Index inside @p element's Id::nameTokens.
     * @param index       The index holding symbol records and declarations.
     * @return Grammar token type integer.
     */
    int getRecordType (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index) const;

    /**
     * @brief Appends the LSP SemanticTokens `data` array covering byte offsets [@p startOffset, @p endOffset).
     *
     * @param json         JSON object buffer receiving the `data` key and integer array.
     * @param pathIndex    Path index of the target document.
     * @param document     Parsed document of that path.
     * @param index        The index holding documents and language backends.
     * @param encoding     Negotiated LSP position encoding.
     * @param startOffset  Start byte offset (inclusive).
     * @param endOffset    End byte offset (exclusive).
     */
    void appendSemanticTokens (jam::MemoryBlock& json, int pathIndex, const jam::Document& document, const Index& index, std::string_view encoding, size_t startOffset, size_t endOffset) const;

    /**
     * @brief Splits a multi-line token span [@p startOffset, @p endOffset) into single-line LSP semantic token tuples.
     *
     * @param json            JSON array buffer receiving 5-integer semantic token tuples.
     * @param document        Parsed document providing line numbers and character offsets.
     * @param previousOffset  Byte offset of the previously emitted semantic token segment.
     * @param startOffset     Start byte offset of the token slice.
     * @param endOffset       End byte offset of the token slice.
     * @param type            Semantic token type index in Legend::getTypes().
     * @param modifiers       Semantic token modifier bitmask in Legend::getModifiers().
     * @param encoding        Negotiated LSP position encoding.
     * @return Byte offset of the last emitted segment, becoming the next @p previousOffset.
     */
    static size_t appendTokenLines (jam::MemoryBlock& json, const jam::Document& document, size_t previousOffset, size_t startOffset, size_t endOffset, int type, int modifiers, std::string_view encoding);

    /**
     * @brief Appends one 5-integer delta-encoded LSP semantic token tuple (`deltaLine`, `deltaStart`, `length`, `type`, `modifiers`).
     *
     * @param json            JSON array buffer receiving the five integers.
     * @param document        Parsed document providing line and character mappings.
     * @param previousOffset  Byte offset of the previous semantic token segment.
     * @param startOffset     Start byte offset of this single-line segment.
     * @param endOffset       End byte offset of this single-line segment.
     * @param type            Semantic token type index in Legend::getTypes().
     * @param modifiers       Semantic token modifier bitmask in Legend::getModifiers().
     * @param encoding        Negotiated LSP position encoding.
     */
    static void appendSegment (jam::MemoryBlock& json, const jam::Document& document, size_t previousOffset, size_t startOffset, size_t endOffset, int type, int modifiers, std::string_view encoding);

    /**
     * @brief Converts a 1-based (@p line, @p column) position in @p encoding to a byte offset clamped at source size.
     *
     * @param document  Parsed document.
     * @param line      1-based line number.
     * @param column    1-based character column in @p encoding.
     * @param encoding  Negotiated LSP position encoding.
     * @return Byte offset within @p document's source.
     */
    static size_t getOffset (const jam::Document& document, int line, int column, std::string_view encoding);

    /**
     * @brief Converts a position in the arguments of a request to a byte offset.
     *
     * @param document       Tree of the file.
     * @param arguments      Arguments of the request.
     * @param positionIndex  Index of the line argument, such as `lineIndex` or `endLineIndex`. The column follows it.
     * @param encoding       Position encoding of the client.
     * @return Offset in the text. A line after the end gives the size of the text.
     */
    static size_t getOffset (const jam::Document& document, const jam::Strings& arguments, int positionIndex, std::string_view encoding);

    /**
     * @brief Computes the inner byte range of @p element's Id::body token, trimming whitespace or delimiter bytes.
     *
     * @param document    Parsed document owning @p element.
     * @param element     Element carrying Id::body.
     * @param delimiters  Number of surrounding delimiter bytes to expand outward, or 0 to trim whitespace.
     * @return Inner byte range, or empty when body length is zero.
     */
    static jam::Range<size_t> getInnerRange (const jam::Document& document, const jam::Document::Element& element, int delimiters);

    /**
     * @brief Returns the full source byte span [start, end) from @p element's Id::range token.
     *
     * @param element  Document element carrying Id::range.
     * @return Byte range of @p element.
     */
    static jam::Range<size_t> getElementSpan (const jam::Document::Element& element);

    /**
     * @brief Finds the direct child of @p element whose span contains byte @p offset.
     *
     * @param element  Parent element to search.
     * @param offset   Target byte offset.
     * @return Enclosing child element, or nullptr when none contains @p offset.
     */
    static const jam::Document::Element* getEnclosingChild (const jam::Document::Element& element, size_t offset);

    /**
     * @brief Descends from the root of @p document to the deepest element enclosing @p offset.
     *
     * @param document  Parsed document to search.
     * @param offset    Target byte offset.
     * @return Deepest enclosing element (or the root element).
     */
    static const jam::Document::Element* getInnermostElement (const jam::Document& document, size_t offset);

    /**
     * @brief Walks upward from @p element to the nearest ancestor having a strictly wider byte span.
     *
     * @param element  Starting element.
     * @return First ancestor with a different span, or nullptr at root.
     */
    static const jam::Document::Element* getOuterLevel (const jam::Document::Element& element);

    /**
     * @brief Finds the deepest non-root element enclosing @p offset that carries @p role in @p language.
     *
     * @param element   Subtree root to search.
     * @param offset    Target byte offset.
     * @param language  Language backend providing hasRole().
     * @param role      Bitmask of jam::LanguageRole flags to match.
     * @return Deepest matching element, or nullptr when none matches.
     */
    static const jam::Document::Element* getRoleElement (const jam::Document::Element& element, size_t offset, const Language& language, int role);

    /**
     * @brief Appends an LSP SelectionRange object for @p element and recursively links its outer parent chain.
     *
     * @param json      JSON object buffer receiving `range` and optional `parent`.
     * @param document  Parsed document owning @p element.
     * @param element   Current selection level element.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendSelectionChain (jam::MemoryBlock& json, const jam::Document& document, const jam::Document::Element& element, std::string_view encoding);

    /**
     * @brief Appends a SelectionRange entry at @p offset, starting at token level when narrower than the innermost element.
     *
     * @param json      JSON array buffer receiving the SelectionRange object.
     * @param document  Parsed document to inspect.
     * @param offset    Target byte offset.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendSelectionRanges (jam::MemoryBlock& json, const jam::Document& document, size_t offset, std::string_view encoding);

    /**
     * @brief Resolves the inner or outer byte range for text object @p typeName (`function`, `class`, `loop`, `conditional`) at @p offset.
     *
     * @param document   Parsed document to inspect.
     * @param language   Language backend providing element roles.
     * @param typeName   Text object kind name (`function`, `class`, `loop`, or `conditional`).
     * @param scopeName  Scope selector (`inner` for body range, any other value for full span).
     * @param offset     Target byte offset.
     * @return Resolved byte range, or empty when @p typeName is unknown or unmatched.
     */
    static jam::Range<size_t> getTextObjectRange (const jam::Document& document, const Language& language, std::string_view typeName, const jam::Identifier& scopeName, size_t offset);

    /**
     * @brief Serializes a JSON-RPC notification object for @p method onto @p request Id::result.
     *
     * @tparam Function      Callable taking (jam::MemoryBlock& message).
     * @param request        The request row receiving Id::result.
     * @param method         LSP notification method name.
     * @param appendParams   Callable writing the JSON value of the `params` member.
     */
    template <typename Function>
    void setNotification (jam::Properties& request, std::string_view method, const Function& appendParams) const
    {
        jam::MemoryBlock json;

        jam::JsonWriter::appendObject (json, [method, &appendParams] (jam::MemoryBlock& message)
        {
            appendJsonRpc (message, method);

            jam::JsonWriter::appendKey (message, lsp::Member::params);
            appendParams (message);
        });

        request.setProperty (Id::result, std::make_shared<const jam::MemoryBlock> (std::move (json)));
    }

    /**
     * @brief Appends an LSP Position object (`line`, `character`, 0-based) for byte @p offset.
     *
     * @param json      JSON object buffer receiving the Position.
     * @param document  Parsed document providing line and character conversions.
     * @param offset    Byte offset in @p document.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendPosition (jam::MemoryBlock& json, const jam::Document& document, size_t offset, std::string_view encoding);

    /**
     * @brief Appends an LSP Position object (`line`, `character`) from 0-based coordinates.
     *
     * @param json       JSON object buffer receiving the Position.
     * @param line       0-based line number.
     * @param character  0-based character offset in the negotiated encoding.
     */
    static void appendPosition (jam::MemoryBlock& json, int line, int character);

    /**
     * @brief Appends an LSP Range object (`start`, `end`) for byte span [@p startOffset, @p endOffset).
     *
     * @param json         JSON object buffer receiving the Range.
     * @param document     Parsed document providing position conversions.
     * @param startOffset  Start byte offset.
     * @param endOffset    End byte offset.
     * @param encoding     Negotiated LSP position encoding.
     */
    static void appendRange (jam::MemoryBlock& json, const jam::Document& document, size_t startOffset, size_t endOffset, std::string_view encoding);

    /**
     * @brief Appends a quoted `file://` URI string for @p file.
     *
     * @param json  JSON buffer receiving the URI string.
     * @param file  Local file whose URI is written.
     */
    static void appendUri (jam::MemoryBlock& json, const jam::File& file);

    /**
     * @brief Appends LSP Diagnostic objects from SymbolDocument for @p file into @p entries.
     *
     * @param entries   Array receiving Diagnostic objects.
     * @param file      Source file whose diagnostics are emitted.
     * @param index     The index holding symbol files and documents.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendDiagnostics (Entries& entries, const jam::File& file, const Index& index, std::string_view encoding);

    /**
     * @brief Appends an LSP Location object (`uri`, `range`) for @p token in @p path.
     *
     * @param json      JSON object buffer receiving the Location.
     * @param path      Canonical source file path.
     * @param document  Parsed document owning @p token.
     * @param token     Source token span.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendLocation (jam::MemoryBlock& json, std::string_view path, const jam::Document& document, const jam::Document::Token& token, std::string_view encoding);

    /**
     * @brief Appends an LSP Location for the @p tokenIndex name token of @p element.
     *
     * @param json        JSON object buffer receiving the Location.
     * @param path        Canonical source file path.
     * @param document    Parsed document owning @p element.
     * @param element     Element carrying Id::nameTokens.
     * @param tokenIndex  Index inside @p element's Id::nameTokens.
     * @param encoding    Negotiated LSP position encoding.
     */
    static void appendNameLocation (jam::MemoryBlock& json, std::string_view path, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, std::string_view encoding);

    /**
     * @brief Appends a fallback LSP Location from the symbol's HoverEntry definition span when no indexed declaration exists.
     *
     * The file of the definition can be outside the project and have no syntax tree. The function then reads its text, because
     * the compiler counts bytes and the client can count UTF-16 units.
     *
     * @param entries     JSON array buffer receiving the Location entry.
     * @param pathIndex   Path index of the queried file in @c index.paths.
     * @param document    Parsed document owning @p element.
     * @param element     Element carrying Id::nameTokens.
     * @param tokenIndex  Index inside @p element's Id::nameTokens.
     * @param index       Index holding symbol files and SymbolDocument hover entries.
     * @param encoding    Negotiated LSP position encoding.
     */
    void appendHoverDefinition (Entries& entries, int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index, std::string_view encoding) const;

    /**
     * @brief Appends an LSP CallHierarchyItem object (`name`, `type`, `uri`, `range`, `selectionRange`).
     *
     * @param json        JSON object buffer receiving the CallHierarchyItem.
     * @param path        Canonical source file path.
     * @param document    Parsed document owning @p element.
     * @param element     Element carrying Id::nameTokens.
     * @param tokenIndex  Index inside @p element's Id::nameTokens.
     * @param index       The index providing symbol type classification.
     * @param encoding    Negotiated LSP position encoding.
     */
    static void appendItem (jam::MemoryBlock& json, std::string_view path, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index, std::string_view encoding);
    /**
     * @brief Populates the JSON object members for a single symbol item.
     *
     * Looks up `element.get<jam::Document::Tokens>(Id::nameTokens)->at(tokenIndex)` and writes
     * five JSON object members into `members`: `name`, `type` (from `index.getSymbolType()`),
     * `uri`, `range`, and `selectionRange`. Called by `appendItem()`.
     *
     * @param members     JSON object member buffer receiving the item fields.
     * @param path        Canonical file path containing `element`.
     * @param document    Parsed `jam::Document` owning `element`.
     * @param element     Document element representing the symbol.
     * @param tokenIndex  Index inside `element`'s `Id::nameTokens`.
     * @param index       Index providing symbol type classification.
     * @param encoding    Negotiated LSP position encoding.
     */
    static void appendItemMembers (jam::MemoryBlock& members, std::string_view path, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index, std::string_view encoding);

    /**
     * @brief Appends an LSP DocumentHighlight object (`range`, `type`) for @p token.
     *
     * @param json      JSON object buffer receiving the DocumentHighlight.
     * @param document  Parsed document owning @p token.
     * @param token     Highlighted name token.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendHighlight (jam::MemoryBlock& json, const jam::Document& document, const jam::Document::Token& token, std::string_view encoding);

    /**
     * @brief Appends an LSP TextEdit object (`range`, `newText`) replacing @p token.
     *
     * @param json      JSON object buffer receiving the TextEdit.
     * @param document  Parsed document owning @p token.
     * @param token     Replaced name token.
     * @param newName   Replacement text.
     * @param encoding  Negotiated LSP position encoding.
     */
    static void appendTextEdit (jam::MemoryBlock& json, const jam::Document& document, const jam::Document::Token& token, std::string_view newName, std::string_view encoding);

    /**
     * @brief Appends an LSP WorkspaceEdit object wrapping per-file edit changes.
     *
     * @param json          JSON object buffer receiving the WorkspaceEdit.
     * @param index         The index holding paths and documents.
     * @param declarations  Path-ordered declaration occurrences to rename.
     * @param references    Path-ordered reference occurrences to rename.
     * @param newName       Replacement identifier text.
     * @param encoding      Negotiated LSP position encoding.
     */
    static void appendWorkspaceEdit (jam::MemoryBlock& json, const Index& index, const Occurrences& declarations, const Occurrences& references, std::string_view newName, std::string_view encoding);

    /**
     * @brief Merges sorted @p declarations and @p references by file URI into WorkspaceEdit `changes` entries.
     *
     * @param json          JSON object members buffer mapping each file URI to its TextEdit array.
     * @param index         The index holding paths and documents.
     * @param declarations  Path-ordered declaration occurrences to rename.
     * @param references    Path-ordered reference occurrences to rename.
     * @param newName       Replacement identifier text.
     * @param encoding      Negotiated LSP position encoding.
     */
    static void appendChanges (jam::MemoryBlock& json, const Index& index, const Occurrences& declarations, const Occurrences& references, std::string_view newName, std::string_view encoding);

    /**
     * @brief Appends fuzzy-matched completion candidates from one scope while enforcing base visibility and deduplication.
     *
     * Skips records flagged with `SymbolDocument::privateCompletionFlag` when `isBaseScope` is `true`, and records each
     * emitted non-zero member symbol in `visitedMembers` so derived declarations shadow overridden base members.
     *
     * @param entries         Destination `Entries` writer receiving `CompletionItem` objects.
     * @param scopeSymbol     Scope symbol identifier to inspect in `index.completions`.
     * @param isBaseScope     `true` when `scopeSymbol` was reached through `Index::bases` inheritance traversal.
     * @param visitedMembers  Set of member symbol identifiers already emitted in more-derived scopes.
     * @param pattern         Parsed fuzzy prefix pattern.
     * @param language        Language backend mapping completion item kinds.
     * @param index           Index holding `completions` and `SymbolDocument` string pools.
     */
    void appendScopeCompletionEntries (Entries& entries, int64_t scopeSymbol, bool isBaseScope, jam::HashSet<int64_t>& visitedMembers, const jam::Fuzzy::Pattern& pattern, const Language& language, const Index& index) const;
    /**
     * @brief Enqueues unvisited direct base classes of `scopeSymbol` from `index.bases` for breadth-first completion.
     *
     * @param scopeSymbol    Derived class symbol whose direct bases are looked up.
     * @param visitedScopes  Set of scope symbols already queued, preventing diamond or cyclic base revisits.
     * @param pendingScopes  Breadth-first work queue receiving `(baseSymbol, true)` entries.
     * @param index          Index holding the `bases` adjacency map.
     */
    static void appendBaseScopes (int64_t scopeSymbol, jam::HashSet<int64_t>& visitedScopes, jam::Array<std::pair<int64_t, bool>>& pendingScopes, const Index& index);
    /**
     * @brief Returns the declarations whose last name matches a fuzzy pattern, with their scores.
     *
     * Each declaration with a name is scored by the fuzzy finder, with the slab as
     * its working memory. The list is sorted by descending score, then by the
     * result order.
     *
     * @param pattern  The parsed query.
     * @param index    The index that holds the documents and the symbol maps.
     * @return Tuples of the score, the path index, and the element.
     */
    Matches getMatches (const jam::Fuzzy::Pattern& pattern, const Index& index) const;

    /**
     * @brief Scores the last name of an element against a pattern.
     *
     * The match uses the slab as its working memory.
     *
     * @param pattern   The parsed query.
     * @param document  The document that holds the element.
     * @param element   The element to score. It must hold a name.
     * @return The result of the match, with its isMatch() and score.
     */
    jam::Fuzzy::Result getMatch (const jam::Fuzzy::Pattern& pattern, const jam::Document& document, const jam::Document::Element& element) const;

    /**
     * @brief The working memory of the fuzzy finder.
     *
     * One match needs a large table. The query keeps the table, so a search over all names allocates it one time. It is
     * `mutable` because it holds no result, and it is safe because all requests run on the message thread.
     */
    mutable jam::Fuzzy::Slab slab;

    JAM_DECLARE_NON_COPYABLE (Query)
};
