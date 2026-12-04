#pragma once

#if defined(OVERLAY_WNDPROC_TEST_SEAM)
#include <Windows.h>

namespace overlay::test
{
    struct NativeInputFixture
    {
        HWND focusedWindow{};
        HWND cursorWindow{};
        HWND captureWindow{};
        HCURSOR cursor{};
        const RAWINPUT* rawInput{};
        bool presentationReady{};
    };

    void SetNativeInputFixture(NativeInputFixture* fixture) noexcept;
    bool ReconcileProductionInput() noexcept;
    void ProcessProductionInputCommands() noexcept;
    void DispatchProductionCursorReturn(HWND window) noexcept;
    bool InstallProductionInputBinding(HWND window, WNDPROC predecessor,
        bool makeCurrent) noexcept;
    bool SelectProductionInputBinding(HWND window) noexcept;
    void SetProductionOverlayMenuState(bool visible, bool focused) noexcept;
    bool ProductionInputCaptureReady() noexcept;
    bool ProductionCursorOwnershipPending(HWND window) noexcept;
    bool ResetProductionInputFixture() noexcept;
}
#endif
