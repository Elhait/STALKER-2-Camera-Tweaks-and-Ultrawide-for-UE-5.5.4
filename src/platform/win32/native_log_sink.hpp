#pragma once

#include "native_log_file.hpp"
#include "log_repetition.hpp"
#include <spdlog/sinks/sink.h>
#include <spdlog/pattern_formatter.h>
#include <atomic>
#include <array>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>

namespace platform::win32
{
    // The worker owns the file and formatting. Producers publish to the bounded
    // queue without sharing the worker's file or formatter.
    class NativeLogSink final : public spdlog::sinks::sink
    {
        struct DropCounts {
            std::uint64_t contended{}, full{}, oversized{}, unavailable{}, exception{};
            std::uint64_t Total() const noexcept {
                return contended + full + oversized + unavailable + exception;
            }
        };
        struct Record {
            std::string payload, logger, filename, function;
            spdlog::log_clock::time_point time;
            std::size_t thread{};
            DropCounts droppedBefore{};
            bool flush{};
            int line{};
            spdlog::level::level_enum level{};
        };
        struct State {
            struct Cell {
                std::atomic<std::size_t> sequence{};
                Record record;
            };
            static constexpr std::size_t QueueCapacity = 1024;
            NativeLogFile file;
            std::wstring path;
            std::string context;
            LogRepetition repetition;
            std::array<Cell, QueueCapacity> queue;
            std::atomic<std::size_t> writePosition{};
            std::size_t readPosition{};
            std::atomic<std::shared_ptr<spdlog::formatter>> formatter{
                std::make_shared<spdlog::pattern_formatter>()};
            std::atomic<std::uint64_t> droppedContended{}, droppedFull{},
                droppedOversized{}, droppedUnavailable{}, droppedException{};
            std::atomic<std::uint64_t> submitted{}, completed{};
            std::atomic<unsigned> activeProducers{};
            std::atomic<bool> stopping{};
            std::atomic<bool> failed{};
            HANDLE wake{CreateEventW(nullptr, FALSE, FALSE, nullptr)};
            State() {
                for (std::size_t i = 0; i < QueueCapacity; ++i)
                    queue[i].sequence.store(i, std::memory_order_relaxed);
            }
            ~State() { if (wake) CloseHandle(wake); }
        };
        static constexpr std::size_t Capacity = State::QueueCapacity;
        static constexpr std::size_t MaximumRecordBytes = 16384;
        struct ProducerGuard {
            State& state;
            explicit ProducerGuard(State& value) noexcept : state(value) {
                state.activeProducers.fetch_add(1);
            }
            ~ProducerGuard() { state.activeProducers.fetch_sub(1); }
        };
        static_assert(std::atomic<std::size_t>::is_always_lock_free);
        static_assert(std::is_nothrow_move_assignable_v<Record>);
        static DropCounts TakeDrops(State& state) noexcept
        {
            return {state.droppedContended.exchange(0), state.droppedFull.exchange(0),
                state.droppedOversized.exchange(0), state.droppedUnavailable.exchange(0),
                state.droppedException.exchange(0)};
        }

        enum class QueueResult { Accepted, Full, Contended };
        static QueueResult TryPush(State& state, Record&& record) noexcept
        {
            auto position = state.writePosition.load(std::memory_order_relaxed);
            for (unsigned attempt = 0; attempt < 32; ++attempt) {
                auto& cell = state.queue[position % Capacity];
                const auto sequence = cell.sequence.load(std::memory_order_acquire);
                const auto difference = static_cast<std::intptr_t>(sequence) -
                    static_cast<std::intptr_t>(position);
                if (difference == 0) {
                    if (state.writePosition.compare_exchange_weak(position, position + 1,
                        std::memory_order_relaxed)) {
                        record.droppedBefore = TakeDrops(state);
                        cell.record = std::move(record);
                        state.submitted.fetch_add(1, std::memory_order_relaxed);
                        cell.sequence.store(position + 1, std::memory_order_release);
                        return QueueResult::Accepted;
                    }
                } else if (difference < 0) {
                    return QueueResult::Full;
                } else {
                    position = state.writePosition.load(std::memory_order_relaxed);
                }
            }
            return QueueResult::Contended;
        }
        static bool TryPop(State& state, Record& record) noexcept
        {
            const auto position = state.readPosition;
            auto& cell = state.queue[position % Capacity];
            if (cell.sequence.load(std::memory_order_acquire) != position + 1) return false;
            record = std::move(cell.record);
            cell.sequence.store(position + Capacity, std::memory_order_release);
            state.readPosition = position + 1;
            return true;
        }

