#pragma once

#include "native_file.hpp"
#include <atomic>
#include <cstdint>
#include <cwctype>

namespace platform::win32
{
    namespace detail
    {
        inline std::atomic<HANDLE> activeLogSession{};
        inline constexpr std::uint64_t LogSessionWindowSeconds = 15;
        inline bool IsRecentSessionRecord(std::uint64_t now, std::uint64_t last) noexcept
        {
            return now < last || now - last <= LogSessionWindowSeconds * 10000000ull;
        }
        struct OwnedHandle {
            HANDLE value{};
            ~OwnedHandle() { if (value) CloseHandle(value); }
        };
        struct AcquiredMutex {
            HANDLE value{};
            ~AcquiredMutex() { if (value) { ReleaseMutex(value); CloseHandle(value); } }
        };

        inline bool IsGameLog(std::wstring_view name) noexcept
        {
            return _wcsicmp(name.data(), L"STALKER2CameraTweaks.log") == 0 ||
                _wcsicmp(name.data(), L"STALKER2CameraTweaksOverlay.log") == 0 ||
                _wcsicmp(name.data(), L"STALKER2CameraTweaksStartup.log") == 0;
        }

        // All channels share one decision. The named guard serializes clearing
        // before any cooperating process can open a channel for append.
        inline bool PrepareGameLogSession(const std::wstring& directory) noexcept
        {
            if (activeLogSession.load(std::memory_order_acquire)) return true;
            try {
                std::uint64_t hash = 14695981039346656037ull;
                for (const auto ch : directory) {
                    hash ^= static_cast<std::uint64_t>(std::towlower(ch));
                    hash *= 1099511628211ull;
                }
                const auto suffix = std::to_wstring(hash);
                const auto guardName = L"Local\\S2CameraTweaksLogGuard-" + suffix;
                const auto activeName = L"Local\\S2CameraTweaksLogActive-" + suffix;
                HANDLE guard = CreateMutexW(nullptr, FALSE, guardName.c_str());
                if (!guard) return false;
                const DWORD acquired = WaitForSingleObject(guard, 0);
                if (acquired != WAIT_OBJECT_0 && acquired != WAIT_ABANDONED) {
                    CloseHandle(guard);
                    SetLastError(ERROR_BUSY);
                    return false;
                }
                AcquiredMutex held{guard};
                if (activeLogSession.load(std::memory_order_acquire)) {
                    return true;
                }
                OwnedHandle active{CreateMutexW(nullptr, FALSE, activeName.c_str())};
                const bool anotherProcess = active.value && GetLastError() == ERROR_ALREADY_EXISTS;
                bool ok = active.value != nullptr;
                if (ok && !anotherProcess) {
                    FILETIME now{}; GetSystemTimeAsFileTime(&now);
                    ULARGE_INTEGER current{}, last{};
                    current.LowPart = now.dwLowDateTime; current.HighPart = now.dwHighDateTime;
                    bool exists = false;
                    for (const wchar_t* name : {L"STALKER2CameraTweaks.log",
                        L"STALKER2CameraTweaksOverlay.log", L"STALKER2CameraTweaksStartup.log"}) {
                        WIN32_FILE_ATTRIBUTE_DATA attributes{};
                        if (!GetFileAttributesExW((directory + name).c_str(),
                            GetFileExInfoStandard, &attributes)) {
                            const auto error = GetLastError();
                            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
                                ok = false;
                            continue;
                        }
                        if (attributes.dwFileAttributes &
                            (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) {
                            SetLastError(ERROR_ACCESS_DENIED);
                            ok = false;
                            break;
                        }
                        ULARGE_INTEGER modified{};
                        modified.LowPart = attributes.ftLastWriteTime.dwLowDateTime;
                        modified.HighPart = attributes.ftLastWriteTime.dwHighDateTime;
                        if (!exists || modified.QuadPart > last.QuadPart) last = modified;
                        exists = true;
                    }
                    const bool recent = exists && IsRecentSessionRecord(current.QuadPart, last.QuadPart);
                    if (ok && !recent) {
                        const wchar_t* names[]{L"STALKER2CameraTweaks.log",
                            L"STALKER2CameraTweaksOverlay.log", L"STALKER2CameraTweaksStartup.log"};
                        NativeFile resets[3];
                        for (unsigned index = 0; index < 3 && ok; ++index)
                            ok = resets[index].OpenForSessionReset((directory + names[index]).c_str());
                        for (unsigned index = 0; index < 3 && ok; ++index)
                            ok = resets[index].TruncateForSession();
                    }
                }
                const DWORD error = GetLastError();
                if (ok) {
                    activeLogSession.store(active.value, std::memory_order_release);
                    active.value = nullptr; // process-lifetime session handle
                }
                if (!ok) SetLastError(error);
                return ok;
            } catch (...) {
                SetLastError(ERROR_NOT_ENOUGH_MEMORY);
                return false;
            }
        }
    }

