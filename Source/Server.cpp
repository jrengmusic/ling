#include "Server.h"

Server::Workspace::Workspace (Server& newOwner, std::string_view newKey, const jam::File& manifestFile, std::string_view toolchainArgument)
    : owner { newOwner }
    , key { newKey }
    , message { model.getParameters(), jam::Identifier::toType (Id::overlay), Id::message,
                [this] (const jam::PropertyValue& text)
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
                } }
    , progress { model.getParameters(), jam::Identifier::toType (Id::overlay), Id::pendingJobCount,
                 [this] (const jam::PropertyValue& pendingValue)
                 {
                     const auto pendingJobs { jam::PropertyConvert::toInt (pendingValue) };
                     const auto totalJobs { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::jobCount) };
                     const auto progressType { pendingJobs == 0 ? lsp::WorkDoneProgressKind::End : pendingJobs == totalJobs ? lsp::WorkDoneProgressKind::Begin : lsp::WorkDoneProgressKind::Report };

                     owner.broadcast (state, getProgress (progressType, pendingJobs, totalJobs));
                 } }
{
    model.getProperties().addListener (this);
    model.getProperties().setProperty (Id::toolchainArgument, jam::String { toolchainArgument });
    model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
}

Server::Workspace::~Workspace()
{
    model.getProperties().removeListener (this);
}

bool Server::Workspace::hasConnection (const jam::Properties& connectionState) const
{
    return connectionState.getParent() == state;
}

void Server::Workspace::addConnection (Connection& connection, jam::Properties& connectionState)
{
    stopTimer();
    state.appendChild (connectionState);

    if (hasEmptyFiles())
    {
        connection.sendMessage (getNoPortNotification());
    }
    else
    {
        const auto pendingJobs { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::pendingJobCount) };
        const auto totalJobs { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::jobCount) };

        if (pendingJobs > 0)
            connection.sendMessage (getProgress (lsp::WorkDoneProgressKind::Begin, pendingJobs, totalJobs));
    }
}

void Server::Workspace::removeConnection (jam::Properties& connectionState)
{
    state.removeChild (connectionState);

    if (state.getNumChildren() == 0)
        startTimer (jam::PropertyConvert::toInt (model.getProperties().getProperty (Id::timeout)));
}

bool Server::Workspace::hasEmptyFiles() const
{
    const auto files { model.getTree (Id::files) };

    return files.isValid() and files.hasProperty (Id::buildFiles) and files.getNumChildren() == 0 and not files.hasProperty (Id::message);
}

void Server::Workspace::childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded)
{
    if (parentTree == model.getProperties() and childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::files)))
    {
        if (hasEmptyFiles())
            owner.broadcast (state, getNoPortNotification());

        if (state.getNumChildren() == 0)
            startTimer (jam::PropertyConvert::toInt (model.getProperties().getProperty (Id::timeout)));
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
}

void Server::start()
{
    [[maybe_unused]] const auto isListening { beginWaitingForSocket (anyPort, jam::IPAddress::local().toString()) };
    EXPECT (isListening);

    const auto portFile { getPortFile (LINGModel::getBuildHash()) };

    [[maybe_unused]] const auto isCreated { portFile.getParentDirectory().createDirectory() };
    EXPECT (isCreated.wasOk());
    [[maybe_unused]] const auto isWritten { portFile.replaceWithText (jam::String { getBoundPort() }) };
    EXPECT (isWritten.wasOk());
    startTimer (LINGModel::defaultTimeoutMs);
}

jam::File Server::getPortFile (uint64_t buildHash)
{
    return LINGModel::getCacheDirectory().getChildFile (jam::String::toFileName (LINGModel::getDaemonName (buildHash), files::lingPort));
}

jam::InterprocessConnection* Server::createConnectionObject()
{
    const auto connection { std::make_shared<std::unique_ptr<Connection>> (std::make_unique<Connection> (
        connections,
        [this] (Connection& clientConnection, jam::Properties& connectionState, const jam::File& manifestFile, std::string_view toolchainArgument)
        {
            attachConnection (clientConnection, connectionState, manifestFile, toolchainArgument);
        },
        [this] (jam::Properties& connectionState)
        {
            detachConnection (connectionState);
        })) };
    auto* object { connection->get() };

    jam::MessageManager::callAsync ([this, connection] { connections.add (std::move (*connection)); });
    return object;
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
    for (const auto& [workspaceKey, workspace] : workspaces)
    {
        if (workspace->hasConnection (connectionState))
        {
            workspace->removeConnection (connectionState);
            return;
        }
    }
}

void Server::removeWorkspace (const jam::String& key)
{
    workspaces.erase (key);

    if (workspaces.empty())
    {
        if (connections.isEmpty())
            timerCallback();
        else
            startTimer (LINGModel::defaultTimeoutMs);
    }
}

void Server::broadcast (const jam::Properties& workspaceConnections, const jam::MemoryBlock& message)
{
    for (const auto& connection : connections)
        if (connection->isIn (workspaceConnections))
            connection->sendMessage (message);
}

void Server::timerCallback()
{
    stop();

    if (const auto portFile { getPortFile (LINGModel::getBuildHash()) }; portFile.existsAsFile())
    {
        [[maybe_unused]] const auto isDeleted { portFile.deleteFile() };
        EXPECT (isDeleted);
    }

    stopTimer();
    jam::ApplicationBase::quit();
}

void Server::fileChanged (const jam::File& file, jam::FileWatcher::Event)
{
    if (file == jam::File::getSpecialLocation (jam::File::SpecialLocationType::currentExecutableFile))
        timerCallback();
}

jam::MemoryBlock Server::getNoPortNotification()
{
    jam::MemoryBlock json;

    jam::JsonWriter::appendObject (json, [] (jam::MemoryBlock& notification)
    {
        Query::appendJsonRpc (notification, lsp::Method::noPort);
    });

    return json;
}

jam::MemoryBlock Server::getProgress (std::string_view progressType, int pendingJobs, int totalJobs)
{
    static constexpr int percentageScale { 100 };

    static const auto progressValues ([]
    {
        jam::Function::Map<std::string_view, jam::Function::pointerCapacity, void (jam::MemoryBlock&, int, int)> progressValues;

        progressValues.add (lsp::WorkDoneProgressKind::Begin, [] (const std::string_view&, jam::MemoryBlock& value, int doneJobs, int totalJobs)
        {
            jam::JsonWriter::appendKey (value, lsp::Member::title);
            jam::JsonWriter::appendString (value, text::Progress::progressTitle);

            jam::JsonWriter::appendKey (value, lsp::Member::percentage);
            jam::String::appendDecimal (value, doneJobs * percentageScale / totalJobs);
        });

        progressValues.add (lsp::WorkDoneProgressKind::Report, [] (const std::string_view&, jam::MemoryBlock& value, int doneJobs, int totalJobs)
        {
            jam::JsonWriter::appendKey (value, lsp::Member::percentage);
            jam::String::appendDecimal (value, doneJobs * percentageScale / totalJobs);

            jam::JsonWriter::appendKey (value, lsp::Member::message);
            jam::JsonWriter::appendString (value, jam::String { doneJobs } + text::Progress::progressSeparator + jam::String { totalJobs });
        });

        progressValues.add (lsp::WorkDoneProgressKind::End, [] (const std::string_view&, jam::MemoryBlock&, int, int) {});

        return progressValues;
    }());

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

                progressValues.get (progressType, value, doneJobs, totalJobs);
            });
        });
    });

    return json;
}