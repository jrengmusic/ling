#include "Query.h"

jam::Strings Query::getRequestArguments (const jam::Properties& request)
{
    const auto argumentsValue { request.getProperty (Id::arguments) };
    return std::get<jam::Strings> (argumentsValue);
}

jam::String Query::getPositionEncoding (const jam::Properties& request)
{
    return jam::PropertyConvert::toString (request.getProperty (Id::positionEncoding));
}

std::tuple<const SymbolDocument*, const SymbolDocument::HoverEntry*, std::string_view> Query::getHoverDefinition (const Index& index, int pathIndex, const SymbolDocument::SymbolRecord& hoverRecord)
{
    const auto& [unitPathIndex, file] { index.symbolFiles.at (pathIndex) };
    jam::Utilities::ignoreUnused (file);
    const auto& symbolDocument { *index.symbolDocuments.at (unitPathIndex) };
    const auto& hoverEntry { symbolDocument.getHovers().at (static_cast<uint32_t> (hoverRecord.hover)) };
    return { &symbolDocument, &hoverEntry, symbolDocument.getString (hoverEntry.pathOffset, hoverEntry.pathLength) };
}

Query::Entries::Entries (jam::MemoryBlock& newJson, size_t newLimit)
    : json { newJson }
    , limit { newLimit }
{
}

int Query::Entries::getTotal() const noexcept
{
    return total;
}

void Query::setError (jam::Properties& request, int code, std::string_view messageText)
{
    jam::MemoryBlock json;

    jam::JsonWriter::appendObject (json, [&request, code, messageText] (jam::MemoryBlock& message)
    {
        appendJsonRpc (message, request);

        jam::JsonWriter::appendKey (message, lsp::Member::error);
        jam::JsonWriter::appendObject (message, [code, messageText] (jam::MemoryBlock& members)
        {
            jam::JsonWriter::appendKey (members, lsp::Member::code);
            jam::String::appendDecimal (members, code);

            jam::JsonWriter::appendKey (members, lsp::Member::message);
            jam::JsonWriter::appendString (members, messageText, jam::JsonWriter::Encoding::utf8);
        });
    });

    request.setProperty (Id::result, std::make_shared<const jam::MemoryBlock> (std::move (json)));
}

void Query::setError (jam::Properties& request, int code)
{
    const auto command { jam::PropertyConvert::toString (request.getProperty (Id::command)) };

    setError (request, code, command);
}

void Query::setDocumentError (jam::Properties& request, std::string_view path)
{
    setError (request, lsp::ErrorCodes::ContentModified, jam::String { path } + Id::diagnosticSeparator + jam::String { text::Diagnostics::failDocumentLoad });
}

jam::Identifier Query::getCommand (const jam::Properties& request)
{
    const auto word { jam::PropertyConvert::toString (request.getProperty (Id::command)) };

    return word.isNotEmpty() ? jam::Identifier { word } : jam::Identifier {};
}

jam::Identifier Query::getArgumentShape (const jam::Identifier& operation)
{
    const auto& parameters { *map::Parameters::getInstance() };

    if (const auto entry { parameters.find (operation) }; entry != parameters.end())
    {
        const auto& [operationKey, shape] { *entry };

        return shape;
    }

    return {};
}

bool Query::isValidRequest (const jam::Properties& request)
{
    static constexpr int positionArgumentCount { 3 };
    static constexpr int rangeArgumentCount { 5 };
    static constexpr int fileArgumentCount { 1 };

    const auto arguments { getRequestArguments (request) };
    const auto shape { getArgumentShape (getCommand (request)) };

    if (shape == Id::position)
        return arguments.size() == positionArgumentCount and arguments.at (lineIndex).getIntValue() > 0 and arguments.at (columnIndex).getIntValue() > 0;

    if (shape == Id::range)
        return arguments.size() == rangeArgumentCount and arguments.at (lineIndex).getIntValue() > 0 and arguments.at (columnIndex).getIntValue() > 0
               and arguments.at (endLineIndex).getIntValue() > 0 and arguments.at (endColumnIndex).getIntValue() > 0;

    return not shape.isNull() and arguments.size() == fileArgumentCount;
}

jam::File Query::getCounterpart (const jam::File& file, const Index& index)
{
    const auto fileRows { index.model.getTree (Id::files) };
    jam::Properties fileRow;

    if (const auto entry { index.model.pathRows.find (file.getFullPathName()) }; entry != index.model.pathRows.end())
    {
        const auto& [rowPath, rowIndex] { *entry };

        fileRow = fileRows.getChild (rowIndex);
    }

    if (fileRow.isValid())
    {
        if (const auto entry { index.languages.find (jam::PropertyConvert::toInt (fileRow.getProperty (Id::family))) }; entry != index.languages.end())
        {
            const auto& [languageFamily, language] { *entry };
            const auto fileExtension { file.getFileExtension() };
            const auto extensionView { fileExtension.isEmpty() ? std::string_view {} : std::string_view { fileExtension }.substr (1) };
            const auto extensions { language->getCounterparts (extensionView) };

            for (const auto extension : extensions)
            {
                const auto sameFolderCandidate { file.withFileExtension (extension) };

                if (index.model.pathRows.contains (sameFolderCandidate.getFullPathName()))
                    return sameFolderCandidate;
            }

            if (const auto stemEntry { index.stemRows.find (file.getFileNameWithoutExtension()) }; stemEntry != index.stemRows.end())
            {
                const auto& [stem, stemRowIndices] { *stemEntry };

                for (const auto rowIndex : stemRowIndices)
                {
                    const jam::File candidate { jam::PropertyConvert::toString (fileRows.getChild (rowIndex).getProperty (Id::path)) };

                    if (std::any_of (extensions.begin(), extensions.end(), [&candidate] (std::string_view extension) { return candidate.hasFileExtension (extension); }))
                        return candidate;
                }
            }
        }
    }

    return {};
}

jam::File Query::getFile (const jam::Properties& request)
{
    const auto arguments { getRequestArguments (request) };

    return jam::File { jam::PropertyConvert::toString (request.getProperty (Id::directory)) }.getChildFile (arguments.at (fileIndex));
}

int Query::getPathIndex (const jam::Properties& request, const Index& index) const
{
    return index.paths.indexOf (getFile (request).getFullPathName());
}

bool Query::isBefore (int pathIndex, const jam::Document::Element& element, int tokenIndex, int otherPathIndex, const jam::Document::Element& otherElement, int otherTokenIndex, const Index& index) const
{
    const auto order { index.paths.getView (pathIndex).compare (index.paths.getView (otherPathIndex)) };

    if (order == 0)
        return element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex).offset() < otherElement.get<jam::Document::Tokens> (Id::nameTokens)->at (otherTokenIndex).offset();

    return order < 0;
}

void Query::appendPosition (jam::MemoryBlock& json, int line, int character)
{
    jam::JsonWriter::appendObject (json, [line, character] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::line);
        jam::String::appendDecimal (members, line);

        jam::JsonWriter::appendKey (members, lsp::Member::character);
        jam::String::appendDecimal (members, character);
    });
}

void Query::appendPosition (jam::MemoryBlock& json, const jam::Document& document, size_t offset, std::string_view encoding)
{
    appendPosition (json, static_cast<int> (document.getLineNumber (offset)) - 1, Index::getCharacter (document, offset, encoding));
}

void Query::appendRange (jam::MemoryBlock& json, const jam::Document& document, size_t startOffset, size_t endOffset, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [&document, startOffset, endOffset, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::start);
        appendPosition (members, document, startOffset, encoding);

        jam::JsonWriter::appendKey (members, lsp::Member::end);
        appendPosition (members, document, endOffset, encoding);
    });
}

void Query::appendUri (jam::MemoryBlock& json, const jam::File& file)
{
    jam::JsonWriter::appendString (json, jam::URL { file }.toString (false));
}

void Query::appendLocation (jam::MemoryBlock& json, std::string_view path, const jam::Document& document, const jam::Document::Token& token, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [path, &document, &token, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::uri);
        appendUri (members, jam::File { path });

        jam::JsonWriter::appendKey (members, lsp::Member::range);
        appendRange (members, document, token.span.getStart(), token.span.getEnd(), encoding);
    });
}

void Query::appendNameLocation (jam::MemoryBlock& json, std::string_view path, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, std::string_view encoding)
{
    appendLocation (json, path, document, element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex), encoding);
}

void Query::appendItemMembers (jam::MemoryBlock& members, std::string_view path, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index, std::string_view encoding)
{
    const auto& token { element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex) };

    jam::JsonWriter::appendKey (members, lsp::Member::name);
    jam::JsonWriter::appendString (members, document.getView (token));

    jam::JsonWriter::appendKey (members, lsp::Member::type);
    jam::String::appendDecimal (members, index.getSymbolType (document, element));

    jam::JsonWriter::appendKey (members, lsp::Member::uri);
    appendUri (members, jam::File { path });

    jam::JsonWriter::appendKey (members, lsp::Member::range);
    appendRange (members, document, token.span.getStart(), token.span.getEnd(), encoding);

    jam::JsonWriter::appendKey (members, lsp::Member::selectionRange);
    appendRange (members, document, token.span.getStart(), token.span.getEnd(), encoding);
}

