/**
 * @file IndexCoordinator.h
 * @brief Message-thread pool coordinator managing on-demand `IndexWorker` child processes over named pipes.
 */
#pragma once

#include <jam.h>
#include "generated/Generated.h"

/**
 * @class IndexCoordinator
 * @brief Spawns, dispatches, cancels, and reclaims isolated `IndexWorker` child processes for one workspace.
 *
 * Bounds concurrent semantic indexing processes to `1..maxWorkers` and reclaims all child
 * processes after `workerIdleTimeoutMs` (`2000 ms`) with zero active jobs so idle daemon
 * workspaces retain zero compiler front-end memory.
 *
 * Call all public methods on the message thread. `startJob()` reuses an idle `Slot::Phase::ready`
 * worker when available or launches a new `ling --indexWorker:<uid>` child in
 * `Slot::Phase::connecting`, holding the serialized `Id::request` frame in `Slot::pendingPayload`
 * until the child's `Id::indexWorker` handshake arrives. Call `stop()` during owner teardown
 * before destroying state referenced by `onFinished`.
 *
 * @code{.cpp}
 * IndexCoordinator coordinator { 4, [this] (const jam::Properties& result) { onIndexJobFinished (result); } };
 * if (coordinator.canStartJob())
 *     coordinator.startJob (unitRow, requestTree);
 * coordinator.stop();
 * @endcode
 *
 * @see IndexWorker, Processor, jam::ChildProcessCoordinator
 */
