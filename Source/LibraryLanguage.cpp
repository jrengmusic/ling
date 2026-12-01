#include "LibraryLanguage.h"
#include "Legend.h"

LibraryLanguage::LibraryLanguage (std::shared_ptr<const jam::LanguageLibrary> libraryToUse)
    : library (std::move (libraryToUse))
{
}

std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> LibraryLanguage::parse (std::string_view text, const juce::String& path) const
{
    auto document { jam::LanguageDocument::parse (text, library) };
    std::unique_ptr<SymbolDocument> symbols;

    if (document != nullptr)
        symbols = getSymbols (*document, path);

    return { std::move (document), std::move (symbols) };
}

juce::Result LibraryLanguage::isValid (std::string_view text) const
{
    return jam::LanguageDocument::isValid (text, library);
}

std::unique_ptr<jam::Document> LibraryLanguage::read (std::string_view text, std::string_view stored) const
{
    return jam::LanguageDocument::read (text, stored, library);
}

int LibraryLanguage::index (const char* const* arguments, int argumentCount, const char* directory, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const jam::LanguageCallbacks& callbacks) const
{
    return library->index (arguments, argumentCount, directory, bufferPaths, bufferTexts, bufferCount, callbacks);
}

bool LibraryLanguage::hasIndex() const
{
    return true;
}

int LibraryLanguage::addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char* cacheDirectory, const jam::LanguageCallbacks& callbacks) const
{
    return library->addUnits (arguments, argumentCounts, rowCount, directory, cacheDirectory, callbacks);
}

bool LibraryLanguage::hasRole (const jam::Document::Element& element, int role) const
{
    return library->hasRole (*element.get<int> (Id::type), role);
}

int LibraryLanguage::getSymbolType (const jam::Document::Element& element) const
{
    return library->getSymbolType (*element.get<int> (Id::type));
}

int LibraryLanguage::getSemanticType (int tokenType) const
{
    return Legend::getTypeIndex (library->semanticTokenTypes.at (library->getSemanticType (tokenType)));
}

int LibraryLanguage::getSemanticModifiers (int tokenType) const
{
    const auto libraryModifiers { library->getSemanticModifiers (tokenType) };
    int serverModifiers { 0 };

    for (int modifierIndex { 0 }; modifierIndex < library->semanticTokenModifiers.size(); ++modifierIndex)
        if ((libraryModifiers & (1 << modifierIndex)) != 0)
            serverModifiers |= Legend::getModifierBit (library->semanticTokenModifiers.at (modifierIndex));

    return serverModifiers;
}

int LibraryLanguage::getCompletionType (int tokenType) const
{
    return library->getCompletionType (tokenType);
}

jam::Strings LibraryLanguage::getCounterparts (const juce::String& extension) const
{
    if (const auto pairing { library->counterparts.find (extension) }; pairing != library->counterparts.end())
    {
        const auto& [pairedExtension, extensions] { *pairing };
        return extensions;
    }

    return {};
}

juce::int64 LibraryLanguage::getSyntacticSymbol (SyntacticGroup group, std::string_view name) noexcept
{
    return static_cast<juce::int64> (jam::Wyhash::fold (static_cast<std::uint64_t> (group), jam::Wyhash::hashBytes (name.data(), name.size())));
}

