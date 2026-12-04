#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <type_traits>

namespace diagnostics
{
    enum class CameraStateWriterEventKind : std::uint8_t
    {
        Before,
        Decision,
        PostStore,
        PostStoreUnavailable,
        PostProcess,
        PostProcessUnavailable,
    };

    enum class CameraStatePostStoreStatus : std::uint8_t
    {
        Unavailable,
        MatchedAtCorrelatedSite,
        DifferentAtCorrelatedSite,
        IdentityMismatch,
    };

    enum class CameraPostProcessBranch : std::uint8_t
    {
        Unavailable,
        Inactive,
        Active,
        UnorderedActive,
    };

    struct CameraStateWriterEvent
    {
        std::uint64_t eventSequence{};
        std::uint64_t writerTransactionId{};
        std::uint64_t observationUnixMilliseconds{};
        std::uint64_t lifecycleGeneration{};
        std::uint64_t gameplaySettingsEpoch{};
        std::uint64_t cinematicSettingsEpoch{};
        std::uint64_t dialogueSettingsEpoch{};
        std::uintptr_t receiver{};
        std::uintptr_t outputObject{};
        std::uintptr_t fovFieldAddress{};
        std::uint32_t threadId{};
        float inputFov{};
        float plannedAfter{};
        float actualAfter{};
        float previousFieldValue{};
        float writerAspect{};
        float policyAspect{};
        float postProcessInputFov{};
        float postProcessOutputFov{};
        float postProcessNativeCameraFov{};
        float postProcessWriterInputFov{};
        float postProcessModifier{};
        float postProcessWriterFallbackDelta{};
        float postProcessSmoothingBefore{};
        float postProcessSmoothingAfter{};
        std::uint8_t flags{};
        std::uint8_t writerSiteId{};
        std::uint8_t kind{};
        std::uint8_t coordinator{};
        std::uint8_t writerContext{};
        std::uint8_t gameplayMode{};
        std::uint8_t dialoguePolicy{};
        std::uint8_t cinematicAction{};
        std::uint8_t continuation{};
        std::uint8_t disposition{};
        std::uint8_t postStoreStatus{};
        std::uint8_t postProcessBranch{};
        std::uint8_t postProcessWriterBranchFlags{};
        const char* decisionReason{};
        const char* postProcessCorrelation{};
        bool decisionAvailable{};
        bool mutateFov{};
        bool previousFieldValid{};
        bool actualAfterValid{};
        bool writerAspectValid{};
        bool policyAspectValid{};
        bool flagsValid{};
        bool postProcessInputValid{};
        bool postProcessOutputValid{};
        bool postProcessNativeCameraFovValid{};
        bool postProcessWriterInputValid{};
        bool postProcessModifierValid{};
        bool postProcessWriterFallbackDeltaValid{};
        bool postProcessWriterBranchFlagsValid{};
        bool postProcessSmoothingBeforeValid{};
        bool postProcessSmoothingAfterValid{};
    };

