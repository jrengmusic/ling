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
 * `Manifest` runs the validator before it reads a table. After a result without an error, each alias has a value,
 * each required column exists and is not empty, and each daemon number is positive. The code after it reads the
 * cells with no test.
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
     * - `Id::index`: each `@alias` in a value or path column has a row in the index table.
     * - `Id::sourceGlob`: the root, source glob, layout glob and binary tables have their columns, and no required
     *   cell is empty.
     * - `Id::toolchain`: the table has the command and flag columns, and each ninja row states its folder with `-C`.
     * - `Id::daemon`: the timeout and the coalesce time are whole numbers greater than zero.
     *
     * A table that is not in the manifest has no failure, because each table is optional.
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

    /**
     * @brief Returns the value of one flag in the command of a toolchain row.
     *
     * ling runs no build. It reads the command of the user only to find the build folder.
     *
     * @code{.cpp}
     * Validator::getFlagValue ("-S . -B Builds/Debug -G Ninja", "-B"); // "Builds/Debug"
     * @endcode
     *
     * @param flags     Arguments of the command, with shell quotes.
     * @param flagName  Flag to find.
     * @return The argument after the flag, or an empty string when the flag is absent.
     */
    static jam::String getFlagValue (std::string_view flags, std::string_view flagName);

    /**
     * @brief Tells whether a lane has the build files that the index needs.
     *
     * The compiler flags of each unit come from `compile_commands.json`, and its headers from `.ninja_deps`. Both
     * exist only after a build. The check gives the user a plain message in place of an empty index.
     *
     * @param manifest           Manifest without failures.
     * @param project            Folder that the relative build folders start from.
     * @param toolchainArgument  Argument that the client gave. Empty when ling selected the lane.
     * @param selectedLane       Lane to test.
     * @return Success, or the cause: a lane that the manifest does not declare, a lane without a build, or a
     *         compiler database that is not JSON.
     */
    static jam::Result isValidBuild (const jam::MarkdownDocument& manifest, const jam::File& project, std::string_view toolchainArgument, std::string_view selectedLane);
};
