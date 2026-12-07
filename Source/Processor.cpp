#include "Processor.h"
#include "LibraryLanguage.h"
#include "languages/MarkdownLanguage.h"
#include "languages/MermaidLanguage.h"
#include "languages/JsonLanguage.h"
#include "languages/CssLanguage.h"
#include "languages/XmlLanguage.h"
#include "languages/HtmlLanguage.h"

juce::ThreadPool::Options Processor::getPoolOptions (int threadCount)
{
    static constexpr size_t workerStackSizeBytes { 8 << 20 };

    return juce::ThreadPool::Options {}.withNumberOfThreads (threadCount)
                                       .withThreadStackSizeBytes (workerStackSizeBytes)
                                       .withDesiredThreadPriority (juce::Thread::Priority::normal);
}

Processor::Processor (LINGModel& newModel, std::shared_ptr<juce::ThreadPool> sharedPool)
    : model (newModel),
      index (model),
      ownedPool (sharedPool == nullptr ? std::make_shared<juce::ThreadPool> (getPoolOptions (LINGModel::getDefaultThreads())) : nullptr),
      pool (sharedPool != nullptr ? std::move (sharedPool) : ownedPool)
{
    model.addListener (this);
    registerEvents();
    addLanguages();
}

Processor::~Processor()
{
    model.removeListener (this);

    unitsJobs.removeAllJobs (*pool);
    parseJobs.removeAllJobs (*pool);

    for (const auto& [rowIndex, job] : indexJobs)
        pool->removeJob (job.get(), true, jam::ThreadPoolJobs<IndexJob>::waitForJob);
}

bool Processor::hasDependency (const juce::ValueTree& unit, int unitIndex, int rowIndex)
{
    const auto* dependencies { unit[Id::dependencies.toJuceIdentifier()].getArray() };

    return unit.hasProperty (Id::arguments.toJuceIdentifier())
       and (unitIndex == rowIndex
            or (dependencies != nullptr and std::any_of (dependencies->begin(), dependencies->end(), [rowIndex] (const juce::var& dependency) { return static_cast<int> (dependency) == rowIndex; })));
}

bool Processor::hasParseJob (const juce::ValueTree& unit, int unitIndex, int rowIndex) const
{
    const auto* dependencies { unit[Id::dependencies.toJuceIdentifier()].getArray() };
    const auto isParsing { [this, rowIndex] (int dependency) { return dependency != rowIndex and parseJobs.hasJob (dependency); } };

    return isParsing (unitIndex)
        or (dependencies != nullptr and std::any_of (dependencies->begin(), dependencies->end(), [&isParsing] (const juce::var& dependency) { return isParsing (static_cast<int> (dependency)); }));
}

bool Processor::hasOpenBuffer (const juce::ValueTree& unit) const
{
    jassert (unit.isValid());

    const auto buffers { model.state.getChildWithName (jam::Identifier::toType (Id::buffers).toJuceIdentifier()) };

    if (buffers.getChildWithProperty (Id::path.toJuceIdentifier(), unit[Id::path.toJuceIdentifier()]).isValid())
        return true;

    if (const auto* dependencies { unit[Id::dependencies.toJuceIdentifier()].getArray() }; dependencies != nullptr)
    {
        const auto files { unit.getParent() };

        return std::any_of (dependencies->begin(), dependencies->end(), [&buffers, &files] (const juce::var& dependency)
        {
            return buffers.getChildWithProperty (Id::path.toJuceIdentifier(), files.getChild (static_cast<int> (dependency))[Id::path.toJuceIdentifier()]).isValid();
        });
    }

    return false;
}

juce::int64 Processor::getUnitHash (const juce::ValueTree& unit, int unitIndex, const jam::Array<char>& arguments) const
{
    const auto files { unit.getParent() };
    const auto* dependencies { unit[Id::dependencies.toJuceIdentifier()].getArray() };
    const auto getSourceHash { [this, &files] (int rowIndex) -> std::uint64_t
    {
        const auto pathIndex { index.paths.indexOf (jam::String { files.getChild (rowIndex)[Id::path.toJuceIdentifier()].toString() }, false, 0) };

        if (const auto stored { index.sourceHashes.find (pathIndex) }; stored != index.sourceHashes.end())
        {
            const auto& [storedIndex, storedHash] { *stored };

            return static_cast<std::uint64_t> (storedHash);
        }

        return 0;
    } };
    auto hash { jam::Wyhash::fold (jam::Wyhash::hashBytes (arguments.data(), static_cast<size_t> (arguments.size())), getSourceHash (unitIndex)) };

    if (dependencies != nullptr)
        for (const auto& dependency : *dependencies)
            hash = jam::Wyhash::fold (hash, getSourceHash (static_cast<int> (dependency)));

    return static_cast<juce::int64> (hash);
}

juce::int64 Processor::getUnitStamp (const juce::ValueTree& unit, int unitIndex, const jam::Array<char>& arguments) const
{
    jassert (unit.isValid());
    return static_cast<juce::int64> (jam::Wyhash::fold (static_cast<std::uint64_t> (getUnitHash (unit, unitIndex, arguments)), juce::File { unit[Id::output.toJuceIdentifier()].toString() }.existsAsFile() ? 1 : 0));
}

juce::ValueTree Processor::getUnit (std::string_view path) const
{
    if (const auto unitRow { index.unitOwners->getRow (path) }; unitRow != Index::UnitOwners::noRow)
        return model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()).getChild (unitRow);

    return {};
}

jam::Array<char> Processor::getArguments (const juce::ValueTree& unit) const
{
    jam::Array<char> arguments;

    for (const auto& argument : *unit[Id::arguments.toJuceIdentifier()].getArray())
        addArgument (arguments, jam::Strings::getView (argument.toString()));

    return arguments;
}

void Processor::addArgument (jam::Array<char>& arguments, std::string_view argument)
{
    arguments.insertArray (arguments.size(), argument.data(), static_cast<int> (argument.size()));
    arguments.add (static_cast<char> (Chars::nullCharacter));
}

jam::Array<const char*> Processor::getArgumentPointers (const jam::Array<char>& arguments)
{
    jam::Array<const char*> pointers;

    for (int position { 0 }; position < arguments.size(); ++position)
        if (position == 0 or arguments.at (position - 1) == static_cast<char> (Chars::nullCharacter))
            pointers.add (&arguments.at (position));

    return pointers;
}

