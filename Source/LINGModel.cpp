#include "LINGModel.h"

LINGModel::LINGModel()
    : jam::Model (jam::Identifier::toType (Id::ling))
{
    static constexpr int maximumMessageLength { 4096 };

    getOrCreateChildWithName (jam::Identifier::toType (Id::files));
    getOrCreateChildWithName (jam::Identifier::toType (Id::roots));
    getOrCreateChildWithName (jam::Identifier::toType (Id::connections));
    getOrCreateChildWithName (jam::Identifier::toType (Id::buffers));
    auto overlayRow { getOrCreateChildWithName (jam::Identifier::toType (Id::overlay)) };
    createAndAddParameter<jam::ParameterText> (overlayRow, Id::message, jam::String {}, maximumMessageLength);
    createAndAddParameter<jam::Parameter<int>> (overlayRow, Id::jobCount, 0);
    createAndAddParameter<jam::Parameter<int>> (overlayRow, Id::pendingJobCount, 0);
    state.setProperty (Id::timeout.toJuceIdentifier(), defaultTimeoutMs, nullptr);
    state.setProperty (Id::coalesce.toJuceIdentifier(), defaultCoalesceMs, nullptr);

    watcher.coalesceEvents (defaultCoalesceMs);
    watcher.addListener (this);
}

void LINGModel::setMessage (std::string_view text)
{
    auto* param { getParameter<jam::ParameterText> (jam::Identifier::toType (Id::overlay), Id::message) };

    param->setValue (text);
}

int LINGModel::getDefaultThreads()
{
    static constexpr int minimumThreads { 2 };
    static constexpr int reservedCpus { 2 };

    return std::max (minimumThreads, juce::SystemStats::getNumCpus() - reservedCpus);
}

jam::String LINGModel::getProjectName (const juce::File& manifest, std::string_view toolchainArgument)
{
    jam::String key { manifest.getFullPathName() };
    jam::String name;

    jam::Codec::Utf8::appendEncoded (key, Chars::newline);
    key.append (toolchainArgument);
    jam::Codec::Hex::appendEncoded (name, jam::Wyhash::hashBytes (key.data(), key.size()));
    return name;
}

jam::String LINGModel::getDaemonName()
{
    static const auto buildHash { []
    {
        const juce::MemoryMappedFile executable { juce::File::getSpecialLocation (juce::File::currentExecutableFile), juce::MemoryMappedFile::readOnly };

        jassert (executable.getData() != nullptr);
        return jam::Wyhash::hashBytes (executable.getData(), executable.getSize());
    }() };

    jam::String name;

    jam::Codec::Hex::appendEncoded (name, buildHash);
    return name;
}

juce::File LINGModel::getCacheDirectory()
{
#if JUCE_WINDOWS
    return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile (files::lingLocalCache.toString().toJuceString());
#else
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (files::lingCache.toString().toJuceString());
#endif
}

juce::File LINGModel::getConfigDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (files::lingConfig.toString().toJuceString());
}

juce::Array<juce::File> LINGModel::getLanguageDirectories()
{
    auto folders (getConfigDirectory().getChildFile (files::language.toString().toJuceString()).findChildFiles (juce::File::findDirectories, false));

    folders.removeIf ([] (const juce::File& folder) { return not folder.getChildFile (files::languageConstruction.toString().toJuceString()).existsAsFile(); });
    folders.sort();
    return folders;
}

juce::Array<juce::File> LINGModel::getOrCreateLanguageDirectories()
{
    if (getLanguageDirectories().isEmpty())
    {
        const auto folder { getConfigDirectory().getChildFile (files::language.toString().toJuceString()).getChildFile (files::defaultLanguage.toString().toJuceString()) };
        [[maybe_unused]] const auto isCreated { folder.createDirectory() };
        jassert (isCreated.wasOk());

        for (const auto& fileName : { files::languageSpell, files::languageTemplate, files::languageConstruction })
        {
            const BinaryData::Raw resource { fileName };
            [[maybe_unused]] const auto isWritten { folder.getChildFile (fileName.toString().toJuceString()).replaceWithData (resource.data, static_cast<size_t> (resource.size)) };
            jassert (isWritten);
        }
    }

    return getLanguageDirectories();
}

