/**
 * @file Client.h
 * @brief Base of every ling process that sends requests to the daemon.
 */

#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "LINGModel.h"

/**
 * @class Client
 * @brief Gives a short-lived process the warm index of the daemon.
 *
 * An index of a large project takes seconds to build. One daemon process holds it, and each run of ling
 * is a client of that daemon. The client finds the daemon through a port file. When no daemon answers, it
 * starts one as a detached process, watches the folder of the port file, and connects when the file appears.
 * A caller therefore never needs to know whether a daemon runs.
 *
 * A subclass appends request rows to `requests` at any time. The rows wait there until the connection opens,
 * so no caller has to test the connection first:
 * - Connected: the client sends the row at once and removes it.
 * - Not connected: `connectionMade()` sends the row later.
 * - No daemon serves the manifest: `onNoPort()` answers the row.
 *
 * Select the subclass from the lifetime of the process:
 * - `Operation` sends one request, prints the reply and quits.
 * - `Relay` serves an editor over LSP until the input closes.
 * - `ToolClient` serves one manifest of an MCP server.
 *
 * @code{.cpp}
 * class SymbolCounter final : public Client
 * {
 * public:
 *     using Client::Client;
 *
 *     void count (const jam::Properties& request) { requests.appendChild (request); }
 *
 * private:
 *     void messageReceived (const jam::MemoryBlock& reply) override { printCount (reply); }
 * };
 *
 * SymbolCounter counter { model, manifestFile, "debug" };
 * counter.count (request);
 * counter.start();
 * @endcode
 *
 * @see Server, Connection
 */
