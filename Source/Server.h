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
 * @brief Keeps the indexes in one process, so that every editor, agent and command shares them.
 *
 * Without a daemon, each run of ling would build its own index, and three open editors would hold three copies. The daemon
 * holds one index for each project, and a client is only a connection to it.
 *
 * It is one process for each build of ling. The port file has the hash of the build in its name, so a client finds the
 * daemon of the installed build and never an old one. `Client` starts the daemon when it finds none.
 *
 * The daemon ends itself cleanly so a user never manages background processes by hand:
 * - Idle drain: when every workspace times out and no socket remains open, `timerCallback()` unlinks the `.port` file
 *   first, waits `drainTimeoutMs` (`50 ms`) for racing clients that already read the port, and either restores the
 *   `.port` file if a client connected or closes the socket and quits.
 * - Build upgrade or explicit stop: changing the executable on disk or sending an `Id::stop` message invokes
 *   `stopAndQuit()` immediately.
 *
 * Socket accepts arrive on the listener thread, queue into `pendingConnections` under `pendingLock`, and transfer to
 * `connections` on the message thread via `jam::AsyncUpdater`. The server binds strictly to loopback (`127.0.0.1`).
 *
 * @code{.cpp}
 * lock = std::make_unique<jam::InterProcessLock> (LINGModel::getDaemonName (LINGModel::getBuildHash()));
 *
 * if (lock->enter (0)) // another process with this lock is already the daemon
 * {
 *     server = std::make_unique<Server>();
 *     server->start();
 * }
 * @endcode
 *
 * @see Client, Connection, Processor
 */
class Server : public jam::InterprocessConnectionServer,
               private jam::Timer,
               private jam::AsyncUpdater,
               private jam::FileWatcher::Listener
{
public:
    /** @brief Creates the worker pool, and watches the executable. It does not listen before `start()`. */
    Server();
    /** @brief Stops the watcher and the socket. */
    ~Server() override;

    /**
     * @brief Opens the socket, then writes its port to the port file.
     *
     * The system selects a free port, because a fixed one could be in use. The file comes last: a client connects when it
     * sees the file, so the socket must already listen. The timer then starts, so a daemon with no client ends.
     */
    void start();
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
     * Re-publishes the `.port` file if an earlier drain unlinked it and restarts `startupTimeoutMs` while `workspaces`
     * remains empty.
     */
    void handleAsyncUpdate() override;
    /**
     * @brief Executes two-phase idle shutdown so clients racing with `.port` deletion never hit a closed port.
     *
     * On the first idle tick while the `.port` file exists, unlinks the `.port` file and arms `drainTimeoutMs`.
     * On the second tick, closes the socket and quits if still idle, or re-opens and restores `.port` if a client
     * arrived during the drain window.
     */
    void timerCallback() override;
    /**
     * @brief Stops the daemon when its own executable file changes on disk.
     *
     * @param file   Modified file inside the executable's parent folder.
     * @param event  Filesystem event kind.
     */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;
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
    /** @brief Writes `getBoundPort()` atomically into `getPortFile (LINGModel::getBuildHash())`. */
    void writePortFile();
    /** @brief Deletes `getPortFile (LINGModel::getBuildHash())` when present on disk. */
    void deletePortFile();
    /** @brief Unlinks the `.port` file, closes the listener socket, stops timers, and quits the daemon loop. */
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

    /** @brief Ephemeral port selector (`0`) asking the OS to bind an available loopback TCP port. */
    static constexpr int anyPort { 0 };
    /** @brief Grace period in milliseconds that a newly started or workspace-less daemon waits for a client handshake. */
    static constexpr int startupTimeoutMs { 5000 };
    /** @brief Drain window in milliseconds between unlinking `.port` and closing the listener socket on idle exit. */
    static constexpr int drainTimeoutMs { 50 };

    jam::ThreadPool pool { Processor::getPoolOptions (LINGModel::getDefaultThreads()) };///< Shared worker pool serving parse and document jobs across all workspaces.
    jam::HashMap<jam::String, std::unique_ptr<Workspace>> workspaces;///< Active project workspaces keyed by `LINGModel::getProjectName()`.
    jam::Owner<Connection> connections;///< Message-thread-owned list of active client socket connections.
    mutable jam::CriticalSection pendingLock;///< Synchronizes `pendingConnections` between the socket accept thread and message thread.
    jam::Owner<Connection> pendingConnections;///< Newly accepted connections awaiting `addPendingConnections()` on the message thread.
    jam::FileWatcher watcher;///< Watches the daemon executable's folder to trigger `stopAndQuit()` on upgrades.
    JAM_DECLARE_NON_COPYABLE (Server)
};