juce::File LINGModel::getLanguageLibrary (const juce::File& languageFolder)
{
#if JUCE_WINDOWS
    return languageFolder.getChildFile (files::languageLibraryWindows.toString().toJuceString());
#else
    return languageFolder.getChildFile (files::languageLibrary.toString().toJuceString());
#endif
}

juce::File LINGModel::getCacheDirectory (const juce::File& manifest, std::string_view toolchainArgument)
{
    return getCacheDirectory().getChildFile (getProjectName (manifest, toolchainArgument).toJuceString());
}

juce::File LINGModel::getProjectDirectory (const juce::File& manifest)
{
    return manifest.isDirectory() ? manifest : manifest.getParentDirectory();
}

juce::File LINGModel::getManifestFile (const juce::File& folder, std::string_view fileName)
{
    const auto targetName { jam::String { fileName }.toJuceString() };
    auto parent { folder };
    auto candidate { parent.getChildFile (targetName) };

    while (not candidate.existsAsFile() and not parent.isRoot())
    {
        parent = parent.getParentDirectory();
        candidate = parent.getChildFile (targetName);
    }

    return candidate.existsAsFile() ? candidate.getLinkedTarget() : juce::File {};
}

juce::File LINGModel::getPatchedDirectory (std::string_view version, const jam::Strings& patchFiles)
{
    jam::String concatenation { version };

    for (const auto patchFile : patchFiles)
    {
        const jam::String text { juce::File { patchFile.toJuceString() }.loadFileAsString() };

        for (std::size_t index { 0 }; index < text.size(); ++index)
        {
            const auto isLineEnd { index + 1 == text.size() or text.at (index + 1) == static_cast<char> (Chars::newline) };

            if (not (text.at (index) == static_cast<char> (Chars::carriageReturn) and isLineEnd))
                concatenation.pushBack (text.at (index));
        }
    }

    const jam::String hash { juce::SHA256 (concatenation.data(), concatenation.size()).toHexString() };

#if JUCE_WINDOWS
    return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile (files::castJuceLocalCache.toString().toJuceString()).getChildFile (hash.toJuceString());
#else
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (files::castJuceCache.toString().toJuceString()).getChildFile (hash.toJuceString());
#endif
}

juce::File LINGModel::getSwapFile (const juce::File& file, std::string_view extension) const
{
    juce::ValueTree row;
    int size { 0 };

    for (const auto& root : state.getChildWithName (jam::Identifier::toType (Id::roots).toJuceIdentifier()))
    {
        const jam::String path { root[Id::path.toJuceIdentifier()].toString() };

        if (path.length() > size and file.isAChildOf (juce::File { path.toJuceString() }))
        {
            row = root;
            size = path.length();
        }
    }

    const jam::String toolchainArgument { state[Id::toolchainArgument.toJuceIdentifier()].toString() };
    const juce::File manifest { state[Id::manifest.toJuceIdentifier()].toString() };

    if (row.isValid())
    {
        const auto relativeName { jam::String::toFileName (jam::String { file.getRelativePathFrom (juce::File { row[Id::path.toJuceIdentifier()].toString() }) }, extension) };
        const juce::File swapDirectory { row[Id::swap.toJuceIdentifier()].toString() };

        if (extension.compare (files::lingSwap) == 0)
            return swapDirectory.getChildFile (relativeName.toJuceString());

        return swapDirectory.getChildFile (getProjectName (manifest, toolchainArgument).toJuceString()).getChildFile (relativeName.toJuceString());
    }

    const jam::String bytes { file.getFullPathName() };
    jam::String name;

    jam::Codec::Hex::appendEncoded (name, jam::Wyhash::hashBytes (bytes.data(), bytes.size()));
    return getCacheDirectory (manifest, toolchainArgument).getChildFile (jam::String::toFileName (name, extension).toJuceString());
}