void Query::appendItem (jam::MemoryBlock& json, std::string_view path, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [path, &document, &element, tokenIndex, &index, encoding] (jam::MemoryBlock& members)
    {
        appendItemMembers (members, path, document, element, tokenIndex, index, encoding);
    });
}

void Query::appendHighlight (jam::MemoryBlock& json, const jam::Document& document, const jam::Document::Token& token, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [&document, &token, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::range);
        appendRange (members, document, token.span.getStart(), token.span.getEnd(), encoding);

        jam::JsonWriter::appendKey (members, lsp::Member::type);
        jam::String::appendDecimal (members, lsp::DocumentHighlightType::Text);
    });
}

void Query::appendTextEdit (jam::MemoryBlock& json, const jam::Document& document, const jam::Document::Token& token, std::string_view newName, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [&document, &token, newName, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::range);
        appendRange (members, document, token.span.getStart(), token.span.getEnd(), encoding);

        jam::JsonWriter::appendKey (members, lsp::Member::newText);
        jam::JsonWriter::appendString (members, newName);
    });
}

const Query::Occurrences& Query::getOccurrences (const jam::HashMap<int64_t, Occurrences>& map, int64_t symbol)
{
    static const Occurrences none;

    if (const auto entry { map.find (symbol) }; entry != map.end())
    {
        const auto& [entrySymbol, occurrences] { *entry };

        return occurrences;
    }

    return none;
}

int Query::getOccurrencePath (const Occurrence& occurrence)
{
    const auto& [occurrencePathIndex, occurrenceRecord] { occurrence };

    return occurrencePathIndex;
}

const Query::Occurrence* Query::getMissingOccurrence (const Occurrences& occurrences, const Index& index)
{
    const auto missing { std::find_if (occurrences.begin(), occurrences.end(), [&index] (const Occurrence& occurrence)
    {
        return index.getOrCreateDocument (getOccurrencePath (occurrence)) == nullptr;
    }) };

    return missing != occurrences.end() ? &*missing : nullptr;
}

bool Query::isOccurrenceBefore (const Index& index, const Occurrence& left, const Occurrence& right)
{
    const auto& [leftPathIndex, leftRecord] { left };
    const auto& [rightPathIndex, rightRecord] { right };

    return index.isOccurrenceBefore (leftPathIndex, *leftRecord, rightPathIndex, *rightRecord);
}

void Query::appendOccurrenceEdit (jam::MemoryBlock& edits, const Index& index, const Occurrence& occurrence, std::string_view newName, std::string_view encoding)
{
    const auto& [occurrencePathIndex, occurrenceRecord] { occurrence };

    const auto& document { *index.getOrCreateDocument (occurrencePathIndex) };
    const auto [element, tokenIndex] { Language::getElement (document, occurrenceRecord->line, occurrenceRecord->column) };

    if (element != nullptr and occurrenceRecord->nameLength > 0)
    {
        const auto start { document.getByteOffset (static_cast<uint32_t> (occurrenceRecord->line), static_cast<uint32_t> (occurrenceRecord->column)) };

        jam::JsonWriter::appendSeparator (edits);
        appendTextEdit (edits, document, jam::Document::Token { start, start + static_cast<size_t> (occurrenceRecord->nameLength) }, newName, encoding);
    }
}

void Query::appendWorkspaceEdit (jam::MemoryBlock& json, const Index& index, const Occurrences& declarations, const Occurrences& references, std::string_view newName, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [&index, &declarations, &references, newName, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::changes);
        jam::JsonWriter::appendObject (members, [&index, &declarations, &references, newName, encoding] (jam::MemoryBlock& changes)
        {
            appendChanges (changes, index, declarations, references, newName, encoding);
        });
    });
}

void Query::appendChanges (jam::MemoryBlock& json, const Index& index, const Occurrences& declarations, const Occurrences& references, std::string_view newName, std::string_view encoding)
{
    int declarationPosition { 0 };
    int referencePosition { 0 };

    while (declarationPosition < declarations.size() or referencePosition < references.size())
    {
        const auto takesDeclaration { declarationPosition < declarations.size() and (referencePosition == references.size() or isOccurrenceBefore (index, declarations.at (declarationPosition), references.at (referencePosition))) };
        const auto runPathIndex { getOccurrencePath (takesDeclaration ? declarations.at (declarationPosition) : references.at (referencePosition)) };

        jam::JsonWriter::appendSeparator (json);
        appendUri (json, jam::File { index.paths.getView (runPathIndex) });
        jam::Codec::Utf8::appendEncoded (json, Chars::colon);

        jam::JsonWriter::appendArray (json, [&index, &declarations, &references, &declarationPosition, &referencePosition, runPathIndex, newName, encoding] (jam::MemoryBlock& edits)
        {
            const auto isOnRun { [runPathIndex] (const Occurrences& occurrences, int position)
            {
                return position < occurrences.size() and getOccurrencePath (occurrences.at (position)) == runPathIndex;
            } };

            while (isOnRun (declarations, declarationPosition) or isOnRun (references, referencePosition))
            {
                if (isOnRun (declarations, declarationPosition) and (not isOnRun (references, referencePosition) or isOccurrenceBefore (index, declarations.at (declarationPosition), references.at (referencePosition))))
                {
                    appendOccurrenceEdit (edits, index, declarations.at (declarationPosition), newName, encoding);
                    ++declarationPosition;
                }
                else
                {
                    appendOccurrenceEdit (edits, index, references.at (referencePosition), newName, encoding);
                    ++referencePosition;
                }
            }
        });
    }
}

void Query::goToDefinition (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToPosition (request, [this, &index, &entries, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            applyToDeclarations (pathIndex, document, element, tokenIndex, [&index, &entries, encoding] (int declarationIndex, const jam::Document& declarationDocument, const jam::Document::Element& declaration, int declarationTokenIndex)
            {
                entries.add ([&index, &declarationDocument, &declaration, declarationIndex, declarationTokenIndex, encoding] (jam::MemoryBlock& json)
                {
                    appendNameLocation (json, index.paths.getView (declarationIndex), declarationDocument, declaration, declarationTokenIndex, encoding);
                });
            }, index);

            if (entries.getTotal() == 0)
                appendHoverDefinition (entries, pathIndex, document, element, tokenIndex, index, encoding);
        }, index, encoding);
    });
}

void Query::appendHoverDefinition (Entries& entries, int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index, std::string_view encoding) const
{
    const auto* hoverRecord { getHoverRecord (index.getNameRecords (pathIndex, document, element, tokenIndex)) };

    if (hoverRecord != nullptr)
    {
        const auto [symbols, entry, definitionPath] { getHoverDefinition (index, pathIndex, *hoverRecord) };
        jam::Utilities::ignoreUnused (symbols);
        const auto& hoverEntry { *entry };

        if (not definitionPath.empty())
        {
            const std::string_view definitionFilePath { definitionPath };

            entries.add ([&hoverEntry, &index, definitionFilePath, encoding] (jam::MemoryBlock& json)
            {
                jam::JsonWriter::appendObject (json, [&hoverEntry, &index, definitionFilePath, encoding] (jam::MemoryBlock& members)
                {
                    const jam::File definitionFile { definitionFilePath };
                    jam::JsonWriter::appendKey (members, lsp::Member::uri);
                    appendUri (members, definitionFile);
                    jam::JsonWriter::appendKey (members, lsp::Member::range);

                    if (const auto* definitionDocument { index.getOrCreateDocument (index.paths.indexOf (definitionFile.getFullPathName())) }; definitionDocument != nullptr)
                    {
                        appendRange (members, *definitionDocument, definitionDocument->getByteOffset (static_cast<uint32_t> (hoverEntry.line), static_cast<uint32_t> (hoverEntry.column)), definitionDocument->getByteOffset (static_cast<uint32_t> (hoverEntry.endLine), static_cast<uint32_t> (hoverEntry.endColumn)), encoding);
                    }
                    else
                    {
                        const auto source { definitionFile.loadFileAsString() };
                        jam::JsonWriter::appendObject (members, [&hoverEntry, &source, encoding] (jam::MemoryBlock& range)
                        {
                            jam::JsonWriter::appendKey (range, lsp::Member::start);
                            appendPosition (range, hoverEntry.line - 1, Index::getCharacter (source, hoverEntry.line, hoverEntry.column, encoding));
                            jam::JsonWriter::appendKey (range, lsp::Member::end);
                            appendPosition (range, hoverEntry.endLine - 1, Index::getCharacter (source, hoverEntry.endLine, hoverEntry.endColumn, encoding));
                        });
                    }
                });
            });
        }
    }
}

