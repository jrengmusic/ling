/**
 * @file MermaidLanguage.h
 * @brief The language of mermaid diagrams.
 */
#pragma once
#include <jam.h>
#include "../BuiltInLanguage.h"

/**
 * @class MermaidLanguage
 * @brief Gives the symbols of a mermaid diagram, so that a jump goes from a use of a shape to its declaration.
 *
 * A shape declares its id, and an arrow refers to the ids of its two ends. `map::MermaidElements` states this, and
 * `map::MermaidTokenType` states the color of each token.
 *
 * @code{.cpp}
 * const MermaidLanguage mermaid { "mmd" };
 * const auto [document, symbols] { mermaid.parse (text, path) };
 * @endcode
 *
 * @see BuiltInLanguage
 */
class MermaidLanguage : public BuiltInLanguage<map::MermaidElements, map::MermaidTokenType>
{
public:
    using BuiltInLanguage<map::MermaidElements, map::MermaidTokenType>::BuiltInLanguage;

    /**
     * @brief Parses a mermaid diagram and collects its symbols.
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
    JAM_DECLARE_NON_COPYABLE (MermaidLanguage)
};
