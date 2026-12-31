#include "Client.h"
#include "Server.h"

jam::MemoryBlock Client::getMessageData (const jam::Properties& tree)
{
    jam::MemoryBlock data;
    jam::MemoryOutputStream stream { data, false };

    tree.writeToStream (stream);
    stream.flush();
    return data;
}

static void sendTree (jam::InterprocessConnection& connection, const jam::Properties& tree)
{
    [[maybe_unused]] const auto isSent { connection.sendMessage (Client::getMessageData (tree)) };
    EXPECT (isSent);
}

Client::Client (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument)
    : jam::InterprocessConnection {}
    , manifestFile { newManifestFile }
    , model { newModel }
    , toolchainArgument { newToolchainArgument }
{
    state.addListener (this);
    model.getTree (Id::connections).appendChild (state);
}

Client::~Client()
{
    state.removeListener (this);
    watcher.removeListener (this);
    state.getParent().removeChild (state);
}

void Client::start()
{
    if (not connectToDaemon())
    {
        startWatching();

        if (not connectToDaemon())
        {
            const jam::String executablePath { jam::File::getSpecialLocation (jam::File::SpecialLocationType::currentExecutableFile).getFullPathName() };
            const jam::String daemonArgument { Id::daemon.toString() };
            const jam::Strings daemonArguments { executablePath, daemonArgument };

            if (not jam::ChildProcess::startDetached (daemonArguments))
            {
                setMessage (text::Diagnostics::failDaemonStart);
                jam::ApplicationBase::getInstance()->setApplicationReturnValue (EXIT_FAILURE);
                jam::ApplicationBase::quit();
            }
        }
    }
}

bool Client::connectToDaemon()
{
    static constexpr int connectTimeoutMs { 200 };

    const auto port { Server::getPortFile (LINGModel::getExecutableHash()).loadFileAsString().getIntValue() };
    const auto isConnected { connectToSocket (jam::IPAddress::local().toString(), port, connectTimeoutMs) };

    if (isConnected)
        watcher.removeListener (this);

    return isConnected;
}

void Client::startWatching()
{
    const auto portDirectory { LINGModel::getCacheDirectory() };

    [[maybe_unused]] const auto isCreated { portDirectory.createDirectory() };
    EXPECT (isCreated.wasOk());
    watcher.addFolder (portDirectory);
    watcher.coalesceEvents (LINGModel::coalesceMs);
    watcher.addListener (this);
}

void Client::fileChanged (const jam::File& file, jam::FileWatcher::Event)
{
    if (file.hasFileExtension (files::lingPort))
    {
        [[maybe_unused]] const auto isConnected { connectToDaemon() };
    }
}

void Client::childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded)
{
    if (parentTree == requests)
    {
        if (isConnected())
            sendRequest (childWhichHasBeenAdded);
        else if (hasNoPort())
            onNoPort (childWhichHasBeenAdded);
    }
}

void Client::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (tree == state and property == Id::port and hasNoPort())
    {
        while (requests.getNumChildren() > 0)
        {
            onNoPort (requests.getChild (0));
        }
    }
}

void Client::connectionLost()
{
    setMessage (text::Diagnostics::failDaemonLost);
    jam::ApplicationBase::getInstance()->setApplicationReturnValue (EXIT_FAILURE);
    jam::ApplicationBase::quit();
}

void Client::reconnect()
{
    start();
}

void Client::connectionMade()
{
    jam::Properties connection { jam::Identifier::toType (Id::connection) };

    connection.setProperty (Id::manifest, manifestFile.getFullPathName());
    connection.setProperty (Id::toolchainArgument, toolchainArgument);
    sendTree (*this, connection);

    while (requests.getNumChildren() > 0)
    {
        const auto row { requests.getChild (0) };

        sendRequest (row);
    }
}

void Client::sendRequest (const jam::Properties& row)
{
    sendTree (*this, row);
    requests.removeChild (row);
}

void Client::onNoPort (const jam::Properties& row)
{
    requests.removeChild (row);
}

void Client::setMessage (std::string_view text)
{
    model.setValue (jam::Identifier::toType (Id::overlay), Id::message, jam::PropertyValue { jam::String { text } });
}

void Client::setMessage (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    const auto method { document.getString (document.get (root, lsp::Member::method)) };

    if (method.compare (lsp::Method::showMessage) == 0)
    {
        const auto& params { *document.getChildByToken (root, lsp::Member::params) };

        setMessage (document.getString (document.get (params, lsp::Member::message)));
    }
    else if (method.compare (lsp::Method::noPort) == 0)
    {
        disconnect (waitForDisconnect, jam::InterprocessConnection::Notify::no);
        state.setProperty (Id::port, Server::noPort);
    }
}

bool Client::hasNoPort() const
{
    return jam::PropertyConvert::toInt (state.getProperty (Id::port)) == Server::noPort;
}
