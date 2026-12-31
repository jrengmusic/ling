#include "Processor.h"
#include "LibraryLanguage.h"
#include "languages/MarkdownLanguage.h"
#include "languages/MermaidLanguage.h"
#include "languages/JsonLanguage.h"
#include "languages/CssLanguage.h"
#include "languages/XmlLanguage.h"
#include "languages/HtmlLanguage.h"

static std::shared_ptr<const jam::MemoryBlock> getIntBlock (const jam::Array<int>& indices)
{
    return std::make_shared<const jam::MemoryBlock> (indices.data(), static_cast<size_t> (indices.size()) * sizeof (int32_t));
}

jam::ThreadPool::Options Processor::getPoolOptions (int threadCount)
{
    static constexpr size_t workerStackSizeBytes { 8 << 20 };

    return jam::ThreadPool::Options {}.withNumberOfThreads (threadCount)
                                      .withThreadStackSizeBytes (workerStackSizeBytes);
}

Processor::Processor (LINGModel& newModel)
    : model { newModel }
    , index { model }
    , ownedPool { std::make_unique<jam::ThreadPool> (getPoolOptions (LINGModel::getDefaultThreads())) }
    , pool { *ownedPool }
{
    model.getProperties().addListener (this);
    registerEvents();
    addLanguages();
}

Processor::Processor (LINGModel& newModel, jam::ThreadPool& sharedPool)
    : model { newModel }
    , index { model }
    , ownedPool { nullptr }
    , pool { sharedPool }
{
    model.getProperties().addListener (this);
    registerEvents();
    addLanguages();
}

Processor::~Processor()
{
    model.getProperties().removeListener (this);

    unitsJobs.removeAllJobs (pool.get());
    parseJobs.removeAllJobs (pool.get());

    for (const auto& [rowIndex, job] : indexJobs)
        pool.get().removeJob (job.get(), true, jam::ThreadPoolJobs<IndexJob>::waitForJob);
}

bool Processor::hasParseJob (const jam::Properties& unit, int unitIndex, int rowIndex) const
{
    const auto dependenciesValue { unit.getProperty (Id::dependencies) };
    const auto dependencies { Index::getIntSpan (dependenciesValue) };
    const auto isParsing { [this, rowIndex] (int dependency) { return dependency != rowIndex and parseJobs.hasJob (dependency); } };

    return isParsing (unitIndex)
        or std::any_of (dependencies.begin(), dependencies.end(), isParsing);
}

bool Processor::hasIndexJob (int unitRow) const
{
    return indexJobs.contains (unitRow) or nextIndexJobs.contains (unitRow);
}

bool Processor::hasOpenBuffer (const jam::Properties& unit) const
{
    EXPECT (unit.isValid());

    const auto buffers { model.getTree (Id::buffers) };

    if (buffers.getChildWithProperty (Id::path, unit.getProperty (Id::path)).isValid())
        return true;

    const auto dependenciesValue { unit.getProperty (Id::dependencies) };
    const auto dependencies { Index::getIntSpan (dependenciesValue) };

    if (not dependencies.empty())
    {
        const auto files { unit.getParent() };

        return std::any_of (dependencies.begin(), dependencies.end(), [&buffers, &files] (int dependency)
        {
            return buffers.getChildWithProperty (Id::path, files.getChild (dependency).getProperty (Id::path)).isValid();
        });
    }

    return false;
}

int64_t Processor::getUnitHash (const jam::Properties& unit, int unitIndex, const jam::Array<char>& arguments) const
{
    const auto dependenciesValue { unit.getProperty (Id::dependencies) };
    const auto dependencies { Index::getIntSpan (dependenciesValue) };
    const auto getSourceHash { [this] (int rowIndex) -> std::uint64_t
    {
        const auto pathIndex { index.rowPaths.at (rowIndex) };

        if (const auto stored { index.sourceHashes.find (pathIndex) }; stored != index.sourceHashes.end())
        {
            const auto& [storedIndex, storedHash] { *stored };

            return static_cast<std::uint64_t> (storedHash);
        }

        return 0;
    } };
    auto hash { jam::Wyhash::fold (jam::Wyhash::hashBytes (arguments.data(), static_cast<size_t> (arguments.size())), getSourceHash (unitIndex)) };
    const auto [configArguments, configCounts] { getConfig() };

    hash = jam::Wyhash::fold (hash, jam::Wyhash::hashBytes (configArguments.data(), static_cast<size_t> (configArguments.size())));
    hash = jam::Wyhash::fold (hash, jam::Wyhash::hashBytes (configCounts.data(), static_cast<size_t> (configCounts.size()) * sizeof (int)));

    for (const auto dependency : dependencies)
        hash = jam::Wyhash::fold (hash, getSourceHash (dependency));

    hash = jam::Wyhash::fold (hash, static_cast<std::uint64_t> (getLanguageHash (jam::PropertyConvert::toInt (unit.getProperty (Id::family)))));

    if (const auto unitFiles { index.unitOwners->files.find (unitIndex) }; unitFiles != index.unitOwners->files.end())
    {
        const auto& [ownerRow, fileRows] { *unitFiles };

        for (const auto fileRow : fileRows)
        {
            const auto filePath { index.paths.getView (index.rowPaths.at (fileRow)) };

            hash = jam::Wyhash::fold (hash, jam::Wyhash::hashBytes (filePath.data(), filePath.size()));
        }
    }

    return static_cast<int64_t> (hash);
}

int64_t Processor::getLanguageHash (int family) const
{
    return jam::PropertyConvert::toInt64 (model.getProperties().getChildWithProperty (Id::family, family).getProperty (Id::hash));
}

int64_t Processor::getUnitStamp (int64_t unitHash, const jam::File& output)
{
    return static_cast<int64_t> (jam::Wyhash::fold (static_cast<std::uint64_t> (unitHash), output.existsAsFile() ? 1 : 0));
}

jam::Properties Processor::getUnit (std::string_view path) const
{
    if (const auto unitRow { index.unitOwners->getRow (path) }; unitRow != Index::UnitOwners::noRow)
        return model.getTree (Id::files).getChild (unitRow);

    return {};
}

jam::Array<char> Processor::getArguments (const jam::Properties& unit) const
{
    jam::Array<char> arguments {};
    const auto argumentsValue { unit.getProperty (Id::arguments) };

    if (const auto* unitArguments { std::get_if<jam::Strings> (&argumentsValue) }; unitArguments != nullptr)
        for (const auto argument : *unitArguments)
            addArgument (arguments, argument);

    return arguments;
}

void Processor::addArgument (jam::Array<char>& arguments, std::string_view argument)
{
    arguments.insertArray (arguments.size(), argument.data(), static_cast<int> (argument.size()));
    arguments.add (static_cast<char> (Chars::nullCharacter));
}

jam::Array<const char*> Processor::getArgumentPointers (const jam::Array<char>& arguments)
{
    jam::Array<const char*> pointers {};

    for (int position { 0 }; position < arguments.size(); ++position)
        if (position == 0 or arguments.at (position - 1) == static_cast<char> (Chars::nullCharacter))
            pointers.add (&arguments.at (position));

    return pointers;
}

std::pair<jam::Array<char>, jam::Array<int>> Processor::getConfig() const
{
    jam::Array<char> configArguments {};
    jam::Array<int> configCounts {};
    const auto configTree { model.getTree (Id::config) };

    for (int rowIndex { 0 }; rowIndex < configTree.getNumChildren(); ++rowIndex)
    {
        const auto argumentsValue { configTree.getChild (rowIndex).getProperty (Id::arguments) };

        if (const auto* rowArguments { std::get_if<jam::Strings> (&argumentsValue) }; rowArguments != nullptr)
        {
            configCounts.add (rowArguments->size());

            for (const auto& argument : *rowArguments)
                addArgument (configArguments, argument);
        }
    }

    return { std::move (configArguments), std::move (configCounts) };
}

