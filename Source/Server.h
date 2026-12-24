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
 * The daemon ends itself in two cases, so a user never has to stop it:
 * - No client is connected for the timeout. Each project has its own timer, and the last one ends the daemon.
 * - The executable changes on the disk. The old daemon stops, and the next client starts the new build.
 *
 * It listens only on the local address, because it gives the text of the source files to every client.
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
        /** @brief Returns `true` when the search for units ended without an error and found none. */
        bool hasEmptyFiles() const;
        /** @brief Tells the clients when a new `files` tree has no units, and starts the timer when no client is connected. */
        void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;
        /** @brief Removes this workspace from the server. This deletes the object. */
        void timerCallback() override;

        Server& owner;
        const jam::String key;
        LINGModel model;
        jam::Properties state { model.getProperties().getChildWithName (jam::Identifier::toType (Id::connections)) };
        jam::Parameters::Attachment message;
        jam::Parameters::Attachment progress;
        Processor processor { model, owner.pool };
        Manifest manifest { model };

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
    /** @brief Ends the daemon: closes the socket, deletes the port file, and quits. */
    void timerCallback() override;
    /** @brief Ends the daemon when its executable changes. The folder holds other programs, so the complete path must match. */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;
    /** @brief Adds a client to its workspace, which the first client of a project creates. */
    void attachConnection (Connection& connection, jam::Properties& connectionState, const jam::File& manifestFile, std::string_view toolchainArgument);
    /** @brief Removes a client from its workspace. A client that sent no manifest has none. */
    void detachConnection (jam::Properties& connectionState);
    /** @brief Deletes a workspace, and ends the daemon after the last one when no client is connected. */
    void removeWorkspace (const jam::String& key);
    /** @brief Sends a message to each client of one workspace. */
    void broadcast (const jam::Properties& workspaceConnections, const jam::MemoryBlock& message);

    /** @brief Returns the `$/progress` message for a phase and the number of open and all jobs. */
    static jam::MemoryBlock getProgress (std::string_view progressType, int pendingJobs, int totalJobs);
    /** @brief Returns the message that a project has no source files. */
    static jam::MemoryBlock getNoPortNotification();

    /** @brief Lets the system select a free port. */
    static constexpr int anyPort { 0 };

    jam::ThreadPool pool { Processor::getPoolOptions (LINGModel::getDefaultThreads()) };
    jam::HashMap<jam::String, std::unique_ptr<Workspace>> workspaces;
    jam::Owner<Connection> connections;
    jam::FileWatcher watcher;

    JAM_DECLARE_NON_COPYABLE (Server)
};
