#include "Server.h"

Server::Workspace::Workspace (Server& newOwner, std::string_view newKey, const jam::File& manifestFile, std::string_view toolchainArgument)
    : owner { newOwner }
    , key { newKey }
    , message { model.getParameters(), jam::Identifier::toType (Id::overlay), Id::message, [this] (const jam::PropertyValue& text) { onMessageChanged (text); } }
    , progress { model.getParameters(), jam::Identifier::toType (Id::overlay), Id::numPendingJobs, [this] (const jam::PropertyValue& pendingValue) { onProgressChanged (pendingValue); } }
{
    model.getProperties().addListener (this);
    model.getProperties().setProperty (Id::toolchainArgument, jam::String { toolchainArgument });
    model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
}

Server::Workspace::~Workspace()
{
    model.getProperties().removeListener (this);
}

void Server::Workspace::onMessageChanged (const jam::PropertyValue& text)
{
    const jam::String messageText { jam::PropertyConvert::toString (text) };
    jam::MemoryBlock json;

    jam::JsonWriter::appendObject (json, [&messageText] (jam::MemoryBlock& notification)
    {
        Query::appendJsonRpc (notification, lsp::Method::showMessage);
        jam::JsonWriter::appendKey (notification, lsp::Member::params);
        jam::JsonWriter::appendObject (notification, [&messageText] (jam::MemoryBlock& params)
        {
            jam::JsonWriter::appendKey (params, lsp::Member::messageType);
            jam::String::appendDecimal (params, lsp::MessageType::Error);
            jam::JsonWriter::appendKey (params, lsp::Member::message);
            jam::JsonWriter::appendString (params, messageText, jam::JsonWriter::Encoding::utf8);
        });
    });

    owner.broadcast (state, json);
}

void Server::Workspace::onProgressChanged (const jam::PropertyValue& pendingValue)
{
    const auto pendingJobs { jam::PropertyConvert::toInt (pendingValue) };
    const auto totalJobs { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::numJobs) };
    const auto progressType { pendingJobs == 0 ? lsp::WorkDoneProgressKind::End : pendingJobs == totalJobs ? lsp::WorkDoneProgressKind::Begin : lsp::WorkDoneProgressKind::Report };

    owner.broadcast (state, getProgress (progressType, pendingJobs, totalJobs));
}

bool Server::Workspace::hasConnection (const jam::Properties& connectionState) const
{
    return connectionState.getParent() == state;
}

void Server::Workspace::addConnection (Connection& connection, jam::Properties& connectionState)
{
    stopTimer();
    state.appendChild (connectionState);

    if (model.hasEmptyFiles())
    {
        connection.sendMessage (getNoPortNotification());
    }
    else
    {
        const auto pendingJobs { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::numPendingJobs) };
        const auto totalJobs { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::numJobs) };

        if (pendingJobs > 0)
            connection.sendMessage (getProgress (lsp::WorkDoneProgressKind::Begin, pendingJobs, totalJobs));
    }
}

void Server::Workspace::removeConnection (jam::Properties& connectionState)
{
    state.removeChild (connectionState);

    if (state.getNumChildren() == 0)
    {
        const auto timeout { jam::PropertyConvert::toInt (model.getProperties().getProperty (Id::timeout)) };

        if (timeout >= 0)
            startTimer (timeout);
    }
}

void Server::Workspace::childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded)
{
    if (parentTree == model.getProperties() and childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::files)))
    {
        if (model.hasEmptyFiles())
            owner.broadcast (state, getNoPortNotification());

        if (state.getNumChildren() == 0)
        {
            const auto timeout { jam::PropertyConvert::toInt (model.getProperties().getProperty (Id::timeout)) };

            if (timeout >= 0)
                startTimer (timeout);
        }
    }
}

void Server::Workspace::timerCallback()
{
    const auto workspaceKey { key };
    owner.removeWorkspace (workspaceKey);
}

Server::Server()
{
    watcher.addFolder (jam::File::getSpecialLocation (jam::File::SpecialLocationType::currentExecutableFile).getParentDirectory());
    watcher.coalesceEvents (LINGModel::coalesceMs);
    watcher.addListener (this);
}

