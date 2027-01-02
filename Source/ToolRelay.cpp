#include "ToolRelay.h"

jam::Strings ToolRelay::getRequestArguments (const jam::JsonDocument& document, const jam::Document::Element& arguments, const jam::Identifier& shape)
{
    jam::Strings requestArguments {};

    if (shape == Id::position)
    {
        requestArguments.add (document.getString (document.get (arguments, Id::file)));
        requestArguments.add (jam::String { jam::String::getNumber<int> (document.getView (document.get (arguments, Id::line))) });
        requestArguments.add (jam::String { jam::String::getNumber<int> (document.getView (document.get (arguments, Id::column))) });
    }
    else if (shape == Id::file)
    {
        requestArguments.add (document.getString (document.get (arguments, Id::file)));
    }
    else if (shape == Id::query)
    {
        requestArguments.add (document.getString (document.get (arguments, Id::query)));
    }

    return requestArguments;
}

ToolRelay::ToolRelay (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newManifestName, std::string_view newToolchainArgument)
    : model { newModel }
    , manifestFile { newManifestFile }
    , manifestName { newManifestName }
    , toolchainArgument { newToolchainArgument }
    , workingDirectory { jam::File::getCurrentWorkingDirectory().getFullPathName() }
{
    server.addTools ([this] (const jam::Identifier& name, const jam::String& requestId, const jam::JsonDocument& document, const jam::Document::Element& arguments)
    {
        addRequest (requestId, document, arguments, name, Query::getArgumentShape (name));
    });

    server.onInputClosed = []
    {
        jam::ApplicationBase::getInstance()->setApplicationReturnValue (EXIT_SUCCESS);
        jam::ApplicationBase::quit();
    };

    server.onCancelled = [this] (const jam::String& requestId)
    {
        for (const auto& [path, client] : clients)
        {
            jam::Properties cancel { jam::Identifier::toType (Id::cancel) };

            cancel.setProperty (Id::id, requestId);
            if (client->isConnected())
                client->addRequest (cancel);
        }
    };
}

void ToolRelay::start()
{
    server.start();
}

void ToolRelay::addRequest (std::string_view requestId, const jam::JsonDocument& document, const jam::Document::Element& arguments, const jam::Identifier& command, const jam::Identifier& shape)
{
    jam::Properties request { jam::Identifier::toType (Id::request) };

    request.setProperty (Id::command, command.toString());
    request.setProperty (Id::id, jam::String { requestId });
    request.setProperty (Id::positionEncoding, jam::String { lsp::PositionEncodingType::UTF16 });
    request.setProperty (Id::mcp, true);
    request.setProperty (Id::directory, workingDirectory);
    request.setProperty (Id::arguments, getRequestArguments (document, arguments, shape));
    getOrCreateClient (getManifestFile (request, shape)).addRequest (request);
}

jam::File ToolRelay::getManifestFile (const jam::Properties& request, const jam::Identifier& shape) const
{
    if (shape != Id::query)
    {
        const auto requestManifest { LINGModel::getManifestFile (Query::getFile (request).getParentDirectory(), manifestName) };

        if (requestManifest != jam::File {})
            return requestManifest;
    }

    return manifestFile;
}

ToolClient& ToolRelay::getOrCreateClient (const jam::File& requestManifest)
{
    const auto [entry, isAdded] { clients.try_emplace (requestManifest.getFullPathName()) };
    auto& [path, client] { *entry };

    if (isAdded)
        client = std::make_unique<ToolClient> (model, requestManifest, toolchainArgument, server);

    return *client;
}
