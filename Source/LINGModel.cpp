#include "LINGModel.h"
#include "SymbolDocument.h"

LINGModel::PropertiesListener::PropertiesListener (LINGModel& ownerToUse)
    : owner { ownerToUse }
{
}

void LINGModel::PropertiesListener::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (tree == owner.getProperties() and property == Id::coalesce)
        owner.watcher.coalesceEvents (jam::PropertyConvert::toInt (owner.getProperties().getProperty (Id::coalesce)));
}

static bool isSameOrChildOf (const jam::File& folder, const jam::File& candidate)
{
    return candidate == folder or candidate.isAChildOf (folder);
}

static void addWatchedFolder (jam::FileWatcher& watcher, const jam::File& folder)
{
    if (folder.isDirectory())
        watcher.addFolder (folder);
}

static void addWatchedFileFolders (jam::FileWatcher& watcher, const jam::Properties& roots, jam::HashMap<jam::String, int>& pathRows, const jam::Properties& files)
{
    pathRows.clear();

    jam::Array<jam::File> rootFolders {};
    jam::Array<jam::File> excludedFolders {};

    for (const auto& root : roots)
    {
        const jam::File rootFolder { jam::PropertyConvert::toString (root.getProperty (Id::path)) };
        rootFolders.add (rootFolder);
        excludedFolders.add (rootFolder.getChildFile (files::lingCache));
    }

    const auto buildFilesValue { files.getProperty (Id::buildFiles) };

    if (const auto* paths { std::get_if<jam::Strings> (&buildFilesValue) }; paths != nullptr)
    {
        for (const auto& path : *paths)
            excludedFolders.add (jam::File { path }.getParentDirectory());
    }

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        const auto path { jam::PropertyConvert::toString (files.getChild (rowIndex).getProperty (Id::path)) };
        const auto folder { jam::File { path }.getParentDirectory() };

        pathRows.try_emplace (jam::String { path }, rowIndex);

        const bool isInRoots { not rootFolders.isEmpty() and LINGModel::isWithinRoots (rootFolders, folder) };
        const bool isExcluded { std::any_of (excludedFolders.begin(), excludedFolders.end(), [&folder] (const jam::File& excluded)
        {
            return isSameOrChildOf (excluded, folder);
        }) };

        if (isInRoots and not isExcluded)
            addWatchedFolder (watcher, folder);
    }
}

void LINGModel::PropertiesListener::childAdded (jam::Properties&, jam::Properties& childWhichHasBeenAdded)
{
    if (childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::files)))
        addWatchedFileFolders (owner.watcher, owner.getTree (Id::roots), owner.pathRows, childWhichHasBeenAdded);
    else if (childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::language)) and childWhichHasBeenAdded.hasProperty (Id::path))
        addWatchedFolder (owner.watcher, jam::File { jam::PropertyConvert::toString (childWhichHasBeenAdded.getProperty (Id::path)) });
}

LINGModel::LINGModel()
    : jam::Model { jam::Identifier::toType (Id::ling) }
{
    static constexpr int maximumMessageLength { 4096 };

    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::files));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::roots));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::connections));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::buffers));
    getProperties().getOrCreateChildWithName (jam::Identifier::toType (Id::config));
    addText (jam::Identifier::toType (Id::overlay), Id::message, {}, maximumMessageLength);
    addInt (jam::Identifier::toType (Id::overlay), Id::numJobs, 0);
    addInt (jam::Identifier::toType (Id::overlay), Id::numPendingJobs, 0);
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
    pruneOrphanedCache();
}

void LINGModel::setMessage (std::string_view text)
{
    storeValue (jam::Identifier::toType (Id::overlay), Id::message, text);
}

