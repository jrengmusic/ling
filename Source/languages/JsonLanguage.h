/**
 * @file JsonLanguage.h
 * @brief The language of JSON files.
 */
#pragma once
#include <jam.h>
#include "../BuiltInLanguage.h"

/**
 * @class JsonLanguage
 * @brief Gives the symbols of a JSON file, for an outline and a jump in a large file.
 *
 * Each key is a declaration. `map::JsonElements` states this, and `map::JsonTokenType` states the color of each token. It uses
 * `jam::JsonLanguageDocument` and not `jam::JsonDocument`, because an editor needs a tree with a range for each element.
 *
 * @code{.cpp}
 * const JsonLanguage json { "json" };
 * const auto [document, symbols] { json.parse (text, path) };
 * @endcode
 *
 * @see BuiltInLanguage
 */
class JsonLanguage : public BuiltInLanguage<map::JsonElements, map::JsonTokenType>
{
public:
    using BuiltInLanguage<map::JsonElements, map::JsonTokenType>::BuiltInLanguage;

    /**
     * @brief Parses a JSON file and collects its symbols.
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
    JAM_DECLARE_NON_COPYABLE (JsonLanguage)
};
