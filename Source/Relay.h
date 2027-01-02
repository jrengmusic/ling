/**
 * @file Relay.h
 * @brief The LSP server that an editor starts.
 */

#pragma once
#include "Client.h"
#include "Query.h"

/**
 * @class Relay
 * @brief Lets an editor use the daemon through LSP over stdin and stdout.
 *
 * An editor starts one language server process for each session, and it expects a fast first answer. The relay
 * is that process. It holds no index: it answers the lifecycle methods itself, and turns every other method
 * into a request row for the daemon. The daemon writes the complete JSON-RPC reply, so the relay adds only the
 * LSP frame.
 *
 * The relay also hides the life of the daemon from the editor. When a daemon stops, the relay answers each open
 * request with an error, starts a new daemon, and sends the session properties again. The pipe to the editor
 * stays open.
 *
 * The bytes of stdin arrive on a reader thread. That thread only changes a parameter of the model. The parse
 * and all state changes run on the message thread.
 *
 * @code{.cpp}
 * relay = std::make_unique<Relay> (model, manifestFile, toolchainArgument);
 * relay->start();
 * @endcode
 *
 * @see ToolRelay for the same service over MCP.
 */
class Relay : public Client
{
public:
    /**
     * @brief Creates the relay and connects each protocol method to its function.
     *
     * The session state (initialized, shut down, position encoding) is in the `Id::messages` child of the model.
     *
     * @param newModel              Model of the run.
     * @param newManifestFile       Manifest of the project.
     * @param newToolchainArgument  Toolchain argument. Empty when the command line gives none.
     */
    Relay (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument);

    /** @brief The members close the streams, and the base class removes the listeners. */
    ~Relay() override;

    /**
     * @brief Starts the client, then reads stdin.
     *
     * Call it one time, after the construction. A request that arrives before the daemon connects waits in `requests`.
     */
    void start();

private:
    /**
     * @brief Keeps the session of the editor when the daemon stops.
     *
     * Each request without a reply gets a `RequestFailed` error, because the new daemon does not know it and the
     * editor waits for it. When the session is active, a new `Id::connection` row goes to the front of
     * `requests`, so that the new daemon knows the position encoding before it reads a position.
     */
    void connectionLost() override;

    /**
     * @brief Writes a daemon message to stdout as one LSP frame.
     *
     * The message goes out as the daemon wrote it, notifications such as `$/progress` included. A message with a
     * result or an error goes out only while its request is open, because an editor must get exactly one reply.
     *
     * `lsp::Method::noPort` stays in the process, because it is not an LSP method. Each open request then gets a
     * null result, because its reply cannot come any more.
     *
     * @param reply  JSON-RPC message of the daemon.
     */
    void messageReceived (const jam::MemoryBlock& reply) override;

    /**
     * @brief Answers a waiting row with a null result when no daemon serves the manifest, then removes the row.
     *
     * A project with no source files has no answer. An error would show a message in the editor for each request.
     * A row without an id gets no reply, and is only removed.
     *
     * @param row  Row that waits in `requests`.
     */
    void onNoPort (const jam::Properties& row) override;

    /**
     * @brief Records the id of a request, then sends the row.
     *
     * `connectionLost()` answers the recorded ids. A row without an id needs no answer.
     *
     * @param row  Row to send.
     */
    void sendRequest (const jam::Properties& row) override;

    /**
     * @brief Sends one editor message to its function.
     *
     * A message with an id is a request and always gets a reply. It goes to a lifecycle method, then to the table
     * of operations, and to a `MethodNotFound` error when neither has the method. A message without an id is a
     * notification, and one with an unknown method has no effect.
     *
     * @param document  Parsed JSON-RPC message.
     */
    void setMessage (const jam::JsonDocument& document);

    /**
     * @brief Queues a request row for the daemon when the session permits a request.
     *
     * LSP states the errors for the other cases: `InvalidRequest` after shutdown, and `ServerNotInitialized`
     * before the initialize request.
     *
     * @param document   Parsed JSON-RPC message.
     * @param root       Root element of the message.
     * @param idToken    Id of the message.
     * @param operation  Word of the operation, such as `goToDefinition`.
     */
    void addRequest (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken, const jam::Identifier& operation);

