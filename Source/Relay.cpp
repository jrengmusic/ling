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

static void addPositionArguments (jam::Strings& requestArguments, const jam::JsonDocument& document, const jam::Document::Element& position)
{
    for (const auto member : { lsp::Member::line, lsp::Member::character })
        requestArguments.add (jam::String { jam::String::getNumber<int> (document.getView (document.get (position, member))) + 1 });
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

Relay::Relay (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument)
    : Client { newModel, newManifestFile, newToolchainArgument }
    , workingDirectory { jam::File::getCurrentWorkingDirectory().getFullPathName() }
{
    model.addInt (jam::Identifier::toType (Id::messages), Id::numMessages, 0);
    model.addInt (jam::Identifier::toType (Id::messages), Id::isOpen, 1);
    numMessages = std::make_unique<jam::Parameters::Attachment> (model.getParameters(), jam::Identifier::toType (Id::messages), Id::numMessages, [this] (const jam::PropertyValue&)
    {
        stdio.applyPendingData ([this] (const char* data, int size)
        {
            const auto numConsumed { jam::StdioProtocol::applyMessages (data, size, [this] (std::string_view body)
            {
                auto message { jam::JsonDocument::read (body) };

                if (message != nullptr)
                    setMessage (*message);
                else
                    sendError (jam::Strings::getView (Id::null), lsp::ErrorCodes::ParseError, mcp::Message::parseError);

                return true;
            }) };

            if (size - numConsumed >= bufferSize)
            {
                sendError (jam::Strings::getView (Id::null), lsp::ErrorCodes::InvalidRequest, mcp::Message::invalidRequest);
                exit();
                return size;
            }

            return numConsumed;
        });
    });
    isOpen = std::make_unique<jam::Parameters::Attachment> (model.getParameters(), jam::Identifier::toType (Id::messages), Id::isOpen, [this] (const jam::PropertyValue& value)
    {
        if (not jam::PropertyConvert::toBool (value))
            exit();
    });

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
            model.storeValue (jam::Identifier::toType (Id::messages), Id::isOpen, 0);
        else
            model.storeValue (jam::Identifier::toType (Id::messages), Id::numMessages, model.getParameters().load<int> (jam::Identifier::toType (Id::messages), Id::numMessages) + 1);
    };
}

Relay::~Relay() = default;

void Relay::start()
{
    static constexpr double maximumPeriodMilliseconds { 0.0 };

    Client::start();
    [[maybe_unused]] const bool isStdioOpen { stdio.open (nullptr, bufferSize, maximumPeriodMilliseconds) };
    EXPECT (isStdioOpen);
}

void Relay::connectionLost()
{
    for (const auto& id : pendingRequests)
        sendError (id, lsp::ErrorCodes::RequestFailed, text::Diagnostics::failDaemonLost);

    pendingRequests.clear();

    if (isSessionActive())
        requests.addChild (getConnectionProperties(), 0);

    reconnect();
}

void Relay::sendRequest (const jam::Properties& row)
{
    if (row.hasType (jam::Identifier::toType (Id::request)) and row.hasProperty (Id::id))
        pendingRequests.emplace (jam::PropertyConvert::toString (row.getProperty (Id::id)));

    Client::sendRequest (row);
}

void Relay::messageReceived (const jam::MemoryBlock& reply)
{
    const std::string_view text { static_cast<const char*> (reply.getData()), reply.getSize() };
    const auto document { jam::JsonDocument::read (text) };
    EXPECT (document != nullptr);
    const auto& root { *document->getChildByToken (*document->getRoot(), document->getValue()) };

    if (document->contains (root, lsp::Member::method) and document->getString (document->get (root, lsp::Member::method)).compare (lsp::Method::noPort) == 0)
    {
        Client::setMessage (*document, root);

        for (const auto& id : pendingRequests)
            sendEmptyResult (id);

        pendingRequests.clear();
    }
    else
    {
        const bool isReply { document->contains (root, lsp::Member::result) or document->contains (root, lsp::Member::error) };

        if (not isReply or pendingRequests.erase (document->getView (document->get (root, lsp::Member::id))) > 0)
            jam::StdioProtocol::writeMessage (stdio, text);
    }
}

