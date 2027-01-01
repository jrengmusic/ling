/**
 * @file ToolClient.h
 * @brief The daemon connection of one project of an MCP server.
 */

#pragma once
#include "Client.h"

/**
 * @class ToolClient
 * @brief Sends the MCP tool calls of one project to its daemon workspace, and gives each reply to the MCP server.
 *
 * One MCP server can serve files of more than one project. `ToolRelay` makes one client for each manifest, and
 * all clients share the MCP server. A client answers every failure as a tool error with a text that states the
 * cause, so the model that made the call can read it and act on it.
 *
 * @code{.cpp}
 * ToolClient client { model, manifestFile, "debug", server };
 * client.start();
 * client.addRequest (request);
 * @endcode
 */
class ToolClient : public Client
{
public:
    /**
     * @brief Creates the client of one manifest. The client does not connect before `start()`.
     *
     * @param newModel              Model of the run.
     * @param newManifestFile       Manifest of the project.
     * @param newToolchainArgument  Toolchain argument. Empty when the command line gives none.
     * @param newServer             MCP server that receives the replies. It must outlive the client.
     */
    ToolClient (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument, jam::ModelContextServer& newServer);

    /** @brief The base class removes the listeners. */
    ~ToolClient() override;

    /**
     * @brief Sends a request or a cancel row, or queues it until the daemon connects.
     *
     * @param request  Row of type `Id::request` or `Id::cancel`.
     */
    void addRequest (const jam::Properties& request);

private:
    /**
     * @brief Gives a daemon reply to the MCP server.
     *
     * A result goes to the MCP server as the JSON text that the daemon wrote. An error becomes a tool error with
     * the text of the daemon. A message with a method is a notification and goes to `setMessage()`. When that
     * notification says that no daemon serves the manifest, each call that waits for a reply gets a tool error,
     * because its reply cannot come any more.
     *
     * @param reply  JSON-RPC message of the daemon.
     */
    void messageReceived (const jam::MemoryBlock& reply) override;
    /**
     * @brief Forwards a parsed JSON-RPC `result` or `error` payload from the daemon to the owning MCP `server`.
     *
     * Removes the answered request identifier from `pendingRequests` and passes either the raw `result` JSON slice to
     * `jam::ModelContextServer::sendResponse()` or the error text to `jam::ModelContextServer::sendToolError()`.
     *
     * @param document  Parsed JSON-RPC reply document.
     * @param root      Root JSON object element of `document`.
     */
    void handleReply (const jam::JsonDocument& document, const jam::Document::Element& root);

    /**
     * @brief Answers every open call in `pendingRequests` with `failDaemonLost` without spawning a new daemon.
     *
     * Leaving the socket closed when an idle workspace times out or `ling --stop` runs prevents empty MCP sessions
     * from holding a background daemon alive. The next `addRequest()` call reconnects lazily on demand.
     */
    void connectionLost() override;

    /**
     * @brief Records the id of a request, so that `connectionLost()` can answer it, then sends the row.
     *
     * @param row  Row to send.
     */
    void sendRequest (const jam::Properties& row) override;

    /**
     * @brief Answers a waiting row when no daemon serves the manifest, then removes the row.
     *
     * A cancel row gets no reply, and is only removed.
     *
     * @param row  Row that waits in `requests`.
     */
    void onNoPort (const jam::Properties& row) override;

    /**
     * @brief Sends a tool error that names the manifest.
     *
     * An empty result would tell the caller that the symbol does not exist. The error states that no daemon
     * serves the project.
     *
     * @param id  Id of the call, as JSON text.
     */
    void sendNoDaemonError (std::string_view id);

    /** @brief MCP server that receives the replies. */
    jam::ModelContextServer& server;

    /** @brief Ids of the calls that the daemon has not answered. */
    jam::HashSet<jam::String> pendingRequests;

    JAM_DECLARE_NON_COPYABLE (ToolClient)
};
