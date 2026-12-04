#include "../../src/plugin/worker_lifecycle.hpp"
#include "../../src/platform/process_lifetime.hpp"
BOOL WINAPI TestNativeFileWrite(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
#define NATIVE_FILE_TEST_WRITE TestNativeFileWrite
#include "../../src/platform/win32/native_log_sink.hpp"
#undef NATIVE_FILE_TEST_WRITE
#include <spdlog/logger.h>
#define OVERLAY_STARTUP_JOURNAL
#include "../../src/diagnostics/startup_journal.hpp"
#undef OVERLAY_STARTUP_JOURNAL
#include "../../src/diagnostics/cinematic_consumer_observation.hpp"

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <sstream>
#include <thread>
#include <type_traits>
#include <vector>

namespace {
    std::atomic<unsigned> writeFaultPhase{};
    std::atomic<unsigned> nativeWriteCalls{};
    std::atomic<bool> blockLogWrite{};
    HANDLE blockedLogEntered{};
    HANDLE releaseLogWrite{};
}

BOOL WINAPI TestNativeFileWrite(HANDLE file, LPCVOID data, DWORD size,
    LPDWORD written, LPOVERLAPPED overlapped)
{
    nativeWriteCalls.fetch_add(1);
    if (blockLogWrite.load()) {
        SetEvent(blockedLogEntered);
        WaitForSingleObject(releaseLogWrite, 5000);
    }
    if (writeFaultPhase.load() == 1) {
        writeFaultPhase.store(2);
        return WriteFile(file, data, (std::min)(size, DWORD{8}), written, overlapped);
    }
    if (writeFaultPhase.load() == 2) {
        writeFaultPhase.store(0);
        *written = 0;
        SetLastError(ERROR_WRITE_FAULT);
        return FALSE;
    }
    return WriteFile(file, data, size, written, overlapped);
}

namespace
{
    bool TestStartupJournalTerminalStop()
    {
        namespace journal = diagnostics::startup_journal;
        journal::ProcessAttach(GetModuleHandleW(nullptr));
        journal::logger = std::make_shared<spdlog::logger>("startup-stop-fixture");
        journal::Stop();
        journal::Mark("LATE_OVERLAY_FINALIZATION");
        journal::Flush();
        const bool stopped = !journal::logger;
        journal::Stop();
        std::printf("startup_journal_terminal_stop=%s\n", stopped ? "PASS" : "FAIL");
        return stopped;
    }

    bool TestU2CaptureOwnership()
    {
        diagnostics::ManualU2Controls capture;
        const DWORD pid = GetCurrentProcessId();
        const auto name = L"Local\\STALKER2CameraTweaks.U2Control." + std::to_wstring(pid);
        const HANDLE foreign = CreateEventW(nullptr, FALSE, TRUE, name.c_str());
        if (!foreign) return false;
        const bool collisionIsolated = !capture.Initialize(pid) && capture.Consume() == 0 &&
            WaitForSingleObject(foreign, 0) == WAIT_OBJECT_0;
        CloseHandle(foreign);
        if (!capture.Initialize(pid)) return false;
        const HANDLE signal = OpenEventW(EVENT_MODIFY_STATE, FALSE, name.c_str());
        if (!signal) return false;
        bool ok = collisionIsolated && capture.Consume() == 0;
        ok &= SetEvent(signal) && capture.Consume() == 1 && capture.Consume() == 0;
        ok &= SetEvent(signal) && capture.Consume() == 2;
        CloseHandle(signal);
        capture.Close();
        ok &= capture.Consume() == 0;
        std::printf("u2_capture_owned_publication=%s\n", ok ? "PASS" : "FAIL");
        return ok;
    }

    bool CanOpenLogExclusively(const std::filesystem::path& path)
    {
        const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        return CloseHandle(file) != FALSE;
    }

    bool TestWorkerReleasesFileOnExit(const std::filesystem::path& directory)
    {
        const auto path = directory / L"worker-file-release.log";
        bool ok = false;
        {
            auto sink = std::make_shared<platform::win32::NativeLogSink>(path.c_str());
            spdlog::logger logger("worker-file-release", sink);
            logger.info("before-stop");
            ok = sink->DrainForTesting(3000) && sink->StopForTesting(3000) &&
                CanOpenLogExclusively(path);
        }
        const bool removed = DeleteFileW(path.c_str()) != FALSE;
        std::printf("async_log_worker_closes_file=%s\n", ok && removed ? "PASS" : "FAIL");
        return ok && removed;
    }

    bool TestStartupLogBurst(const std::filesystem::path& base)
    {
        const auto directory = base / L"startup-burst";
        if (!CreateDirectoryW(directory.c_str(), nullptr)) return false;
        const wchar_t* names[]{L"STALKER2CameraTweaks.log",
            L"STALKER2CameraTweaksOverlay.log", L"STALKER2CameraTweaksStartup.log"};
        std::array<std::shared_ptr<platform::win32::NativeLogSink>, 3> sinks;
        std::array<std::shared_ptr<spdlog::logger>, 3> loggers;
        for (unsigned i = 0; i < 3; ++i) {
            sinks[i] = std::make_shared<platform::win32::NativeLogSink>((directory / names[i]).c_str());
            loggers[i] = std::make_shared<spdlog::logger>("startup-burst", sinks[i]);
            loggers[i]->set_pattern("%v");
        }
        std::vector<std::thread> producers;
        for (unsigned channel = 0; channel < 3; ++channel)
            for (unsigned producer = 0; producer < 4; ++producer)
                producers.emplace_back([&, channel, producer] {
                    for (unsigned n = 0; n < 100; ++n)
                        loggers[channel]->info("INIT channel={} producer={} item={}", channel, producer, n);
                });
        for (auto& producer : producers) producer.join();
        bool ok = true;
        for (auto& sink : sinks) ok = sink->StopForTesting(5000) && ok;
        loggers = {};
        sinks = {};
        for (const auto* name : names) {
            std::string text;
            const bool read = platform::win32::ReadNativeFile((directory / name).c_str(), text);
            const auto lines = std::count(text.begin(), text.end(), '\n');
            ok = read && lines == 400 && text.find("LOG_RECORDS_DROPPED") == std::string::npos && ok;
            ok = DeleteFileW((directory / name).c_str()) != FALSE && ok;
        }
        ok = RemoveDirectoryW(directory.c_str()) != FALSE && ok;
        std::printf("async_log_concurrent_startup_no_drops=%s\n", ok ? "PASS" : "FAIL");
        return ok;
    }

    bool TestAsyncLogIsolation(const std::filesystem::path& directory)
    {
        const auto path = directory / L"async-isolation.log";
        blockedLogEntered = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        releaseLogWrite = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!blockedLogEntered || !releaseLogWrite) return false;
        bool result{};
        {
            auto sink = std::make_shared<platform::win32::NativeLogSink>(path.c_str());
            auto logger = std::make_unique<spdlog::logger>("async-isolation", sink);
            logger->set_pattern("%v");
            blockLogWrite.store(true);
            logger->info("held-write");
            const bool entered = WaitForSingleObject(blockedLogEntered, 3000) == WAIT_OBJECT_0;
            const auto begin = GetTickCount64();
            for (unsigned i = 0; i < 2000; ++i) logger->info("queued={}", i);
            logger->info("{}", std::string(17000, 'x'));
            const auto elapsed = GetTickCount64() - begin;
            const auto stopBegin = GetTickCount64();
            logger.reset();
            sink.reset();
            const auto stopElapsed = GetTickCount64() - stopBegin;
            blockLogWrite.store(false);
            SetEvent(releaseLogWrite);
            std::string records;
            bool reported{};
            for (unsigned i = 0; i < 500 && !reported; ++i) {
                if (platform::win32::ReadNativeFile(path.c_str(), records)) {
                    const auto marker = records.find("LOG_RECORDS_DROPPED count=");
                    unsigned long long count{}, contended{}, full{}, oversized{};
                    reported = marker != std::string::npos &&
                        sscanf_s(records.c_str() + marker,
                            "LOG_RECORDS_DROPPED count=%llu contended=%llu full=%llu oversized=%llu",
                            &count, &contended, &full, &oversized) == 4 &&
                        count > 0 && full > 0 && oversized == 1;
                }
                if (!reported) Sleep(10);
            }
            result = entered && elapsed < 2000 && stopElapsed < 1000 && reported;
        }
        bool removed{};
        for (unsigned i = 0; i < 300 && !removed; ++i) {
            removed = DeleteFileW(path.c_str()) != FALSE;
            if (!removed) Sleep(10);
        }
        bool failureContained{};
        {
            auto sink = std::make_shared<platform::win32::NativeLogSink>(path.c_str());
            spdlog::logger logger("failure-isolation", sink);
            logger.set_pattern("%v");
            writeFaultPhase.store(1);
            logger.info("injected-record-write-failure");
            for (unsigned i = 0; i < 300 && writeFaultPhase.load() != 0; ++i) Sleep(10);
            const auto begin = GetTickCount64();
            logger.info("after-write-failure");
            failureContained = writeFaultPhase.load() == 0 &&
                GetTickCount64() - begin < 1000 && sink->StopForTesting(3000) &&
                CanOpenLogExclusively(path);
        }
        removed = removed && DeleteFileW(path.c_str()) != FALSE;
        CloseHandle(blockedLogEntered);
        CloseHandle(releaseLogWrite);
        std::printf("async_log_blocked_write_overflow_and_failure=%s\n",
            result && removed && failureContained ? "PASS" : "FAIL");
        return result && removed && failureContained;
    }

    bool TestLogRepetition()
    {
        platform::win32::LogRepetition run;
        std::string output;
        run.Observe("event fov=90 receiver=1 seq=1", 10, 1000, "A\r\n", output);
        if (output != "A\r\n") return false;
        run.Observe("event fov=90 receiver=1 seq=1", 10, 1100, "A\r\n", output);
        if (!output.empty()) return false;
        run.Publish(output);
        if (output != "LOG_REPEAT first=1970-01-01T00:00:01.000Z last=1970-01-01T00:00:01.100Z count=2 new_repeats=1\r\n") return false;
        run.Observe("event fov=90 receiver=1 seq=1", 10, 1250, "A\r\n", output);
        if (!output.empty()) return false;
        run.Observe("event fov=90.001 receiver=1 seq=1", 10, 1300, "B\r\n", output);
        if (output != "LOG_REPEAT first=1970-01-01T00:00:01.000Z last=1970-01-01T00:00:01.250Z count=3 new_repeats=1\r\nB\r\n") return false;
        run.Observe("event fov=90.001 receiver=1 seq=1", 11, 1400, "C\r\n", output);
        if (output != "C\r\n") return false;
        run.Observe("event fov=90.001 receiver=1 seq=2", 11, 1500, "D\r\n", output);
        if (output != "D\r\n") return false;
        run.Observe("event fov=90.001 receiver=1 seq=2", 11, 1600, "D\r\n", output);
        if (!output.empty()) return false;
        run.Finish(output);
        if (output != "LOG_REPEAT first=1970-01-01T00:00:01.500Z last=1970-01-01T00:00:01.600Z count=2 new_repeats=1\r\n") return false;
        output.clear();
        run.Finish(output);
        return output.empty();
    }

    struct WorkerContext
    {
        plugin::WorkerLifecycle* lifecycle{};
        std::atomic<bool>* started{};
    };

    DWORD WINAPI WaitingWorker(void* parameter)
    {
        const auto context = static_cast<WorkerContext*>(parameter);
        context->started->store(true, std::memory_order_release);
        while (!context->lifecycle->WaitForStop(25)) {}
        return 0;
    }

    bool WaitUntilStarted(const std::atomic<bool>& started)
    {
        for (int attempt = 0; attempt != 100 && !started.load(std::memory_order_acquire); ++attempt)
            Sleep(1);
        return started.load(std::memory_order_acquire);
    }

    bool TestNormalStartupAndControlledStop()
    {
        plugin::WorkerLifecycle lifecycle;
        std::atomic<bool> started{};
        WorkerContext context{ &lifecycle, &started };
        if (!lifecycle.Initialize() || !lifecycle.Start(WaitingWorker, &context)) return false;
        if (!WaitUntilStarted(started) || lifecycle.WorkerCount() != 1) return false;
        if (!lifecycle.StopAndJoin() || lifecycle.WorkerCount() != 0) return false;
        return lifecycle.StopAndJoin();
    }

    bool TestPartialStartupFailure()
    {
        plugin::WorkerLifecycle lifecycle;
        std::atomic<bool> started{};
        WorkerContext context{ &lifecycle, &started };
        if (!lifecycle.Initialize() || !lifecycle.Start(WaitingWorker, &context)) return false;
        if (lifecycle.Start(nullptr, nullptr)) return false;
        return lifecycle.StopAndJoin() && lifecycle.WorkerCount() == 0;
    }

    bool TestStopBeforeStartup()
    {
        plugin::WorkerLifecycle lifecycle;
        if (!lifecycle.StopAndJoin()) return false;
        return lifecycle.Initialize() && lifecycle.StopAndJoin();
    }

    bool TestImmediatelyCompletingWorkers()
    {
        std::atomic<unsigned> completions{};
        const auto entry = +[](void* context) -> DWORD {
            static_cast<std::atomic<unsigned>*>(context)->fetch_add(1,
                std::memory_order_release);
            return 0;
        };
        plugin::WorkerLifecycle lifecycle;
        for (unsigned round = 0; round != 64; ++round)
            if (!lifecycle.Initialize() || !lifecycle.Start(entry, &completions) ||
                !lifecycle.StopAndJoin() || lifecycle.WorkerCount()) return false;
        return completions.load(std::memory_order_acquire) == 64;
    }

    bool TestHotkeyPlusDiagnosticWorkerCapacity()
    {
        plugin::WorkerLifecycle lifecycle;
        std::atomic<bool> started[5]{};
        WorkerContext contexts[5]{};
        if (!lifecycle.Initialize()) return false;
        for (int index = 0; index < 5; ++index) {
            contexts[index] = { &lifecycle, &started[index] };
            if (!lifecycle.Start(WaitingWorker, &contexts[index])) return false;
        }
        for (const auto& workerStarted : started)
            if (!WaitUntilStarted(workerStarted)) return false;
        return lifecycle.WorkerCount() == 5 && lifecycle.StopAndJoin() &&
            lifecycle.WorkerCount() == 0;
    }

    struct LifetimeProbe
    {
        unsigned* destructions;
        ~LifetimeProbe() { ++*destructions; }
    };

    bool TestNativeLogsAndStorage(const std::filesystem::path& directory)
    {
        const auto sharedPath = directory / L"overlapping-startup.log";
        const auto processPath = directory / L"overlapping-startup.PID.log";
        bool overlappingLogs{};
        {
            platform::win32::NativeLogFile first, second;
            overlappingLogs = first.Open(sharedPath.c_str()) &&
                first.Write("first process remains intact") &&
                second.Open(sharedPath.c_str()) &&
                second.Write("second process can initialize");
            platform::win32::NativeLogFile third;
            overlappingLogs = overlappingLogs && !third.Open(sharedPath.c_str());
            // A later launch reuses the closed fallback file, truncating the
            // previous session while the canonical owner remains untouched.
            overlappingLogs = overlappingLogs && second.Close() &&
                second.Open(sharedPath.c_str()) && second.Write("latest session");
        }
        std::string firstText, secondText;
        overlappingLogs = overlappingLogs &&
            platform::win32::ReadNativeFile(sharedPath.c_str(), firstText) &&
            platform::win32::ReadNativeFile(processPath.c_str(), secondText) &&
            firstText == "first process remains intact" &&
            secondText == "latest session";
        bool fallbackCleanup = overlappingLogs;
        {
            platform::win32::NativeLogFile canonical, fallback, nextCanonical;
            fallbackCleanup = fallbackCleanup && canonical.Open(sharedPath.c_str()) &&
                GetFileAttributesW(processPath.c_str()) == INVALID_FILE_ATTRIBUTES &&
                fallback.Open(sharedPath.c_str()) && fallback.Write("live fallback") &&
                canonical.Close() && nextCanonical.Open(sharedPath.c_str()) &&
                platform::win32::ReadNativeFile(processPath.c_str(), secondText) &&
                secondText == "live fallback" && fallback.Close() &&
                nextCanonical.Close() && nextCanonical.Open(sharedPath.c_str()) &&
                GetFileAttributesW(processPath.c_str()) == INVALID_FILE_ATTRIBUTES;
        }
        DeleteFileW(sharedPath.c_str());
        DeleteFileW(processPath.c_str());
        std::printf("overlapping_startup_log_ownership=%s\n",
            overlappingLogs ? "PASS" : "FAIL");
        if (!overlappingLogs) return false;
        std::printf("unused_fallback_removed_live_fallback_preserved=%s\n",
            fallbackCleanup ? "PASS" : "FAIL");
        if (!fallbackCleanup) return false;
        {
            platform::win32::NativeLogFile canonical;
            platform::win32::NativeFile fallback;
            bool reportedAfterOpen = false;
            if (!canonical.Open(sharedPath.c_str()) ||
                !platform::win32::OpenProcessLogFile(fallback, sharedPath.c_str(),
                    [&](const std::wstring& path) {
                        reportedAfterOpen = fallback.isOpen() &&
                            std::filesystem::path(path) == processPath;
                        throw std::bad_alloc{};
                    }) ||
                !reportedAfterOpen || !fallback.Write("fallback survived") || !fallback.Close() ||
                !platform::win32::ReadNativeFile(processPath.c_str(), secondText) ||
                secondText != "fallback survived") return false;
        }
        DeleteFileW(sharedPath.c_str());
        DeleteFileW(processPath.c_str());
        std::printf("fallback_diagnostic_allocation_failure=PASS\n");
        static_assert(std::is_trivially_destructible_v<
            platform::ProcessLifetime<LifetimeProbe>>);
        unsigned destructions{};
        {
            platform::ProcessLifetime<LifetimeProbe> resident(&destructions);
            if (resident.get().destructions != &destructions) return false;
        }
        if (destructions != 0) return false;

        const auto cappedPath = directory / L"bounded-log.txt";
        {
            platform::win32::NativeLogFile capped(256);
            if (!capped.Open(cappedPath.c_str())) return false;
            for (unsigned record = 0; record != 100; ++record)
                if (!capped.Write("one complete bounded log record\r\n")) return false;
            if (!capped.Close()) return false;
        }
        std::string bounded;
        if (!platform::win32::ReadNativeFile(cappedPath.c_str(), bounded) ||
            bounded.size() > 256 || bounded.find("LOG_LIMIT_REACHED") == std::string::npos ||
            bounded.find("LOG_LIMIT_REACHED") != bounded.rfind("LOG_LIMIT_REACHED") ||
            !DeleteFileW(cappedPath.c_str())) return false;

        for (const bool failMarker : {false, true}) {
            platform::win32::NativeLogFile capped(256);
            if (!capped.Open(cappedPath.c_str())) return false;
            if (failMarker && !capped.Write(std::string(160, 'x'))) return false;
            const auto beforeFailure = nativeWriteCalls.load();
            writeFaultPhase.store(1);
            if (capped.Write(std::string(100, 'y'))) return false;
            const auto afterFailure = nativeWriteCalls.load();
            if (afterFailure != beforeFailure + 2) return false;
            for (unsigned retry = 0; retry != 100; ++retry)
                if (!capped.Write("must not issue another OS write")) return false;
            if (nativeWriteCalls.load() != afterFailure || !capped.Close()) return false;
            if (!platform::win32::ReadNativeFile(cappedPath.c_str(), bounded) ||
                bounded.size() != (failMarker ? 168u : 8u) ||
                !DeleteFileW(cappedPath.c_str())) return false;
        }
        std::printf("partial_log_write_budget=PASS record_and_limit_marker=PASS\n");

        const auto path = directory / L"shutdown-log-\u0436\u0443\u0440\u043d\u0430\u043b.txt";
        {
            auto sink = std::make_shared<platform::win32::NativeLogSink>(path.c_str());
            spdlog::logger logger("aggregation-fixture", sink);
            logger.set_pattern("%v");
            logger.info("fov=90 receiver=1");
            logger.info("fov=90 receiver=1");
            logger.flush();
            if (!sink->DrainForTesting(3000)) return false;
            logger.info("fov=90 receiver=1");
            logger.info("fov=91 receiver=1");
            logger.info("fov=91 receiver=1");
            logger.flush();
            if (!sink->StopForTesting(3000)) return false;
            std::string records;
            if (!platform::win32::ReadNativeFile(path.c_str(), records)) return false;
            const auto first = records.find("fov=90 receiver=1");
            const auto repeat = records.find("LOG_REPEAT first=");
            const auto second = records.find("fov=91 receiver=1");
            const auto nextRepeat = records.find("LOG_REPEAT first=", repeat + 1);
            const auto lastRepeat = records.find("LOG_REPEAT first=", nextRepeat + 1);
            if (first == std::string::npos || repeat == std::string::npos ||
                second == std::string::npos || nextRepeat == std::string::npos ||
                lastRepeat == std::string::npos ||
                !(first < repeat && repeat < nextRepeat && nextRepeat < second && second < lastRepeat) ||
                records.find(" count=2", repeat) > nextRepeat ||
                records.find(" count=3 new_repeats=1", nextRepeat) > second ||
                records.find(" count=2", lastRepeat) == std::string::npos) return false;
        }
        for (unsigned round = 0; round != 2; ++round) {
            auto sink = std::make_shared<platform::win32::NativeLogSink>(path.c_str());
            spdlog::logger logger("same-unregistered-name", sink);
            logger.set_pattern("%v");
            std::vector<std::thread> writers;
            for (unsigned worker = 0; worker != 4; ++worker)
                writers.emplace_back([&, worker] {
                    for (unsigned item = 0; item != 128; ++item)
                        logger.info("worker={} item={} UTF8=\xD0\xA2\xD0\xB5\xD1\x81\xD1\x82", worker, item);
                });
            for (auto& writer : writers) writer.join();
            logger.flush();
            if (!sink->StopForTesting(3000)) return false;
            std::string text;
            if (!platform::win32::ReadNativeFile(path.c_str(), text)) return false;
            std::vector<bool> seen(512);
            std::istringstream lines(text);
            std::string line;
            unsigned count{};
            unsigned dropped{};
            while (std::getline(lines, line)) {
                unsigned lost{};
                const auto marker = line.find("LOG_RECORDS_DROPPED count=");
                if (marker != std::string::npos &&
                    sscanf_s(line.c_str() + marker, "LOG_RECORDS_DROPPED count=%u", &lost) == 1) {
                    dropped += lost;
                    continue;
                }
                unsigned worker{}, item{};
                if (sscanf_s(line.c_str(), "worker=%u item=%u", &worker, &item) != 2 ||
                    worker >= 4 || item >= 128 || seen[worker * 128 + item] ||
                    line.find("UTF8=\xD0\xA2\xD0\xB5\xD1\x81\xD1\x82\r") == std::string::npos)
                    return false;
                seen[worker * 128 + item] = true;
                ++count;
            }
            if (count != 512 || dropped != 0) return false;
        }
        platform::win32::NativeFile file;
        if (file.Write("closed") || !file.Close() || !file.Open(path.c_str(), true) ||
            !file.Write("a\r\nb\n") || !file.FlushToDisk() ||
            !file.Close() || !file.Close()) return false;
        std::string text = "preserved";
        if (platform::win32::ReadNativeFile((directory / L"missing").c_str(), text) ||
            text != "preserved" || !platform::win32::ReadNativeFile(path.c_str(), text) ||
            text != "a\r\nb\n") return false;
        return DeleteFileW(path.c_str()) != FALSE;
    }

    int SessionChild(const wchar_t* directory, const wchar_t* label, bool hold)
    {
        const wchar_t* names[]{L"STALKER2CameraTweaks.log",
            L"STALKER2CameraTweaksOverlay.log", L"STALKER2CameraTweaksStartup.log"};
        platform::win32::NativeLogFile files[3];
        const std::string record = std::string(1, static_cast<char>(label[0])) + "\r\n";
        for (unsigned i = 0; i < 3; ++i) {
            const auto path = std::filesystem::path(directory) / names[i];
            bool opened{};
            for (unsigned attempt = 0; attempt < 100 && !opened; ++attempt) {
                opened = files[i].Open(path.c_str());
                if (!opened && GetLastError() == ERROR_BUSY) Sleep(10);
                else if (!opened) break;
            }
            if (!opened || !files[i].Write(record)) return 2;
        }
        if (label[0] == L'X') {
            TerminateProcess(GetCurrentProcess(), 13);
            return 2;
        }
        if (hold) Sleep(2000);
        return 0;
    }

    bool TestLogSession(const std::filesystem::path& base)
    {
        using platform::win32::detail::IsRecentSessionRecord;
        constexpr std::uint64_t second = 10000000ull;
        if (!IsRecentSessionRecord(20 * second, 5 * second) ||
            IsRecentSessionRecord(20 * second + 1, 5 * second) ||
            !IsRecentSessionRecord(20 * second, 20 * second - 28270000ull) ||
            !IsRecentSessionRecord(5 * second, 20 * second)) return false;
        const auto directory = base / L"session";
        if (!CreateDirectoryW(directory.c_str(), nullptr)) return false;
        const wchar_t* names[]{L"STALKER2CameraTweaks.log",
            L"STALKER2CameraTweaksOverlay.log", L"STALKER2CameraTweaksStartup.log"};
        const auto ageFiles = [&] {
            FILETIME now{}; GetSystemTimeAsFileTime(&now);
            ULARGE_INTEGER t{}; t.LowPart = now.dwLowDateTime; t.HighPart = now.dwHighDateTime;
            t.QuadPart -= 60ull * second;
            FILETIME old{t.LowPart, t.HighPart};
            for (const auto* name : names) {
                HANDLE file = CreateFileW((directory / name).c_str(), FILE_WRITE_ATTRIBUTES,
                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL, nullptr);
                if (file == INVALID_HANDLE_VALUE) return false;
                const bool ok = SetFileTime(file, nullptr, nullptr, &old) != FALSE;
                CloseHandle(file);
                if (!ok) return false;
            }
            return true;
        };
        for (const auto* name : names) {
            platform::win32::NativeFile file;
            if (!file.Open((directory / name).c_str(), true) || !file.Write("old\r\n")) return false;
        }
        if (!ageFiles()) return false;
        wchar_t executable[MAX_PATH]{};
        if (!GetModuleFileNameW(nullptr, executable, MAX_PATH)) return false;
        const auto launch = [&](const wchar_t* label, bool hold, PROCESS_INFORMATION& process) {
            std::wstring command = L"\"" + std::wstring(executable) + L"\" --session-child \"" +
                directory.wstring() + L"\" " + label + (hold ? L" 1" : L" 0");
            STARTUPINFOW startup{}; startup.cb = sizeof(startup);
            if (!CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE,
                CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) return false;
            CloseHandle(process.hThread); return true;
        };
        const auto finish = [](PROCESS_INFORMATION& process) {
            DWORD code{};
            const bool ok = WaitForSingleObject(process.hProcess, 5000) == WAIT_OBJECT_0 &&
                GetExitCodeProcess(process.hProcess, &code) && code == 0;
            CloseHandle(process.hProcess);
            return ok;
        };
        const auto content = [&](const char* expected) {
            for (const auto* name : names) {
                std::string text;
                if (!platform::win32::ReadNativeFile((directory / name).c_str(), text) ||
                    text != expected) return false;
            }
            return true;
        };
        const auto ageStartup = [&] {
            FILETIME now{}; GetSystemTimeAsFileTime(&now);
            ULARGE_INTEGER t{}; t.LowPart = now.dwLowDateTime; t.HighPart = now.dwHighDateTime;
            t.QuadPart -= 60ull * second;
            FILETIME old{t.LowPart, t.HighPart};
            HANDLE file = CreateFileW((directory / names[2]).c_str(), FILE_WRITE_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) return false;
            const bool ok = SetFileTime(file, nullptr, nullptr, &old) != FALSE;
            CloseHandle(file); return ok;
        };
        PROCESS_INFORMATION a{}, b{}, c{}, d{}, e{};
        bool ok = launch(L"A", false, a) && finish(a) && content("A\r\n") &&
            ageStartup() && launch(L"B", false, b) && finish(b) && content("A\r\nB\r\n") &&
            ageFiles() && launch(L"C", false, c) && finish(c) && content("C\r\n") &&
            ageFiles() && launch(L"D", true, d);
        bool dReady{};
        if (ok) {
            for (unsigned i = 0; i < 300 && !dReady; ++i) {
                dReady = content("D\r\n");
                if (!dReady) Sleep(10);
            }
            ok = dReady && ageFiles() && launch(L"E", false, e) && finish(e);
        }
        if (d.hProcess) ok = finish(d) && ok;
        ok = ok && content("D\r\nE\r\n");
        PROCESS_INFORMATION f{}, g{};
        const bool pairStarted = ok && ageFiles() && launch(L"F", true, f) &&
            launch(L"G", true, g);
        bool pairFinished = pairStarted;
        if (f.hProcess) pairFinished = finish(f) && pairFinished;
        if (g.hProcess) pairFinished = finish(g) && pairFinished;
        ok = pairFinished && ok;
        for (const auto* name : names) {
            std::string text;
            const bool both = platform::win32::ReadNativeFile((directory / name).c_str(), text) &&
                (text == "F\r\nG\r\n" || text == "G\r\nF\r\n");
            ok = both && ok;
        }
        PROCESS_INFORMATION crashed{}, recovered{};
        const bool crashStarted = ok && ageFiles() && launch(L"X", false, crashed);
        DWORD crashCode{};
        bool crashObserved = false;
        if (crashed.hProcess) {
            crashObserved = WaitForSingleObject(crashed.hProcess, 5000) == WAIT_OBJECT_0 &&
                GetExitCodeProcess(crashed.hProcess, &crashCode) && crashCode == 13;
            CloseHandle(crashed.hProcess);
        }
        ok = crashStarted && crashObserved && launch(L"B", false, recovered) &&
            finish(recovered) && content("X\r\nB\r\n");
        for (const auto* name : names) {
            const auto path = directory / name;
            auto fallback = path;
            fallback.replace_extension(L".PID.log");
            ok = GetFileAttributesW(fallback.c_str()) ==
                INVALID_FILE_ATTRIBUTES && ok;
            ok = DeleteFileW(path.c_str()) != FALSE && ok;
        }
        ok = RemoveDirectoryW(directory.c_str()) != FALSE && ok;
        std::printf("log_session_15_seconds_and_overlap=%s\n", ok ? "PASS" : "FAIL");
        return ok;
    }

    int ExitChild(const wchar_t* path, unsigned automatic)
    {
        wchar_t executable[MAX_PATH]{};
        if (!GetModuleFileNameW(nullptr, executable, MAX_PATH)) return 2;
        const auto dll = std::filesystem::path(executable).parent_path() /
            L"shutdown_storage_probe.dll";
        const HMODULE module = LoadLibraryW(dll.c_str());
        using Prepare = HANDLE(WINAPI*)(const wchar_t*, HANDLE, HANDLE, BOOL);
        using Pin = BOOL(WINAPI*)(HMODULE);
        const auto pin = module ? reinterpret_cast<Pin>(GetProcAddress(module,
            "PinShutdownProbe")) : nullptr;
        const auto prepare = module ? reinterpret_cast<Prepare>(GetProcAddress(
            module, "PrepareShutdownProbe")) : nullptr;
        if (!pin || pin(nullptr) || !pin(module) || !pin(module) || !FreeLibrary(module) ||
            GetModuleHandleW(dll.c_str()) != module) ExitProcess(2);
        const HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        const HANDLE hold = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        const HANDLE worker = prepare && ready && hold
            ? prepare(path, ready, hold, static_cast<BOOL>(automatic)) : nullptr;
        if (!worker || WaitForSingleObject(ready, 3000) != WAIT_OBJECT_0)
            ExitProcess(2);
        // Deliberately exercise real DLL CRT detach while a worker owns its
        // mutex. The externally supervised process, not a thread, is isolated.
        ExitProcess(7);
    }

    bool TestRealDllExit(const std::filesystem::path& path)
    {
        wchar_t executable[MAX_PATH]{};
        if (!GetModuleFileNameW(nullptr, executable, MAX_PATH)) return false;
        std::wstring command = L"\"" + std::wstring(executable) +
            L"\" --exit-child \"" + path.wstring() + L"\"";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION child{};
        if (!CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE,
                CREATE_NO_WINDOW, nullptr, nullptr, &startup, &child)) return false;
        CloseHandle(child.hThread);
        DWORD code{};
        const bool exited = WaitForSingleObject(child.hProcess, 5000) == WAIT_OBJECT_0 &&
            GetExitCodeProcess(child.hProcess, &code) && code == 7;
        CloseHandle(child.hProcess);
        // On a regression, the outer process-tree supervisor owns the blocked
        // child and must report/clean it rather than allowing a false PASS.
        std::string text;
        const bool content = exited && platform::win32::ReadNativeFile(path.c_str(), text) &&
            text == "before_exit\r\n";
        if (exited) DeleteFileW(path.c_str());
        return content;
    }
}