void Processor::registerEvents()
{
    events.add (Id::goToDefinition, [this] (const jam::Identifier&, juce::ValueTree& request) { query.goToDefinition (request, index); });
    events.add (Id::findReferences, [this] (const jam::Identifier&, juce::ValueTree& request) { query.findReferences (request, index); });
    events.add (Id::hover, [this] (const jam::Identifier&, juce::ValueTree& request) { query.hover (request, index); });
    events.add (Id::documentSymbol, [this] (const jam::Identifier&, juce::ValueTree& request) { query.documentSymbol (request, index); });
    events.add (Id::workspaceSymbol, [this] (const jam::Identifier&, juce::ValueTree& request) { query.workspaceSymbol (request, index); });
    events.add (Id::completion, [this] (const jam::Identifier&, juce::ValueTree& request) { query.completion (request, index); });
    events.add (Id::goToImplementation, [this] (const jam::Identifier&, juce::ValueTree& request) { query.goToImplementation (request, index); });
    events.add (Id::prepareCallHierarchy, [this] (const jam::Identifier&, juce::ValueTree& request) { query.prepareCallHierarchy (request, index); });
    events.add (Id::incomingCalls, [this] (const jam::Identifier&, juce::ValueTree& request) { query.incomingCalls (request, index); });
    events.add (Id::outgoingCalls, [this] (const jam::Identifier&, juce::ValueTree& request) { query.outgoingCalls (request, index); });
    events.add (Id::diagnostics, [this] (const jam::Identifier&, juce::ValueTree& request) { query.diagnostics (request, index); });
    events.add (Id::publishDiagnostics, [this] (const jam::Identifier&, juce::ValueTree& request) { query.publishDiagnostics (request, index); });
    events.add (Id::switchSourceHeader, [this] (const jam::Identifier&, juce::ValueTree& request) { query.switchSourceHeader (request, index); });
    events.add (Id::inlayHint, [this] (const jam::Identifier&, juce::ValueTree& request) { query.inlayHint (request, index); });
    events.add (Id::semanticTokens, [this] (const jam::Identifier&, juce::ValueTree& request) { query.semanticTokens (request, index); });
    events.add (Id::semanticTokensRange, [this] (const jam::Identifier&, juce::ValueTree& request) { query.semanticTokensRange (request, index); });
    events.add (Id::selectionRange, [this] (const jam::Identifier&, juce::ValueTree& request) { query.selectionRange (request, index); });
    events.add (Id::textObject, [this] (const jam::Identifier&, juce::ValueTree& request) { query.textObject (request, index); });
    events.add (Id::documentHighlight, [this] (const jam::Identifier&, juce::ValueTree& request) { query.documentHighlight (request, index); });
    events.add (Id::rename, [this] (const jam::Identifier&, juce::ValueTree& request) { query.rename (request, index); });
    events.add (Id::typeDefinition, [this] (const jam::Identifier&, juce::ValueTree& request) { query.typeDefinition (request, index); });
    events.add (Id::codeAction, [this] (const jam::Identifier&, juce::ValueTree& request) { query.codeAction (request, index); });
    events.add (Id::impact, [this] (const jam::Identifier&, juce::ValueTree& request) { query.impact (request, index); });

    bufferEvents.add (Id::setBuffer, [this] (const jam::Identifier&, juce::ValueTree& request) { setBuffer (request); });
    bufferEvents.add (Id::removeBuffer, [this] (const jam::Identifier&, juce::ValueTree& request) { removeBuffer (request); });

    propertyEvents.add (Id::path, [this] (const jam::Identifier&, juce::ValueTree& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::file).toJuceIdentifier()))
            setFile (tree);
        else if (tree.hasType (jam::Identifier::toType (Id::language).toJuceIdentifier()))
        {
            setLanguage (tree);
            addUnitsJob();
            triggerAsyncUpdate();
        }
    });
    propertyEvents.add (Id::hash, [this] (const jam::Identifier&, juce::ValueTree& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::language).toJuceIdentifier()))
            setLanguageHash (tree);
    });
    propertyEvents.add (Id::isParsed, [this] (const jam::Identifier&, juce::ValueTree& tree)
    {
        if (static_cast<bool> (tree[Id::isParsed.toJuceIdentifier()]))
            runRequests();
    });
    propertyEvents.add (Id::isIndexed, [this] (const jam::Identifier&, juce::ValueTree& tree)
    {
        if (static_cast<bool> (tree[Id::isIndexed.toJuceIdentifier()]))
        {
            if (tree.hasType (jam::Identifier::toType (Id::file).toJuceIdentifier()))
                addDiagnosticRequests (tree);

            runRequests();
        }
    });
    propertyEvents.add (Id::threads, [this] (const jam::Identifier&, juce::ValueTree&)
    {
        if (ownedPool != nullptr)
        {
            pool->removeAllJobs (true, jam::ThreadPoolJobs<IndexJob>::waitForJob);
            parseJobs.removeAllJobs (*pool);
            indexJobs.clear();
            nextIndexJobs.clear();
            unitsJobs.removeAllJobs (*pool);

            ownedPool = std::make_shared<juce::ThreadPool> (getPoolOptions (static_cast<int> (model.state[Id::threads.toJuceIdentifier()])));
            pool = ownedPool;

            addUnitsJob();

            if (const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) }; files.isValid())
                addJobs (files);
        }
    });

    childEvents.add (jam::Identifier::toType (Id::files), [this] (const jam::Identifier&, juce::ValueTree& files)
    {
        addJobs (files);
    });
    childEvents.add (jam::Identifier::toType (Id::request), [this] (const jam::Identifier&, juce::ValueTree& request)
    {
        if (events.contains (Query::getCommand (request)))
            addIndexJobs (request);

        if (isRequestReady (request))
            runRequest (request);
        else
            moveRequestJobsToFront (request);
    });
    childEvents.add (jam::Identifier::toType (Id::language), [this] (const jam::Identifier&, juce::ValueTree& language)
    {
        setLanguage (language);
        addUnitsJob();
        triggerAsyncUpdate();
    });
    childEvents.add (jam::Identifier::toType (Id::toolchain), [this] (const jam::Identifier&, juce::ValueTree&)
    {
        addUnitsJob();
    });
}

jam::Identifier Processor::getScope (const juce::ValueTree& request) const
{
    static const map::Readiness readiness;

    if (index.pathRows.contains (jam::String { Query::getFile (request).getFullPathName() }))
    {
        if (const auto entry { readiness.find (Query::getCommand (request)) }; entry != readiness.end())
        {
            const auto& [operation, scope] { *entry };

            return scope;
        }
    }

    return Id::files;
}

jam::Array<int> Processor::getUnitRows (const juce::ValueTree& request) const
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto scope { getScope (request) };
    jam::Array<int> rows;

    if (scope == Id::files)
    {
        for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
            if (files.getChild (rowIndex).hasProperty (Id::arguments.toJuceIdentifier()))
                rows.add (rowIndex);
    }
    else if (const auto unitRow { index.unitOwners->getRow (jam::String { Query::getFile (request).getFullPathName() }) }; unitRow != Index::UnitOwners::noRow)
    {
        const auto* dependencies { files.getChild (unitRow)[Id::dependencies.toJuceIdentifier()].getArray() };

        rows.add (unitRow);

        if (scope == Id::dependencies and dependencies != nullptr)
        {
            for (const auto& dependency : *dependencies)
            {
                if (const auto ownerRow { index.unitOwners->getRow (jam::String { files.getChild (static_cast<int> (dependency))[Id::path.toJuceIdentifier()].toString() }) }; ownerRow != Index::UnitOwners::noRow)
                    rows.addIfNotAlreadyThere (ownerRow);
            }
        }
    }

    return rows;
}

jam::Array<int> Processor::getFailedRows (const juce::ValueTree& request) const
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    jam::Array<int> rows;

    for (const auto rowIndex : getUnitRows (request))
        if (files.getChild (rowIndex).hasProperty (Id::message.toJuceIdentifier()))
            rows.add (rowIndex);

    return rows;
}

jam::String Processor::getMessage (const jam::Array<int>& rows) const
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    jam::Strings messages;

    for (const auto rowIndex : rows)
    {
        const auto row { files.getChild (rowIndex) };

        messages.add (jam::String { row[Id::path.toJuceIdentifier()].toString() } + Id::diagnosticSeparator + jam::String { row[Id::message.toJuceIdentifier()].toString() });
    }

    return messages.joinIntoString (jam::String::charToString (Chars::newline));
}

jam::String Processor::getRequestError (const juce::ValueTree& request) const
{
    if (const auto failedRows (getFailedRows (request)); not failedRows.isEmpty())
        return getMessage (failedRows);

    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto key { Query::getCommand (request) };
    const jam::String path { Query::getFile (request).getFullPathName() };

    if (files.hasProperty (Id::message.toJuceIdentifier()) and (key == Id::workspaceSymbol or not index.pathRows.contains (path)))
        return jam::String { files[Id::message.toJuceIdentifier()].toString() };

    return {};
}

bool Processor::isStrictCommand (const jam::Identifier& command)
{
    static const jam::HashSet<jam::Identifier> strictCommands {
        Id::rename,
        Id::codeAction,
        Id::diagnostics,
        Id::publishDiagnostics,
        Id::inlayHint,
        Id::completion,
        Id::typeDefinition
    };

    return strictCommands.contains (command);
}

bool Processor::isRequestReady (const juce::ValueTree& request) const
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto readinessProperty { (isStrictCommand (Query::getCommand (request)) ? Id::isIndexed : Id::isParsed).toJuceIdentifier() };
    const auto hasReadyDependencies { [this, &files, &readinessProperty] (std::string_view path)
    {
        if (const auto unitRow { index.unitOwners->getRow (path) }; unitRow != Index::UnitOwners::noRow)
        {
            if (const auto* dependencies { files.getChild (unitRow)[Id::dependencies.toJuceIdentifier()].getArray() }; dependencies != nullptr)
                return std::all_of (dependencies->begin(), dependencies->end(), [&files, &readinessProperty] (const juce::var& dependency) { return static_cast<bool> (files.getChild (static_cast<int> (dependency))[readinessProperty]); });
        }

        return true;
    } };
    const auto scope { getScope (request) };

    if (scope != Id::files)
    {
        const jam::String path { Query::getFile (request).getFullPathName() };

        return static_cast<bool> (files.getChild (index.pathRows.at (path))[readinessProperty]) and (scope == Id::file or hasReadyDependencies (path));
    }

    return static_cast<bool> (files[readinessProperty]);
}

void Processor::moveRequestJobsToFront (const juce::ValueTree& request)
{
    const jam::String path { Query::getFile (request).getFullPathName() };
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    if (const auto unitRow { index.unitOwners->getRow (path) }; unitRow != Index::UnitOwners::noRow)
    {
        auto unit { files.getChild (unitRow) };
        const auto* dependencies { unit[Id::dependencies.toJuceIdentifier()].getArray() };
        const auto moveParseJobToFront { [this] (int rowIndex)
        {
            parseJobs.moveJobToFront (*pool, rowIndex);
        } };

        moveParseJobToFront (unitRow);

        if (dependencies != nullptr)
            for (const auto& dependency : *dependencies)
                moveParseJobToFront (static_cast<int> (dependency));

        if (const auto pathEntry { index.pathRows.find (path) }; pathEntry != index.pathRows.end())
        {
            const auto& [rowPath, rowIndex] { *pathEntry };
            moveParseJobToFront (rowIndex);
        }

        const auto moveIndexJobToFront { [this, &files] (int rowIndex)
        {
            files.getChild (rowIndex).setProperty (Id::isRequested.toJuceIdentifier(), true, nullptr);

            if (const auto job { indexJobs.find (rowIndex) }; job != indexJobs.end())
            {
                auto& [jobRow, indexJob] { *job };
                pool->moveJobToFront (indexJob.get());
            }
        } };

        if (const auto* prerequisites { unit[Id::prerequisites.toJuceIdentifier()].getArray() }; prerequisites != nullptr)
            for (const auto& prerequisite : *prerequisites)
                moveIndexJobToFront (static_cast<int> (prerequisite));

        moveIndexJobToFront (unitRow);
    }
}

