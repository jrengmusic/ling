#include "Relay.h"
#include "Legend.h"

static void appendNameArray (jam::String& json, const jam::Strings& names)
{
    jam::JsonWriter::appendArray (json, [&names] (jam::String& entries)
    {
        for (const auto name : names)
        {
            jam::JsonWriter::appendSeparator (entries);
            jam::JsonWriter::appendString (entries, name);
        }
    });
}

static void addPositionArguments (juce::Array<juce::var>& requestArguments, const jam::JsonDocument& document, const jam::Document::Element& position)
{
    for (const auto member : { lsp::Member::line, lsp::Member::character })
        requestArguments.add (jam::String::getNumber<int> (document.getView (document.get (position, member))) + 1);
}

static void appendCapabilities (jam::String& json, std::string_view encoding)
{
    jam::JsonWriter::appendObject (json, [encoding] (jam::String& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::positionEncoding);
        jam::JsonWriter::appendString (members, encoding);
        jam::JsonWriter::appendKey (members, lsp::Member::textDocumentSync);
        jam::String::appendDecimal (members, lsp::TextDocumentSyncType::Full);

        for (const auto provider : { lsp::Member::hoverProvider, lsp::Member::definitionProvider, lsp::Member::declarationProvider, lsp::Member::referencesProvider,
                                     lsp::Member::documentSymbolProvider, lsp::Member::workspaceSymbolProvider, lsp::Member::implementationProvider, lsp::Member::callHierarchyProvider,
                                     lsp::Member::inlayHintProvider, lsp::Member::selectionRangeProvider, lsp::Member::documentHighlightProvider, lsp::Member::renameProvider,
                                     lsp::Member::typeDefinitionProvider, lsp::Member::codeActionProvider })
        {
            jam::JsonWriter::appendKey (members, provider);
            jam::JsonWriter::appendBoolean (members, true);
        }

        jam::JsonWriter::appendKey (members, lsp::Member::completionProvider);
        jam::JsonWriter::appendObject (members, [] (jam::String&) {});

        jam::JsonWriter::appendKey (members, lsp::Member::semanticTokensProvider);
        jam::JsonWriter::appendObject (members, [] (jam::String& provider)
        {
            jam::JsonWriter::appendKey (provider, lsp::Member::legend);
            jam::JsonWriter::appendObject (provider, [] (jam::String& legend)
            {
                jam::JsonWriter::appendKey (legend, lsp::Member::tokenTypes);
                appendNameArray (legend, Legend::getTypes());

                jam::JsonWriter::appendKey (legend, lsp::Member::tokenModifiers);
                appendNameArray (legend, Legend::getModifiers());
            });

            jam::JsonWriter::appendKey (provider, lsp::Member::range);
            jam::JsonWriter::appendBoolean (provider, true);

            jam::JsonWriter::appendKey (provider, lsp::Member::full);
            jam::JsonWriter::appendBoolean (provider, true);
        });
    });
}

static void appendServerInfo (jam::String& json)
{
    jam::JsonWriter::appendObject (json, [] (jam::String& members)
    {
        jam::JsonWriter::appendKey (members, lsp::Member::name);
        jam::JsonWriter::appendString (members, ProjectInfo::projectName);
        jam::JsonWriter::appendKey (members, lsp::Member::version);
        jam::JsonWriter::appendString (members, ProjectInfo::versionString);
    });
}

