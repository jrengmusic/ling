/**
 * @file LINGModel.h
 * @brief The state of one ling process or workspace, and the paths of everything that ling stores on the disk.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"

/**
 * @class LINGModel
 * @brief Holds the state that every part of ling reads, so that no part has to ask another one.
 *
 * `Manifest`, `Processor`, `Connection` and `Server` never call each other for data. Each one writes its result to
 * this model and listens for the state that it needs. One change of a property starts the whole chain:
 *
 * 1. A caller sets `Id::manifest`. `Manifest` reads the file and appends the `toolchain` and `roots` trees.
 * 2. `Processor` sees the `toolchain` tree, finds the translation units, and replaces the `files` tree.
 * 3. `Processor` parses each row of `files`, and answers the request rows of `connections`.
 *
 * The model also watches the disk. It adds the folder of each path that enters the tree, and turns a change on the
 * disk into a property change message on the row that names the file. A listener therefore handles an edited file
 * and a new row with the same function.
 *
 * The tree holds the state of the project. The `overlay` parameters hold the message and the job counts for the
 * user.
 *
 * @code{.cpp}
 * LINGModel model;
 * Processor processor { model };
 * Manifest manifest { model };
 *
 * model.getProperties().setProperty (Id::toolchainArgument, jam::String { "debug" });
 * model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
 * @endcode
 *
 * @note Create the listeners before you set `Id::manifest`. A listener does not see an earlier change.
 */
