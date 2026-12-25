#include "LINGModel.h"

LINGModel::PropertiesListener::PropertiesListener (LINGModel& ownerToUse)
    : owner { ownerToUse }
{
}

void LINGModel::PropertiesListener::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (tree == owner.getProperties() and property == Id::manifest)
        owner.watcher.addFolder (getProjectDirectory (jam::File { jam::PropertyConvert::toString (owner.getProperties().getProperty (Id::manifest)) }));
    else if (tree == owner.getProperties() and property == Id::coalesce)
        owner.watcher.coalesceEvents (jam::PropertyConvert::toInt (owner.getProperties().getProperty (Id::coalesce)));
}

void LINGModel::PropertiesListener::childAdded (jam::Properties&, jam::Properties& childWhichHasBeenAdded)
{
    if (childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::files)))
    {
        owner.pathRows.clear();

        for (int rowIndex { 0 }; rowIndex < childWhichHasBeenAdded.getNumChildren(); ++rowIndex)
        {
            const auto path { jam::PropertyConvert::toString (childWhichHasBeenAdded.getChild (rowIndex).getProperty (Id::path)) };
            const auto folder { jam::File { path }.getParentDirectory() };

            owner.pathRows.try_emplace (jam::String { path }, rowIndex);

            if (folder.isDirectory())
                owner.watcher.addFolder (folder);
        }

        const auto buildFilesValue { childWhichHasBeenAdded.getProperty (Id::buildFiles) };

        if (const auto* paths { std::get_if<jam::Strings> (&buildFilesValue) }; paths != nullptr)
        {
            for (const auto path : *paths)
            {
                auto folder { jam::File { path }.getParentDirectory() };

                while (not folder.isDirectory() and folder != folder.getParentDirectory())
                    folder = folder.getParentDirectory();

                if (folder.isDirectory())
                    owner.watcher.addFolder (folder);
            }
        }
    }
    else if (childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::language)) and childWhichHasBeenAdded.hasProperty (Id::path))
    {
        owner.watcher.addFolder (jam::File { jam::PropertyConvert::toString (childWhichHasBeenAdded.getProperty (Id::path)) });
    }
}

LINGModel::LINGModel()
    : jam::Model { jam::Identifier::toType (Id::ling) }
{
    static constexpr int maximumMessageLength { 4096 };

    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::files));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::roots));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::connections));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::buffers));
    addText (jam::Identifier::toType (Id::overlay), Id::message, {}, maximumMessageLength);
    addInt (jam::Identifier::toType (Id::overlay), Id::jobCount, 0);
    addInt (jam::Identifier::toType (Id::overlay), Id::pendingJobCount, 0);
    getProperties().setProperty (Id::timeout, defaultTimeoutMs);
    getProperties().setProperty (Id::coalesce, defaultCoalesceMs);
    getProperties().addListener (&propertiesListener);

    watcher.coalesceEvents (defaultCoalesceMs);
    watcher.addListener (this);
}

LINGModel::~LINGModel()
{
    watcher.removeListener (this);
    getProperties().removeListener (&propertiesListener);
}

void LINGModel::setMessage (std::string_view text)
{
    storeValue (jam::Identifier::toType (Id::overlay), Id::message, text);
}

int LINGModel::getDefaultThreads()
{
    static constexpr int minimumThreads { 2 };
    static constexpr int reservedCpus { 2 };

    return jam::Utilities::findMaximum (minimumThreads, jam::SystemStats::getNumCpus() - reservedCpus);
}

jam::String LINGModel::getProjectName (const jam::File& manifest, std::string_view toolchainArgument)
{
    jam::String key { manifest.getFullPathName() };
    jam::String name;

    jam::Codec::Utf8::appendEncoded (key, Chars::newline);
    key.append (toolchainArgument);
    jam::Codec::Hex::appendEncoded (name, jam::Wyhash::hashBytes (key.data(), key.size()));
    return name;
}

uint64_t LINGModel::getBuildHash()
{
    static const auto buildHash { getExecutableHash() };

    return buildHash;
}