const SymbolDocument::SymbolRecord* Query::getHoverRecord (jam::Span<const SymbolDocument::SymbolRecord> records)
{
    const auto* record { std::find_if (records.begin(), records.end(), [] (const SymbolDocument::SymbolRecord& candidate)
    {
        return candidate.hover != jam::LanguageCallbacks::noHover;
    }) };

    return record != records.end() ? record : nullptr;
}

bool Query::hasSymbol (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, jam::Span<const SymbolDocument::SymbolRecord> symbols, const Index& index)
{
    if (symbols.empty()) return false;

    const auto records { index.getNameRecords (pathIndex, document, element, tokenIndex) };

    return std::any_of (records.begin(), records.end(), [symbols] (const SymbolDocument::SymbolRecord& record)
    {
        return std::any_of (symbols.begin(), symbols.end(), [&record] (const SymbolDocument::SymbolRecord& symbol)
        {
            return symbol.symbol == record.symbol;
        });
    });
}

void Query::findReferences (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToPosition (request, [this, &index, &entries, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            const auto records { index.getNameRecords (pathIndex, document, element, tokenIndex) };

            for (size_t recordIndex { 0 }; recordIndex < records.size(); ++recordIndex)
                applyToSymbolOccurrences (records.at (recordIndex).symbol, [&index, &entries, encoding, earlierSymbols = records.first (recordIndex)] (int occurrenceIndex, const jam::Document& occurrenceDocument, const jam::Document::Element& occurrence, int occurrenceTokenIndex)
                {
                    if (not hasSymbol (occurrenceIndex, occurrenceDocument, occurrence, occurrenceTokenIndex, earlierSymbols, index))
                    {
                        entries.add ([&index, &occurrenceDocument, &occurrence, occurrenceIndex, occurrenceTokenIndex, encoding] (jam::MemoryBlock& json)
                        {
                            appendNameLocation (json, index.paths.getView (occurrenceIndex), occurrenceDocument, occurrence, occurrenceTokenIndex, encoding);
                        });
                    }
                }, index);
        }, index, encoding);
    });
}

void Query::documentHighlight (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToPosition (request, [this, &index, &entries, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            const auto records { index.getNameRecords (pathIndex, document, element, tokenIndex) };

            for (size_t recordIndex { 0 }; recordIndex < records.size(); ++recordIndex)
                applyToSymbolOccurrences (records.at (recordIndex).symbol, pathIndex, [&index, &entries, encoding, earlierSymbols = records.first (recordIndex)] (int occurrenceIndex, const jam::Document& occurrenceDocument, const jam::Document::Element& occurrence, int occurrenceTokenIndex)
                {
                    if (not hasSymbol (occurrenceIndex, occurrenceDocument, occurrence, occurrenceTokenIndex, earlierSymbols, index))
                    {
                        entries.add ([&occurrenceDocument, &occurrence, occurrenceTokenIndex, encoding] (jam::MemoryBlock& json)
                        {
                            appendHighlight (json, occurrenceDocument, occurrence.get<jam::Document::Tokens> (Id::nameTokens)->at (occurrenceTokenIndex), encoding);
                        });
                    }
                }, index);
        }, index, encoding);
    });
}

void Query::rename (jam::Properties& request, const Index& index, jam::ThreadPool& pool) const
{
    const auto encodingText { getPositionEncoding (request) };
    const std::string_view encoding { encodingText };
    const auto newName { jam::PropertyConvert::toString (request.getProperty (Id::newName)) };
    int64_t symbol { SymbolDocument::noSymbol };

    applyToPosition (request, [&index, &symbol] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
    {
        const auto records { index.getNameRecords (pathIndex, document, element, tokenIndex) };
        const auto* classRecord { std::find_if (records.begin(), records.end(), [&index] (const SymbolDocument::SymbolRecord& record)
        {
            const auto& symbolDeclarations { getOccurrences (index.declarations, record.symbol) };

            if (symbolDeclarations.isEmpty()) return false;

            const auto [declaration, declarationTokenIndex] { index.getElement (symbolDeclarations.first()) };

            return declaration != nullptr and index.hasRole (*index.getOrCreateDocument (getOccurrencePath (symbolDeclarations.first())), *declaration, jam::LanguageRole::classToken);
        }) };

        if (classRecord != records.end())
            symbol = classRecord->symbol;
        else if (not records.empty())
            symbol = records.front().symbol;
    }, index, encoding);

    index.addCachedDocuments (pool, symbol);

    const auto& declarations { getOccurrences (index.declarations, symbol) };
    const auto& references { getOccurrences (index.references, symbol) };
    const auto* missingDeclaration { getMissingOccurrence (declarations, index) };
    const auto* missing { missingDeclaration != nullptr ? missingDeclaration : getMissingOccurrence (references, index) };

    if (missing != nullptr)
    {
        setDocumentError (request, index.paths.getView (getOccurrencePath (*missing)));
    }
    else
    {
        setResult (request, [&index, &newName, encoding, &declarations, &references] (jam::MemoryBlock& message)
        {
            if (declarations.isEmpty() and references.isEmpty())
                jam::JsonWriter::appendNull (message);
            else
                appendWorkspaceEdit (message, index, declarations, references, newName, encoding);
        });
    }
}

void Query::hover (jam::Properties& request, const Index& index) const
{
    const auto encodingText { getPositionEncoding (request) };
    const std::string_view encoding { encodingText };
    int hoverPathIndex { 0 };
    const jam::Document::Element* hoverElement { nullptr };
    int hoverTokenIndex { 0 };
    const SymbolDocument::SymbolRecord* hoverRecord { nullptr };

    applyToPosition (request, [&index, &hoverPathIndex, &hoverElement, &hoverTokenIndex, &hoverRecord] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
    {
        hoverRecord = getHoverRecord (index.getNameRecords (pathIndex, document, element, tokenIndex));

        if (hoverRecord != nullptr)
        {
            hoverPathIndex = pathIndex;
            hoverElement = &element;
            hoverTokenIndex = tokenIndex;
        }
    }, index, encoding);

    setResult (request, [&index, hoverPathIndex, hoverElement, hoverTokenIndex, hoverRecord, encoding] (jam::MemoryBlock& message)
    {
        if (hoverRecord != nullptr)
        {
            const auto& hoverDocument { *index.getOrCreateDocument (hoverPathIndex) };
            const auto& hoverToken { hoverElement->get<jam::Document::Tokens> (Id::nameTokens)->at (hoverTokenIndex) };
            const auto [symbols, entry, definitionPath] { getHoverDefinition (index, hoverPathIndex, *hoverRecord) };
            const auto& symbolDocument { *symbols };
            const auto& hoverEntry { *entry };
            const auto hover { symbolDocument.getHoverText (hoverEntry) };
            std::string_view definition {};

            if (not definitionPath.empty())
            {
                const jam::File definitionFile { definitionPath };

                if (const auto* definitionDocument { index.getOrCreateDocument (index.paths.indexOf (definitionFile.getFullPathName())) }; definitionDocument != nullptr)
                    definition = definitionDocument->getView (jam::Document::Token { definitionDocument->getByteOffset (static_cast<uint32_t> (hoverEntry.line), static_cast<uint32_t> (hoverEntry.column)),
                                                                                     definitionDocument->getByteOffset (static_cast<uint32_t> (hoverEntry.endLine), static_cast<uint32_t> (hoverEntry.endColumn)) });
            }

            jam::JsonWriter::appendObject (message, [&hover, &definition, &hoverDocument, &hoverToken, encoding] (jam::MemoryBlock& members)
            {
                jam::JsonWriter::appendKey (members, lsp::Member::contents);
                jam::JsonWriter::appendObject (members, [&hover, &definition] (jam::MemoryBlock& contents)
                {
                    jam::JsonWriter::appendKey (contents, lsp::Member::type);
                    jam::JsonWriter::appendString (contents, lsp::MarkupType::PlainText);

                    jam::JsonWriter::appendKey (contents, lsp::Member::value);
                    jam::Codec::Utf8::appendEncoded (contents, Chars::doubleQuote);
                    jam::JsonWriter::appendStringBody (contents, hover.view());
                    jam::JsonWriter::appendStringBody (contents, definition);
                    jam::Codec::Utf8::appendEncoded (contents, Chars::doubleQuote);
                });

                jam::JsonWriter::appendKey (members, lsp::Member::range);
                appendRange (members, hoverDocument, hoverToken.span.getStart(), hoverToken.span.getEnd(), encoding);
            });
        }
        else
        {
            jam::JsonWriter::appendNull (message);
        }
    });
}

void Query::semanticTokens (jam::Properties& request, const Index& index) const
{
    applyToDocument (request, index, [this, &index] (jam::MemoryBlock& message, int pathIndex, const jam::Document& document, std::string_view encoding)
    {
        appendSemanticTokens (message, pathIndex, document, index, encoding, 0, document.getSource().size());
    });
}

