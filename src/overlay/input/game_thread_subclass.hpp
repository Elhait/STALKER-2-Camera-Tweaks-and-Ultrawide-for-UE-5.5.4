#pragma once

#include <Windows.h>
#include <atomic>
#include <cstdint>

namespace overlay
{
    constexpr LRESULT ConsumedWindowInputResult(UINT message) noexcept
    {
        switch (message) {
        case WM_SETCURSOR:
        case WM_XBUTTONDOWN: case WM_XBUTTONUP: case WM_XBUTTONDBLCLK:
            return TRUE;
        default:
            return 0;
        }
    }

    class NativeCursorChange
    {
    public:
        void RecordHide(HCURSOR previous) noexcept
        {
            if (previous) changed_.store(true, std::memory_order_release);
        }
        bool Pending() const noexcept { return changed_.load(std::memory_order_acquire); }
        bool Release() noexcept { return changed_.exchange(false, std::memory_order_acq_rel); }
    private:
        std::atomic<bool> changed_{};
    };

    class NativeFocusTransition
    {
    public:
        std::uint64_t Begin() noexcept
        {
            inFlight_.fetch_add(1);
            return latest_.fetch_add(1) + 1;
        }
        bool Finish() noexcept { return inFlight_.fetch_sub(1) == 1; }
        void Observe(std::uint64_t sequence) noexcept { observed_.store(sequence); }
        std::uint64_t Latest() const noexcept { return latest_.load(); }
        bool Idle() const noexcept { return !inFlight_.load(); }
        bool IsLatest(std::uint64_t sequence) const noexcept
        {
            return latest_.load() == sequence;
        }
        bool Ready() const noexcept
        {
            return Ready(Latest());
        }
        bool Ready(std::uint64_t sequence) const noexcept
        {
            return Idle() && observed_.load() == sequence && IsLatest(sequence);
        }
    private:
        std::atomic<unsigned> inFlight_{};
        std::atomic<std::uint64_t> latest_{}, observed_{};
    };

    enum class InputSubclassInstallState { Pending, Installing, Installed, Failed, Cancelled };

    // The owner can cancel a queued request. Once the HWND thread claims it,
    // the owner must observe completion before moving on to another window.
    class InputSubclassInstall
    {
    public:
        bool TryBegin() noexcept { return Claim(InputSubclassInstallState::Installing); }
        bool TryCancel() noexcept { return Claim(InputSubclassInstallState::Cancelled); }
        void Complete(bool installed) noexcept
        {
            state_.store(installed ? InputSubclassInstallState::Installed :
                InputSubclassInstallState::Failed, std::memory_order_release);
        }
        InputSubclassInstallState State() const noexcept
        {
            return state_.load(std::memory_order_acquire);
        }

    private:
        bool Claim(InputSubclassInstallState next) noexcept
        {
            auto expected = InputSubclassInstallState::Pending;
            return state_.compare_exchange_strong(expected, next, std::memory_order_acq_rel);
        }
        std::atomic<InputSubclassInstallState> state_{InputSubclassInstallState::Pending};
    };

    // Run on the HWND thread: no native message can enter our new procedure
    // between replacement and publication of the actual returned predecessor.
    // The caller keeps record/property storage resident for foreign chains.
    inline bool InstallGameThreadSubclass(HWND window, const wchar_t* property,
        HANDLE record, WNDPROC procedure, std::atomic<WNDPROC>& predecessor) noexcept
    {
        if (!window || GetWindowThreadProcessId(window, nullptr) != GetCurrentThreadId() ||
            GetPropW(window, property) || !SetPropW(window, property, record))
            return false;
        SetLastError(0);
        const auto original = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(
            window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(procedure)));
        if (!original) {
            RemovePropW(window, property);
            return false;
        }
        predecessor.store(original, std::memory_order_release);
        return true;
    }

    // Only the HWND thread changes its chain. If a foreign procedure is on
    // top, leave our record attached so its saved continuation remains valid.
    inline bool RemoveGameThreadSubclass(HWND window, const wchar_t* property,
        HANDLE record, WNDPROC procedure, WNDPROC predecessor) noexcept
    {
        if (!window || !predecessor ||
            GetWindowThreadProcessId(window, nullptr) != GetCurrentThreadId() ||
            GetPropW(window, property) != record ||
            reinterpret_cast<WNDPROC>(GetWindowLongPtrW(window, GWLP_WNDPROC)) != procedure)
            return false;
        const auto previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(
            window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(predecessor)));
        if (previous != procedure) return false;
        RemovePropW(window, property);
        return true;
    }
}