void Processor::registerEvents()
{
    events.add (Id::goToDefinition, [this] (const jam::Identifier&, jam::Properties& request) { query.goToDefinition (request, index); });
    events.add (Id::findReferences, [this] (const jam::Identifier&, jam::Properties& request) { query.findReferences (request, index); });
    events.add (Id::hover, [this] (const jam::Identifier&, jam::Properties& request) { query.hover (request, index); });
    events.add (Id::documentSymbol, [this] (const jam::Identifier&, jam::Properties& request) { query.documentSymbol (request, index); });
    events.add (Id::workspaceSymbol, [this] (const jam::Identifier&, jam::Properties& request) { index.addCachedDocuments (pool.get()); query.workspaceSymbol (request, index); });
    events.add (Id::completion, [this] (const jam::Identifier&, jam::Properties& request) { query.completion (request, index); });
    events.add (Id::goToImplementation, [this] (const jam::Identifier&, jam::Properties& request) { query.goToImplementation (request, index); });
    events.add (Id::prepareCallHierarchy, [this] (const jam::Identifier&, jam::Properties& request) { query.prepareCallHierarchy (request, index); });
    events.add (Id::incomingCalls, [this] (const jam::Identifier&, jam::Properties& request) { query.incomingCalls (request, index); });
    events.add (Id::outgoingCalls, [this] (const jam::Identifier&, jam::Properties& request) { query.outgoingCalls (request, index); });
    events.add (Id::diagnostics, [this] (const jam::Identifier&, jam::Properties& request) { query.diagnostics (request, index); });
    events.add (Id::publishDiagnostics, [this] (const jam::Identifier&, jam::Properties& request) { query.publishDiagnostics (request, index); });
    events.add (Id::switchSourceHeader, [this] (const jam::Identifier&, jam::Properties& request) { query.switchSourceHeader (request, index); });
    events.add (Id::inlayHint, [this] (const jam::Identifier&, jam::Properties& request) { query.inlayHint (request, index); });
    events.add (Id::semanticTokens, [this] (const jam::Identifier&, jam::Properties& request) { query.semanticTokens (request, index); });
    events.add (Id::semanticTokensRange, [this] (const jam::Identifier&, jam::Properties& request) { query.semanticTokensRange (request, index); });
    events.add (Id::selectionRange, [this] (const jam::Identifier&, jam::Properties& request) { query.selectionRange (request, index); });
    events.add (Id::textObject, [this] (const jam::Identifier&, jam::Properties& request) { query.textObject (request, index); });
    events.add (Id::documentHighlight, [this] (const jam::Identifier&, jam::Properties& request) { query.documentHighlight (request, index); });
    events.add (Id::rename, [this] (const jam::Identifier&, jam::Properties& request) { query.rename (request, index, pool.get()); });
    events.add (Id::typeDefinition, [this] (const jam::Identifier&, jam::Properties& request) { query.typeDefinition (request, index); });
    events.add (Id::codeAction, [this] (const jam::Identifier&, jam::Properties& request) { query.codeAction (request, index); });
    events.add (Id::impact, [this] (const jam::Identifier&, jam::Properties& request) { query.impact (request, index); });

    bufferEvents.add (Id::setBuffer, [this] (const jam::Identifier&, jam::Properties& request) { setBuffer (request); });
    bufferEvents.add (Id::removeBuffer, [this] (const jam::Identifier&, jam::Properties& request) { removeBuffer (request); });

    propertyEvents.add (Id::path, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::file)))
            setFile (tree);
        else if (tree.hasType (jam::Identifier::toType (Id::language)))
        {
            setLanguage (tree);
            addUnitsJob();
            triggerAsyncUpdate();
        }
    });
    propertyEvents.add (Id::hash, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (tree.hasType (jam::Identifier::toType (Id::language)))
            setLanguageHash (tree);
    });
    propertyEvents.add (Id::isParsed, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (jam::PropertyConvert::toBool (tree.getProperty (Id::isParsed)))
            runRequests();
    });
    propertyEvents.add (Id::isIndexed, [this] (const jam::Identifier&, jam::Properties& tree)
    {
        if (jam::PropertyConvert::toBool (tree.getProperty (Id::isIndexed)))
        {
            if (tree.hasType (jam::Identifier::toType (Id::file)))
                addDiagnosticRequests (tree);

            runRequests();
        }
    });

    childEvents.add (jam::Identifier::toType (Id::files), [this] (const jam::Identifier&, jam::Properties& files)
    {
        addJobs (files);
    });
    childEvents.add (jam::Identifier::toType (Id::request), [this] (const jam::Identifier&, jam::Properties& request)
    {
        if (Query::isValidRequest (request))
        {
            if (const auto command { Query::getCommand (request) }; events.contains (command))
            {
                if (command != Id::publishDiagnostics and not isOutside (request))
                    addParseJobs (request);

                addIndexJobs (request);
            }

            if (isRequestReady (request))
                runRequest (request);
            else
                moveRequestJobsToFront (request);
        }
        else
        {
            Query::setError (request, lsp::ErrorCodes::InvalidParams);
        }
    });
    childEvents.add (jam::Identifier::toType (Id::language), [this] (const jam::Identifier&, jam::Properties& language)
    {
        setLanguage (language);
        addUnitsJob();
        triggerAsyncUpdate();
    });
    childEvents.add (jam::Identifier::toType (Id::toolchain), [this] (const jam::Identifier&, jam::Properties&)
    {
        addUnitsJob();
    });
}

bool Processor::isOutside (const jam::Properties& request) const
{
    return unitsJobs.isEmpty()
       and model.getTree (Id::files).hasProperty (Id::buildFiles)
       and Query::getCommand (request) != Id::workspaceSymbol
       and not model.pathRows.contains (Query::getFile (request).getFullPathName());
}

jam::Identifier Processor::getScope (const jam::Properties& request) const
{
    const auto& readiness { *map::Readiness::getInstance() };

    if (model.pathRows.contains (Query::getFile (request).getFullPathName()))
    {
        if (const auto entry { readiness.find (Query::getCommand (request)) }; entry != readiness.end())
        {
            const auto& [operation, scope] { *entry };

            return scope;
        }
    }

    return Id::files;
}

jam::Array<int> Processor::getUnitRows (const jam::Properties& request) const
{
    const auto files { model.getTree (Id::files) };
    jam::Array<int> rows {};

    if (getScope (request) == Id::files)
    {
        if (not isOutside (request))
        {
            for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
                if (files.getChild (rowIndex).hasProperty (Id::arguments))
                    rows.add (rowIndex);
        }
    }
    else if (const auto unitRow { index.unitOwners->getRow (Query::getFile (request).getFullPathName()) }; unitRow != Index::UnitOwners::noRow)
    {
        rows.add (unitRow);

        if (getScope (request) == Id::dependencies)
        {
            const auto dependenciesValue { files.getChild (unitRow).getProperty (Id::dependencies) };

            for (const auto dependency : Index::getIntSpan (dependenciesValue))
                if (const auto ownerRow { index.unitOwners->getRow (jam::PropertyConvert::toString (files.getChild (dependency).getProperty (Id::path))) }; ownerRow != Index::UnitOwners::noRow)
                    rows.addIfNotAlreadyThere (ownerRow);
        }
    }

    return rows;
}

jam::Array<int> Processor::getFailedRows (const jam::Properties& request) const
{
    const auto files { model.getTree (Id::files) };
    jam::Array<int> rows;

    for (const auto rowIndex : getUnitRows (request))
        if (files.getChild (rowIndex).hasProperty (Id::message))
            rows.add (rowIndex);

    return rows;
}

jam::String Processor::getMessage (const jam::Array<int>& rows) const
{
    const auto files { model.getTree (Id::files) };
    jam::Strings messages {};

    for (const auto rowIndex : rows)
    {
        const auto row { files.getChild (rowIndex) };

        messages.add (jam::PropertyConvert::toString (row.getProperty (Id::path)) + Id::diagnosticSeparator + jam::PropertyConvert::toString (row.getProperty (Id::message)));
    }

    return messages.joinIntoString (jam::String::charToString (Chars::newline));
}

jam::String Processor::getRequestError (const jam::Properties& request) const
{
    const auto key { Query::getCommand (request) };

    if (not isSyntaxCommand (key))
        if (const auto failedRows (getFailedRows (request)); not failedRows.isEmpty())
            return getMessage (failedRows);

    const auto files { model.getTree (Id::files) };
    const auto path { Query::getFile (request).getFullPathName() };

    if (files.hasProperty (Id::message) and (key == Id::workspaceSymbol or not model.pathRows.contains (path)))
        return jam::PropertyConvert::toString (files.getProperty (Id::message));

    if (isOutside (request) and not request.getParent().hasProperty (Id::positionEncoding))
        return path + Id::diagnosticSeparator + jam::String { text::Diagnostics::failFileOutside };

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
        Id::typeDefinition,
        Id::hover
    };

    return strictCommands.contains (command);
}

bool Processor::isSyntaxCommand (const jam::Identifier& command)
{
    static const jam::HashSet<jam::Identifier> syntaxCommands {
        Id::switchSourceHeader,
        Id::selectionRange,
        Id::textObject,
        Id::semanticTokens,
        Id::semanticTokensRange
    };

    return syntaxCommands.contains (command);
}

bool Processor::hasReadyRows (const jam::Properties& request, const jam::Identifier& readinessProperty) const
{
    const auto files { model.getTree (Id::files) };
    const auto scope { getScope (request) };

    if (scope == Id::files)
        return jam::PropertyConvert::toBool (files.getProperty (readinessProperty));

    const auto isReady { [&files, &readinessProperty] (int rowIndex)
    {
        return jam::PropertyConvert::toBool (files.getChild (rowIndex).getProperty (readinessProperty));
    } };
    const auto unitRows (scope == Id::dependencies ? getUnitRows (request) : jam::Array<int> {});

    return isReady (model.pathRows.at (Query::getFile (request).getFullPathName())) and std::all_of (unitRows.begin(), unitRows.end(), isReady);
}

bool Processor::isRequestIndexed (const jam::Properties& request) const
{
    const auto hasPendingParse { [this, &request]
    {
        const auto files { model.getTree (Id::files) };
        const auto rows (getUnitRows (request));

        return std::any_of (rows.begin(), rows.end(), [this, &files] (int unitRow) { return hasParseJob (files.getChild (unitRow), unitRow, Index::UnitOwners::noRow); });
    } };

    return hasReadyRows (request, Id::isIndexed) and (parseJobs.isEmpty() or not hasPendingParse());
}

bool Processor::hasSemanticUnit (const jam::Properties& request) const
{
    const auto files { model.getTree (Id::files) };
    const auto rows (getUnitRows (request));

    return std::any_of (rows.begin(), rows.end(), [this, &files] (int unitRow)
    {
        const auto unit { files.getChild (unitRow) };

        return index.hasIndex (jam::PropertyConvert::toInt (unit.getProperty (Id::family)))
           and index.hasSemanticSymbols (index.rowPaths.at (unitRow));
    });
}

bool Processor::hasPendingRequest (const jam::Identifier& command) const
{
    for (const auto& connection : model.getTree (Id::connections))
        for (const auto& request : connection)
            if (Query::getCommand (request) == command)
                return true;

    return false;
}

bool Processor::isRequestReady (const jam::Properties& request) const
{
    const auto command { Query::getCommand (request) };
    const bool readsSyntax { not events.contains (command) or isSyntaxCommand (command) };

    return not model.hasEmptyFiles()
       and (isOutside (request)
            or isRequestIndexed (request)
            or (not isStrictCommand (command)
                and hasReadyRows (request, Id::isParsed)
                and (readsSyntax or not hasSemanticUnit (request))));
}

