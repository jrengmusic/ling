/**
 * @file Server.h
 * @brief The daemon that holds the index of each open project.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "LINGModel.h"
#include "Connection.h"
#include "Manifest.h"
#include "Processor.h"
#include "Query.h"

/**
 * @class Server
 * @brief Keeps the indexes in one process, so that every editor, agent, and command shares them.
 *
 * Without a daemon, each run of ling would build its own index, and three open editors would hold three copies. The daemon
 * holds one index for each project, and a client is only a connection to it.
 *
 * It is one process for each build of ling. The port file has the hash of the build in its name, so a client finds the
 * daemon of the installed build and never an old one. `Client` starts the daemon through `jam::DaemonClient` when it
 * finds none.
 *
 * `jam::DaemonServer` owns single-instance lock polling, switching the process working folder to
 * `jam::File::getTempDirectory()`, port-file publication, two-phase idle drain, and executable-replacement shutdown:
 * - Idle drain: once every `Workspace` expires and no active or pending socket remains, `daemon` unlinks the `.port`
 *   file, waits its drain window for racing clients, and either restores the `.port` file or closes the socket and quits.
 * - Build upgrade or explicit stop: replacing the executable on disk or receiving an `Id::stop` message invokes
 *   `stopAndQuit()` immediately.
 *
 * Socket accepts arrive on the listener thread, queue into `pendingConnections` under `pendingLock`, and transfer to
 * `connections` on the message thread via `jam::AsyncUpdater`. The server binds strictly to loopback (`127.0.0.1`).
 *
 * @code{.cpp}
 * if (auto daemonLock { jam::DaemonServer::enterLock (LINGModel::getDaemonName (LINGModel::getBuildHash()),
 *                                                     Server::getPortFile (LINGModel::getBuildHash())) };
 *     daemonLock != nullptr)
 * {
 *     server = std::make_unique<Server>();
 *     server->start (std::move (daemonLock));
 * }
 * @endcode
 *
 * @see Client, Connection, Processor, jam::DaemonServer
 */
