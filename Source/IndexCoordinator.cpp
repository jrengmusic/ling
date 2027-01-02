#include "IndexCoordinator.h"
#include "Client.h"

IndexCoordinator::Slot::Slot (IndexCoordinator& ownerToUse, int slotIdToUse)
    : slotId { slotIdToUse }
    , owner { ownerToUse }
{
}

void IndexCoordinator::Slot::handleMessageFromWorker (const jam::MemoryBlock& message)
{
    owner.handleSlotMessage (*this, message);
}

void IndexCoordinator::Slot::handleConnectionLost()
{
    owner.handleSlotDisconnected (*this);
}

IndexCoordinator::IndexCoordinator (int maxWorkersToUse, OnJobFinished onFinishedToUse)
    : maxWorkers { jam::Utilities::findMaximum (1, maxWorkersToUse) }
    , onFinished { std::move (onFinishedToUse) }
{
}

IndexCoordinator::~IndexCoordinator()
{
    stop();
}

bool IndexCoordinator::canStartJob() const noexcept
{
    return findIdleReadySlot() != nullptr or findIdleConnectingSlot() != nullptr or getNumLiveSlots() < maxWorkers;
}

int IndexCoordinator::getNumActiveJobs() const noexcept
{
    int numActiveJobs { 0 };

    for (const auto& slot : slots)
        if (not retiredSlotIds.contains (slot->slotId) and slot->activeJob.isValid())
            ++numActiveJobs;

    return numActiveJobs;
}

int IndexCoordinator::getNumLiveSlots() const noexcept
{
    int numLiveSlots { 0 };

    for (const auto& slot : slots)
        if (not retiredSlotIds.contains (slot->slotId))
            ++numLiveSlots;

    return numLiveSlots;
}

bool IndexCoordinator::hasActiveJob (int rowIndex) const noexcept
{
    for (const auto& slot : slots)
        if (not retiredSlotIds.contains (slot->slotId) and slot->activeJob.isValid() and jam::PropertyConvert::toInt (slot->activeJob.getProperty (Id::row)) == rowIndex)
            return true;

    return false;
}

IndexCoordinator::Slot* IndexCoordinator::findIdleReadySlot() const noexcept
{
    for (const auto& slot : slots)
        if (not retiredSlotIds.contains (slot->slotId) and slot->phase == Slot::Phase::ready and not slot->activeJob.isValid())
            return slot.get();

    return nullptr;
}

IndexCoordinator::Slot* IndexCoordinator::findIdleConnectingSlot() const noexcept
{
    for (const auto& slot : slots)
        if (not retiredSlotIds.contains (slot->slotId) and slot->phase == Slot::Phase::connecting and not slot->activeJob.isValid())
            return slot.get();

    return nullptr;
}

jam::Properties IndexCoordinator::makeJobMetadata (int jobId, int rowIndex, const jam::Properties& request) const
{
    jam::Properties metadata { jam::Identifier::toType (Id::row) };
    const auto languageInfo { request.getChildWithName (jam::Identifier::toType (Id::language)) };

    metadata.setProperty (Id::id, jobId);
    metadata.setProperty (Id::row, rowIndex);
    metadata.setProperty (Id::path, request.getProperty (Id::path));
    metadata.setProperty (Id::family, request.getProperty (Id::family));
    metadata.setProperty (Id::hash, languageInfo.getProperty (Id::hash));
    return metadata;
}

jam::Properties IndexCoordinator::makeFailureResult (const jam::Properties& job) const
{
    jam::Properties result { jam::Identifier::toType (Id::result) };
    jam::Properties languageInfo { jam::Identifier::toType (Id::language) };
    languageInfo.setProperty (Id::hash, job.getProperty (Id::hash));
    result.setProperty (Id::id, job.getProperty (Id::id));
    result.setProperty (Id::row, job.getProperty (Id::row));
    result.setProperty (Id::path, job.getProperty (Id::path));
    result.setProperty (Id::family, job.getProperty (Id::family));
    result.setProperty (Id::message, jam::String { text::Diagnostics::failUnitIndex });
    result.appendChild (languageInfo);
    return result;
}