void Processor::runRequests()
{
    for (const auto& connection : model.state.getChildWithName (jam::Identifier::toType (Id::connections).toJuceIdentifier()))
    {
        juce::Array<juce::ValueTree> pending;

        for (const auto& request : connection)
            if (isRequestReady (request))
                pending.add (request);

        for (auto& request : pending)
            runRequest (request);
    }
}

void Processor::addDiagnosticRequests (const juce::ValueTree& file)
{
    const auto directory { juce::File { file[Id::path.toJuceIdentifier()].toString() }.getParentDirectory().getFullPathName() };

    if (not getUnit (jam::String { file[Id::path.toJuceIdentifier()].toString() }).hasProperty (Id::message.toJuceIdentifier()))
    {
        for (auto connection : model.state.getChildWithName (jam::Identifier::toType (Id::connections).toJuceIdentifier()))
        {
            if (connection.hasProperty (Id::positionEncoding.toJuceIdentifier()))
            {
                juce::ValueTree request { jam::Identifier::toType (Id::request).toJuceIdentifier() };

                request.setProperty (Id::command.toJuceIdentifier(), Id::publishDiagnostics.toString().toJuceString(), nullptr);
                request.setProperty (Id::directory.toJuceIdentifier(), directory, nullptr);
                request.setProperty (Id::arguments.toJuceIdentifier(), juce::Array<juce::var> { file[Id::path.toJuceIdentifier()] }, nullptr);
                request.setProperty (Id::positionEncoding.toJuceIdentifier(), connection[Id::positionEncoding.toJuceIdentifier()], nullptr);
                connection.appendChild (request, nullptr);
            }
        }
    }
}

void Processor::setIndexed (int rowIndex)
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    auto row { files.getChild (rowIndex) };
    const bool isParsed { not parseJobs.hasJob (rowIndex) };
    bool isIndexed { isParsed };

    if (const auto unitRow { index.unitOwners->getRow (jam::String { row[Id::path.toJuceIdentifier()].toString() }) }; unitRow != Index::UnitOwners::noRow)
    {
        const auto unitTree { files.getChild (unitRow) };
        const auto unitFamily { static_cast<int> (unitTree[Id::family.toJuceIdentifier()]) };
        const auto unitPathIndex { index.paths.indexOf (jam::String { unitTree[Id::path.toJuceIdentifier()].toString() }, false, 0) };
        const bool hasSymbols { index.symbolDocuments.contains (unitPathIndex) and index.symbolDocuments.at (unitPathIndex)->getTier() == SymbolDocument::Tier::semantic };
        const bool hasNoIndexPending { not indexJobs.contains (unitRow) and not nextIndexJobs.contains (unitRow) };
        const bool needsIndex { index.languages.contains (unitFamily) and index.languages.at (unitFamily)->hasIndex() };

        isIndexed = isIndexed and hasNoIndexPending and (hasSymbols or unitTree.hasProperty (Id::message.toJuceIdentifier()) or not needsIndex);
    }

    row.setProperty (Id::isParsed.toJuceIdentifier(), isParsed, nullptr);
    row.setProperty (Id::isIndexed.toJuceIdentifier(), isIndexed, nullptr);
}

void Processor::setUnitIndexed (const juce::ValueTree& unit, int unitIndex)
{
    setIndexed (unitIndex);

    if (const auto* dependencies { unit[Id::dependencies.toJuceIdentifier()].getArray() }; dependencies != nullptr)
    {
        const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

        for (const auto& dependency : *dependencies)
        {
            const auto rowIndex { static_cast<int> (dependency) };

            if (const auto unitRow { index.unitOwners->getRow (jam::Strings::getView (files.getChild (rowIndex)[Id::path.toJuceIdentifier()].toString())) }; unitRow != Index::UnitOwners::noRow)
            {
                if (unitRow == unitIndex)
                    setIndexed (rowIndex);
            }
        }
    }
}

void Processor::setIndexed()
{
    auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto areAllRowsReady { [&files] (const jam::Identifier& readinessProperty)
    {
        for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
            if (not static_cast<bool> (files.getChild (rowIndex)[readinessProperty.toJuceIdentifier()]))
                return false;

        return true;
    } };
    const bool isToolchainValid { model.state.getChildWithName (jam::Identifier::toType (Id::toolchain).toJuceIdentifier()).isValid() };
    const bool isParseIdle { parseJobs.isEmpty() and unitsJobs.isEmpty() };

    files.setProperty (Id::isParsed.toJuceIdentifier(),
                       isToolchainValid
                           and isParseIdle
                           and areAllRowsReady (Id::isParsed),
                       nullptr);

    files.setProperty (Id::isIndexed.toJuceIdentifier(),
                       isToolchainValid
                           and isParseIdle
                           and indexJobs.empty()
                           and nextIndexJobs.empty()
                           and areAllRowsReady (Id::isIndexed),
                       nullptr);

    const int pendingJobs { parseJobs.size() + static_cast<int> (indexJobs.size() + nextIndexJobs.size()) + unitsJobs.size() };
    auto* jobCountParameter { model.getParameter<jam::Parameter<int>> (jam::Identifier::toType (Id::overlay), Id::jobCount) };
    auto* pendingJobCountParameter { model.getParameter<jam::Parameter<int>> (jam::Identifier::toType (Id::overlay), Id::pendingJobCount) };
    jassert (jobCountParameter != nullptr);
    jassert (pendingJobCountParameter != nullptr);

    jobCountParameter->setValue (pendingJobs == 0 ? 0 : std::max (jobCountParameter->getValue(), pendingJobs));
    pendingJobCountParameter->setValue (pendingJobs);
}

void Processor::runRequest (juce::ValueTree& request)
{
    jassert (request[Id::arguments.toJuceIdentifier()].isArray());

    if (const auto unitRow { index.unitOwners->getRow (jam::String { Query::getFile (request).getFullPathName() }) }; unitRow != Index::UnitOwners::noRow)
    {
        const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
        auto unit { files.getChild (unitRow) };

        if (const auto* prerequisites { unit[Id::prerequisites.toJuceIdentifier()].getArray() }; prerequisites != nullptr)
            for (const auto& prerequisite : *prerequisites)
                files.getChild (static_cast<int> (prerequisite)).removeProperty (Id::isRequested.toJuceIdentifier(), nullptr);

        unit.removeProperty (Id::isRequested.toJuceIdentifier(), nullptr);
    }

    const auto key { Query::getCommand (request) };

    if ((events.contains (key) or bufferEvents.contains (key)) and Query::isValidRequest (request))
    {
        const jam::String path { Query::getFile (request).getFullPathName() };

        if (const auto unit { getUnit (path) }; unit.isValid())
        {
            if (const auto languageRow { model.state.getChildWithProperty (Id::family.toJuceIdentifier(), unit[Id::family.toJuceIdentifier()]) }; languageRow.hasType (jam::Identifier::toType (Id::language).toJuceIdentifier()) and languageRow.hasProperty (Id::message.toJuceIdentifier()))
                model.setMessage (path + Id::diagnosticSeparator + jam::String { languageRow[Id::message.toJuceIdentifier()].toString() });
        }

        if (bufferEvents.contains (key))
        {
            bufferEvents.get (key, request);
        }
        else if (const auto errorMessage { getRequestError (request) }; errorMessage.isNotEmpty())
        {
            Query::setError (request, lsp::ErrorCodes::RequestFailed, errorMessage);
        }
        else
        {
            const Index::DocumentScope documentScope { index };

            events.get (key, request);
        }
    }
    else
    {
        Query::setError (request, lsp::ErrorCodes::InvalidParams);
    }
}

juce::File Processor::getOrCreateLanguages()
{
    static const jam::String languagesHash { CAST_LANGUAGES_HASH };

    const auto cache { LINGModel::getCacheDirectory().getChildFile (files::language.toString().toJuceString()) };
    const auto languages { cache.getChildFile (languagesHash.toJuceString()) };

    if (languages.isDirectory())
        return languages;

    [[maybe_unused]] const auto isCreated { cache.createDirectory() };
    jassert (isCreated.wasOk());

    juce::TemporaryFile temporary { languages };

    for (int resourceIndex { 0 }; resourceIndex < BinaryData::namedResourceListSize; ++resourceIndex)
    {
        const char* resourceName { BinaryData::namedResourceList[resourceIndex] };
        const auto resourceFile { juce::File::createFileWithoutCheckingPath (BinaryData::getNamedResourceOriginalFilename (resourceName)) };

        if (resourceFile.hasFileExtension (files::archiveExtension.toString().toJuceString()))
        {
            int resourceSize { 0 };
            const char* resourceData { BinaryData::getNamedResource (resourceName, resourceSize) };
            juce::MemoryInputStream stream { resourceData, static_cast<size_t> (resourceSize), false };
            juce::ZipFile zip { stream };
            [[maybe_unused]] const auto unpacked { zip.uncompressTo (temporary.getFile().getChildFile (resourceFile.getFileNameWithoutExtension()), true) };
            jassert (unpacked.wasOk());
        }
    }

    if (temporary.getFile().moveFileTo (languages))
    {
        const auto languageDirectories (LINGModel::getLanguageDirectories());

        for (const auto& child : cache.findChildFiles (juce::File::findDirectories, false))
        {
            const auto isKept { child == languages
                                or std::any_of (languageDirectories.begin(), languageDirectories.end(),
                                       [&child] (const juce::File& directory) { return directory.getFileName().compare (child.getFileName()) == 0; }) };

            if (not isKept)
            {
                [[maybe_unused]] const auto isDeleted { child.deleteRecursively() };
                jassert (isDeleted);
            }
        }
    }

    return languages;
}