void Processor::moveRequestJobsToFront (const jam::Properties& request)
{
    const auto path { Query::getFile (request).getFullPathName() };
    const auto files { model.getTree (Id::files) };

    if (const auto unitRow { index.unitOwners->getRow (path) }; unitRow != Index::UnitOwners::noRow)
    {
        auto unit { files.getChild (unitRow) };
        const auto dependenciesValue { unit.getProperty (Id::dependencies) };
        const auto dependencies { Index::getIntSpan (dependenciesValue) };
        const auto moveParseJobToFront { [this] (int rowIndex)
        {
            parseJobs.moveJobToFront (pool.get(), rowIndex);
        } };

        moveParseJobToFront (unitRow);

        for (const auto dependency : dependencies)
            moveParseJobToFront (dependency);

        if (const auto pathEntry { model.pathRows.find (path) }; pathEntry != model.pathRows.end())
        {
            const auto& [rowPath, rowIndex] { *pathEntry };
            moveParseJobToFront (rowIndex);
        }

        const auto moveIndexJobToFront { [this, &files] (int rowIndex)
        {
            files.getChild (rowIndex).setProperty (Id::isRequested, true);

            if (const auto job { indexJobs.find (rowIndex) }; job != indexJobs.end())
            {
                auto& [jobRow, indexJob] { *job };
                pool.get().moveJobToFront (indexJob.get());
            }
        } };

        const auto prerequisitesValue { unit.getProperty (Id::prerequisites) };
        const auto prerequisites { Index::getIntSpan (prerequisitesValue) };

        for (const auto prerequisite : prerequisites)
            moveIndexJobToFront (prerequisite);

        moveIndexJobToFront (unitRow);
    }
}

void Processor::runRequests()
{
    for (const auto& connection : model.getTree (Id::connections))
    {
        jam::Array<jam::Properties> pending {};

        for (const auto& request : connection)
            if (isRequestReady (request))
                pending.add (request);

        for (auto& request : pending)
            if (bufferEvents.contains (Query::getCommand (request)) or isRequestReady (request))
                runRequest (request);
    }
}

void Processor::addDiagnosticRequests (const jam::Properties& file)
{
    const auto filePath { jam::PropertyConvert::toString (file.getProperty (Id::path)) };
    const auto directory { jam::File { filePath }.getParentDirectory().getFullPathName() };

    if (not getUnit (filePath).hasProperty (Id::message))
    {
        for (auto connection : model.getTree (Id::connections))
        {
            if (connection.hasProperty (Id::positionEncoding))
            {
                jam::Properties request { jam::Identifier::toType (Id::request) };
                jam::Strings arguments;

                arguments.add (filePath);
                request.setProperty (Id::command, Id::publishDiagnostics.toString());
                request.setProperty (Id::directory, directory);
                request.setProperty (Id::arguments, arguments);
                request.setProperty (Id::positionEncoding, connection.getProperty (Id::positionEncoding));
                connection.appendChild (request);
            }
        }
    }
}

void Processor::setIndexed (int rowIndex)
{
    const auto files { model.getTree (Id::files) };
    auto row { files.getChild (rowIndex) };
    bool isIndexed { not parseJobs.hasJob (rowIndex) };

    if (const auto unitRow { index.unitOwners->getRow (jam::PropertyConvert::toString (row.getProperty (Id::path))) }; unitRow != Index::UnitOwners::noRow)
    {
        const auto unitTree { files.getChild (unitRow) };
        const auto unitFamily { jam::PropertyConvert::toInt (unitTree.getProperty (Id::family)) };
        const auto unitPathIndex { index.rowPaths.at (unitRow) };
        const bool hasNoIndexPending { not hasIndexJob (unitRow) };
        const bool needsIndex { index.hasIndex (unitFamily) };

        isIndexed = isIndexed and hasNoIndexPending and (index.hasSemanticSymbols (unitPathIndex) or unitTree.hasProperty (Id::message) or not needsIndex);
    }

    row.setProperty (Id::isIndexed, isIndexed);
    row.setProperty (Id::isParsed, not parseJobs.hasJob (rowIndex));
}

void Processor::setUnitIndexed (const jam::Properties& unit, int unitIndex)
{
    setIndexed (unitIndex);

    const auto dependenciesValue { unit.getProperty (Id::dependencies) };
    const auto dependencies { Index::getIntSpan (dependenciesValue) };

    if (not dependencies.empty())
    {
        const auto files { model.getTree (Id::files) };

        for (const auto rowIndex : dependencies)
        {
            if (const auto unitRow { index.unitOwners->getRow (jam::PropertyConvert::toString (files.getChild (rowIndex).getProperty (Id::path))) }; unitRow != Index::UnitOwners::noRow)
            {
                if (unitRow == unitIndex)
                    setIndexed (rowIndex);
            }
        }
    }
}

void Processor::setIndexed()
{
    auto files { model.getTree (Id::files) };
    const auto areAllRowsReady { [&files] (const jam::Identifier& readinessProperty)
    {
        for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
            if (not jam::PropertyConvert::toBool (files.getChild (rowIndex).getProperty (readinessProperty)))
                return false;

        return true;
    } };
    const bool isToolchainValid { model.getTree (Id::toolchain).isValid() };
    const bool isParseIdle { parseJobs.isEmpty() and unitsJobs.isEmpty() };

    files.setProperty (Id::isIndexed,
                       isToolchainValid
                           and isParseIdle
                           and indexJobs.empty()
                           and nextIndexJobs.empty()
                           and areAllRowsReady (Id::isIndexed));

    files.setProperty (Id::isParsed,
                       isToolchainValid
                           and isParseIdle
                           and areAllRowsReady (Id::isParsed));

    const int pendingJobs { parseJobs.size() + static_cast<int> (indexJobs.size() + nextIndexJobs.size()) + unitsJobs.size() };
    const int previousJobCount { model.getParameters().load<int> (jam::Identifier::toType (Id::overlay), Id::jobCount) };

    model.storeValue (jam::Identifier::toType (Id::overlay), Id::jobCount, pendingJobs == 0 ? 0 : jam::Utilities::findMaximum (previousJobCount, pendingJobs));
    model.storeValue (jam::Identifier::toType (Id::overlay), Id::pendingJobCount, pendingJobs);
}

void Processor::runRequest (jam::Properties& request)
{
    const auto argumentsValue { request.getProperty (Id::arguments) };
    EXPECT (std::holds_alternative<jam::Strings> (argumentsValue));

    const auto key { Query::getCommand (request) };

    if (events.contains (key) or bufferEvents.contains (key))
    {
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
            const Index::DocumentScope documentScope { index, pool.get() };

            const auto pathIndex { query.getPathIndex (request, index) };
            const bool needsDocument { key != Id::switchSourceHeader and key != Id::publishDiagnostics };

            if (needsDocument and index.sourceHashes.contains (pathIndex) and index.getOrCreateDocument (pathIndex) == nullptr)
            {
                Query::setDocumentError (request, index.paths.getView (pathIndex));
            }
            else
            {
                const auto tier { isRequestIndexed (request) and index.getTier (pathIndex) != SymbolDocument::Tier::syntactic ? Id::semantic : Id::syntactic };

                request.setProperty (Id::tier, tier.toString());

                events.get (key, request);
            }
        }
    }
    else
    {
        Query::setError (request, lsp::ErrorCodes::InvalidParams);
    }
}

jam::File Processor::getOrCreateLanguages()
{
    static const jam::String languagesHash { CAST_LANGUAGES_HASH };

    const auto cache { LINGModel::getCacheDirectory().getChildFile (files::language) };
    const auto languages { cache.getChildFile (languagesHash) };

    if (languages.isDirectory())
        return languages;

    [[maybe_unused]] const auto isCreated { cache.createDirectory() };
    EXPECT (isCreated.wasOk());

    jam::TemporaryFile temporary { languages };

    for (int resourceIndex { 0 }; resourceIndex < BinaryData::namedResourceListSize; ++resourceIndex)
    {
        const char* resourceName { BinaryData::namedResourceList[resourceIndex] };
        const auto resourceFile { jam::File::createFileWithoutCheckingPath (BinaryData::getNamedResourceOriginalFilename (resourceName)) };

        if (resourceFile.hasFileExtension (files::archiveExtension))
        {
            int resourceSize { 0 };
            const char* resourceData { BinaryData::getNamedResource (resourceName, resourceSize) };
            jam::ZipFile zip { std::make_unique<jam::MemoryInputStream> (resourceData, static_cast<size_t> (resourceSize), false) };
            [[maybe_unused]] const auto unpacked { zip.uncompressTo (temporary.getFile().getChildFile (resourceFile.getFileNameWithoutExtension()), true) };
            EXPECT (unpacked.wasOk());
        }
    }

    if (temporary.getFile().moveFileTo (languages))
    {
        const auto languageDirectories (LINGModel::getLanguageDirectories());

        for (const auto& child : cache.findChildFiles (jam::File::TypesOfFileToFind::findDirectories, false))
        {
            const auto isKept { child == languages
                                or std::any_of (languageDirectories.begin(), languageDirectories.end(),
                                       [&child] (const jam::File& directory) { return directory.getFileName().compare (child.getFileName()) == 0; }) };

            if (not isKept)
            {
                [[maybe_unused]] const auto isDeleted { child.deleteRecursively() };
                EXPECT (isDeleted);
            }
        }
    }

    return languages;
}