int LINGModel::getDefaultThreads()
{
    static constexpr int minimumThreads { 2 };
    static constexpr int maximumThreads { 12 };
    static constexpr int reservedCpus { 2 };

    return jam::Utilities::clip (jam::SystemStats::getNumCpus() - reservedCpus, minimumThreads, maximumThreads);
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
    return jam::File::getUserCacheDirectory (ProjectInfo::projectName);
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

jam::Strings LINGModel::getLanguageExtensions (std::string_view text, std::string_view origin)
{
    static constexpr std::string_view headingMarker { "\n## " };

    jam::String heading { headingMarker.substr (1) };

    heading.append (Id::extensions.toStringView());

    const auto isHeading { [text, &heading] (size_t position)
    {
        const auto line { text.substr (position, text.find (static_cast<char> (Chars::newline), position) - position) };

        return (position == 0 or text.at (position - 1) == static_cast<char> (Chars::newline)) and jam::String::trim (line).compare (heading.view()) == 0;
    } };
    auto start { text.find (heading.view()) };

    while (start != std::string_view::npos and not isHeading (start))
        start = text.find (heading.view(), start + heading.size());

    if (start != std::string_view::npos)
    {
        const auto end { text.find (headingMarker, start) };

        if (const auto construction { jam::MarkdownDocument::parse (text.substr (start, end - start), jam::String { origin }) }; construction != nullptr)
            return construction->getTableRowKeys (Id::extensions);
    }

    return {};
}

jam::File LINGModel::getLanguageLibrary (const jam::File& languageFolder)
{
    return languageFolder.getChildFile (files::languageBuild).getChildFile (jam::DynamicLibrary::getFileName (files::language));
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

    if (row.isValid())
    {
        const auto relativeName { jam::String::toFileName (file.getRelativePathFrom (jam::File { jam::PropertyConvert::toString (row.getProperty (Id::path)) }), extension) };
        const jam::File swapDirectory { jam::PropertyConvert::toString (row.getProperty (Id::swap)) };

        return swapDirectory.getChildFile (relativeName);
    }

    const jam::String toolchainArgument { jam::PropertyConvert::toString (getProperties().getProperty (Id::toolchainArgument)) };
    const jam::File manifest { jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest)) };
    const jam::String& bytes { file.getFullPathName() };
    jam::String name;

    jam::Codec::Hex::appendEncoded (name, jam::Wyhash::hashBytes (bytes.data(), bytes.size()));
    return getCacheDirectory (manifest, toolchainArgument).getChildFile (jam::String::toFileName (name, extension));
}

jam::File LINGModel::getSwapFile (const jam::File& swapFile, int64_t hash)
{
    jam::String hashHex;

    jam::Codec::Hex::appendEncoded (hashHex, static_cast<uint64_t> (hash));
    const auto stem { jam::String::toFileName (swapFile.getFileNameWithoutExtension().view(), hashHex.view()) };
    const auto hashedName { jam::String::toFileName (stem.view(), swapFile.getFileExtension().view()) };

    return swapFile.getSiblingFile (hashedName.view());
}

static constexpr std::string_view manifestOwnerFileName { ".manifest" };
static constexpr size_t maxProjectHashLength { sizeof (uint64_t) * 2 };

static bool isLowerHex (std::string_view text, size_t minLength, size_t maxLength) noexcept
{
    return text.size() >= minLength and text.size() <= maxLength and std::all_of (text.begin(), text.end(), [] (char character) noexcept
    {
        return jam::Codec::Hex::getNibble (static_cast<char32_t> (static_cast<unsigned char> (character))) != jam::Codec::Hex::invalidNibble and not (character >= 'A' and character <= 'F');
    });
}

static bool isProjectHashName (std::string_view name) noexcept
{
    static constexpr size_t minProjectHashLength { 8 };

    return isLowerHex (name, minProjectHashLength, maxProjectHashLength);
}

static constexpr std::string_view cacheLockPrefix { "ling-cache-" };
static constexpr std::string_view failCacheLock { "Failed to acquire cache lock: " };
static constexpr int cacheLockTimeoutMs { 5000 };