void Processor::setLanguage (juce::ValueTree languageRow)
{
    if (languageRow.hasProperty (Id::path.toJuceIdentifier()))
    {
        static constexpr const char* entryName { "ling_get_language" };

        const auto name { languageRow[Id::name.toJuceIdentifier()].toString() };
        const auto build { LINGModel::getLanguageLibrary (juce::File { languageRow[Id::path.toJuceIdentifier()].toString() }) };
        const auto isBuilt { build.existsAsFile() };
        const auto source { isBuilt ? build : getOrCreateLanguages().getChildFile (name).getChildFile (build.getFileName()) };

        juce::MemoryBlock bytes;

        source.loadFileAsData (bytes);

        const auto hash { static_cast<juce::int64> (jam::Wyhash::hashBytes (bytes.getData(), bytes.getSize())) };
        const auto cache { LINGModel::getCacheDirectory().getChildFile (files::language.toString().toJuceString()).getChildFile (name) };
        const auto copy { cache.getChildFile (jam::String { hash }.toJuceString()).withFileExtension (build.getFileExtension()) };
        const auto library { isBuilt ? copy : source };

        if (isBuilt and not copy.existsAsFile())
        {
            [[maybe_unused]] const auto isCreated { cache.createDirectory() };
            [[maybe_unused]] const auto isWritten { copy.replaceWithData (bytes.getData(), bytes.getSize()) };
            jassert (isCreated.wasOk() and isWritten);

            for (const auto& file : cache.findChildFiles (juce::File::findFiles, false))
            {
                if (file != copy)
                {
                    [[maybe_unused]] const auto isDeleted { file.deleteFile() };
                    jassert (isDeleted);
                }
            }
        }

        if (auto language { jam::LanguageLibrary::getLanguageLibrary (library, entryName) }; language != nullptr)
        {
            index.languages.addOrReplace (static_cast<int> (languageRow[Id::family.toJuceIdentifier()]), std::make_shared<const LibraryLanguage> (language));
            index.loadedLanguages.add (index.languages.at (static_cast<int> (languageRow[Id::family.toJuceIdentifier()])));
            languageRow.setProperty (Id::hash.toJuceIdentifier(), hash, nullptr);
        }
        else
        {
            model.setMessage (jam::String { text::Diagnostics::failLanguageLoad } + Id::diagnosticSeparator + library.getFullPathName().toRawUTF8());
        }
    }
}

void Processor::valueTreeChildAdded (juce::ValueTree&, juce::ValueTree& childWhichHasBeenAdded)
{
    const jam::Identifier childType { childWhichHasBeenAdded.getType() };
    if (childEvents.contains (childType))
        childEvents.get (childType, childWhichHasBeenAdded);
}

void Processor::valueTreeChildRemoved (juce::ValueTree&, juce::ValueTree& childWhichHasBeenRemoved, int)
{
    if (childWhichHasBeenRemoved.hasType (jam::Identifier::toType (Id::request).toJuceIdentifier()) or childWhichHasBeenRemoved.hasType (jam::Identifier::toType (Id::connection).toJuceIdentifier()))
        clearUnusedRequests();
}

void Processor::clearUnusedRequests()
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    jam::HashSet<int> activeUnits;

    for (const auto& connection : model.state.getChildWithName (jam::Identifier::toType (Id::connections).toJuceIdentifier()))
    {
        for (const auto& request : connection)
        {
            for (const auto unitRow : getUnitRows (request))
            {
                activeUnits.insert (unitRow);

                if (const auto* prerequisites { files.getChild (unitRow)[Id::prerequisites.toJuceIdentifier()].getArray() }; prerequisites != nullptr)
                    for (const auto& prerequisite : *prerequisites)
                        activeUnits.insert (static_cast<int> (prerequisite));
            }
        }
    }

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        auto row { files.getChild (rowIndex) };

        if (row.hasProperty (Id::isRequested.toJuceIdentifier()) and not activeUnits.contains (rowIndex))
            row.removeProperty (Id::isRequested.toJuceIdentifier(), nullptr);
    }
}

void Processor::addJobs (const juce::ValueTree& files)
{
    index.addPathRows (files);
    index.addUnitRows (files);
    index.removeDocuments (files);
    nextIndexJobs.clear();

    const auto manifest { model.state[Id::manifest.toJuceIdentifier()].toString() };
    const auto toolchainArgument { model.state[Id::toolchainArgument.toJuceIdentifier()].toString() };

    LINGModel::getCacheDirectory (juce::File { manifest }, jam::Strings::getView (toolchainArgument)).createDirectory();

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        const auto row { files.getChild (rowIndex) };

        if (index.languages.contains (static_cast<int> (row[Id::family.toJuceIdentifier()])))
            addJob (row, rowIndex);
    }

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
        setIndexed (rowIndex);

    for (const auto& connection : model.state.getChildWithName (jam::Identifier::toType (Id::connections).toJuceIdentifier()))
    {
        for (const auto& request : connection)
        {
            if (events.contains (Query::getCommand (request)))
                addIndexJobs (request);

            if (not isRequestReady (request))
                moveRequestJobsToFront (request);
        }
    }

    setIndexed();
    runRequests();
    triggerAsyncUpdate();
}

template <typename Type>
static std::shared_ptr<const Language> getBuiltInLanguage (std::string_view extension)
{
    return std::make_shared<const Type> (extension);
}

int Processor::addBuiltInLanguages()
{
    static const jam::HashMap<jam::String, std::shared_ptr<const Language> (*) (std::string_view)> builtInLanguages {
        { "md", &getBuiltInLanguage<MarkdownLanguage> },
        { "mmd", &getBuiltInLanguage<MermaidLanguage> },
        { "json", &getBuiltInLanguage<JsonLanguage> },
        { "css", &getBuiltInLanguage<CssLanguage> },
        { "xml", &getBuiltInLanguage<XmlLanguage> },
        { "html", &getBuiltInLanguage<HtmlLanguage> }
    };

    const map::Languages languages;
    const juce::MemoryMappedFile executable { juce::File::getSpecialLocation (juce::File::currentExecutableFile), juce::MemoryMappedFile::readOnly };
    const auto hash { static_cast<juce::int64> (jam::Wyhash::hashBytes (executable.getData(), executable.getSize())) };
    jam::Strings extensions;

    for (const auto& [extension, name] : languages)
        extensions.add (extension);

    extensions.sort (false);

    int family { 0 };

    for (const auto extension : extensions)
    {
        juce::Array<juce::var> languageExtensions;
        juce::ValueTree languageRow { jam::Identifier::toType (Id::language).toJuceIdentifier() };

        languageExtensions.add (extension.toJuceString());
        languageRow.setProperty (Id::name.toJuceIdentifier(), languages.at (extension).toJuceString(), nullptr);
        languageRow.setProperty (Id::family.toJuceIdentifier(), family, nullptr);
        languageRow.setProperty (Id::extensions.toJuceIdentifier(), languageExtensions, nullptr);
        languageRow.setProperty (Id::hash.toJuceIdentifier(), hash, nullptr);
        index.languages.addOrReplace (family, builtInLanguages.at (extension) (extension));
        model.state.appendChild (languageRow, nullptr);
        ++family;
    }

    return family;
}

void Processor::addLanguages()
{
    const auto firstFamily { addBuiltInLanguages() };
    const auto folders (LINGModel::getOrCreateLanguageDirectories());

    if (folders.isEmpty())
        model.setMessage (jam::String { LINGModel::getConfigDirectory().getChildFile (files::language.toString().toJuceString()).getFullPathName() } + Id::diagnosticSeparator + text::Diagnostics::failConstructionNotFound);

    for (int folderIndex { 0 }; folderIndex < folders.size(); ++folderIndex)
    {
        const auto family { firstFamily + folderIndex };

        if (not model.state.getChildWithProperty (Id::family.toJuceIdentifier(), family).isValid())
        {
            const auto& folder { folders.getReference (folderIndex) };
            const auto file { folder.getChildFile (files::languageConstruction.toString().toJuceString()) };
            const auto construction { jam::MarkdownDocument::parse (jam::String { file.loadFileAsString() }, jam::String { file.getFullPathName() }) };
            juce::Array<juce::var> extensions;
            juce::ValueTree languageRow { jam::Identifier::toType (Id::language).toJuceIdentifier() };

            if (construction != nullptr)
                for (const auto extension : construction->getTableRowKeys (Id::extensions))
                    extensions.add (extension.toJuceString());

            languageRow.setProperty (Id::name.toJuceIdentifier(), folder.getFileName(), nullptr);
            languageRow.setProperty (Id::family.toJuceIdentifier(), family, nullptr);
            languageRow.setProperty (Id::path.toJuceIdentifier(), folder.getFullPathName(), nullptr);
            languageRow.setProperty (Id::extensions.toJuceIdentifier(), extensions, nullptr);
            model.state.appendChild (languageRow, nullptr);
        }
    }
}

void Processor::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    const jam::Identifier propertyId { property };
    if (propertyEvents.contains (propertyId))
        propertyEvents.get (propertyId, tree);
}