void Query::semanticTokensRange (jam::Properties& request, const Index& index) const
{
    const auto arguments { getRequestArguments (request) };

    applyToDocument (request, index, [this, &index, &arguments] (jam::MemoryBlock& message, int pathIndex, const jam::Document& document, std::string_view encoding)
    {
        const auto startOffset { getOffset (document, arguments, lineIndex, encoding) };
        const auto endOffset { getOffset (document, arguments, endLineIndex, encoding) };

        appendSemanticTokens (message, pathIndex, document, index, encoding, startOffset, endOffset);
    });
}

void Query::selectionRange (jam::Properties& request, const Index& index) const
{
    const auto arguments { getRequestArguments (request) };

    applyToDocument (request, index, [&arguments] (jam::MemoryBlock& message, int, const jam::Document& document, std::string_view encoding)
    {
        const auto offset { getOffset (document, arguments, lineIndex, encoding) };

        jam::JsonWriter::appendArray (message, [&document, offset, encoding] (jam::MemoryBlock& entries)
        {
            appendSelectionRanges (entries, document, offset, encoding);
        });
    });
}

void Query::textObject (jam::Properties& request, const Index& index) const
{
    const auto typeName { jam::PropertyConvert::toString (request.getProperty (Id::type)) };
    const jam::Identifier scopeName { jam::PropertyConvert::toString (request.getProperty (Id::scope)) };
    const auto arguments { getRequestArguments (request) };

    applyToDocument (request, index, [&index, &arguments, &typeName, scopeName] (jam::MemoryBlock& message, int, const jam::Document& document, std::string_view encoding)
    {
        const auto& language { *index.languages.at (*document.getRoot()->get<int> (Id::family)) };
        const auto range { getTextObjectRange (document, language, typeName, scopeName, getOffset (document, arguments, lineIndex, encoding)) };

        if (not range.isEmpty())
            appendRange (message, document, range.getStart(), range.getEnd(), encoding);
        else
            jam::JsonWriter::appendNull (message);
    });
}

void Query::switchSourceHeader (jam::Properties& request, const Index& index) const
{
    setResult (request, [&request, &index] (jam::MemoryBlock& message)
    {
        const auto counterpart { getCounterpart (getFile (request), index) };

        if (counterpart != jam::File {})
            appendUri (message, counterpart);
        else
            jam::JsonWriter::appendNull (message);
    });
}

void Query::inlayHint (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [&index, &request] (Entries& entries, std::string_view encoding)
    {
        const auto file { getFile (request) };

        applyToSymbolFile (file, [&entries, encoding] (const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& symbolFile, const jam::Document& document)
        {
            for (const auto& hint : symbolDocument.getInlayHints (symbolFile))
            {
                entries.add ([&symbolDocument, &hint, &document, encoding] (jam::MemoryBlock& json)
                {
                    jam::JsonWriter::appendObject (json, [&symbolDocument, &hint, &document, encoding] (jam::MemoryBlock& object)
                    {
                        jam::JsonWriter::appendKey (object, lsp::Member::position);
                        appendPosition (object, document, document.getByteOffset (static_cast<uint32_t> (hint.line), static_cast<uint32_t> (hint.column)), encoding);

                        jam::JsonWriter::appendKey (object, lsp::Member::label);
                        jam::JsonWriter::appendString (object, symbolDocument.getString (hint.labelOffset, hint.labelLength));

                        jam::JsonWriter::appendKey (object, lsp::Member::type);
                        jam::String::appendDecimal (object, hint.type);

                        jam::JsonWriter::appendKey (object, lsp::Member::paddingLeft);
                        jam::JsonWriter::appendBoolean (object, hint.paddingLeft != 0);

                        jam::JsonWriter::appendKey (object, lsp::Member::paddingRight);
                        jam::JsonWriter::appendBoolean (object, hint.paddingRight != 0);
                    });
                });
            }
        }, index);
    });
}

void Query::diagnostics (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [&index, &request] (Entries& entries, std::string_view encoding)
    {
        const auto file { getFile (request) };

        appendDiagnostics (entries, file, index, encoding);
    });
}

void Query::publishDiagnostics (jam::Properties& request, const Index& index) const
{
    const auto encodingText { getPositionEncoding (request) };
    const std::string_view encoding { encodingText };

    setNotification (request, lsp::Method::publishDiagnostics, [&index, &request, encoding] (jam::MemoryBlock& message)
    {
        jam::JsonWriter::appendObject (message, [&index, &request, encoding] (jam::MemoryBlock& params)
        {
            const auto file { getFile (request) };

            jam::JsonWriter::appendKey (params, lsp::Member::uri);
            appendUri (params, file);

            jam::JsonWriter::appendKey (params, lsp::Member::diagnostics);
            jam::JsonWriter::appendArray (params, [&index, &file, encoding] (jam::MemoryBlock& json)
            {
                Entries entries { json };
                appendDiagnostics (entries, file, index, encoding);
            });
        });
    });
}

void Query::appendDiagnostics (Entries& entries, const jam::File& file, const Index& index, std::string_view encoding)
{
    applyToSymbolFile (file, [&entries, encoding] (const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& symbolFile, const jam::Document& document)
    {
        for (const auto& diagnostic : symbolDocument.getDiagnostics (symbolFile))
        {
            entries.add ([&symbolDocument, &diagnostic, &document, encoding] (jam::MemoryBlock& json)
            {
                jam::JsonWriter::appendObject (json, [&symbolDocument, &diagnostic, &document, encoding] (jam::MemoryBlock& object)
                {
                    jam::JsonWriter::appendKey (object, lsp::Member::range);
                    appendRange (object, document, document.getByteOffset (static_cast<uint32_t> (diagnostic.line), static_cast<uint32_t> (diagnostic.column)), document.getByteOffset (static_cast<uint32_t> (diagnostic.endLine), static_cast<uint32_t> (diagnostic.endColumn)), encoding);

                    jam::JsonWriter::appendKey (object, lsp::Member::severity);
                    jam::String::appendDecimal (object, diagnostic.severity);

                    jam::JsonWriter::appendKey (object, lsp::Member::message);
                    jam::JsonWriter::appendString (object, symbolDocument.getString (diagnostic.messageOffset, diagnostic.messageLength));
                });
            });
        }
    }, index);
}

int Query::getSubtreeEnd (jam::Span<const SymbolDocument::OutlineEntry> outlines, int outlineIndex)
{
    const auto first { outlines.begin() + outlineIndex + 1 };
    const auto subtreeEnd { std::find_if (first, outlines.end(), [outlineIndex] (const SymbolDocument::OutlineEntry& outline)
    {
        return outline.parent < outlineIndex;
    }) };

    return static_cast<int> (subtreeEnd - outlines.begin());
}

void Query::appendOutlines (Entries& entries, const jam::Document& document, jam::Span<const SymbolDocument::OutlineEntry> outlines, int parentIndex, int outlineIndex, std::string_view encoding)
{
    for (int index { outlineIndex }; index < static_cast<int> (outlines.size()) and outlines.at (static_cast<uint32_t> (index)).parent == parentIndex;)
    {
        const auto subtreeEnd { getSubtreeEnd (outlines, index) };

        entries.add ([&entries, &document, outlines, index, encoding] (jam::MemoryBlock& json)
        {
            jam::JsonWriter::appendObject (json, [&entries, &document, outlines, index, encoding] (jam::MemoryBlock& members)
            {
                appendOutline (entries, members, document, outlines, index, encoding);
            });
        }, subtreeEnd - index);

        index = subtreeEnd;
    }
}

void Query::appendOutline (Entries& entries, jam::MemoryBlock& json, const jam::Document& document, jam::Span<const SymbolDocument::OutlineEntry> outlines, int outlineIndex, std::string_view encoding)
{
    const auto& outline { outlines.at (static_cast<uint32_t> (outlineIndex)) };
    const auto line { outline.line };
    const auto column { outline.column };
    const auto nameStart { document.getByteOffset (static_cast<uint32_t> (line), static_cast<uint32_t> (column)) };
    const auto nameEnd { nameStart + static_cast<size_t> (outline.nameLength) };
    const auto start { nameStart - static_cast<size_t> (outline.qualifierLength) };
    const auto end { document.getByteOffset (static_cast<uint32_t> (outline.endLine), static_cast<uint32_t> (outline.endColumn)) };

    jam::JsonWriter::appendKey (json, lsp::Member::name);
    jam::JsonWriter::appendString (json, document.getView (jam::Document::Token { start, nameEnd }));

    jam::JsonWriter::appendKey (json, lsp::Member::type);
    jam::String::appendDecimal (json, outline.type);

    jam::JsonWriter::appendKey (json, lsp::Member::range);
    appendRange (json, document, start, end, encoding);

    jam::JsonWriter::appendKey (json, lsp::Member::selectionRange);
    appendRange (json, document, nameStart, nameEnd, encoding);

    jam::JsonWriter::appendKey (json, lsp::Member::children);
    jam::JsonWriter::appendArray (json, [&entries, &document, outlines, outlineIndex, encoding] (jam::MemoryBlock&)
    {
        appendOutlines (entries, document, outlines, outlineIndex, outlineIndex + 1, encoding);
    });
}

