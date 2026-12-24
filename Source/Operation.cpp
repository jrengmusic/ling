#include "Operation.h"
#include "Server.h"

Operation::Operation (LINGModel& newModel, const jam::File& newManifestFile, std::string_view newToolchainArgument, jam::MemoryBlock&& newRequest)
    : Client { newModel, newManifestFile, newToolchainArgument }
    , request { std::move (newRequest) }
{
}

Operation::~Operation() = default;

void Operation::connectionMade()
{
    Client::connectionMade();
    [[maybe_unused]] const auto isSent { sendMessage (request) };
    EXPECT (isSent);
}

void Operation::messageReceived (const jam::MemoryBlock& reply)
{
    const auto document { jam::JsonDocument::read (std::string_view { static_cast<const char*> (reply.getData()), reply.getSize() }) };

    EXPECT (document != nullptr);

    const auto& root { *document->getChildByToken (*document->getRoot(), document->getValue()) };

    if (document->contains (root, lsp::Member::method))
    {
        setMessage (*document, root);
    }
    else if (not hasNoPort())
    {
        const auto newline { static_cast<char> (Chars::newline) };

        [[maybe_unused]] const auto written { fwrite (reply.getData(), sizeof (char), reply.getSize(), stdout) };
        EXPECT (written == reply.getSize());
        [[maybe_unused]] const auto newlineWritten { fwrite (&newline, sizeof (char), 1, stdout) };
        EXPECT (newlineWritten == 1);
        disconnect (waitForDisconnect, jam::InterprocessConnection::Notify::no);

        if (const auto* error { document->getChildByToken (root, lsp::Member::error) }; error != nullptr)
        {
            setMessage (document->getString (document->get (*error, lsp::Member::message)));
            jam::ApplicationBase::getInstance()->setApplicationReturnValue (EXIT_FAILURE);
        }

        jam::ApplicationBase::quit();
    }
}

void Operation::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    Client::propertyChanged (tree, property);

    if (tree == state and property == Id::port and hasNoPort())
    {
        jam::String json;

        jam::JsonWriter::appendObject (json, [] (jam::String& members)
        {
            Query::appendJsonRpc (members);
            jam::JsonWriter::appendKey (members, lsp::Member::id);
            jam::JsonWriter::appendNull (members);
            jam::JsonWriter::appendKey (members, lsp::Member::result);
            jam::JsonWriter::appendNull (members);
        });

        jam::Codec::Utf8::appendEncoded (json, Chars::newline);
        [[maybe_unused]] const auto written { fwrite (json.data(), sizeof (char), json.size(), stdout) };
        EXPECT (written == json.size());
        jam::ApplicationBase::getInstance()->setApplicationReturnValue (EXIT_SUCCESS);
        jam::ApplicationBase::quit();
    }
}
