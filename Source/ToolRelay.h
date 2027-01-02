/**
 * @file ToolRelay.h
 * @brief The MCP server of ling.
 */

#pragma once
#include "ToolClient.h"
#include "Query.h"

/**
 * @class ToolRelay
 * @brief Lets an agent ask the daemon through MCP tools over stdin and stdout.
 *
 * It serves `ling --mcp <manifest>`. The list of tools and the usage text come from `tools.json`, which `cast`
 * generates from the help document, so the tools and the help cannot differ.
 *
 * An agent works in more than one project in one session. The relay finds the manifest for each call: it walks up
 * from the folder of the file until it finds one. A query names no file, so it goes to the manifest of the
 * command line. Each project gets its own `ToolClient` on the first call.
 *
 * @code{.cpp}
 * toolRelay = std::make_unique<ToolRelay> (model, manifestFile, "project-info.md", toolchainArgument);
 * toolRelay->start();
 * @endcode
 *
 * @see Relay for the same service over LSP.
 */
class ToolRelay
{
public:
    /**
     * @brief Creates the MCP server and connects each tool to a daemon operation.
     *
     * The end of stdin quits the process with success. A cancel goes to every client, because a cancel names only
     * the call and not the project.
     *
     * @param newModel              Model that all clients share.
     * @param newManifestFile       Manifest of the command line. It serves each call for which no nearer manifest exists.
     * @param newManifestName       File name of a manifest, for the search in the parent folders.
     * @param newToolchainArgument  Toolchain argument for all clients. Empty when the command line gives none.
     */
    ToolRelay (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newManifestName, std::string_view newToolchainArgument);

    /**
     * @brief Connects to the daemon for the manifest of the command line, then reads stdin.
     *
     * The daemon starts to build the index before the first call, so the first answer comes sooner.
     */
    void start();

private:
    /**
     * @brief Builds an `Id::request` row for a tool call and appends it to the target manifest's `ToolClient`.
     *
     * Sets `Id::positionEncoding` to `lsp::PositionEncodingType::UTF16` and stores `workingDirectory` in
     * `Id::directory` so the daemon resolves relative file paths against the launch directory after the relay
     * switches its OS working folder to `jam::File::getTempDirectory()`.
     *
     * @param requestId  The JSON-RPC request identifier from the MCP call.
     * @param document   The parsed JSON document holding the tool arguments.
     * @param arguments  The arguments object element of the tool call.
     * @param command    The ling operation identifier for the tool.
     * @param shape      The argument shape identifier from `Query::getArgumentShape()`.
     */
    void addRequest (std::string_view requestId, const jam::JsonDocument& document, const jam::Document::Element& arguments, const jam::Identifier& command, const jam::Identifier& shape);

    /**
     * @brief Extracts the positional argument array of a request row from MCP tool arguments.
     *
     * Packs `(file, line, column)` for `Id::position`, `(file)` for `Id::file`, and `(query)`
     * for `Id::query`. Returns an empty array for any other shape.
     *
     * @param document   The parsed JSON document holding the tool arguments.
     * @param arguments  The validated arguments object element of the tool call.
     * @param shape      The argument shape identifier selecting which fields to extract.
     * @return Ordered argument values for the request row.
     */
    static jam::Strings getRequestArguments (const jam::JsonDocument& document, const jam::Document::Element& arguments, const jam::Identifier& shape);

    /**
     * @brief Resolves the manifest for a request by walking upward from the file's parent directory, falling back to `manifestFile`.
     *
     * Query requests have no file and always return `manifestFile`. For other shapes, searches
     * upward from the parent folder of the request file via `LINGModel::getManifestFile()` for
     * `manifestName`, returning `manifestFile` when none is found.
     *
     * @param request  The request row whose directory and file argument identify the source file.
     * @param shape    The argument shape identifier from `Query::getArgumentShape()`.
     * @return The resolved manifest file for the request.
     */
    jam::File getManifestFile (const jam::Properties& request, const jam::Identifier& shape) const;

    /**
     * @brief Returns the `ToolClient` for `requestManifest`, creating and starting one if absent.
     *
     * @param requestManifest  The manifest served by the client.
     * @return Reference to the active `ToolClient` for `requestManifest`.
     */
    ToolClient& getOrCreateClient (const jam::File& requestManifest);

    /** @brief Shared model passed to each `ToolClient` created by `getOrCreateClient()`. */
    LINGModel& model;

    /** @brief Default manifest whose client is created in `start()` and returned when no closer manifest applies. */
    const jam::File manifestFile;

    /** @brief Manifest file name matched when `getManifestFile()` searches upward. */
    const jam::String manifestName;

    /** @brief Toolchain argument forwarded to every created `ToolClient`. */
    const jam::String toolchainArgument;

    /** @brief Launch working directory captured at construction before switching OS `cwd` to `jam::File::getTempDirectory()`. */
    const jam::String workingDirectory;

    /** @brief MCP server exposing the tools from `files::lingTools` over standard input and output. */
    jam::ModelContextServer server { BinaryData::getString (files::lingTools), ProjectInfo::projectName, ProjectInfo::versionString };

    /** @brief Active `ToolClient` instances keyed by the full path name of their manifest. */
    jam::HashMap<jam::String, std::unique_ptr<ToolClient>> clients;

    JAM_DECLARE_NON_COPYABLE (ToolRelay)
};