void Query::appendScopeCompletionEntries (Entries& entries, int64_t scopeSymbol, bool isBaseScope, jam::HashSet<int64_t>& visitedMembers, const jam::Fuzzy::Pattern& pattern, const Language& language, const Index& index) const
{
    if (const auto entry { index.completions.find (scopeSymbol) }; entry != index.completions.end())
    {
        const auto& [entrySymbol, scopeCompletions] { *entry };

        for (const auto& [completionPathIndex, completion] : scopeCompletions)
        {
            const auto& symbolDocument { index.getSymbolDocument (completionPathIndex) };
            const auto& completionRecord { *completion };
            const auto isHiddenPrivate { isBaseScope and (completionRecord.flags & SymbolDocument::privateCompletionFlag) != 0 };

            if (not isHiddenPrivate)
            {
                bool isNewMember { completionRecord.symbol == SymbolDocument::noSymbol };

                if (not isNewMember)
                {
                    const auto [memberEntry, isInserted] { visitedMembers.insert (completionRecord.symbol) };
                    isNewMember = isInserted;
                }

                if (isNewMember and pattern.match (symbolDocument.getString (completionRecord.labelOffset, completionRecord.labelLength), slab).isMatch())
                    entries.add ([&symbolDocument, &completionRecord, &language] (jam::MemoryBlock& json)
                    {
                        appendCompletionItem (json, symbolDocument, completionRecord, language);
                    });
            }
        }
    }
}

void Query::appendBaseScopes (int64_t scopeSymbol, jam::HashSet<int64_t>& visitedScopes, jam::Array<std::pair<int64_t, bool>>& pendingScopes, const Index& index)
{
    if (const auto baseEntry { index.bases.find (scopeSymbol) }; baseEntry != index.bases.end())
    {
        const auto& [derivedSymbol, derivedBases] { *baseEntry };

        for (const auto& [basePathIndex, baseEdge] : derivedBases)
            if (const auto [visitedEntry, isInserted] { visitedScopes.insert (baseEdge->baseSymbol) }; isInserted)
                pendingScopes.add ({ baseEdge->baseSymbol, true });
    }
}

void Query::appendScopeCompletions (Entries& entries, int64_t scopeSymbol, const jam::Fuzzy::Pattern& pattern, const Language& language, const Index& index) const
{
    jam::Array<std::pair<int64_t, bool>> pendingScopes;
    jam::HashSet<int64_t> visitedScopes;
    jam::HashSet<int64_t> visitedMembers;

    visitedScopes.insert (scopeSymbol);
    pendingScopes.add ({ scopeSymbol, false });

    for (int scopeIndex { 0 }; scopeIndex < pendingScopes.size(); ++scopeIndex)
    {
        const auto [currentScope, isBaseScope] { pendingScopes.at (scopeIndex) };
        appendScopeCompletionEntries (entries, currentScope, isBaseScope, visitedMembers, pattern, language, index);
        appendBaseScopes (currentScope, visitedScopes, pendingScopes, index);
    }
}

void Query::appendCompletionItem (jam::MemoryBlock& json, const SymbolDocument& symbolDocument, const SymbolDocument::CompletionRecord& completion, const Language& language)
{
    const auto snippet { symbolDocument.getString (completion.snippetOffset, completion.snippetLength) };

    jam::JsonWriter::appendObject (json, [&symbolDocument, &completion, &language, snippet] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::label);
        jam::JsonWriter::appendString (members, symbolDocument.getString (completion.labelOffset, completion.labelLength));

        jam::JsonWriter::appendKey (members, lsp::Member::type);
        jam::String::appendDecimal (members, language.getCompletionType (completion.type));

        jam::JsonWriter::appendKey (members, lsp::Member::insertText);
        jam::JsonWriter::appendString (members, snippet);

        jam::JsonWriter::appendKey (members, lsp::Member::insertTextFormat);
        jam::String::appendDecimal (members, snippet.find (static_cast<char> (Chars::dollarSign)) == std::string_view::npos ? lsp::InsertTextFormat::PlainText : lsp::InsertTextFormat::Snippet);
    });
}

void Query::appendFixItActions (Entries& entries, const jam::File& file, const jam::Document& document, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& symbolFile, size_t rangeStart, size_t rangeEnd, std::string_view encoding)
{
    for (const auto& fixIt : symbolDocument.getFixIts (symbolFile))
    {
        const auto fixStart { document.getByteOffset (static_cast<uint32_t> (fixIt.line), static_cast<uint32_t> (fixIt.column)) };
        const auto fixEnd { document.getByteOffset (static_cast<uint32_t> (fixIt.endLine), static_cast<uint32_t> (fixIt.endColumn)) };

        if (fixStart <= rangeEnd and rangeStart <= fixEnd)
        {
            entries.add ([&file, &document, &symbolDocument, &fixIt, fixStart, fixEnd, encoding] (jam::MemoryBlock& json)
            {
                appendCodeAction (json, file, document, jam::Document::Token { fixStart, fixEnd }, symbolDocument.getString (fixIt.textOffset, fixIt.textLength), encoding);
            });
        }
    }
}

void Query::appendCodeAction (jam::MemoryBlock& json, const jam::File& file, const jam::Document& document, const jam::Document::Token& range, std::string_view newText, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [&file, &document, &range, newText, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::title);
        jam::JsonWriter::appendString (members, text::CodeAction::fixItTitle);

        jam::JsonWriter::appendKey (members, lsp::Member::type);
        jam::JsonWriter::appendString (members, lsp::CodeActionKind::QuickFix);

        jam::JsonWriter::appendKey (members, lsp::Member::edit);
        jam::JsonWriter::appendObject (members, [&file, &document, &range, newText, encoding] (jam::MemoryBlock& edit)
        {
            jam::JsonWriter::appendKey (edit, lsp::Member::changes);
            jam::JsonWriter::appendObject (edit, [&file, &document, &range, newText, encoding] (jam::MemoryBlock& changes)
            {
                jam::JsonWriter::appendSeparator (changes);
                appendUri (changes, file);
                jam::Codec::Utf8::appendEncoded (changes, Chars::colon);

                jam::JsonWriter::appendArray (changes, [&document, &range, newText, encoding] (jam::MemoryBlock& textEdits)
                {
                    jam::JsonWriter::appendSeparator (textEdits);
                    appendTextEdit (textEdits, document, range, newText, encoding);
                });
            });
        });
    });
}

void Query::typeDefinition (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToPosition (request, [&index, &entries, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            index.applyToRecords (pathIndex, document, element, tokenIndex, [&index, &entries, pathIndex, encoding] (const SymbolDocument::SymbolRecord& record)
            {
                for (const auto typeSymbol : index.getSymbolDocument (pathIndex).getTypeSymbols (record))
                {
                    const auto& occurrences { getOccurrences (index.declarations, typeSymbol) };
                    const auto definition { std::find_if (occurrences.begin(), occurrences.end(), [] (const Occurrence& occurrence)
                    {
                        const auto& [declarationPathIndex, declarationRecord] { occurrence };

                        return (declarationRecord->role & jam::LanguageRole::definition) != 0;
                    }) };
                    const auto position { definition != occurrences.end() ? static_cast<int> (definition - occurrences.begin()) : 0 };

                    index.applyToOccurrences (occurrences, jam::Range<int> { position, jam::Utilities::findMinimum (position + 1, occurrences.size()) }, [&index, &entries, encoding] (int occurrencePathIndex, const jam::Document& occurrenceDocument, const jam::Document::Element& occurrenceElement, int occurrenceTokenIndex, const SymbolDocument::SymbolRecord&)
                    {
                        entries.add ([&index, occurrencePathIndex, &occurrenceDocument, &occurrenceElement, occurrenceTokenIndex, encoding] (jam::MemoryBlock& json)
                        {
                            appendNameLocation (json, index.paths.getView (occurrencePathIndex), occurrenceDocument, occurrenceElement, occurrenceTokenIndex, encoding);
                        });
                    });
                }
            });
        }, index, encoding);
    });
}

void Query::appendFileCodeActions (Entries& entries, const jam::File& file, const Index& index, const jam::Strings& arguments, std::string_view encoding)
{
    applyToSymbolFile (file, [&entries, &file, &arguments, encoding] (const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& symbolFile, const jam::Document& document)
    {
        const auto rangeStart { getOffset (document, arguments, lineIndex, encoding) };
        const auto rangeEnd { getOffset (document, arguments, endLineIndex, encoding) };

        appendFixItActions (entries, file, document, symbolDocument, symbolFile, rangeStart, rangeEnd, encoding);
    }, index);
}

void Query::codeAction (jam::Properties& request, const Index& index) const
{
    const auto arguments { getRequestArguments (request) };

    applyToArrayResult (request, [&index, &request, &arguments] (Entries& entries, std::string_view encoding)
    {
        const auto file { getFile (request) };

        appendFileCodeActions (entries, file, index, arguments, encoding);
    });
}