void Processor::setLanguage (jam::Properties languageRow)
{
    if (languageRow.hasProperty (Id::path))
    {
        const jam::File folder { jam::PropertyConvert::toString (languageRow.getProperty (Id::path)) };
        const auto name { jam::PropertyConvert::toString (languageRow.getProperty (Id::name)) };
        const auto build { LINGModel::getLanguageLibrary (folder) };
        const auto isBuilt { build.existsAsFile() };
        const auto isEmbeddedDefault { not isBuilt and name.compare (files::defaultLanguage) == 0 };
        const auto constructionFile { folder.getChildFile (files::languageConstruction) };
        const auto origin { isEmbeddedDefault ? jam::String { files::languageConstruction } : constructionFile.getFullPathName() };
        jam::Strings extensions {};

        if (isEmbeddedDefault)
        {
            const BinaryData::Raw resource { files::languageConstruction };

            extensions = LINGModel::getLanguageExtensions (std::string_view { resource.data, static_cast<size_t> (resource.size) }, origin);
        }
        else
        {
            const auto constructionText { constructionFile.loadFileAsString() };

            extensions = LINGModel::getLanguageExtensions (constructionText.view(), origin);
        }

        const auto source { isBuilt ? build : getOrCreateLanguages().getChildFile (name).getChildFile (build.getFileName()) };

        if (extensions.isEmpty())
            model.setMessage (origin + Id::diagnosticSeparator + text::Diagnostics::failExtensionsNotFound);

        languageRow.setProperty (Id::extensions, extensions);

        const auto bytes (source.loadFileAsData());
        const auto hash { static_cast<int64_t> (jam::Wyhash::hashBytes (bytes.getData(), bytes.getSize())) };
        const auto cache { LINGModel::getCacheDirectory().getChildFile (files::language).getChildFile (name) };
        const auto copy { cache.getChildFile (jam::String { hash }).withFileExtension (build.getFileExtension()) };
        const auto library { isBuilt ? copy : source };

        if (isBuilt and not copy.existsAsFile())
        {
            [[maybe_unused]] const auto isCreated { cache.createDirectory() };
            [[maybe_unused]] const auto isWritten { copy.replaceWithData (bytes) };
            EXPECT (isCreated.wasOk() and isWritten.wasOk());

            for (const auto& file : cache.findChildFiles (jam::File::TypesOfFileToFind::findFiles, false))
            {
                if (file != copy)
                {
                    [[maybe_unused]] const auto isDeleted { file.deleteFile() };
                    EXPECT (isDeleted);
                }
            }
        }

        if (auto language { jam::LanguageLibrary::getLanguageLibrary (library, files::languageEntry.toString().c_str()) }; language != nullptr)
        {
            const auto family { jam::PropertyConvert::toInt (languageRow.getProperty (Id::family)) };
            index.languages.set (family, std::make_shared<const LibraryLanguage> (language));
            index.loadedLanguages.add (index.languages.at (family));
            languageRow.setProperty (Id::hash, hash);
        }
        else
        {
            model.setMessage (jam::String { text::Diagnostics::failLanguageLoad } + Id::diagnosticSeparator + library.getFullPathName());
        }
    }
}

void Processor::childAdded (jam::Properties&, jam::Properties& childWhichHasBeenAdded)
{
    const auto childType { childWhichHasBeenAdded.getType() };

    if (childEvents.contains (childType))
        childEvents.get (childType, childWhichHasBeenAdded);
}

void Processor::childRemoved (jam::Properties&, jam::Properties& childWhichHasBeenRemoved, int)
{
    if (childWhichHasBeenRemoved.hasType (jam::Identifier::toType (Id::connection)))
    {
        const auto bufferPaths (getBufferPaths (childWhichHasBeenRemoved));

        for (const auto path : bufferPaths)
        {
            removeUnusedBuffer (path);
            sendFileChangeMessage (path);
        }

        clearUnusedRequests();
    }
    else if (childWhichHasBeenRemoved.hasType (jam::Identifier::toType (Id::request)))
    {
        clearUnusedRequests();
    }
}

void Processor::clearUnusedRequests()
{
    const auto files { model.getTree (Id::files) };
    jam::HashSet<int> activeUnits {};
    const auto addActiveUnit { [&activeUnits, &files] (int unitRow)
    {
        activeUnits.insert (unitRow);

        const auto prerequisitesValue { files.getChild (unitRow).getProperty (Id::prerequisites) };
        const auto prerequisites { Index::getIntSpan (prerequisitesValue) };

        for (const auto prerequisite : prerequisites)
            activeUnits.insert (prerequisite);
    } };

    for (const auto& connection : model.getTree (Id::connections))
        for (const auto& request : connection)
            for (const auto unitRow : getUnitRows (request))
                addActiveUnit (unitRow);

    for (const auto& [unitRow, job] : nextIndexJobs)
        addActiveUnit (unitRow);

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        auto row { files.getChild (rowIndex) };

        if (row.hasProperty (Id::isRequested) and not activeUnits.contains (rowIndex))
            row.removeProperty (Id::isRequested);
    }
}

void Processor::addJobs (const jam::Properties& files)
{
    index.addPathRows (files);
    index.addUnitRows (files);
    index.removeDocuments (files);
    nextIndexJobs.clear();
    model.prepareProjectCaches();

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        const auto row { files.getChild (rowIndex) };

        if (index.languages.contains (jam::PropertyConvert::toInt (row.getProperty (Id::family))))
            addJob (row, rowIndex);
    }

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
        setIndexed (rowIndex);

    for (const auto& connection : model.getTree (Id::connections))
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
    static constexpr std::string_view markdownExtension { "md" };
    static constexpr std::string_view mermaidExtension { "mmd" };
    static constexpr std::string_view jsonExtension { "json" };
    static constexpr std::string_view cssExtension { "css" };
    static constexpr std::string_view xmlExtension { "xml" };
    static constexpr std::string_view htmlExtension { "html" };

    static const jam::HashMap<jam::String, std::shared_ptr<const Language> (*) (std::string_view)> builtInLanguages {
        { jam::String { markdownExtension }, &getBuiltInLanguage<MarkdownLanguage> },
        { jam::String { mermaidExtension }, &getBuiltInLanguage<MermaidLanguage> },
        { jam::String { jsonExtension }, &getBuiltInLanguage<JsonLanguage> },
        { jam::String { cssExtension }, &getBuiltInLanguage<CssLanguage> },
        { jam::String { xmlExtension }, &getBuiltInLanguage<XmlLanguage> },
        { jam::String { htmlExtension }, &getBuiltInLanguage<HtmlLanguage> }
    };

    const auto& languages { *map::Languages::getInstance() };
    const auto hash { static_cast<int64_t> (LINGModel::getBuildHash()) };
    jam::Strings extensions {};

    for (const auto& [extension, name] : languages)
        extensions.add (extension);

    extensions.sort();

    int family { 0 };

    for (const auto extension : extensions)
    {
        jam::Strings languageExtensions {};
        jam::Properties languageRow { jam::Identifier::toType (Id::language) };

        languageExtensions.add (extension);
        languageRow.setProperty (Id::name, languages.at (extension));
        languageRow.setProperty (Id::family, family);
        languageRow.setProperty (Id::extensions, languageExtensions);
        languageRow.setProperty (Id::hash, hash);
        index.languages.set (family, builtInLanguages.at (extension) (extension));
        model.getProperties().appendChild (languageRow);
        ++family;
    }

    return family;
}

void Processor::addLanguages()
{
    const auto firstFamily { addBuiltInLanguages() };
    auto folders (LINGModel::getLanguageDirectories());
    auto hasDefaultLanguage { false };

    for (const auto& folder : folders)
        if (folder.getFileName().compare (files::defaultLanguage) == 0)
            hasDefaultLanguage = true;

    if (not hasDefaultLanguage)
        folders.add (LINGModel::getConfigDirectory().getChildFile (files::language).getChildFile (files::defaultLanguage));

    folders.sort();

    for (int folderIndex { 0 }; folderIndex < folders.size(); ++folderIndex)
    {
        const auto family { firstFamily + folderIndex };

        if (not model.getProperties().getChildWithProperty (Id::family, family).isValid())
        {
            const auto& folder { folders.at (folderIndex) };
            jam::Properties languageRow { jam::Identifier::toType (Id::language) };

            languageRow.setProperty (Id::name, folder.getFileName());
            languageRow.setProperty (Id::family, family);
            languageRow.setProperty (Id::path, folder.getFullPathName());
            model.getProperties().appendChild (languageRow);
        }
    }
}

void Processor::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (propertyEvents.contains (property))
        propertyEvents.get (property, tree);
}

void Processor::setBuffer (jam::Properties& request)
{
    const auto path { Query::getFile (request).getFullPathName() };
    auto buffers { model.getTree (Id::buffers) };
    auto buffer { buffers.getChildWithProperty (Id::path, path) };
    auto connection { request.getParent() };
    auto bufferPaths (getBufferPaths (connection));

    bufferPaths.addIfNotAlreadyThere (path);
    connection.setProperty (Id::buffers, bufferPaths);

    if (buffer.isValid())
    {
        buffer.setProperty (Id::text, request.getProperty (Id::text));
    }
    else
    {
        buffer = jam::Properties { jam::Identifier::toType (Id::buffer) };
        buffer.setProperty (Id::path, path);
        buffer.setProperty (Id::text, request.getProperty (Id::text));
        buffers.appendChild (buffer);

        if (isOutside (request))
            model.setMessage (path + Id::diagnosticSeparator + jam::String { text::Diagnostics::failFileOutside });
    }

    setBufferChange (request);
}

void Processor::removeBuffer (jam::Properties& request)
{
    const auto path { Query::getFile (request).getFullPathName() };
    auto connection { request.getParent() };
    auto bufferPaths (getBufferPaths (connection));

    bufferPaths.removeString (path);
    connection.setProperty (Id::buffers, bufferPaths);
    removeUnusedBuffer (path);
    setBufferChange (request);
}

jam::Strings Processor::getBufferPaths (const jam::Properties& connection)
{
    const auto value { connection.getProperty (Id::buffers) };

    if (const auto* bufferPaths { std::get_if<jam::Strings> (&value) }; bufferPaths != nullptr)
        return *bufferPaths;

    return {};
}

void Processor::removeUnusedBuffer (std::string_view path)
{
    const auto connections { model.getTree (Id::connections) };
    auto buffers { model.getTree (Id::buffers) };
    const auto buffer { buffers.getChildWithProperty (Id::path, jam::String { path }) };
    const bool isUsed { std::any_of (connections.begin(), connections.end(), [path] (const jam::Properties& connection)
    {
        return getBufferPaths (connection).contains (path);
    }) };

    if (buffer.isValid() and not isUsed)
        buffers.removeChild (buffer);
}

void Processor::sendFileChangeMessage (std::string_view path)
{
    if (const auto entry { model.pathRows.find (path) }; entry != model.pathRows.end())
    {
        const auto& [rowPath, rowIndex] { *entry };

        model.getTree (Id::files).getChild (rowIndex).sendPropertyChangeMessage (Id::path);
    }
}

void Processor::setBufferChange (jam::Properties& request)
{
    sendFileChangeMessage (Query::getFile (request).getFullPathName());

    if (request.getParent().hasProperty (Id::positionEncoding))
        request.getParent().removeChild (request);
    else
        Query::setResult (request, [] (jam::MemoryBlock& message) { jam::JsonWriter::appendNull (message); });
}

void Processor::setFile (const jam::Properties& file)
{
    const auto files { file.getParent() };
    const auto rowIndex { files.indexOf (file) };

    if (index.languages.contains (jam::PropertyConvert::toInt (file.getProperty (Id::family))))
        addJob (file, rowIndex);
}