    inline bool SameCameraStateWriterPayload(
        const CameraStateWriterEvent& left,
        const CameraStateWriterEvent& right) noexcept
    {
        const auto sameFloat = [](float a, float b) noexcept {
            return std::memcmp(&a, &b, sizeof(float)) == 0;
        };
        const auto sameText = [](const char* a, const char* b) noexcept {
            return a == b || (a && b && std::strcmp(a, b) == 0);
        };
        return left.lifecycleGeneration == right.lifecycleGeneration &&
            left.gameplaySettingsEpoch == right.gameplaySettingsEpoch &&
            left.cinematicSettingsEpoch == right.cinematicSettingsEpoch &&
            left.dialogueSettingsEpoch == right.dialogueSettingsEpoch &&
            left.receiver == right.receiver && left.outputObject == right.outputObject &&
            left.fovFieldAddress == right.fovFieldAddress && left.threadId == right.threadId &&
            sameFloat(left.inputFov, right.inputFov) &&
            sameFloat(left.plannedAfter, right.plannedAfter) &&
            sameFloat(left.actualAfter, right.actualAfter) &&
            sameFloat(left.previousFieldValue, right.previousFieldValue) &&
            sameFloat(left.writerAspect, right.writerAspect) &&
            sameFloat(left.policyAspect, right.policyAspect) &&
            sameFloat(left.postProcessInputFov, right.postProcessInputFov) &&
            sameFloat(left.postProcessOutputFov, right.postProcessOutputFov) &&
            sameFloat(left.postProcessNativeCameraFov, right.postProcessNativeCameraFov) &&
            sameFloat(left.postProcessWriterInputFov, right.postProcessWriterInputFov) &&
            sameFloat(left.postProcessModifier, right.postProcessModifier) &&
            sameFloat(left.postProcessWriterFallbackDelta, right.postProcessWriterFallbackDelta) &&
            sameFloat(left.postProcessSmoothingBefore, right.postProcessSmoothingBefore) &&
            sameFloat(left.postProcessSmoothingAfter, right.postProcessSmoothingAfter) &&
            left.flags == right.flags && left.writerSiteId == right.writerSiteId &&
            left.kind == right.kind && left.coordinator == right.coordinator &&
            left.writerContext == right.writerContext && left.gameplayMode == right.gameplayMode &&
            left.dialoguePolicy == right.dialoguePolicy &&
            left.cinematicAction == right.cinematicAction &&
            left.continuation == right.continuation && left.disposition == right.disposition &&
            left.postStoreStatus == right.postStoreStatus &&
            left.postProcessBranch == right.postProcessBranch &&
            left.postProcessWriterBranchFlags == right.postProcessWriterBranchFlags &&
            sameText(left.decisionReason, right.decisionReason) &&
            sameText(left.postProcessCorrelation, right.postProcessCorrelation) &&
            left.decisionAvailable == right.decisionAvailable &&
            left.mutateFov == right.mutateFov &&
            left.previousFieldValid == right.previousFieldValid &&
            left.actualAfterValid == right.actualAfterValid &&
            left.writerAspectValid == right.writerAspectValid &&
            left.policyAspectValid == right.policyAspectValid &&
            left.flagsValid == right.flagsValid &&
            left.postProcessInputValid == right.postProcessInputValid &&
            left.postProcessOutputValid == right.postProcessOutputValid &&
            left.postProcessNativeCameraFovValid == right.postProcessNativeCameraFovValid &&
            left.postProcessWriterInputValid == right.postProcessWriterInputValid &&
            left.postProcessModifierValid == right.postProcessModifierValid &&
            left.postProcessWriterFallbackDeltaValid == right.postProcessWriterFallbackDeltaValid &&
            left.postProcessWriterBranchFlagsValid == right.postProcessWriterBranchFlagsValid &&
            left.postProcessSmoothingBeforeValid == right.postProcessSmoothingBeforeValid &&
            left.postProcessSmoothingAfterValid == right.postProcessSmoothingAfterValid;
    }

    struct CameraStateWriterEventRun
    {
        CameraStateWriterEvent first{};
        CameraStateWriterEvent last{};
        std::uint64_t count{};
        std::uint64_t reported{};
    };

    enum class CameraStateWriterRunUpdate : std::uint8_t
    {
        Started,
        Coalesced,
        Replaced,
    };

    // Adjacent identical post-process transactions can be represented by one
    // record plus their exact sequence/id range. Any payload change ends the run.
    class CameraStateWriterLogCoalescer
    {
    public:
        CameraStateWriterRunUpdate Observe(const CameraStateWriterEvent& event,
            CameraStateWriterEventRun& completed) noexcept
        {
            completed = {};
            if (!run_.count) {
                run_ = {event, event, 1};
                return CameraStateWriterRunUpdate::Started;
            }
            if (SameCameraStateWriterPayload(run_.first, event)) {
                run_.last = event;
                ++run_.count;
                return CameraStateWriterRunUpdate::Coalesced;
            }
            completed = run_;
            run_ = {event, event, 1};
            return CameraStateWriterRunUpdate::Replaced;
        }

        bool Flush(CameraStateWriterEventRun& completed) noexcept
        {
            if (!run_.count) return false;
            completed = run_;
            run_ = {};
            return true;
        }

        // Publish a checkpoint without ending the logical run.
        bool Publish(CameraStateWriterEventRun& completed) noexcept
        {
            if (!run_.count || run_.reported == run_.count) return false;
            completed = run_;
            run_.reported = run_.count;
            return true;
        }

    private:
        CameraStateWriterEventRun run_{};
    };

    struct CameraStateWriterLogCounters
    {
        std::uint64_t accepted{};
        std::uint64_t droppedFull{};
        std::uint64_t droppedContended{};
    };