int wmain(int argc, wchar_t** argv)
{
    if (argc == 5 && std::wstring_view(argv[1]) == L"--session-child")
        return SessionChild(argv[2], argv[3], std::wstring_view(argv[4]) == L"1");
    if (argc == 3 && std::wstring_view(argv[1]) == L"--exit-child")
        return ExitChild(argv[2], false);
    if (argc == 3 && std::wstring_view(argv[1]) == L"--automatic-exit-child")
        return ExitChild(argv[2], 1);
    if (argc == 3 && std::wstring_view(argv[1]) == L"--crt-exit-child")
        return ExitChild(argv[2], 2);
    wchar_t temporary[MAX_PATH]{};
    if (!GetTempPathW(MAX_PATH, temporary)) return 1;
    const auto directory = std::filesystem::path(temporary) /
        (L"CameraTweaks-shutdown-" + std::to_wstring(GetCurrentProcessId()));
    if (!CreateDirectoryW(directory.c_str(), nullptr)) return 1;
    const bool normal = TestNormalStartupAndControlledStop();
    const bool immediate = TestImmediatelyCompletingWorkers();
    std::printf("immediate_worker_publication=%s\n", immediate ? "PASS" : "FAIL");
    const bool partial = TestPartialStartupFailure();
    const bool beforeStartup = TestStopBeforeStartup();
    const bool workerCapacity = TestHotkeyPlusDiagnosticWorkerCapacity();
    const bool logsAndStorage = TestNativeLogsAndStorage(directory);
    const bool repetition = TestLogRepetition();
    const bool asyncIsolation = TestAsyncLogIsolation(directory);
    const bool startupBurst = TestStartupLogBurst(directory);
    const bool terminalJournal = TestStartupJournalTerminalStop();
    const bool u2Capture = TestU2CaptureOwnership();
    const bool workerFileClosed = TestWorkerReleasesFileOnExit(directory);
    const bool logSession = TestLogSession(directory);
    std::printf("log_repetition=%s\n", repetition ? "PASS" : "FAIL");
    const bool dllExit = TestRealDllExit(directory / L"dll-exit.txt");
    const bool filesRemoved = RemoveDirectoryW(directory.c_str()) != FALSE;
    std::printf("normal=%s partial=%s startup_stop_observation=%s stop_before_start=%s worker_capacity=%s\n",
        normal ? "PASS" : "FAIL", partial ? "PASS" : "FAIL",
        (normal && partial) ? "PASS" : "FAIL", beforeStartup ? "PASS" : "FAIL",
        workerCapacity ? "PASS" : "FAIL");
    std::printf("native_logs_and_storage=%s real_dll_exit=%s files_removed=%s\n",
        logsAndStorage ? "PASS" : "FAIL", dllExit ? "PASS" : "FAIL",
        filesRemoved ? "PASS" : "FAIL");
    return normal && immediate && partial && beforeStartup && workerCapacity &&
        logsAndStorage && repetition && asyncIsolation && startupBurst && logSession &&
        terminalJournal && u2Capture && workerFileClosed && dllExit && filesRemoved ? 0 : 1;
}