template <typename Action>
static void applyWithCacheLock (const jam::File& directory, Action&& action)
{
    jam::InterProcessLock lock { jam::String { cacheLockPrefix } + directory.getFullPathName() };

    if (lock.enter (cacheLockTimeoutMs))
        std::forward<Action> (action)();
    else
        jam::Logger::write (jam::String { failCacheLock } + directory.getFullPathName());
}

static void writeOwnerMarker (const jam::File& directory, const jam::File& manifest)
{
    const auto createResult { directory.createDirectory() };

    if (createResult.wasOk())
    {
        const auto ownerFile { directory.getChildFile (manifestOwnerFileName) };
        const auto& manifestPath { manifest.getFullPathName() };

        if (not ownerFile.existsAsFile() or ownerFile.loadFileAsString().trim().compare (manifestPath.view()) != 0)
        {
            [[maybe_unused]] const auto isWritten { ownerFile.replaceWithText (manifestPath.view()) };

            EXPECT (isWritten.wasOk());
        }
    }
    else
    {
        jam::Logger::write (createResult.getErrorMessage());
    }
}

static void pruneStaleProjectCaches (const jam::File& parentDirectory, std::string_view activeProjectName)
{
    if (parentDirectory.isDirectory())
    {
        for (const auto& child : parentDirectory.findChildFiles (jam::File::TypesOfFileToFind::findDirectories, false))
        {
            const auto childName { child.getFileName() };

            if (childName.compare (activeProjectName) != 0 and isProjectHashName (childName.view()))
            {
                const auto ownerFile { child.getChildFile (manifestOwnerFileName) };

                if (not ownerFile.existsAsFile() or not jam::File { ownerFile.loadFileAsString().trim() }.exists())
                {
                    const bool isDeleted { child.deleteRecursively() };
                    EXPECT (isDeleted);
                }
            }
        }
    }
}

static void updateProjectCache (const jam::File& parentDirectory, const jam::File& projectDirectory, const jam::File& manifestFile, std::string_view projectName)
{
    applyWithCacheLock (parentDirectory, [&parentDirectory, &projectDirectory, &manifestFile, projectName]
    {
        writeOwnerMarker (projectDirectory, manifestFile);
        pruneStaleProjectCaches (parentDirectory, projectName);
    });
}

jam::File LINGModel::getOrCreateSwapFile (const jam::File& file, std::string_view extension) const
{
    const auto swapFile { getSwapFile (file, extension) };
    const auto manifest { jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest)) };

    if (manifest.isEmpty() or jam::File { manifest }.exists())
    {
        [[maybe_unused]] const auto isCreated { swapFile.getParentDirectory().createDirectory() };

        EXPECT (isCreated.wasOk());
    }

    return swapFile;
}

void LINGModel::applyToProjectCaches (jam::FixedSizeFunction<jam::Function::pointerCapacity, void (const jam::File&, const jam::File&, const jam::File&, std::string_view)> operation)
{
    const auto manifest { jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest)) };

    if (manifest.isNotEmpty())
    {
        const jam::File manifestFile { manifest };
        const auto toolchainArgument { jam::PropertyConvert::toString (getProperties().getProperty (Id::toolchainArgument)) };
        const auto projectName { getProjectName (manifestFile, toolchainArgument) };
        const auto cacheRoot { getCacheDirectory() };

        operation (cacheRoot, cacheRoot.getChildFile (projectName), manifestFile, projectName.view());
    }
}

static void purgeOutdatedSymbolFiles (const jam::File& directory)
{
    if (directory.isDirectory())
    {
        for (const auto& symbolFile : directory.findChildFiles (jam::File::TypesOfFileToFind::findFiles, true))
        {
            if (symbolFile.hasFileExtension (files::lingSymbols) and not SymbolDocument::isCurrentFormatVersion (symbolFile))
                jam::Utilities::ignoreUnused (symbolFile.deleteFile());
        }
    }
}