void Relay::onNoPort (const jam::Properties& row)
{
    if (row.hasType (jam::Identifier::toType (Id::request)) and row.hasProperty (Id::id))
        sendEmptyResult (jam::PropertyConvert::toString (row.getProperty (Id::id)));

    requests.removeChild (row);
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
        {
            requestMethods.get (methodKey, document, root, idToken);
        }
        else if (const auto entry { operations->find (method) }; entry != operations->end())
        {
            const auto& [methodName, operation] { *entry };
            addRequest (document, root, idToken, operation);
        }
        else
        {
            sendError (document, root, idToken, lsp::ErrorCodes::MethodNotFound);
        }
    }
    else if (notificationMethods.contains (methodKey))
    {
        notificationMethods.get (methodKey, document, root);
    }
}

void Relay::addRequest (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken, const jam::Identifier& operation)
{
    if (jam::PropertyConvert::toBool (messages.getProperty (Id::isShutDown)))
    {
        sendError (document, root, idToken, lsp::ErrorCodes::InvalidRequest);
    }
    else if (jam::PropertyConvert::toBool (messages.getProperty (Id::isInitialized)))
    {
        auto request { getRequest (document, root, operation) };

        request.setProperty (Id::id, jam::String { document.getView (idToken) });
        requests.appendChild (request);
    }
    else
    {
        sendError (document, root, idToken, lsp::ErrorCodes::ServerNotInitialized);
    }
}

void Relay::sendEmptyResult (std::string_view id)
{
    sendResponse (id, lsp::Member::result, [] (jam::String& json) { jam::JsonWriter::appendNull (json); });
}

void Relay::sendError (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken, int code)
{
    sendError (document.getView (idToken), code, document.getString (document.get (root, lsp::Member::method)));
}

void Relay::sendError (std::string_view id, int code, std::string_view message)
{
    sendResponse (id, lsp::Member::error, [code, message] (jam::String& json)
    {
        jam::JsonWriter::appendObject (json, [code, message] (jam::String& members)
        {
            jam::JsonWriter::appendKey (members, lsp::Member::code);
            jam::String::appendDecimal (members, code);
            jam::JsonWriter::appendKey (members, lsp::Member::message);
            jam::JsonWriter::appendString (members, message);
        });
    });
}

void Relay::initialize (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken)
{
    const auto encoding { getPositionEncoding (document, root) };

    messages.setProperty (Id::positionEncoding, jam::String { encoding });
    messages.setProperty (Id::isInitialized, true);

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
    requests.appendChild (getConnectionProperties());
}

jam::Properties Relay::getConnectionProperties() const
{
    jam::Properties connection { jam::Identifier::toType (Id::connection) };

    connection.setProperty (Id::positionEncoding, messages.getProperty (Id::positionEncoding));
    return connection;
}

bool Relay::isSessionActive() const
{
    return jam::PropertyConvert::toBool (messages.getProperty (Id::isInitialized)) and not jam::PropertyConvert::toBool (messages.getProperty (Id::isShutDown));
}

void Relay::cancelRequest (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (isSessionActive())
    {
        jam::Properties cancel { jam::Identifier::toType (Id::cancel) };
        const auto& params { *document.getChildByToken (root, lsp::Member::params) };

        cancel.setProperty (Id::id, jam::String { document.getView (document.get (params, lsp::Member::id)) });
        requests.appendChild (cancel);
    }
}

jam::Properties Relay::getRequest (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Identifier& operation) const
{
    jam::Properties request { jam::Identifier::toType (Id::request) };
    const auto& params { *document.getChildByToken (root, lsp::Member::params) };

    request.setProperty (Id::command, operation.toString());
    request.setProperty (Id::positionEncoding, messages.getProperty (Id::positionEncoding));
    request.setProperty (Id::directory, workingDirectory);
    request.setProperty (Id::arguments, getRequestArguments (document, params, operation));

    for (const auto& name : { Id::type, Id::scope, Id::newName })
    {
        if (document.contains (params, name))
        {
            const auto& token { document.get (params, name) };

            request.setProperty (name, jam::String { document.getString (token) });
        }
    }

    return request;
}

void Relay::setBuffer (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (isSessionActive())
    {
        const auto& params { *document.getChildByToken (root, lsp::Member::params) };
        auto request { getRequest (document, root, Id::setBuffer) };

        if (const auto* contentChanges { document.getChildByToken (params, lsp::Member::contentChanges) }; contentChanges != nullptr)
        {
            const auto& changes { *contentChanges->get<jam::Document::Tokens> (Id::tokens) };
            const auto& change { *document.getChildByToken (*contentChanges, changes.at (changes.size() - 1)) };

            request.setProperty (Id::text, jam::String { document.getString (document.get (change, lsp::Member::text)) });
        }
        else
        {
            const auto& textDocument { *document.getChildByToken (params, lsp::Member::textDocument) };

            request.setProperty (Id::text, jam::String { document.getString (document.get (textDocument, lsp::Member::text)) });
        }

        requests.appendChild (request);
    }
}