    // Overlapping game launches must not compete for one diagnostic file.
    // Keep the canonical path when available; use one reusable fallback slot
    // for sharing conflicts. Never overwrite a slot held by a live owner.
    // Configuration/staging NativeFile callers retain their strict semantics.
    template<class ReportFallback>
    inline bool OpenProcessLogFile(NativeFile& file, const wchar_t* path,
        ReportFallback reportFallback) noexcept
    {
        try {
            const std::wstring full(path);
            const auto separator = full.find_last_of(L"\\/");
            const auto name = full.substr(separator == std::wstring::npos ? 0 : separator + 1);
            if (detail::IsGameLog(name)) {
                const auto directory = separator == std::wstring::npos
                    ? std::wstring{} : full.substr(0, separator + 1);
                return detail::PrepareGameLogSession(directory) && file.OpenSharedAppend(path);
            }
        } catch (...) {
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return false;
        }
        const bool canonicalOpened = file.Open(path, true);
        if (!canonicalOpened && GetLastError() != ERROR_SHARING_VIOLATION) return false;
        try {
            std::wstring fallback(path);
            if (fallback.ends_with(L".log")) fallback.resize(fallback.size() - 4);
            fallback += L".PID.log";
            if (canonicalOpened) {
                // Best effort only: a live NativeFile owner denies delete
                // sharing. Cleanup failure must not disable the canonical log.
                DeleteFileW(fallback.c_str());
                return true;
            }
            if (!file.Open(fallback.c_str(), true)) return false;
            // Formatting a diagnostic cannot invalidate an open log.
            try {
                reportFallback(fallback);
            } catch (...) {}
            return true;
        } catch (...) {
            if (canonicalOpened) return true;
            SetLastError(ERROR_NOT_ENOUGH_MEMORY);
            return false;
        }
    }

    inline bool OpenProcessLogFile(NativeFile& file, const wchar_t* path) noexcept
    {
        return OpenProcessLogFile(file, path, [](const std::wstring& fallback) {
            OutputDebugStringW((L"STALKER2CameraTweaks: process log fallback: " +
                fallback + L"\n").c_str());
        });
    }

    // Session-local limit: retain the beginning and one explicit marker, then
    // suppress further records without repeated I/O or logger-error recursion.
    class NativeLogFile final
    {
    public:
        explicit NativeLogFile(std::size_t maximumBytes = 16u * 1024u * 1024u) noexcept
            : maximumBytes_(maximumBytes) {}
        bool Open(const wchar_t* path, bool write = true) noexcept
        {
            if (!write || !OpenProcessLogFile(file_, path)) return false;
            written_ = 0;
            suppressed_ = false;
            return true;
        }
        bool Close() noexcept { return file_.Close(); }
        bool isOpen() const noexcept { return file_.isOpen(); }
        bool Write(std::string_view text) noexcept
        {
            if (!isOpen()) { SetLastError(ERROR_INVALID_HANDLE); return false; }
            if (suppressed_) return true;
            constexpr std::string_view marker =
                "\r\nLOG_LIMIT_REACHED: further records suppressed for this session.\r\n";
            const auto remaining = maximumBytes_ - written_;
            if (remaining < marker.size() || text.size() > remaining - marker.size()) {
                suppressed_ = true;
                return remaining < marker.size() || file_.Write(marker);
            }
            if (!file_.Write(text)) {
                // A failed write may already have delivered a prefix. Without
                // its exact length, stop rather than undercount and retry.
                suppressed_ = true;
                return false;
            }
            written_ += text.size();
            return true;
        }

    private:
        NativeFile file_;
        std::size_t maximumBytes_{};
        std::size_t written_{};
        bool suppressed_{};
    };
}
