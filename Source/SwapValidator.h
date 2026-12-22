/**
 * @file SwapValidator.h
 * @brief The check of a syntax tree from a swap file.
 */

#pragma once
#include <jam.h>
#include "generated/Generated.h"

/**
 * @struct SwapValidator
 * @brief Rejects a swap file that this version of ling did not write.
 *
 * A swap file stays on the disk after an update of ling, and the layout of a tree can change between two versions. The
 * check runs before the first use of the tree. After it, a reader can get the stamps of the root without a test.
 *
 * It does not compare the hashes. `Index::readSwapFile()` does that, because only the caller knows the expected values.
 *
 * @code{.cpp}
 * auto document { jam::Document::getValid (language->read (text, bytes), SwapValidator {}) };
 *
 * if (document == nullptr)
 *     parseAgain (text);
 * @endcode
 */
struct SwapValidator : jam::Document::Validator
{
    /**
     * @brief Adds the rules for the root of the tree.
     *
     * The version must be the version of ling, and the source hash, the language hash and the family must exist.
     *
     * @param rules  Rule set that receives the rules.
     */
    static void addRules (Rules& rules);

    /**
     * @brief Returns the rules, which the first call builds.
     *
     * @return Rule set that all validators share.
     */
    const Rules& getRules() const override;
};