juce::File LINGModel::getOrCreateSwapFile (const juce::File& file, std::string_view extension) const
{
    const auto swapFile { getSwapFile (file, extension) };
    [[maybe_unused]] const auto isCreated { swapFile.getParentDirectory().createDirectory() };

    jassert (isCreated.wasOk());
    return swapFile;
}

bool LINGModel::isWithinRoots (const jam::Array<juce::File>& roots, const juce::File& file)
{
    return roots.isEmpty() or std::any_of (roots.begin(), roots.end(), [&file] (const juce::File& root)
    {
        return file == root or file.isAChildOf (root);
    });
}

void LINGModel::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    jam::Model::valueTreePropertyChanged (tree, property);

    const jam::Identifier propertyId { property };
    if (tree == state and propertyId == Id::manifest)
        watcher.addFolder (getProjectDirectory (juce::File { state[Id::manifest.toJuceIdentifier()].toString() }));
    else if (tree == state and propertyId == Id::coalesce)
        watcher.coalesceEvents (static_cast<int> (state[Id::coalesce.toJuceIdentifier()]));
}

void LINGModel::valueTreeChildAdded (juce::ValueTree& parentTree, juce::ValueTree& childWhichHasBeenAdded)
{
    jam::Model::valueTreeChildAdded (parentTree, childWhichHasBeenAdded);

    if (childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::files).toJuceIdentifier()))
    {
        for (const auto& row : childWhichHasBeenAdded)
        {
            const auto folder { juce::File { row[Id::path.toJuceIdentifier()].toString() }.getParentDirectory() };

            if (folder.isDirectory())
                watcher.addFolder (folder);
        }

        if (const auto* paths { childWhichHasBeenAdded[Id::buildFiles.toJuceIdentifier()].getArray() }; paths != nullptr)
        {
            for (const auto& path : *paths)
            {
                auto folder { juce::File { path.toString() }.getParentDirectory() };

                while (not folder.isDirectory() and folder != folder.getParentDirectory())
                    folder = folder.getParentDirectory();

                if (folder.isDirectory())
                    watcher.addFolder (folder);
            }
        }
    }
    else if (childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::language).toJuceIdentifier()) and childWhichHasBeenAdded.hasProperty (Id::path.toJuceIdentifier()))
    {
        watcher.addFolder (juce::File { childWhichHasBeenAdded[Id::path.toJuceIdentifier()].toString() });
    }
}

void LINGModel::fileChanged (const juce::File& file, jam::File::Watcher::Event)
{
    const auto path { file.getFullPathName() };
    const auto files { state.getChildWithName (jam::Identifier::toType (Id::files).toJuceIdentifier()) };
    const auto languageFolder { file.getParentDirectory().getParentDirectory() };
    const auto folder { getLanguageLibrary (languageFolder) == file ? languageFolder : file.getParentDirectory() };
    auto languageRow { state.getChildWithProperty (Id::path.toJuceIdentifier(), folder.getFullPathName()) };
    const auto isPath { [&path] (const juce::var& entry) { return entry.toString().compare (path) == 0; } };
    const auto hasPath { [&files, &isPath] (const jam::Identifier& property)
    {
        const auto* paths { files[property.toJuceIdentifier()].getArray() };
        return paths != nullptr and std::any_of (paths->begin(), paths->end(), isPath);
    } };

    if (isPath (state[Id::manifest.toJuceIdentifier()]) or hasPath (Id::buildFiles))
    {
        state.sendPropertyChangeMessage (Id::manifest.toJuceIdentifier());
    }
    else if (languageRow.hasType (jam::Identifier::toType (Id::language).toJuceIdentifier()))
    {
        languageRow.sendPropertyChangeMessage (Id::path.toJuceIdentifier());
    }
    else
    {
        auto row { files.getChildWithProperty (Id::path.toJuceIdentifier(), path) };

        if (row.isValid())
            row.sendPropertyChangeMessage (Id::path.toJuceIdentifier());
    }
}