        static DWORD WINAPI Run(void* value) noexcept
        {
            std::unique_ptr<std::shared_ptr<State>> owner(
                static_cast<std::shared_ptr<State>*>(value));
            auto state = *owner;
            struct CloseWorkerFile {
                NativeLogFile& file;
                ~CloseWorkerFile() { file.Close(); }
            } closeFile{state->file};
            auto next = GetTickCount64() + 10000;
            try {
                bool opened = false;
                for (unsigned attempt = 0; attempt < 100 && !opened; ++attempt) {
                    opened = state->file.Open(state->path.c_str(), true);
                    if (!opened && GetLastError() == ERROR_BUSY && !state->stopping.load())
                        Sleep(10);
                    else if (!opened) break;
                }
                if (!opened) {
                    state->failed.store(true);
                    OutputDebugStringA("STALKER2CameraTweaks: log open failed.\n");
                    return 1;
                }
                for (;;) {
                    Record record;
                    bool available{};
                    DropCounts dropped{};
                    available = TryPop(*state, record);
                    if (available) dropped = record.droppedBefore;
                    else if (state->readPosition ==
                        state->writePosition.load(std::memory_order_acquire))
                        dropped = TakeDrops(*state);
                    if (dropped.Total()) {
                        std::string boundary;
                        state->repetition.Finish(boundary);
                        if (!boundary.empty()) boundary.insert(0, state->context);
                        boundary += state->context + "LOG_RECORDS_DROPPED count=" + std::to_string(dropped.Total()) +
                            " contended=" + std::to_string(dropped.contended) +
                            " full=" + std::to_string(dropped.full) +
                            " oversized=" + std::to_string(dropped.oversized) +
                            " unavailable=" + std::to_string(dropped.unavailable) +
                            " exception=" + std::to_string(dropped.exception) + "\r\n";
                        if (!state->file.Write(boundary)) {
                            state->failed.store(true);
                            OutputDebugStringA("STALKER2CameraTweaks: log drop report write failed.\n");
                            return 1;
                        }
                    }
                    if (available) {
                        if (record.flush) {
                            std::string output;
                            state->repetition.Publish(output);
                            if (!output.empty()) output.insert(0, state->context);
                            if (!output.empty() && !state->file.Write(output)) {
                                state->failed.store(true);
                                OutputDebugStringA("STALKER2CameraTweaks: log summary write failed.\n");
                                return 1;
                            }
                            state->completed.fetch_add(1);
                            continue;
                        }
                        spdlog::details::log_msg message(record.time,
                            {record.filename.empty() ? nullptr : record.filename.c_str(),
                             record.line, record.function.empty() ? nullptr : record.function.c_str()},
                            record.logger, record.level, record.payload);
                        message.thread_id = record.thread;
                        auto formatter = state->formatter.load();
                        spdlog::memory_buf_t formatted;
                        formatter->format(message, formatted);
                        std::string key = record.payload;
                        key.push_back('\0'); key += record.logger;
                        key.push_back('\0'); key += record.filename;
                        key.push_back('\0'); key += record.function;
                        key += ':' + std::to_string(record.line);
                        key += ':' + std::to_string(static_cast<int>(record.level));
                        std::string output;
                        state->repetition.Observe(key, record.thread,
                            std::chrono::duration_cast<std::chrono::milliseconds>(
                                record.time.time_since_epoch()).count(),
                            {formatted.data(), formatted.size()}, output);
                        if (output.rfind("LOG_REPEAT ", 0) == 0)
                            output.insert(0, state->context);
                        if (!output.empty() && !state->file.Write(output)) {
                            state->failed.store(true);
                            OutputDebugStringA("STALKER2CameraTweaks: log write failed.\n");
                            return 1;
                        }
                        state->completed.fetch_add(1);
                    }
                    const auto now = GetTickCount64();
                    if (now >= next || (!available && state->stopping.load())) {
                        std::string output;
                        state->repetition.Publish(output);
                        if (!output.empty()) output.insert(0, state->context);
                        if (!output.empty() && !state->file.Write(output)) {
                            state->failed.store(true);
                            OutputDebugStringA("STALKER2CameraTweaks: log summary write failed.\n");
                            return 1;
                        }
                        next = now + 10000;
                    }
                    if (!available) {
                        if (state->stopping.load() &&
                            state->activeProducers.load() == 0 &&
                            state->readPosition == state->writePosition.load(std::memory_order_acquire)) break;
                        WaitForSingleObject(state->wake, 100);
                    }
                }
            } catch (...) {
                state->failed.store(true);
                OutputDebugStringA("STALKER2CameraTweaks: log worker failed.\n");
            }
            return 0;
        }

