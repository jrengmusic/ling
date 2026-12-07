#include "Manifest.h"
#include "Validator.h"

Manifest::Manifest (LINGModel& newModel)
    : model (newModel)
{
    model.addListener (this);
}

Manifest::~Manifest()
{
    model.removeListener (this);
    manifestJobs.removeAllJobs (pool);
}

void Manifest::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (jam::Identifier { property } == Id::manifest and tree == model.state)
        addJob();
}

static juce::ValueTree getRoot (const juce::File& folder, const juce::File& swapFolder)
{
    juce::ValueTree root { jam::Identifier::toType (Id::root).toJuceIdentifier() };

    root.setProperty (Id::path.toJuceIdentifier(), folder.getFullPathName(), nullptr);
    root.setProperty (Id::swap.toJuceIdentifier(), swapFolder.getFullPathName(), nullptr);

    return root;
}

static juce::ValueTree getProjectRoots (const juce::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    juce::ValueTree roots { jam::Identifier::toType (Id::roots).toJuceIdentifier() };

    roots.appendChild (getRoot (project, project.getChildFile (files::lingCache.toString().toJuceString())), nullptr);

    return roots;
}

static juce::File getFolder (const jam::MarkdownDocument& manifest, std::string_view cell, const juce::File& project)
{
    const auto path { (not cell.empty() and cell.front() == static_cast<char> (Chars::at)) ? manifest.getTableValue (Id::index, Id::symbol, jam::Identifier { cell }) : jam::String { cell } };

    return project.getChildFile (jam::String::replacePlaceholder (path, files::sourceDirectoryVariable, project.getFullPathName().toRawUTF8(), std::string_view {}).toJuceString());
}

static juce::File getUserModules (const jam::MarkdownDocument& manifest, const juce::File& project)
{
    return getFolder (manifest, manifest.getTableValue (Id::index, Id::symbol, Id::userModule), project);
}

static juce::ValueTree getPatternRow (const jam::Identifier& command, std::string_view wildcard)
{
    juce::ValueTree row { jam::Identifier::toType (Id::row).toJuceIdentifier() };

    row.setProperty (Id::command.toJuceIdentifier(), command.toString().toJuceString(), nullptr);
    row.setProperty (Id::flag.toJuceIdentifier(), jam::String { wildcard }.toJuceString(), nullptr);

    return row;
}

static jam::Strings getPatchFiles (const juce::File& userModules)
{
    jam::Strings patchFiles;
    const auto infoFile { userModules.getChildFile (files::userModulesInfo.toString().toJuceString()) };
    const auto info { jam::MarkdownDocument::parse (jam::String { infoFile.loadFileAsString() }, jam::String { infoFile.getFullPathName() }) };

    if (info != nullptr)
    {
        for (const auto* row : info->getTableRows (Id::submodule))
        {
            const auto name { info->getTableValue (*row, Id::module) };

            if (name.compare (jam::Strings::getView (Id::patch.toString())) == 0)
                patchFiles.add (userModules.getChildFile (name.toJuceString()).getChildFile (info->getTableValue (*row, Id::path).toJuceString()).getFullPathName().toRawUTF8());
        }
    }

    return patchFiles;
}

void Manifest::addJob()
{
    manifestJobs.setJob (pool, manifestRow, std::make_unique<ManifestJob> (*this, jam::String { model.state[Id::manifest.toJuceIdentifier()].toString() }, jam::String { model.state[Id::toolchainArgument.toJuceIdentifier()].toString() }));
}

Manifest::ManifestJob::ManifestJob (Manifest& ownerToUse, std::string_view manifestPathToUse, std::string_view toolchainArgumentToUse)
    : juce::ThreadPoolJob (jam::String { manifestPathToUse }.toJuceString()),
      owner (ownerToUse),
      manifestPath (manifestPathToUse),
      toolchainArgument (toolchainArgumentToUse)
{
}

