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

std::pair<const jam::Document::Element*, int> Language::getElement (const jam::Document& document, const SymbolDocument::SymbolRecord& record)
{
    const auto [element, tokenIndex] { getElement (document, record.line, record.column) };

    if (element == nullptr and record.nameLength > 1)
        return getElement (document, record.line, record.column + record.nameLength - 1);

    return { element, tokenIndex };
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

    addSyntacticSymbols (builder, fileIndex, document, path, declarationIndices);

    const auto symbols { builder.getSymbols (fileIndex) };

    for (int symbolIndex { 0 }; symbolIndex < static_cast<int> (symbols.size()); ++symbolIndex)
    {
        const auto& record { symbols.at (static_cast<size_t> (symbolIndex)) };

        if (const auto [element, tokenIndex] { getElement (document, record) }; element != nullptr)
            builder.setDeclaration (fileIndex, symbolIndex, getDeclarationIndex (*element, tokenIndex, record.role, declarationIndices));
    }

    builder.addUses (fileIndex);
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
    const auto isCompiled { [&builder, fileIndex, &document] (const jam::Document::Element& element)
    {
        const auto& name { element.get<jam::Document::Tokens> (Id::nameTokens)->last() };

        return builder.hasSymbol (fileIndex, static_cast<int32_t> (document.getLineNumber (name.offset())), static_cast<int32_t> (document.getColumnNumber (name.offset())));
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
        for (const auto* declaration : declarations)
            declaration->applyFunctionRecursively ([this, &builder, fileIndex, &document, path, &declarationIndices] (const jam::Document::Element& element)
            {
                addRecords (builder, fileIndex, document, element, path, declarationIndices);
            });

        addOutlines (builder, fileIndex, document, declarations);
        builder.sortAndDeduplicate (fileIndex);
    }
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
