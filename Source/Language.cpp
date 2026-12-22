#include "Language.h"

int Language::getLastTokenIndex (const jam::Document::Element& element)
{
    return element.get<jam::Document::Tokens> (Id::nameTokens)->size() - 1;
}

void Language::addOutlines (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Array<const jam::Document::Element*>& declarations) const
{
    jam::HashMap<const jam::Document::Element*, int> declarationIndices;

    for (int declarationIndex { 0 }; declarationIndex < declarations.size(); ++declarationIndex)
        declarationIndices.try_emplace (declarations.at (declarationIndex), declarationIndex);

    for (const auto* declaration : declarations)
        addOutline (builder, fileIndex, document, *declaration, declarationIndices);
}

int Language::getParentIndex (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices)
{
    for (const auto* ancestor { element.parent }; ancestor != nullptr and ancestor->parent != nullptr; ancestor = ancestor->parent)
    {
        if (const auto entry { declarationIndices.find (ancestor) }; entry != declarationIndices.end())
        {
            const auto& [declaration, declarationIndex] { *entry };

            return declarationIndex;
        }
    }

    return SymbolDocument::noParent;
}