void Processor::setLanguageHash (const jam::Properties& languageRow)
{
    const auto family { jam::PropertyConvert::toInt (languageRow.getProperty (Id::family)) };
    const auto rows { model.getTree (Id::files) };

    for (int rowIndex { 0 }; rowIndex < rows.getNumChildren(); ++rowIndex)
    {
        const auto row { rows.getChild (rowIndex) };

        if (jam::PropertyConvert::toInt (row.getProperty (Id::family)) == family)
            addJob (row, rowIndex);
    }
}

Processor::ParseJob::ParseJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, const jam::File& swapFileToUse, std::shared_ptr<const Language> languageToUse, int64_t languageHashToUse, int familyToUse, std::optional<jam::String> bufferToUse, bool isDocumentNeededToUse)
    : jam::ThreadPoolJob { jam::String { pathToUse } }
    , owner { ownerToUse }
    , rowIndex { rowIndexToUse }
    , path { pathToUse }
    , swapFile { swapFileToUse }
    , language { std::move (languageToUse) }
    , languageHash { languageHashToUse }
    , family { familyToUse }
    , buffer { std::move (bufferToUse) }
    , isDocumentNeeded { isDocumentNeededToUse }
{
}

void Processor::ParseJob::parseText (std::string_view view)
{
    auto [parsedDocument, parsedSymbols] { language->parse (view, path) };

    document = std::move (parsedDocument);
    symbols = std::move (parsedSymbols);
    result = document == nullptr ? language->isValid (view) : jam::Result::ok();
}

jam::ThreadPoolJob::JobStatus Processor::ParseJob::runJob()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::runParseJob };
#endif

    try
    {
        const jam::File file { path };

        modificationTime = file.getLastModificationTime();

        if (buffer.has_value())
        {
            const auto hash { static_cast<int64_t> (jam::Wyhash::hashBytes (buffer->data(), buffer->size())) };
            const jam::String text { Index::getDecodedText (std::move (*buffer)) };

            parseText (text);

            if (document != nullptr)
            {
                sourceHash = hash;
                Index::addStamp (*document, sourceHash, languageHash, family);
            }
        }
        else if (file.existsAsFile())
        {
            jam::String diskText { file.loadFileAsString() };
            const auto hash { static_cast<int64_t> (jam::Wyhash::hashBytes (diskText.data(), diskText.size())) };
            const jam::String text { Index::getDecodedText (std::move (diskText)) };

            document = Index::readSwapFile (swapFile, text, language, hash, languageHash, family);

            if (document == nullptr)
            {
                parseText (text);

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

                if (not isDocumentNeeded)
                    document.reset();
            }
        }
        else if (swapFile.existsAsFile())
        {
            [[maybe_unused]] const auto isDeleted { swapFile.deleteFile() };
            EXPECT (isDeleted);
        }
    }
    catch (const std::exception& error)
    {
        result = jam::Result::fail (error.what());
    }

    return jam::ThreadPoolJobs<ParseJob>::setFinished (*this, owner);
}

Processor::IndexJob::IndexJob (Processor& ownerToUse, int rowIndexToUse, std::string_view pathToUse, std::string_view directoryToUse, jam::Array<char> argumentsToUse, jam::Array<char> configArgumentsToUse, jam::Array<int> configCountsToUse, int64_t unitHashToUse, const jam::File& outputToUse, const jam::File& symbolSwapFileToUse, int64_t languageHashToUse, std::shared_ptr<const Language> languageToUse, int familyToUse, jam::Array<jam::String> bufferPathsToUse, jam::Array<jam::String> bufferTextsToUse, std::shared_ptr<const Index::UnitOwners> unitOwnersToUse, jam::HashMap<jam::String, std::unique_ptr<Index::DocumentJob>> documentJobsToUse)
    : jam::ThreadPoolJob { jam::String { pathToUse } }
    , owner { ownerToUse }
    , rowIndex { rowIndexToUse }
    , path { pathToUse }
    , directory { directoryToUse }
    , arguments { std::move (argumentsToUse) }
    , configArguments { std::move (configArgumentsToUse) }
    , configCounts { std::move (configCountsToUse) }
    , unitHash { unitHashToUse }
    , output { outputToUse }
    , symbolSwapFile { symbolSwapFileToUse }
    , languageHash { languageHashToUse }
    , language { std::move (languageToUse) }
    , family { familyToUse }
    , bufferPaths { std::move (bufferPathsToUse) }
    , bufferTexts { std::move (bufferTextsToUse) }
    , unitOwners { std::move (unitOwnersToUse) }
    , documentJobs { std::move (documentJobsToUse) }
{
}

jam::ThreadPoolJob::JobStatus Processor::IndexJob::runJob()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::runIndexJob };
#endif

    try
    {
        hash = getUnitStamp (unitHash, output);
        const auto hashedSwapFile { LINGModel::getSwapFile (symbolSwapFile, hash) };

        symbols = Index::readSwapFile (hashedSwapFile, hash, languageHash, family);

        if (symbols == nullptr)
            addSymbols();
    }
    catch (const std::exception& error)
    {
        result = jam::Result::fail (error.what());
    }

    return jam::ThreadPoolJobs<IndexJob>::setFinished (*this, owner);
}

void Processor::IndexJob::addSymbols()
{
    const auto pointers (getArgumentPointers (arguments));
    const auto configPointers (getArgumentPointers (configArguments));
    jam::Array<const char*> bufferPathPointers {};
    jam::Array<const char*> bufferTextPointers {};
    jam::LanguageCallbacks callbacks {};

    for (const auto& bufferPath : bufferPaths)
        bufferPathPointers.add (bufferPath.c_str());

    for (const auto& bufferText : bufferTexts)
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

    result = jam::Result::fail (text::Diagnostics::failUnitIndex);

    if (language->index (pointers.data(), pointers.size(), directory.c_str(), bufferPathPointers.data(), bufferTextPointers.data(), bufferPathPointers.size(), configPointers.data(), configCounts.data(), configCounts.size(), callbacks) == 0)
    {
        hash = getUnitStamp (unitHash, output);

        builder.sortAndDeduplicate();

        if (addDeclarations())
        {
            temporary = std::make_unique<jam::TemporaryFile> (LINGModel::getSwapFile (symbolSwapFile, hash));
            result = builder.writeSwapFile (temporary->getFile(), hash, languageHash, family);
        }
        else
        {
            symbols = builder.buildInMemory (hash, languageHash, family);
            result = jam::Result::ok();
        }
    }
}

bool Processor::IndexJob::addDeclarations()
{
    const jam::File unitDirectory { directory };
    bool hasDocuments { true };

    for (int fileIndex { 0 }; fileIndex < builder.getNumFiles(); ++fileIndex)
    {
        const jam::String filePath { unitDirectory.getChildFile (jam::String { builder.getPath (fileIndex) }).getFullPathName() };

        builder.setPath (fileIndex, filePath);

        if (const auto jobEntry { documentJobs.find (filePath) }; jobEntry != documentJobs.end())
        {
            const auto& [documentPath, documentJob] { *jobEntry };

            setDocument (*documentJob, filePath);

            if (const auto document (std::move (documentJob->document)); document != nullptr)
                documentJob->language->addDeclarations (builder, fileIndex, *document, filePath);
            else
                hasDocuments = false;
        }
    }

    builder.addNamedSymbols();

    for (int fileIndex { 0 }; fileIndex < builder.getNumFiles(); ++fileIndex)
        builder.addUses (fileIndex);

    return hasDocuments;
}

void Processor::IndexJob::setDocument (Index::DocumentJob& documentJob, std::string_view documentPath)
{
    if (const auto position { bufferPaths.indexOf (jam::String { documentPath }) }; position >= 0)
    {
        const jam::String text { Index::getDecodedText (std::move (bufferTexts.at (position))) };
        auto [parsedDocument, parsedSymbols] { documentJob.language->parse (text, documentPath) };

        documentJob.document = std::move (parsedDocument);
    }
    else
    {
        documentJob.runJob();
    }
}

bool Processor::IndexJob::isForeign (const char* recordPath) const
{
    return unitOwners->isForeign (jam::File { directory }.getChildFile (jam::String { recordPath }).getFullPathName().c_str(), rowIndex);
}

void Processor::IndexJob::addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount)
{
    auto& job { *static_cast<IndexJob*> (context) };

    EXPECT (line > 0 and column > 0);

    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };

    job.builder.addSymbol (fileIndex, static_cast<int64_t> (symbol), line, column, nameLength, role, type, hover, typeSymbols, typeCount, SymbolDocument::noDeclaration);
}

