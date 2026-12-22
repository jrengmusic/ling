/**
 * @file XmlLanguage.h
 * @brief The language of XML files.
 */
#pragma once
#include <jam.h>
#include "../BuiltInLanguage.h"

/**
 * @class XmlLanguage
 * @brief Gives the elements of an XML file as symbols, for an outline and a jump in a large file.
 *
 * The tag and the `id` value of an element are declarations. `map::XmlElements` states this, and `map::XmlTokenType`
 * states the color of each token.
 *
 * @code{.cpp}
 * const XmlLanguage xml { "xml" };
 * const auto [document, symbols] { xml.parse (text, path) };
 * @endcode
 *
 * @see BuiltInLanguage
 */
class XmlLanguage : public BuiltInLanguage<map::XmlElements, map::XmlTokenType>
{
public:
    using BuiltInLanguage<map::XmlElements, map::XmlTokenType>::BuiltInLanguage;

    /**
     * @brief Parses an XML file and collects its symbols.
     *
     * @param text  Text of the file, in UTF-8.
     * @param path  Full path of the file.
     * @return Syntax tree and symbols, or two `nullptr` when the text cannot be parsed.
     */
    std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, std::string_view path) const override;

    /**
     * @brief Builds the syntax tree from a swap file.
     *
     * @param text    Text of the file, in UTF-8. The tree points into it.
     * @param stored  Bytes of the swap file.
     * @return The syntax tree, or `nullptr` when the bytes are not valid.
     */
    std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const override;

private:
    JAM_DECLARE_NON_COPYABLE (XmlLanguage)
};
