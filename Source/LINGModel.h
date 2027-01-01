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
 * The model also watches the disk. It watches in-root source directories (excluding `.cache/ling` and `Id::buildFiles`
 * parent folders) and `Id::language` plugin directories, and turns each disk notification into a property change
 * message on `Id::manifest`, a `language` row, or a `files` row.
 *
 * The properties tree holds the state of the project. The `overlay` parameters hold `Id::message`, `Id::numJobs`, and
 * `Id::numPendingJobs` for user progress reporting.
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

    /**
     * @brief Stops the file watcher and tree listener, then prunes orphaned project caches.
     *
     * Detaches both listeners before destruction so no late disk or property event reaches the trees. Calls
     * `pruneOrphanedCache()` afterward to remove swap folders whose manifest no longer exists on disk.
     */
    ~LINGModel() override;

    /**
     * @brief Publishes a user-facing message asynchronously through the `Id::overlay` parameter slot.
     *
     * Safe to call from worker or message threads via `storeValue()`. The CLI prints the flushed message to stderr,
     * and the daemon sends it to clients as `window/showMessage`. Each write replaces the previous message.
     *
     * @param text  UTF-8 message text, at most 4096 bytes.
     */
    void setMessage (std::string_view text);

    /**
     * @brief Default time in milliseconds that the daemon keeps a workspace alive after its last client disconnects.
     *
     * Defaults to `0` so idle workspaces release memory immediately when a CLI or MCP session closes. A manifest can
     * override this duration through the `timeout` row of its `daemon` table.
     */
    static constexpr int defaultTimeoutMs { 0 };

    /**
     * @brief Returns the bounded worker-thread count for a `ling` thread pool on this machine.
     *
     * Leaves 2 CPUs free so the editor and build stay responsive during indexing, and clamps the count to `[2, 8]`.
     * At least 2 workers prevent one long unit from blocking parse jobs. The upper bound of 8 limits 8 MiB worker
     * stacks and thread-local compiler sessions on many-core hosts.
     *
     * @return Worker count in the closed range `[2, 8]`.
     * @see Processor::getPoolOptions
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
     * @return `<userHomeDirectory>/.cache/ling` on every platform.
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
     * @brief Returns the base swap-file path for a source file without creating directories.
     *
     * Places both `.swap` (`files::lingSwap`) and `.symbols` (`files::lingSymbols`) flat inside `<root>/.cache/ling/`
     * of the deepest declared root containing `file`. Multiple projects that share a framework or module root therefore
     * share both cached syntax trees and content-addressed `.symbols` snapshots without per-project duplication. Pass
     * the returned base path and a 64-bit stamp to `getSwapFile (const jam::File&, int64_t)` to address the immutable
     * stamped file on disk.
     *
     * A file outside all declared roots maps to a path-hashed file inside `<cacheDirectory>/<projectName>/`.
     *
     * @param file       Source file.
     * @param extension  Swap file extension (`files::lingSwap` or `files::lingSymbols`).
     * @return Base swap-file path. The file and its parent folder need not exist.
     * @see getOrCreateSwapFile, pruneStaleSwapFiles
     */
    jam::File getSwapFile (const jam::File& file, std::string_view extension) const;

    /**
     * @brief Derives a content-addressed sibling swap path by inserting the hex stamp before the extension.
     *
     * Windows prevents in-place overwrites on a memory-mapped `.symbols` file while any process maps it. Giving
     * each 64-bit stamp its own `<stem>.<hash>.<ext>` file name makes every published `.symbols` file immutable.
     * `SymbolDocument::open()` then maps it read-only on every platform without private-heap copies.
     *
     * Touches no directory on disk. Call `getOrCreateSwapFile()` first before writing so the parent folder exists,
     * then pass that base path and the unit stamp here.
     *
     * @code{.cpp}
     * const auto baseSwapFile { model.getOrCreateSwapFile (unitFile, files::lingSymbols) };
     * const auto activeFile { LINGModel::getSwapFile (baseSwapFile, unitStamp) };
     * @endcode
     *
     * @param swapFile  Base unhashed swap path from `getSwapFile()` or `getOrCreateSwapFile()`.
     * @param hash      64-bit content stamp that this function formats in lowercase hexadecimal.
     * @return Sibling file path `<stem>.<hash>.<ext>`.
     * @see getOrCreateSwapFile, pruneStaleSwapFiles
     */
    static jam::File getSwapFile (const jam::File& swapFile, int64_t hash);

    /**
     * @brief Returns the base swap-file path for a source file and creates its parent folder.
     *
     * Call this function before writing a swap file. Call `getSwapFile()` for read-only lookups so cache misses leave
     * the disk unchanged.
     *
     * @param file       Source file.
     * @param extension  Swap file extension (`files::lingSwap` or `files::lingSymbols`).
     * @return Base swap-file path whose parent folder exists when `Id::manifest` is empty or present on disk.
     * @see getSwapFile
     */
    jam::File getOrCreateSwapFile (const jam::File& file, std::string_view extension) const;

    /**
     * @brief Updates project cache ownership markers and purges legacy or outdated symbol files across cache roots.
     *
     * Performs three maintenance steps under cross-process `jam::InterProcessLock` guards:
     * 1. Writes `.manifest` inside `<cacheDirectory>/<projectName>` when `Id::manifest` exists on disk and removes
     *    sibling project cache folders whose manifest file no longer exists.
     * 2. Deletes legacy 16-hex project-hash subdirectories inside each root's `.cache/ling` folder and removes
     *    `.symbols` files whose header fails `SymbolDocument::isCurrentFormatVersion()`.
     * 3. Purges outdated `.symbols` files inside `<cacheDirectory>/<projectName>`.
     *
     * @code{.cpp}
     * model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
     * model.prepareProjectCaches();
     * @endcode
     *
     * @see pruneOrphanedCache, pruneStaleSwapFiles
     */
    void prepareProjectCaches();

    /**
     * @brief Deletes this project's global cache folder when its manifest file no longer exists on disk.
     *
     * Acquires a cross-process `jam::InterProcessLock` on `getCacheDirectory()` before deleting
     * `<cacheDirectory>/<projectName>` recursively. Shared root `.cache/ling` folders stay intact because other
     * projects reuse their swap and symbol snapshots.
     *
     * @see prepareProjectCaches, pruneStaleSwapFiles
     */
    void pruneOrphanedCache();

    /**
     * @brief Deletes unhashed or outdated sibling swap files for one unit while preserving valid shared `.symbols`.
     *
     * Scans the parent folder of `baseSwapFile` and deletes `baseSwapFile` itself plus stale `<stem>.<hex>.<ext>`
     * siblings other than `activeFile`. For `.swap` files, every older hex sibling is removed. For `.symbols` files,
     * only siblings that fail `SymbolDocument::isCurrentFormatVersion()` are removed; current-version siblings remain
     * on disk so concurrent projects compiling a shared module under different flags retain their own stamped
     * snapshots.
     *
     * Ignores deletion failures deliberately because another process on Windows can hold a read-only mapping open.
     *
     * @code{.cpp}
     * const auto baseSwapFile { model.getSwapFile (jam::File { unitPath }, files::lingSymbols) };
     * LINGModel::pruneStaleSwapFiles (baseSwapFile, activeSymbolFile);
     * @endcode
     *
     * @param baseSwapFile  Unhashed base swap path identifying the stem, extension, and parent folder.
     * @param activeFile    Newly written or mapped stamped file that must stay on disk.
     * @see getSwapFile, SymbolDocument::isCurrentFormatVersion
     */
    static void pruneStaleSwapFiles (const jam::File& baseSwapFile, const jam::File& activeFile);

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
         * @brief Binds the listener to `ownerToUse`.
         *
         * @param ownerToUse  Owning `LINGModel` whose `watcher` and `pathRows` follow tree mutations.
         */
        explicit PropertiesListener (LINGModel& ownerToUse);
        /**
         * @brief Updates the file-watcher coalescing window when `Id::coalesce` changes on the root properties tree.
         *
         * @param tree      Property tree whose property changed.
         * @param property  Identifier of the changed property.
         */
        void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;
        /**
         * @brief Populates `pathRows` from `Id::files` and registers in-root source folders and `Id::language` folders on `watcher`.
         *
         * Skips `.cache/ling` swap folders and `Id::buildFiles` parent folders when registering watched source
         * directories so build output churn does not flood the file watcher.
         *
         * @param parentTree             Parent tree that received the child.
         * @param childWhichHasBeenAdded Newly appended child tree.
         */
        void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override;

        /** @brief Owning model whose `watcher` and `pathRows` this listener updates. */
        LINGModel& owner;
    };

    /**
     * @brief Dispatches a coalesced disk notification to the model tree row owning `file`.
     *
     * Emits `Id::manifest` when `file` matches `Id::manifest` or an entry in `Id::buildFiles`, emits `Id::path` on the
     * matching `Id::language` row when a user language library or construction file changes, and emits `Id::path` on
     * the matching `Id::files` row when a tracked source file changes.
     *
     * @param file   File that changed on disk.
     * @param event  Filesystem event kind (unused because listeners reload from disk).
     */
    void fileChanged (const jam::File& file, jam::FileWatcher::Event event) override;
    /**
     * @brief Calls `operation` for this project's global cache folder when `Id::manifest` is non-empty.
     *
     * Computes `<projectName>` once from `Id::manifest` and `Id::toolchainArgument` so `prepareProjectCaches()` and
     * `pruneOrphanedCache()` address the exact same `<cacheRoot>/<projectName>` directory.
     *
     * @param operation  Callback receiving `(cacheRoot, projectCacheDirectory, manifestFile, projectName)`.
     */
    void applyToProjectCaches (jam::FixedSizeFunction<jam::Function::pointerCapacity, void (const jam::File&, const jam::File&, const jam::File&, std::string_view)> operation);

    /** @brief Tree listener that updates `watcher` folders, `watcher` coalescing, and `pathRows`. */
    PropertiesListener propertiesListener { *this };
    /** @brief Coalescing directory watcher for in-root source folders and user language plugin folders. */
    jam::FileWatcher watcher;

    JAM_DECLARE_NON_COPYABLE (LINGModel)
};