void Processor::setBuffer (juce::ValueTree& request)
{
    const auto path { Query::getFile (request).getFullPathName() };
    auto buffers { model.state.getChildWithName (jam::Identifier::toType (Id::buffers).toJuceIdentifier()) };
    auto buffer { buffers.getChildWithProperty (Id::path.toJuceIdentifier(), path) };

    if (buffer.isValid())
    {
        buffer.setProperty (Id::text.toJuceIdentifier(), request[Id::text.toJuceIdentifier()], nullptr);
    }
    else
    {
        buffer = juce::ValueTree { jam::Identifier::toType (Id::buffer).toJuceIdentifier() };
        buffer.setProperty (Id::path.toJuceIdentifier(), path, nullptr);
        buffer.setProperty (Id::text.toJuceIdentifier(), request[Id::text.toJuceIdentifier()], nullptr);
        buffers.appendChild (buffer, nullptr);
    }

    setBufferChange (request);
}

void Processor::removeBuffer (juce::ValueTree& request)
{
    const auto path { Query::getFile (request).getFullPathName() };
    auto buffers { model.state.getChildWithName (jam::Identifier::toType (Id::buffers).toJuceIdentifier()) };
    const auto buffer { buffers.getChildWithProperty (Id::path.toJuceIdentifier(), path) };

    if (buffer.isValid())
        buffers.removeChild (buffer, nullptr);

    setBufferChange (request);
}

void Processor::setBufferChange (juce::ValueTree& request)
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    if (const auto entry { index.pathRows.find (jam::String { Query::getFile (request).getFullPathName() }) }; entry != index.pathRows.end())
    {
        const auto& [rowPath, rowIndex] { *entry };

        files.getChild (rowIndex).sendPropertyChangeMessage (Id::path.toJuceIdentifier());
    }

    if (request.getParent().hasProperty (Id::positionEncoding.toJuceIdentifier()))
        request.getParent().removeChild (request, nullptr);
    else
        Query::setResult (request, [] (juce::MemoryBlock& message) { jam::JsonWriter::appendNull (message); });
}

void Processor::setFile (const juce::ValueTree& file)
{
    const auto files { file.getParent() };
    const auto rowIndex { files.indexOf (file) };

    if (index.languages.contains (static_cast<int> (file[Id::family.toJuceIdentifier()])))
        addJob (file, rowIndex);
}

void Processor::setLanguageHash (const juce::ValueTree& languageRow)
{
    const auto family { static_cast<int> (languageRow[Id::family.toJuceIdentifier()]) };
    const auto rows { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    for (int rowIndex { 0 }; rowIndex < rows.getNumChildren(); ++rowIndex)
    {
        const auto row { rows.getChild (rowIndex) };

        if (static_cast<int> (row[Id::family.toJuceIdentifier()]) == family)
            addJob (row, rowIndex);
    }
}

Processor::ParseJob::ParseJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, const juce::File& swapFileToUse, std::shared_ptr<const Language> languageToUse, juce::int64 languageHashToUse, int familyToUse, std::optional<jam::String> bufferToUse)
    : juce::ThreadPoolJob (jam::String { pathToUse }.toJuceString()),
      owner (ownerToUse),
      rowIndex (rowIndexToUse),
      path (pathToUse),
      swapFile (swapFileToUse),
      language (std::move (languageToUse)),
      languageHash (languageHashToUse),
      family (familyToUse),
      buffer (std::move (bufferToUse))
{
}

juce::ThreadPoolJob::JobStatus Processor::ParseJob::runJob()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::runParseJob };
#endif

    try
    {
        const juce::File file { path.toJuceString() };

        modificationTime = file.getLastModificationTime();

        if (buffer.has_value())
        {
            const std::string_view bytes { *buffer };
            const jam::String decoded { bytes.find (static_cast<char> (Chars::escapeCharacter)) == std::string_view::npos ? jam::String {} : jam::AnsiDocument::getText (bytes) };
            const std::string_view view { decoded.isEmpty() ? bytes : std::string_view { decoded } };
            auto [parsedDocument, parsedSymbols] { language->parse (view, path) };

            document = std::move (parsedDocument);
            symbols = std::move (parsedSymbols);
            result = document == nullptr ? language->isValid (view) : juce::Result::ok();

            if (document != nullptr)
            {
                sourceHash = static_cast<juce::int64> (jam::Wyhash::hashBytes (bytes.data(), bytes.size()));
                Index::addStamp (*document, sourceHash, languageHash, family);
            }
        }
        else if (file.existsAsFile())
        {
            const jam::String diskText { file.loadFileAsString() };
            const std::string_view bytes { diskText };
            const auto hash { static_cast<juce::int64> (jam::Wyhash::hashBytes (bytes.data(), bytes.size())) };
            const jam::String decoded { bytes.find (static_cast<char> (Chars::escapeCharacter)) == std::string_view::npos ? jam::String {} : jam::AnsiDocument::getText (bytes) };
            const std::string_view view { decoded.isEmpty() ? bytes : std::string_view { decoded } };

            document = Index::readSwapFile (swapFile, view, language, hash, languageHash, family);

            if (document == nullptr)
            {
                auto [parsedDocument, parsedSymbols] { language->parse (view, path) };

                document = std::move (parsedDocument);
                symbols = std::move (parsedSymbols);
                result = document == nullptr ? language->isValid (view) : juce::Result::ok();

                if (document != nullptr)
                    result = Index::writeSwapFile (swapFile, *document, hash, languageHash, family);
            }
            else
            {
                symbols = language->getSymbols (*document, path);
            }

            if (document != nullptr and result.wasOk())
            {
                sourceHash = hash;
                document.reset();
            }
        }
        else
        {
            swapFile.deleteFile();
        }
    }
    catch (const std::exception& error)
    {
        result = juce::Result::fail (error.what());
    }

    isFinished.store (true, std::memory_order_release);
    owner.triggerAsyncUpdate();

    return jobHasFinished;
}

Processor::IndexJob::IndexJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, std::string_view directoryToUse, jam::Array<char> argumentsToUse, juce::int64 hashToUse, const juce::File& symbolSwapFileToUse, juce::int64 languageHashToUse, std::shared_ptr<const Language> languageToUse, int familyToUse, jam::Strings bufferPathsToUse, jam::Strings bufferTextsToUse, std::shared_ptr<const Index::UnitOwners> unitOwnersToUse)
    : juce::ThreadPoolJob (jam::String { pathToUse }.toJuceString()),
      owner (ownerToUse),
      rowIndex (rowIndexToUse),
      path (pathToUse),
      directory (directoryToUse),
      arguments (std::move (argumentsToUse)),
      hash (hashToUse),
      symbolSwapFile (symbolSwapFileToUse),
      languageHash (languageHashToUse),
      language (std::move (languageToUse)),
      family (familyToUse),
      bufferPaths (std::move (bufferPathsToUse)),
      bufferTexts (std::move (bufferTextsToUse)),
      unitOwners (std::move (unitOwnersToUse))
{
}

juce::ThreadPoolJob::JobStatus Processor::IndexJob::runJob()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::runIndexJob };
#endif

    try
    {
        symbols = Index::readSwapFile (symbolSwapFile, hash, languageHash, family);

        if (symbols == nullptr)
            addSymbols();
    }
    catch (const std::exception& error)
    {
        result = juce::Result::fail (error.what());
    }

    isFinished.store (true, std::memory_order_release);
    owner.triggerAsyncUpdate();

    return jobHasFinished;
}

void Processor::IndexJob::addSymbols()
{
    const auto pointers (getArgumentPointers (arguments));
    jam::Array<jam::String> ownedBufferPaths;
    jam::Array<jam::String> ownedBufferTexts;
    jam::Array<const char*> bufferPathPointers;
    jam::Array<const char*> bufferTextPointers;
    jam::LanguageCallbacks callbacks {};

    ownedBufferPaths.ensureStorageAllocated (bufferPaths.size());
    ownedBufferTexts.ensureStorageAllocated (bufferTexts.size());

    for (int bufferIndex { 0 }; bufferIndex < bufferPaths.size(); ++bufferIndex)
        ownedBufferPaths.add (jam::String { bufferPaths.getView (bufferIndex) });

    for (int bufferIndex { 0 }; bufferIndex < bufferTexts.size(); ++bufferIndex)
        ownedBufferTexts.add (jam::String { bufferTexts.getView (bufferIndex) });

    for (const auto& bufferPath : ownedBufferPaths)
        bufferPathPointers.add (bufferPath.c_str());

    for (const auto& bufferText : ownedBufferTexts)
        bufferTextPointers.add (bufferText.c_str());
    callbacks.context = this;
    callbacks.addSymbol = &IndexJob::addSymbol;
    callbacks.addHover = &IndexJob::addHover;
    callbacks.addInlayHint = &IndexJob::addInlayHint;
    callbacks.addDiagnostic = &IndexJob::addDiagnostic;
    callbacks.addOutline = &IndexJob::addOutline;
    callbacks.addCompletion = &IndexJob::addCompletion;
    callbacks.addFixIt = &IndexJob::addFixIt;
    callbacks.addMessage = &IndexJob::addMessage;
    callbacks.shouldExit = [] (void* context) { return static_cast<IndexJob*> (context)->shouldExit() ? 1 : 0; };
    callbacks.isForeign = [] (void* context, const char* path) { return static_cast<IndexJob*> (context)->isForeign (path) ? 1 : 0; };

    result = juce::Result::fail (text::Diagnostics::failUnitIndex);

    if (language->index (pointers.data(), pointers.size(), directory.c_str(), bufferPathPointers.data(), bufferTextPointers.data(), bufferPathPointers.size(), callbacks) == 0)
    {
        builder.sortAndDeduplicate();
        temporary = std::make_unique<juce::TemporaryFile> (symbolSwapFile);
        result = builder.writeSwapFile (temporary->getFile(), hash, languageHash, family);
    }
}

