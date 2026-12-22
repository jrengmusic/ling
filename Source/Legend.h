/**
 * @file Legend.h
 * @brief The names of the semantic tokens that ling sends to an editor.
 */

#pragma once
#include <jam.h>

/**
 * @class Legend
 * @brief Gives all languages one list of token types, because LSP lets a server state only one.
 *
 * An editor gets the list in the reply to its first request. After that, a token refers to a type by its index. The types
 * of LSP come first, and each language adds the names that LSP does not have. A name that two languages use is in the list
 * one time, so an editor needs one color rule for it.
 *
 * The first call builds each list. The order depends only on the tables in the source, so an index has the same meaning in
 * the relay and in the daemon, which are two processes of the same build.
 *
 * @code{.cpp}
 * const auto type { Legend::getTypeIndex ("function") };
 * const auto modifiers { Legend::getModifierBit ("declaration") | Legend::getModifierBit ("static") };
 * @endcode
 */
class Legend
{
public:
    /**
     * @brief Returns the token types, for the capabilities of the server.
     *
     * @return Names. The position of a name is its number in a token.
     */
    static const jam::Strings& getTypes();

    /**
     * @brief Returns the token modifiers, for the capabilities of the server.
     *
     * @return Names. The position of a name is its bit in a token.
     */
    static const jam::Strings& getModifiers();

    /**
     * @brief Returns the number of a token type.
     *
     * @param name  Name in `getTypes()`. Another name is an error in a language table, and the function asserts.
     * @return Index in `getTypes()`.
     */
    static int getTypeIndex (std::string_view name);

    /**
     * @brief Returns the bit of a token modifier. Join bits with `|`.
     *
     * @param name  Name in `getModifiers()`. Another name is an error in a language table, and the function asserts.
     * @return A number with one bit set.
     */
    static int getModifierBit (std::string_view name);

private:
    /**
     * @brief Adds each name that the list does not have.
     *
     * @param names       List to extend.
     * @param tokenNames  Names of one table.
     */
    static void addNames (jam::Strings& names, const jam::Bimap<int>& tokenNames);
};
