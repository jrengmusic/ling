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

jam::ThreadPoolJob::JobStatus Manifest::ManifestJob::runJob()
{
    const jam::File manifestFile { manifestPath };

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
            const auto project { LINGModel::getProjectDirectory (manifestFile) };
            selectedArgument = toolchainArgument.isEmpty() ? getToolchainArgument (*manifest, project) : toolchainArgument;
            buildFiles = getLaneBuildFiles (*manifest, project);
            buildResult = Validator::isValidBuild (*manifest, project, toolchainArgument, selectedArgument);
        }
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
                const jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };
                setToolchain (toolchain, getProjectRoots (manifestFile), job.timeout, job.coalesce);
            }
            else if (job.validationResult.wasOk())
            {
                setToolchain (getToolchain (*job.manifest, job.selectedArgument, job.buildFiles, job.buildResult, manifestFile),
                              getRoots (*job.manifest, manifestFile),
                              job.timeout,
                              job.coalesce);
            }
            else
            {
                jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };
                toolchain.setProperty (Id::message, job.validationResult.getErrorMessage());
                setToolchain (toolchain, getProjectRoots (manifestFile), job.timeout, job.coalesce);
            }
        }

        manifestJobs.removeJob (pool, row);
    }
}

void Manifest::setToolchain (const jam::Properties& toolchain, const jam::Properties& roots, int timeout, int coalesce)
{
    if (toolchain.hasProperty (Id::message))
        model.setMessage (jam::PropertyConvert::toString (toolchain.getProperty (Id::message)));

    model.getProperties().setProperty (Id::timeout, timeout);
    model.getProperties().setProperty (Id::coalesce, coalesce);

    model.getProperties().removeChild (model.getProperties().getChildWithName (jam::Identifier::toType (Id::roots)));
    model.getProperties().appendChild (roots);
    model.getProperties().removeChild (model.getProperties().getChildWithName (jam::Identifier::toType (Id::toolchain)));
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

    for (const auto* table : manifest.getTables (Id::layoutGlob))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::layoutGlob, getFolder (manifest, manifest.getTableValue (*row, Id::value), project).getFullPathName()));

    for (const auto* table : manifest.getTables (Id::binary))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::binary, getFolder (manifest, manifest.getTableValue (*row, Id::value), project).getFullPathName()));
}