class IndexCoordinator : private jam::Timer,
                         private jam::AsyncUpdater
{
public:
    /** @brief Message-thread completion callback receiving the merged `Id::result` `jam::Properties` tree. */
    using OnJobFinished = jam::FixedSizeFunction<jam::Function::pointerCapacity * 2, void (const jam::Properties&)>;

    /** @brief Inactivity grace window in milliseconds (`2000 ms`) after which idle `IndexWorker` processes close. */
    static constexpr int workerIdleTimeoutMs { 2000 };

    /**
     * @brief Configures the coordinator with a worker process cap and message-thread completion sink.
     * @param maxWorkersToUse Maximum concurrent `IndexWorker` processes (`clamped to >= 1`).
     * @param onFinishedToUse Callback invoked on the message thread when a worker job finishes or fails.
     */
    IndexCoordinator (int maxWorkersToUse, OnJobFinished onFinishedToUse);

    /** @brief Invokes `stop()` to silence timers, callbacks, and child worker pipes before destruction. */
    ~IndexCoordinator() override;

    /**
     * @brief Reports whether a ready slot, a connecting warmup slot, or free capacity below `maxWorkers` is available.
     * @return `true` when `startJob()` can accept another unit immediately.
     */
    bool canStartJob() const noexcept;

    /**
     * @brief Counts non-retired worker slots currently assigned an `activeJob`.
     * @return Number of in-flight semantic jobs across connecting and ready workers.
     */
    int getNumActiveJobs() const noexcept;

    /**
     * @brief Checks whether a non-retired worker slot is currently indexing `rowIndex`.
     * @param rowIndex Zero-based compilation unit row index in `Processor`.
     * @return `true` when `rowIndex` has an active connecting or running worker job.
     */
    bool hasActiveJob (int rowIndex) const noexcept;

    /**
     * @brief Assigns `request` for `rowIndex` to an idle ready slot, an idle connecting slot, or a new worker process.
     *
     * Stops the idle reclamation timer and stamps a monotonic `Id::id` onto `request`. Reuses an idle
     * `Slot::Phase::ready` worker first, claims an idle `Slot::Phase::connecting` warmup slot second (replacing
     * `Slot::pendingWarmup` with `Slot::pendingPayload`), and spawns a new `IndexWorker` below `maxWorkers` last.
     *
     * @param rowIndex Zero-based compilation unit row index tracked in `Slot::activeJob`.
     * @param request `Id::request` `jam::Properties` payload built by `Processor::buildIndexRequest()`.
     * @return `true` when dispatched to a ready worker or queued on a connecting worker.
     * @see prepareWorkers
     */
    bool startJob (int rowIndex, const jam::Properties& request);

    /**
     * @brief Pre-spawns idle `IndexWorker` processes up to `numWorkers` and queues language library warmup.
     *
     * Process creation and dynamic library loading (`language` and `libclang`) dominate cold-start latency when
     * dependent units wait behind unit discovery or a shared precompiled header. Call `prepareWorkers()` on the
     * message thread to overlap worker startup with discovery or prerequisite compilation. Each newly spawned slot
     * stores `languageRequest` in `Slot::pendingWarmup` and sends it on pipe handshake unless `startJob()` claims
     * the slot for a real unit first. When no active job runs, `workerIdleTimeoutMs` stays armed so unused warm
     * workers still exit on schedule.
     *
     * @code{.cpp}
     * jam::Properties languageRequest { jam::Identifier::toType (Id::language) };
     * languageRequest.setProperty (Id::path, binaryPath);
     * indexCoordinator.prepareWorkers (2, languageRequest);
     * @endcode
     *
     * @param numWorkers       Target count of live worker slots, clamped to `[0, maxWorkers]`.
     * @param languageRequest  `Id::language` tree carrying `Id::path` and optional `Id::directory` / `Id::arguments`.
     * @see startJob, Processor::prepareIndexWorkers
     */
    void prepareWorkers (int numWorkers, const jam::Properties& languageRequest);

    /**
     * @brief Cancels any active or connecting worker job matching `rowIndex`.
     * @param rowIndex Zero-based compilation unit row index to cancel.
     */
    void cancelRow (int rowIndex);

    /** @brief Cancels all active jobs across ready workers and retires connecting slots immediately. */
    void cancelAllJobs();

    /**
     * @brief Halts timers and async updates, clears `onFinished`, and destroys all worker `Slot`s.
     *
     * Call explicitly from `Processor::~Processor()` before member teardown so worker disconnect
     * callbacks cannot re-enter partially destroyed owner state.
     */
    void stop();

private:
    /**
     * @class Slot
     * @brief Per-process `ChildProcessCoordinator` endpoint tracking handshake phase and one active job.
     *
     * Forwards worker frames and pipe disconnects back to `IndexCoordinator` on the message thread.
     *
     * @code{.cpp}
     * auto slot { std::make_unique<Slot> (*this, ++nextSlotId) };
     * slot->launchWorkerProcess (executable, Id::indexWorker.toString());
     * @endcode
     */
    class Slot final : public jam::ChildProcessCoordinator
    {
    public:
        /** @brief Lifecycle stage of the child worker's named-pipe handshake. */
        enum class Phase
        {
            connecting, /**< Child process launched; waiting for its `Id::indexWorker` frame before sending `pendingPayload`. */
            ready       /**< Handshake received; worker can accept `Id::request` and `Id::cancel` frames immediately. */
        };

        /**
         * @brief Binds a new coordinator slot to `ownerToUse` with unique `slotIdToUse`.
         * @param ownerToUse Owning `IndexCoordinator` receiving message and disconnect callbacks.
         * @param slotIdToUse Monotonic identifier used for deferred removal via `retiredSlotIds`.
         */
        Slot (IndexCoordinator& ownerToUse, int slotIdToUse);

        /** @brief Forwards a framed worker message to `IndexCoordinator::handleSlotMessage()`. @param message Raw `jam::Properties` frame bytes. */
        void handleMessageFromWorker (const jam::MemoryBlock& message) override;

        /** @brief Notifies `IndexCoordinator::handleSlotDisconnected()` when the worker pipe closes. */
        void handleConnectionLost() override;

        /** @brief Unique monotonic slot identifier matched during deferred `handleAsyncUpdate()` removal. */
        const int slotId;
        /** @brief Current pipe handshake phase (`connecting` until `Id::indexWorker` arrives). */
        Phase phase { Phase::connecting };
        /** @brief `Id::row` metadata (`Id::id`, `Id::row`, `Id::path`, `Id::family`, `Id::hash`) for the running job, or invalid when idle. */
        jam::Properties activeJob;
        /** @brief Serialized `Id::request` frame held while `phase == Phase::connecting`. */
        std::optional<jam::MemoryBlock> pendingPayload;
        /** @brief Serialized `Id::language` warmup frame sent on handshake when no `pendingPayload` claimed the slot. */
        std::optional<jam::MemoryBlock> pendingWarmup;

    private:
        /** @brief Owning coordinator notified on worker frames and pipe closure. */
        IndexCoordinator& owner;
    };

    /** @brief Closes all idle `IndexWorker` processes once `workerIdleTimeoutMs` elapses with `getNumActiveJobs() == 0`. */
    void timerCallback() override;

    /** @brief Destroys slots listed in `retiredSlotIds` safely outside `Slot` callback stack frames. */
    void handleAsyncUpdate() override;

    /** @brief Finds the first non-retired `Slot` in `Phase::ready` with no `activeJob`, or `nullptr` if none is free. @return Idle ready slot pointer or `nullptr`. */
    Slot* findIdleReadySlot() const noexcept;

    /** @brief Finds the first non-retired `Slot` in `Phase::connecting` with no `activeJob`, or `nullptr` if none exists. @return Idle connecting slot pointer or `nullptr`. */
    Slot* findIdleConnectingSlot() const noexcept;

    /** @brief Counts non-retired worker slots across both `Phase::connecting` and `Phase::ready`. @return Live worker slot count. */
    int getNumLiveSlots() const noexcept;

    /** @brief Allocates a `Slot`, launches a `ling --indexWorker:<uid>` child process, and appends it to `slots`. @return Borrowed pointer to the stored `Slot`, or `nullptr` if process launch failed. */
    Slot* launchSlot();

    /**
     * @brief Builds the compact `Id::row` tracking tree stored in `Slot::activeJob` while a job runs.
     *
     * @param jobId     Monotonic job identifier assigned to the dispatch.
     * @param rowIndex  Unit row index in `LINGModel` `Id::files`.
     * @param request   Dispatched `Id::request` properties tree.
     * @return Compact `Id::row` tracking tree holding unit metadata.
     */
    jam::Properties makeJobMetadata (int jobId, int rowIndex, const jam::Properties& request) const;

    /**
     * @brief Synthesizes an `Id::result` failure tree carrying `text::Diagnostics::failUnitIndex` when a pipe fails mid-job.
     *
     * @param job  Active `Id::row` metadata tree from `makeJobMetadata()`.
     * @return Failure `Id::result` properties tree ready for `onFinished`.
     */
    jam::Properties makeFailureResult (const jam::Properties& job) const;

    /**
     * @brief Clears `slot` job state, optionally queues retirement, invokes `onFinished`, and arms the idle timer when drained.
     *
     * @param slot          Worker slot completing its active job.
     * @param result        Completed or failed `Id::result` tree.
     * @param shouldRetire  `true` when `slot` disconnected or cancelled and must be replaced.
     */
    void finishSlotJob (Slot& slot, jam::Properties result, bool shouldRetire);

    /**
     * @brief Cancels either the slot matching `rowFilter` or every active slot when `rowFilter` is `std::nullopt`.
     *
     * @param rowFilter  Target unit row index to cancel, or `std::nullopt` to cancel all active slots.
     */
    void cancelSlots (std::optional<int> rowFilter);

    /**
     * @brief Transitions `slot` to `Phase::ready` and transmits any queued `pendingPayload`.
     *
     * @param slot  Worker slot that delivered its initial `Id::indexWorker` handshake.
     */
    void handleSlotHandshake (Slot& slot);

    /**
     * @brief Matches `tree` `Id::id` against `slot.activeJob`, attaches unit metadata, and completes the job.
     *
     * @param slot  Worker slot that delivered `tree`.
     * @param tree  Decoded `Id::result` properties tree from the worker.
     */
    void handleSlotReply (Slot& slot, const jam::Properties& tree);

    /**
     * @brief Decodes `message` from `slot` and routes `Id::indexWorker` handshakes or `Id::result` replies.
     *
     * @param slot     Worker slot whose pipe delivered `message`.
     * @param message  Raw framed `jam::Properties` payload.
     */
    void handleSlotMessage (Slot& slot, const jam::MemoryBlock& message);

    /**
     * @brief Fails any in-flight `slot.activeJob` on unexpected worker exit and schedules `slot` retirement.
     *
     * @param slot  Worker slot whose named pipe closed.
     */
    void handleSlotDisconnected (Slot& slot);

    /**
     * @brief Queues `slot.slotId` in `retiredSlotIds` and triggers async removal on the message thread.
     *
     * @param slot  Worker slot marked for destruction.
     */
    void retireSlot (Slot& slot);

    /** @brief Serializes an `Id::cancel` `jam::Properties` frame for `jobId`. @param jobId Target job identifier. @return Framed message bytes. */
    static jam::MemoryBlock encodeCancel (int jobId);

    /** @brief Upper bound on concurrent live `Slot` processes (`>= 1`). */
    int maxWorkers { 1 };
    /** @brief Counter generating unique `Slot::slotId` values. */
    int nextSlotId { 0 };
    /** @brief Counter generating unique `Id::id` job identifiers across requests. */
    int nextJobId { 0 };
    /** @brief Message-thread callback notified whenever an active job completes or fails. */
    OnJobFinished onFinished;
    /** @brief Live and pending-retirement child worker coordinator slots. */
    jam::Owner<Slot> slots;
    /** @brief Slot IDs scheduled for deferred deletion in `handleAsyncUpdate()`. */
    jam::Array<int> retiredSlotIds;

    JAM_DECLARE_NON_COPYABLE (IndexCoordinator)
};