uint64_t LINGModel::getExecutableHash()
{
    const auto executable { jam::File::getSpecialLocation (jam::File::SpecialLocationType::currentExecutableFile) };

    EXPECT (executable.existsAsFile());
    return jam::Wyhash::fold (static_cast<uint64_t> (executable.getSize()), static_cast<uint64_t> (executable.getLastModificationTime().toMilliseconds()));
}

jam::String LINGModel::getDaemonName (uint64_t buildHash)
{
    jam::String name;

    jam::Codec::Hex::appendEncoded (name, buildHash);
    return name;
}

jam::File LINGModel::getCacheDirectory()
{
#if JAM_WINDOWS
    return jam::File::getSpecialLocation (jam::File::SpecialLocationType::windowsLocalAppData).getChildFile (files::lingLocalCache);
#else
    return jam::File::getSpecialLocation (jam::File::SpecialLocationType::userHomeDirectory).getChildFile (files::lingCache);
#endif
}

jam::File LINGModel::getConfigDirectory()
{
    return jam::File::getSpecialLocation (jam::File::SpecialLocationType::userHomeDirectory).getChildFile (files::lingConfig);
}

jam::Array<jam::File> LINGModel::getLanguageDirectories()
{
    auto folders (getConfigDirectory().getChildFile (files::language).findChildFiles (jam::File::TypesOfFileToFind::findDirectories, false));

    folders.removeIf ([] (const jam::File& folder) { return not folder.getChildFile (files::languageConstruction).existsAsFile(); });
    folders.sort();
    return folders;
}

jam::Array<jam::File> LINGModel::getOrCreateLanguageDirectories()
{
    if (getLanguageDirectories().isEmpty())
    {
        const auto folder { getConfigDirectory().getChildFile (files::language).getChildFile (files::defaultLanguage) };
        [[maybe_unused]] const auto isCreated { folder.createDirectory() };
        EXPECT (isCreated.wasOk());

        for (const auto& fileName : { files::languageSpell, files::languageTemplate, files::languageConstruction })
        {
            const BinaryData::Raw resource { fileName };
            [[maybe_unused]] const auto isWritten { folder.getChildFile (fileName).replaceWithData (jam::Span<const uint8_t> { reinterpret_cast<const uint8_t*> (resource.data), static_cast<size_t> (resource.size) }) };
            EXPECT (isWritten.wasOk());
        }
    }

    return getLanguageDirectories();
}

jam::Strings LINGModel::getLanguageExtensions (const jam::File& languageFolder)
{
    static constexpr std::string_view headingMarker { "\n## " };

    const auto file { languageFolder.getChildFile (files::languageConstruction) };
    const auto text { file.loadFileAsString() };
    const auto source { text.view() };
    jam::String heading { headingMarker.substr (1) };

    heading.append (Id::extensions.toStringView());

    const auto isHeading { [source, &heading] (size_t position)
    {
        const auto line { source.substr (position, source.find (static_cast<char> (Chars::newline), position) - position) };

        return (position == 0 or source.at (position - 1) == static_cast<char> (Chars::newline)) and jam::String::trim (line).compare (heading.view()) == 0;
    } };
    auto start { source.find (heading.view()) };

    while (start != std::string_view::npos and not isHeading (start))
        start = source.find (heading.view(), start + heading.size());

    if (start != std::string_view::npos)
    {
        const auto end { source.find (headingMarker, start) };

        if (const auto construction { jam::MarkdownDocument::parse (source.substr (start, end - start), file.getFullPathName()) }; construction != nullptr)
            return construction->getTableRowKeys (Id::extensions);
    }

    return {};
}

jam::File LINGModel::getLanguageLibrary (const jam::File& languageFolder)
{
#if JAM_WINDOWS
    return languageFolder.getChildFile (files::languageLibraryWindows);
#else
    return languageFolder.getChildFile (files::languageLibrary);
#endif
}

jam::File LINGModel::getCacheDirectory (const jam::File& manifest, std::string_view toolchainArgument)
{
    return getCacheDirectory().getChildFile (getProjectName (manifest, toolchainArgument));
}

jam::File LINGModel::getProjectDirectory (const jam::File& manifest)
{
    return manifest.isDirectory() ? manifest : manifest.getParentDirectory();
}