class Server : public jam::InterprocessConnectionServer,
               private jam::AsyncUpdater
{
public:
    /** @brief Creates the shared worker pool and configures `daemon` with build-scoped lock and port-file options. */
    Server();
    /** @brief Stops the listener socket and cancels pending connection transfers before `daemon` tears down. */
    ~Server() override;

    /**
     * @brief Starts the loopback daemon lifecycle and schedules background language archive extraction.
     *
     * Delegates lock adoption, working-directory isolation, ephemeral socket binding, `.port` publication,
     * executable watching, and startup idle timing to `jam::DaemonServer::start()`. Once the listener is open,
     * dispatches `Processor::getOrCreateLanguages()` onto `pool` so embedded language libraries unpack off the
     * message thread while the first client connects.
     *
     * @param acquiredLock  Pre-acquired lock from `jam::DaemonServer::enterLock()`, or `nullptr` to acquire on start.
     * @see Processor::getOrCreateLanguages, jam::DaemonServer::start
     */
    void start (std::unique_ptr<jam::InterProcessLock> acquiredLock = nullptr);
    /**
     * @brief Returns the file that tells a client where the daemon of one build listens.
     *
     * The daemon passes `LINGModel::getBuildHash()`, because it runs that build. A client passes
     * `LINGModel::getExecutableHash()`, because an install can replace the build during its life.
     *
     * @param buildHash  Hash of the build.
     * @return File in the cache folder. It exists only while a daemon runs, or after one stopped by an error.
     */
    static jam::File getPortFile (uint64_t buildHash);

    /** @brief Port value for a project that the daemon does not serve, because it has no source files. */
    static constexpr int noPort { -1 };

private:
    /**
     * @class Workspace
     * @brief One project: a manifest with a toolchain argument, its state and its index.
     *
     * Two editors on the same project share one workspace. The same project with another toolchain argument is another
     * workspace, because its compiler flags differ.
     *
     * The workspace also tells its clients what happens. It sends each message of the model as `window/showMessage`, and
     * the number of open jobs as `$/progress`, so an editor can show both with no code for ling.
     *
     * The model comes before the members that listen to it, and `processor` and `manifest` come last. They are deleted
     * first, so no job writes to a member that is gone.
     */
    class Workspace : private jam::Timer,
                      private jam::Properties::Listener
    {
    public:
        /**
         * @brief Creates the project and starts to index it.
         *
         * @param newOwner           Server with the worker pool. It must outlive the workspace.
         * @param newKey             Name from `LINGModel::getProjectName()`.
         * @param manifestFile       Manifest of the project.
         * @param toolchainArgument  Toolchain argument. Empty when the client gives none.
         */
        Workspace (Server& newOwner, std::string_view newKey, const jam::File& manifestFile, std::string_view toolchainArgument);
        /** @brief Stops listening. The members wait for their jobs. */
        ~Workspace() override;

        /**
         * @brief Tells whether a client belongs to this project.
         *
         * @param connectionState  State of the client.
         * @return `true` when the state is in this workspace.
         */
        bool hasConnection (const jam::Properties& connectionState) const;
        /**
         * @brief Adds a client, and keeps the project in memory while it is connected.
         *
         * A client that comes during the index gets the current progress. A project with no source files answers with
         * `lsp::Method::noPort`, so that the client does not wait for an answer.
         *
         * @param connection       The client.
         * @param connectionState  State of the client. It becomes a child of the workspace.
         */
        void addConnection (Connection& connection, jam::Properties& connectionState);
        /**
         * @brief Removes a client. After the last one, the project stays in memory for the timeout of its manifest.
         *
         * @param connectionState  State of the client.
         */
        void removeConnection (jam::Properties& connectionState);

    private:
        /**
         * @brief Broadcasts an LSP `window/showMessage` error notification when the workspace's `Id::message` changes.
         *
         * @param text  Updated `Id::message` parameter value from `model`.
         */
        void onMessageChanged (const jam::PropertyValue& text);
        /**
         * @brief Broadcasts an LSP `$/progress` notification (`begin`, `report`, or `end`) when `Id::numPendingJobs` changes.
         *
         * @param pendingValue  Updated `Id::numPendingJobs` parameter value from `model`.
         */
        void onProgressChanged (const jam::PropertyValue& pendingValue);
        /**
         * @brief Notifies clients when a new `files` tree contains zero units and starts the idle timer if disconnected.
         *
         * @param parentTree              Parent properties tree that received a child.
         * @param childWhichHasBeenAdded  Newly appended child subtree.
         */
        void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;
        /** @brief Removes this workspace from `owner` once its idle timeout expires, destroying `this`. */
        void timerCallback() override;

        Server& owner;///< Owning daemon server providing the shared worker pool and client broadcast list.
        const jam::String key;///< Workspace key computed by `LINGModel::getProjectName()`.
        LINGModel model;///< Project state and file-watcher model.
        jam::Properties state { model.getProperties().getChildWithName (jam::Identifier::toType (Id::connections)) };///< Active client connection rows attached to this workspace.
        jam::Parameters::Attachment message;///< Parameter attachment forwarding `Id::message` updates to `onMessageChanged()`.
        jam::Parameters::Attachment progress;///< Parameter attachment forwarding `Id::numPendingJobs` updates to `onProgressChanged()`.
        Processor processor { model, owner.pool };///< Syntactic and semantic indexing engine bound to `owner.pool`.
        Manifest manifest { model };///< Asynchronous manifest loader bound to `model`.
        JAM_DECLARE_NON_COPYABLE (Workspace)
    };

    /**
     * @brief Creates the object for a new client.
     *
     * The socket thread calls it and uses the returned pointer. The list of connections belongs to the message thread, so
     * the object enters the list there.
     *
     * @return The connection, which the list owns.
     */
    jam::InterprocessConnection* createConnectionObject() override;
    /**
     * @brief Transfers accepted sockets from `pendingConnections` to `connections` on the message thread.
     *
     * Triggers `daemon.triggerAsyncUpdate()` afterward so `jam::DaemonServer` re-publishes the `.port` file or cancels
     * an active idle drain.
     */
    void handleAsyncUpdate() override;
    /**
     * @brief Attaches a client connection to its matching workspace, creating the workspace on first demand.
     *
     * @param connection         Accepted client connection.
     * @param connectionState    Client properties subtree transferred into the workspace.
     * @param manifestFile       Resolved project manifest file or directory.
     * @param toolchainArgument  Active `--toolchain` selector value, or empty string.
     */
    void attachConnection (Connection& connection, jam::Properties& connectionState, const jam::File& manifestFile, std::string_view toolchainArgument);
    /**
     * @brief Detaches a closed client connection from its workspace and arms immediate shutdown when idle.
     *
     * @param connectionState  Client properties subtree being removed.
     */
    void detachConnection (jam::Properties& connectionState);
    /**
     * @brief Destroys an expired workspace and schedules daemon shutdown when no clients remain.
     *
     * @param key  Workspace key from `LINGModel::getProjectName()`.
     */
    void removeWorkspace (const jam::String& key);
    /**
     * @brief Sends `message` to every live `Connection` currently attached to `workspaceConnections`.
     *
     * @param workspaceConnections  `Id::connections` subtree of the broadcasting workspace.
     * @param message               Serialized JSON-RPC notification payload.
     */
    void broadcast (const jam::Properties& workspaceConnections, const jam::MemoryBlock& message);
    /**
     * @brief Checks under `pendingLock` whether accepted sockets await transfer onto the message thread.
     *
     * @return `true` when `pendingConnections` is non-empty.
     */
    bool hasPendingConnections() const;
    /** @brief Drains `pendingConnections` into `connections` on the message thread under `pendingLock`. */
    void addPendingConnections();
    /** @brief Delegates immediate port-file cleanup, socket shutdown, and process exit to `daemon.stopAndQuit()`. */
    void stopAndQuit();

    /** @brief Dispatch map formatting LSP `WorkDoneProgress` JSON fields (`begin`, `report`, `end`). */
    using ProgressMap = jam::Function::Map<std::string_view, jam::Function::pointerCapacity, void (jam::MemoryBlock&, int, int)>;

    /**
     * @brief Returns the shared table of `$/progress` payload formatters keyed by `lsp::WorkDoneProgressKind`.
     *
     * @return Immutable dispatch table for `getProgress()`.
     */
    static const ProgressMap& getProgressValues();
    /**
     * @brief Serializes an LSP `$/progress` JSON-RPC notification for the given phase and job counters.
     *
     * @param progressType  Phase name from `lsp::WorkDoneProgressKind` (`begin`, `report`, or `end`).
     * @param pendingJobs   Number of unfinished jobs remaining.
     * @param totalJobs     Total jobs scheduled in the current batch.
     * @return Serialized JSON-RPC notification bytes.
     */
    static jam::MemoryBlock getProgress (std::string_view progressType, int pendingJobs, int totalJobs);
    /**
     * @brief Serializes the internal `lsp::Method::noPort` notification sent when a workspace discovers zero files.
     *
     * @return Serialized JSON-RPC notification bytes.
     */
    static jam::MemoryBlock getNoPortNotification();

    jam::ThreadPool pool { Processor::getPoolOptions (LINGModel::getDefaultThreads()) };///< Shared worker pool serving parse and document jobs across all workspaces.
    jam::HashMap<jam::String, std::unique_ptr<Workspace>> workspaces;///< Active project workspaces keyed by `LINGModel::getProjectName()`.
    jam::Owner<Connection> connections;///< Message-thread-owned list of active client socket connections.
    mutable jam::CriticalSection pendingLock;///< Synchronizes `pendingConnections` between the socket accept thread and message thread.
    jam::Owner<Connection> pendingConnections;///< Newly accepted connections awaiting `addPendingConnections()` on the message thread.
    jam::DaemonServer daemon;///< Single-instance lifecycle host managing lock, `.port` file, executable watch, and idle drain.
    JAM_DECLARE_NON_COPYABLE (Server)
};