int Processor::IndexJob::addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn)
{
    auto& job { *static_cast<IndexJob*> (context) };

    EXPECT (definitionPath == nullptr or (line > 0 and column > 0 and endLine > 0 and endColumn > 0));

    jam::Utilities::ignoreUnused (recordPath);
    return job.builder.addHover (std::string_view { text }, definitionPath != nullptr ? std::string_view { definitionPath } : std::string_view {}, line, column, endLine, endColumn);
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

    if (const auto known { job.outlineKeys.find (static_cast<int64_t> (keyHash)) }; known != job.outlineKeys.end())
    {
        const auto& [knownKey, knownOutlineIndex] { *known };

        job.outlineSlots.add ({ fileIndex, knownOutlineIndex });
    }
    else
    {
        const auto outlineIndex { job.builder.addOutline (fileIndex, line, column, endLine, endColumn, nameLength, qualifierLength, type, job.getOutlineParent (parent, fileIndex)) };

        job.outlineKeys.set (static_cast<int64_t> (keyHash), outlineIndex);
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
    const auto key { static_cast<int64_t> (jam::Wyhash::fold (static_cast<std::uint64_t> (scopeSymbol), static_cast<std::uint64_t> (symbol))) };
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

    job.result = jam::Result::fail (jam::String { text::Diagnostics::failUnitIndex } + Id::diagnosticSeparator + (messageText != nullptr ? std::string_view { messageText } : std::string_view {}));
}

void Processor::addJob (const jam::Properties& row, int rowIndex)
{
    const auto family { jam::PropertyConvert::toInt (row.getProperty (Id::family)) };
    const auto rowPath { jam::PropertyConvert::toString (row.getProperty (Id::path)) };
    const auto swapFile { model.getOrCreateSwapFile (jam::File { rowPath }, files::lingSwap) };
    const auto buffers { model.getTree (Id::buffers) };
    const auto buffer { buffers.getChildWithProperty (Id::path, rowPath) };
    auto text { buffer.isValid() ? std::optional<jam::String> { jam::PropertyConvert::toString (buffer.getProperty (Id::text)) } : std::nullopt };

    parseJobs.setJob (pool.get(), rowIndex, std::make_unique<ParseJob> (*this, rowIndex, rowPath, swapFile, index.languages.at (family), getLanguageHash (family), family, std::move (text), hasPendingRequest (Id::workspaceSymbol)));
    setIndexed (rowIndex);
    setIndexed();
}

void Processor::addIndexJob (jam::Properties row, int rowIndex)
{
    auto arguments (getArguments (row));
    auto [configArguments, configCounts] { getConfig() };
    jam::Array<jam::String> bufferPaths {};
    jam::Array<jam::String> bufferTexts {};

    if (const auto running { indexJobs.find (rowIndex) }; running != indexJobs.end())
    {
        const auto& [runningRow, runningJob] { *running };

        if (pool.get().removeJob (runningJob.get(), true, jam::ThreadPoolJobs<IndexJob>::noWait))
            indexJobs.erase (rowIndex);
    }

    const auto family { jam::PropertyConvert::toInt (row.getProperty (Id::family)) };
    const auto rowPath { jam::PropertyConvert::toString (row.getProperty (Id::path)) };
    const auto rowDirectory { jam::PropertyConvert::toString (row.getProperty (Id::directory)) };
    const auto unitHash { getUnitHash (row, rowIndex, arguments) };
    const jam::File output { jam::PropertyConvert::toString (row.getProperty (Id::output)) };
    const auto buffers { model.getTree (Id::buffers) };

    for (const auto& buffer : buffers)
    {
        bufferPaths.add (jam::PropertyConvert::toString (buffer.getProperty (Id::path)));
        bufferTexts.add (jam::PropertyConvert::toString (buffer.getProperty (Id::text)));
    }

    jam::HashMap<jam::String, std::unique_ptr<Index::DocumentJob>> documentJobs {};

    if (const auto unitFiles { index.unitOwners->files.find (rowIndex) }; unitFiles != index.unitOwners->files.end())
    {
        const auto& [ownerRow, fileRows] { *unitFiles };

        for (const auto fileRow : fileRows)
        {
            const auto filePath { jam::PropertyConvert::toString (row.getParent().getChild (fileRow).getProperty (Id::path)) };

            if (const auto hashEntry { index.sourceHashes.find (index.paths.indexOf (filePath)) }; hashEntry != index.sourceHashes.end())
            {
                const auto& [pathIndex, storedHash] { *hashEntry };

                if (auto documentJob { index.getDocumentJob (pathIndex, storedHash) }; documentJob != nullptr)
                    documentJobs.set (filePath, std::move (documentJob));
            }
        }
    }

    row.removeProperty (Id::message);

    nextIndexJobs.set (rowIndex, std::make_unique<IndexJob> (*this, rowIndex, rowPath, rowDirectory, std::move (arguments), std::move (configArguments), std::move (configCounts), unitHash, output, model.getOrCreateSwapFile (jam::File { rowPath }, files::lingSymbols), getLanguageHash (family), index.languages.at (family), family, std::move (bufferPaths), std::move (bufferTexts), index.unitOwners, std::move (documentJobs)));
    setUnitIndexed (row, rowIndex);
    setIndexed();
}

void Processor::addIndexJobs()
{
    const auto files { model.getTree (Id::files) };

    jam::HashSet<int> prerequisiteRows {};
    bool hasUnrequestedUnits { false };

    for (const auto& file : files)
    {
        const auto prerequisitesValue { file.getProperty (Id::prerequisites) };

        for (const auto prerequisite : Index::getIntSpan (prerequisitesValue))
            prerequisiteRows.insert (prerequisite);

        if (file.hasProperty (Id::arguments) and not jam::PropertyConvert::toBool (file.getProperty (Id::isRequested)))
            hasUnrequestedUnits = true;
    }

    const auto isWaiting { [this, &files] (int rowIndex)
    {
        const auto prerequisitesValue { files.getChild (rowIndex).getProperty (Id::prerequisites) };
        const auto prerequisites { Index::getIntSpan (prerequisitesValue) };

        return std::any_of (prerequisites.begin(), prerequisites.end(), [this, &files] (int prerequisite)
        {
            return hasIndexJob (prerequisite)
                or not jam::PropertyConvert::toBool (files.getChild (prerequisite).getProperty (Id::isIndexed));
        });
    } };
    jam::Array<int> waitingRows {};

    for (const auto& [rowIndex, job] : nextIndexJobs)
        if (not indexJobs.contains (rowIndex) and isWaiting (rowIndex))
            waitingRows.add (rowIndex);

    for (const auto rowIndex : waitingRows)
        addPrerequisiteJobs (files, files.getChild (rowIndex), Index::UnitOwners::noRow);

    const bool hasParsePriority { not hasUnrequestedUnits and not parseJobs.isEmpty() };
    jam::Array<int> rows {};

    for (const auto& [rowIndex, job] : nextIndexJobs)
        if (not indexJobs.contains (rowIndex) and not isWaiting (rowIndex) and (not hasParsePriority or prerequisiteRows.contains (rowIndex)))
            rows.add (rowIndex);

    const auto isBefore { [&files, &prerequisiteRows] (int first, int second)
    {
        const bool isFirstRequested { jam::PropertyConvert::toBool (files.getChild (first).getProperty (Id::isRequested)) };
        const bool isSecondRequested { jam::PropertyConvert::toBool (files.getChild (second).getProperty (Id::isRequested)) };

        if (isFirstRequested != isSecondRequested)
            return isFirstRequested;

        const bool isFirstProducer { prerequisiteRows.contains (first) };
        const bool isSecondProducer { prerequisiteRows.contains (second) };

        if (isFirstProducer != isSecondProducer)
            return isFirstProducer;

        return jam::PropertyConvert::toInt64 (files.getChild (first).getProperty (Id::parsedSize)) > jam::PropertyConvert::toInt64 (files.getChild (second).getProperty (Id::parsedSize));
    } };

    rows.sort (isBefore);

    static constexpr int minimumIndexJobs { 1 };
    static constexpr int maximumIndexJobs { 6 };
    static constexpr int reservedParseThreads { 2 };
    const int concurrencyLimit { jam::Utilities::clip (pool.get().getNumThreads() - reservedParseThreads, minimumIndexJobs, maximumIndexJobs) };
    const int availableSlots { jam::Utilities::findMaximum (0, concurrencyLimit - static_cast<int> (indexJobs.size())) };
    const int dispatchCount { jam::Utilities::findMinimum (availableSlots, rows.size()) };

    for (int position { 0 }; position < dispatchCount; ++position)
    {
        const auto rowIndex { rows.at (position) };
        const auto nextEntry { nextIndexJobs.find (rowIndex) };
        auto& [nextRowIndex, nextJob] { *nextEntry };
        auto job { std::move (nextJob) };
        auto* rawJob { job.get() };

        nextIndexJobs.erase (nextEntry);
        indexJobs.set (rowIndex, std::move (job));
        pool.get().addJob (rawJob, false);
    }

    if (dispatchCount > 0)
    {
        jam::Array<int> startedRows {};

        for (const auto& [rowIndex, job] : indexJobs)
            startedRows.add (rowIndex);

        startedRows.sort (isBefore);

        for (int position { startedRows.size() - 1 }; position >= 0; --position)
        {
            const auto rowIndex { startedRows.at (position) };
            const bool isRequested { jam::PropertyConvert::toBool (files.getChild (rowIndex).getProperty (Id::isRequested)) };

            if (prerequisiteRows.contains (rowIndex) or (isRequested and not hasParsePriority))
                pool.get().moveJobToFront (indexJobs.at (rowIndex).get());
        }

        for (const auto& connection : model.getTree (Id::connections))
            for (const auto& request : connection)
                moveRequestJobsToFront (request);
    }
}

void Processor::addPrerequisiteJobs (const jam::Properties& files, const jam::Properties& unit, int finishedRowIndex)
{
    const auto prerequisitesValue { unit.getProperty (Id::prerequisites) };
    const auto prerequisites { Index::getIntSpan (prerequisitesValue) };

    for (const auto prerequisiteIndex : prerequisites)
    {
        const auto producer { files.getChild (prerequisiteIndex) };

        if (not jam::PropertyConvert::toBool (producer.getProperty (Id::isIndexed)) or producer.hasProperty (Id::message) or isUnitStale (producer, prerequisiteIndex))
            requestUnit (prerequisiteIndex, finishedRowIndex);
    }
}

void Processor::addParseJobs (const jam::Properties& request)
{
    const auto files { model.getTree (Id::files) };

    if (getScope (request) == Id::files)
    {
        jam::Array<std::unique_ptr<FileTimesJob>> jobs {};

        for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); rowIndex += FileTimesJob::maximumRowCount)
        {
            jobs.add (std::make_unique<FileTimesJob> (index, jam::Range<int> { rowIndex, jam::Utilities::findMinimum (rowIndex + FileTimesJob::maximumRowCount, files.getNumChildren()) }));
            pool.get().addJob (jobs.last().get(), false);
        }

        for (int jobIndex { jobs.size() - 1 }; jobIndex >= 0; --jobIndex)
        {
            const auto& job { jobs.at (jobIndex) };

            pool.get().removeJob (job.get(), false, jam::ThreadPoolJobs<FileTimesJob>::waitForJob);
            job->runJob();
        }

        for (const auto& job : jobs)
            for (int rowIndex { job->rows.getStart() }; rowIndex < job->rows.getEnd(); ++rowIndex)
                if (const auto file { files.getChild (rowIndex) }; isFileStale (file, rowIndex, job->modificationTimes.at (rowIndex - job->rows.getStart())))
                    addJob (file, rowIndex);
    }
    else
    {
        const auto addStaleFile { [this, &files] (int rowIndex)
        {
            if (const auto file { files.getChild (rowIndex) }; isFileStale (file, rowIndex, index.getModificationTime (rowIndex)))
                addJob (file, rowIndex);
        } };
        const auto path { Query::getFile (request).getFullPathName() };

        addStaleFile (model.pathRows.at (path));

        if (const auto unitRow { index.unitOwners->getRow (path) }; unitRow != Index::UnitOwners::noRow)
        {
            const auto dependenciesValue { files.getChild (unitRow).getProperty (Id::dependencies) };

            addStaleFile (unitRow);

            for (const auto dependency : Index::getIntSpan (dependenciesValue))
                addStaleFile (dependency);
        }
    }
}