class Client : public jam::InterprocessConnection,
               private jam::FileWatcher::Listener,
               protected jam::Properties::Listener
{
public:
    /**
     * @brief Prepares a client for one manifest. The client does not connect before `start()`.
     *
     * Creates the folder of the port file, because a file watcher needs a folder that exists. Attaches `state`
     * to the `Id::connections` child of the model, so that the model shows each connection of the process.
     *
     * @param newModel              Model of the run. It receives the messages of the daemon. It must outlive the client.
     * @param newManifestFile       Manifest of the project. The daemon keeps one index for each manifest and toolchain argument.
     * @param newToolchainArgument  Toolchain argument, such as `debug`. Empty lets the daemon select the newest build.
     */
    Client (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument);

    /** @brief Stops the listeners, and removes `state` from the model. */
    ~Client() override;

    /**
     * @brief Connects to the daemon, or starts a daemon when none answers.
     *
     * Does not wait for a daemon that it starts. The daemon writes the port file when it listens, and
     * `fileChanged()` then opens the connection. When the daemon process does not start, the client writes
     * `text::Diagnostics::failDaemonStart` to the overlay message and quits with `EXIT_FAILURE`.
     */
    void start();

    /**
     * @brief Converts a properties tree to the bytes of one message on the socket.
     *
     * `Connection::messageReceived()` reads the bytes back with `jam::Properties::readFromData()`.
     *
     * @param tree  Tree to send, such as a request row.
     * @return The bytes of the message.
     */
    static jam::MemoryBlock getMessageData (const jam::Properties& tree);

private:
    /**
     * @brief Tries one connection to the port that the port file states.
     *
     * A stale port file is normal after a crash of the daemon, so a failure is an answer and not an error. The
     * attempt stops after 200 ms. A connection that succeeds stops the watch of the port file.
     *
     * Each attempt takes the name of the port file from the executable on the disk. A client that kept the name from its
     * own start would wait for ever after an install, because no daemon of its build comes back.
     *
     * @return `true` when the connection is open.
     */
    bool connectToDaemon();

    /**
     * @brief Tries to connect when a daemon writes a port file.
     *
     * The folder of the port file is the cache folder, which holds other files too. The client ignores them. A port file
     * of another build needs no test, because `connectToDaemon()` always reads the port file of the installed build.
     *
     * @param file   File that changed.
     * @param event  Type of the change. Not used, because each change can hold a new port.
     */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;

    /**
     * @brief Sends a new row of `requests` at once when the connection is open.
     *
     * When the connection is not open, the row stays in `requests` for `connectionMade()`. When the daemon
     * reported `Server::noPort`, `onNoPort()` answers the row, because no connection will come.
     *
     * @param parentTree             Tree that received the child.
     * @param childWhichHasBeenAdded The new row.
     */
    void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;

protected:
    /**
     * @brief Quits with `text::Diagnostics::failDaemonLost` and `EXIT_FAILURE` when the daemon closes the connection.
     *
     * This is correct for a process with one request. A process that lives longer overrides this function,
     * answers its open requests with an error, and calls `reconnect()`.
     */
    void connectionLost() override;

    /**
     * @brief Watches the port file again and connects to a daemon, which it starts when none answers.
     *
     * Call it from an override of `connectionLost()`. A new build of ling stops the old daemon, so a client
     * that lives longer than one daemon needs it.
     */
    void reconnect();

    /**
     * @brief Tells the daemon which project this client needs, then sends each row that waited.
     *
     * The daemon attaches the connection to a workspace from this first message, so it must come before any request.
     */
    void connectionMade() override;

    /**
     * @brief Sends a row to the daemon and removes it from `requests`.
     *
     * A subclass that must answer a request after a lost connection overrides this function and records the id
     * of the row before it calls the base.
     *
     * @param row  Request row or cancel row. The connection must be open.
     */
    virtual void sendRequest (const jam::Properties& row);

    /**
     * @brief Answers a row that no daemon can serve. The base function only removes it.
     *
     * The daemon reports `Server::noPort` for a project with no source files. Override this function when the
     * caller of the request waits for a reply. The override must remove the row from `requests`.
     *
     * @param row  Row that waits in `requests`.
     */
    virtual void onNoPort (const jam::Properties& row);

    /**
     * @brief Gives each waiting row to `onNoPort()` when `state` reports `Server::noPort`.
     *
     * @param tree      Tree that holds the property.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /**
     * @brief Acts on a daemon notification that concerns the client and not its caller.
     *
     * - `lsp::Method::showMessage`: the text goes to the overlay message of the model.
     * - `lsp::Method::noPort`: the client closes the connection and sets `Id::port` of `state` to
     *   `Server::noPort`. It closes with `Notify::no`, so `connectionLost()` does not start a new daemon.
     *
     * All other methods have no effect, so a subclass can pass every notification.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the message.
     */
    void setMessage (const jam::JsonDocument& document, const jam::Document::Element& root);

    /**
     * @brief Shows a text to the user, as the overlay message of the model.
     *
     * A client gets messages from the daemon, from an error reply and from its own failures. All of them go through this
     * function, so that they appear in one place.
     *
     * @param text  Message for the user.
     */
    void setMessage (std::string_view text);

    /**
     * @brief Tells whether the daemon reported that it does not serve the manifest.
     *
     * `disconnect()` stops the connection, but the message queue can still hold a reply that came before. A subclass
     * calls this function to answer the requests that are already sent, and to ignore such a late reply.
     *
     * @code{.cpp}
     * setMessage (*document, root);
     *
     * if (hasNoPort())
     *     answerPendingRequests();
     * @endcode
     *
     * @return `true` after a `lsp::Method::noPort` notification. No later connection changes it.
     */
    bool hasNoPort() const;

    /** @brief Manifest that this client sends to the daemon in its first message. */
    const jam::File manifestFile;

    /** @brief Model of the run. It receives the messages of the daemon. */
    LINGModel& model;

    /**
     * @brief State of this connection, a child of `Id::connections` in the model.
     *
     * `Id::port` is not set until the daemon reports that it does not serve the manifest. It then holds `Server::noPort`.
     */
    jam::Properties state { jam::Identifier::toType (Id::connection) };

    /**
     * @brief Rows that wait for the daemon, a child of `state`.
     *
     * Append a row to send it. The client removes the row when it sends it or answers it.
     */
    jam::Properties requests { state.getOrCreateChildWithName (jam::Identifier::toType (Id::requests)) };

    /** @brief Wait time for `disconnect()`. A negative value waits until the connection thread ends. */
    static constexpr int waitForDisconnect { -1 };

private:
    /** @brief Toolchain argument that this client sends to the daemon. Empty when the command line gives none. */
    const jam::String toolchainArgument;

    /** @brief Watches the folder of the port file while no connection is open. */
    jam::FileWatcher watcher;

    JAM_DECLARE_NON_COPYABLE (Client)
};