bool Processor::IndexJob::isForeign (const char* recordPath) const
{
    return unitOwners->isForeign (recordPath, rowIndex);
}

void Processor::IndexJob::addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount)
{
    auto& job { *static_cast<IndexJob*> (context) };

    jassert (line > 0 and column > 0);

    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

    job.builder.addSymbol (fileIndex, static_cast<int64_t> (symbol), line, column, nameLength, role, type, hover, typeSymbols, typeCount);
}

int Processor::IndexJob::addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn)
{
    auto& job { *static_cast<IndexJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

    return job.builder.addHover (fileIndex, std::string_view { text }, definitionPath != nullptr ? std::string_view { definitionPath } : std::string_view {}, line, column, endLine, endColumn);
}

void Processor::IndexJob::addInlayHint (void* context, const char* recordPath, int line, int column, const char* label, int type, int paddingLeft, int paddingRight)
{
    auto& job { *static_cast<IndexJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

    job.builder.addInlayHint (fileIndex, line, column, std::string_view { label }, type, paddingLeft != 0, paddingRight != 0);
}

void Processor::IndexJob::addDiagnostic (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int severity, const char* message)
{
    auto& job { *static_cast<IndexJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

    job.builder.addDiagnostic (fileIndex, line, column, endLine, endColumn, severity, std::string_view { message });
}

int Processor::IndexJob::addOutline (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int nameLength, int qualifierLength, int type, int parent)
{
    auto& job { *static_cast<IndexJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    const std::array<int, outlineFieldCount> keyFields { fileIndex, line, column, endLine, endColumn, nameLength, qualifierLength, type };
    std::uint64_t keyHash { 0 };

    for (const auto keyField : keyFields)
        keyHash = jam::Wyhash::fold (keyHash, static_cast<std::uint64_t> (keyField));

    if (const auto known { job.outlineKeys.find (static_cast<juce::int64> (keyHash)) }; known != job.outlineKeys.end())
    {
        const auto& [knownKey, knownOutlineIndex] { *known };

        job.outlineSlots.add ({ fileIndex, knownOutlineIndex });
    }
    else
    {
        const auto outlineIndex { job.builder.addOutline (fileIndex, line, column, endLine, endColumn, nameLength, qualifierLength, type, job.getOutlineParent (parent, fileIndex)) };

        job.outlineKeys.addOrReplace (static_cast<juce::int64> (keyHash), outlineIndex);
        job.outlineSlots.add ({ fileIndex, outlineIndex });
    }

    return job.outlineSlots.size() - 1;
}

int Processor::IndexJob::getOutlineParent (int parent, int pathIndex) const
{
    if (parent >= 0)
    {
        const auto& [parentPathIndex, parentTokenIndex] { outlineSlots.at (parent) };

        if (parentPathIndex == pathIndex)
            return parentTokenIndex;
    }

    return SymbolDocument::noParent;
}

void Processor::IndexJob::addCompletion (void* context, const char* recordPath, unsigned long long scopeSymbol, unsigned long long symbol, const char* label, const char* insertText, int type)
{
    auto& job { *static_cast<IndexJob*> (context) };
    const auto key { static_cast<juce::int64> (jam::Wyhash::fold (static_cast<std::uint64_t> (scopeSymbol), static_cast<std::uint64_t> (symbol))) };
    auto [keyEntry, isInserted] { job.completionKeys.insert (key) };

    if (isInserted)
    {
        const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

        job.builder.addCompletion (fileIndex, static_cast<int64_t> (scopeSymbol), static_cast<int64_t> (symbol), std::string_view { label }, std::string_view { insertText }, type);
    }
}

void Processor::IndexJob::addFixIt (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, const char* text)
{
    auto& job { *static_cast<IndexJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

    job.builder.addFixIt (fileIndex, line, column, endLine, endColumn, std::string_view { text });
}

void Processor::IndexJob::addMessage (void* context, const char* messageText)
{
    auto& job { *static_cast<IndexJob*> (context) };

    job.result = juce::Result::fail ((jam::String { text::Diagnostics::failUnitIndex } + Id::diagnosticSeparator + (messageText != nullptr ? std::string_view { messageText } : std::string_view {})).toJuceString());
}

void Processor::addJob (const juce::ValueTree& row, int rowIndex)
{
    const auto family { static_cast<int> (row[Id::family.toJuceIdentifier()]) };
    const auto swapFile { model.getOrCreateSwapFile (juce::File { row[Id::path.toJuceIdentifier()].toString() }, files::lingSwap) };
    const auto buffers { model.state.getChildWithName (jam::Identifier::toType (Id::buffers).toJuceIdentifier()) };
    const auto buffer { buffers.getChildWithProperty (Id::path.toJuceIdentifier(), row[Id::path.toJuceIdentifier()].toString()) };
    const auto text { buffer.isValid() ? std::optional<jam::String> { jam::String { buffer[Id::text.toJuceIdentifier()].toString() } } : std::nullopt };

    parseJobs.setJob (*pool, rowIndex, std::make_unique<ParseJob> (*this, rowIndex, jam::Strings::getView (row[Id::path.toJuceIdentifier()].toString()), swapFile, index.languages.at (family), static_cast<juce::int64> (model.state.getChildWithProperty (Id::family.toJuceIdentifier(), family)[Id::hash.toJuceIdentifier()]), family, text));
    setIndexed (rowIndex);
    setIndexed();
}

void Processor::addIndexJob (juce::ValueTree row, int rowIndex)
{
    auto arguments (getArguments (row));
    jam::Strings bufferPaths;
    jam::Strings bufferTexts;

    if (const auto running { indexJobs.find (rowIndex) }; running != indexJobs.end())
    {
        const auto& [runningRow, runningJob] { *running };

        if (pool->removeJob (runningJob.get(), true, jam::ThreadPoolJobs<IndexJob>::noWait))
            indexJobs.erase (rowIndex);
    }

    const auto family { static_cast<int> (row[Id::family.toJuceIdentifier()]) };
    const auto hash { getUnitStamp (row, rowIndex, arguments) };
    const auto buffers { model.state.getChildWithName (jam::Identifier::toType (Id::buffers).toJuceIdentifier()) };

    for (const auto& buffer : buffers)
    {
        bufferPaths.add (jam::Strings::getView (buffer[Id::path.toJuceIdentifier()].toString()));
        bufferTexts.add (jam::Strings::getView (buffer[Id::text.toJuceIdentifier()].toString()));
    }

    row.removeProperty (Id::message.toJuceIdentifier(), nullptr);

    nextIndexJobs.addOrReplace (rowIndex, std::make_unique<IndexJob> (*this, rowIndex, jam::Strings::getView (row[Id::path.toJuceIdentifier()].toString()), jam::Strings::getView (row[Id::directory.toJuceIdentifier()].toString()), std::move (arguments), hash, model.getOrCreateSwapFile (juce::File { row[Id::path.toJuceIdentifier()].toString() }, files::lingSymbols), static_cast<juce::int64> (model.state.getChildWithProperty (Id::family.toJuceIdentifier(), family)[Id::hash.toJuceIdentifier()]), index.languages.at (family), family, std::move (bufferPaths), std::move (bufferTexts), index.unitOwners));
    setUnitIndexed (row, rowIndex);
    setIndexed();
}

void Processor::addIndexJobs()
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto isWaiting { [this, &files] (int rowIndex)
    {
        const auto* prerequisites { files.getChild (rowIndex)[Id::prerequisites.toJuceIdentifier()].getArray() };

        return prerequisites != nullptr
           and std::any_of (prerequisites->begin(), prerequisites->end(), [this] (const juce::var& prerequisite) { return indexJobs.contains (static_cast<int> (prerequisite)) or nextIndexJobs.contains (static_cast<int> (prerequisite)); });
    } };
    jam::Array<int> rows;

    for (const auto& [rowIndex, job] : nextIndexJobs)
        if (not indexJobs.contains (rowIndex) and not isWaiting (rowIndex))
            rows.add (rowIndex);

    std::sort (rows.begin(), rows.end(), [&files] (int first, int second)
    {
        const bool isFirstRequested { static_cast<bool> (files.getChild (first)[Id::isRequested.toJuceIdentifier()]) };
        const bool isSecondRequested { static_cast<bool> (files.getChild (second)[Id::isRequested.toJuceIdentifier()]) };

        if (isFirstRequested != isSecondRequested)
            return isFirstRequested;

        const bool isFirstProducer { files.getChild (first)[Id::output.toJuceIdentifier()].toString().isNotEmpty() };
        const bool isSecondProducer { files.getChild (second)[Id::output.toJuceIdentifier()].toString().isNotEmpty() };

        if (isFirstProducer != isSecondProducer)
            return isFirstProducer;

        return files.getChild (first)[Id::dependencies.toJuceIdentifier()].size() > files.getChild (second)[Id::dependencies.toJuceIdentifier()].size();
    });

    for (const auto rowIndex : rows)
    {
        indexJobs.addOrReplace (rowIndex, std::move (nextIndexJobs.at (rowIndex)));
        nextIndexJobs.erase (rowIndex);
        pool->addJob (indexJobs.at (rowIndex).get(), false);
    }

    for (int i { rows.size() - 1 }; i >= 0; --i)
    {
        const auto rowIndex { rows.at (i) };

        if (static_cast<bool> (files.getChild (rowIndex)[Id::isRequested.toJuceIdentifier()]) or files.getChild (rowIndex)[Id::output.toJuceIdentifier()].toString().isNotEmpty())
            pool->moveJobToFront (indexJobs.at (rowIndex).get());
    }
}

void Processor::addPrerequisiteJobs (const juce::ValueTree& files, const juce::ValueTree& unit)
{
    if (const auto* prerequisites { unit[Id::prerequisites.toJuceIdentifier()].getArray() }; prerequisites != nullptr)
    {
        for (const auto& prerequisite : *prerequisites)
        {
            const auto prerequisiteIndex { static_cast<int> (prerequisite) };
            const auto producer { files.getChild (prerequisiteIndex) };

            if (not static_cast<bool> (producer[Id::isIndexed.toJuceIdentifier()]) or producer.hasProperty (Id::message.toJuceIdentifier()) or isUnitStale (producer, prerequisiteIndex))
                requestUnit (prerequisiteIndex);
        }
    }
}

void Processor::addIndexJobs (const juce::ValueTree& request)
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    for (const auto rowIndex : getUnitRows (request))
    {
        const auto row { files.getChild (rowIndex) };

        if (not static_cast<bool> (row[Id::isIndexed.toJuceIdentifier()]) or row.hasProperty (Id::message.toJuceIdentifier()) or isUnitStale (row, rowIndex))
        {
            addPrerequisiteJobs (files, row);
            requestUnit (rowIndex);
            triggerAsyncUpdate();
        }
    }
}

void Processor::requestUnit (int unitRow)
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    jassert (unitRow >= 0 and unitRow < files.getNumChildren());

    auto row { files.getChild (unitRow) };
    const auto family { static_cast<int> (row[Id::family.toJuceIdentifier()]) };

    row.setProperty (Id::isRequested.toJuceIdentifier(), true, nullptr);

    if (not hasParseJob (row, unitRow, noRow)
        and index.languages.contains (family)
        and index.languages.at (family)->hasIndex()
        and not indexJobs.contains (unitRow)
        and not nextIndexJobs.contains (unitRow))
    {
        addIndexJob (row, unitRow);
    }
}

void Processor::requestAllUnits()
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
        if (files.getChild (unitIndex).hasProperty (Id::arguments.toJuceIdentifier()))
            requestUnit (unitIndex);

    triggerAsyncUpdate();
}

void Processor::handleAsyncUpdate()
{
    setUnitsJobs();

    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };

    for (const auto rowIndex : parseJobs.getFinishedRows())
    {
        if (not parseJobs.hasNextJob (rowIndex))
            addDocument (parseJobs.getJob (rowIndex));

        parseJobs.removeJob (*pool, rowIndex);
        setIndexed (rowIndex);
    }

    for (const auto rowIndex : jam::ThreadPoolJobs<IndexJob>::getFinishedRows (indexJobs))
    {
        if (not nextIndexJobs.contains (rowIndex))
        {
            addBindings (*indexJobs.at (rowIndex));
        }

        pool->removeJob (indexJobs.at (rowIndex).get(), true, jam::ThreadPoolJobs<IndexJob>::waitForJob);
        indexJobs.erase (rowIndex);
        setUnitIndexed (files.getChild (rowIndex), rowIndex);
    }

    addIndexJobs();
    setIndexed();

    if (static_cast<bool> (files[Id::isIndexed.toJuceIdentifier()]))
        index.setDocuments();
}