    // Multiple bounded producers; each queue has exactly one draining worker.
    template<std::size_t Capacity, typename Event = CameraStateWriterEvent>
    class CameraStateWriterLogQueue
    {
        static_assert(Capacity >= 2);
        static_assert(std::atomic<std::size_t>::is_always_lock_free);
        static_assert(std::is_nothrow_copy_assignable_v<Event>);
        struct Cell {
            std::atomic<std::size_t> sequence{};
            Event event{};
        };
    public:
        CameraStateWriterLogQueue() noexcept
        {
            for (std::size_t i = 0; i < Capacity; ++i)
                entries_[i].sequence.store(i, std::memory_order_relaxed);
        }
        bool TryPush(Event event) noexcept
        {
            auto position = writePosition_.load(std::memory_order_relaxed);
            for (unsigned attempt = 0; attempt < 32; ++attempt) {
                auto& cell = entries_[position % Capacity];
                const auto sequence = cell.sequence.load(std::memory_order_acquire);
                const auto difference = static_cast<std::intptr_t>(sequence) -
                    static_cast<std::intptr_t>(position);
                if (difference == 0) {
                    if (writePosition_.compare_exchange_weak(position, position + 1,
                        std::memory_order_relaxed)) {
                        event.eventSequence = position + 1;
                        cell.event = event;
                        accepted_.fetch_add(1, std::memory_order_relaxed);
                        cell.sequence.store(position + 1, std::memory_order_release);
                        return true;
                    }
                } else if (difference < 0) {
                    droppedFull_.fetch_add(1, std::memory_order_relaxed);
                    return false;
                } else {
                    position = writePosition_.load(std::memory_order_relaxed);
                }
            }
            droppedContended_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }

        bool TryPop(Event& event) noexcept
        {
            const auto position = readPosition_.load(std::memory_order_relaxed);
            auto& cell = entries_[position % Capacity];
            if (cell.sequence.load(std::memory_order_acquire) != position + 1) return false;
            event = cell.event;
            cell.sequence.store(position + Capacity, std::memory_order_release);
            readPosition_.store(position + 1, std::memory_order_release);
            return true;
        }

        CameraStateWriterLogCounters Counters() const noexcept
        {
            return {accepted_.load(std::memory_order_relaxed),
                droppedFull_.load(std::memory_order_relaxed),
                droppedContended_.load(std::memory_order_relaxed)};
        }

        std::size_t Pending() const noexcept
        {
            const auto read = readPosition_.load(std::memory_order_acquire);
            const auto write = writePosition_.load(std::memory_order_acquire);
            return write - read;
        }

    private:
        std::array<Cell, Capacity> entries_{};
        std::atomic<std::size_t> writePosition_{};
        std::atomic<std::size_t> readPosition_{};
        std::atomic<std::uint64_t> accepted_{};
        std::atomic<std::uint64_t> droppedFull_{};
        std::atomic<std::uint64_t> droppedContended_{};
    };

    inline const char* CameraStateWriterEventKindName(
        CameraStateWriterEventKind value) noexcept
    {
        switch (value) {
        case CameraStateWriterEventKind::Before: return "BEFORE";
        case CameraStateWriterEventKind::Decision: return "DECISION";
        case CameraStateWriterEventKind::PostStore: return "POST_STORE";
        case CameraStateWriterEventKind::PostStoreUnavailable: return "POST_STORE_UNAVAILABLE";
        case CameraStateWriterEventKind::PostProcess: return "POST_PROCESS";
        case CameraStateWriterEventKind::PostProcessUnavailable:
            return "POST_PROCESS_UNAVAILABLE";
        }
        return "UNKNOWN";
    }

    inline const char* CameraPostProcessBranchName(
        CameraPostProcessBranch value) noexcept
    {
        switch (value) {
        case CameraPostProcessBranch::Unavailable: return "Unavailable";
        case CameraPostProcessBranch::Inactive: return "Inactive";
        case CameraPostProcessBranch::Active: return "Active";
        case CameraPostProcessBranch::UnorderedActive: return "UnorderedActive";
        }
        return "Unknown";
    }

    inline const char* CameraStatePostStoreStatusName(
        CameraStatePostStoreStatus value) noexcept
    {
        switch (value) {
        case CameraStatePostStoreStatus::Unavailable: return "Unavailable";
        case CameraStatePostStoreStatus::MatchedAtCorrelatedSite:
            return "MatchedAtCorrelatedSite";
        case CameraStatePostStoreStatus::DifferentAtCorrelatedSite:
            return "DifferentAtCorrelatedSite";
        case CameraStatePostStoreStatus::IdentityMismatch: return "IdentityMismatch";
        }
        return "Unknown";
    }
}
