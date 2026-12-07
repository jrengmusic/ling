#include "Connection.h"

Connection::Connection (jam::Owner<Connection>& newConnections, Attach newOnAttach, Detach newOnDetach)
    : juce::InterprocessConnection (true)
    , connections (newConnections)
    , onAttach (std::move (newOnAttach))
    , onDetach (std::move (newOnDetach))
{
    jassert (onAttach != nullptr and onDetach != nullptr);
}

Connection::~Connection()
{
    state.removeListener (this);
    disconnect();
}

bool Connection::isIn (const juce::ValueTree& connectionsTree) const
{
    return state.getParent() == connectionsTree;
}

void Connection::connectionMade()
{
    state = juce::ValueTree { jam::Identifier::toType (Id::connection).toJuceIdentifier() };
    state.addListener (this);
}

void Connection::connectionLost()
{
    onDetach (*this, state);
    connections.remove (connections.indexOf (this));
}

void Connection::messageReceived (const juce::MemoryBlock& message)
{
    const auto tree { juce::ValueTree::readFromData (message.getData(), message.getSize()) };

    if (tree.hasType (jam::Identifier::toType (Id::connection).toJuceIdentifier()))
    {
        if (not state.getParent().isValid() and tree.hasProperty (Id::manifest.toJuceIdentifier()))
            onAttach (*this, state, juce::File { tree[Id::manifest.toJuceIdentifier()].toString() }, jam::String { tree[Id::toolchainArgument.toJuceIdentifier()].toString() });

        state.copyPropertiesFrom (tree, nullptr);
    }
    else if (tree.hasType (jam::Identifier::toType (Id::cancel).toJuceIdentifier()))
    {
        if (auto request { state.getChildWithProperty (Id::id.toJuceIdentifier(), tree[Id::id.toJuceIdentifier()]) }; request.isValid())
            Query::setError (request, lsp::ErrorCodes::RequestCancelled);
    }
    else
    {
        state.appendChild (tree, nullptr);
    }
}

void Connection::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (jam::Identifier { property } == Id::result and tree.hasType (jam::Identifier::toType (Id::request).toJuceIdentifier()))
    {
        sendMessage (*tree[Id::result.toJuceIdentifier()].getBinaryData());
        state.removeChild (tree, nullptr);
    }
}