void Query::documentSymbol (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [&index, &request] (Entries& entries, std::string_view encoding)
    {
        const auto file { getFile (request) };

        applyToSymbolFile (file, [&entries, encoding] (const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& symbolFile, const jam::Document& document)
        {
            appendOutlines (entries, document, symbolDocument.getOutlines (symbolFile), SymbolDocument::noParent, 0, encoding);
        }, index);
    });
}

void Query::completion (jam::Properties& request, const Index& index) const
{
    static constexpr int cursorOffset { -1 };

    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToPosition (request, [this, &index, &entries, &request, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            const auto arguments { getRequestArguments (request) };
            const auto& token { element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex) };
            const auto prefixEnd { jam::Utilities::findMinimum (getOffset (document, arguments, lineIndex, encoding), token.span.getEnd()) };
            jam::String prefixQuery;

            prefixQuery.pushBack (static_cast<char> (Chars::caret));
            prefixQuery.append (document.getView (jam::Document::Token { token.offset(), prefixEnd }));

            const auto pattern { jam::Fuzzy::Pattern::parse (prefixQuery, jam::Fuzzy::CaseMode::smart, shouldNormalize, jam::Fuzzy::Scheme::standard) };
            const auto& language { *index.languages.at (*document.getRoot()->get<int> (Id::family)) };

            applyToScopeSymbols (pathIndex, document, element, tokenIndex, [this, &index, &entries, &pattern, &language] (int64_t scopeSymbol)
            {
                appendScopeCompletions (entries, scopeSymbol, pattern, language, index);
            }, index);
        }, index, encoding, cursorOffset);
    });
}

int Query::getRecordType (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex, const Index& index) const
{
    const auto ownType { *element.get<int> (Id::type) };

    if (index.hasRole (document, element, jam::LanguageRole::declaration))
        return ownType;

    if (const auto records { index.getNameRecords (pathIndex, document, element, tokenIndex) }; not records.empty())
    {
        const auto& symbolDeclarations { getOccurrences (index.declarations, records.front().symbol) };

        if (not symbolDeclarations.isEmpty())
            if (const auto [declaration, declarationTokenIndex] { index.getElement (symbolDeclarations.first()) }; declaration != nullptr)
                return *declaration->get<int> (Id::type);
    }

    return ownType;
}

void Query::appendSemanticTokens (jam::MemoryBlock& json, int pathIndex, const jam::Document& document, const Index& index, std::string_view encoding, size_t startOffset, size_t endOffset) const
{
    const auto& language { *index.languages.at (*document.getRoot()->get<int> (Id::family)) };
    const auto& stream { *document.getRoot()->get<jam::Document::Tokens> (Id::tokens) };
    const auto first { std::lower_bound (stream.begin(), stream.end(), startOffset, [] (const jam::Document::Token& token, size_t offset) { return token.offset() + token.length() <= offset; }) };
    size_t previousOffset { 0 };

    jam::JsonWriter::appendObject (json, [this, pathIndex, &index, &document, &language, &stream, first, startOffset, endOffset, encoding, &previousOffset] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::data);
        jam::JsonWriter::appendArray (members, [this, pathIndex, &index, &document, &language, &stream, first, startOffset, endOffset, encoding, &previousOffset] (jam::MemoryBlock& entries)
        {
            for (auto token { first }; token != stream.end() and token->offset() < endOffset; ++token)
            {
                const auto tokenEnd { token->offset() + token->length() };

                const auto [element, tokenIndex] { language.hasIndex() ? document.getNameToken (token->offset()) : std::pair<const jam::Document::Element*, int> { nullptr, -1 } };
                const auto tokenType { element != nullptr ? getRecordType (pathIndex, document, *element, tokenIndex, index) : token->type };

                previousOffset = appendTokenLines (entries, document, previousOffset, jam::Utilities::findMaximum (token->offset(), startOffset), jam::Utilities::findMinimum (tokenEnd, endOffset), language.getSemanticType (tokenType), language.getSemanticModifiers (tokenType), encoding);
            }
        });
    });
}

size_t Query::appendTokenLines (jam::MemoryBlock& json, const jam::Document& document, size_t previousOffset, size_t startOffset, size_t endOffset, int type, int modifiers, std::string_view encoding)
{
    const auto sourceSize { document.getSource().size() };
    const auto lastLine { document.getLineNumber (sourceSize) };
    auto previous { previousOffset };

    for (auto segmentStart { startOffset }; segmentStart < endOffset;)
    {
        const auto line { document.getLineNumber (segmentStart) };
        const auto lineEnd { line < lastLine ? document.getByteOffset (line + 1, 1) - 1 : sourceSize };
        const auto segmentEnd { jam::Utilities::findMinimum (endOffset, lineEnd) };

        if (segmentEnd > segmentStart)
        {
            appendSegment (json, document, previous, segmentStart, segmentEnd, type, modifiers, encoding);
            previous = segmentStart;
        }

        segmentStart = lineEnd + 1;
    }

    return previous;
}

void Query::appendSegment (jam::MemoryBlock& json, const jam::Document& document, size_t previousOffset, size_t startOffset, size_t endOffset, int type, int modifiers, std::string_view encoding)
{
    const auto deltaLine { static_cast<int> (document.getLineNumber (startOffset)) - static_cast<int> (document.getLineNumber (previousOffset)) };
    const auto deltaStart { deltaLine == 0 ? Index::getCharacter (document.getSource().substr (previousOffset, startOffset - previousOffset), encoding) : Index::getCharacter (document, startOffset, encoding) };
    const auto length { Index::getCharacter (document.getSource().substr (startOffset, endOffset - startOffset), encoding) };

    jam::JsonWriter::appendSeparator (json);
    jam::String::appendDecimal (json, deltaLine);

    jam::JsonWriter::appendSeparator (json);
    jam::String::appendDecimal (json, deltaStart);

    jam::JsonWriter::appendSeparator (json);
    jam::String::appendDecimal (json, length);

    jam::JsonWriter::appendSeparator (json);
    jam::String::appendDecimal (json, type);

    jam::JsonWriter::appendSeparator (json);
    jam::String::appendDecimal (json, modifiers);
}

size_t Query::getOffset (const jam::Document& document, int line, int column, std::string_view encoding)
{
    const auto sourceSize { document.getSource().size() };
    const auto lineCount { document.getLineNumber (sourceSize) };

    if (static_cast<uint32_t> (line) <= lineCount)
        return document.getByteOffset (static_cast<uint32_t> (line), static_cast<uint32_t> (Index::getByteColumn (document, line, column, encoding)));

    return sourceSize;
}

size_t Query::getOffset (const jam::Document& document, const jam::Strings& arguments, int positionIndex, std::string_view encoding)
{
    return getOffset (document, arguments.at (positionIndex).getIntValue(), arguments.at (positionIndex + 1).getIntValue(), encoding);
}

jam::Range<size_t> Query::getElementSpan (const jam::Document::Element& element)
{
    return element.get<jam::Document::Tokens> (Id::range)->at (0).span;
}

const jam::Document::Element* Query::getEnclosingChild (const jam::Document::Element& element, size_t offset)
{
    for (const auto* child : element)
        if (getElementSpan (*child).contains (offset))
            return child;

    return nullptr;
}

const jam::Document::Element* Query::getInnermostElement (const jam::Document& document, size_t offset)
{
    const auto* element { document.getRoot() };

    for (const auto* child { getEnclosingChild (*element, offset) }; child != nullptr; child = getEnclosingChild (*element, offset))
        element = child;

    return element;
}

const jam::Document::Element* Query::getOuterLevel (const jam::Document::Element& element)
{
    const auto span { getElementSpan (element) };

    for (const auto* ancestor { element.parent }; ancestor != nullptr; ancestor = ancestor->parent)
        if (getElementSpan (*ancestor) != span)
            return ancestor;

    return nullptr;
}

jam::Range<size_t> Query::getTextObjectRange (const jam::Document& document, const Language& language, std::string_view typeName, const jam::Identifier& scopeName, size_t offset)
{
    static constexpr int noDelimiters { 0 };
    static constexpr int classDelimiters { 1 };
    static const jam::HashMap<std::string_view, jam::Union<int, int>> textObjects {
        { Id::function.toStringView(),    jam::Union<int, int>::pack (jam::LanguageRole::function,    noDelimiters) },
        { Chars::classToken,   jam::Union<int, int>::pack (jam::LanguageRole::classToken,  classDelimiters) },
        { Id::loop.toStringView(),        jam::Union<int, int>::pack (jam::LanguageRole::loop,        noDelimiters) },
        { Id::conditional.toStringView(), jam::Union<int, int>::pack (jam::LanguageRole::conditional, noDelimiters) }
    };

    if (const auto entry { textObjects.find (typeName) }; entry != textObjects.end())
    {
        const auto& [entryType, roleDelimiters] { *entry };
        const auto [role, delimiters] { roleDelimiters };

        if (const auto* match { getRoleElement (*document.getRoot(), offset, language, role) }; match != nullptr)
            return scopeName == Id::inner ? getInnerRange (document, *match, delimiters) : getElementSpan (*match);
    }

    return {};
}