    /**
     * @brief Sends a null result for one request.
     *
     * @param id  Id of the request, as JSON text.
     */
    void sendEmptyResult (std::string_view id);

    /**
     * @brief Writes one JSON-RPC response to stdout as one LSP frame.
     *
     * Use it for the replies that the relay makes itself. The id goes out with the same bytes that came in,
     * because an id can be a number or a string and the editor compares it.
     *
     * @code{.cpp}
     * sendResponse (document.getView (idToken), lsp::Member::result, [] (jam::String& json)
     * {
     *     jam::JsonWriter::appendNull (json);
     * });
     * @endcode
     *
     * @tparam Function    Callable with the signature `void (jam::String&)`.
     * @param id           Id of the request, as JSON text.
     * @param member       Name of the member: `result` or `error`.
     * @param appendValue  Appends the value of the member.
     */
    template <typename Function>
    void sendResponse (std::string_view id, std::string_view member, const Function& appendValue)
    {
        jam::String json;

        jam::JsonWriter::appendObject (json, [id, member, &appendValue] (jam::String& members)
        {
            Query::appendJsonRpc (members);
            jam::JsonWriter::appendKey (members, lsp::Member::id);
            jam::String::appendBytes (members, id);
            jam::JsonWriter::appendKey (members, member);
            appendValue (members);
        });

        jam::StdioProtocol::writeMessage (stdio, json);
    }

    /**
     * @brief Sends an error reply whose text is the method name of the request.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the message.
     * @param idToken   Id of the message.
     * @param code      Error code from `lsp::ErrorCodes`.
     */
    void sendError (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken, int code);
    /**
     * @brief Sends an error reply with a given text.
     *
     * Use it when no parsed message exists: after a parse error, or after the daemon stopped.
     *
     * @param id       Id of the request as JSON text, or `null` when the id is not known.
     * @param code     Error code from `lsp::ErrorCodes`.
     * @param message  Text of the error.
     */
    void sendError (std::string_view id, int code, std::string_view message);

    /**
     * @brief Answers the initialize request with the capabilities, and opens the session for requests.
     *
     * The position encoding is fixed here for the whole session, because the reply states it.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the message.
     * @param idToken   Id of the request.
     */
    void initialize (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Document::Token& idToken);

    /** @brief Queues the session properties for the daemon after the initialized notification. */
    void initialized();

    /**
     * @brief Tells whether the editor can send work: after initialize and before shutdown.
     *
     * @return `true` while the session is open.
     */
    bool isSessionActive() const;

    /**
     * @brief Returns the session properties as a row for the daemon.
     *
     * `initialized()` sends it to the first daemon and `connectionLost()` to each later one.
     *
     * @return `Id::connection` tree with the position encoding.
     */
    jam::Properties getConnectionProperties() const;

    /**
     * @brief Queues a cancel row, so that the daemon answers the request with `RequestCancelled`.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the message. `params.id` names the request.
     */
    void cancelRequest (const jam::JsonDocument& document, const jam::Document::Element& root);

    /**
     * @brief Sends the text of an open editor buffer to the daemon, so that answers match the unsaved text.
     *
     * Serves `didOpen` and `didChange`. The relay states full text synchronization in its capabilities, so each
     * change holds the complete text. When a `didChange` holds more than one change, only the last one is current.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the message.
     */
    void setBuffer (const jam::JsonDocument& document, const jam::Document::Element& root);

    /**
     * @brief Tells the daemon that the editor closed the file, so that answers match the file on the disk.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the message.
     */
    void removeBuffer (const jam::JsonDocument& document, const jam::Document::Element& root);

    /**
     * @brief Converts an LSP message to the request row that the command line also sends.
     *
     * One row format for LSP, MCP and the command line gives one `Query` path and the same answer in each. The
     * row holds the working folder, because the daemon has a different one.
     *
     * @param document   Parsed JSON-RPC message.
     * @param root       Root element of the message.
     * @param operation  Word of the operation.
     * @return The row, without an id.
     */
    jam::Properties getRequest (const jam::JsonDocument& document, const jam::Document::Element& root, const jam::Identifier& operation) const;

