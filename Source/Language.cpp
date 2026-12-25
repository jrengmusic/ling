#include "Language.h"

static_assert (SymbolDocument::noParent == SymbolDocument::noDeclaration);

int Language::getLastTokenIndex (const jam::Document::Element& element)
{
    return element.get<jam::Document::Tokens> (Id::nameTokens)->size() - 1;
}

std::pair<const jam::Document::Element*, int> Language::getElement (const jam::Document& document, int line, int column)
{
    const auto lineCount { static_cast<int> (document.getLineNumber (document.getSource().size())) };

    if (line <= lineCount) return document.getNameToken (document.getByteOffset (static_cast<uint32_t> (line), static_cast<uint32_t> (column)));

    return { nullptr, -1 };
}

jam::HashMap<const jam::Document::Element*, int> Language::addDeclarationEntries (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document) const
{
    jam::HashMap<const jam::Document::Element*, int> declarationIndices;

    for (const auto* child : document)
        child->applyFunctionRecursively ([this, &builder, fileIndex, &document, &declarationIndices] (const jam::Document::Element& element)
        {
            if (hasRole (element, jam::LanguageRole::declaration))
            {
                const auto* names { element.get<jam::Document::Tokens> (Id::nameTokens) };

                if (not names->isEmpty() and names->last().length() > 0)
                {
                    const auto& name { names->last() };

                    declarationIndices.try_emplace (&element, builder.addDeclaration (fileIndex,
                                                                                      static_cast<int32_t> (document.getLineNumber (name.offset())),
                                                                                      static_cast<int32_t> (document.getColumnNumber (name.offset())),
                                                                                      static_cast<int32_t> (name.length())));
                }
            }
        });

    return declarationIndices;
}

void Language::addDeclarations (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, std::string_view path) const
{
    const auto declarationIndices (addDeclarationEntries (builder, fileIndex, document));

    addNamedUses (builder, fileIndex, document, declarationIndices);
    addSyntacticSymbols (builder, fileIndex, document, path, declarationIndices);
    addLinkedSymbols (builder, fileIndex, document);

    const auto symbols { builder.getSymbols (fileIndex) };

    for (int symbolIndex { 0 }; symbolIndex < static_cast<int> (symbols.size()); ++symbolIndex)
    {
        const auto& record { symbols.at (static_cast<size_t> (symbolIndex)) };

        if (const auto [element, tokenIndex] { getElement (document, record.line, record.column) }; element != nullptr)
        {
            builder.setDeclaration (fileIndex, symbolIndex, getDeclarationIndex (*element, tokenIndex, record.role, declarationIndices));

            if (const auto name { document.getView (element->get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex)) }; (record.role & jam::LanguageRole::declaration) != 0 and not hasRole (*element, jam::LanguageRole::constructor) and tokenIndex == getLastTokenIndex (*element) and record.nameLength == static_cast<int32_t> (name.size()))
            {
                if (tokenIndex == 0 and getParentDeclaration (*element, declarationIndices) == nullptr)
                    builder.addName (fileIndex, symbolIndex, name);
                else
                    builder.addInnerName (name);
            }
        }
    }
}

void Language::addOutlines (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Array<const jam::Document::Element*>& declarations) const
{
    jam::HashMap<const jam::Document::Element*, int> declarationIndices;
    const auto outlines { builder.getOutlines (fileIndex) };
    const auto numOutlines { static_cast<int> (outlines.size()) };

    for (int outlineIndex { 0 }; outlineIndex < numOutlines; ++outlineIndex)
    {
        const auto& outline { outlines.at (static_cast<size_t> (outlineIndex)) };

        if (const auto [element, tokenIndex] { getElement (document, outline.line, outline.column) }; element != nullptr)
            declarationIndices.try_emplace (element, outlineIndex);
    }

    for (int declarationIndex { 0 }; declarationIndex < declarations.size(); ++declarationIndex)
        declarationIndices.try_emplace (declarations.at (declarationIndex), numOutlines + declarationIndex);

    for (const auto* declaration : declarations)
        addOutline (builder, fileIndex, document, *declaration, declarationIndices);
}