juce::ThreadPoolJob::JobStatus Manifest::ManifestJob::runJob()
{
    const juce::File manifestFile { manifestPath.toJuceString() };

    if (manifestFile.isDirectory())
    {
        timeout = LINGModel::defaultTimeoutMs;
        threads = LINGModel::getDefaultThreads();
        coalesce = LINGModel::defaultCoalesceMs;
        toolchain = juce::ValueTree { jam::Identifier::toType (Id::toolchain).toJuceIdentifier() };
        roots = getProjectRoots (manifestFile);
    }
    else
    {
        const jam::String text { manifestFile.loadFileAsString() };
        const auto manifest { jam::MarkdownDocument::parse (text, jam::String { manifestFile.getFullPathName() }) };
        const auto result { manifest != nullptr ? Validator {}.isValid (*manifest) : jam::MarkdownDocument::isValid (text, jam::String { manifestFile.getFullPathName() }) };

        timeout = result.wasOk() ? getDaemonValue (*manifest, Id::timeout, LINGModel::defaultTimeoutMs) : LINGModel::defaultTimeoutMs;
        threads = result.wasOk() ? getDaemonValue (*manifest, Id::threads, LINGModel::getDefaultThreads()) : LINGModel::getDefaultThreads();
        coalesce = result.wasOk() ? getDaemonValue (*manifest, Id::coalesce, LINGModel::defaultCoalesceMs) : LINGModel::defaultCoalesceMs;
        toolchain = result.wasOk() ? getToolchain (*manifest, toolchainArgument, manifestFile)
                                   : juce::ValueTree { jam::Identifier::toType (Id::toolchain).toJuceIdentifier() };
        roots = result.wasOk() ? getRoots (*manifest, manifestFile) : getProjectRoots (manifestFile);

        if (not result.wasOk())
            toolchain.setProperty (Id::message.toJuceIdentifier(), result.getErrorMessage(), nullptr);
    }

    isFinished.store (true, std::memory_order_release);
    owner.triggerAsyncUpdate();

    return jobHasFinished;
}

void Manifest::handleAsyncUpdate()
{
    for (const auto row : manifestJobs.getFinishedRows())
    {
        if (not manifestJobs.hasNextJob (row))
        {
            const auto& job { manifestJobs.getJob (row) };
            setToolchain (job.toolchain, job.roots, job.timeout, job.threads, job.coalesce);
        }

        manifestJobs.removeJob (pool, row);
    }
}

void Manifest::setToolchain (const juce::ValueTree& toolchain, const juce::ValueTree& roots, int timeout, int threads, int coalesce)
{
    if (toolchain.hasProperty (Id::message.toJuceIdentifier()))
        model.setMessage (jam::String { toolchain[Id::message.toJuceIdentifier()].toString() });

    model.state.setProperty (Id::timeout.toJuceIdentifier(), timeout, nullptr);
    model.state.setProperty (Id::threads.toJuceIdentifier(), threads, nullptr);
    model.state.setProperty (Id::coalesce.toJuceIdentifier(), coalesce, nullptr);

    model.removeChild (model.state.getChildWithName (jam::Identifier::toType (Id::roots).toJuceIdentifier()));
    model.appendChild (roots);
    model.removeChild (model.state.getChildWithName (jam::Identifier::toType (Id::toolchain).toJuceIdentifier()));
    model.appendChild (toolchain);
}

int Manifest::getDaemonValue (const jam::MarkdownDocument& manifest, const jam::Identifier& rowId, int defaultValue)
{
    for (const auto* table : manifest.getTables (Id::daemon))
        if (const auto* row { manifest.getTableRow (*table, rowId) }; row != nullptr)
            return manifest.getTableValue (*row, Id::value).getIntValue();

    return defaultValue;
}

juce::ValueTree Manifest::getRoots (const jam::MarkdownDocument& manifest, const juce::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    const auto userModuleCell { manifest.getTableValue (Id::index, Id::symbol, Id::userModule) };
    auto roots { getProjectRoots (manifestFile) };

    if (userModuleCell.isNotEmpty())
    {
        const auto userModules { getUserModules (manifest, project) };
        const auto version { manifest.getTableValue (Id::cmake, Id::value, Id::juceVersion) };
        const auto patchFiles { getPatchFiles (userModules) };

        roots.appendChild (getRoot (userModules, userModules.getChildFile (files::lingCache.toString().toJuceString())), nullptr);

        if (version.isNotEmpty() and patchFiles.size() > 0)
        {
            const auto patched { LINGModel::getPatchedDirectory (version, patchFiles) };
            const auto juceFolder { getFolder (manifest, manifest.getTableValue (Id::cmake, Id::value, Id::jucePath), project) };

            if (patched.isDirectory())
                roots.appendChild (getRoot (patched, juceFolder.getChildFile (files::lingCache.toString().toJuceString()).getChildFile (patched.getFileName())), nullptr);
        }
    }

    return roots;
}

static juce::File getLaneBuildDirectory (const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& row, const juce::File& project)
{
    if (manifest.getTableValue (row, Id::command).compare (jam::Strings::getView (Id::cmake.toString())) == 0)
    {
        const auto directoryFlag { Validator::getFlagValue (manifest.getTableValue (row, Id::flag), files::flagBuildDirectory) };

        if (directoryFlag.isNotEmpty())
            return project.getChildFile (directoryFlag.toJuceString());
    }

    return {};
}

