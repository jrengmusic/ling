/**
 * @file CssLanguage.h
 * @brief Built-in CSS language parser and symbol document reader.
 */
#pragma once
#include <JuceHeader.h>
#include "../BuiltInLanguage.h"

/**
 * @class CssLanguage
 * @brief Built-in language implementation for CSS source files.
 */
class CssLanguage : public BuiltInLanguage<map::CssElements, map::CssTokenType>
{
public:
    using BuiltInLanguage<map::CssElements, map::CssTokenType>::BuiltInLanguage;

    /**
     * @brief Parses CSS text into a document tree and symbol document.
     * @param text  Source text to parse.
     * @param path  File path of the source document.
     * @return Parsed document and symbol document pair.
     */
    std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, const juce::String& path) const override;

    /**
     * @brief Restores a CSS document from serialized storage.
     * @param text    Original source text.
     * @param stored  Serialized document bytes.
     * @return Restored document.
     */
    std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CssLanguage)
};
