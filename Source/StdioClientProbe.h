/**
 * @file StdioClientProbe.h
 * @brief The conformance run of `jam::StdioClient`.
 */

#pragma once
#include <jam.h>
#include "generated/Generated.h"

#if LING_USING_SCHEMA
/**
 * @struct StdioClientProbe
 * @brief Starts real processes and counts what comes back, to prove that a pipe loses no byte and no exit code.
 *
 * The behavior of a pipe differs between the platforms, so the test has to run on each one. The rows of a manifest state
 * the commands, and a test compares the printed lines with a recorded result. Only the build
 * `cast cast/spell.md --schema` contains this code.
 *
 * @code{.cpp}
 * const auto manifest { jam::ConfigDocument::parse (file.loadFileAsString(), file.getFullPathName()) };
 *
 * StdioClientProbe::run (*manifest, file.getParentDirectory()); // prints "echo: bytes=6 exit=0"
 * @endcode
 */
struct StdioClientProbe
{
    /**
     * @brief Runs each row of the `Id::stdioClient` table, one after the other.
     *
     * A row has a name, a command, its arguments, the streams to read, and an optional input. The function writes the
     * input, waits for the end of the process, and prints `name: bytes=count exit=code`.
     *
     * @param manifest  Manifest with the table.
     * @param folder    Working folder of the processes.
     * @return Success. The printed lines are the result of the test.
     */
    static jam::Result run (const jam::MarkdownDocument& manifest, const jam::File& folder);
};
#endif