static juce::Array<juce::var> getLaneBuildFiles (const jam::MarkdownDocument& manifest, const juce::File& project)
{
    juce::Array<juce::var> buildFiles;

    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            if (const auto buildDirectory { getLaneBuildDirectory (manifest, *row, project) }; buildDirectory != juce::File {})
            {
                buildFiles.addIfNotAlreadyThere (buildDirectory.getChildFile (files::compilerManifest.toString().toJuceString()).getFullPathName());
                buildFiles.addIfNotAlreadyThere (buildDirectory.getChildFile (files::dependencyRecord.toString().toJuceString()).getFullPathName());
                buildFiles.addIfNotAlreadyThere (buildDirectory.getChildFile (files::buildLog.toString().toJuceString()).getFullPathName());
            }
        }
    }

    return buildFiles;
}

static bool hasNewerBuild (const juce::File& buildDirectory, bool hasBuiltLane, juce::Time& newestTime)
{
    if (buildDirectory == juce::File {})
        return false;

    const auto compilerManifest { buildDirectory.getChildFile (files::compilerManifest.toString().toJuceString()) };
    const auto buildLog { buildDirectory.getChildFile (files::buildLog.toString().toJuceString()) };

    if (compilerManifest.existsAsFile() and buildLog.existsAsFile())
    {
        if (const auto logTime { buildLog.getLastModificationTime() }; not hasBuiltLane or logTime > newestTime)
        {
            newestTime = logTime;
            return true;
        }
    }

    return false;
}

static jam::String getToolchainArgument (const jam::MarkdownDocument& manifest, const juce::File& project)
{
    jam::Strings lanes;
    jam::String newestLane;
    juce::Time newestTime;
    bool hasBuiltLane { false };

    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            const auto lane { manifest.getTableValue (*row, Id::argument) };

            lanes.addIfNotAlreadyThere (lane, false);

            if (hasNewerBuild (getLaneBuildDirectory (manifest, *row, project), hasBuiltLane, newestTime))
            {
                hasBuiltLane = true;
                newestLane = lane;
            }
        }
    }

    if (hasBuiltLane)
        return newestLane;

    return lanes.indexOf (files::debugLane, false, 0) >= 0 ? files::debugLane.toString() : jam::String {};
}

juce::ValueTree Manifest::getToolchain (const jam::MarkdownDocument& manifest, std::string_view toolchainArgument, const juce::File& manifestFile)
{
    juce::ValueTree toolchain { jam::Identifier::toType (Id::toolchain).toJuceIdentifier() };
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    const jam::String selectedArgument { toolchainArgument.empty() ? getToolchainArgument (manifest, project) : jam::String { toolchainArgument } };
    const auto buildResult { Validator::isValidBuild (manifest, project, toolchainArgument, selectedArgument) };

    toolchain.setProperty (Id::buildFiles.toJuceIdentifier(), getLaneBuildFiles (manifest, project), nullptr);

    if (buildResult.wasOk())
    {
        for (const auto* table : manifest.getTables (Id::toolchain))
        {
            for (const auto* row : manifest.getTableRows (*table))
            {
                if (manifest.getTableValue (*row, Id::argument).compare (selectedArgument) == 0)
                {
                    juce::ValueTree toolchainRow { jam::Identifier::toType (Id::row).toJuceIdentifier() };

                    toolchainRow.setProperty (Id::command.toJuceIdentifier(), manifest.getTableValue (*row, Id::command).toJuceString(), nullptr);
                    toolchainRow.setProperty (Id::flag.toJuceIdentifier(), manifest.getTableValue (*row, Id::flag).toJuceString(), nullptr);
                    toolchain.appendChild (toolchainRow, nullptr);
                }
            }
        }
    }
    else
    {
        toolchain.setProperty (Id::message.toJuceIdentifier(), buildResult.getErrorMessage(), nullptr);
    }

    addPatternRows (toolchain, manifest, manifestFile);

    return toolchain;
}

void Manifest::addPatternRows (juce::ValueTree& toolchain, const jam::MarkdownDocument& manifest, const juce::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    const auto userModules { getUserModules (manifest, project) };

    for (const auto* table : manifest.getTables (Id::sourceGlob))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::sourceGlob, jam::String { getFolder (manifest, manifest.getTableValue (*row, Id::path), project).getChildFile (jam::String::toFileExtension (manifest.getTableValue (*row, Id::extension)).toJuceString()).getFullPathName() }), nullptr);

    for (const auto* table : manifest.getTables (Id::layoutGlob))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::layoutGlob, jam::String { getFolder (manifest, manifest.getTableValue (*row, Id::value).replace (files::userModulePathVariable, userModules.getFullPathName().toRawUTF8()), project).getFullPathName() }), nullptr);

    for (const auto* table : manifest.getTables (Id::binary))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::binary, jam::Strings::getView (getFolder (manifest, manifest.getTableValue (*row, Id::value), project).getFullPathName())), nullptr);
}
