/**
 * @file HtmlLanguage.h
 * @brief The language of web pages.
 */
#pragma once
#include <jam.h>
#include "../BuiltInLanguage.h"

/**
 * @class HtmlLanguage
 * @brief Gives the symbols of a web page, and follows a link to an anchor in the same or another page.
 *
 * The tag and the `id` value of an element are declarations, and the `href` value is a reference. `map::HtmlElements` states
 * this, and `map::HtmlTokenType` states the color of each token.
 *
 * @code{.cpp}
 * const HtmlLanguage html { "html" };
 * const auto [document, symbols] { html.parse (text, path) };
 * @endcode
 *
 * @see BuiltInLanguage
 */
class HtmlLanguage : public BuiltInLanguage<map::HtmlElements, map::HtmlTokenType>
{
public:
    using BuiltInLanguage<map::HtmlElements, map::HtmlTokenType>::BuiltInLanguage;

    /**
     * @brief Parses a web page and collects its symbols.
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

protected:
    /**
     * @brief Gives a link the symbol number of its target.
     *
     * @param path  Full path of the file that holds the token.
     * @param name  Tag name, value of `id`, or target of a link.
     * @param role  Roles of the token.
     * @return Symbol number.
     *
     * @see BuiltInLanguage::getLinkSymbol()
     */
    int64_t getSymbol (std::string_view path, std::string_view name, int role) const override;

private:
    JAM_DECLARE_NON_COPYABLE (HtmlLanguage)
};
