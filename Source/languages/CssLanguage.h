/**
 * @file CssLanguage.h
 * @brief The language of style sheets.
 */
#pragma once
#include <jam.h>
#include "../BuiltInLanguage.h"

/**
 * @class CssLanguage
 * @brief Gives the symbols of a style sheet, with the parser that JAM also uses to paint.
 *
 * Each selector is a declaration. `map::CssElements` states this, and `map::CssTokenType` states the color of each token.
 *
 * @code{.cpp}
 * const CssLanguage css { "css" };
 * const auto [document, symbols] { css.parse (text, path) };
 * @endcode
 *
 * @see BuiltInLanguage
 */
class CssLanguage : public BuiltInLanguage<map::CssElements, map::CssTokenType>
{
public:
    using BuiltInLanguage<map::CssElements, map::CssTokenType>::BuiltInLanguage;

    /**
     * @brief Parses a style sheet and collects its symbols.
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
    JAM_DECLARE_NON_COPYABLE (CssLanguage)
};
