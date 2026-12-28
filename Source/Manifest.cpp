#include "Manifest.h"
#include "Validator.h"

Manifest::Manifest (LINGModel& newModel)
    : model { newModel }
{
    model.getProperties().addListener (this);
}

Manifest::~Manifest()
{
    model.getProperties().removeListener (this);
    manifestJobs.removeAllJobs (pool);
}

void Manifest::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (property == Id::manifest and tree == model.getProperties())
        addJob();
}

static jam::Properties getRoot (const jam::File& folder, const jam::File& swapFolder)
{
    jam::Properties root { jam::Identifier::toType (Id::root) };

    root.setProperty (Id::path, folder.getFullPathName());
    root.setProperty (Id::swap, swapFolder.getFullPathName());

    return root;
}

static jam::Properties getProjectRoots (const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    jam::Properties roots { jam::Identifier::toType (Id::roots) };

    roots.appendChild (getRoot (project, project.getChildFile (files::lingCache)));

    return roots;
}

static jam::File getFolder (const jam::MarkdownDocument& manifest, std::string_view cell, const jam::File& project)
{
    const auto path { (not cell.empty() and cell.front() == static_cast<char> (Chars::at)) ? manifest.getTableValue (Id::index, Id::symbol, jam::Identifier { cell }) : jam::String { cell } };

    return project.getChildFile (jam::String::replacePlaceholder (path, files::sourceDirectoryVariable, project.getFullPathName(), std::string_view {}));
}

static jam::Properties getPatternRow (const jam::Identifier& command, std::string_view wildcard)
{
    jam::Properties row { jam::Identifier::toType (Id::row) };

    row.setProperty (Id::command, command.toString());
    row.setProperty (Id::flag, jam::String { wildcard });

    return row;
}

static jam::File getLaneBuildDirectory (const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& row, const jam::File& project)
{
    if (manifest.getTableValue (row, Id::command).compare (Id::cmake) == 0)
    {
        const auto directoryFlag { Validator::getFlagValue (manifest.getTableValue (row, Id::flag), files::flagBuildDirectory) };

        if (directoryFlag.isNotEmpty())
            return project.getChildFile (directoryFlag);
    }

    return {};
}

static jam::Strings getLaneBuildFiles (const jam::MarkdownDocument& manifest, const jam::File& project)
{
    jam::Strings buildFiles;

    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            if (const auto buildDirectory { getLaneBuildDirectory (manifest, *row, project) }; buildDirectory != jam::File {})
            {
                buildFiles.addIfNotAlreadyThere (buildDirectory.getChildFile (files::compilerManifest).getFullPathName());
                buildFiles.addIfNotAlreadyThere (buildDirectory.getChildFile (files::dependencyRecord).getFullPathName());
                buildFiles.addIfNotAlreadyThere (buildDirectory.getChildFile (files::buildLog).getFullPathName());
            }
        }
    }

    return buildFiles;
}

static std::optional<jam::Time> getBuildTime (const jam::File& buildDirectory)
{
    if (buildDirectory != jam::File {})
    {
        const auto compilerManifest { buildDirectory.getChildFile (files::compilerManifest) };
        const auto buildLog { buildDirectory.getChildFile (files::buildLog) };

        if (compilerManifest.existsAsFile() and buildLog.existsAsFile())
            return buildLog.getLastModificationTime();
    }

    return std::nullopt;
}

static jam::String getToolchainArgument (const jam::MarkdownDocument& manifest, const jam::File& project)
{
    jam::Strings lanes;
    jam::String newestLane;
    std::optional<jam::Time> newestTime;

    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            const auto lane { manifest.getTableValue (*row, Id::argument) };

            lanes.addIfNotAlreadyThere (lane);

            if (const auto logTime { getBuildTime (getLaneBuildDirectory (manifest, *row, project)) }; logTime.has_value() and (not newestTime.has_value() or *logTime > *newestTime))
            {
                newestTime = logTime;
                newestLane = lane;
            }
        }
    }

    if (newestTime.has_value())
        return newestLane;

    return lanes.indexOf (files::debugLane) >= 0 ? files::debugLane.toString() : jam::String {};
}

