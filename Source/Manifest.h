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
 * @brief Turns the manifest of a project into the toolchain, the roots, and the daemon settings of the model.
 *
 * `Manifest` isolates disk reads, Markdown parsing, schema validation, and `@alias` expansion from `Processor` and the
 * message thread. Set `Id::manifest` on `LINGModel`, and `Manifest` publishes two subtrees (`roots` and `toolchain`,
 * including an `Id::config` child carrying custom plugin tables) plus `Id::timeout` and `Id::coalesce`. `LINGModel`
 * re-emits `Id::manifest` whenever the manifest or a watched build file changes on disk, so edits reload cleanly.
 *
 * File I/O and `Validator` checks execute on a dedicated single-thread worker pool (`numThreads == 1`). Completed
 * results publish atomically on the message thread through `jam::AsyncUpdater`.
 *
 * Validation failures never leave the model uninitialized. An invalid manifest publishes a `toolchain` tree carrying
 * `Id::message` for user diagnostics and sets the project directory as the fallback root. A directory path produces a
 * root-only workspace with an empty `toolchain` tree.
 *
 * @code{.cpp}
 * LINGModel model;
 * Manifest manifest { model };
 *
 * model.getProperties().setProperty (Id::manifest, manifestFile.getFullPathName());
 * @endcode
 *
 * @see Validator, Processor, LINGModel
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
     * @brief Worker job that loads, parses, and validates a manifest path off the message thread.
     *
     * Holds the parsed `jam::MarkdownDocument`, `Validator` result, and resolved daemon timers until
     * `handleAsyncUpdate()` harvests the finished slot on the message thread.
     *
     * @code{.cpp}
     * manifestJobs.setJob (pool, manifestRow, std::make_unique<ManifestJob> (*this, manifestPath));
     * @endcode
     */
    struct ManifestJob : public jam::ThreadPoolJob
    {
        /**
         * @brief Captures the owning `Manifest` and manifest path.
         *
         * @param ownerToUse         Owning `Manifest` notified via `triggerAsyncUpdate()` upon completion.
         * @param manifestPathToUse  Filesystem path to the manifest file or project directory.
         */
        ManifestJob (Manifest& ownerToUse, std::string_view manifestPathToUse);

        /**
         * @brief Parses and validates the manifest, resolves daemon settings, and triggers an async update.
         *
         * @return `JobStatus::jobHasFinished` when processing completes.
         */
        JobStatus runJob() override;

        /** @brief Owning `Manifest` instance receiving completion notifications. */
        Manifest& owner;

        /** @brief Path to the manifest file or directory being loaded. */
        jam::String manifestPath;

        /** @brief Parsed Markdown manifest document, or null for directory manifests / parse failures. */
        std::unique_ptr<jam::MarkdownDocument> manifest;

        /** @brief Outcome of `Validator` checks on the parsed manifest. */
        jam::Result validationResult { jam::Result::ok() };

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
     * @brief Writes the resolved roots tree, toolchain tree, and daemon timing parameters onto `model`.
     *
     * @param toolchain  Resolved toolchain `jam::Properties` subtree.
     * @param roots      Resolved workspace roots `jam::Properties` subtree.
     * @param timeout    Daemon timeout in milliseconds.
     * @param coalesce   File-watcher coalesce interval in milliseconds.
     */
    void setToolchain (const jam::Properties& toolchain, const jam::Properties& roots, int timeout, int coalesce);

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
     * @brief Builds the `toolchain` properties subtree from `manifest`.
     *
     * @param manifest      Parsed manifest document.
     * @param manifestFile  Manifest file used to resolve relative paths.
     * @return Populated toolchain `jam::Properties` tree.
     */
    static jam::Properties getToolchain (const jam::MarkdownDocument& manifest, const jam::File& manifestFile);

    /**
     * @brief Appends pattern rows from `manifest` into `toolchain`, resolving relative paths against `manifestFile`.
     *
     * @param toolchain     Target toolchain properties tree.
     * @param manifest      Parsed manifest document containing pattern rows.
     * @param manifestFile  Manifest file used to resolve relative paths.
     */
    static void addPatternRows (jam::Properties& toolchain, const jam::MarkdownDocument& manifest, const jam::File& manifestFile);

    /**
     * @brief Appends non-core Markdown tables from `manifest` into an `Id::config` child on `toolchain`.
     *
     * Core manifest tables (`index`, `root`, `toolchain`, `daemon`, `sourceGlob`, `layoutGlob`, `binary`) belong to
     * `ling`. Every other Markdown table belongs to a language plugin. This function serializes each custom table's
     * header descriptor and alias-expanded cell triples (`columnId`, `location`, `expandedValue`) into `Id::row`
     * children under `Id::config` so `Processor` can forward them to `Language::addUnits()` and `Language::index()`.
     *
     * @param toolchain     Target `toolchain` tree that receives the `Id::config` subtree.
     * @param manifest      Validated manifest document.
     * @param manifestFile  Manifest file used to resolve project-relative `${...}` expansions.
     * @see addPatternRows, Language::addUnits, Language::index
     */
    static void addConfigRows (jam::Properties& toolchain, const jam::MarkdownDocument& manifest, const jam::File& manifestFile);

    /**
     * @brief Worker count for the dedicated manifest loader thread pool.
     *
     * A single worker serializes manifest reloads in FIFO order so rapid file saves never race during validation.
     */
    static constexpr int numThreads { 1 };

    /** @brief Model whose manifest path triggers reloads and receives resolved settings. */
    LINGModel& model;

    /** @brief Row key of the single manifest job in `manifestJobs`. */
    static constexpr int manifestRow { 0 };

    /** @brief Active and completed `ManifestJob` instances awaiting message-thread harvest. */
    jam::ThreadPoolJobs<ManifestJob> manifestJobs;

    /** @brief Single-threaded pool executing `ManifestJob` reads off the message thread. */
    jam::ThreadPool pool { jam::ThreadPool::Options {}.withNumberOfThreads (numThreads) };

    JAM_DECLARE_NON_COPYABLE (Manifest)
};
