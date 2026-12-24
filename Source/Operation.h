/**
 * @file Operation.h
 * @brief The client of one command line request.
 */

#pragma once
#include "Client.h"

/**
 * @class Operation
 * @brief Runs one request from the command line, prints the reply, and quits.
 *
 * It serves `ling <word> <manifest> <arguments>`. The reply on stdout is the JSON-RPC message of the daemon,
 * so a script can read it with any JSON tool. The exit code is `EXIT_FAILURE` when the reply holds an error.
 *
 * The request is a serialized properties tree and not a row of `requests`, because the process sends exactly
 * one message and keeps no state for it.
 *
 * @code{.cpp}
 * jam::Properties request { jam::Identifier::toType (Id::request) };
 * request.setProperty (Id::command, jam::String { "goToDefinition" });
 * request.setProperty (Id::directory, jam::File::getCurrentWorkingDirectory().getFullPathName());
 * request.setProperty (Id::positionEncoding, jam::String { lsp::PositionEncodingType::UTF16 });
 * request.setProperty (Id::arguments, jam::Strings { "Source/Main.cpp", "42", "9" });
 *
 * operation = std::make_unique<Operation> (model, manifestFile, "debug", Client::getMessageData (request));
 * operation->start();
 * @endcode
 */
class Operation : public Client
{
public:
    /**
     * @brief Keeps the request until the connection opens.
     *
     * @param newModel              Model of the run.
     * @param newManifestFile       Manifest of the project.
     * @param newToolchainArgument  Toolchain argument. Empty when the command line gives none.
     * @param newRequest            Request row, from `Client::getMessageData()`.
     */
    Operation (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument, jam::MemoryBlock&& newRequest);

    /** @brief The base class removes the listeners. */
    ~Operation() override;

private:
    /** @brief Sends the request after the base class sends the manifest. */
    void connectionMade() override;

    /**
     * @brief Prints the reply to stdout and quits.
     *
     * The daemon can send notifications before the reply, such as the progress of the index. A message with a
     * method is a notification and goes to `setMessage()`. The first message without a method is the reply. The
     * client disconnects with `Notify::no`, because the end of this connection is not a lost daemon. After
     * `hasNoPort()` the null result is already printed, so a late reply has no effect and a script reads one line.
     *
     * The text of an error reply also goes to `setMessage()`, and the process then returns `EXIT_FAILURE`. A person sees the
     * reason, and a script sees the exit code.
     *
     * @param reply  JSON-RPC message of the daemon.
     */
    void messageReceived (const jam::MemoryBlock& reply) override;

    /**
     * @brief Prints a null result and quits with `EXIT_SUCCESS` when no daemon serves the manifest.
     *
     * A project with no source files has no answer. That is a result and not an error.
     *
     * @param tree      Tree that holds the property.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /** @brief Request that waits for the connection. */
    jam::MemoryBlock request;

    JAM_DECLARE_NON_COPYABLE (Operation)
};