Relay::Relay (LINGModel& newModel, const juce::File& newManifestFile, std::string_view newToolchainArgument)
    : Client (newModel, newManifestFile, newToolchainArgument)
{
    requestMethods.add (jam::Identifier { lsp::Method::initialize }, [this] (const jam::Identifier&, const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken) { initialize (document, root, idToken); });
    notificationMethods.add (jam::Identifier { lsp::Method::initialized }, [this] (const jam::Identifier&, const jam::JsonDocument&, const jam::Document::Element&) { initialized(); });
    requestMethods.add (jam::Identifier { lsp::Method::shutdown }, [this] (const jam::Identifier&, const jam::JsonDocument& document, const jam::Document::Element&, const jam::Document::Token& idToken) { shutdown (document, idToken); });
    notificationMethods.add (jam::Identifier { lsp::Method::exit }, [this] (const jam::Identifier&, const jam::JsonDocument&, const jam::Document::Element&) { exit(); });
    notificationMethods.add (jam::Identifier { lsp::Method::cancelRequest }, [this] (const jam::Identifier&, const jam::JsonDocument& document, const jam::Document::Element& root) { cancelRequest (document, root); });
    notificationMethods.add (jam::Identifier { lsp::Method::didOpen }, [this] (const jam::Identifier&, const jam::JsonDocument& document, const jam::Document::Element& root) { setBuffer (document, root); });
    notificationMethods.add (jam::Identifier { lsp::Method::didChange }, [this] (const jam::Identifier&, const jam::JsonDocument& document, const jam::Document::Element& root) { setBuffer (document, root); });
    notificationMethods.add (jam::Identifier { lsp::Method::didClose }, [this] (const jam::Identifier&, const jam::JsonDocument& document, const jam::Document::Element& root) { removeBuffer (document, root); });

    stdio.onBytesReady = [this] (int numBytes)
    {
        if (numBytes < 0)
        {
            model.getParameter<jam::Parameter<int>> (jam::Identifier::toType (Id::messages), Id::isOpen)->setValue (0);
        }
        else
        {
            auto* numMessages { model.getParameter<jam::Parameter<int>> (jam::Identifier::toType (Id::messages), Id::numMessages) };
            numMessages->setValue (numMessages->getValue() + 1);
        }
    };

    model.state.addListener (this);
}

Relay::~Relay()
{
    model.state.removeListener (this);
    disconnect();
}

void Relay::start()
{
    static constexpr int bufferSize { 1 << 20 };
    static constexpr double maximumPeriodMilliseconds { 0.0 };

    Client::start();
    const bool isOpen { stdio.open (nullptr, bufferSize, maximumPeriodMilliseconds) };
    jassert (isOpen);
    juce::ignoreUnused (isOpen);
}
void Relay::connectionLost()
{
    if (isSessionActive())
    {
        juce::ValueTree connection { jam::Identifier::toType (Id::connection).toJuceIdentifier() };

        connection.setProperty (Id::positionEncoding.toJuceIdentifier(), messages[Id::positionEncoding.toJuceIdentifier()], nullptr);
        requests.addChild (connection, 0, nullptr);
    }

    reconnect();
}

void Relay::messageReceived (const juce::MemoryBlock& reply)
{
    const std::string_view text { static_cast<const char*> (reply.getData()), reply.getSize() };
    const auto document { jam::JsonDocument::read (text) };

    if (document != nullptr and document->contains (*document->getChildByToken (*document->getRoot(), document->getValue()), lsp::Member::method)
        and document->getString (document->get (*document->getChildByToken (*document->getRoot(), document->getValue()), lsp::Member::method)).compare (Server::noPortMethod) == 0)
        Client::setMessage (*document, *document->getChildByToken (*document->getRoot(), document->getValue()));
    else
        jam::StdioProtocol::writeMessage (stdio, text);
}

void Relay::valueTreeChildAdded (juce::ValueTree& parentTree, juce::ValueTree& childWhichHasBeenAdded)
{
    if (parentTree == requests)
    {
        if (isConnected())
            sendRequest (childWhichHasBeenAdded);
        else if (static_cast<int> (state[Id::port.toJuceIdentifier()]) == Server::noPort)
            sendEmptyResult (childWhichHasBeenAdded);
    }
}

