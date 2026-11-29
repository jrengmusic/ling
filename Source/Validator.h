#pragma once
#include <JuceHeader.h>
#include "generated/Generated.h"

/**
 * @struct Validator
 * @brief The validator of a LING manifest: markdown, index aliases, pattern tables, toolchain rules, daemon settings, and build readiness.
 *
 * Enforces all manifest and build-lane contracts once at the boundary so downstream consumers
 * can trust validated state without defensive checks.
 */
struct Validator : jam::MarkdownValidator
{
    /**
     * @brief Adds all manifest validation rules to @p rules.
     *
     * Validates markdown structure, @c \@alias references against the index table, required
     * pattern-table columns and non-empty cells, toolchain columns and @c ninja @c -C flags,
     * and positive canonical decimal integers for daemon @c timeout, @c threads, and @c coalesce.
     *
     * @param rules  The rule set that receives the entries.
     */
    static void addRules (Rules& rules);

    /**
     * @brief Returns the rule set, built once on first use.
     *
     * @return The rule set of the manifest validator.
     */
    const Rules& getRules() const override;

    /**
     * @brief Extracts the argument token immediately following @p flagName in @p flags.
     *
     * @param flags     Shell-quoted command flag string.
     * @param flagName  Flag token to locate (such as @c -B or @c -C).
     * @return The following argument value, or an empty string when @p flagName is absent.
     */
    static juce::String getFlagValue (const juce::String& flags, const juce::String& flagName);

    /**
     * @brief Validates explicit toolchain lane declaration and build readiness (compile_commands.json and .ninja_deps) for @p selectedLane.
     *
     * @param manifest           Parsed manifest markdown document.
     * @param project            Project root directory used to resolve relative build folders.
     * @param toolchainArgument  Explicit --\<word\> argument passed by the client, or empty for automatic lane selection.
     * @param selectedLane       Effective lane selected for indexing.
     * @return juce::Result::ok() when the lane is declared and built, or a plain-language failure.
     */
    static juce::Result isValidBuild (const jam::MarkdownDocument& manifest, const juce::File& project, const juce::String& toolchainArgument, const juce::String& selectedLane);
};
