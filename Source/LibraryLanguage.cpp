#include "LibraryLanguage.h"
#include "Legend.h"

LibraryLanguage::LibraryLanguage (std::shared_ptr<const jam::LanguageLibrary> libraryToUse)
    : library { std::move (libraryToUse) }
{
}

std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> LibraryLanguage::parse (std::string_view text, std::string_view path) const
{
    return getParsed (jam::LanguageDocument::parse (text, library), path);
}

jam::Result LibraryLanguage::isValid (std::string_view text) const
{
    return jam::LanguageDocument::isValid (text, library);
}

std::unique_ptr<jam::Document> LibraryLanguage::read (std::string_view text, std::string_view stored) const
{
    return jam::LanguageDocument::read (text, stored, library);
}

int LibraryLanguage::index (const char* const* arguments, int argumentCount, const char* directory, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const char* const* configArguments, const int* configCounts, int configRowCount, const jam::LanguageCallbacks& callbacks) const
{
    return library->index (arguments, argumentCount, directory, bufferPaths, bufferTexts, bufferCount, configArguments, configCounts, configRowCount, callbacks);
}

bool LibraryLanguage::hasIndex() const
{
    return true;
}

int LibraryLanguage::addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char* cacheDirectory, const char* toolchainArgument, const char* configDirectory, const char* const* roots, int numRoots, const char* const* configArguments, const int* configCounts, int configRowCount, const jam::LanguageCallbacks& callbacks) const
{
    return library->addUnits (arguments, argumentCounts, rowCount, directory, cacheDirectory, toolchainArgument, configDirectory, roots, numRoots, configArguments, configCounts, configRowCount, callbacks);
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

jam::Strings LibraryLanguage::getCounterparts (std::string_view extension) const
{
    if (const auto pairing { library->counterparts.find (extension) }; pairing != library->counterparts.end())
    {
        const auto& [pairedExtension, extensions] { *pairing };
        return extensions;
    }

    return {};
}

int64_t LibraryLanguage::getSyntacticSymbol (SyntacticGroup group, std::string_view name) noexcept
{
    return static_cast<int64_t> (jam::Wyhash::fold (static_cast<std::uint64_t> (group), jam::Wyhash::hashBytes (name.data(), name.size())));
}

static int getTokenRole (const jam::LanguageLibrary& library, int tokenType, bool isLeaf, bool isDeclaration, bool hasBody)
{
    if (not isLeaf)
        return jam::LanguageRole::reference;

    if (isDeclaration)
        return jam::LanguageRole::declaration | (hasBody ? jam::LanguageRole::definition : 0);

    return jam::LanguageRole::reference
           | (library.hasRole (tokenType, jam::LanguageRole::call) ? jam::LanguageRole::call : 0)
           | (library.hasRole (tokenType, jam::LanguageRole::base) ? jam::LanguageRole::base : 0);
}

void LibraryLanguage::addRecords (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, std::string_view, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const
{
    const auto* names { element.get<jam::Document::Tokens> (Id::nameTokens) };
    const auto tokenType { *element.get<int> (Id::type) };
    const bool isDeclaration { library->hasRole (tokenType, jam::LanguageRole::declaration) };
    const bool isReference { library->hasRole (tokenType, jam::LanguageRole::reference) };

    if (isDeclaration or isReference)
    {
        const auto lastIndex { getLastTokenIndex (element) };
        const bool hasBody { element.get<jam::Document::Tokens> (Id::body)->at (0).length() > 0 };
        const auto* linkedElement { isDeclaration ? nullptr : getLinkedElement (element) };
        const bool isCallable { linkedElement != nullptr ? library->hasRole (*linkedElement->get<int> (Id::type), jam::LanguageRole::function)
                                                         : library->hasRole (tokenType, isDeclaration ? jam::LanguageRole::function : jam::LanguageRole::call) };

        for (int tokenIndex { 0 }; tokenIndex < names->size(); ++tokenIndex)
        {
            const auto& token { names->at (tokenIndex) };

            if (token.length() > 0)
            {
                const bool isLeaf { tokenIndex == lastIndex };
                const auto group { isLeaf and isCallable ? SyntacticGroup::callable : SyntacticGroup::symbol };
                const auto role { getTokenRole (*library, tokenType, isLeaf, isDeclaration, hasBody) };

                builder.addSymbol (fileIndex,
                                   getSyntacticSymbol (group, document.getView (token)),
                                   static_cast<int32_t> (document.getLineNumber (token.offset())),
                                   static_cast<int32_t> (document.getColumnNumber (token.offset())),
                                   static_cast<int32_t> (token.length()),
                                   role,
                                   tokenType,
                                   jam::LanguageCallbacks::noHover,
                                   nullptr,
                                   0,
                                   getDeclarationIndex (element, tokenIndex, role, declarationIndices));
            }
        }
    }
}

void LibraryLanguage::addOutline (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const
{
    const auto* names { element.get<jam::Document::Tokens> (Id::nameTokens) };
    const auto* ranges { element.get<jam::Document::Tokens> (Id::range) };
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