void Relay::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree == messages and jam::Identifier { property } == Id::numMessages)
    {
        stdio.applyPendingData ([this] (const char* data, int size)
        {
            return jam::StdioProtocol::applyMessages (data, size, [this] (std::string_view body)
            {
                auto message { jam::JsonDocument::read (body) };
                jassert (message != nullptr);
                setMessage (*message);
                return true;
            });
        });
    }
    else if (tree == messages and jam::Identifier { property } == Id::isOpen and not static_cast<bool> (tree[property]))
        exit();
    else if (tree == state and jam::Identifier { property } == Id::port and static_cast<int> (tree[property]) == Server::noPort)
    {
        while (requests.getNumChildren() > 0)
        {
            const auto row { requests.getChild (0) };

            sendEmptyResult (row);
        }
    }
}

void Relay::setMessage (const jam::JsonDocument& document)
{
    const auto& root { *document.getChildByToken (*document.getRoot(), document.getValue()) };
    const auto method { document.getString (document.get (root, lsp::Member::method)) };
    const jam::Identifier methodKey { method };

    if (document.contains (root, lsp::Member::id))
    {
        const auto& idToken { document.get (root, lsp::Member::id) };

        if (requestMethods.contains (methodKey))
            requestMethods.get (methodKey, document, root, idToken);
        else if (operations->contains (method))
            addRequest (document, root, idToken, operations->at (jam::String { method }));
        else
            sendError (document, idToken, lsp::ErrorCodes::MethodNotFound);
    }
    else if (notificationMethods.contains (methodKey))
    {
        notificationMethods.get (methodKey, document, root);
    }
}

void Relay::addRequest (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken, const jam::Identifier& operation)
{
    if (static_cast<bool> (messages[Id::isShutDown.toJuceIdentifier()]))
    {
        sendError (document, idToken, lsp::ErrorCodes::InvalidRequest);
    }
    else if (static_cast<bool> (messages[Id::isInitialized.toJuceIdentifier()]))
    {
        auto request { getRequest (document, root, operation) };

        request.setProperty (Id::id.toJuceIdentifier(), jam::String { document.getView (idToken) }.toJuceString(), nullptr);
        requests.appendChild (request, nullptr);
    }
    else
    {
        sendError (document, idToken, lsp::ErrorCodes::ServerNotInitialized);
    }
}

void Relay::sendEmptyResult (const juce::ValueTree& row)
{
    if (row.hasType (jam::Identifier::toType (Id::request).toJuceIdentifier()) and row.hasProperty (Id::id.toJuceIdentifier()))
    {
        const jam::String id { row[Id::id.toJuceIdentifier()].toString() };

        sendResponse (id, lsp::Member::result, [] (jam::String& json) { jam::JsonWriter::appendNull (json); });
    }

    requests.removeChild (row, nullptr);
}

void Relay::sendError (const jam::JsonDocument& document, const jam::Document::Token& idToken, int code)
{
    const auto& root { *document.getChildByToken (*document.getRoot(), document.getValue()) };

    sendResponse (document.getView (idToken), lsp::Member::error, [&document, &root, code] (jam::String& json)
    {
        jam::JsonWriter::appendObject (json, [&document, &root, code] (jam::String& members)
        {
            jam::JsonWriter::appendKey (members, lsp::Member::code);
            jam::String::appendDecimal (members, code);
            jam::JsonWriter::appendKey (members, lsp::Member::message);
            jam::JsonWriter::appendString (members, document.getString (document.get (root, lsp::Member::method)));
        });
    });
}

void Relay::initialize (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken)
{
    const auto encoding { getPositionEncoding (document, root) };

    messages.setProperty (Id::positionEncoding.toJuceIdentifier(), jam::String { encoding }.toJuceString(), nullptr);
    messages.setProperty (Id::isInitialized.toJuceIdentifier(), true, nullptr);

    sendResponse (document.getView (idToken), lsp::Member::result, [encoding] (jam::String& json)
    {
        jam::JsonWriter::appendObject (json, [encoding] (jam::String& members)
        {
            jam::JsonWriter::appendKey (members, lsp::Member::capabilities);
            appendCapabilities (members, encoding);
            jam::JsonWriter::appendKey (members, lsp::Member::serverInfo);
            appendServerInfo (members);
        });
    });
}