const jam::Document::Element* Query::getRoleElement (const jam::Document::Element& element, size_t offset, const Language& language, int role)
{
    const jam::Document::Element* match { element.parent != nullptr and language.hasRole (element, role) ? &element : nullptr };

    for (const auto* child : element)
    {
        if (getElementSpan (*child).contains (offset))
        {
            if (const auto* inner { getRoleElement (*child, offset, language, role) }; inner != nullptr)
                match = inner;
        }
    }

    return match;
}

void Query::appendSelectionChain (jam::MemoryBlock& json, const jam::Document& document, const jam::Document::Element& element, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [&document, &element, encoding] (jam::MemoryBlock& members)
    {
        const auto span { getElementSpan (element) };

        jam::JsonWriter::appendKey (members, lsp::Member::range);
        appendRange (members, document, span.getStart(), span.getEnd(), encoding);

        if (const auto* outer { getOuterLevel (element) }; outer != nullptr)
        {
            jam::JsonWriter::appendKey (members, lsp::Member::parent);
            appendSelectionChain (members, document, *outer, encoding);
        }
    });
}

void Query::appendSelectionRanges (jam::MemoryBlock& json, const jam::Document& document, size_t offset, std::string_view encoding)
{
    const auto& stream { *document.getRoot()->get<jam::Document::Tokens> (Id::tokens) };
    const auto after { std::upper_bound (stream.begin(), stream.end(), offset, [] (size_t position, const jam::Document::Token& token) { return position < token.offset(); }) };
    const auto& innermost { *getInnermostElement (document, offset) };
    const auto isTokenLevel { after != stream.begin() and std::prev (after)->offset() + std::prev (after)->length() > offset and std::prev (after)->span != getElementSpan (innermost) };

    if (isTokenLevel)
    {
        jam::JsonWriter::appendObject (json, [&document, after, &innermost, encoding] (jam::MemoryBlock& members)
        {
            const auto tokenSpan { std::prev (after)->span };

            jam::JsonWriter::appendKey (members, lsp::Member::range);
            appendRange (members, document, tokenSpan.getStart(), tokenSpan.getEnd(), encoding);

            jam::JsonWriter::appendKey (members, lsp::Member::parent);
            appendSelectionChain (members, document, innermost, encoding);
        });
    }
    else
    {
        appendSelectionChain (json, document, innermost, encoding);
    }
}

jam::Range<size_t> Query::getInnerRange (const jam::Document& document, const jam::Document::Element& element, int delimiters)
{
    const auto& body { element.get<jam::Document::Tokens> (Id::body)->at (0) };
    const auto delimiterCount { static_cast<size_t> (delimiters) };

    if (body.length() == 0)
        return {};

    if (delimiters > 0)
    {
        EXPECT (body.offset() >= delimiterCount);
        return { body.offset() - delimiterCount, body.offset() + body.length() + delimiterCount };
    }

    const auto view { document.getView (body) };
    const auto trimmed { jam::String::trim (view) };
    const auto startOffset { trimmed.empty() ? size_t { 0 } : static_cast<size_t> (trimmed.data() - view.data()) };

    return { body.offset() + startOffset, body.offset() + startOffset + static_cast<size_t> (trimmed.size()) };
}

jam::Fuzzy::Result Query::getMatch (const jam::Fuzzy::Pattern& pattern, const jam::Document& document, const jam::Document::Element& element) const
{
    return pattern.match (document.getView (element.get<jam::Document::Tokens> (Id::nameTokens)->last()), slab);
}

Query::Matches Query::getMatches (const jam::Fuzzy::Pattern& pattern, const Index& index) const
{
    Matches scored;

    for (const auto& [symbol, symbolDeclarations] : index.declarations)
    {
        for (const auto& declarationOccurrence : symbolDeclarations)
        {
            const auto& [pathIndex, record] { declarationOccurrence };

            if (const auto* document { index.getOrCreateDocument (pathIndex) }; document != nullptr)
            {
                if (const auto [element, tokenIndex] { Language::getElement (*document, record->line, record->column) }; element != nullptr)
                {
                    if (index.hasRole (*document, *element, jam::LanguageRole::declaration))
                    {
                        const auto match { getMatch (pattern, *document, *element) };

                        if (match.isMatch())
                            scored.add ({ match.score, pathIndex, element });
                    }
                }
            }
        }
    }

    scored.sort ([this, &index] (const auto& left, const auto& right)
    {
        const auto& [leftScore, leftIndex, leftElement] { left };
        const auto& [rightScore, rightIndex, rightElement] { right };

        return leftScore != rightScore ? leftScore > rightScore : isBefore (leftIndex, *leftElement, Language::getLastTokenIndex (*leftElement), rightIndex, *rightElement, Language::getLastTokenIndex (*rightElement), index);
    });

    const auto duplicates { std::unique (scored.begin(), scored.end(), [] (const auto& left, const auto& right)
    {
        const auto& [leftScore, leftIndex, leftElement] { left };
        const auto& [rightScore, rightIndex, rightElement] { right };

        return leftElement == rightElement;
    }) };

    scored.removeRange (static_cast<int> (std::distance (scored.begin(), duplicates)), static_cast<int> (std::distance (duplicates, scored.end())));

    return scored;
}

void Query::workspaceSymbol (jam::Properties& request, const Index& index) const
{
    const auto arguments { getRequestArguments (request) };

    applyToArrayResult (request, [this, &index, &arguments] (Entries& entries, std::string_view encoding)
    {
        const auto pattern { jam::Fuzzy::Pattern::parse (arguments.getView (0), jam::Fuzzy::CaseMode::smart, shouldNormalize, jam::Fuzzy::Scheme::standard) };

        for (const auto& match : getMatches (pattern, index))
        {
            entries.add ([&index, &match, encoding] (jam::MemoryBlock& json)
            {
                const auto& [score, pathIndex, element] { match };
                const auto& document { *index.getOrCreateDocument (pathIndex) };
                const auto path { index.paths.getView (pathIndex) };
                const auto& token { element->get<jam::Document::Tokens> (Id::nameTokens)->at (Language::getLastTokenIndex (*element)) };
                const auto symbolType { index.getSymbolType (document, *element) };

                jam::JsonWriter::appendObject (json, [path, &document, &token, symbolType, encoding] (jam::MemoryBlock& members)
                {
                    jam::JsonWriter::appendKey (members, lsp::Member::name);
                    jam::JsonWriter::appendString (members, document.getView (token));

                    jam::JsonWriter::appendKey (members, lsp::Member::type);
                    jam::String::appendDecimal (members, symbolType);

                    jam::JsonWriter::appendKey (members, lsp::Member::location);
                    appendLocation (members, path, document, token, encoding);
                });
            });
        }
    });
}

void Query::goToImplementation (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        jam::HashSet<const jam::Document::Element*> seenImplementations;

        applyToPosition (request, [this, &index, &entries, &seenImplementations, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            applyToDeclarations (pathIndex, document, element, tokenIndex, [this, &index, &entries, &seenImplementations, encoding] (int declarationIndex, const jam::Document& declarationDocument, const jam::Document::Element& declaration, int)
            {
                applyToImplementations (declarationIndex, declarationDocument, declaration, [&index, &entries, &seenImplementations, encoding] (int implementationIndex, const jam::Document& implementationDocument, const jam::Document::Element& implementation, int implementationTokenIndex)
                {
                    if (const auto [seenEntry, isAdded] { seenImplementations.insert (&implementation) }; isAdded)
                    {
                        entries.add ([&index, implementationIndex, &implementationDocument, &implementation, implementationTokenIndex, encoding] (jam::MemoryBlock& json)
                        {
                            appendNameLocation (json, index.paths.getView (implementationIndex), implementationDocument, implementation, implementationTokenIndex, encoding);
                        });
                    }
                }, index);
            }, index);
        }, index, encoding);
    });
}

void Query::prepareCallHierarchy (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToFunctions (request, [&index, &entries, encoding] (int declarationIndex, const jam::Document& declarationDocument, const jam::Document::Element& declaration, int declarationTokenIndex)
        {
            entries.add ([&index, declarationIndex, &declarationDocument, &declaration, declarationTokenIndex, encoding] (jam::MemoryBlock& json)
            {
                appendItem (json, index.paths.getView (declarationIndex), declarationDocument, declaration, declarationTokenIndex, index, encoding);
            });
        }, index, encoding);
    });
}

std::pair<const jam::Document::Element*, int> Query::getCallReference (const Index& index, const Occurrence& occurrence, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols)
{
    const auto& [referencePathIndex, record] { occurrence };

    if (const auto* document { index.getOrCreateDocument (referencePathIndex) }; document != nullptr)
    {
        const auto [element, tokenIndex] { Language::getElement (*document, record->line, record->column) };

        if (element != nullptr and index.hasRole (*document, *element, jam::LanguageRole::call) and element->parent->parent != nullptr and not hasSymbol (referencePathIndex, *document, *element, tokenIndex, earlierSymbols, index))
            return { element, tokenIndex };
    }

    return { nullptr, -1 };
}