void Manifest::addJob()
{
    manifestJobs.setJob (pool, manifestRow, std::make_unique<ManifestJob> (*this, jam::PropertyConvert::toString (model.getProperties().getProperty (Id::manifest)), jam::PropertyConvert::toString (model.getProperties().getProperty (Id::toolchainArgument))));
}

Manifest::ManifestJob::ManifestJob (Manifest& ownerToUse, std::string_view manifestPathToUse, std::string_view toolchainArgumentToUse)
    : jam::ThreadPoolJob { jam::String { manifestPathToUse } }
    , owner { ownerToUse }
    , manifestPath { manifestPathToUse }
    , toolchainArgument { toolchainArgumentToUse }
{
}

static void addConfigRow (jam::Properties& config, const jam::Strings& rowArguments)
{
    auto isPresent { false };

    for (int rowIndex { 0 }; rowIndex < config.getNumChildren() and not isPresent; ++rowIndex)
    {
        const auto existingValue { config.getChild (rowIndex).getProperty (Id::arguments) };

        if (const auto* existing { std::get_if<jam::Strings> (&existingValue) }; existing != nullptr and existing->size() == rowArguments.size())
        {
            auto isEqual { true };

            for (int index { 0 }; index < rowArguments.size() and isEqual; ++index)
                isEqual = existing->at (index).compare (rowArguments.at (index)) == 0;

            isPresent = isEqual;
        }
    }

    if (not isPresent)
    {
        jam::Properties row { jam::Identifier::toType (Id::row) };

        row.setProperty (Id::arguments, rowArguments);
        config.appendChild (row);
    }
}

static void addDocumentConfig (const jam::MarkdownDocument& document, const jam::File& baseFolder, jam::Properties& config)
{
    const auto addRows { [&document, &config] (const jam::Identifier& tableId, auto&& buildRow)
    {
        for (const auto* table : document.getTables (tableId))
            for (const auto* row : document.getTableRows (*table))
                addConfigRow (config, buildRow (*row));
    } };

    addRows (Id::moduleDeclarations, [&document] (const auto& row) -> jam::Strings
    {
        return { Id::moduleDeclarations.toString(),
                 document.getTableValue (row, Id::begin),
                 document.getTableValue (row, Id::end),
                 document.getTableValue (row, Id::available),
                 document.getTableValue (row, Id::define) };
    });
    addRows (Id::modulePaths, [&document, &baseFolder] (const auto& row) -> jam::Strings
    {
        return { Id::modulePaths.toString(),
                 document.getTableValue (row, Id::prefix),
                 getFolder (document, document.getTableValue (row, Id::path), baseFolder).getFullPathName() };
    });
    addRows (Id::platformMacros, [&document] (const auto& row) -> jam::Strings
    {
        return { Id::platformMacros.toString(),
                 document.getTableValue (row, Id::name),
                 document.getTableValue (row, Id::platform) };
    });
    addRows (Id::ignoredMacros, [&document] (const auto& row) -> jam::Strings
    {
        return { Id::ignoredMacros.toString(),
                 document.getTableValue (row, Id::value) };
    });
    addRows (Id::ignoredUnits, [&document] (const auto& row) -> jam::Strings
    {
        return { Id::ignoredUnits.toString(),
                 document.getTableValue (row, Id::value) };
    });
}

static void addModulesManifestConfig (const jam::File& rootFolder, jam::Properties& config)
{
    const auto modulesFile { rootFolder.getChildFile (files::modulesManifest) };

    if (modulesFile.existsAsFile())
    {
        const jam::String text { modulesFile.loadFileAsString() };

        if (const auto modulesDoc { jam::MarkdownDocument::parse (text, modulesFile.getFullPathName()) }; modulesDoc != nullptr)
        {
            const auto macroPrefix { modulesDoc->getTableValue (Id::identity, Id::value, Id::macroPrefix) };

            if (not macroPrefix.isEmpty())
            {
                jam::String begin {};
                jam::String end {};
                const auto regionTables (modulesDoc->getTables (Id::region));

                if (not regionTables.isEmpty())
                {
                    const auto regionRows (modulesDoc->getTableRows (*regionTables.at (0)));

                    if (not regionRows.isEmpty())
                    {
                        begin = modulesDoc->getTableValue (*regionRows.at (0), Id::begin);
                        end = modulesDoc->getTableValue (*regionRows.at (0), Id::end);
                    }
                }

                if (begin.isEmpty())
                    begin = jam::String { files::moduleDeclarationBeginPrefix } + macroPrefix + files::moduleDeclarationSuffix;

                if (end.isEmpty())
                    end = jam::String { files::moduleDeclarationEndPrefix } + macroPrefix + files::moduleDeclarationSuffix;

                addConfigRow (config, { Id::moduleDeclarations.toString(),
                                        begin,
                                        end,
                                        macroPrefix + files::moduleAvailableSuffix,
                                        jam::String {} });
            }
        }
    }
}