void Processor::addDocument (ParseJob& job)
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto row { files.getChild (job.rowIndex) };

    if (jam::String { row[Id::path.toJuceIdentifier()].toString() }.compare (job.path) == 0 and juce::File { job.path.toJuceString() }.getLastModificationTime() == job.modificationTime
        and job.language == index.languages.at (static_cast<int> (row[Id::family.toJuceIdentifier()])))
    {
        if (job.buffer.has_value() or job.document != nullptr)
            index.addDocument (job.path, std::move (job.document), job.sourceHash);
        else if (job.sourceHash != 0 and job.result.wasOk())
            index.addSourceHash (job.path, job.sourceHash);
        else
            index.addDocument (job.path, nullptr, 0);

        if (job.symbols != nullptr) index.addBindings (job.rowIndex, std::move (job.symbols));
        if (not job.result.wasOk()) model.setMessage (job.path + Id::diagnosticSeparator + job.result.getErrorMessage().toRawUTF8());

        if (job.buffer.has_value())
        {
            if (const auto unitRow { index.unitOwners->getRow (job.path) }; unitRow != Index::UnitOwners::noRow)
            {
                const auto unit { files.getChild (unitRow) };
                const auto family { static_cast<int> (unit[Id::family.toJuceIdentifier()]) };

                if (not hasParseJob (unit, unitRow, job.rowIndex) and index.languages.contains (family) and index.languages.at (family)->hasIndex())
                {
                    addPrerequisiteJobs (files, unit);
                    addIndexJob (unit, unitRow);
                }
            }
        }
        else
            for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
                if (const auto unit { files.getChild (unitIndex) }; hasDependency (unit, unitIndex, job.rowIndex))
                    updateUnitOnDiskEdit (unit, unitIndex, job.rowIndex);
    }
}

bool Processor::isUnitStale (const juce::ValueTree& unit, int unitIndex) const
{
    jassert (unit.isValid());

    const auto unitPathIndex { index.paths.indexOf (jam::Strings::getView (unit[Id::path.toJuceIdentifier()].toString()), false, 0) };

    if (const auto bound { index.symbolDocuments.find (unitPathIndex) }; bound != index.symbolDocuments.end())
    {
        const auto& [boundPathIndex, symbolDocument] { *bound };

        return symbolDocument->getTier() != SymbolDocument::Tier::semantic
            or symbolDocument->getHash() != getUnitStamp (unit, unitIndex, getArguments (unit));
    }

    return true;
}

void Processor::updateUnitOnDiskEdit (const juce::ValueTree& unit, int unitIndex, int finishedRowIndex)
{
    jassert (unit.isValid());

    const auto family { static_cast<int> (unit[Id::family.toJuceIdentifier()]) };
    const auto unitPathIndex { index.paths.indexOf (jam::Strings::getView (unit[Id::path.toJuceIdentifier()].toString()), false, 0) };
    const bool hasSemanticSymbols { index.symbolDocuments.contains (unitPathIndex) and index.symbolDocuments.at (unitPathIndex)->getTier() == SymbolDocument::Tier::semantic };
    const bool isActiveUnit { static_cast<bool> (unit[Id::isRequested.toJuceIdentifier()]) or hasOpenBuffer (unit) or hasSemanticSymbols };

    if (isUnitStale (unit, unitIndex)
        and not hasParseJob (unit, unitIndex, finishedRowIndex)
        and index.languages.contains (family)
        and index.languages.at (family)->hasIndex()
        and isActiveUnit)
    {
        addPrerequisiteJobs (unit.getParent(), unit);
        addIndexJob (unit, unitIndex);
    }
}