class LINGModel
    : public jam::Model
    , private jam::FileWatcher::Listener
{
public:
    /**
     * @brief Creates the empty trees, the overlay parameters and the default times, and starts the file watcher.
     *
     * Every tree exists from the start, so a listener can look up a child without a test. The default times apply
     * until a manifest states other values.
     */
    LINGModel();

    /** @brief Stops the file watcher and the tree listener before the trees go away, so that no late event reaches them. */
    ~LINGModel() override;

    /**
     * @brief Reports one message to the user.
     *
     * The owner of the model decides where it goes: the application prints it to stderr, and the daemon sends it to
     * each client as `window/showMessage`. A new message replaces the old one.
     *
     * @param text  Text of the message, at most 4096 bytes.
     */
    void setMessage (std::string_view text);

    /** @brief Time in milliseconds that the daemon keeps an index with no client. A manifest can state another value. */
    static constexpr int defaultTimeoutMs { 60000 };

    /**
     * @brief Returns the number of worker threads for this machine.
     *
     * Two CPUs stay free, so that the editor and the build stay responsive while ling indexes. The result is at
     * least 2, so that one long unit does not stop all other work.
     *
     * @return Number of threads.
     */
    static int getDefaultThreads();

    /** @brief Time in milliseconds that a watcher of the port file or the executable waits to join events. */
    static constexpr int coalesceMs { 300 };
    /** @brief Time in milliseconds that the watcher of the project waits to join events. It is longer, because a build or a git command changes many files. */
    static constexpr int defaultCoalesceMs { 1000 };

    /**
     * @brief Returns the name that separates one index from another.
     *
     * The same source file gives other symbols under another manifest or another toolchain argument, because the
     * compiler flags differ. The name is a hash of both.
     *
     * @param manifest           Manifest of the project.
     * @param toolchainArgument  Toolchain argument. Empty when none is given.
     * @return Hexadecimal text.
     */
    static jam::String getProjectName (const jam::File& manifest, std::string_view toolchainArgument);

    /**
     * @brief Returns the hash of the build that runs in this process.
     *
     * It names the daemon, and it is the version of the built-in languages in each swap file. The first call reads the
     * file information of the executable, and later calls return the same value, so an install cannot rename a daemon
     * that runs.
     *
     * @return Result of `getExecutableHash()` at the first call.
     * @see getExecutableHash
     */
    static uint64_t getBuildHash();
    /**
     * @brief Returns the hash of the executable that is on the disk now.
     *
     * It differs from `getBuildHash()` after an install. A client that outlives the install must find the daemon of the
     * new build, because the client starts its daemon from this file.
     *
     * The hash covers the size and the modification time, and not the bytes. Each client calls the function before each
     * connection, and a read of the complete executable would delay the first answer.
     *
     * @return Hash of the size and the modification time of the executable.
     */
    static uint64_t getExecutableHash();
    /**
     * @brief Returns the name of the daemon of one build, for its lock and its port file.
     *
     * The hash in the name lets the daemon of a new build start while the old one still stops.
     *
     * @code{.cpp}
     * LINGModel::getDaemonName (LINGModel::getBuildHash());      // the daemon names itself
     * LINGModel::getDaemonName (LINGModel::getExecutableHash()); // a client finds the installed build
     * @endcode
     *
     * @param buildHash  Hash of the build.
     * @return Hexadecimal text of the hash.
     */
    static jam::String getDaemonName (uint64_t buildHash);

    /**
     * @brief Returns the folder for the files that ling can build again: indexes, languages and port files.
     *
     * Does not create the folder.
     *
     * @return `~/.cache/ling`, or `ling` in the local application data folder on Windows.
     */
    static jam::File getCacheDirectory();

    /**
     * @brief Returns the folder for the files that the user can edit: the language folders.
     *
     * Does not create the folder.
     *
     * @return Configuration folder in the home folder.
     */
    static jam::File getConfigDirectory();

    /**
     * @brief Returns each language folder of the user.
     *
     * A folder is a language when it holds a construction file. The order is sorted, because the position of a folder
     * gives the family number of its language.
     *
     * @return Sorted folders. Empty when the user has none.
     */
    static jam::Array<jam::File> getLanguageDirectories();

    /**
     * @brief Returns the file extensions that a language construction file claims, so that a file gets its language before a library loads.
     *
     * The construction file of a language is large, and only its `extensions` table is necessary here. The function
     * parses that section and no other one, because this read is a part of each start of the daemon.
     *
     * @param text    UTF-8 Markdown content of a language construction file.
     * @param origin  Source path or identifier used for diagnostics.
     * @return Extensions without the dot. Empty when the construction file has no `extensions` section. The language then
     *         gets no file, so the caller must report it.
     */
    static jam::Strings getLanguageExtensions (std::string_view text, std::string_view origin);

    /**
     * @brief Returns the path of the language library in a language folder.
     *
     * The file does not have to exist. A user builds it with `ling --build`. Without it, ling loads the library that
     * the executable carries.
     *
     * @param languageFolder  Folder of the language.
     * @return Path of the library for this platform.
     */
    static jam::File getLanguageLibrary (const jam::File& languageFolder);

    /**
     * @brief Returns the cache folder of one project, for the files outside its roots.
     *
     * @param manifest           Manifest of the project.
     * @param toolchainArgument  Toolchain argument. Empty when none is given.
     * @return Folder in `getCacheDirectory()`, with the name from `getProjectName()`.
     */
    static jam::File getCacheDirectory (const jam::File& manifest, std::string_view toolchainArgument);

    /**
     * @brief Returns the folder that the relative paths of a manifest start from.
     *
     * @param manifest  Manifest file, or a folder when the project has no manifest.
     * @return The folder itself, or the parent folder of the file.
     */
    static jam::File getProjectDirectory (const jam::File& manifest);

    /**
     * @brief Finds the manifest that a folder belongs to.
     *
     * Searches the folder, then each parent folder, as git does for its repository. The nearest manifest wins. A link
     * returns its target, so that two paths to one manifest give one index.
     *
     * @code{.cpp}
     * const auto manifest { LINGModel::getManifestFile (sourceFile.getParentDirectory(), "project-info.md") };
     *
     * if (manifest != jam::File {})
     *     addProject (manifest);
     * @endcode
     *
     * @param folder    Folder where the search starts.
     * @param fileName  File name of a manifest.
     * @return The manifest, or an empty file when no folder holds one.
     */
    static jam::File getManifestFile (const jam::File& folder, std::string_view fileName);

    /**
     * @brief Returns a tree of the model by its name, such as `Id::files` or `Id::roots`.
     *
     * The result refers to the state of the model and is not a copy. A child that a caller appends to it is a child of the
     * model.
     *
     * @code{.cpp}
     * for (const auto& row : model.getTree (Id::files))
     *     addPath (row.getProperty (Id::path));
     * @endcode
     *
     * @param name  Name of the tree.
     * @return The tree, or an invalid tree when the model has none with this name.
     */
    jam::Properties getTree (const jam::Identifier& name) const;

    /**
     * @brief Tells whether the search for the units ended with no error and found no file.
     *
     * Such a project has no answer to any request, and no later event changes that. The daemon therefore tells its
     * clients that it has no port for them, and a client does not wait. A search that failed gives `false`: its message
     * is the answer to the requests.
     *
     * @return `true` only after the end of the search. `false` while the search runs.
     */
    bool hasEmptyFiles() const;

    /**
     * @brief Returns the path of a swap file for a source file.
     *
     * A swap file goes into the cache folder of the root that holds the source, so that two projects with the same
     * framework share the work. When more than one root holds the file, the longest path wins. The path in the cache
     * depends on the extension:
     * - `files::lingSwap`: the syntax tree. It depends only on the text, so all projects share it.
     * - `files::lingSymbols`: the symbols. They depend on the compiler flags, so each project has its own folder.
     *
     * A file outside all roots goes to the cache folder of the project, under a hash of its path.
     *
     * @param file       Source file.
     * @param extension  Extension of the swap file.
     * @return Path of the swap file. The file and its folder can be absent.
     */
    jam::File getSwapFile (const jam::File& file, std::string_view extension) const;

    /**
     * @brief Returns the path of a swap file and creates its folder.
     *
     * Use it before a write. Use `getSwapFile()` for a read, so that a lookup does not change the disk.
     *
     * @param file       Source file.
     * @param extension  Extension of the swap file.
     * @return Path of the swap file. Its folder exists.
     */
    jam::File getOrCreateSwapFile (const jam::File& file, std::string_view extension) const;

    /**
     * @brief Synchronizes project cache metadata across the global cache folder and every workspace swap folder.
     *
     * When `Id::manifest` exists on disk, updates `<cacheRoot>/<projectName>` and each root's `<swap>/<projectName>`
     * directory via `updateProjectCache()` so background workers see current manifest linkage before writing swap artifacts.
     * Call this when opening or reloading an active manifest; call `pruneOrphanedCache()` instead to clean up deleted manifests.
     *
     * @code{.cpp}
     * model.setManifest (manifestFile);
     * model.prepareProjectCaches();
     * @endcode
     */
    void prepareProjectCaches();

    /**
     * @brief Removes project cache subdirectories whose manifest file no longer exists on disk.
     *
     * Acquires a cross-process `jam::InterProcessLock` per parent cache directory before deleting `<projectName>`
     * recursively, preventing orphaned fixture or deleted-workspace swap folders from accumulating while concurrent
     * `ling` daemons share the global cache root.
     */
    void pruneOrphanedCache();

    /**
     * @brief Tells whether a file belongs to the project, so that ling does not index the headers of the system.
     *
     * @param roots  Root folders of the project.
     * @param file   File to test.
     * @return `true` when a root is or holds the file, and also when `roots` is empty.
     */
    static bool isWithinRoots (const jam::Array<jam::File>& roots, const jam::File& file);

    /** @brief Maps a full path to its row in the `files` tree. */
    jam::HashMap<jam::String, int> pathRows;

private:
    /** @brief Adds a folder to the watcher when a path enters the tree. */
    struct PropertiesListener final : jam::Properties::Listener
    {
        /**
         * @brief Constructs the listener bound to `ownerToUse`.
         *
         * @param ownerToUse  Owning `LINGModel` whose watcher is updated on tree changes.
         */
        explicit PropertiesListener (LINGModel& ownerToUse);
        /**
         * @brief Watches the project folder when `Id::manifest` changes, and sets the watcher coalescing when `Id::coalesce` changes.
         *
         * @param tree      Property tree whose property changed.
         * @param property  Identifier of the changed property.
         */
        void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
        /**
         * @brief Starts watching newly added file, build-file, or language folders.
         *
         * @param parentTree             Parent tree receiving the new child.
         * @param childWhichHasBeenAdded Newly appended child tree.
         */
        void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;

        /** @brief Owning model instance notified on property-tree changes. */
        LINGModel& owner;
    };

    /**
     * @brief Sends a property change message to the row that names a changed file.
     *
     * A change of the manifest or of a build file sends `Id::manifest`, because both can change the units. A language
     * library sends `Id::path` of its language row, and a source file sends `Id::path` of its file row. Other files
     * have no effect.
     *
     * @param file   File that changed.
     * @param event  Type of the change. Not used, because each listener reads the file again.
     */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;
    /**
     * @brief Invokes @p operation for the global cache directory and every workspace root swap directory.
     *
     * No-ops when `Id::manifest` is empty; otherwise derives `<projectName>` once from `Id::manifest` and
     * `Id::toolchainArgument` so `prepareProjectCaches()` and `pruneOrphanedCache()` traverse identical paths.
     *
     * @param operation  Callback receiving `(parentDirectory, projectDirectory, manifestFile, projectName)`.
     */
    void applyToProjectCaches (jam::FixedSizeFunction<jam::Function::pointerCapacity, void (const jam::File&, const jam::File&, const jam::File&, std::string_view)> operation);

    /** @brief Property-tree listener wiring model mutations to `watcher`. */
    PropertiesListener propertiesListener { *this };
    /** @brief Directory watcher reporting changes for manifest, build, language, and source files. */
    jam::FileWatcher watcher;

    JAM_DECLARE_NON_COPYABLE (LINGModel)
};
