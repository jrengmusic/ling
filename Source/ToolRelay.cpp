#include "ToolRelay.h"

juce::Array<juce::var> ToolRelay::getRequestArguments (const jam::JsonDocument& document, const jam::Document::Element& arguments, const jam::Identifier& shape)
{
    juce::Array<juce::var> requestArguments;

    if (shape == Id::position)
    {
        requestArguments.add (jam::String { document.getString (document.get (arguments, jam::Strings::getView (Id::file.toString()))) }.toJuceString());
        requestArguments.add (jam::String::getNumber<int> (document.getView (document.get (arguments, jam::Strings::getView (Id::line.toString())))));
        requestArguments.add (jam::String::getNumber<int> (document.getView (document.get (arguments, jam::Strings::getView (Id::column.toString())))));
    }
    else if (shape == Id::file)
    {
        requestArguments.add (jam::String { document.getString (document.get (arguments, jam::Strings::getView (Id::file.toString()))) }.toJuceString());
    }
    else if (shape == Id::query)
    {
        requestArguments.add (jam::String { document.getString (document.get (arguments, jam::Strings::getView (Id::query.toString()))) }.toJuceString());
    }

    return requestArguments;
}

ToolRelay::ToolRelay (LINGModel& newModel, const juce::File& newManifestFile, std::string_view newManifestName, std::string_view newToolchainArgument)
    : model (newModel)
    , manifestFile (newManifestFile)
    , manifestName (newManifestName)
    , toolchainArgument (newToolchainArgument)
{
    for (const auto& command : { Id::goToDefinition, Id::findReferences, Id::hover, Id::completion,
                                 Id::goToImplementation, Id::prepareCallHierarchy, Id::incomingCalls, Id::outgoingCalls,
                                 Id::documentSymbol, Id::switchSourceHeader, Id::inlayHint, Id::diagnostics,
                                 Id::workspaceSymbol, Id::impact })
    {
        server.addTool (jam::Strings::getView (command.toString()),
                        [this] (const jam::Identifier& name, const jam::String& requestId, const jam::JsonDocument& document, const jam::Document::Element& arguments)
                        {
                            addRequest (requestId, document, arguments, name, Query::getArgumentShape (name));
                        });
    }

    server.onInputClosed = []
    {
        juce::JUCEApplicationBase::getInstance()->setApplicationReturnValue (EXIT_SUCCESS);
        juce::JUCEApplicationBase::quit();
    };

    server.onCancelled = [this] (const jam::String& requestId)
    {
        for (const auto& [path, client] : clients)
        {
            juce::ValueTree cancel { jam::Identifier::toType (Id::cancel).toJuceIdentifier() };

            cancel.setProperty (Id::id.toJuceIdentifier(), requestId.toJuceString(), nullptr);
            client->addRequest (cancel);
        }
    };
}

void ToolRelay::start()
{
    getOrCreateClient (manifestFile);
    server.start();
}

void ToolRelay::addRequest (std::string_view requestId, const jam::JsonDocument& document, const jam::Document::Element& arguments, const jam::Identifier& command, const jam::Identifier& shape)
{
    juce::ValueTree request { jam::Identifier::toType (Id::request).toJuceIdentifier() };

    request.setProperty (Id::command.toJuceIdentifier(), command.toString().toJuceString(), nullptr);
    request.setProperty (Id::id.toJuceIdentifier(), jam::String { requestId }.toJuceString(), nullptr);
    request.setProperty (Id::positionEncoding.toJuceIdentifier(), jam::String { lsp::PositionEncodingType::UTF16 }.toJuceString(), nullptr);
    request.setProperty (Id::directory.toJuceIdentifier(), juce::File::getCurrentWorkingDirectory().getFullPathName(), nullptr);
    request.setProperty (Id::arguments.toJuceIdentifier(), getRequestArguments (document, arguments, shape), nullptr);
    getOrCreateClient (getManifestFile (request, shape)).addRequest (request);
}

juce::File ToolRelay::getManifestFile (const juce::ValueTree& request, const jam::Identifier& shape) const
{
    if (shape != Id::query)
    {
        const auto requestManifest { LINGModel::getManifestFile (Query::getFile (request).getParentDirectory(), manifestName) };

        if (requestManifest != juce::File {})
            return requestManifest;
    }

    return manifestFile;
}

ToolClient& ToolRelay::getOrCreateClient (const juce::File& requestManifest)
{
    const auto [entry, isAdded] { clients.try_emplace (jam::String { requestManifest.getFullPathName() }) };
    auto& [path, client] { *entry };

    if (isAdded)
    {
        client = std::make_unique<ToolClient> (model, requestManifest, toolchainArgument, server);
        client->start();
    }

    return *client;
}