void Processor::addIndexJobs (const jam::Properties& request)
{
    const auto files { model.getTree (Id::files) };

    for (const auto rowIndex : getUnitRows (request))
    {
        auto row { files.getChild (rowIndex) };
        row.setProperty (Id::isRequested, true);

        if (not jam::PropertyConvert::toBool (row.getProperty (Id::isIndexed)) or row.hasProperty (Id::message) or isUnitStale (row, rowIndex))
        {
            addPrerequisiteJobs (files, row, Index::UnitOwners::noRow);
            requestUnit (rowIndex, Index::UnitOwners::noRow);
            triggerAsyncUpdate();
        }
    }
}

void Processor::requestUnit (int unitRow, int finishedRowIndex)
{
    const auto files { model.getTree (Id::files) };

    EXPECT (unitRow >= 0 and unitRow < files.getNumChildren());

    auto row { files.getChild (unitRow) };
    const auto family { jam::PropertyConvert::toInt (row.getProperty (Id::family)) };

    row.setProperty (Id::isRequested, true);

    if (not hasParseJob (row, unitRow, finishedRowIndex)
        and index.hasIndex (family)
        and not hasIndexJob (unitRow))
    {
        addIndexJob (row, unitRow);
    }
}

void Processor::requestAllUnits()
{
    const auto files { model.getTree (Id::files) };

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
        if (files.getChild (unitIndex).hasProperty (Id::arguments))
            requestUnit (unitIndex, Index::UnitOwners::noRow);

    triggerAsyncUpdate();
}

void Processor::handleAsyncUpdate()
{
    setUnitsJobs();

    const auto files { model.getTree (Id::files) };

    for (const auto rowIndex : parseJobs.getFinishedRows())
    {
        if (not parseJobs.hasNextJob (rowIndex))
            addDocument (parseJobs.getJob (rowIndex));

        parseJobs.removeJob (pool.get(), rowIndex);

        if (const auto file { files.getChild (rowIndex) }; file.isValid())
        {
            if (isFileStale (file, rowIndex, index.getModificationTime (rowIndex)))
                addJob (file, rowIndex);
            else
                setIndexed (rowIndex);
        }
    }

    for (const auto rowIndex : jam::ThreadPoolJobs<IndexJob>::getFinishedRows (indexJobs))
    {
        const auto jobEntry { indexJobs.find (rowIndex) };
        const auto& [jobRowIndex, indexJob] { *jobEntry };
        const auto row { files.getChild (rowIndex) };
        const bool isCurrentJob { jam::PropertyConvert::toString (row.getProperty (Id::path)).compare (indexJob->path) == 0 and not indexJob->shouldExit() };

        if (isCurrentJob and not nextIndexJobs.contains (rowIndex))
            addBindings (*indexJob);

        pool.get().removeJob (indexJob.get(), true, jam::ThreadPoolJobs<IndexJob>::waitForJob);
        indexJobs.erase (jobEntry);

        if (not isCurrentJob and jam::PropertyConvert::toBool (row.getProperty (Id::isRequested)))
            requestUnit (rowIndex, Index::UnitOwners::noRow);

        if (row.isValid())
            setUnitIndexed (row, rowIndex);
    }

    addIndexJobs();
    setIndexed();

    if (jam::PropertyConvert::toBool (files.getProperty (Id::isIndexed)))
        index.setDocuments();
}

void Processor::addDocument (ParseJob& job)
{
    const auto files { model.getTree (Id::files) };
    auto row { files.getChild (job.rowIndex) };

    if (jam::PropertyConvert::toString (row.getProperty (Id::path)).compare (job.path) == 0 and jam::File { job.path }.getLastModificationTime() == job.modificationTime
        and job.language == index.languages.at (jam::PropertyConvert::toInt (row.getProperty (Id::family))))
    {
        row.setProperty (Id::modificationTime, job.modificationTime.toMilliseconds());

        if (job.buffer.has_value() or job.sourceHash == 0 or not job.result.wasOk())
            index.addDocument (job.path, std::move (job.document), job.sourceHash);
        else if (job.document != nullptr)
            index.addCachedDocument (job.path, std::move (job.document), job.sourceHash);
        else
            index.addSourceHash (job.path, job.sourceHash);

        if (job.symbols != nullptr) index.addBindings (job.rowIndex, std::move (job.symbols));
        if (not job.result.wasOk()) model.setMessage (job.path + Id::diagnosticSeparator + job.result.getErrorMessage());

        const auto ownerRow { index.unitOwners->getRow (job.path) };

        for (const auto unitIndex : index.unitRows.at (job.rowIndex))
        {
            const auto unit { files.getChild (unitIndex) };
            const bool isNeeded { not job.buffer.has_value() or unitIndex == ownerRow or hasIndexJob (unitIndex) or jam::PropertyConvert::toBool (unit.getProperty (Id::isRequested)) };

            if (isNeeded)
                updateUnitOnEdit (unit, unitIndex, job.rowIndex);
        }
    }
}

bool Processor::isFileStale (const jam::Properties& file, int rowIndex, int64_t modificationTime) const
{
    return not parseJobs.hasJob (rowIndex)
       and index.languages.contains (jam::PropertyConvert::toInt (file.getProperty (Id::family)))
       and modificationTime != jam::PropertyConvert::toInt64 (file.getProperty (Id::modificationTime));
}

bool Processor::isUnitStale (const jam::Properties& unit, int unitIndex) const
{
    EXPECT (unit.isValid());

    const auto unitPathIndex { index.rowPaths.at (unitIndex) };

    return not index.hasSemanticSymbols (unitPathIndex)
        or index.symbolDocuments.at (unitPathIndex)->getHash() != getUnitStamp (getUnitHash (unit, unitIndex, getArguments (unit)), jam::File { jam::PropertyConvert::toString (unit.getProperty (Id::output)) })
        or not index.hasSymbolFiles (unitIndex, unitPathIndex);
}

void Processor::updateUnitOnEdit (const jam::Properties& unit, int unitIndex, int finishedRowIndex)
{
    EXPECT (unit.isValid());

    const auto family { jam::PropertyConvert::toInt (unit.getProperty (Id::family)) };
    const auto unitPathIndex { index.rowPaths.at (unitIndex) };
    const bool isActiveUnit { jam::PropertyConvert::toBool (unit.getProperty (Id::isRequested)) or hasIndexJob (unitIndex) or hasOpenBuffer (unit) or index.hasSemanticSymbols (unitPathIndex) };

    if ((isUnitStale (unit, unitIndex) or hasIndexJob (unitIndex))
        and not hasParseJob (unit, unitIndex, finishedRowIndex)
        and index.hasIndex (family)
        and isActiveUnit)
    {
        addPrerequisiteJobs (unit.getParent(), unit, finishedRowIndex);
        addIndexJob (unit, unitIndex);
    }
}

void Processor::addBindings (IndexJob& job)
{
    const auto files { model.getTree (Id::files) };
    auto row { files.getChild (job.rowIndex) };

    if (job.symbols != nullptr)
        index.addBindings (job.rowIndex, std::move (job.symbols));
    else if (job.result.wasOk())
        job.result = index.addBindings (job.rowIndex, *job.temporary, job.hash, job.languageHash, job.family);

    if (not job.result.wasOk())
    {
        model.setMessage (job.path + Id::diagnosticSeparator + job.result.getErrorMessage());
        row.setProperty (Id::message, job.result.getErrorMessage());
    }
}

void Processor::addUnitsJob()
{
    static constexpr int toolchainRow { 0 };

    const auto toolchain { model.getTree (Id::toolchain) };

    if (toolchain.isValid())
    {
        unitsJobs.setJob (pool.get(), toolchainRow, getUnitsJob (toolchain));
        setIndexed();
    }
}

std::unique_ptr<Processor::UnitsJob> Processor::getUnitsJob (const jam::Properties& toolchain)
{
    const auto manifest { jam::PropertyConvert::toString (model.getProperties().getProperty (Id::manifest)) };
    const auto toolchainArgument { jam::PropertyConvert::toString (model.getProperties().getProperty (Id::toolchainArgument)) };
    jam::Array<char> arguments {};
    jam::Array<int> argumentCounts {};
    jam::HashMap<jam::String, int> families {};
    jam::Array<jam::File> roots {};

    for (const auto& row : toolchain)
    {
        jam::Strings rowArguments (jam::ChildProcess::getArguments (jam::PropertyConvert::toString (row.getProperty (Id::flag))));

        rowArguments.insert (0, jam::PropertyConvert::toString (row.getProperty (Id::command)));
        argumentCounts.add (rowArguments.size());

        for (int argumentIndex { 0 }; argumentIndex < rowArguments.size(); ++argumentIndex)
            addArgument (arguments, rowArguments.getView (argumentIndex));
    }

    for (const auto& language : model.getProperties())
    {
        if (language.hasType (jam::Identifier::toType (Id::language)))
        {
            const auto extensionsValue { language.getProperty (Id::extensions) };

            if (const auto* extensions { std::get_if<jam::Strings> (&extensionsValue) }; extensions != nullptr)
                for (const auto extension : *extensions)
                    families.set (jam::String { extension }, jam::PropertyConvert::toInt (language.getProperty (Id::family)));
        }
    }

    for (const auto& root : model.getTree (Id::roots))
        roots.add (jam::File { jam::PropertyConvert::toString (root.getProperty (Id::path)) });

    jam::Strings buildFiles {};
    jam::Strings initialMessages {};
    const auto buildFilesValue { toolchain.getProperty (Id::buildFiles) };

    if (const auto* toolchainBuildFiles { std::get_if<jam::Strings> (&buildFilesValue) }; toolchainBuildFiles != nullptr)
        for (const auto buildFile : *toolchainBuildFiles)
            buildFiles.addIfNotAlreadyThere (buildFile);

    if (toolchain.hasProperty (Id::message))
        initialMessages.addIfNotAlreadyThere (jam::PropertyConvert::toString (toolchain.getProperty (Id::message)));

    jam::HashMap<int, std::shared_ptr<const Language>> jobLanguages {};
    jobLanguages.reserve (index.languages.size());

    for (const auto& [family, language] : index.languages)
        jobLanguages.emplace (family, language);

    auto [configArguments, configCounts] { getConfig() };

    return std::make_unique<UnitsJob> (*this, std::move (arguments), std::move (argumentCounts), std::move (configArguments), std::move (configCounts), LINGModel::getProjectDirectory (jam::File { manifest }).getFullPathName(),
                                       LINGModel::getCacheDirectory (jam::File { manifest }, toolchainArgument).getFullPathName(),
                                       std::move (jobLanguages), std::move (families), std::move (roots), std::move (buildFiles), std::move (initialMessages));
}

