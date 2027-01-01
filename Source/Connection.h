/**
 * @file Connection.h
 * @brief Server-side TCP connection bridging a client socket and a workspace's property tree.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "Query.h"

/**
 * @class Connection
 * @brief Turns the messages of one client into rows of a workspace, and the results of those rows into replies.
 *
 * The socket thread and the index know nothing of each other. A connection writes each request as a child of
 * its `state`. `Processor` listens to the tree, computes the answer, and writes `Id::result` on the row. The
 * connection then sends the bytes and removes the row. The row is the only link, so a request needs no table
 * of open calls.
 *
 * A client sends four types of tree:
 * - `Id::connection`: the first one names the manifest, and `Server` attaches the connection to the workspace
 *   of that manifest. A later one updates the properties of the session, such as the position encoding.
 * - `Id::request`: a new row of `state`.
 * - `Id::cancel`: the row with the same id gets the error `RequestCancelled`.
 * - `Id::stop`: invokes `onStop()` so `ling --stop` shuts down the daemon cleanly.
 *
 * A connection owns no work and no index. `Server` creates it through `createConnectionObject()`, and it
 * removes itself from the list of the server when the socket closes.
 *
 * @code{.cpp}
 * auto connection { std::make_unique<Connection> (
 *     connections,
 *     [this] (Connection& client, jam::Properties& state, const jam::File& manifest, std::string_view argument)
 *     {
 *         attachConnection (client, state, manifest, argument);
 *     },
 *     [this] (jam::Properties& state) { detachConnection (state); },
 *     [this] { stopAndQuit(); }) };
 * @endcode
 *
 * @see Client, Server, Processor
 */
class Connection : public jam::InterprocessConnection,
                   private jam::Properties::Listener
{
public:
    /** @brief Attaches a connection to the workspace of a manifest and a toolchain argument. Called one time, from the first message. */
    using Attach = jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, void (Connection&, jam::Properties&, const jam::File&, std::string_view)>;
    /** @brief Detaches the state of a connection from its workspace. Called when the socket closes, also when no workspace has the connection. */
    using Detach = jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, void (jam::Properties&)>;
    /** @brief Requests immediate daemon shutdown when a client sends an `Id::stop` tree. */
    using Stop = jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, void()>;

    /**
     * @brief Creates a connection that is not yet attached to a workspace.
     *
     * @param newConnections  Server-owned list containing this connection; `connectionLost()` removes `this` from it.
     * @param newOnAttach     Finds or creates the target workspace on the first `Id::connection` message. Must be valid.
     * @param newOnDetach     Detaches `state` from its workspace when the socket closes. Must be valid.
     * @param newOnStop       Stops the daemon when an `Id::stop` control message arrives. Must be valid.
     */
    Connection (jam::Owner<Connection>& newConnections, Attach newOnAttach, Detach newOnDetach, Stop newOnStop);

    /** @brief Stops listening to `state`. */
    ~Connection() override;

    /**
     * @brief Tells whether this connection belongs to a workspace.
     *
     * The parent of `state` is the only record of the workspace, so the server needs no second table to send a
     * notification to the clients of one project.
     *
     * @param connectionsTree  `Id::connections` tree of the workspace.
     * @return `true` when `state` is a child of `connectionsTree`.
     */
    bool isIn (const jam::Properties& connectionsTree) const;

private:
    /** @brief Creates an empty `state` for the client and listens to it. */
    void connectionMade() override;
    /** @brief Detaches the workspace, and removes this connection from the list of the server. This deletes the object. */
    void connectionLost() override;
    /**
     * @brief Reads a tree from the socket and acts on its type.
     *
     * Only the first `Id::connection` tree with a manifest attaches a workspace. The properties of each
     * `Id::connection` tree go to `state`, where `Processor` reads the position encoding.
     *
     * @param message  Bytes from `Client::getMessageData()`.
     */
    void messageReceived (const jam::MemoryBlock& message) override;
    /**
     * @brief Sends the reply of a request when its result is ready, then removes the row.
     *
     * The result is a shared pointer to the complete bytes of the reply, so the socket reads the memory that
     * the worker wrote and no copy is made.
     *
     * @param tree      Row that holds the property.
     * @param property  Property that changed. Only `Id::result` of an `Id::request` row has an effect.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    jam::Owner<Connection>& connections;///< Server-owned connection container from which `connectionLost()` removes `this`.
    Attach onAttach;///< Callback binding `state` to the requested workspace.
    Detach onDetach;///< Callback detaching `state` from its workspace on disconnect.
    Stop onStop;///< Callback shutting down the daemon on an `Id::stop` message.
    jam::Properties state;///< Per-connection `Id::connection` properties node holding queued `Id::request` rows.

    JAM_DECLARE_NON_COPYABLE (Connection)
};