void Language::addSyntacticSymbols (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, std::string_view path, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const
{
    jam::Array<const jam::Document::Element*> declarations;
    jam::HashSet<const jam::Document::Element*> syntacticDeclarations;
    const auto isEnclosing { [&builder, fileIndex, &document, &declarationIndices] (const jam::Document::Element& element, int64_t symbol)
    {
        if (const auto* parent { getParentDeclaration (element, declarationIndices) }; parent != nullptr)
        {
            const auto records { getSymbols (builder, fileIndex, document, *parent) };

            return std::any_of (records.begin(), records.end(), [symbol] (const SymbolDocument::SymbolRecord& record)
            {
                return (record.role & jam::LanguageRole::declaration) != 0 and record.symbol == symbol;
            });
        }

        return false;
    } };
    const auto isCompiled { [&builder, fileIndex, &document, &isEnclosing] (const jam::Document::Element& element)
    {
        const auto records { getSymbols (builder, fileIndex, document, element) };

        return std::any_of (records.begin(), records.end(), [&element, &isEnclosing] (const SymbolDocument::SymbolRecord& record)
        {
            return (record.role & (jam::LanguageRole::declaration | jam::LanguageRole::call)) != 0 or not isEnclosing (element, record.symbol);
        });
    } };
    const auto isInBody { [] (const jam::Document::Element& element, const jam::Document::Element& parent)
    {
        const auto& name { element.get<jam::Document::Tokens> (Id::nameTokens)->last() };
        const auto& body { parent.get<jam::Document::Tokens> (Id::body)->at (0) };

        return body.offset() <= name.offset() and name.offset() < body.offset() + body.length();
    } };

    for (const auto* child : document)
        child->applyFunctionRecursively ([&declarations, &declarationIndices, &syntacticDeclarations, &isCompiled, &isInBody] (const jam::Document::Element& element)
        {
            if (declarationIndices.contains (&element) and not isCompiled (element))
            {
                const auto* parent { getParentDeclaration (element, declarationIndices) };

                if (parent == nullptr or syntacticDeclarations.contains (parent) or (isCompiled (*parent) and isInBody (element, *parent)))
                {
                    declarations.add (&element);
                    syntacticDeclarations.insert (&element);
                }
            }
        });

    if (not declarations.isEmpty())
    {
        jam::Array<const jam::Document::Element*> elements;

        for (const auto* declaration : declarations)
            if (not syntacticDeclarations.contains (getParentDeclaration (*declaration, declarationIndices)))
                declaration->applyFunctionRecursively ([&builder, fileIndex, &document, &elements] (const jam::Document::Element& element)
                {
                    if (getLinkedDeclaration (builder, fileIndex, document, element) == nullptr)
                        elements.add (&element);
                });

        for (const auto* element : elements)
            addRecords (builder, fileIndex, document, *element, path, declarationIndices);

        addOutlines (builder, fileIndex, document, declarations);
        builder.sortAndDeduplicate (fileIndex);
    }
}

void Language::addLinkedSymbols (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document) const
{
    const auto symbols { builder.getSymbols (fileIndex) };
    jam::Array<std::pair<const jam::Document::Element*, int>> uses;
    jam::HashSet<int64_t> declaredSymbols;

    for (const auto& record : symbols)
        if ((record.role & jam::LanguageRole::declaration) != 0)
            declaredSymbols.insert (record.symbol);

    for (const auto* child : document)
        child->applyFunctionRecursively ([this, &builder, fileIndex, &document, &symbols, &uses, &declaredSymbols] (const jam::Document::Element& element)
        {
            if (const auto* declared { getLinkedDeclaration (builder, fileIndex, document, element) }; declared != nullptr and hasRole (element, jam::LanguageRole::reference))
            {
                const auto records { getSymbols (builder, fileIndex, document, element) };
                const bool isUndeclared { std::none_of (records.begin(), records.end(), [&builder, fileIndex, declared, &declaredSymbols] (const SymbolDocument::SymbolRecord& record)
                {
                    return record.type != declared->type or declaredSymbols.contains (record.symbol) or builder.isDefinedOutside (fileIndex, record);
                }) };

                if (isUndeclared)
                    uses.add ({ &element, static_cast<int> (std::distance (symbols.begin(), declared)) });
            }
        });

    if (not uses.isEmpty())
    {
        for (const auto& [use, symbolIndex] : uses)
        {
            const auto& name { use->get<jam::Document::Tokens> (Id::nameTokens)->last() };
            const auto& record { builder.getSymbols (fileIndex).at (static_cast<size_t> (symbolIndex)) };

            builder.addSymbol (fileIndex,
                               record.symbol,
                               static_cast<int32_t> (document.getLineNumber (name.offset())),
                               static_cast<int32_t> (document.getColumnNumber (name.offset())),
                               static_cast<int32_t> (name.length()),
                               jam::LanguageRole::reference,
                               record.type,
                               record.hover,
                               nullptr,
                               0,
                               SymbolDocument::noDeclaration);
        }

        builder.sortAndDeduplicate (fileIndex);
    }
}

const jam::Document::Element* Language::getLinkedElement (const jam::Document::Element& element)
{
    if (element.isType<jam::Document::Elements> (Id::to))
    {
        const auto& targets { *element.get<jam::Document::Elements> (Id::to) };
        const auto position { element.get<jam::Document::Tokens> (Id::nameTokens)->last().offset() };
        const auto next { std::partition_point (targets.begin(), targets.end(), [position] (const jam::Document::Element* target)
        {
            return target->get<jam::Document::Tokens> (Id::nameTokens)->last().offset() < position;
        }) };

        if (next != targets.begin()) return *std::prev (next);
    }

    return nullptr;
}

const SymbolDocument::SymbolRecord* Language::getLinkedDeclaration (const SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element)
{
    if (const auto* linkedElement { getLinkedElement (element) }; linkedElement != nullptr)
    {
        const auto records { getSymbols (builder, fileIndex, document, *linkedElement) };
        const auto* declared { std::find_if (records.begin(), records.end(), [] (const SymbolDocument::SymbolRecord& record)
        {
            return (record.role & jam::LanguageRole::declaration) != 0;
        }) };

        if (declared != records.end()) return declared;
    }

    return nullptr;
}

void Language::addNamedUses (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const
{
    for (const auto* child : document)
        child->applyFunctionRecursively ([this, &builder, fileIndex, &document, &declarationIndices] (const jam::Document::Element& element)
        {
            if (hasRole (element, jam::LanguageRole::reference) and not element.isType<jam::Document::Elements> (Id::to) and not element.isType<bool> (Id::member))
            {
                const auto& names { *element.get<jam::Document::Tokens> (Id::nameTokens) };

                if (names.size() == 1 and names.last().length() > 0 and getSymbols (builder, fileIndex, document, element).empty())
                    builder.addNamedUse (fileIndex,
                                         document.getView (names.last()),
                                         static_cast<int32_t> (document.getLineNumber (names.last().offset())),
                                         static_cast<int32_t> (document.getColumnNumber (names.last().offset())),
                                         jam::LanguageRole::reference
                                             | (hasRole (element, jam::LanguageRole::call) ? jam::LanguageRole::call : 0)
                                             | (hasRole (element, jam::LanguageRole::base) ? jam::LanguageRole::base : 0),
                                         getParentIndex (element, declarationIndices));
            }
        });
}

jam::Span<const SymbolDocument::SymbolRecord> Language::getSymbols (const SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element)
{
    const auto& name { element.get<jam::Document::Tokens> (Id::nameTokens)->last() };

    return builder.getSymbols (fileIndex, static_cast<int32_t> (document.getLineNumber (name.offset())), static_cast<int32_t> (document.getColumnNumber (name.offset())));
}

std::unique_ptr<SymbolDocument> Language::getSymbols (const jam::Document& document, std::string_view path) const
{
    SymbolDocument::Builder builder;
    const auto fileIndex { builder.getOrCreateFile (path) };
    jam::Array<const jam::Document::Element*> declarations;
    const auto declarationIndices (addDeclarationEntries (builder, fileIndex, document));

    for (const auto* child : document)
        child->applyFunctionRecursively ([this, &builder, fileIndex, &document, path, &declarations, &declarationIndices] (const jam::Document::Element& element)
        {
            addRecords (builder, fileIndex, document, element, path, declarationIndices);

            if (hasRole (element, jam::LanguageRole::declaration) and getLastTokenIndex (element) >= 0)
                declarations.add (&element);
        });

    addOutlines (builder, fileIndex, document, declarations);
    builder.sortAndDeduplicate();
    builder.addUses (fileIndex);

    return builder.buildInMemory (0, 0, 0, hasIndex() ? SymbolDocument::Tier::syntactic : SymbolDocument::Tier::semantic);
}

std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> Language::getParsed (std::unique_ptr<jam::Document> document, std::string_view path) const
{
    std::unique_ptr<SymbolDocument> symbols;

    if (document != nullptr)
        symbols = getSymbols (*document, path);

    return { std::move (document), std::move (symbols) };
}

const jam::Document::Element* Language::getParentDeclaration (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices)
{
    for (const auto* ancestor { element.parent }; ancestor != nullptr and ancestor->parent != nullptr; ancestor = ancestor->parent)
    {
        if (declarationIndices.contains (ancestor))
            return ancestor;
    }

    return nullptr;
}

int Language::getParentIndex (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices)
{
    if (const auto* parent { getParentDeclaration (element, declarationIndices) }; parent != nullptr)
        return declarationIndices.at (parent);

    return SymbolDocument::noParent;
}

int Language::getDeclarationIndex (const jam::Document::Element& element, int tokenIndex, int role, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices)
{
    if ((role & jam::LanguageRole::declaration) == 0) return getParentIndex (element, declarationIndices);

    if (const auto entry { declarationIndices.find (&element) }; entry != declarationIndices.end() and tokenIndex == getLastTokenIndex (element))
    {
        const auto& [declaration, declarationIndex] { *entry };

        return declarationIndex;
    }

    return SymbolDocument::noDeclaration;
}
