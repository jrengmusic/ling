/**
 * @file Validator.h
 * @brief The rules of a ling manifest.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"

/**
 * @struct Validator
 * @brief Finds the errors of a manifest one time, so that no reader has to test a cell.
 *
 * `Manifest` runs the validator before it reads any table. When `isValid()` succeeds, every `@alias` reference
 * resolves in `index`, every required core column exists and holds non-empty cells, `timeout` is a non-negative
 * integer, and `coalesce` is a positive integer. Consumers read validated cells directly without defensive checks.
 *
 * Each failure names the table, the row and the column, so the user can go to the cell. The result of a rule holds
 * all its failures and not only the first one.
 *
 * @code{.cpp}
 * const auto manifest { jam::MarkdownDocument::parse (text, file.getFullPathName()) };
 * const auto result { Validator {}.isValid (*manifest) };
 *
 * if (result.failed())
 *     model.setMessage (result.getErrorMessage());
 * @endcode
 */
struct Validator : jam::MarkdownValidator
{
    /**
     * @brief Adds the rules of a ling manifest to the rules of a markdown document.
     *
     * - `Id::index`: every cell starting with `@` in any non-index table has a matching symbol row in `index`.
     * - `Id::sourceGlob`: `root` (`name`, `value`), `sourceGlob` (`path`, `extension`), `layoutGlob` (`value`), and
     *   `binary` (`value`) declare their required columns and contain no empty required cell.
     * - `Id::toolchain`: every `toolchain` table declares `command` and `flag` columns; build-tool flag semantics
     *   belong to the owning language library.
     * - `Id::daemon`: `timeout` is an integer `>= 0` (`0` stops an idle workspace immediately) and `coalesce` is an
     *   integer `>= 1`.
     *
     * Every core table is optional, and custom language tables pass through for plugin-side validation via `Id::config`.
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