IndexCoordinator::Slot* IndexCoordinator::launchSlot()
{
    auto candidate { std::make_unique<Slot> (*this, ++nextSlotId) };
    const auto executable { jam::File::getSpecialLocation (jam::File::SpecialLocationType::currentExecutableFile) };

    if (candidate->launchWorkerProcess (executable, Id::indexWorker.toString()))
    {
        auto* launched { candidate.get() };
        slots.add (std::move (candidate));
        return launched;
    }

    return nullptr;
}

bool IndexCoordinator::startJob (int rowIndex, const jam::Properties& request)
{
    stopTimer();

    auto payloadTree (request);
    const auto jobId { ++nextJobId };
    payloadTree.setProperty (Id::id, jobId);
    auto payload { Client::getMessageData (payloadTree) };

    if (auto* targetSlot { findIdleReadySlot() }; targetSlot != nullptr)
    {
        targetSlot->pendingWarmup.reset();
        targetSlot->activeJob = makeJobMetadata (jobId, rowIndex, payloadTree);

        if (not targetSlot->sendMessageToWorker (payload))
        {
            targetSlot->activeJob = {};
            retireSlot (*targetSlot);
            return false;
        }

        return true;
    }

    if (auto* connectingSlot { findIdleConnectingSlot() }; connectingSlot != nullptr)
    {
        connectingSlot->pendingWarmup.reset();
        connectingSlot->activeJob = makeJobMetadata (jobId, rowIndex, payloadTree);
        connectingSlot->pendingPayload = std::move (payload);
        return true;
    }

    if (getNumLiveSlots() < maxWorkers)
    {
        if (auto* launched { launchSlot() }; launched != nullptr)
        {
            launched->activeJob = makeJobMetadata (jobId, rowIndex, payloadTree);
            launched->pendingPayload = std::move (payload);
            return true;
        }
    }

    return false;
}

void IndexCoordinator::prepareWorkers (int numWorkers, const jam::Properties& languageRequest)
{
    const int targetWorkers { jam::Utilities::clip (numWorkers, 0, maxWorkers) };

    if (getNumLiveSlots() < targetWorkers)
    {
        stopTimer();

        const auto warmupPayload { Client::getMessageData (languageRequest) };

        while (getNumLiveSlots() < targetWorkers)
        {
            auto* launched { launchSlot() };

            if (launched == nullptr)
                break;

            launched->pendingWarmup.emplace (warmupPayload.getData(), warmupPayload.getSize());
        }

        if (getNumActiveJobs() == 0 and getNumLiveSlots() > 0)
            startTimer (workerIdleTimeoutMs);
    }
}

void IndexCoordinator::cancelRow (int rowIndex)
{
    cancelSlots (rowIndex);
}

void IndexCoordinator::cancelAllJobs()
{
    cancelSlots (std::nullopt);
}

void IndexCoordinator::stop()
{
    stopTimer();
    cancelPendingUpdate();
    onFinished = {};
    retiredSlotIds.clear();
    slots.clear();
}

void IndexCoordinator::cancelSlots (std::optional<int> rowFilter)
{
    for (const auto& slot : slots)
    {
        const bool isLive { not retiredSlotIds.contains (slot->slotId) and slot->activeJob.isValid() };
        const bool isMatch { not rowFilter.has_value() or jam::PropertyConvert::toInt (slot->activeJob.getProperty (Id::row)) == *rowFilter };

        if (isLive and isMatch)
        {
            if (slot->phase == Slot::Phase::connecting)
            {
                slot->activeJob = {};
                slot->pendingPayload.reset();
                slot->pendingWarmup.reset();
                retireSlot (*slot);
            }
            else
            {
                jam::Utilities::ignoreUnused (slot->sendMessageToWorker (encodeCancel (jam::PropertyConvert::toInt (slot->activeJob.getProperty (Id::id)))));
            }
        }
    }

    if (getNumActiveJobs() == 0)
        startTimer (workerIdleTimeoutMs);
}