Server::~Server()
{
    watcher.removeListener (this);
    stop();
    cancelPendingUpdate();
    stopTimer();
}

void Server::writePortFile()
{
    const auto portFile { getPortFile (LINGModel::getBuildHash()) };

    [[maybe_unused]] const auto isCreated { portFile.getParentDirectory().createDirectory() };
    EXPECT (isCreated.wasOk());
    [[maybe_unused]] const auto isWritten { portFile.replaceWithText (jam::String { getBoundPort() }) };
    EXPECT (isWritten.wasOk());
}

void Server::start()
{
    [[maybe_unused]] const auto isListening { beginWaitingForSocket (anyPort, jam::IPAddress::local().toString()) };
    EXPECT (isListening);

    writePortFile();
    startTimer (startupTimeoutMs);
}

jam::File Server::getPortFile (uint64_t buildHash)
{
    return LINGModel::getCacheDirectory().getChildFile (jam::String::toFileName (LINGModel::getDaemonName (buildHash), files::lingPort));
}

jam::InterprocessConnection* Server::createConnectionObject()
{
    auto connection { std::make_unique<Connection> (
        connections,
        [this] (Connection& clientConnection, jam::Properties& connectionState, const jam::File& manifestFile, std::string_view toolchainArgument)
        {
            attachConnection (clientConnection, connectionState, manifestFile, toolchainArgument);
        },
        [this] (jam::Properties& connectionState)
        {
            detachConnection (connectionState);
        },
        [this]
        {
            stopAndQuit();
        }) };
    auto* object { connection.get() };

    {
        const jam::ScopedLock lock { pendingLock };
        pendingConnections.add (std::move (connection));
    }

    triggerAsyncUpdate();
    return object;
}

void Server::addPendingConnections()
{
    const jam::ScopedLock lock { pendingLock };

    while (not pendingConnections.isEmpty())
    {
        connections.add (std::move (pendingConnections.at (0)));
        pendingConnections.remove (0);
    }
}

void Server::handleAsyncUpdate()
{
    addPendingConnections();
    stopTimer();

    if (not connections.isEmpty() and not getPortFile (LINGModel::getBuildHash()).existsAsFile())
        writePortFile();

    if (workspaces.empty())
        startTimer (startupTimeoutMs);
}

void Server::attachConnection (Connection& connection, jam::Properties& connectionState, const jam::File& manifestFile, std::string_view toolchainArgument)
{
    stopTimer();

    const auto key { LINGModel::getProjectName (manifestFile, toolchainArgument) };
    const auto [entry, isAdded] { workspaces.try_emplace (key) };
    auto& [workspaceKey, workspace] { *entry };

    if (isAdded)
        workspace = std::make_unique<Workspace> (*this, key, manifestFile, toolchainArgument);

    workspace->addConnection (connection, connectionState);
}

void Server::detachConnection (jam::Properties& connectionState)
{
    addPendingConnections();
    for (const auto& [workspaceKey, workspace] : workspaces)
    {
        if (workspace->hasConnection (connectionState))
        {
            workspace->removeConnection (connectionState);
            return;
        }
    }

    if (workspaces.empty() and connections.size() == 1 and not hasPendingConnections())
        startTimer (0);
}

void Server::removeWorkspace (const jam::String& key)
{
    workspaces.erase (key);

    if (workspaces.empty())
    {
        if (connections.isEmpty() and not hasPendingConnections())
            startTimer (0);
        else
            startTimer (startupTimeoutMs);
    }
}

void Server::broadcast (const jam::Properties& workspaceConnections, const jam::MemoryBlock& message)
{
    for (const auto& connection : connections)
        if (connection->isIn (workspaceConnections))
            connection->sendMessage (message);
}

bool Server::hasPendingConnections() const
{
    const jam::ScopedLock lock { pendingLock };
    return not pendingConnections.isEmpty();
}

void Server::deletePortFile()
{
    const auto portFile { getPortFile (LINGModel::getBuildHash()) };

    if (portFile.existsAsFile())
    {
        [[maybe_unused]] const auto isDeleted { portFile.deleteFile() };
        EXPECT (isDeleted);
    }
}