void Processor::addBindings (IndexJob& job)
{
    const auto files { model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    auto row { files.getChild (job.rowIndex) };

    if (jam::String { row[Id::path.toJuceIdentifier()].toString() }.compare (job.path) == 0)
    {
        if (job.symbols != nullptr)
            index.addBindings (job.rowIndex, std::move (job.symbols));
        else if (job.result.wasOk())
            job.result = index.addBindings (job.rowIndex, *job.temporary, job.hash, job.languageHash, job.family);

        if (not job.result.wasOk())
        {
            model.setMessage (job.path + Id::diagnosticSeparator + job.result.getErrorMessage().toRawUTF8());
            row.setProperty (Id::message.toJuceIdentifier(), job.result.getErrorMessage(), nullptr);
        }
    }
}

void Processor::addUnitsJob()
{
    const auto toolchain { model.state.getChildWithName (jam::Identifier::toType (Id::toolchain).toJuceIdentifier()) };

    if (toolchain.isValid())
    {
        unitsJobs.setJob (*pool, model.state.indexOf (toolchain), getUnitsJob (toolchain));
        setIndexed();
    }
}

std::unique_ptr<Processor::UnitsJob> Processor::getUnitsJob (const juce::ValueTree& toolchain)
{
    const auto manifest { model.state[Id::manifest.toJuceIdentifier()].toString() };
    const auto toolchainArgument { model.state[Id::toolchainArgument.toJuceIdentifier()].toString() };
    jam::Array<char> arguments;
    jam::Array<int> argumentCounts;
    jam::HashMap<jam::String, int> families;
    jam::Array<juce::File> roots;

    for (const auto& row : toolchain)
    {
        jam::Strings rowArguments (jam::ChildProcess::getArguments (jam::Strings::getView (row[Id::flag.toJuceIdentifier()].toString())));

        rowArguments.insert (0, jam::Strings::getView (row[Id::command.toJuceIdentifier()].toString()));
        argumentCounts.add (rowArguments.size());

        for (int argumentIndex { 0 }; argumentIndex < rowArguments.size(); ++argumentIndex)
            addArgument (arguments, rowArguments.getView (argumentIndex));
    }

    for (const auto& language : model.state)
        if (language.hasType (jam::Identifier::toType (Id::language).toJuceIdentifier()))
            for (const auto& extension : *language[Id::extensions.toJuceIdentifier()].getArray())
                families.addOrReplace (jam::String { extension.toString() }, static_cast<int> (language[Id::family.toJuceIdentifier()]));

    for (const auto& root : model.state.getChildWithName (jam::Identifier::toType (Id::roots).toJuceIdentifier()))
        roots.add (juce::File { root[Id::path.toJuceIdentifier()].toString() });

    juce::Array<juce::var> buildFiles;
    jam::Strings initialMessages;

    if (const auto* toolchainBuildFiles { toolchain[Id::buildFiles.toJuceIdentifier()].getArray() }; toolchainBuildFiles != nullptr)
        for (const auto& buildFile : *toolchainBuildFiles)
            buildFiles.addIfNotAlreadyThere (buildFile);

    if (toolchain.hasProperty (Id::message.toJuceIdentifier()))
        initialMessages.addIfNotAlreadyThere (jam::Strings::getView (toolchain[Id::message.toJuceIdentifier()].toString()), false);

    jam::HashMap<int, std::shared_ptr<const Language>> jobLanguages;
    jobLanguages.reserve (index.languages.size());

    for (const auto& [family, language] : index.languages)
        jobLanguages.emplace (family, language);

    return std::make_unique<UnitsJob> (*this, std::move (arguments), std::move (argumentCounts), jam::Strings::getView (LINGModel::getProjectDirectory (juce::File { manifest }).getFullPathName()),
                                       jam::Strings::getView (LINGModel::getCacheDirectory (juce::File { manifest }, jam::Strings::getView (toolchainArgument)).getFullPathName()),
                                       std::move (jobLanguages), std::move (families), std::move (roots), std::move (buildFiles), std::move (initialMessages));
}

void Processor::setUnitsJobs()
{
    for (const auto rowIndex : unitsJobs.getFinishedRows())
    {
        if (not unitsJobs.hasNextJob (rowIndex))
            setFiles (unitsJobs.getJob (rowIndex).files);

        unitsJobs.removeJob (*pool, rowIndex);
    }
}

void Processor::setFiles (const juce::ValueTree& files)
{
    if (files.hasProperty (Id::message.toJuceIdentifier()))
        model.setMessage (jam::Strings::getView (files[Id::message.toJuceIdentifier()].toString()));

    model.removeChild (model.state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()));
    model.appendChild (files);
}

Processor::UnitsJob::UnitsJob (Processor& ownerToUse, jam::Array<char> argumentsToUse, jam::Array<int> argumentCountsToUse, std::string_view directoryToUse, std::string_view cacheDirectoryToUse, jam::HashMap<int, std::shared_ptr<const Language>> languagesToUse, jam::HashMap<jam::String, int> familiesToUse, jam::Array<juce::File> rootsToUse, juce::Array<juce::var> buildFilesToUse, jam::Strings messagesToUse)
    : juce::ThreadPoolJob (jam::String { directoryToUse }.toJuceString()),
      owner (ownerToUse),
      arguments (std::move (argumentsToUse)),
      argumentCounts (std::move (argumentCountsToUse)),
      directory (directoryToUse),
      cacheDirectory (cacheDirectoryToUse),
      languages (std::move (languagesToUse)),
      families (std::move (familiesToUse)),
      roots (std::move (rootsToUse)),
      buildFiles (std::move (buildFilesToUse)),
      messages (std::move (messagesToUse))
{
}

juce::ThreadPoolJob::JobStatus Processor::UnitsJob::runJob()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::getFiles };
#endif

    try
    {
        const auto pointers (getArgumentPointers (arguments));
        jam::LanguageCallbacks callbacks {};

        callbacks.context = this;
        callbacks.addUnit = &UnitsJob::addUnit;
        callbacks.addBuildFile = &UnitsJob::addBuildFile;
        callbacks.addMessage = &UnitsJob::addMessage;

        for (const auto& [family, language] : languages)
            language->addUnits (pointers.data(), argumentCounts.data(), argumentCounts.size(), directory.c_str(), cacheDirectory.c_str(), callbacks);

        files.setProperty (Id::buildFiles.toJuceIdentifier(), buildFiles, nullptr);

        if (messages.size() > 0)
            files.setProperty (Id::message.toJuceIdentifier(), messages.joinIntoString (jam::String::charToString (Chars::newline)).toJuceString(), nullptr);
    }
    catch (const std::exception& error)
    {
        files.setProperty (Id::message.toJuceIdentifier(), juce::String (error.what()), nullptr);
    }

    isFinished.store (true, std::memory_order_release);
    owner.triggerAsyncUpdate();

    return jobHasFinished;
}

void Processor::UnitsJob::addUnit (void* context, const char* path, const char* directory, const char* output, const char* const* arguments, int argumentCount, const char* const* dependencies, int dependencyCount, const char* const* prerequisites, int prerequisiteCount)
{
    static constexpr int noFamily { -1 };

    auto& job { *static_cast<UnitsJob*> (context) };
    const juce::String unitPath { juce::String::fromUTF8 (path) };
    const jam::String extension { juce::File { unitPath }.getFileExtension().substring (1) };
    const auto family { job.families.contains (extension) ? job.families.at (extension) : noFamily };
    const juce::String unitOutput { juce::String::fromUTF8 (output) };
    auto row { job.files.getChild (job.getOrCreatePathIndex (jam::Strings::getView (unitPath), family)) };
    juce::Array<juce::var> unitArguments;

    for (int argumentIndex { 0 }; argumentIndex < argumentCount; ++argumentIndex)
        unitArguments.add (juce::String::fromUTF8 (arguments[argumentIndex]));

    row.setProperty (Id::directory.toJuceIdentifier(), juce::String::fromUTF8 (directory), nullptr);

    if (unitOutput.isNotEmpty())
        row.setProperty (Id::output.toJuceIdentifier(), unitOutput, nullptr);

    row.setProperty (Id::arguments.toJuceIdentifier(), unitArguments, nullptr);
    row.setProperty (Id::dependencies.toJuceIdentifier(), job.getOrCreateDependencyIndices (dependencies, dependencyCount, static_cast<int> (row[Id::family.toJuceIdentifier()])), nullptr);
    row.setProperty (Id::prerequisites.toJuceIdentifier(), job.getOrCreatePathIndices (prerequisites, prerequisiteCount, static_cast<int> (row[Id::family.toJuceIdentifier()])), nullptr);
}

void Processor::UnitsJob::addBuildFile (void* context, const char* path)
{
    auto& job { *static_cast<UnitsJob*> (context) };

    job.buildFiles.addIfNotAlreadyThere (juce::File { juce::String::fromUTF8 (path) }.getFullPathName());
}

void Processor::UnitsJob::addMessage (void* context, const char* text)
{
    auto& job { *static_cast<UnitsJob*> (context) };

    job.messages.addIfNotAlreadyThere (text != nullptr ? std::string_view { text } : std::string_view {}, false);
}

int Processor::UnitsJob::getOrCreatePathIndex (std::string_view path, int family)
{
    const auto fullPath { juce::File { jam::String { path }.toJuceString() }.getFullPathName() };

    if (const auto pathIndex { paths.indexOf (jam::Strings::getView (fullPath), false, 0) }; pathIndex >= 0)
        return pathIndex;

    juce::ValueTree row { jam::Identifier::toType (Id::file).toJuceIdentifier() };

    row.setProperty (Id::path.toJuceIdentifier(), fullPath, nullptr);
    row.setProperty (Id::family.toJuceIdentifier(), family, nullptr);
    files.appendChild (row, nullptr);
    paths.add (jam::Strings::getView (fullPath));
    return paths.size() - 1;
}

juce::Array<juce::var> Processor::UnitsJob::getOrCreatePathIndices (const char* const* filePaths, int filePathCount, int family)
{
    juce::Array<juce::var> pathIndices;

    for (int argumentIndex { 0 }; argumentIndex < filePathCount; ++argumentIndex)
        pathIndices.add (getOrCreatePathIndex (filePaths[argumentIndex] != nullptr ? std::string_view { filePaths[argumentIndex] } : std::string_view {}, family));

    return pathIndices;
}

juce::Array<juce::var> Processor::UnitsJob::getOrCreateDependencyIndices (const char* const* filePaths, int filePathCount, int family)
{
    juce::Array<juce::var> pathIndices;

    for (int argumentIndex { 0 }; argumentIndex < filePathCount; ++argumentIndex)
    {
        const juce::String filePath { juce::String::fromUTF8 (filePaths[argumentIndex]) };

        if (isWithinRoots (juce::File { filePath }))
            pathIndices.add (getOrCreatePathIndex (jam::Strings::getView (filePath), family));
    }

    return pathIndices;
}

bool Processor::UnitsJob::isWithinRoots (const juce::File& file) const
{
    return LINGModel::isWithinRoots (roots, file);
}