void Relay::removeBuffer (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    if (isSessionActive())
    {
        auto request { getRequest (document, root, Id::removeBuffer) };

        requests.appendChild (request);
    }
}

void Relay::shutdown (const jam::JsonDocument& document, const jam::Document::Token& idToken)
{
    messages.setProperty (Id::isShutDown, true);
    sendResponse (document.getView (idToken), lsp::Member::result, [] (jam::String& json) { jam::JsonWriter::appendNull (json); });
}

void Relay::exit()
{
    jam::ApplicationBase::getInstance()->setApplicationReturnValue (jam::PropertyConvert::toBool (messages.getProperty (Id::isShutDown)) ? EXIT_SUCCESS : EXIT_FAILURE);
    jam::ApplicationBase::quit();
}

std::string_view Relay::getPositionEncoding (const jam::JsonDocument& document, const jam::Document::Element& root)
{
    const auto& params { *document.getChildByToken (root, lsp::Member::params) };
    const auto& capabilities { *document.getChildByToken (params, lsp::Member::capabilities) };
    std::string_view encoding { lsp::PositionEncodingType::UTF16 };

    if (const auto* general { document.getChildByToken (capabilities, lsp::Member::general) }; general != nullptr)
    {
        if (const auto* encodings { document.getChildByToken (*general, lsp::Member::positionEncodings) }; encodings != nullptr)
        {
            const auto& tokens { *encodings->get<jam::Document::Tokens> (Id::tokens) };
            const auto hasUtf8 { std::any_of (tokens.begin(), tokens.end(), [&document] (const jam::Document::Token& token) { return document.getString (token).compare (lsp::PositionEncodingType::UTF8) == 0; }) };

            if (hasUtf8)
                encoding = lsp::PositionEncodingType::UTF8;
        }
    }

    return encoding;
}

jam::File Relay::getFile (const jam::JsonDocument& document, const jam::Document::Element& params)
{
    const auto* textDocument { document.getChildByToken (params, lsp::Member::textDocument) };
    const auto* item { textDocument == nullptr ? document.getChildByToken (params, lsp::Member::item) : nullptr };
    const auto& owner { textDocument != nullptr ? *textDocument : (item != nullptr ? *item : params) };

    return jam::URL { document.getString (document.get (owner, lsp::Member::uri)) }.getLocalFile();
}

const jam::Document::Element* Relay::getPosition (const jam::JsonDocument& document, const jam::Document::Element& params)
{
    if (const auto* position { document.getChildByToken (params, lsp::Member::position) }; position != nullptr)
        return position;

    if (const auto* positions { document.getChildByToken (params, lsp::Member::positions) }; positions != nullptr)
    {
        const auto& positionTokens { *positions->get<jam::Document::Tokens> (Id::tokens) };

        return document.getChildByToken (*positions, positionTokens.at (0));
    }

    if (const auto* item { document.getChildByToken (params, lsp::Member::item) }; item != nullptr)
    {
        const auto& selectionRange { *document.getChildByToken (*item, lsp::Member::selectionRange) };

        return document.getChildByToken (selectionRange, lsp::Member::start);
    }

    return nullptr;
}

jam::Strings Relay::getRequestArguments (const jam::JsonDocument& document, const jam::Document::Element& params, const jam::Identifier& operation)
{
    jam::Strings requestArguments;

    if (document.contains (params, lsp::Member::query))
    {
        const auto& queryToken { document.get (params, lsp::Member::query) };

        requestArguments.add (document.getString (queryToken));
    }
    else
    {
        requestArguments.add (getFile (document, params).getFullPathName());

        if (Query::getArgumentShape (operation) == Id::range)
        {
            const auto& range { *document.getChildByToken (params, lsp::Member::range) };

            addPositionArguments (requestArguments, document, *document.getChildByToken (range, lsp::Member::start));
            addPositionArguments (requestArguments, document, *document.getChildByToken (range, lsp::Member::end));
        }
        else if (const auto* position { getPosition (document, params) }; position != nullptr)
        {
            addPositionArguments (requestArguments, document, *position);
        }
    }

    return requestArguments;
}