void Processor::setUnitsJobs()
{
    for (const auto rowIndex : unitsJobs.getFinishedRows())
    {
        if (unitsJobs.hasNextJob (rowIndex))
        {
            unitsJobs.removeJob (pool.get(), rowIndex);
        }
        else
        {
            const auto& job { unitsJobs.getJob (rowIndex) };
            jam::Properties files { jam::Identifier::toType (Id::files) };

            for (const auto& fileRow : job.fileRows)
            {
                jam::Properties row { jam::Identifier::toType (Id::file) };

                row.setProperty (Id::path, fileRow.path);
                row.setProperty (Id::family, fileRow.family);

                if (fileRow.arguments.has_value())
                {
                    row.setProperty (Id::directory, fileRow.directory);

                    if (fileRow.output.isNotEmpty())
                        row.setProperty (Id::output, fileRow.output);

                    row.setProperty (Id::arguments, *fileRow.arguments);
                    row.setProperty (Id::dependencies, getIntBlock (fileRow.dependencies));
                    row.setProperty (Id::prerequisites, getIntBlock (fileRow.prerequisites));
                    row.setProperty (Id::parsedSize, fileRow.parsedSize);
                }

                files.appendChild (row);
            }

            files.setProperty (Id::buildFiles, job.buildFiles);

            if (job.messages.size() > 0)
                files.setProperty (Id::message, job.messages.joinIntoString (jam::String::charToString (Chars::newline)));

            unitsJobs.removeJob (pool.get(), rowIndex);
            setFiles (files);
        }
    }
}

void Processor::setFiles (const jam::Properties& files)
{
    if (files.hasProperty (Id::message))
        model.setMessage (jam::PropertyConvert::toString (files.getProperty (Id::message)));

    model.getProperties().removeChild (model.getTree (Id::files));
    model.getProperties().appendChild (files);
}

Processor::UnitsJob::UnitsJob (Processor& ownerToUse, jam::Array<char> argumentsToUse, jam::Array<int> argumentCountsToUse, jam::Array<char> configArgumentsToUse, jam::Array<int> configCountsToUse, std::string_view directoryToUse, std::string_view cacheDirectoryToUse, jam::HashMap<int, std::shared_ptr<const Language>> languagesToUse, jam::HashMap<jam::String, int> familiesToUse, jam::Array<jam::File> rootsToUse, jam::Strings buildFilesToUse, jam::Strings messagesToUse)
    : jam::ThreadPoolJob { jam::String { directoryToUse } }
    , owner { ownerToUse }
    , arguments { std::move (argumentsToUse) }
    , argumentCounts { std::move (argumentCountsToUse) }
    , configArguments { std::move (configArgumentsToUse) }
    , configCounts { std::move (configCountsToUse) }
    , directory { directoryToUse }
    , cacheDirectory { cacheDirectoryToUse }
    , languages { std::move (languagesToUse) }
    , families { std::move (familiesToUse) }
    , roots { std::move (rootsToUse) }
    , buildFiles { std::move (buildFilesToUse) }
    , messages { std::move (messagesToUse) }
{
}

jam::ThreadPoolJob::JobStatus Processor::UnitsJob::runJob()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::getFiles };
#endif

    try
    {
        const auto pointers (getArgumentPointers (arguments));
        const auto configPointers (getArgumentPointers (configArguments));
        jam::LanguageCallbacks callbacks {};

        callbacks.context = this;
        callbacks.addUnit = &UnitsJob::addUnit;
        callbacks.addBuildFile = &UnitsJob::addBuildFile;
        callbacks.addMessage = &UnitsJob::addMessage;

        for (const auto& [family, language] : languages)
            language->addUnits (pointers.data(), argumentCounts.data(), argumentCounts.size(), directory.c_str(), cacheDirectory.c_str(), configPointers.data(), configCounts.data(), configCounts.size(), callbacks);

        for (auto& fileRow : fileRows)
            if (fileRow.arguments.has_value())
                fileRow.parsedSize = getParsedSize (fileRow);
    }
    catch (const std::exception& error)
    {
        messages.addIfNotAlreadyThere (error.what());
    }

    return jam::ThreadPoolJobs<UnitsJob>::setFinished (*this, owner);
}

void Processor::UnitsJob::addUnit (void* context, const char* path, const char* directory, const char* output, const char* const* arguments, int argumentCount, const char* const* dependencies, int dependencyCount, const char* const* prerequisites, int prerequisiteCount)
{
    auto& job { *static_cast<UnitsJob*> (context) };
    const jam::String unitPath { std::string_view { path } };
    const auto rawExtension { jam::File { unitPath }.getFileExtension() };
    const jam::String extension { rawExtension.isEmpty() ? std::string_view {} : std::string_view { rawExtension }.substr (1) };
    const auto family { job.families.contains (extension) ? job.families.at (extension) : FileRow::noFamily };
    const int rowIndex { job.getOrCreatePathIndex (unitPath, family) };
    const int rowFamily { job.fileRows.at (rowIndex).family };
    jam::Strings unitArguments {};

    for (const auto* argument : jam::Span<const char* const> { arguments, static_cast<size_t> (argumentCount) })
        unitArguments.add (std::string_view { argument });

    job.fileRows.at (rowIndex).dependencies = job.getOrCreateDependencyIndices (dependencies, dependencyCount, rowFamily);
    job.fileRows.at (rowIndex).prerequisites = job.getOrCreatePathIndices (prerequisites, prerequisiteCount, rowFamily);
    auto& row { job.fileRows.at (rowIndex) };

    row.directory = std::string_view { directory };
    row.output = std::string_view { output };
    row.arguments = std::move (unitArguments);
}

void Processor::UnitsJob::addBuildFile (void* context, const char* path)
{
    auto& job { *static_cast<UnitsJob*> (context) };

    job.buildFiles.addIfNotAlreadyThere (jam::File { std::string_view { path } }.getFullPathName());
}

void Processor::UnitsJob::addMessage (void* context, const char* text)
{
    auto& job { *static_cast<UnitsJob*> (context) };

    job.messages.addIfNotAlreadyThere (text != nullptr ? std::string_view { text } : std::string_view {});
}

int Processor::UnitsJob::getOrCreatePathIndex (std::string_view path, int family)
{
    const jam::File file { path };
    const auto& fullPath { file.getFullPathName() };

    if (const auto pathIndex { paths.indexOf (fullPath) }; pathIndex >= 0)
        return pathIndex;

    fileRows.add (FileRow { fullPath, family, {}, {}, std::nullopt, {}, {}, file.getSize(), 0 });
    paths.add (fullPath);
    return paths.size() - 1;
}

jam::Array<int> Processor::UnitsJob::getOrCreatePathIndices (const char* const* filePaths, int filePathCount, int family)
{
    jam::Array<int> pathIndices {};

    for (const auto* filePath : jam::Span<const char* const> { filePaths, static_cast<size_t> (filePathCount) })
    {
        EXPECT (filePath != nullptr);
        pathIndices.add (getOrCreatePathIndex (std::string_view { filePath }, family));
    }

    return pathIndices;
}

jam::Array<int> Processor::UnitsJob::getOrCreateDependencyIndices (const char* const* filePaths, int filePathCount, int family)
{
    jam::Array<int> pathIndices {};

    for (const auto* filePath : jam::Span<const char* const> { filePaths, static_cast<size_t> (filePathCount) })
    {
        EXPECT (filePath != nullptr);
        const std::string_view filePathView { filePath };

        if (LINGModel::isWithinRoots (roots, jam::File { filePathView }))
            pathIndices.add (getOrCreatePathIndex (filePathView, family));
    }

    return pathIndices;
}

int64_t Processor::UnitsJob::getParsedSize (const FileRow& unit) const
{
    jam::HashSet<int> precompiledRows {};
    int64_t parsedSize { unit.size };

    for (const auto prerequisite : unit.prerequisites)
        for (const auto dependency : fileRows.at (prerequisite).dependencies)
            precompiledRows.insert (dependency);

    for (const auto dependency : unit.dependencies)
        if (not precompiledRows.contains (dependency))
            parsedSize += fileRows.at (dependency).size;

    return parsedSize;
}

static constexpr std::string_view fileTimesJobName { "FileTimes" };

Processor::FileTimesJob::FileTimesJob (const Index& indexToUse, jam::Range<int> rowsToUse)
    : jam::ThreadPoolJob { jam::String { fileTimesJobName } }
    , index { indexToUse }
    , rows { rowsToUse }
{
}

jam::ThreadPoolJob::JobStatus Processor::FileTimesJob::runJob()
{
    if (modificationTimes.isEmpty())
        for (int rowIndex { rows.getStart() }; rowIndex < rows.getEnd(); ++rowIndex)
            modificationTimes.add (index.getModificationTime (rowIndex));

    return jam::ThreadPoolJob::JobStatus::jobHasFinished;
}