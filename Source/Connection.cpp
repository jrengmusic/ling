#include "Connection.h"

Connection::Connection (jam::Owner<Connection>& newConnections, Attach newOnAttach, Detach newOnDetach)
    : jam::InterprocessConnection {}
    , connections { newConnections }
    , onAttach { std::move (newOnAttach) }
    , onDetach { std::move (newOnDetach) }
{
    EXPECT (static_cast<bool> (onAttach) and static_cast<bool> (onDetach));
}

Connection::~Connection()
{
    state.removeListener (this);
}

bool Connection::isIn (const jam::Properties& connectionsTree) const
{
    return state.getParent() == connectionsTree;
}

void Connection::connectionMade()
{
    state = jam::Properties { jam::Identifier::toType (Id::connection) };
    state.addListener (this);
}

void Connection::connectionLost()
{
    onDetach (state);
    const auto index { connections.indexOf (this) };
    EXPECT (index >= 0);
    connections.remove (index);
}

void Connection::messageReceived (const jam::MemoryBlock& message)
{
    const auto tree { jam::Properties::readFromData (message.getData(), message.getSize()) };

    if (tree.hasType (jam::Identifier::toType (Id::connection)))
    {
        if (not state.getParent().isValid() and tree.hasProperty (Id::manifest))
            onAttach (*this, state, jam::File { jam::PropertyConvert::toString (tree.getProperty (Id::manifest)) }, jam::PropertyConvert::toString (tree.getProperty (Id::toolchainArgument)));

        state.copyPropertiesFrom (tree);
    }
    else if (tree.hasType (jam::Identifier::toType (Id::cancel)))
    {
        if (auto request { state.getChildWithProperty (Id::id, tree.getProperty (Id::id)) }; request.isValid())
            Query::setError (request, lsp::ErrorCodes::RequestCancelled);
    }
    else
    {
        state.appendChild (tree);
    }
}

void Connection::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (property == Id::result and tree.hasType (jam::Identifier::toType (Id::request)))
    {
        const auto resultValue { tree.getProperty (Id::result) };
        sendMessage (*std::get<std::shared_ptr<const jam::MemoryBlock>> (resultValue));
        state.removeChild (tree);
    }
}