void LibraryLanguage::addRecords (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element) const
{
    const auto* names { element.get<jam::Document::Tokens> (Id::nameTokens) };

    if (names != nullptr and not names->isEmpty())
    {
        const auto tokenType { *element.get<int> (Id::type) };
        const bool isDeclaration { library->hasRole (tokenType, jam::LanguageRole::declaration) };
        const bool isReference { library->hasRole (tokenType, jam::LanguageRole::reference) };

        if (isDeclaration or isReference)
        {
            const auto lastIndex { names->size() - 1 };
            const auto* body { element.get<jam::Document::Tokens> (Id::body) };
            const bool hasBody { body != nullptr and not body->isEmpty() and body->at (0).length() > 0 };

            for (int tokenIndex { 0 }; tokenIndex < names->size(); ++tokenIndex)
            {
                const auto& token { names->at (tokenIndex) };

                if (token.length() > 0)
                {
                    const bool isLeaf { tokenIndex == lastIndex };
                    const auto group { isLeaf and (isDeclaration ? library->hasRole (tokenType, jam::LanguageRole::function)
                                                                 : library->hasRole (tokenType, jam::LanguageRole::call))
                                           ? SyntacticGroup::callable
                                           : SyntacticGroup::symbol };
                    const auto role { not isLeaf ? static_cast<int> (jam::LanguageRole::reference)
                                                 : isDeclaration ? (jam::LanguageRole::declaration | (hasBody ? jam::LanguageRole::definition : 0))
                                                                 : (jam::LanguageRole::reference
                                                                    | (library->hasRole (tokenType, jam::LanguageRole::call) ? jam::LanguageRole::call : 0)
                                                                    | (library->hasRole (tokenType, jam::LanguageRole::base) ? jam::LanguageRole::base : 0)) };

                    builder.addSymbol (fileIndex,
                                       getSyntacticSymbol (group, document.getView (token)),
                                       static_cast<int32_t> (document.getLineNumber (token.offset())),
                                       static_cast<int32_t> (document.getColumnNumber (token.offset())),
                                       static_cast<int32_t> (token.length()),
                                       role,
                                       tokenType,
                                       jam::LanguageCallbacks::noHover,
                                       nullptr,
                                       0);
                }
            }
        }
    }
}

void LibraryLanguage::addOutlines (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Array<const jam::Document::Element*>& declarations) const
{
    jam::HashMap<const jam::Document::Element*, int> declarationIndices;

    for (int declarationIndex { 0 }; declarationIndex < declarations.size(); ++declarationIndex)
        declarationIndices.try_emplace (declarations.at (declarationIndex), declarationIndex);

    for (const auto* declaration : declarations)
        addOutline (builder, fileIndex, document, *declaration, declarationIndices);
}

void LibraryLanguage::addOutline (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const
{
    const auto* names { element.get<jam::Document::Tokens> (Id::nameTokens) };
    const auto* ranges { element.get<jam::Document::Tokens> (Id::range) };

    if (names != nullptr and not names->isEmpty() and ranges != nullptr and not ranges->isEmpty())
    {
        const auto& name { names->last() };
        const auto& first { names->first() };
        const auto& range { ranges->at (0) };
        const auto rangeEnd { range.offset() + range.length() };
        const auto qualifierLength { static_cast<int32_t> (name.offset() - first.offset()) };

        builder.addOutline (fileIndex,
                            static_cast<int32_t> (document.getLineNumber (name.offset())),
                            static_cast<int32_t> (document.getColumnNumber (name.offset())),
                            static_cast<int32_t> (document.getLineNumber (rangeEnd)),
                            static_cast<int32_t> (document.getColumnNumber (rangeEnd)),
                            static_cast<int32_t> (name.length()),
                            qualifierLength,
                            getSymbolType (element),
                            getParentIndex (element, declarationIndices));
    }
}

int LibraryLanguage::getParentIndex (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices)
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

std::unique_ptr<SymbolDocument> LibraryLanguage::getSymbols (const jam::Document& document, const juce::String& path) const
{
    SymbolDocument::Builder builder;
    const auto fileIndex { builder.getOrCreateFile (jam::Strings::getView (path)) };
    jam::Array<const jam::Document::Element*> declarations;

    for (const auto* child : document)
        child->applyFunctionRecursively ([this, &builder, fileIndex, &document, &declarations] (const jam::Document::Element& element)
        {
            addRecords (builder, fileIndex, document, element);

            if (hasRole (element, jam::LanguageRole::declaration))
                declarations.add (&element);
        });

    addOutlines (builder, fileIndex, document, declarations);
    builder.sortAndDeduplicate();

    return builder.buildInMemory (0, 0, 0, SymbolDocument::Tier::syntactic);
}