void Relay::initialized()
{
    juce::ValueTree connection { jam::Identifier::toType (Id::connection).toJuceIdentifier() };

    connection.setProperty (Id::positionEncoding.toJuceIdentifier(), messages[Id::positionEncoding.toJuceIdentifier()], nullptr);
    requests.appendChild (connection, nullptr);
}

bool Relay::isSessionActive() const
{
    return static_cast<bool> (messages[Id::isInitialized.toJuceIdentifier()]) and not static_cast<bool> (messages[Id::isShutDown.toJuceIdentifier()]);
}

void Relay::cancelRequest (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (isSessionActive())
    {
        juce::ValueTree cancel { jam::Identifier::toType (Id::cancel).toJuceIdentifier() };
        const auto& params { *document.getChildByToken (root, document.get (root, lsp::Member::params)) };

        cancel.setProperty (Id::id.toJuceIdentifier(), jam::String { document.getView (document.get (params, lsp::Member::id)) }.toJuceString(), nullptr);
        requests.appendChild (cancel, nullptr);
    }
}

juce::ValueTree Relay::getRequest (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Identifier& operation) const
{
    juce::ValueTree request { jam::Identifier::toType (Id::request).toJuceIdentifier() };
    const auto& params { *document.getChildByToken (root, document.get (root, lsp::Member::params)) };

    request.setProperty (Id::command.toJuceIdentifier(), operation.toString().toJuceString(), nullptr);
    request.setProperty (Id::positionEncoding.toJuceIdentifier(), messages[Id::positionEncoding.toJuceIdentifier()], nullptr);
    request.setProperty (Id::directory.toJuceIdentifier(), juce::File::getCurrentWorkingDirectory().getFullPathName(), nullptr);
    request.setProperty (Id::arguments.toJuceIdentifier(), getRequestArguments (document, params, operation), nullptr);

    for (const auto& name : { Id::type, Id::scope, Id::newName })
    {
        if (document.contains (params, jam::Strings::getView (name.toString())))
        {
            const auto& token { document.get (params, jam::Strings::getView (name.toString())) };

            request.setProperty (name.toJuceIdentifier(), jam::String { document.getString (token) }.toJuceString(), nullptr);
        }
    }

    return request;
}

void Relay::setBuffer (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (isSessionActive())
    {
        const auto& params { *document.getChildByToken (root, document.get (root, lsp::Member::params)) };
        auto request { getRequest (document, root, Id::setBuffer) };

        if (document.contains (params, lsp::Member::contentChanges))
        {
            const auto& contentChanges { *document.getChildByToken (params, document.get (params, lsp::Member::contentChanges)) };
            const auto& changes { *contentChanges.get<jam::Document::Tokens> (Id::tokens) };
            const auto& change { *document.getChildByToken (contentChanges, changes.at (0)) };

            request.setProperty (Id::text.toJuceIdentifier(), jam::String { document.getString (document.get (change, lsp::Member::text)) }.toJuceString(), nullptr);
        }
        else
        {
            const auto& textDocument { *document.getChildByToken (params, document.get (params, lsp::Member::textDocument)) };

            request.setProperty (Id::text.toJuceIdentifier(), jam::String { document.getString (document.get (textDocument, lsp::Member::text)) }.toJuceString(), nullptr);
        }

        requests.appendChild (request, nullptr);
    }
}

void Relay::removeBuffer (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (isSessionActive())
    {
        auto request { getRequest (document, root, Id::removeBuffer) };

        requests.appendChild (request, nullptr);
    }
}

void Relay::shutdown (const jam::JsonDocument& document, const jam::Document::Token& idToken)
{
    messages.setProperty (Id::isShutDown.toJuceIdentifier(), true, nullptr);
    sendResponse (document.getView (idToken), lsp::Member::result, [] (jam::String& json) { jam::JsonWriter::appendNull (json); });
}

void Relay::exit()
{
    juce::JUCEApplicationBase::getInstance()->setApplicationReturnValue (static_cast<bool> (messages[Id::isShutDown.toJuceIdentifier()]) ? EXIT_SUCCESS : EXIT_FAILURE);
    juce::JUCEApplicationBase::quit();
}

