/**
 * @file XmlLanguage.h
 * @brief Built-in XML language parser and symbol document reader.
 */
#pragma once
#include <JuceHeader.h>
#include "../BuiltInLanguage.h"

/**
 * @class XmlLanguage
 * @brief Built-in language implementation for XML source files.
 */
class XmlLanguage : public BuiltInLanguage<map::XmlElements, map::XmlTokenType>
{
public:
    using BuiltInLanguage<map::XmlElements, map::XmlTokenType>::BuiltInLanguage;

    /**
     * @brief Parses XML text into a document tree and symbol document.
     * @param text  Source text to parse.
     * @param path  File path of the source document.
     * @return Parsed document and symbol document pair.
     */
    std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, const juce::String& path) const override;

    /**
     * @brief Restores an XML document from serialized storage.
     * @param text    Original source text.
     * @param stored  Serialized document bytes.
     * @return Restored document.
     */
    std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XmlLanguage)
};
