/**
 * @file SchemaSuite.h
 * @brief The conformance run of the JSON Schema validator.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"

#if LING_USING_SCHEMA
/**
 * @struct SchemaSuite
 * @brief Proves that `jam::JsonSchema` follows JSON Schema 2020-12, with the public test suite of the standard.
 *
 * The MCP server of ling checks each tool call against a schema, so an error in the validator would reject a correct call.
 * Only the build `cast cast/spell.md --schema` contains this code. A product build does not need it.
 *
 * The suite covers all drafts of the standard. The run leaves out each case that is not for draft 2020-12, and each case
 * that needs a format assertion, which the standard makes optional.
 *
 * @code{.cpp}
 * const auto result { SchemaSuite::run (folder) };
 *
 * return result.wasOk() ? EXIT_SUCCESS : EXIT_FAILURE;
 * @endcode
 */
struct SchemaSuite
{
    /**
     * @brief Runs each file of the suite, and prints one line for each failure.
     *
     * The files run in sorted order, so two runs print the same lines.
     *
     * @param folder  Folder with the `.json` files of the suite.
     * @return Success, or a failure with the number of tests that failed.
     */
    static jam::Result run (const jam::File& folder);

private:
    /**
     * @brief Runs one case with a new set of schemas, so that no case can change the next one.
     *
     * @param fileName   Name of the file, for the output.
     * @param fileText   Text of the file.
     * @param caseIndex  Index of the case in the file.
     * @return Number of tests that failed.
     */
    static int runCase (std::string_view fileName, std::string_view fileText, int caseIndex);

    /**
     * @brief Validates each data instance in a test case against the compiled case schema.
     *
     * @param schemas     Schema registry holding the case schema and any external schemas.
     * @param document    Parsed JSON document of the suite file.
     * @param fileName    Suite file name used in failure output.
     * @param caseParent  Parent element owning `caseToken`.
     * @param caseToken   Token pointing to the test case object.
     * @return Number of failing test assertions in this case.
     */
    static int runTests (const jam::JsonSchema& schemas, const jam::JsonDocument& document, std::string_view fileName, const jam::Document::Element& caseParent, const jam::Document::Token& caseToken);

    /**
     * @brief Prints one formatted failure line to stdout for a mismatched test assertion.
     *
     * @param fileName         Suite file name.
     * @param document         Parsed JSON document holding the description tokens.
     * @param caseDescription  Token of the enclosing test case description.
     * @param testDescription  Token of the failing test description.
     */
    static void printFailure (std::string_view fileName, const jam::JsonDocument& document, const jam::Document::Token& caseDescription, const jam::Document::Token& testDescription);

    /**
     * @brief Appends a `/` segment for `member` onto `parentPointer`.
     *
     * @param parentPointer  Base JSON Pointer string (empty for root).
     * @param member         Escaped member name or array index segment.
     * @return Combined JSON Pointer string.
     */
    static jam::String getPointer (std::string_view parentPointer, std::string_view member);

    /**
     * @brief Tells whether `testCase` applies to draft 2020-12 without format assertions.
     *
     * Skips cases tagged `"format-assertion"` or marked incompatible with draft 2020.
     *
     * @param suite     Parsed JSON document of the test suite.
     * @param testCase  Test case object element to inspect.
     * @return `true` when the case should execute.
     */
    static bool isApplicable (const jam::JsonDocument& suite, const jam::Document::Element& testCase);

    /**
     * @brief Evaluates comma-separated draft version constraints against draft 2020.
     *
     * @param constraints  Constraint list such as `2019,<=2020` or `=2020`.
     * @return `true` when version 2020 satisfies `constraints`.
     */
    static bool isCompatible (std::string_view constraints);
};
#endif
