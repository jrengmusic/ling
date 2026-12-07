#include "MarkdownLanguage.h"

std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> MarkdownLanguage::parse (std::string_view text, const jam::String& path) const
{
    return getParsed (jam::MarkdownDocument::parse (text, path), path);
}

std::unique_ptr<jam::Document> MarkdownLanguage::read (std::string_view text, std::string_view stored) const
{
    return jam::MarkdownDocument::read (text, stored);
}

juce::int64 MarkdownLanguage::getSymbol (const juce::File& file, std::string_view name, int role) const
{
    static constexpr const char* anchorSeparator { "#" };

    if ((role & jam::LanguageRole::reference) != 0)
    {
        const jam::String destination { name };
        const jam::String target { destination.upTo (anchorSeparator, false) };
        const jam::String anchor { destination.from (anchorSeparator, false) };

        return getSymbolHash (target.isEmpty() ? file : file.getParentDirectory().getChildFile (target.toJuceString()), anchor);
    }

    return BuiltInLanguage::getSymbol (file, name, role);
}