jam::ThreadPoolJob::JobStatus Manifest::ManifestJob::runJob()
{
    const jam::File manifestFile { manifestPath };
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    const auto userConfigFile { LINGModel::getConfigDirectory().getChildFile (files::cLangConfig) };
    decltype (manifest) userConfig {};

    buildFiles.addIfNotAlreadyThere (userConfigFile.getFullPathName());

    if (manifestFile.isDirectory())
    {
        isDirectoryManifest = true;
    }
    else
    {
        const jam::String text { manifestFile.loadFileAsString() };
        manifest = jam::MarkdownDocument::parse (text, manifestFile.getFullPathName());
        validationResult = manifest != nullptr ? Validator {}.isValid (*manifest) : jam::MarkdownDocument::isValid (text, manifestFile.getFullPathName());

        if (validationResult.wasOk())
        {
            timeout = getDaemonValue (*manifest, Id::timeout, LINGModel::defaultTimeoutMs);
            coalesce = getDaemonValue (*manifest, Id::coalesce, LINGModel::defaultCoalesceMs);
            selectedArgument = toolchainArgument.isEmpty() ? getToolchainArgument (*manifest, project) : toolchainArgument;

            for (const auto& laneBuildFile : getLaneBuildFiles (*manifest, project))
                buildFiles.addIfNotAlreadyThere (laneBuildFile);

            buildResult = Validator::isValidBuild (*manifest, project, toolchainArgument, selectedArgument);
        }
    }

    if (userConfigFile.existsAsFile())
    {
        const jam::String userConfigText { userConfigFile.loadFileAsString() };
        userConfig = jam::MarkdownDocument::parse (userConfigText, userConfigFile.getFullPathName());
        const auto userValidation { userConfig != nullptr ? Validator {}.isValid (*userConfig) : jam::MarkdownDocument::isValid (userConfigText, userConfigFile.getFullPathName()) };

        if (validationResult.wasOk() and userValidation.failed())
            validationResult = userValidation;
    }

    jam::Array<jam::File> rootFolders {};
    rootFolders.add (project);

    if (manifest != nullptr and validationResult.wasOk())
    {
        for (const auto* table : manifest->getTables (Id::root))
        {
            for (const auto* row : manifest->getTableRows (*table))
                rootFolders.add (getFolder (*manifest, manifest->getTableValue (*row, Id::value), project));
        }
    }

    for (const auto& rootFolder : rootFolders)
        buildFiles.addIfNotAlreadyThere (rootFolder.getChildFile (files::modulesManifest).getFullPathName());

    if (validationResult.wasOk())
    {
        if (userConfig != nullptr)
            addDocumentConfig (*userConfig, jam::File::getSpecialLocation (jam::File::SpecialLocationType::userHomeDirectory), config);

        for (const auto& rootFolder : rootFolders)
            addModulesManifestConfig (rootFolder, config);

        if (manifest != nullptr)
            addDocumentConfig (*manifest, project, config);
    }

    return jam::ThreadPoolJobs<ManifestJob>::setFinished (*this, owner);
}