void LINGModel::prepareProjectCaches()
{
    applyToProjectCaches ([] (const jam::File& parentDirectory, const jam::File& projectDirectory, const jam::File& manifestFile, std::string_view projectName)
    {
        if (manifestFile.exists())
            updateProjectCache (parentDirectory, projectDirectory, manifestFile, projectName);
    });

    for (const auto& root : getTree (Id::roots))
    {
        const jam::File swapDirectory { jam::PropertyConvert::toString (root.getProperty (Id::swap)) };

        if (swapDirectory.isDirectory())
        {
            applyWithCacheLock (swapDirectory, [&swapDirectory]
            {
                for (const auto& child : swapDirectory.findChildFiles (jam::File::TypesOfFileToFind::findDirectories, false))
                {
                    if (isLowerHex (child.getFileName().view(), maxProjectHashLength, maxProjectHashLength))
                        jam::Utilities::ignoreUnused (child.deleteRecursively());
                }

                purgeOutdatedSymbolFiles (swapDirectory);
            });
        }
    }

    const auto manifest { jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest)) };

    if (manifest.isNotEmpty())
    {
        const auto toolchainArgument { jam::PropertyConvert::toString (getProperties().getProperty (Id::toolchainArgument)) };
        purgeOutdatedSymbolFiles (getCacheDirectory (jam::File { manifest }, toolchainArgument));
    }
}

void LINGModel::pruneOrphanedCache()
{
    applyToProjectCaches ([] (const jam::File& parentDirectory, const jam::File& projectDirectory, const jam::File& manifestFile, std::string_view)
    {
        if (not manifestFile.exists() and projectDirectory.exists())
        {
            applyWithCacheLock (parentDirectory, [&projectDirectory]
            {
                if (projectDirectory.exists())
                {
                    const bool isDeleted { projectDirectory.deleteRecursively() };
                    EXPECT (isDeleted);
                }
            });
        }
    });
}

static bool isStaleSwapSibling (const jam::File& child, const jam::String& prefix, const jam::String& extension, bool isSymbolFile)
{
    static constexpr size_t minSwapHashLength { 1 };
    const auto childName { child.getFileName() };

    if (child.hasFileExtension (extension.view())
        and childName.startsWith (prefix.view())
        and childName.size() > prefix.size() + extension.size())
    {
        const auto middle { childName.view().substr (prefix.size(), childName.size() - prefix.size() - extension.size()) };

        return isLowerHex (middle, minSwapHashLength, maxProjectHashLength)
               and (not isSymbolFile or not SymbolDocument::isCurrentFormatVersion (child));
    }

    return false;
}

void LINGModel::pruneStaleSwapFiles (const jam::File& baseSwapFile, const jam::File& activeFile)
{
    const auto parentDirectory { baseSwapFile.getParentDirectory() };

    if (parentDirectory.isDirectory())
    {
        auto prefix { baseSwapFile.getFileNameWithoutExtension() };
        const auto extension { baseSwapFile.getFileExtension() };
        const bool isSymbolFile { baseSwapFile.hasFileExtension (files::lingSymbols) };

        prefix.pushBack (static_cast<char> (Chars::dot));

        for (const auto& child : parentDirectory.findChildFiles (jam::File::TypesOfFileToFind::findFiles, false))
        {
            if (child != activeFile and (child == baseSwapFile or isStaleSwapSibling (child, prefix, extension, isSymbolFile)))
                jam::Utilities::ignoreUnused (child.deleteFile());
        }
    }
}

bool LINGModel::isWithinRoots (const jam::Array<jam::File>& roots, const jam::File& file)
{
    return roots.isEmpty() or std::any_of (roots.begin(), roots.end(), [&file] (const jam::File& root)
    {
        return isSameOrChildOf (root, file);
    });
}

void LINGModel::fileChanged (const jam::File& file, jam::FileWatcher::Event)
{
    const auto manifest { jam::PropertyConvert::toString (getProperties().getProperty (Id::manifest)) };

    if (manifest.isEmpty() or jam::File { manifest }.exists())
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

        if (isPath (manifest) or hasPath (Id::buildFiles))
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
}