jam::File LINGModel::getManifestFile (const jam::File& folder, std::string_view fileName)
{
    auto parent { folder };
    auto candidate { parent.getChildFile (fileName) };

    while (not candidate.existsAsFile() and not parent.isRoot())
    {
        parent = parent.getParentDirectory();
        candidate = parent.getChildFile (fileName);
    }

    return candidate.existsAsFile() ? candidate.getLinkedTarget() : jam::File {};
}

jam::Properties LINGModel::getTree (const jam::Identifier& name) const
{
    return getProperties().getChildWithName (jam::Identifier::toType (name));
}

bool LINGModel::hasEmptyFiles() const
{
    const auto files { getTree (Id::files) };

    return files.isValid() and files.hasProperty (Id::buildFiles) and files.getNumChildren() == 0 and not files.hasProperty (Id::message);
}

jam::File LINGModel::getSwapFile (const jam::File& file, std::string_view extension) const
{
    jam::Properties row;
    int size { 0 };

    for (const auto& root : getTree (Id::roots))
    {
        const jam::String path { jam::PropertyConvert::toString (root.getProperty (Id::path)) };

        if (path.length() > size and file.isAChildOf (jam::File { path }))
        {
            row = root;
            size = path.length();
        }
    }

    const jam::String toolchainArgument { jam::PropertyConvert::toString (getProperties().getProperty (Id::toolchainArgument)) };
    const jam::File manifest { jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest)) };

    if (row.isValid())
    {
        const auto relativeName { jam::String::toFileName (file.getRelativePathFrom (jam::File { jam::PropertyConvert::toString (row.getProperty (Id::path)) }), extension) };
        const jam::File swapDirectory { jam::PropertyConvert::toString (row.getProperty (Id::swap)) };

        if (extension.compare (files::lingSwap) == 0)
            return swapDirectory.getChildFile (relativeName);

        return swapDirectory.getChildFile (getProjectName (manifest, toolchainArgument)).getChildFile (relativeName);
    }

    const jam::String& bytes { file.getFullPathName() };
    jam::String name;

    jam::Codec::Hex::appendEncoded (name, jam::Wyhash::hashBytes (bytes.data(), bytes.size()));
    return getCacheDirectory (manifest, toolchainArgument).getChildFile (jam::String::toFileName (name, extension));
}

jam::File LINGModel::getOrCreateSwapFile (const jam::File& file, std::string_view extension) const
{
    const auto swapFile { getSwapFile (file, extension) };
    [[maybe_unused]] const auto isCreated { swapFile.getParentDirectory().createDirectory() };

    EXPECT (isCreated.wasOk());
    return swapFile;
}

bool LINGModel::isWithinRoots (const jam::Array<jam::File>& roots, const jam::File& file)
{
    return roots.isEmpty() or std::any_of (roots.begin(), roots.end(), [&file] (const jam::File& root)
    {
        return file == root or file.isAChildOf (root);
    });
}

void LINGModel::fileChanged (const jam::File& file, jam::FileWatcher::Event)
{
    const auto path { file.getFullPathName() };
    const auto files { getTree (Id::files) };
    const auto languageFolder { file.getParentDirectory().getParentDirectory() };
    const auto folder { getLanguageLibrary (languageFolder) == file ? languageFolder : file.getParentDirectory() };
    auto languageRow { getProperties().getChildWithProperty (Id::path, folder.getFullPathName()) };
    const auto isPath { [&path] (std::string_view entry) { return path.compare (entry) == 0; } };
    const auto hasPath { [&files, &isPath] (const jam::Identifier& property)
    {
        const auto value { files.getProperty (property) };
        const auto* paths { std::get_if<jam::Strings> (&value) };
        return paths != nullptr and std::any_of (paths->begin(), paths->end(), isPath);
    } };

    if (isPath (jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest))) or hasPath (Id::buildFiles))
    {
        getProperties().sendPropertyChangeMessage (Id::manifest);
    }
    else if (languageRow.hasType (jam::Identifier::toType (Id::language)))
    {
        languageRow.sendPropertyChangeMessage (Id::path);
    }
    else if (const auto rowEntry { pathRows.find (path) }; rowEntry != pathRows.end())
    {
        const auto& [rowPath, rowIndex] { *rowEntry };

        files.getChild (rowIndex).sendPropertyChangeMessage (Id::path);
    }
}