std::string_view Relay::getPositionEncoding (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    const auto& params { *document.getChildByToken (root, document.get (root, lsp::Member::params)) };
    const auto& capabilities { *document.getChildByToken (params, document.get (params, lsp::Member::capabilities)) };
    std::string_view encoding { lsp::PositionEncodingType::UTF16 };

    if (document.contains (capabilities, lsp::Member::general))
    {
        const auto& generalToken { document.get (capabilities, lsp::Member::general) };
        const auto& general { *document.getChildByToken (capabilities, generalToken) };

        if (document.contains (general, lsp::Member::positionEncodings))
        {
            const auto& encodingsToken { document.get (general, lsp::Member::positionEncodings) };
            const auto& encodings { *document.getChildByToken (general, encodingsToken) };
            const auto& tokens { *encodings.get<jam::Document::Tokens> (Id::tokens) };
            const auto hasUtf8 { std::any_of (tokens.begin(), tokens.end(), [&document] (const jam::Document::Token& token) { return document.getString (token).compare (lsp::PositionEncodingType::UTF8) == 0; }) };

            if (hasUtf8)
                encoding = lsp::PositionEncodingType::UTF8;
        }
    }

    return encoding;
}

juce::File Relay::getFile (const jam::JsonDocument& document, const jam::Document::Element& params)
{
    const auto& owner { document.contains (params, lsp::Member::textDocument) ? *document.getChildByToken (params, document.get (params, lsp::Member::textDocument))
                      : document.contains (params, lsp::Member::item) ? *document.getChildByToken (params, document.get (params, lsp::Member::item))
                      : params };

    return juce::URL { jam::String { document.getString (document.get (owner, lsp::Member::uri)) }.toJuceString() }.getLocalFile();
}

const jam::Document::Element& Relay::getPosition (const jam::JsonDocument& document, const jam::Document::Element& params)
{
    if (document.contains (params, lsp::Member::position))
    {
        const auto& positionToken { document.get (params, lsp::Member::position) };

        return *document.getChildByToken (params, positionToken);
    }

    if (document.contains (params, lsp::Member::positions))
    {
        const auto& positionsToken { document.get (params, lsp::Member::positions) };
        const auto& positions { *document.getChildByToken (params, positionsToken) };
        const auto& positionTokens { *positions.get<jam::Document::Tokens> (Id::tokens) };

        return *document.getChildByToken (positions, positionTokens.at (0));
    }

    const auto& item { *document.getChildByToken (params, document.get (params, lsp::Member::item)) };
    const auto& selectionRange { *document.getChildByToken (item, document.get (item, lsp::Member::selectionRange)) };

    return *document.getChildByToken (selectionRange, document.get (selectionRange, lsp::Member::start));
}

juce::Array<juce::var> Relay::getRequestArguments (const jam::JsonDocument& document, const jam::Document::Element& params, const jam::Identifier& operation)
{
    juce::Array<juce::var> requestArguments;

    if (document.contains (params, lsp::Member::query))
    {
        const auto& queryToken { document.get (params, lsp::Member::query) };

        requestArguments.add (jam::String { document.getString (queryToken) }.toJuceString());
    }
    else
    {
        requestArguments.add (getFile (document, params).getFullPathName());

        if (Query::getArgumentShape (operation) == Id::range)
        {
            const auto& range { *document.getChildByToken (params, document.get (params, lsp::Member::range)) };

            addPositionArguments (requestArguments, document, *document.getChildByToken (range, document.get (range, lsp::Member::start)));
            addPositionArguments (requestArguments, document, *document.getChildByToken (range, document.get (range, lsp::Member::end)));
        }
        else if (document.contains (params, lsp::Member::position) or document.contains (params, lsp::Member::positions) or document.contains (params, lsp::Member::item))
        {
            addPositionArguments (requestArguments, document, getPosition (document, params));
        }
    }

    return requestArguments;
}