const jam::Document::Element* Query::getCaller (const Index& index, const Occurrence& occurrence, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols)
{
    const auto [callElement, callTokenIndex] { getCallReference (index, occurrence, earlierSymbols) };

    return callElement != nullptr ? callElement->parent : nullptr;
}

int Query::getRunEnd (const Index& index, const Occurrences& references, int runStart, const jam::Document::Element& caller, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols)
{
    for (int position { runStart + 1 }; position < references.size(); ++position)
        if (getCaller (index, references.at (position), earlierSymbols) != &caller)
            return position;

    return references.size();
}

void Query::appendIncomingRuns (Entries& entries, int64_t symbol, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols, const Index& index, std::string_view encoding)
{
    const auto& references { getOccurrences (index.references, symbol) };

    for (int runStart { 0 }; runStart < references.size();)
    {
        const auto* caller { getCaller (index, references.at (runStart), earlierSymbols) };
        const auto runEnd { caller != nullptr ? getRunEnd (index, references, runStart, *caller, earlierSymbols) : runStart + 1 };

        if (caller != nullptr)
        {
            entries.add ([&index, &references, caller, earlierSymbols, runStart, runEnd, encoding] (jam::MemoryBlock& json)
            {
                appendIncomingRun (json, index, references, jam::Range<int> { runStart, runEnd }, *caller, earlierSymbols, encoding);
            });
        }

        runStart = runEnd;
    }
}

void Query::appendIncomingRun (jam::MemoryBlock& json, const Index& index, const Occurrences& references, jam::Range<int> run, const jam::Document::Element& caller, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols, std::string_view encoding)
{
    const auto runPathIndex { getOccurrencePath (references.at (run.getStart())) };

    const auto& document { *index.getOrCreateDocument (runPathIndex) };
    const auto path { index.paths.getView (runPathIndex) };

    jam::JsonWriter::appendObject (json, [&index, &references, path, &document, &caller, run, earlierSymbols, encoding] (jam::MemoryBlock& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::from);
        appendItem (members, path, document, caller, Language::getLastTokenIndex (caller), index, encoding);

        jam::JsonWriter::appendKey (members, lsp::Member::fromRanges);
        jam::JsonWriter::appendArray (members, [&index, &references, &document, run, earlierSymbols, encoding] (jam::MemoryBlock& ranges)
        {
            appendCallRanges (ranges, index, references, run, document, earlierSymbols, encoding);
        });
    });
}

void Query::appendCallRanges (jam::MemoryBlock& ranges, const Index& index, const Occurrences& references, jam::Range<int> run, const jam::Document& document, jam::Span<const SymbolDocument::SymbolRecord> earlierSymbols, std::string_view encoding)
{
    for (int position { run.getStart() }; position < run.getEnd(); ++position)
    {
        const auto [callElement, callTokenIndex] { getCallReference (index, references.at (position), earlierSymbols) };
        const auto& token { callElement->get<jam::Document::Tokens> (Id::nameTokens)->at (callTokenIndex) };

        jam::JsonWriter::appendSeparator (ranges);
        appendRange (ranges, document, token.span.getStart(), token.span.getEnd(), encoding);
    }
}

void Query::incomingCalls (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToPosition (request, [&index, &entries, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
        {
            const auto records { index.getNameRecords (pathIndex, document, element, tokenIndex) };

            for (size_t recordIndex { 0 }; recordIndex < records.size(); ++recordIndex)
                appendIncomingRuns (entries, records.at (recordIndex).symbol, records.first (recordIndex), index, encoding);
        }, index, encoding);
    });
}

void Query::outgoingCalls (jam::Properties& request, const Index& index) const
{
    applyToArrayResult (request, [this, &index, &request] (Entries& entries, std::string_view encoding)
    {
        applyToFunctions (request, [this, &index, &entries, encoding] (int declarationIndex, const jam::Document& document, const jam::Document::Element& declaration, int)
        {
            declaration.applyFunctionRecursively ([this, &index, &entries, &document, declarationIndex, encoding] (const jam::Document::Element& element)
            {
                const auto callTokenIndex { Language::getLastTokenIndex (element) };

                if (index.hasRole (document, element, jam::LanguageRole::call))
                    applyToDeclarations (declarationIndex, document, element, callTokenIndex, [&index, &entries, &document, &element, callTokenIndex, encoding] (int pathIndex, const jam::Document& candidateDocument, const jam::Document::Element& candidate, int candidateTokenIndex)
                    {
                        entries.add ([&index, &document, &element, &candidate, &candidateDocument, pathIndex, candidateTokenIndex, callTokenIndex, encoding] (jam::MemoryBlock& json)
                        {
                            jam::JsonWriter::appendObject (json, [&index, &document, &element, &candidate, &candidateDocument, pathIndex, candidateTokenIndex, callTokenIndex, encoding] (jam::MemoryBlock& members)
                            {
                                jam::JsonWriter::appendKey (members, lsp::Member::to);
                                appendItem (members, index.paths.getView (pathIndex), candidateDocument, candidate, candidateTokenIndex, index, encoding);

                                jam::JsonWriter::appendKey (members, lsp::Member::fromRanges);
                                jam::JsonWriter::appendArray (members, [&document, &element, callTokenIndex, encoding] (jam::MemoryBlock& ranges)
                                {
                                    const auto& token { element.get<jam::Document::Tokens> (Id::nameTokens)->at (callTokenIndex) };

                                    jam::JsonWriter::appendSeparator (ranges);
                                    appendRange (ranges, document, token.span.getStart(), token.span.getEnd(), encoding);
                                });
                            });
                        });
                    }, index);
            });
        }, index, encoding);
    });
}

bool Query::isAffected (jam::Span<const SymbolDocument::SymbolRecord> symbols, jam::Span<const int64_t> uses)
{
    return std::any_of (symbols.begin(), symbols.end(), [uses] (const SymbolDocument::SymbolRecord& symbol)
    {
        return std::binary_search (uses.begin(), uses.end(), symbol.symbol);
    });
}

const SymbolDocument::SymbolRecord* Query::getAffectedDeclaration (jam::Span<const SymbolDocument::SymbolRecord> symbols, int64_t symbol, const Index& index)
{
    for (const auto& occurrence : getOccurrences (index.declarations, symbol))
    {
        if (isAffected (symbols, index.getUses (occurrence)))
        {
            const auto& [pathIndex, record] { occurrence };

            return record;
        }
    }

    return nullptr;
}

void Query::appendAffected (jam::MemoryBlock& entries, std::string_view path, const jam::Document& document, const jam::Document::Element& declaration, int depth, const Index& index, std::string_view encoding)
{
    jam::JsonWriter::appendSeparator (entries);
    jam::JsonWriter::appendObject (entries, [path, &document, &declaration, depth, &index, encoding] (jam::MemoryBlock& members)
    {
        appendItemMembers (members, path, document, declaration, Language::getLastTokenIndex (declaration), index, encoding);

        jam::JsonWriter::appendKey (members, Id::depth);
        jam::String::appendDecimal (members, depth);
    });
}

void Query::impact (jam::Properties& request, const Index& index) const
{
    const auto encodingText { getPositionEncoding (request) };
    const std::string_view encoding { encodingText };

    setResult (request, [this, &index, &request, encoding] (jam::MemoryBlock& message)
    {
        jam::JsonWriter::appendObject (message, [this, &index, &request, encoding] (jam::MemoryBlock& members)
        {
            static constexpr int maxAffected { 64 };
            int total { 0 };

            jam::JsonWriter::appendKey (members, Id::tier);
            jam::JsonWriter::appendString (members, jam::PropertyConvert::toString (request.getProperty (Id::tier)));

            jam::JsonWriter::appendKey (members, Id::affected);
            jam::JsonWriter::appendArray (members, [this, &index, &request, &total, encoding] (jam::MemoryBlock& entries)
            {
                applyToPosition (request, [this, &index, &entries, &total, encoding] (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex)
                {
                    applyToAffected (index.getNameRecords (pathIndex, document, element, tokenIndex), [&index, &entries, &total, encoding] (int affectedIndex, const SymbolDocument::DeclarationEntry& declaration, int depth)
                    {
                        if (total < maxAffected)
                            if (const auto* affectedDocument { index.getOrCreateDocument (affectedIndex) }; affectedDocument != nullptr)
                                if (const auto [affected, tokenPosition] { Language::getElement (*affectedDocument, declaration.line, declaration.column) }; affected != nullptr)
                                    appendAffected (entries, index.paths.getView (affectedIndex), *affectedDocument, *affected, depth, index, encoding);

                        ++total;
                    }, index);
                }, index, encoding);
            });

            jam::JsonWriter::appendKey (members, Id::total);
            jam::String::appendDecimal (members, total);
        });
    });
}