void Manifest::handleAsyncUpdate()
{
    for (const auto row : manifestJobs.getFinishedRows())
    {
        if (not manifestJobs.hasNextJob (row))
        {
            const auto& job { manifestJobs.getJob (row) };
            const jam::File manifestFile { job.manifestPath };

            if (job.isDirectoryManifest)
            {
                jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };
                toolchain.setProperty (Id::buildFiles, job.buildFiles);

                if (job.validationResult.failed())
                    toolchain.setProperty (Id::message, job.validationResult.getErrorMessage());

                setToolchain (toolchain, getProjectRoots (manifestFile), job.config, job.timeout, job.coalesce);
            }
            else if (job.validationResult.wasOk())
            {
                setToolchain (getToolchain (*job.manifest, job.selectedArgument, job.buildFiles, job.buildResult, manifestFile),
                              getRoots (*job.manifest, manifestFile),
                              job.config,
                              job.timeout,
                              job.coalesce);
            }
            else
            {
                jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };
                toolchain.setProperty (Id::buildFiles, job.buildFiles);
                toolchain.setProperty (Id::message, job.validationResult.getErrorMessage());
                setToolchain (toolchain, getProjectRoots (manifestFile), job.config, job.timeout, job.coalesce);
            }
        }

        manifestJobs.removeJob (pool, row);
    }
}

void Manifest::setToolchain (const jam::Properties& toolchain, const jam::Properties& roots, const jam::Properties& config, int timeout, int coalesce)
{
    if (toolchain.hasProperty (Id::message))
        model.setMessage (jam::PropertyConvert::toString (toolchain.getProperty (Id::message)));

    model.getProperties().setProperty (Id::timeout, timeout);
    model.getProperties().setProperty (Id::coalesce, coalesce);

    model.getProperties().removeChild (model.getTree (Id::roots));
    model.getProperties().appendChild (roots);
    model.getProperties().removeChild (model.getTree (Id::config));
    model.getProperties().appendChild (config);
    model.getProperties().removeChild (model.getTree (Id::toolchain));
    model.getProperties().appendChild (toolchain);
}

int Manifest::getDaemonValue (const jam::MarkdownDocument& manifest, const jam::Identifier& rowId, int defaultValue)
{
    for (const auto* table : manifest.getTables (Id::daemon))
        if (const auto* row { manifest.getTableRow (*table, rowId) }; row != nullptr)
            return manifest.getTableValue (*row, Id::value).getIntValue();

    return defaultValue;
}

jam::Properties Manifest::getRoots (const jam::MarkdownDocument& manifest, const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    auto roots { getProjectRoots (manifestFile) };

    for (const auto* table : manifest.getTables (Id::root))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            const auto rootFolder { getFolder (manifest, manifest.getTableValue (*row, Id::value), project) };

            if (not roots.getChildWithProperty (Id::path, rootFolder.getFullPathName()).isValid())
                roots.appendChild (getRoot (rootFolder, rootFolder.getChildFile (files::lingCache)));
        }
    }

    return roots;
}

jam::Properties Manifest::getToolchain (const jam::MarkdownDocument& manifest, std::string_view selectedArgument, const jam::Strings& buildFiles, const jam::Result& buildResult, const jam::File& manifestFile)
{
    jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };

    toolchain.setProperty (Id::buildFiles, buildFiles);

    if (buildResult.wasOk())
    {
        for (const auto* table : manifest.getTables (Id::toolchain))
        {
            for (const auto* row : manifest.getTableRows (*table))
            {
                if (manifest.getTableValue (*row, Id::argument).compare (selectedArgument) == 0)
                {
                    jam::Properties toolchainRow { jam::Identifier::toType (Id::row) };

                    toolchainRow.setProperty (Id::command, manifest.getTableValue (*row, Id::command));
                    toolchainRow.setProperty (Id::flag, manifest.getTableValue (*row, Id::flag));
                    toolchain.appendChild (toolchainRow);
                }
            }
        }
    }
    else
    {
        toolchain.setProperty (Id::message, buildResult.getErrorMessage());
    }

    addPatternRows (toolchain, manifest, manifestFile);

    return toolchain;
}

void Manifest::addPatternRows (jam::Properties& toolchain, const jam::MarkdownDocument& manifest, const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };

    for (const auto* table : manifest.getTables (Id::sourceGlob))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::sourceGlob, getFolder (manifest, manifest.getTableValue (*row, Id::path), project).getChildFile (jam::String::toFileExtension (manifest.getTableValue (*row, Id::extension))).getFullPathName()));

    for (const auto& pattern : { Id::layoutGlob, Id::binary })
        for (const auto* table : manifest.getTables (pattern))
            for (const auto* row : manifest.getTableRows (*table))
                toolchain.appendChild (getPatternRow (pattern, getFolder (manifest, manifest.getTableValue (*row, Id::value), project).getFullPathName()));
}