void IndexCoordinator::finishSlotJob (Slot& slot, jam::Properties result, bool shouldRetire)
{
    slot.activeJob = {};
    slot.pendingPayload.reset();
    slot.pendingWarmup.reset();

    if (shouldRetire)
        retireSlot (slot);

    if (onFinished)
        onFinished (result);

    if (getNumActiveJobs() == 0)
        startTimer (workerIdleTimeoutMs);
}

void IndexCoordinator::timerCallback()
{
    stopTimer();

    if (getNumActiveJobs() == 0)
    {
        retiredSlotIds.clear();
        slots.clear();
    }
}

void IndexCoordinator::handleAsyncUpdate()
{
    for (const auto retiredId : retiredSlotIds)
    {
        for (int index { 0 }; index < slots.size(); ++index)
        {
            if (slots.at (static_cast<size_t> (index))->slotId == retiredId)
            {
                slots.remove (index);
                break;
            }
        }
    }

    retiredSlotIds.clear();
}

void IndexCoordinator::handleSlotHandshake (Slot& slot)
{
    slot.phase = Slot::Phase::ready;

    if (slot.pendingPayload.has_value())
    {
        slot.pendingWarmup.reset();
        auto payload (std::move (*slot.pendingPayload));
        slot.pendingPayload.reset();

        if (not slot.sendMessageToWorker (payload) and slot.activeJob.isValid())
            finishSlotJob (slot, makeFailureResult (slot.activeJob), true);
    }
    else if (slot.pendingWarmup.has_value())
    {
        auto warmup (std::move (*slot.pendingWarmup));
        slot.pendingWarmup.reset();

        if (not slot.sendMessageToWorker (warmup))
            retireSlot (slot);
    }
}

void IndexCoordinator::handleSlotReply (Slot& slot, const jam::Properties& tree)
{
    if (slot.activeJob.isValid())
    {
        const auto jobId { jam::PropertyConvert::toInt (slot.activeJob.getProperty (Id::id)) };

        if (jam::PropertyConvert::toInt (tree.getProperty (Id::id)) == jobId)
        {
            auto result { tree };
            jam::Properties languageInfo { jam::Identifier::toType (Id::language) };
            languageInfo.setProperty (Id::hash, slot.activeJob.getProperty (Id::hash));
            result.setProperty (Id::row, slot.activeJob.getProperty (Id::row));
            result.setProperty (Id::family, slot.activeJob.getProperty (Id::family));
            result.setProperty (Id::path, slot.activeJob.getProperty (Id::path));
            result.appendChild (languageInfo);
            finishSlotJob (slot, std::move (result), false);
        }
    }
}

void IndexCoordinator::handleSlotMessage (Slot& slot, const jam::MemoryBlock& message)
{
    const auto tree { jam::Properties::readFromData (message.getData(), message.getSize()) };

    if (tree.hasType (jam::Identifier::toType (Id::indexWorker)))
        handleSlotHandshake (slot);
    else
        handleSlotReply (slot, tree);
}

void IndexCoordinator::handleSlotDisconnected (Slot& slot)
{
    if (slot.activeJob.isValid())
        finishSlotJob (slot, makeFailureResult (slot.activeJob), true);
    else
        retireSlot (slot);
}

void IndexCoordinator::retireSlot (Slot& slot)
{
    retiredSlotIds.addIfNotAlreadyThere (slot.slotId);
    triggerAsyncUpdate();
}

jam::MemoryBlock IndexCoordinator::encodeCancel (int jobId)
{
    jam::Properties tree { jam::Identifier::toType (Id::cancel) };
    tree.setProperty (Id::id, jobId);
    return Client::getMessageData (tree);
}