    public:
        explicit NativeLogSink(const wchar_t* path) : state_(std::make_shared<State>())
        {
            if (!state_->wake) throw spdlog::spdlog_ex("Native log event failed", GetLastError());
            state_->path = path;
            const std::wstring_view name(path);
            const char* source = name.ends_with(L"STALKER2CameraTweaksOverlay.log") ? "overlay" :
                name.ends_with(L"STALKER2CameraTweaksStartup.log") ? "startup" : "runtime";
            state_->context = "[pid=" + std::to_string(GetCurrentProcessId()) +
                " source=" + source + "] ";
            auto owner = std::make_unique<std::shared_ptr<State>>(state_);
            thread_ = CreateThread(nullptr, 0, &Run, owner.get(), 0, nullptr);
            if (!thread_) throw spdlog::spdlog_ex("Native log worker failed", GetLastError());
            owner.release();
        }
        ~NativeLogSink() override
        {
            StopAsync();
            // The worker retains State and the file until its own exit. Never
            // wait for disk here or free memory the worker may still use.
            if (thread_) CloseHandle(thread_);
        }
        void StopAsync() noexcept
        {
            state_->stopping.store(true);
            SetEvent(state_->wake);
        }
        void log(const spdlog::details::log_msg& message) override
        {
            ProducerGuard producer(*state_);
            try {
                if (state_->stopping.load() || state_->failed.load()) {
                    state_->droppedUnavailable.fetch_add(1); return;
                }
                if (message.payload.size() > MaximumRecordBytes) {
                    state_->droppedOversized.fetch_add(1); SetEvent(state_->wake); return;
                }
                Record record;
                record.payload.assign(message.payload.data(), message.payload.size());
                record.logger.assign(message.logger_name.data(), message.logger_name.size());
                if (message.source.filename) record.filename = message.source.filename;
                if (message.source.funcname) record.function = message.source.funcname;
                record.line = message.source.line; record.level = message.level;
                record.thread = message.thread_id; record.time = message.time;
                const auto result = TryPush(*state_, std::move(record));
                if (result == QueueResult::Contended) {
                    state_->droppedContended.fetch_add(1); SetEvent(state_->wake); return;
                }
                if (result == QueueResult::Full) {
                    state_->droppedFull.fetch_add(1); SetEvent(state_->wake); return;
                }
                SetEvent(state_->wake);
            } catch (...) {
                state_->droppedException.fetch_add(1);
                SetEvent(state_->wake);
            }
        }
        void flush() override
        {
            ProducerGuard producer(*state_);
            try {
                if (state_->stopping.load()) return;
                Record record;
                record.flush = true;
                if (TryPush(*state_, std::move(record)) != QueueResult::Accepted) return;
                SetEvent(state_->wake);
            } catch (...) {}
        }
        bool DrainForTesting(DWORD timeout) noexcept
        {
            const auto target = state_->submitted.load();
            const auto until = GetTickCount64() + timeout;
            while (state_->completed.load() < target && !state_->failed.load() &&
                GetTickCount64() < until) Sleep(1);
            return state_->completed.load() >= target;
        }
        bool StopForTesting(DWORD timeout) noexcept
        {
            StopAsync();
            return thread_ && WaitForSingleObject(thread_, timeout) == WAIT_OBJECT_0;
        }
        void set_pattern(const std::string& pattern) override
        {
            set_formatter(std::make_unique<spdlog::pattern_formatter>(pattern));
        }
        void set_formatter(std::unique_ptr<spdlog::formatter> formatter) override
        {
            state_->formatter.store(std::shared_ptr<spdlog::formatter>(std::move(formatter)));
        }
    private:
        std::shared_ptr<State> state_;
        HANDLE thread_{};
    };
}
