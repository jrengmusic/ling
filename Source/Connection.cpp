#include "Connection.h"

Connection::Connection (jam::Owner<Connection>& newConnections, Attach newOnAttach, Detach newOnDetach, Stop newOnStop)
    : jam::InterprocessConnection {}
    , connections { newConnections }
    , onAttach { std::move (newOnAttach) }
    , onDetach { std::move (newOnDetach) }
    , onStop { std::move (newOnStop) }
{
    EXPECT (static_cast<bool> (onAttach) and static_cast<bool> (onDetach) and static_cast<bool> (onStop));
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
    static const auto handlers ([]
    {
        jam::Function::Map<jam::Identifier, jam::Function::pointerCapacity, void (Connection&, const jam::Properties&)> map;

        map.add (jam::Identifier::toType (Id::connection), [] (const jam::Identifier&, Connection& connection, const jam::Properties& tree)
        {
            if (not connection.state.getParent().isValid() and tree.hasProperty (Id::manifest))
                connection.onAttach (connection, connection.state, jam::File { jam::PropertyConvert::toString (tree.getProperty (Id::manifest)) }, jam::PropertyConvert::toString (tree.getProperty (Id::toolchainArgument)));

            connection.state.copyPropertiesFrom (tree);
        });

        map.add (jam::Identifier::toType (Id::cancel), [] (const jam::Identifier&, Connection& connection, const jam::Properties& tree)
        {
            if (auto request { connection.state.getChildWithProperty (Id::id, tree.getProperty (Id::id)) }; request.isValid())
                Query::setError (request, lsp::ErrorCodes::RequestCancelled);
        });

        map.add (jam::Identifier::toType (Id::stop), [] (const jam::Identifier&, Connection& connection, const jam::Properties&)
        {
            connection.onStop();
        });

        return map;
    }());

    const auto tree { jam::Properties::readFromData (message.getData(), message.getSize()) };
    const auto type { tree.getType() };

    if (handlers.contains (type))
        handlers.get (type, *this, tree);
    else
        state.appendChild (tree);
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