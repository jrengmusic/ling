/**
 * @file MarkdownLanguage.h
 * @brief The language of markdown files.
 */
#pragma once
#include <jam.h>
#include "../BuiltInLanguage.h"

/**
 * @class MarkdownLanguage
 * @brief Gives the headings of a markdown file, and follows a link to a heading in the same or another file.
 *
 * A heading is a declaration, and a link is a reference. `map::MarkdownElements` states this, and
 * `map::DocumentTokenType` states the color of each token.
 *
 * @code{.cpp}
 * const MarkdownLanguage markdown { "md" };
 * const auto [document, symbols] { markdown.parse (text, path) };
 * @endcode
 *
 * @see BuiltInLanguage
 */
class MarkdownLanguage : public BuiltInLanguage<map::MarkdownElements, map::DocumentTokenType>
{
public:
    using BuiltInLanguage<map::MarkdownElements, map::DocumentTokenType>::BuiltInLanguage;

    /**
     * @brief Parses a markdown file and collects its symbols.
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
     * @brief Gives a link the symbol number of its target heading.
     *
     * @param path  Full path of the file that holds the token.
     * @param name  Text of a heading, or target of a link.
     * @param role  Roles of the token.
     * @return Symbol number.
     *
     * @see BuiltInLanguage::getLinkSymbol()
     */
    int64_t getSymbol (std::string_view path, std::string_view name, int role) const override;

private:
    JAM_DECLARE_NON_COPYABLE (MarkdownLanguage)
};