    /**
     * @brief Closes the session for requests and answers with a null result. The process runs until `exit()`.
     *
     * @param document  Parsed JSON-RPC message.
     * @param idToken   Id of the request.
     */
    void shutdown (const jam::JsonDocument& document, const jam::Document::Token& idToken);

    /**
     * @brief Quits the process.
     *
     * LSP states the exit code: success after a shutdown request, failure without one. The end of stdin also
     * comes here, so a relay does not outlive its editor.
     */
    void exit();

    /**
     * @brief Selects the position encoding of the session from the capabilities of the editor.
     *
     * UTF-8 is the encoding of the source text, so it wins when the editor lists it. UTF-16 is the default of LSP.
     *
     * @param document  Parsed JSON-RPC message.
     * @param root      Root element of the initialize request.
     * @return Name from `lsp::PositionEncodingType`.
     */
    static std::string_view getPositionEncoding (const jam::JsonDocument& document, const jam::Document::Element& root);

    /**
     * @brief Returns the file that a request names.
     *
     * LSP puts the uri in `textDocument`, in `item` for the call hierarchy, or directly in the params.
     *
     * @param document  Parsed JSON-RPC message.
     * @param params    Params element of the message.
     * @return The local file.
     */
    static jam::File getFile (const jam::JsonDocument& document, const jam::Document::Element& params);

    /**
     * @brief Returns the position that a request names.
     *
     * LSP puts it in `position`, in the list `positions` for a selection range, or in the selection range of an
     * `item` for the call hierarchy.
     *
     * @param document  Parsed JSON-RPC message.
     * @param params    Params element of the message.
     * @return The position, or `nullptr` for a request about a complete file.
     */
    static const jam::Document::Element* getPosition (const jam::JsonDocument& document, const jam::Document::Element& params);

    /**
     * @brief Converts the params to the argument list of the command line.
     *
     * The list is `query`, or `file`, `file line column`, or `file line column line column` for a range. LSP counts
     * lines and characters from 0 and the command line counts from 1, so each number gets one more.
     *
     * @param document   Parsed JSON-RPC message.
     * @param params     Params element of the message.
     * @param operation  Word of the operation. It selects the shape of the list.
     * @return The arguments of the row.
     */
    static jam::Strings getRequestArguments (const jam::JsonDocument& document, const jam::Document::Element& params, const jam::Identifier& operation);

    /** @brief Launch working directory captured at construction before switching OS `cwd` to `jam::File::getTempDirectory()`. */
    const jam::String workingDirectory;
    /** @brief State of the LSP session, a child of the model. */
    jam::Properties messages { model.getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::messages)) };

    /** @brief Maps each LSP method to the word of its operation. */
    jam::SharedInstance<map::Operations> operations { std::in_place };

    /** @brief Lifecycle requests that the relay answers itself, by method name. */
    jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (const jam::JsonDocument&, const jam::Document::Element&, const jam::Document::Token&)> requestMethods;

    /** @brief Notifications that the relay acts on, by method name. */
    jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (const jam::JsonDocument&, const jam::Document::Element&)> notificationMethods;

    /** @brief Size of the stdin buffer. A message that does not fit cannot be read, so the relay sends an error and quits. */
    static constexpr int bufferSize { 1 << 20 };
    /** @brief Moves the work from the reader thread to the message thread. Each read adds one to the parameter, and the callback parses the bytes. */
    std::unique_ptr<jam::Parameters::Attachment> numMessages;
    /** @brief Quits on the message thread when the reader thread reports the end of stdin. */
    std::unique_ptr<jam::Parameters::Attachment> isOpen;
    /** @brief Ids of the requests that the daemon has not answered. */
    jam::HashSet<jam::String> pendingRequests;

    /** @brief Stdin and stdout of the process. It is the last member, so its reader thread stops before the members that it uses. */
    jam::StdioServer stdio;

    JAM_DECLARE_NON_COPYABLE (Relay)
};
