/**
 * @file Manifest.h
 * @brief The reader of the project manifest.
 */

#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "LINGModel.h"

/**
 * @class Manifest
 * @brief Turns the manifest of a project into the toolchain, the roots and the daemon settings of the model.
 *
 * It has no public function except the constructor. Set `Id::manifest` on the model, and the reader answers with two
 * trees, `toolchain` and `roots`, and the properties `Id::timeout` and `Id::coalesce`. The model sends the same
 * property again when the manifest or a build file changes on the disk, so an edit has the effect of a restart.
 *
 * The read runs on a worker thread, because the check of a build parses its complete compiler database. The result
 * goes to the model on the message thread.
 *
 * A failure never leaves the project without an answer. An invalid manifest gives a `toolchain` tree with an
 * `Id::message`, which the user sees, and the project folder as the only root. A path to a folder gives a project
 * with no toolchain.
 *
 * @code{.cpp}
 * LINGModel model;
 * Manifest manifest { model };
 *
 * model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
 * @endcode
 *
 * @see Validator, Processor
 */
class Manifest : private jam::Properties::Listener,
                 public jam::AsyncUpdater
{
public:
    /**
     * @brief Listens for a manifest path on the model.
     *
     * @param newModel  Model of the run. It must outlive this object.
     */
    explicit Manifest (LINGModel& newModel);

    /** @brief Stops listening, and waits for a job that runs. */
    ~Manifest() override;

private:
    /**
     * @brief Reads the manifest again when the model reports its path.
     *
     * @param tree      Tree that holds the property.
     * @param property  Property that changed.
     */
    void propertyChanged (jam::Properties& tree, const jam::Identifier& property) override;

    /** @brief Queues a read of the current manifest. A new read replaces an old one that has not finished. */
    void addJob();

    /**
     * @struct ManifestJob
     * @brief Pool job that parses and validates a manifest file (or directory) off the message thread.
     */
    struct ManifestJob : public jam::ThreadPoolJob
    {
        /**
         * @brief Captures the owning `Manifest`, manifest path, and requested toolchain argument.
         *
         * @param ownerToUse              Owning `Manifest` notified via `triggerAsyncUpdate()` upon completion.
         * @param manifestPathToUse       Filesystem path to the manifest file or project directory.
         * @param toolchainArgumentToUse  Requested toolchain argument, or empty for newest built lane / `debugLane` fallback.
         */
        ManifestJob (Manifest& ownerToUse, std::string_view manifestPathToUse, std::string_view toolchainArgumentToUse);

        /**
         * @brief Parses and validates the manifest, resolves daemon settings and toolchain build readiness, and triggers an async update.
         *
         * @return `JobStatus::jobHasFinished` when processing completes.
         */
        JobStatus runJob() override;

        /** @brief Owning `Manifest` instance receiving completion notifications. */
        Manifest& owner;

        /** @brief Path to the manifest file or directory being loaded. */
        jam::String manifestPath;

        /** @brief Requested toolchain argument before auto-selection fallback. */
        jam::String toolchainArgument;

        /** @brief Parsed Markdown manifest document, or null for directory manifests / parse failures. */
        std::unique_ptr<jam::MarkdownDocument> manifest;

        /** @brief Outcome of `Validator` checks on the parsed manifest. */
        jam::Result validationResult { jam::Result::ok() };

        /** @brief Outcome of `Validator::isValidBuild` on the selected toolchain lane. */
        jam::Result buildResult { jam::Result::ok() };

        /** @brief Resolved toolchain argument (explicit or auto-selected lane). */
        jam::String selectedArgument;

        /** @brief Build files of every `cmake` lane in the toolchain tables. */
        jam::Strings buildFiles;
        /** @brief Merged language configuration rows from user config, modules manifest, and project manifest. */
        jam::Properties config { jam::Identifier::toType (Id::config) };

        /** @brief Resolved daemon idle shutdown timeout in milliseconds. */
        int timeout { LINGModel::defaultTimeoutMs };

        /** @brief Resolved file-watcher coalesce interval in milliseconds. */
        int coalesce { LINGModel::defaultCoalesceMs };

        /** @brief `true` when `manifestPath` refers to a directory rather than a Markdown manifest file. */
        bool isDirectoryManifest { false };

        /** @brief Set to `true` once `runJob()` completes and results are ready for `handleAsyncUpdate()`. */
        std::atomic<bool> isFinished { false };
    };

    /**
     * @brief Publishes finished `ManifestJob` results (`toolchain`, `roots`, `timeout`, `coalesce`) onto `model` on the message thread.
     */
    void handleAsyncUpdate() override;

    /**
     * @brief Writes the resolved roots tree, config tree, toolchain tree, and daemon timing parameters onto `model`.
     *
     * @param toolchain  Resolved toolchain `jam::Properties` subtree.
     * @param roots      Resolved workspace roots `jam::Properties` subtree.
     * @param config     Merged language configuration `jam::Properties` subtree.
     * @param timeout    Daemon timeout in milliseconds.
     * @param coalesce   File-watcher coalesce interval in milliseconds.
     */
    void setToolchain (const jam::Properties& toolchain, const jam::Properties& roots, const jam::Properties& config, int timeout, int coalesce);

    /**
     * @brief Reads a daemon configuration integer row from `manifest`, falling back to `defaultValue`.
     *
     * @param manifest      Parsed manifest document.
     * @param rowId         Identifier of the daemon row to query.
     * @param defaultValue  Value returned when the row is absent.
     * @return The resolved integer setting.
     */
    static int getDaemonValue (const jam::MarkdownDocument& manifest, const jam::Identifier& rowId, int defaultValue);

    /**
     * @brief Builds the `roots` properties subtree from root rows in `manifest` relative to `manifestFile`.
     *
     * @param manifest      Parsed manifest document.
     * @param manifestFile  Manifest file used to resolve relative root paths.
     * @return Populated roots `jam::Properties` tree.
     */
    static jam::Properties getRoots (const jam::MarkdownDocument& manifest, const jam::File& manifestFile);

    /**
     * @brief Builds the `toolchain` properties subtree for `selectedArgument` from `manifest`.
     *
     * @param manifest          Parsed manifest document.
     * @param selectedArgument  Resolved toolchain argument identifying the active lane.
     * @param buildFiles        Build files of every `cmake` lane, stored as `Id::buildFiles`.
     * @param buildResult       Outcome of `Validator::isValidBuild`.
     * @param manifestFile      Manifest file used to resolve relative paths.
     * @return Populated toolchain `jam::Properties` tree.
     */
    static jam::Properties getToolchain (const jam::MarkdownDocument& manifest, std::string_view selectedArgument, const jam::Strings& buildFiles, const jam::Result& buildResult, const jam::File& manifestFile);

    /**
     * @brief Appends pattern rows from `manifest` into `toolchain`, resolving relative paths against `manifestFile`.
     *
     * @param toolchain     Target toolchain properties tree.
     * @param manifest      Parsed manifest document containing pattern rows.
     * @param manifestFile  Manifest file used to resolve relative paths.
     */
    static void addPatternRows (jam::Properties& toolchain, const jam::MarkdownDocument& manifest, const jam::File& manifestFile);

    /** @brief Worker count for the dedicated manifest loader thread pool. */
    static constexpr int threadCount { 1 };

    /** @brief Model whose manifest path triggers reloads and receives resolved settings. */
    LINGModel& model;

    /** @brief Row key of the single manifest job in `manifestJobs`. */
    static constexpr int manifestRow { 0 };

    /** @brief Active and completed `ManifestJob` instances awaiting message-thread harvest. */
    jam::ThreadPoolJobs<ManifestJob> manifestJobs;

    /** @brief Single-threaded pool executing `ManifestJob` reads off the message thread. */
    jam::ThreadPool pool { jam::ThreadPool::Options {}.withNumberOfThreads (threadCount) };

    JAM_DECLARE_NON_COPYABLE (Manifest)
};
