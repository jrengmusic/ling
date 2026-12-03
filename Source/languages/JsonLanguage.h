/**
 * @file JsonLanguage.h
 * @brief Built-in JSON language parser and symbol document reader.
 */
#pragma once
#include <JuceHeader.h>
#include "../BuiltInLanguage.h"

/**
 * @class JsonLanguage
 * @brief Built-in language implementation for JSON source files.
 */
class JsonLanguage : public BuiltInLanguage<map::JsonElements, map::JsonTokenType>
{
public:
    using BuiltInLanguage<map::JsonElements, map::JsonTokenType>::BuiltInLanguage;

    /**
     * @brief Parses JSON text into a document tree and symbol document.
     * @param text  Source text to parse.
     * @param path  File path of the source document.
     * @return Parsed document and symbol document pair.
     */
    std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, const juce::String& path) const override;

    /**
     * @brief Restores a JSON document from serialized storage.
     * @param text    Original source text.
     * @param stored  Serialized document bytes.
     * @return Restored document.
     */
    std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JsonLanguage)
};
