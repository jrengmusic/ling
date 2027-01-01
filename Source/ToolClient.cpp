#include "ToolClient.h"

ToolClient::ToolClient (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument, jam::ModelContextServer& newServer)
    : Client { newModel, newManifestFile, newToolchainArgument }
    , server { newServer }
{
}

ToolClient::~ToolClient() = default;

void ToolClient::addRequest (const jam::Properties& request)
{
    requests.appendChild (request);

    if (not isConnected() and not hasNoPort() and requests.getNumChildren() == 1)
        reconnect();
}

void ToolClient::messageReceived (const jam::MemoryBlock& reply)
{
    const auto document { jam::JsonDocument::read (std::string_view { static_cast<const char*> (reply.getData()), reply.getSize() }) };
    EXPECT (document != nullptr);
    const auto& root { *document->getChildByToken (*document->getRoot(), document->getValue()) };

    if (document->contains (root, lsp::Member::method))
    {
        setMessage (*document, root);

        if (hasNoPort())
        {
            for (const auto& id : pendingRequests)
                sendNoDaemonError (id);

            pendingRequests.clear();
        }
    }
    else
    {
        handleReply (*document, root);
    }
}

void ToolClient::handleReply (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (document.contains (root, lsp::Member::result))
    {
        const auto id { document.getView (document.get (root, lsp::Member::id)) };
        pendingRequests.erase (id);
        const auto& resultToken { document.get (root, lsp::Member::result) };
        const auto* resultElement { document.getChildByToken (root, resultToken) };
        const auto resultView { resultElement != nullptr ? document.getView (resultElement->get<jam::Document::Tokens> (Id::range)->at (0))
                                                         : document.getView (resultToken) };

        server.sendResponse (id, resultView);
    }
    else if (const auto* error { document.getChildByToken (root, lsp::Member::error) }; error != nullptr)
    {
        const auto id { document.getView (document.get (root, lsp::Member::id)) };
        pendingRequests.erase (id);
        server.sendToolError (id, document.getString (document.get (*error, lsp::Member::message)));
    }
}

void ToolClient::connectionLost()
{
    for (const auto& id : pendingRequests)
        server.sendToolError (id, text::Diagnostics::failDaemonLost);

    pendingRequests.clear();
}

void ToolClient::sendRequest (const jam::Properties& row)
{
    if (row.hasType (jam::Identifier::toType (Id::request)) and row.hasProperty (Id::id))
        pendingRequests.emplace (jam::PropertyConvert::toString (row.getProperty (Id::id)));

    Client::sendRequest (row);
}

void ToolClient::onNoPort (const jam::Properties& row)
{
    if (row.hasType (jam::Identifier::toType (Id::request)) and row.hasProperty (Id::id))
        sendNoDaemonError (jam::PropertyConvert::toString (row.getProperty (Id::id)));

    requests.removeChild (row);
}

void ToolClient::sendNoDaemonError (std::string_view id)
{
    jam::String errorMessage { text::Diagnostics::failNoDaemon };
    errorMessage.append (Id::diagnosticSeparator);
    errorMessage.append (manifestFile.getFullPathName());
    server.sendToolError (id, errorMessage);
}