void Server::stopAndQuit()
{
    deletePortFile();
    stop();
    stopTimer();
    jam::ApplicationBase::quit();
}

void Server::timerCallback()
{
    if (workspaces.empty() and connections.isEmpty() and not hasPendingConnections())
    {
        if (getPortFile (LINGModel::getBuildHash()).existsAsFile())
        {
            deletePortFile();
            startTimer (drainTimeoutMs);
        }
        else
        {
            stop();

            if (not workspaces.empty() or not connections.isEmpty() or hasPendingConnections())
            {
                stopTimer();
                start();
            }
            else
            {
                stopTimer();
                jam::ApplicationBase::quit();
            }
        }
    }
    else
    {
        stopTimer();

        if (not getPortFile (LINGModel::getBuildHash()).existsAsFile())
            writePortFile();
    }
}

void Server::fileChanged (const jam::File& file, jam::FileWatcher::Event)
{
    if (file == jam::File::getSpecialLocation (jam::File::SpecialLocationType::currentExecutableFile))
        stopAndQuit();
}

jam::MemoryBlock Server::getNoPortNotification()
{
    jam::MemoryBlock json;
    jam::JsonWriter::appendObject (json, [] (jam::MemoryBlock& notification) { Query::appendJsonRpc (notification, lsp::Method::noPort); });
    return json;
}

const Server::ProgressMap& Server::getProgressValues()
{
    static constexpr int percentageScale { 100 };

    static const ProgressMap progressValues ([]
    {
        ProgressMap map;

        map.add (lsp::WorkDoneProgressKind::Begin, [] (const std::string_view&, jam::MemoryBlock& value, int doneJobs, int totalJobs)
        {
            jam::JsonWriter::appendKey (value, lsp::Member::title);
            jam::JsonWriter::appendString (value, text::Progress::progressTitle);
            jam::JsonWriter::appendKey (value, lsp::Member::percentage);
            jam::String::appendDecimal (value, totalJobs > 0 ? doneJobs * percentageScale / totalJobs : 0);
        });

        map.add (lsp::WorkDoneProgressKind::Report, [] (const std::string_view&, jam::MemoryBlock& value, int doneJobs, int totalJobs)
        {
            jam::JsonWriter::appendKey (value, lsp::Member::percentage);
            jam::String::appendDecimal (value, totalJobs > 0 ? doneJobs * percentageScale / totalJobs : 0);
            jam::JsonWriter::appendKey (value, lsp::Member::message);
            jam::JsonWriter::appendString (value, jam::String { doneJobs } + text::Progress::progressSeparator + jam::String { totalJobs });
        });

        map.add (lsp::WorkDoneProgressKind::End, [] (const std::string_view&, jam::MemoryBlock&, int, int) {});

        return map;
    }());

    return progressValues;
}

jam::MemoryBlock Server::getProgress (std::string_view progressType, int pendingJobs, int totalJobs)
{
    const auto doneJobs { totalJobs - pendingJobs };
    jam::MemoryBlock json;

    jam::JsonWriter::appendObject (json, [&progressType, doneJobs, totalJobs] (jam::MemoryBlock& notification)
    {
        Query::appendJsonRpc (notification, lsp::Method::progress);
        jam::JsonWriter::appendKey (notification, lsp::Member::params);
        jam::JsonWriter::appendObject (notification, [&progressType, doneJobs, totalJobs] (jam::MemoryBlock& params)
        {
            jam::JsonWriter::appendKey (params, lsp::Member::token);
            jam::JsonWriter::appendString (params, text::Progress::progressToken);
            jam::JsonWriter::appendKey (params, lsp::Member::value);
            jam::JsonWriter::appendObject (params, [&progressType, doneJobs, totalJobs] (jam::MemoryBlock& value)
            {
                jam::JsonWriter::appendKey (value, lsp::Member::type);
                jam::JsonWriter::appendString (value, progressType);
                getProgressValues().get (progressType, value, doneJobs, totalJobs);
            });
        });
    });

    return json;
}
