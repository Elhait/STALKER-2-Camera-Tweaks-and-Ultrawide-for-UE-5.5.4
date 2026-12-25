// Characterize the actual private adapters, not copies of their algorithms.
// Viewport input and external Overlay wake delivery are substituted. Memory
// leaves call real operations and record order; one case refuses post-write readback.
#include "../../src/platform/win32/viewport.hpp"
#include "../../src/platform/win32/memory.hpp"
#include "../../src/gameplay/gameplay_camera.hpp"
#include "../../src/plugin/camera_writer_transaction.hpp"
#include "../../src/platform/win32/sha256.hpp"
#include "../../src/overlay/presenter/renderer_runtime.hpp"
#include "../../src/overlay/presentation/camera_integration.hpp"
#include "../../src/overlay/localization/game_language_reader.hpp"
#include "../overlay/production_wndproc_test_seam.hpp"
#include <atomic>
#include <barrier>
#include <cstdlib>
#include <limits>
#include <iomanip>
#include <new>
#include "../../external/safetyhook/safetyhook.hpp"
namespace overlay {
    struct RendererOwnershipTestAccess {
        static bool VerifyEmptyShutdown(bool menuVisible, bool partialImGui,
            bool queuedToast) {
            Renderer renderer;
            auto& input = GetInputState();
            input.Close();
            if (menuVisible) {
                input.Toggle();
                input.SetFocused(true);
                input.BeginRebind(HotkeyAction::GameplayMode, VK_F9);
            }
            renderer.SetVisible(menuVisible);
            if (partialImGui) {
                ImGui::CreateContext();
                renderer.imguiContextCreated_ = true;
            }
            if (queuedToast) {
                plugin::OverlayNotification toast;
                toast.kind = plugin::OverlayNotificationKind::StartupOverlayHint;
                renderer.notifications_.push_back({std::move(toast), {}});
            }
            // Real Shutdown, with no HWND/device/surface creation. This covers
            // CPU/input ownership only, not a successfully initialized GPU path.
            const bool first = renderer.Shutdown();
            const bool second = renderer.Shutdown();
            return first && second && renderer.OwnedResourcesReleased() &&
                !renderer.visible() && !input.visible() &&
                !input.rebindActive() && !input.ShouldOwnInput();
        }

        static bool VerifyPartialBackendCleanup(ID3D11Device* device) {
            ImGui::CreateContext();
            Renderer renderer;
            renderer.imguiContextCreated_ = true;
            const bool initialized = renderer.imguiRenderer_.Initialize(device,
                ImGui::GetIO().Fonts);
            const bool partialOwnership = !initialized && !renderer.imguiReady_ &&
                renderer.imguiRenderer_.HasOwnedResources();
            renderer.DetachImGui();
            return partialOwnership && !renderer.imguiRenderer_.HasOwnedResources() &&
                !ImGui::GetCurrentContext() && !renderer.imguiContextCreated_;
        }
    };
}
namespace {
    unsigned zoomEnableFailureOrdinal{};
    bool RuntimeAdapterZoomEnable(safetyhook::MidHook&, unsigned);
    thread_local unsigned sha256AllocationFaultPoint{};
    std::atomic<bool> nativeResetCallbackEntered{};
    std::atomic<bool> nativeResetCallbackRelease{};
    std::atomic<bool> nativeResetCallbackMutated{};
    std::atomic<bool> nativeResetCompleted{};
    std::atomic<bool> nativeSelfResetReturned{};
    std::atomic<bool> nativeSelfResetClosed{};
    template <typename T>
    bool RuntimeAdapterFixtureZoomSafeRead(std::uintptr_t address, T& value);
    DWORD RuntimeAdapterFixtureInitializeThreadCall(void* parameter);
    void RuntimeAdapterFixtureInitializationFailureCleanup();
    unsigned startupOverlayStops{};
    bool startupTryUnpinned{};
}
extern "C" void RuntimeAdapterOverlayCoreFailed() noexcept { ++startupOverlayStops; }
void RuntimeAdapterFixtureSha256AllocationCheckpoint(unsigned checkpoint) {
    if (sha256AllocationFaultPoint == checkpoint) throw std::bad_alloc{};
}
namespace platform::win32 {
    float RuntimeAdapterFixtureViewport();
    float RuntimeAdapterFixtureAutoViewport();
    bool RuntimeAdapterFixtureReadMemory(std::uintptr_t, void*, std::size_t);
}
namespace gameplay {
    bool RuntimeAdapterFixtureWriteAspectOnly(std::uintptr_t, std::uintptr_t,
        float, WritablePredicate);
#ifdef RUNTIME_AUTHORITY_CUTOVER_FIXTURE
    CameraWriterResolution RuntimeAdapterFixtureResolveCameraWriter(void*, bool);
#endif
}
#ifdef RUNTIME_AUTHORITY_CUTOVER_FIXTURE
namespace {
    std::expected<safetyhook::MidHook, safetyhook::MidHook::Error>
        CreateFixtureWriterPostStoreHook(void*, safetyhook::MidHookFn, safetyhook::MidHook::Flags);
}
#define ResolveCameraWriter RuntimeAdapterFixtureResolveCameraWriter
#define RUNTIME_ADAPTER_CREATE_WRITER_POST_STORE_HOOK CreateFixtureWriterPostStoreHook
#endif
#define ReadCurrentProcessClientViewportAspect RuntimeAdapterFixtureViewport
#define ReadClientViewportAspect RuntimeAdapterFixtureAutoViewport
#define NotifyOverlayCameraStatePublished RuntimeAdapterFixtureWake
#define ReadMemory RuntimeAdapterFixtureReadMemory
#define RUNTIME_ADAPTER_ZOOM_ENABLE(hook, ordinal) RuntimeAdapterZoomEnable((hook), (ordinal))
#define RUNTIME_ADAPTER_ZOOM_SAFE_READ(address, value) RuntimeAdapterFixtureZoomSafeRead((address), (value))
#define RUNTIME_ADAPTER_INITIALIZE_THREAD_CALL(parameter) RuntimeAdapterFixtureInitializeThreadCall((parameter))
#define RUNTIME_ADAPTER_INITIALIZATION_FAILURE_CLEANUP() RuntimeAdapterFixtureInitializationFailureCleanup()
#define NotifyOverlayCameraCoreFailed RuntimeAdapterOverlayCoreFailed
#define WriteAspectOnly RuntimeAdapterFixtureWriteAspectOnly
#define DIALOGUE_BOUNDARY_PROVENANCE_DIAGNOSTIC
#ifndef RUNTIME_AUTHORITY_CUTOVER_FIXTURE
#define RUNTIME_LEGACY_LIFECYCLE_CHARACTERIZATION
#endif
#include "../../src/plugin/runtime.cpp"
#undef ResolveCameraWriter
#undef RUNTIME_ADAPTER_CREATE_WRITER_POST_STORE_HOOK
#undef RUNTIME_LEGACY_LIFECYCLE_CHARACTERIZATION
#undef WriteAspectOnly
#undef RUNTIME_ADAPTER_ZOOM_ENABLE
#undef RUNTIME_ADAPTER_ZOOM_SAFE_READ
#undef RUNTIME_ADAPTER_INITIALIZE_THREAD_CALL
#undef RUNTIME_ADAPTER_INITIALIZATION_FAILURE_CLEANUP
#undef NotifyOverlayCameraCoreFailed
#undef ReadMemory
#undef NotifyOverlayCameraStatePublished
#undef ReadClientViewportAspect
#undef ReadCurrentProcessClientViewportAspect
#include "../../src/plugin/dll_entry.cpp"

namespace {
    void RuntimeAdapterNativeResetBarrierCallback(SafetyHookContext& context) {
        nativeResetCallbackEntered.store(true, std::memory_order_release);
        const auto deadline = GetTickCount64() + 3000;
        while (!nativeResetCallbackRelease.load(std::memory_order_acquire) &&
            GetTickCount64() < deadline)
            Sleep(1);
        auto correctionLock = g_cameraCorrectionGate.Acquire();
        if (!g_stopping.load(std::memory_order_acquire) &&
            g_cameraWriterHookGate.load(std::memory_order_acquire)) {
            context.xmm0.f32[0] = 123.0f;
            g_runtimeInitializationComplete.store(true, std::memory_order_release);
            nativeResetCallbackMutated.store(true, std::memory_order_release);
        }
    }

    void RuntimeAdapterSelfResetCallback(SafetyHookContext&) {
        ResetAllRuntimeResources();
        nativeSelfResetClosed.store(g_nativeCallbackAdmission.IsClosed() && g_stopping,
            std::memory_order_release);
        nativeSelfResetReturned.store(true, std::memory_order_release);
    }
}

#include <iostream>
#include <thread>
#include <chrono>
#include <stdexcept>
#include <future>
#include <spdlog/sinks/base_sink.h>

plugin::detail::RuntimeState* RuntimeOwnerFromSeparateTranslationUnit() noexcept;
namespace safetyhook {
    extern "C" bool SafetyHookTestShutdownTrapBypass();
    extern "C" bool SafetyHookTestVehAdmission();
    extern "C" bool SafetyHookTestVehTransactionIsolation();
}

namespace {
    float fixtureViewport = 21.5f / 9.0f;
    unsigned wakes{};
    bool wakeHeldGate{};
    bool wakeSawPublication{};
    SafetyHookContext* currentContext{};
    float xmmAtWake{};
    float xmm1AtWake{};
    bool diagnosticMode{};
    std::vector<std::string> observedLogs;
    unsigned logCalls{};
    unsigned restorationLogCalls{};
    bool logHeldGate{};
    enum class NativeEffect { Read, WriteAspect, Wake };
    struct NativeEvent { NativeEffect effect; std::uintptr_t address; bool succeeded; };
    std::vector<NativeEvent> nativeEvents;
    bool aspectWriteSucceeded{};
    bool refuseReadback{};
    bool throwOnZoomSafeRead{};
    unsigned safetyHookVirtualProtectCalls{};
    unsigned safetyHookFailVirtualProtectAt{};
    unsigned safetyHookFailVirtualProtectAtSecond{};
    bool safetyHookFailAfterVirtualProtect{};
    unsigned safetyHookFlushCalls{};
    unsigned safetyHookFailFlushAt{};
    bool safetyHookRefuseVeh{};
    enum class StartupFault { Early, Partial };
    StartupFault startupFault{StartupFault::Early};
    bool startupCleanupThrows{};
    unsigned startupCleanupCalls{};
    HANDLE startupWorkerDone{};
    std::atomic<bool> startupWorkerEntryReturned{};
    struct SafetyHookAllocationRelease { void* address; std::size_t size; bool returned; };
    struct SafetyHookDelayedExecuteCall {
        unsigned (*entry)();
        HANDLE start;
        unsigned result{};
        DWORD error{};
    };
    DWORD WINAPI SafetyHookDelayedExecuteWorker(void* parameter);
    std::vector<SafetyHookAllocationRelease> safetyHookAllocationReleases;
    bool safetyHookInjectOwnedAllocationBadAlloc{};
    void* safetyHookInjectedAllocationAddress{};
    std::size_t safetyHookInjectedAllocationSize{};
    std::atomic<PVECTORED_EXCEPTION_HANDLER> safetyHookVehCallback{};
    std::atomic<bool> safetyHookDelayExecuteFault{};
    std::atomic<unsigned> safetyHookDelayedFaultCount{};
    unsigned safetyHookExpectedDelayedFaults{};
    std::atomic<std::uintptr_t> safetyHookDelayedFaultAddress{};
    HANDLE safetyHookNxReadyEvent{};
    HANDLE safetyHookFaultsEnteredEvent{};
    HANDLE safetyHookReleaseFaultsEvent{};
    HANDLE safetyHookRxRestoredEvent{};
    std::atomic<bool> safetyHookDelayedFaultTimedOut{};
    std::atomic<bool> safetyHookHoldPrewriteProtection{};
    std::atomic<bool> safetyHookPrewriteProtectionTimedOut{};
    std::uintptr_t safetyHookPrewriteTarget{};
    HANDLE safetyHookPrewriteProtectionChangedEvent{};
    HANDLE safetyHookContinuePrewriteProtectionEvent{};
    HANDLE safetyHookRouteObservedEvent{};
    HANDLE safetyHookReleaseRouteEvent{};
    std::atomic<bool> safetyHookRouteCallbackTimedOut{};
    struct SafetyHookRetryGenerationCall {
        unsigned (*entry)();
        HANDLE nxReady;
        HANDLE firstCallDone;
        HANDLE secondCallStart;
        unsigned results[2]{};
        DWORD errors[2]{};
    };
    struct SafetyHookEnableThreadCall {
        safetyhook::MidHook* hook{};
        HANDLE done{};
        bool succeeded{};
    };
    DWORD WINAPI SafetyHookRetryGenerationWorker(void* parameter);
    DWORD WINAPI SafetyHookEnableThread(void* parameter);
    void SafetyHookNativeRouteBarrier();
    void SafetyHookNoopMidCallback(SafetyHookContext&);
    std::uintptr_t fixtureSource{};
    class ObservingSink : public spdlog::sinks::base_sink<std::mutex> {
        void sink_it_(const spdlog::details::log_msg& message) override {
            observedLogs.emplace_back(message.payload.data(), message.payload.size());
            ++logCalls;
            if (std::string_view(message.payload.data(), message.payload.size()).starts_with("RESTORATION_STATE "))
                ++restorationLogCalls;
            logHeldGate |= g_cameraCorrectionGate.IsHeldByCurrentThread();
        }
        void flush_() override {}
    };
    void Check(bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    }

    constexpr wchar_t ProductionInputFixtureClass[] =
        L"CameraTweaks.ProductionOverlayWindowProcFixture";
    constexpr wchar_t ProductionInputFixtureProperty[] =
        L"CameraTweaks.ProductionOverlayWindowProcFixture.Probe";
    constexpr LRESULT ProductionNativeResult = 0x6A1;
    struct ProductionInputWndProcProbe {
        unsigned calls{};
        UINT lastMessage{};
        WPARAM lastWParam{};
        LPARAM lastLParam{};
        bool nestedFocus{};
        bool nested{};
        bool closeMenuOnNestedFocus{};
        bool reconcileDuringCancel{};
        bool readmittedDuringCancel{};
        bool readmittedDuringNestedCapture{};
        bool readmittedDuringGeometry{};
        HWND moveCursorOnHitTest{};
        overlay::test::NativeInputFixture* fixture{};
        unsigned cursorReturns{};
    };

    LRESULT CALLBACK ProductionInputNativeWndProc(HWND window, UINT message,
        WPARAM wParam, LPARAM lParam)
    {
        auto* probe = static_cast<ProductionInputWndProcProbe*>(
            GetPropW(window, ProductionInputFixtureProperty));
        if (!probe) return DefWindowProcW(window, message, wParam, lParam);
        ++probe->calls;
        if (message == WM_CANCELMODE && probe->reconcileDuringCancel) {
            SendMessageW(window, WM_CAPTURECHANGED, 0, 0);
            overlay::test::ProcessProductionInputCommands();
            probe->readmittedDuringCancel = overlay::test::ReconcileProductionInput();
        }
        if (message == WM_CAPTURECHANGED && probe->reconcileDuringCancel)
            probe->readmittedDuringNestedCapture = overlay::test::ReconcileProductionInput();
        if (message == WM_WINDOWPOSCHANGED && probe->fixture)
            probe->readmittedDuringGeometry = overlay::test::ReconcileProductionInput();
        if (message == WM_NCHITTEST && probe->fixture) {
            if (probe->moveCursorOnHitTest)
                probe->fixture->cursorWindow = probe->moveCursorOnHitTest;
            return HTCLIENT;
        }
        if (message == WM_SETCURSOR && probe->fixture) {
            ++probe->cursorReturns;
            probe->fixture->cursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
            return TRUE;
        }
        if (message == WM_SETFOCUS || message == WM_KILLFOCUS ||
            message == WM_ACTIVATEAPP || message == WM_ACTIVATE) {
            const auto receivedMessage = message;
            const auto receivedWParam = wParam;
            const auto receivedLParam = lParam;
            if (message == WM_SETFOCUS && probe->nestedFocus && !probe->nested) {
                probe->nested = true;
                SendMessageW(window, WM_KILLFOCUS, 0xABCD, 0x1234);
                probe->nested = false;
                if (probe->closeMenuOnNestedFocus)
                    overlay::test::SetProductionOverlayMenuState(false, false);
            }
            probe->lastMessage = receivedMessage;
            probe->lastWParam = receivedWParam;
            probe->lastLParam = receivedLParam;
        } else {
            probe->lastMessage = message;
            probe->lastWParam = wParam;
            probe->lastLParam = lParam;
        }
        return ProductionNativeResult;
    }

    void ProductionOverlayWindowProcInput()
    {
        Check(diagnostics::Enabled() == diagnosticMode,
            "OverlayWindowProc fixture Diagnostics state mismatch");
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = &ProductionInputNativeWndProc;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.lpszClassName = ProductionInputFixtureClass;
        Check(RegisterClassW(&windowClass) != FALSE,
            "Could not register production WndProc fixture class");
        HWND firstWindow{};
        HWND reboundWindow{};
        struct Cleanup {
            HWND& first;
            HWND& rebound;
            HINSTANCE instance;
            ~Cleanup() {
                overlay::test::SetNativeInputFixture(nullptr);
                overlay::test::SelectProductionInputBinding(nullptr);
                overlay::test::SetProductionOverlayMenuState(false, false);
                overlay::test::ResetProductionInputFixture();
                if (first) DestroyWindow(first);
                if (rebound) DestroyWindow(rebound);
                UnregisterClassW(ProductionInputFixtureClass, instance);
            }
        } cleanup{firstWindow, reboundWindow, windowClass.hInstance};
        ProductionInputWndProcProbe firstProbe{};
        ProductionInputWndProcProbe reboundProbe{};
        firstWindow = CreateWindowExW(0, ProductionInputFixtureClass, L"",
            WS_POPUP, 0, 0, 32, 32, nullptr, nullptr,
            windowClass.hInstance, nullptr);
        reboundWindow = CreateWindowExW(0, ProductionInputFixtureClass, L"",
            WS_POPUP, 0, 0, 32, 32, nullptr, nullptr,
            windowClass.hInstance, nullptr);
        Check(firstWindow && reboundWindow,
            "Could not create production WndProc fixture HWNDs");
        Check(SetPropW(firstWindow, ProductionInputFixtureProperty, &firstProbe) &&
            SetPropW(reboundWindow, ProductionInputFixtureProperty, &reboundProbe),
            "Could not publish native WndProc probes");
        Check(overlay::test::InstallProductionInputBinding(firstWindow,
                &ProductionInputNativeWndProc, true) &&
            overlay::test::InstallProductionInputBinding(reboundWindow,
                &ProductionInputNativeWndProc, false),
            "Could not install actual OverlayWindowProc on fixture HWNDs");
        overlay::test::SetProductionOverlayMenuState(false, false);
        const HWND foregroundBefore = GetForegroundWindow();
        const HWND focusBefore = GetFocus();
        const HWND captureBefore = GetCapture();
        const HCURSOR cursorBefore = GetCursor();
        RECT clipBefore{};
        Check(GetClipCursor(&clipBefore) != FALSE,
            "Could not snapshot native cursor clipping state");

        const auto sendFirst = [firstWindow](UINT message, WPARAM wp = 0, LPARAM lp = 0) {
            return SendMessageW(firstWindow, message, wp, lp);
        };
        const auto sendRebound = [reboundWindow](UINT message, WPARAM wp = 0, LPARAM lp = 0) {
            return SendMessageW(reboundWindow, message, wp, lp);
        };
        const auto expectForwarded = [&](HWND window, ProductionInputWndProcProbe& probe,
            UINT message, WPARAM wp, LPARAM lp, const char* reason) {
            const auto before = probe.calls;
            const auto result = SendMessageW(window, message, wp, lp);
            Check(result == ProductionNativeResult && probe.calls == before + 1 &&
                probe.lastMessage == message && probe.lastWParam == wp &&
                probe.lastLParam == lp, reason);
        };

        expectForwarded(firstWindow, firstProbe, WM_INPUT, 0x11, 0x2222,
            "Closed Overlay did not transparently forward WM_INPUT");
        expectForwarded(firstWindow, firstProbe, WM_KEYUP, VK_F11, 0x3333,
            "Closed Overlay changed native keyboard dispatch");
        expectForwarded(firstWindow, firstProbe, WM_SETCURSOR,
            reinterpret_cast<WPARAM>(firstWindow), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE),
            "Closed Overlay did not forward WM_SETCURSOR");
        Check(!overlay::test::ProductionInputCaptureReady() &&
            !overlay::test::ProductionCursorOwnershipPending(firstWindow),
            "Closed Overlay changed production readiness or cursor ownership");

        const auto beforeStartupProbe = firstProbe.calls;
        Check(sendFirst(overlay::StartupGameDataProbeMessage, 0x44, 0x5555) == 0 &&
            firstProbe.calls == beforeStartupProbe,
            "Startup probe did not follow its production private-message route");
        Check(!overlay::test::ProductionInputCaptureReady() &&
            !overlay::test::ProductionCursorOwnershipPending(firstWindow),
            "Startup notification activated native input ownership");

        overlay::test::NativeInputFixture fixture{firstWindow, firstWindow};
        firstProbe.fixture = &fixture;
        overlay::test::SetNativeInputFixture(&fixture);
        std::vector<const char*> failures;
        const auto verify = [&](bool result, const char* description) {
            if (!result) failures.push_back(description);
        };
        Check(sendFirst(WM_LBUTTONDOWN) == ProductionNativeResult,
            "Native press was not delivered before opening");
        constexpr LPARAM escapeScan = 1L << 16;
        Check(sendFirst(WM_KEYDOWN, VK_ESCAPE, escapeScan) == ProductionNativeResult,
            "Native Escape press was not delivered before opening");
        fixture.presentationReady = true;
        overlay::test::SetProductionOverlayMenuState(true, true);
        Check(overlay::test::ReconcileProductionInput(), "Capture-ready fixture admission failed");
        verify(sendFirst(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(5, 5)) == ProductionNativeResult,
            "Native drag lost motion on opening");
        verify(sendFirst(WM_LBUTTONUP) == ProductionNativeResult,
            "Native release swallowed on opening");
        verify(sendFirst(WM_KEYUP, VK_ESCAPE, escapeScan) == ProductionNativeResult,
            "Native Escape release swallowed on opening");
        verify(sendFirst(WM_KEYDOWN, VK_ESCAPE, escapeScan) == 0 &&
            sendFirst(WM_CHAR, VK_ESCAPE, escapeScan) == 0,
            "Overlay Escape press leaked to the game or produced a native character");
        Check(sendFirst(WM_RBUTTONDOWN) == 0, "Overlay press was not captured");
        overlay::test::SetProductionOverlayMenuState(false, false);
        overlay::test::ReconcileProductionInput();
        verify(sendFirst(WM_RBUTTONUP) == 0, "Overlay release escaped on closing");
        verify(sendFirst(WM_KEYUP, VK_ESCAPE, escapeScan) == 0,
            "Overlay Escape release escaped on closing");

        overlay::test::SetProductionOverlayMenuState(true, true);
        Check(overlay::test::ReconcileProductionInput(), "Could not reopen capture-ready fixture");
        RAWINPUT mixed{};
        mixed.header.dwType = RIM_TYPEMOUSE;
        mixed.data.mouse.lLastX = 6;
        mixed.data.mouse.usButtonFlags = RI_MOUSE_LEFT_BUTTON_UP | RI_MOUSE_WHEEL;
        mixed.data.mouse.usButtonData = WHEEL_DELTA;
        fixture.rawInput = &mixed;
        verify(sendFirst(WM_INPUT, RIM_INPUTSINK, reinterpret_cast<LPARAM>(&mixed)) ==
            ProductionNativeResult, "Mixed raw mouse packet was swallowed");
        fixture.rawInput = nullptr;

        fixture.cursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        const auto cursorWParam = reinterpret_cast<WPARAM>(firstWindow);
        const auto cursorLParam = MAKELPARAM(HTCLIENT, WM_MOUSEMOVE);
        Check(sendFirst(WM_SETCURSOR, cursorWParam, cursorLParam) == TRUE &&
            !fixture.cursor && overlay::test::ProductionCursorOwnershipPending(firstWindow),
            "Admitted WndProc did not record its cursor change");
        overlay::test::SetProductionOverlayMenuState(false, false);
        overlay::test::ReconcileProductionInput();
        fixture.cursorWindow = reboundWindow;
        overlay::test::DispatchProductionCursorReturn(firstWindow);
        verify(overlay::test::ProductionCursorOwnershipPending(firstWindow),
            "Cursor return obligation lost while pointer was temporarily outside");
        fixture.cursorWindow = firstWindow;
        firstProbe.moveCursorOnHitTest = reboundWindow;
        overlay::test::DispatchProductionCursorReturn(firstWindow);
        verify(overlay::test::ProductionCursorOwnershipPending(firstWindow) &&
            !fixture.cursor && !firstProbe.cursorReturns,
            "Cursor return ignored a changed hit target during native hit testing");
        firstProbe.moveCursorOnHitTest = nullptr;
        fixture.cursorWindow = firstWindow;
        fixture.captureWindow = firstWindow;
        overlay::test::DispatchProductionCursorReturn(firstWindow);
        verify(overlay::test::ProductionCursorOwnershipPending(firstWindow) &&
            !fixture.cursor && !firstProbe.cursorReturns,
            "Cursor return interfered with native mouse capture");
        fixture.captureWindow = nullptr;
        overlay::test::DispatchProductionCursorReturn(firstWindow);
        verify(fixture.cursor && firstProbe.cursorReturns == 1 &&
            !overlay::test::ProductionCursorOwnershipPending(firstWindow),
            "Cursor return did not retry exactly once");

        overlay::test::SetProductionOverlayMenuState(true, true);
        Check(overlay::test::ReconcileProductionInput(), "Could not admit before native cancellation");
        firstProbe.reconcileDuringCancel = true;
        Check(sendFirst(WM_CANCELMODE) == ProductionNativeResult, "Cancellation was not forwarded");
        verify(!firstProbe.readmittedDuringCancel && !firstProbe.readmittedDuringNestedCapture,
            "Overlay readmitted inside native cancellation or nested capture change");
        firstProbe.reconcileDuringCancel = false;
        overlay::test::ProcessProductionInputCommands();
        verify(overlay::test::ProductionInputCaptureReady(), "Overlay did not readmit after cancellation completed");
        Check(sendFirst(WM_WINDOWPOSCHANGED) == ProductionNativeResult, "Geometry was not forwarded");
        verify(!firstProbe.readmittedDuringGeometry &&
            !overlay::test::ReconcileProductionInput(),
            "Overlay readmitted before native geometry and presentation refresh completed");
        firstProbe.fixture = nullptr;
        overlay::test::SetProductionOverlayMenuState(false, false);
        overlay::test::ReconcileProductionInput();
        overlay::test::SetNativeInputFixture(nullptr);
        for (const auto* failure : failures) std::cerr << failure << '\n';
        Check(failures.empty(), "Capture-ready native input regressions");

        overlay::test::SetProductionOverlayMenuState(true, false);
        expectForwarded(firstWindow, firstProbe, WM_INPUT, 0x22, 0x6666,
            "Menu requested before input readiness captured native input");
        overlay::test::SetProductionOverlayMenuState(false, false);
        expectForwarded(firstWindow, firstProbe, WM_SETCURSOR, 0, 0,
            "Closing before input readiness changed native cursor state");

        firstProbe.nestedFocus = true;
        for (unsigned repeat = 0; repeat < 8; ++repeat) {
            const UINT messages[] = {WM_ACTIVATEAPP, WM_ACTIVATE, WM_KILLFOCUS,
                WM_SETFOCUS, WM_ACTIVATE, WM_ACTIVATEAPP};
            const WPARAM values[] = {FALSE, WA_INACTIVE, 0, 0, WA_ACTIVE, TRUE};
            for (unsigned index = 0; index < std::size(messages); ++index) {
                const auto before = firstProbe.calls;
                const LPARAM lp = static_cast<LPARAM>(0x1000 + repeat * 16 + index);
                const auto result = sendFirst(messages[index], values[index], lp);
                const auto expectedCalls = before +
                    ((messages[index] == WM_SETFOCUS) ? 2u : 1u);
                Check(result == ProductionNativeResult &&
                    firstProbe.calls == expectedCalls &&
                    firstProbe.lastMessage == messages[index] &&
                    firstProbe.lastWParam == values[index] &&
                    firstProbe.lastLParam == lp,
                    "Production focus/activation transition changed native dispatch");
            }
        }
        Check(!overlay::test::ProductionInputCaptureReady() &&
            !overlay::test::ProductionCursorOwnershipPending(firstWindow),
            "Repeated or nested focus transitions created native ownership");

        overlay::test::SetProductionOverlayMenuState(true, true);
        firstProbe.closeMenuOnNestedFocus = true;
        const auto beforeNestedClose = firstProbe.calls;
        Check(sendFirst(WM_SETFOCUS, 0x77, 0x8888) == ProductionNativeResult &&
            firstProbe.calls == beforeNestedClose + 2 &&
            firstProbe.lastMessage == WM_SETFOCUS && firstProbe.lastWParam == 0x77 &&
            firstProbe.lastLParam == 0x8888,
            "Opening/closing the menu during nested focus altered native dispatch");
        firstProbe.closeMenuOnNestedFocus = false;
        overlay::test::SetProductionOverlayMenuState(false, false);

        Check(overlay::test::SelectProductionInputBinding(reboundWindow),
            "Could not switch the current production input binding to the new HWND");
        expectForwarded(firstWindow, firstProbe, WM_INPUT, 0x33, 0x9999,
            "Stale HWND binding intercepted native input after rebind");
        expectForwarded(reboundWindow, reboundProbe, WM_INPUT, 0x44, 0xAAAA,
            "New HWND binding changed native input while Overlay was closed");
        overlay::test::SetProductionOverlayMenuState(true, true);
        expectForwarded(reboundWindow, reboundProbe, WM_SETCURSOR, 0, 0,
            "New HWND binding changed cursor without completed presentation readiness");
        Check(!overlay::test::ProductionInputCaptureReady() &&
            !overlay::test::ProductionCursorOwnershipPending(reboundWindow),
            "Rebind or menu transition established capture without production readiness");
        RECT clipAfter{};
        Check(GetClipCursor(&clipAfter) != FALSE &&
            GetForegroundWindow() == foregroundBefore && GetFocus() == focusBefore &&
            GetCapture() == captureBefore && GetCursor() == cursorBefore &&
            std::memcmp(&clipAfter, &clipBefore, sizeof(RECT)) == 0,
            "Production OverlayWindowProc altered native focus, capture, cursor, or clipping");

        Check(overlay::test::SelectProductionInputBinding(nullptr),
            "Could not revoke current production input binding");
        expectForwarded(reboundWindow, reboundProbe, WM_INPUT, 0x55, 0xBBBB,
            "Partial initialization with no current binding did not fail open");
        overlay::test::SetProductionOverlayMenuState(false, false);
        Check(overlay::test::ResetProductionInputFixture(),
            "Production WndProc fixture did not restore native window procedures");
        std::cout << "production_overlay_wndproc diagnostic="
            << (diagnosticMode ? "on" : "off") << ": PASS\n";
    }

    void PartialImGuiCleanup() {
        Microsoft::WRL::ComPtr<ID3D11Device> device;
        constexpr D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_9_1;
        // Software-only device: the production vs_4_0 pipeline requires >=10_0.
        // This fails after real device/context ownership, without a window/target.
        const auto hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT, &level, 1, D3D11_SDK_VERSION,
            device.GetAddressOf(), nullptr, nullptr);
        Check(SUCCEEDED(hr), "WARP partial-initialization fixture device creation failed");
        Check(overlay::RendererOwnershipTestAccess::VerifyPartialBackendCleanup(device.Get()),
            "DetachImGui must release real partial backend ownership before destroying context");
        device.Reset();
    }
    void Near(float a, float b, const char* message) {
        if (!std::isfinite(a) || std::fabs(a - b) >= 0.0002f)
            std::cerr << message << " actual=" << a << " expected=" << b << std::endl;
        Check(std::isfinite(a) && std::fabs(a - b) < 0.0002f, message);
    }
    struct Memory {
        std::uint8_t* bytes = static_cast<std::uint8_t*>(VirtualAlloc(
            nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        Memory() { Check(bytes != nullptr, "VirtualAlloc"); std::memset(bytes, 0xA5, 4096); }
        ~Memory() { VirtualFree(bytes, 0, MEM_RELEASE); }
        std::uintptr_t Address() const { return reinterpret_cast<std::uintptr_t>(bytes); }
        template<typename T> void Put(std::size_t offset, T value) { std::memcpy(bytes + offset, &value, sizeof(value)); }
        template<typename T> T Get(std::size_t offset) const { T value{}; std::memcpy(&value, bytes + offset, sizeof(value)); return value; }
        void Protect(DWORD protection) { DWORD previous{}; Check(VirtualProtect(bytes, 4096, protection, &previous) != FALSE, "VirtualProtect"); }
    };
    SafetyHookContext Context(Memory& source, Memory& output, float fov = 90.0f) {
        SafetyHookContext context;
        std::memset(&context, 0x5A, sizeof(context));
        context.rsi = source.Address(); context.rbx = output.Address();
        context.rax = source.Address(); context.rcx = source.Address();
        context.rip = 0x123400; context.rflags = 0x202;
        context.xmm0.f32[0] = fov; context.xmm6.f32[0] = fov;
        return context;
    }
    void UnchangedContext(const SafetyHookContext& before, const SafetyHookContext& after,
        bool xmm0 = false, bool xmm1 = false, bool rip = false) {
        auto expected = before;
        if (xmm0) expected.xmm0.f32[0] = after.xmm0.f32[0];
        if (xmm1) expected.xmm1.f32[0] = after.xmm1.f32[0];
        if (rip) expected.rip = after.rip;
        Check(std::memcmp(&expected, &after, sizeof(expected)) == 0, "Unexpected register/lane modification");
        Check(!g_cameraCorrectionGate.IsHeldByCurrentThread(), "Callback retained correction gate");
        Check(&g_cameraCorrectionGate == &g_runtime.cameraCorrectionGate, "Gate owner differs");
        Check(&plugin::detail::GetRuntimeState() == &g_runtime,
            "Private runtime binding resolved a different RuntimeState owner");
        Check(RuntimeOwnerFromSeparateTranslationUnit() == &g_runtime,
            "Separate translation unit resolved a different RuntimeState owner");
        Check(&plugin::detail::GetRuntimeState().cameraCorrectionGate ==
            &g_cameraCorrectionGate, "Correction gate is not on the bound owner");
        Check(&plugin::detail::GetRuntimeState().hooks == &g_hooks,
            "HookSet is not on the bound owner");
        Check(&g_coordinator == &g_runtime.coordinator, "Coordinator owner differs");
    }
    void Setup(Memory& source) {
        Check(g_nativeCallbackAdmission.Open(),
            "Native callback admission did not begin in its closed state");
        diagnostics::SetEnabled(diagnosticMode);
        InitializeCinematicContinuationDiagnostics(diagnosticMode);
        Check((GetCinematicContinuationTrace() != nullptr) == diagnosticMode,
            "Cinematic continuation trace allocation did not follow startup Diagnostics gate");
        nativeEvents.reserve(1024);
        fixtureSource = source.Address();
        g_logger = std::make_shared<spdlog::logger>("runtime-adapter-fixture", std::make_shared<ObservingSink>());
        g_runtimeInitializationComplete = true;
        g_cameraWriterHookGate = true; g_cinematicHookGate = true;
        g_dialogueNonNativeCapabilityAvailable = true;
        g_dialogueBoundaryHookAvailable = true;
        g_runtimeGameplayMode = config::GameplayMode::HorPlus;
        g_runtimeCinematicPolicy = config::CinematicAspectPolicy::Forced21x9;
        source.Put(kAspectOffset, fixtureViewport);
        source.Put(kFlagsOffset, std::uint8_t{4});
        source.Put(kCameraWorldFovOffset, 90.0f);
        source.Put(0x234, 90.0f); source.Put(0x2C, 70.0f);
        g_runtime.zoomObserverAvailable.store(true);
        g_runtime.snapshotZoomObservationValid.store(true);
    }
    plugin::OverlaySemanticSnapshot ReadFacts() {
        plugin::OverlaySemanticSnapshot snapshot{};
        Check(ReadOverlaySemanticSnapshot(snapshot, nullptr), "Actual semantic reader refused");
        Check(snapshot.cameraStateValid, "No actual shared publication");
        return snapshot;
    }
    void Writer(SafetyHookContext& context) {
        currentContext = &context;
        SafeMidHookEntry<&ReplayManualTransition>(context);
        currentContext = nullptr;
    }
    void DialogueCallback(SafetyHookContext& context) {
        currentContext = &context;
        TraceDialogueBoundary(context);
        currentContext = nullptr;
    }
    template <typename T>
    bool RuntimeAdapterFixtureZoomSafeRead(std::uintptr_t address, T& value) {
        if (throwOnZoomSafeRead) {
            throwOnZoomSafeRead = false;
            throw std::runtime_error("injected Zoom memory-read exception");
        }
        return platform::win32::ReadMemory(address, &value, sizeof(value));
    }
    DWORD RuntimeAdapterFixtureInitializeThreadCall(void*) {
        if (startupTryUnpinned) return Initialize(nullptr);
        if (startupFault == StartupFault::Partial) {
            g_runtimeInitializationComplete.store(true, std::memory_order_release);
            g_cameraWriterHookGate.store(true, std::memory_order_release);
            g_cinematicHookGate.store(true, std::memory_order_release);
            g_runtime.overlayStartupSucceeded.store(true, std::memory_order_release);
        }
        throw std::runtime_error(startupFault == StartupFault::Partial
            ? "injected partial startup failure" : "injected early startup failure");
    }
    void RuntimeAdapterFixtureInitializationFailureCleanup() {
        ++startupCleanupCalls;
        if (startupCleanupThrows)
            throw std::runtime_error("injected secondary cleanup failure");
        ResetAllRuntimeResources();
    }
    DWORD WINAPI RuntimeAdapterStartupFailureWorker(void*) {
        plugin::InitializeThread(nullptr);
        startupWorkerEntryReturned.store(true, std::memory_order_release);
        if (startupWorkerDone) SetEvent(startupWorkerDone);
        return 0;
    }
    void StartupFailure(const std::string& scenario) {
        if (scenario == "startup-fatal-early") {
#if defined(OVERLAY_STARTUP_JOURNAL)
            const auto before = diagnostics::startup_journal::next.load();
            startupTryUnpinned = true;
            Check(!g_module && plugin::InitializeThread(nullptr) == ERROR_FUNCTION_FAILED &&
                diagnostics::startup_journal::next.load() == before &&
                !diagnostics::startup_journal::logger,
                "Unpinned initialization started the asynchronous startup journal");
            startupTryUnpinned = false;
            std::puts("startup_journal_requires_residency=PASS");
#endif
        }
        startupFault = scenario == "startup-fatal-early"
            ? StartupFault::Early : StartupFault::Partial;
        startupCleanupThrows = scenario == "startup-fatal-cleanup-throws";
        startupCleanupCalls = 0;
        startupOverlayStops = 0;
        startupWorkerEntryReturned.store(false, std::memory_order_release);
        g_runtimeInitializationComplete.store(false, std::memory_order_release);
        g_stopping.store(false, std::memory_order_release);
        g_cameraWriterHookGate.store(false, std::memory_order_release);
        g_cinematicHookGate.store(false, std::memory_order_release);
        g_runtime.overlayStartupSucceeded.store(false, std::memory_order_release);

        if (scenario == "startup-fatal-retained-worker") {
            startupFault = StartupFault::Partial;
            startupWorkerDone = CreateEventW(nullptr, TRUE, FALSE, nullptr);
            Check(startupWorkerDone && CreateWorkerStopEvent() &&
                g_workers.Start(&RuntimeAdapterStartupFailureWorker),
                "Retained startup-worker fixture setup failed");
            Check(WaitForSingleObject(startupWorkerDone, 3000) == WAIT_OBJECT_0,
                "Fatal initialization worker timed out");
            Check(startupWorkerEntryReturned.load(std::memory_order_acquire) &&
                g_workers.WorkerCount() == 1 && g_stopping &&
                !g_runtimeInitializationComplete && !g_cameraWriterHookGate &&
                !g_cinematicHookGate && !g_runtime.overlayStartupSucceeded &&
                startupCleanupCalls == 1 && startupOverlayStops == 1,
                "Failed self-join lost worker ownership or repeated cleanup");
            ResetAllRuntimeResources();
            Check(g_workers.WorkerCount() == 0, "Retained startup worker was not joined");
            CloseHandle(startupWorkerDone);
            startupWorkerDone = nullptr;
            return;
        }

        if (scenario == "startup-fatal-cleanup-throws") startupCleanupThrows = true;
        const DWORD result = plugin::InitializeThread(nullptr);
        Check(result == ERROR_UNHANDLED_EXCEPTION && startupCleanupCalls == 1 &&
            g_stopping && !g_runtimeInitializationComplete && !g_cameraWriterHookGate &&
            !g_cinematicHookGate && !g_runtime.overlayStartupSucceeded,
            "Fatal thread exception escaped containment or left readiness open");
        Check(startupOverlayStops == (startupFault == StartupFault::Partial ? 1u : 0u),
            "Fatal core startup must stop its Overlay owner exactly once");
        if (scenario == "startup-fatal-cleanup-throws")
            Check(g_runtimeInitializationComplete == false,
                "Secondary cleanup exception reopened initialization readiness");
    }
    void ZoomInCallback(SafetyHookContext& context) {
        SafeMidHookEntry<&TraceZoomIn>(context);
    }
    void ZoomOutCallback(SafetyHookContext& context) {
        SafeMidHookEntry<&TraceZoomOut>(context);
    }
    void Gameplay(const std::string& scenario) {
        Memory source, output; Setup(source);
        if (scenario == "writer-native") { fixtureViewport = kNativeAspect; source.Put(kAspectOffset, kNativeAspect); }
        if (scenario == "writer-combine" || scenario == "writer-combine-readonly" || scenario == "writer-combine-invalid-viewport" || scenario == "writer-combine-readback-failure") {
            g_runtimeGameplayMode = config::GameplayMode::RuntimeCombine;
            source.Put(kAspectOffset, kNativeAspect);
        }
        if (scenario == "writer-aspect") g_runtimeGameplayMode = config::GameplayMode::AspectRecalculation;
        if (scenario == "writer-off") g_runtimeGameplayEnabled = false;
        if (scenario == "writer-gate-off") g_cameraWriterHookGate = false;
        if (scenario == "writer-stopping") g_stopping = true;
        if (scenario == "writer-invalid-fov") source.Put(kCameraWorldFovOffset, std::numeric_limits<float>::quiet_NaN());
        if (scenario == "writer-combine-invalid-viewport") fixtureViewport = std::numeric_limits<float>::quiet_NaN();
        if (scenario == "writer-combine-readback-failure") refuseReadback = true;
        if (scenario == "writer-combine-readonly") source.Protect(PAGE_READONLY);
        if (scenario == "writer-unreadable") source.Protect(PAGE_NOACCESS);
        auto context = Context(source, output);
        if (scenario == "writer-invalid-fov") context.xmm0.f32[0] = std::numeric_limits<float>::quiet_NaN();
        const auto before = context;
        std::array<std::uint8_t, 4096> outputBefore{}; std::memcpy(outputBefore.data(), output.bytes, 4096);
        std::array<std::uint8_t, 4096> sourceBefore{};
        if (scenario == "writer-unreadable") source.Protect(PAGE_READWRITE);
        std::memcpy(sourceBefore.data(), source.bytes, 4096);
        if (scenario == "writer-unreadable") source.Protect(PAGE_NOACCESS);
        Writer(context); UnchangedContext(before, context, true);
        if (scenario == "writer-unreadable") source.Protect(PAGE_READWRITE);
        for (std::size_t offset=0; offset<4096; ++offset) {
            if ((offset >= kAspectOffset && offset < kAspectOffset + sizeof(float)) || offset == kFlagsOffset) continue;
            Check(source.bytes[offset] == sourceBefore[offset], "Unexpected source-memory write outside aspect/flags");
        }
        Check(std::memcmp(outputBefore.data(), output.bytes, 4096) == 0, "Adapter wrote native RBX output memory");
        Check(g_coordinator == CoordinatorState::Gameplay, "Gameplay ownership changed");
        if (scenario == "writer-wide" || scenario == "writer-combine") {
            const auto expected = camera::HorPlus(90.0f, fixtureViewport, kNativeAspect);
            Near(context.xmm0.f32[0], expected, "Actual writer transform");
            const auto facts = ReadFacts();
            Near(facts.cameraState.evidence.currentOutputFov.value, expected, "Actual output publication");
            Check(wakes > 0 && wakeHeldGate && wakeSawPublication, "Publication/wake/gate order");
            Near(xmmAtWake, 90.0f, "Writer publication must precede XMM0 update");
            Check(facts.cameraState.evidence.nativeFov.valid, "Native role missing");
        } else if (scenario == "writer-invalid-fov") Check(std::isnan(context.xmm0.f32[0]), "Invalid FOV transformed");
        else Near(context.xmm0.f32[0], 90.0f, "Expected native pass-through");
        if (scenario == "writer-combine") {
            Near(source.Get<float>(kAspectOffset), fixtureViewport, "RuntimeCombine aspect sync");
            Check(source.Get<std::uint8_t>(kFlagsOffset) == 4, "RuntimeCombine changed flags");
            const auto telemetry = ReadFacts().cameraState.evidence;
            Check(telemetry.runtimeCombineWriteAttempted && telemetry.runtimeCombineWriteSucceeded &&
                telemetry.runtimeCombineReadbackValid && telemetry.runtimeCombineConfirmed && telemetry.runtimeCombineFovApplied,
                "Actual confirmed RuntimeCombine telemetry");
            const auto write = std::find_if(nativeEvents.begin(), nativeEvents.end(), [](auto event) {
                return event.effect == NativeEffect::WriteAspect && event.succeeded;
            });
            Check(write != nativeEvents.end(), "No actual native aspect write");
            const auto readback = std::find_if(write+1, nativeEvents.end(), [&](auto event) {
                return event.effect == NativeEffect::Read && event.address == source.Address() + kAspectOffset && event.succeeded;
            });
            Check(readback != nativeEvents.end(), "Missing readback after actual write");
            const auto wake = std::find_if(readback+1, nativeEvents.end(), [](auto event) { return event.effect == NativeEffect::Wake; });
            Check(wake != nativeEvents.end(), "Publication wake preceded write/readback");
        }
        if (scenario == "writer-combine-readback-failure") {
            Check(aspectWriteSucceeded, "Readback failure case never wrote actual aspect");
            Near(source.Get<float>(kAspectOffset), fixtureViewport, "Successful write not retained after failed readback");
            Check(!ReadFacts().cameraState.evidence.runtimeCombineConfirmed, "Failed readback treated as confirmed");
        }
        if (scenario == "writer-combine-readonly") Near(source.Get<float>(kAspectOffset), kNativeAspect, "Refused write changed aspect");
        if (scenario == "writer-gate-off" || scenario == "writer-stopping" || scenario == "writer-unreadable") Check(!g_cameraStateSnapshotValid, "Rejected callback published");
        if (scenario == "writer-wide" || scenario == "writer-combine") {
            const auto plan = ReadFacts().cameraState.evidence;
            Check(!camera::EffectiveCameraFov(plan).valid,
                "Plan incorrectly claimed an effective readback");
            // Emulate the native store, then call the actual observation adapters.
            output.Put(0x30, context.xmm0.f32[0]);
            ObserveCameraWriterPostStore(context);
            const auto stored = ReadFacts().cameraState.evidence;
            const auto effective = camera::EffectiveCameraFov(stored);
            Check(effective.valid == diagnostics::Enabled(),
                "Actual post-store publication did not respect Diagnostics gate");
            if (diagnostics::Enabled()) {
                Check(stored.writerTransaction.id != 0 &&
                    effective.writerTransactionId == stored.writerTransaction.id &&
                    effective.boundary == camera::CameraFovBoundary::PrimaryPostStore,
                    "Actual store lost writer transaction or observation boundary");
                Near(effective.value, context.xmm0.f32[0], "Actual store readback");
            }
            output.Put(0x30, context.xmm0.f32[0] - 1.0f);
            ObserveCameraWriterPostProcess(context);
            const auto post = ReadFacts();
            const auto projected = overlay::ProjectCameraIntegration(post);
            Check(projected.effectiveFovValid == diagnostics::Enabled(),
                "Overlay Effective projection disagreed with observer gate");
            if (diagnostics::Enabled()) {
                Near(projected.effectiveFov, context.xmm0.f32[0] - 1.0f,
                    "Post-helper readback was replaced with Planned Output");
                Near(post.cameraState.evidence.postStoreFov.value, context.xmm0.f32[0],
                    "Post-helper overwrote the independent post-store observation");
            }
        }
    }
    void Aspect(const std::string& scenario) {
        Memory source, output; Setup(source);
        if (scenario == "aspect-off") g_runtimeCinematicsEnabled = false;
        auto enter = Context(source, output); TraceCinematicEnter(enter);
        if (scenario == "aspect-readonly") source.Protect(PAGE_READONLY);
        if (scenario == "aspect-unreadable") source.Protect(PAGE_NOACCESS);
        auto context = Context(source, output); const auto before = context;
        ApplyCinematicAspectStore(context); UnchangedContext(before, context, false, false, true);
        Check(context.rip == before.rip + 10, "Cinematic replaced-store RIP adjustment");
        if (scenario == "aspect-off") Near(source.Get<float>(kAspectOffset), kNativeAspect, "OFF native aspect store");
        if (scenario == "aspect-wide") Near(source.Get<float>(kAspectOffset), cinematics::Forced21x9Aspect, "Configured aspect store");
        if (scenario == "aspect-readonly") Near(source.Get<float>(kAspectOffset), fixtureViewport, "Read-only aspect changed");
    }
    void Lifecycle(const std::string& scenario) {
        Memory source, output; Setup(source);
        g_gameplayRecoveryObservationAvailable = true;
        auto writer = Context(source, output); Writer(writer);
        if (scenario == "lifecycle-off") g_runtimeCinematicsEnabled = false;
        if (scenario == "lifecycle-gate-off") g_cinematicHookGate = false;
        auto context = Context(source, output); auto before = context;
        TraceCinematicEnter(context); UnchangedContext(before, context, true);
        if (scenario == "lifecycle-gate-off") {
            Near(context.xmm0.f32[0], 90.0f, "Disabled ENTER mutated");
            Check(g_coordinator == CoordinatorState::Gameplay && g_cinematicSelectionGeneration == 0, "Disabled ENTER accepted"); return;
        }
        Check(g_coordinator == CoordinatorState::CinematicActive && g_cinematicSelectionGeneration == 1, "ENTER owner/generation");
        if (scenario != "lifecycle-off") Near(context.xmm0.f32[0], camera::HorPlus(90.0f, cinematics::Forced21x9Aspect, kNativeAspect), "Actual ENTER XMM0 target");
        const auto first = ReadFacts();
        Check(first.cameraTransitionBoundary.value.cinematicValid, "Actual ENTER evidence missing");
        const auto generation = g_cinematicSelectionGeneration.load();
        before = context; TraceCinematicEnter(context); UnchangedContext(before, context);
        Check(g_cinematicSelectionGeneration == generation, "Duplicate ENTER accepted");
        if (scenario == "lifecycle-foreign-association") {
            auto firstStore = Context(source, output);
            firstStore.rax = source.Address();
            ApplyCinematicAspectStore(firstStore);
            auto conflictingStore = Context(source, output);
            conflictingStore.rax = output.Address();
            ApplyCinematicAspectStore(conflictingStore);
            const auto association = g_cinematicWriterAssociation.Read();
            Check(association.associationConflict && !association.associationValid &&
                association.associatedWriterRsi == 0,
                "Actual aspect-store target conflict did not retire initial-establishment association");
            auto foreignWriter = Context(source, output);
            foreignWriter.rsi = output.Address();
            const auto foreignBefore = foreignWriter;
            Writer(foreignWriter);
            UnchangedContext(foreignBefore, foreignWriter, true);
            Check(g_cinematicWriterAssociation.Read().associationConflict &&
                !g_cinematicWriterAssociation.Read().associationValid,
                "Foreign writer revived conflicted association");
            return;
        }
        if (scenario == "lifecycle-off") Near(context.xmm0.f32[0], 90.0f, "OFF ENTER modified FOV");
        if (scenario == "lifecycle-chain") {
            ApplyCinematicAspectStore(context);
            auto sample = Context(source, output); Writer(sample);
        }
        context.xmm0.f32[0] = 90.0f; // Native EXIT operand, not transformed ENTER output.
        before = context; TraceCinematicExit(context); UnchangedContext(before, context);
        Check(g_coordinator != CoordinatorState::CinematicActive, "EXIT did not hand off");
        Check(ReadFacts().cameraTransitionBoundary.value.cinematicValid, "EXIT lost validated evidence");
        if (scenario == "lifecycle-chain") {
            for (unsigned expected = 2; expected <= 4; ++expected) {
                Check(g_coordinator == CoordinatorState::CinematicExiting &&
                    (g_cinematicContinuationPending || g_cinematicContinuationCarryPending),
                    "Fixture did not establish validated continuation");
                // Match the supplied native EXIT operand. The old Gameplay
                // output is a different FOV intent under Forced21x9 and would
                // correctly fail the production continuation predicate.
                context = Context(source, output, 90.0f);
                before = context; TraceCinematicEnter(context); UnchangedContext(before, context, true);
                Check(g_cinematicSelectionGeneration == expected && g_coordinator == CoordinatorState::CinematicActive, "Continuation generation/owner");
                Check(ReadFacts().cameraTransitionBoundary.value.cinematicValid, "Continuation evidence lost");
                Check(ReadFacts().cameraTransitionBoundary.value.lifecycleGeneration == expected, "Evidence generation differs");
                const bool gameplayBoundaryValid =
                    ReadFacts().cameraTransitionBoundary.value.gameplayValid;
                Check(expected == 4 ? !gameplayBoundaryValid : gameplayBoundaryValid,
                    expected == 4
                        ? "Fresh generation inherited stale Gameplay boundary evidence"
                        : "Validated continuation lost original Gameplay boundary evidence");
                if (expected != 3) {
                    ApplyCinematicAspectStore(context);
                    auto sample = Context(source, output, g_cinematicTransformedFov.load());
                    Writer(sample);
                }
                context.xmm0.f32[0] = 90.0f;
                before = context; TraceCinematicExit(context); UnchangedContext(before, context);
            }
        }
    }
    void RestorationLogging() {
        Memory source, output; Setup(source);
        g_runtimeGameplayMode = config::GameplayMode::RuntimeCombine;
        auto first = Context(source, output);
        Writer(first);
        const auto initial = g_gameplayAspectRestorationStore.Read();
        Check(initial.valid, "First restoration observation missing");
        Check(restorationLogCalls == (diagnosticMode ? 1u : 0u),
            "First restoration change did not follow diagnostics policy");
        for (unsigned i = 0; i < 64; ++i) {
            auto sample = Context(source, output);
            const auto before = sample;
            Writer(sample);
            UnchangedContext(before, sample, true);
        }
        const auto repeated = g_gameplayAspectRestorationStore.Read();
        Check(repeated.valid && repeated.observationSequence == initial.observationSequence + 64,
            "Deduplication skipped restoration observations");
        Near(repeated.aspect, initial.aspect, "Repeated restoration aspect changed");
        Check(restorationLogCalls == (diagnosticMode ? 1u : 0u),
            "Unchanged restoration samples emitted duplicate logs");
        fixtureViewport = 3.0f;
        auto changed = Context(source, output);
        Writer(changed);
        Near(source.Get<float>(kAspectOffset), fixtureViewport,
            "Deduplication suppressed RuntimeCombine aspect synchronization");
        Check(restorationLogCalls == (diagnosticMode ? 2u : 0u),
            "Real restoration change was not logged");
        auto unchanged = Context(source, output);
        Writer(unchanged);
        Check(restorationLogCalls == (diagnosticMode ? 2u : 0u),
            "Changed restoration state continued flooding logs");
    }
    void CinematicGameplayBaselineContinuation(const std::string& scenario) {
        Memory source, output, foreignSource, foreignOutput;
        Setup(source);
        g_gameplayRecoveryObservationAvailable = true;
        fixtureViewport = 3.0f;
        g_runtimeGameplayMode = scenario == "cinematic-continuation-combine"
            ? config::GameplayMode::RuntimeCombine : config::GameplayMode::HorPlus;
        g_runtimeCinematicPolicy = config::CinematicAspectPolicy::Auto;
        g_runtimeCinematicFovMode = config::CinematicFovMode::GameplayHorPlus;
        g_runtimeDialoguePolicy = config::DialogueZoomPolicy::Disabled;
        source.Put(kAspectOffset, fixtureViewport);
        source.Put(kCameraWorldFovOffset, 95.1311f);
        for (unsigned i = 0; i < 4; ++i) {
            auto sample = Context(source, output, 95.1311f);
            Writer(sample);
        }
        auto enter = Context(source, output, 95.1311f);
        TraceCinematicEnter(enter);
        ApplyCinematicAspectStore(enter);
        const float target = g_cinematicTransformedFov.load();
        Near(target, camera::HorPlus(95.1311f, fixtureViewport, kNativeAspect),
            "Continuation fixture target");
        auto initial = Context(source, output, 95.1311f);
        Writer(initial);
        Near(initial.xmm0.f32[0], target, "Generation 1 establishment regressed");
        const bool invalidExit = scenario == "cinematic-continuation-no-validated-exit";
        if (invalidExit) g_cinematicWriterAssociation.InvalidateGeneration(1);
        auto exit = Context(source, output,
            scenario == "cinematic-continuation-exit-departure" ? 96.2f : 95.1311f);
        TraceCinematicExit(exit);
        Check(g_cinematicContinuationPending == !invalidExit &&
            g_coordinator == CoordinatorState::CinematicExiting,
            "Generation 1 EXIT did not capture validated continuation");
        if (scenario == "cinematic-continuation-invalid-baseline")
            g_gameplayBaselineStore.Invalidate();
        if (scenario == "cinematic-continuation-native-mode")
            g_runtimeCinematicFovMode = config::CinematicFovMode::NativeHorPlus;
        if (scenario == "cinematic-continuation-target-change")
            fixtureViewport = kNativeAspect;
        if (scenario == "cinematic-continuation-policy-change")
            Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::CinematicAspect(
                config::CinematicAspectPolicy::Forced16x9), nullptr).accepted,
                "Production Cinematic policy handler rejected change");
        enter = Context(source, output, 95.1311f);
        TraceCinematicEnter(enter);
        ApplyCinematicAspectStore(enter);
        Check(g_cinematicSelectionGeneration == 2 && g_coordinator == CoordinatorState::CinematicActive,
            "Generation 2 ENTER owner/generation");
        if (scenario == "cinematic-continuation-policy-change") {
            const float expected = camera::HorPlus(95.1311f, kNativeAspect, kNativeAspect);
            Near(g_cinematicTransformedFov.load(), expected,
                "ENTER used the previous active aspect policy instead of the selected policy");
            auto selectedPolicyWriter = Context(source, output, 95.1311f);
            Writer(selectedPolicyWriter);
            Near(selectedPolicyWriter.xmm0.f32[0], expected,
                "Production writer output did not use the newly selected aspect policy");
            Near(ReadFacts().cameraState.evidence.currentOutputFov.value, expected,
                "Published writer output differs from selected-policy output");
        }
        if (scenario == "cinematic-continuation-target-change" ||
            scenario == "cinematic-continuation-policy-change" || invalidExit ||
            scenario == "cinematic-continuation-exit-departure") {
            Check(!g_cinematicContinuationInterpolationActive,
                "Unconfirmed baseline or changed intent armed continuation");
            const float unclassifiedRaw = invalidExit ||
                scenario == "cinematic-continuation-exit-departure"
                ? 97.0f : 95.2186f;
            auto rejected = Context(source, output, unclassifiedRaw);
            Writer(rejected);
            Near(rejected.xmm0.f32[0], unclassifiedRaw,
                "Unconfirmed baseline or changed intent retained old target");
            return;
        }
        auto first = Context(source, output, 95.1311f);
        Writer(first);
        Near(first.xmm0.f32[0], target, "Generation 2 initial writer regressed");
        if (scenario == "cinematic-continuation-invalid-baseline") {
            Check(!g_cinematicContinuationInterpolationActive,
                "Missing Gameplay witness authorized cross-generation continuation");
            return;
        }
        float incoming = 95.2186f;
        Memory* writerSource = &source;
        Memory* writerOutput = &output;
        if (scenario == "cinematic-continuation-foreign-source") {
            foreignSource.Put(kAspectOffset, fixtureViewport);
            foreignSource.Put(kFlagsOffset, std::uint8_t{5});
            foreignSource.Put(kCameraWorldFovOffset, incoming);
            writerSource = &foreignSource;
        }
        if (scenario == "cinematic-continuation-output-b-persists" ||
            scenario == "cinematic-continuation-output-roundtrip")
            writerOutput = &foreignOutput;
        const auto admittedBeforeRejectedCall =
            g_cinematicWriterAssociation.Read().lastAdmittedOutput;
        if (scenario == "cinematic-continuation-stale-generation") g_cinematicSelectionGeneration = 3;
        if (scenario == "cinematic-continuation-no-association") {
            // Reproduce a writer arriving before the generation's aspect-store association.
            g_cinematicWriterAssociation.BeginGeneration(2, 90.0f, target,
                {true, config::CinematicAspectPolicy::Auto, config::CinematicFovMode::GameplayHorPlus},
                95.1311f, source.Address());
        }
        if (scenario == "cinematic-continuation-outside-low") incoming = 94.0f;
        if (scenario == "cinematic-continuation-outside-high") incoming = target + 0.1f;
        if (scenario == "cinematic-continuation-correction-off") g_activeCinematicsEnabled = false;
        const bool accepted = scenario == "cinematic-continuation-baseline" ||
            scenario == "cinematic-continuation-combine" ||
            scenario == "cinematic-continuation-chain" ||
            scenario == "cinematic-continuation-invalid-baseline" ||
            scenario == "cinematic-continuation-native-mode";
        auto sample = Context(*writerSource, *writerOutput, incoming);
        if (scenario == "cinematic-continuation-invalid-output") sample.rbx = 0;
        auto before = sample;
        Writer(sample);
        UnchangedContext(before, sample, true);
        const bool outputTransitionAccepted =
            scenario == "cinematic-continuation-output-b-persists" ||
            scenario == "cinematic-continuation-output-roundtrip";
        Near(sample.xmm0.f32[0], accepted || outputTransitionAccepted ? target : incoming,
            "Gameplay-baseline continuation output/negative guard");
        Near(ReadFacts().cameraState.evidence.currentOutputFov.value,
            accepted || outputTransitionAccepted ? target : incoming,
            "Continuation output publication differs from register");
        Check(g_coordinator == CoordinatorState::CinematicActive,
            "Continuation decision changed camera ownership");
        if (scenario == "cinematic-continuation-invalid-output") {
            const auto afterRejectedCall =
                g_cinematicWriterAssociation.Read().lastAdmittedOutput;
            Check(afterRejectedCall.valid == admittedBeforeRejectedCall.valid &&
                afterRejectedCall.generation == admittedBeforeRejectedCall.generation &&
                afterRejectedCall.sequence == admittedBeforeRejectedCall.sequence &&
                afterRejectedCall.source == admittedBeforeRejectedCall.source &&
                afterRejectedCall.output == admittedBeforeRejectedCall.output,
                "Rejected zero-output invocation replaced last admitted evidence");
            auto exitAfterRejectedOutput = Context(source, output, 95.1311f);
            TraceCinematicExit(exitAfterRejectedOutput);
            Check(g_cinematicRecoveryOwner.Read().valid &&
                g_cinematicRecoveryOwner.Read().lastAdmittedWriterOutput ==
                    admittedBeforeRejectedCall.output &&
                g_cinematicRecoveryOwner.Read().lastAdmittedWriterOutput == output.Address(),
                "EXIT after rejected output did not retain only historical A evidence");
            return;
        }
        if (scenario == "cinematic-continuation-foreign-source") {
            sample = Context(source, output, incoming);
            Writer(sample);
            Near(sample.xmm0.f32[0], target,
                "Rejected foreign source poisoned source association/continuation");
            Check(g_cinematicWriterAssociation.Read().associationValid &&
                !g_cinematicWriterAssociation.Read().associationConflict,
                "Rejected foreign source invalidated cinematic ownership");
            return;
        }
        if (!accepted && !outputTransitionAccepted) return;
        if (scenario == "cinematic-continuation-output-roundtrip") {
            sample = Context(source, output, 95.2186f);
            Writer(sample);
            Near(sample.xmm0.f32[0], target,
                "A-to-B-to-A output transition lost continuation");
        }
        for (float fov : {95.1534f, 95.2186f, 100.0f, 120.0f, target}) {
            sample = Context(source, *writerOutput, fov);
            Writer(sample);
            Near(sample.xmm0.f32[0], target, "Validated continuation ramp lost target");
        }
        if (scenario == "cinematic-continuation-chain") {
            exit = Context(source, output, 95.1311f);
            TraceCinematicExit(exit);
            enter = Context(source, output, 90.0f);
            TraceCinematicEnter(enter); // Generation 3 is superseded without a writer.
            exit = Context(source, output, 95.1311f);
            TraceCinematicExit(exit);
            enter = Context(source, output, 90.0f);
            TraceCinematicEnter(enter);
            ApplyCinematicAspectStore(enter);
            Check(g_cinematicSelectionGeneration == 4, "Empty-generation chain lost generation");
            const float freshTarget = g_cinematicTransformedFov.load();
            Near(freshTarget, target,
                "Writer-empty activation discarded the still-usable Gameplay reference");
            Check(g_matchGameplayPreEnterPairValid && camera::IsUsableGameplayBaseline(g_gameplayBaselineStore.Read()),
                "Successor generation lost independent Gameplay reference provenance");
            sample = Context(source, output, 95.2186f);
            Writer(sample);
            Near(sample.xmm0.f32[0], 95.2186f,
                "Unqualified raw sample inherited the empty-generation target");
            Check(!g_cinematicContinuationInterpolationActive,
                "Empty-generation carry reauthorized predecessor continuation");
            return;
        }
        auto dialogue = Context(source, output, 70.0f);
        before = dialogue;
        DialogueCallback(dialogue);
        UnchangedContext(before, dialogue);
        Check(g_coordinator == CoordinatorState::CinematicActive,
            "Disabled Dialogue took Cinematic ownership");
        sample = Context(source, *writerOutput, 100.0f);
        Writer(sample);
        Near(sample.xmm0.f32[0], target, "Disabled Dialogue broke Cinematic continuation");
        exit = Context(source, output, 95.1311f);
        before = exit;
        TraceCinematicExit(exit);
        UnchangedContext(before, exit);
        Check(g_coordinator == CoordinatorState::CinematicExiting,
            "Final EXIT lost recovery ownership");
        if (scenario == "cinematic-continuation-output-b-persists")
            Check(g_cinematicRecoveryOwner.Read().lastAdmittedWriterOutput ==
                    writerOutput->Address(),
                "EXIT did not capture the last admitted B output as historical metadata");
        sample = Context(source, output, 95.1311f);
        Writer(sample);
        Near(sample.xmm0.f32[0], camera::HorPlus(95.1311f, fixtureViewport, kNativeAspect),
            "Recovery did not resume Gameplay HorPlus");
        if (scenario == "cinematic-continuation-output-b-persists")
            Check(!g_cinematicRecoveryOwner.Read().valid ||
                g_cinematicRecoveryOwner.Read().lastAdmittedWriterOutput != output.Address(),
                "Gameplay recovery incorrectly required the cached cinematic output");
        Check(g_coordinator == CoordinatorState::Gameplay,
            "Validated native recovery did not complete");
        Near(ReadFacts().cameraState.evidence.nativeFov.value, 95.1311f,
            "Recovery contaminated the native Gameplay FOV");
    }
    void CinematicInitialGameplayBaseline(const std::string& scenario) {
        Memory source, output, foreignSource;
        Setup(source);
        const bool combineReentry = scenario == "cinematic-initial-combine-empty-generations";
        const bool nativeReferenceWithWitness =
            scenario == "cinematic-initial-own-reference-witness";
        const float gameplayNativeWitness = combineReentry ? 130.3115f :
            nativeReferenceWithWitness ? 70.0f : 95.1311f;
        fixtureViewport = combineReentry ? 32.0f / 9.0f : 3.0f;
        g_runtimeGameplayMode = combineReentry ? config::GameplayMode::RuntimeCombine
            : config::GameplayMode::HorPlus;
        g_runtimeCinematicPolicy = config::CinematicAspectPolicy::Auto;
        g_runtimeCinematicFovMode = nativeReferenceWithWitness
            ? config::CinematicFovMode::NativeHorPlus
            : config::CinematicFovMode::GameplayHorPlus;
        source.Put(kAspectOffset, fixtureViewport);
        source.Put(kCameraWorldFovOffset, gameplayNativeWitness);

        const bool noBaseline = scenario == "cinematic-initial-missing-baseline";
        const bool invalidBaseline = scenario == "cinematic-initial-invalid-baseline";
        if (!noBaseline) {
            if (invalidBaseline)
                source.Put(kCameraWorldFovOffset,
                    std::numeric_limits<float>::quiet_NaN());
            for (unsigned i = 0; i < 4; ++i) {
                auto sample = Context(source, output,
                    invalidBaseline ? std::numeric_limits<float>::quiet_NaN() : gameplayNativeWitness);
                Writer(sample);
            }
            if (!invalidBaseline) {
                const auto baseline = g_gameplayBaselineStore.Read();
                Check(camera::IsUsableGameplayBaseline(baseline) &&
                    baseline.source.valid && baseline.source.value == source.Address(),
                    "Production Gameplay baseline fixture was not qualified for this source");
                Near(baseline.nativeFov.value, gameplayNativeWitness,
                    "Production baseline fixture native FOV");
            }
        }
        source.Put(kCameraWorldFovOffset, gameplayNativeWitness);

        auto enter = Context(source, output, 90.0f);
        auto before = enter;
        TraceCinematicEnter(enter);
        UnchangedContext(before, enter, true);
        Check(g_coordinator == CoordinatorState::CinematicActive &&
            g_cinematicSelectionGeneration == 1,
            "Initial Gameplay-baseline ENTER did not accept generation 1");
        const float target = g_cinematicTransformedFov.load();
        const float expectedReference = !noBaseline && !invalidBaseline &&
            !nativeReferenceWithWitness ? gameplayNativeWitness : 90.0f;
        const float expectedTarget = camera::HorPlus(expectedReference,
            fixtureViewport, kNativeAspect);
        Near(target, expectedTarget, "Initial Gameplay-baseline cinematic target");
        ApplyCinematicAspectStore(enter);

        if (scenario == "cinematic-initial-foreign-source") {
            foreignSource.Put(kAspectOffset, fixtureViewport);
            foreignSource.Put(kFlagsOffset, std::uint8_t{5});
            foreignSource.Put(kCameraWorldFovOffset, 95.1311f);
            auto foreign = Context(foreignSource, output, 95.1311f);
            before = foreign;
            Writer(foreign);
            UnchangedContext(before, foreign, true);
            Near(foreign.xmm0.f32[0], 95.1311f,
                "Foreign writer received initial target");
            Check(!g_cinematicWriterAssociation.Read().associationValid,
                "Foreign writer established the accepted ENTER association");
            return;
        }

        if (scenario == "cinematic-initial-stale-generation")
            g_cinematicSelectionGeneration.store(2, std::memory_order_release);

        if (combineReentry || scenario == "cinematic-initial-gameplay-baseline") {
            const auto nativeStart = CaptureCurrentNativeEnterStartCandidate(
                source.Address(), gameplayNativeWitness, gameplayNativeWitness, 0xC);
            Check(g_runtime.cinematicEnterActivation.Capture(true,
                g_cinematicSelectionGeneration.load(), g_activeCinematicSettingsEpoch.load(),
                0xC, source.Address(), GetCurrentThreadId(), gameplayNativeWitness, target,
                g_dialogueSettingsEpoch.load(), nativeStart), "Initial native activation capture refused");
        }
        auto firstWriter = Context(source, output, gameplayNativeWitness);
        before = firstWriter;
        Writer(firstWriter);
        UnchangedContext(before, firstWriter, true);
        const bool accepted = combineReentry || scenario == "cinematic-initial-gameplay-baseline" ||
            nativeReferenceWithWitness;
        if (accepted) {
            Near(firstWriter.xmm0.f32[0], target,
                "Own cinematic ENTER reference was not applied over its retention witness");
            Near(ReadFacts().cameraState.evidence.currentOutputFov.value, target,
                "Production output publication missed initial cinematic target");
            const auto association = g_cinematicWriterAssociation.Read();
            Check(association.initialEstablishmentActive &&
                association.associationValid && association.generation == 1,
                "Accepted own-reference retention damaged generation-scoped establishment");
            if (combineReentry || scenario == "cinematic-initial-gameplay-baseline") {
                // A later native activation can inherit the cinematic-corrected field.
                source.Put(kCameraWorldFovOffset, target);
                auto endpoint = Context(source, output, target);
                Writer(endpoint);
                endpoint = Context(source, output, target);
                Writer(endpoint);
                const auto inherited = CaptureCurrentNativeEnterStartCandidate(
                    source.Address(), target, target, 0xC);
                Check(!inherited.valid || std::fabs(inherited.correctedStart - target) < 0.001f,
                    "Inherited cinematic-corrected start received a second HorPlus");
                g_gameplayRecoveryObservationAvailable = true;
                // Real lifecycle adapters, no writer at all in most activations.
                // Both diagnostic runs must preserve the same policy and output.
                for (unsigned step = 0; step < 16; ++step) {
                    auto exit = Context(source, output, gameplayNativeWitness);
                    TraceCinematicExit(exit);
                    auto next = Context(source, output, 90.0f);
                    TraceCinematicEnter(next);
                    ApplyCinematicAspectStore(next);
                    Near(g_cinematicTransformedFov.load(), target,
                        "Empty runtime generation lost GameplayHorPlus target");
                    if (step % 3 != 0) continue;
                    const auto successorStart = CaptureCurrentNativeEnterStartCandidate(
                        source.Address(), target, target, 0xC);
                    Check(successorStart.valid && successorStart.fromCinematicWriter,
                        "Runtime reentry lost the predecessor's admitted writer provenance");
                    Check(g_runtime.cinematicEnterActivation.Capture(true,
                        g_cinematicSelectionGeneration.load(), g_activeCinematicSettingsEpoch.load(),
                        0xC, source.Address(), GetCurrentThreadId(), target, target,
                        g_dialogueSettingsEpoch.load(), successorStart),
                        "Runtime inherited activation capture refused");
                    auto successorWriter = Context(source, output, target);
                    Writer(successorWriter);
                    Near(successorWriter.xmm0.f32[0], target,
                        "Repeated runtime reentry accumulated correction");
                    Check(g_dialoguePhase == DialoguePhase::Inactive,
                        "Embedded cinematic interaction activated Dialogue policy");
                }
                const auto conflicted = g_cinematicWriterAssociation.ObserveAspectStoreTarget(
                    g_cinematicSelectionGeneration.load(), foreignSource.Address());
                Check(conflicted.associationConflict, "Conflict fixture did not revoke association");
                auto conflictExit = Context(source, output, gameplayNativeWitness);
                TraceCinematicExit(conflictExit);
                auto conflictEnter = Context(source, output, 90.0f);
                TraceCinematicEnter(conflictEnter);
                ApplyCinematicAspectStore(conflictEnter);
                const auto revoked = CaptureCurrentNativeEnterStartCandidate(
                    source.Address(), target, target, 0xC);
                Check(revoked.cinematicContextActive && !revoked.valid,
                    "Conflicted predecessor writer was resurrected as continuity evidence");
            }
        } else {
            Near(firstWriter.xmm0.f32[0], gameplayNativeWitness,
                "Unqualified Gameplay baseline was mutated");
            const auto association = g_cinematicWriterAssociation.Read();
            if (scenario == "cinematic-initial-stale-generation")
                Check(association.initialEstablishmentActive &&
                    association.generation == 1,
                    "Stale generation altered the active generation's establishment");
            else
                Check(!association.initialEstablishmentActive &&
                    association.initialEstablishmentEndReason ==
                        cinematics::InitialEstablishmentEndReason::AuthoredBaselineDeparture,
                    "Missing/invalid Gameplay baseline did not fail closed");
        }
    }
    void Dialogue(const std::string& scenario) {
        Memory source, output; Setup(source);
        if (scenario == "dialogue-off") g_runtimeDialogueEnabled = false;
        if (scenario == "dialogue-cinematic") g_coordinator = CoordinatorState::CinematicActive;
        if (scenario == "dialogue-unreadable") source.Protect(PAGE_NOACCESS);
        float finalOutput{};
        for (const float incoming : {90.0f, 88.0f, 85.0f, 80.0f, 75.0f, 70.0f}) {
            auto context = Context(source, output); context.xmm6.f32[0] = incoming;
            const auto before = context; DialogueCallback(context);
            UnchangedContext(before, context, false, true);
            finalOutput = context.xmm1.f32[0];
            if (scenario != "dialogue-active") Near(context.xmm1.f32[0], before.xmm1.f32[0], "Dialogue refusal mutated XMM1");
        }
        if (scenario == "dialogue-active") {
            Check(g_dialoguePhase == Phase::Active, "Actual Dialogue descent not accepted");
            Near(finalOutput, 70.0f, "Adaptive endpoint from 90 baseline must be 70");
            Near(xmm1AtWake, finalOutput,
                "Dialogue publication wake did not observe post-transform XMM1");
            const auto facts = ReadFacts();
            Near(facts.cameraState.evidence.currentOutputFov.value, finalOutput, "Dialogue output publication");
        }
        Check(g_coordinator == (scenario == "dialogue-cinematic" ? CoordinatorState::CinematicActive : CoordinatorState::Gameplay), "Dialogue changed coordinator");
    }
    void DialogueCandidateGameplayReturn() {
        Memory source, output, vtable, nextSource, nextOutput;
        Setup(source);
        fixtureViewport = 32.0f / 9.0f;
        g_runtimeGameplayMode = config::GameplayMode::RuntimeCombine;
        g_runtimeCinematicPolicy = config::CinematicAspectPolicy::Auto;
        g_runtimeCinematicFovMode = config::CinematicFovMode::GameplayHorPlus;
        g_gameplayRecoveryObservationAvailable = true;
        source.Put(0, vtable.Address());
        vtable.Put(0x608, reinterpret_cast<std::uintptr_t>(&DialogueCandidateGameplayReturn));
        source.Put(kCameraWorldFovOffset, 130.308f);
        auto seed = Context(source, output, 130.308f);
        Writer(seed);
        Check(camera::IsUsableGameplayBaseline(g_gameplayBaselineStore.Read()),
            "Return witness was not admitted");
        source.Put(0x2C, 130.311f);
        auto candidate = Context(source, output, 130.311f);
        DialogueCallback(candidate);
        Check(g_dialoguePhase == Phase::Candidate,
            "Stable recovery callback did not reproduce pending Candidate");
        Check(g_dialogueCandidate.HasReceiverBinding(source.Address(),
                g_dialogueSettingsEpoch.load(), g_cinematicSelectionGeneration.load()),
            "Candidate fixture lacks the actual validated receiver evidence");
        // No further setter callback: the writer must finish the stationary
        // hypothesis from a current Gameplay witness, before baseline projection.
        source.Put(kCameraWorldFovOffset, 130.311f);
        auto resumed = Context(source, output, 130.311f);
        Writer(resumed);
        Check(g_dialoguePhase == Phase::Inactive &&
                camera::IsUsableGameplayBaseline(g_gameplayBaselineStore.Read()),
            "Stationary Candidate survived a proven Gameplay return without more setters");
        nextSource.Put(kAspectOffset, fixtureViewport);
        nextSource.Put(kFlagsOffset, std::uint8_t{4});
        nextSource.Put(kCameraWorldFovOffset, 130.311f);
        auto nextWriter = Context(nextSource, nextOutput, 130.311f);
        Writer(nextWriter);
        const auto fresh = g_gameplayBaselineStore.Read();
        Check(camera::IsUsableGameplayBaseline(fresh) && fresh.source.value == nextSource.Address(),
            "Old Candidate blocked admission for the next Gameplay receiver");
        auto enter = Context(nextSource, nextOutput, 90.0f);
        TraceCinematicEnter(enter);
        Near(g_cinematicTransformedFov.load(), camera::HorPlus(130.311f, fixtureViewport, kNativeAspect),
            "Next cinematic fell back to authored 90 after pending Dialogue");
        nextSource.Put(0, vtable.Address());
        const auto writerAt = [&](float native, std::uint8_t flags) {
            nextSource.Put(kCameraWorldFovOffset, native);
            nextSource.Put(kFlagsOffset, flags);
            auto writer = Context(nextSource, nextOutput, native);
            Writer(writer);
            return writer.xmm0.f32[0];
        };
        const auto exitToGameplay = [&](float native) {
            ApplyCinematicAspectStore(enter);
            const float cinematicTarget = g_cinematicTransformedFov.load();
            writerAt(cinematicTarget, 5);
            auto exit = Context(nextSource, nextOutput, native);
            TraceCinematicExit(exit);
            writerAt(cinematicTarget, 4);
            writerAt(native, 4);
            Check(g_coordinator == CoordinatorState::Gameplay &&
                    !g_postCinematicDialogueExclusion.IsActive() &&
                    !g_cinematicRecoveryOwner.Read().HasRecoveryAuthority(),
                "Completed cinematic recovery retained authority/exclusion");
            const auto completedReference = g_gameplayBaselineStore.Read();
            const auto completedWriter = g_fovObservationStore.ReadLatest(
                camera::FovObservationBoundary::CameraWriter);
            Check(camera::IsUsableGameplayBaseline(completedReference) &&
                    completedReference.source.value == nextSource.Address() &&
                    completedWriter &&
                    completedWriter->writerContext == camera::WriterContext::GameplayEligible &&
                    completedWriter->publicationSequence == completedReference.observationSequence,
                "Recovery completion committed Gameplay with a non-current baseline");
            // Recorded ordering: a neutral setter follows the exact completion
            // writer, before any additional Gameplay sample can repair admission.
            nextSource.Put(0x2C, native);
            auto neutral = Context(nextSource, nextOutput, native);
            DialogueCallback(neutral);
            writerAt(native, 4);
            Check(g_dialoguePhase == Phase::Inactive &&
                    camera::IsUsableGameplayBaseline(g_gameplayBaselineStore.Read()),
                "Immediate post-recovery Candidate blocked the next scene");
        };
        exitToGameplay(130.311f);
        // One process, no save-load/reset calls: repeated cinematics, embedded
        // choices, writer-empty reentry, ordinary Dialogue and native FOV changes.
        for (const float native : {90.3115f, 100.3115f, 130.3115f}) {
            writerAt(native, 4);
            const double radians = double(native) * 3.14159265358979323846 / 180.0;
            const float expected = float(2.0 * std::atan(std::tan(radians/2.0) * 2.0)
                * 180.0 / 3.14159265358979323846);
            enter = Context(nextSource, nextOutput, 90.0f);
            TraceCinematicEnter(enter);
            Near(g_cinematicTransformedFov.load(), expected,
                "Later same-session cinematic lost the current Gameplay reference");
            ApplyCinematicAspectStore(enter);
            writerAt(native, 5);
            auto choice = Context(nextSource, nextOutput, 70.0f);
            nextSource.Put(0x2C, 70.0f);
            DialogueCallback(choice);
            Check(g_coordinator == CoordinatorState::CinematicActive &&
                    g_dialoguePhase == Phase::Inactive,
                "Embedded choice acquired Dialogue ownership");
            auto exit = Context(nextSource, nextOutput, native);
            TraceCinematicExit(exit);
            enter = Context(nextSource, nextOutput, 90.0f);
            TraceCinematicEnter(enter); // compatible reentry; no intervening writer
            Near(g_cinematicTransformedFov.load(), expected,
                "Short reentry reset GameplayHorPlus");
            exitToGameplay(native);
            nextSource.Put(0x2C, 70.0f);
            auto dialogue = Context(nextSource, nextOutput, native);
            DialogueCallback(dialogue);
            dialogue = Context(nextSource, nextOutput, 70.0f);
            DialogueCallback(dialogue);
            Check(g_dialoguePhase == Phase::Active,
                "Real descent was incorrectly retired as a stationary Candidate");
            const float expectedDialogue = dialogue::ResolveDialogueDestinationTarget(
                g_runtimeDialoguePolicy.load(), native, 70.0f);
            Near(dialogue.xmm1.f32[0], expectedDialogue, "Actual Dialogue policy target");
            nextSource.Put(0x2C, native);
            for (unsigned step = 0; step != 12 && g_dialoguePhase != Phase::Inactive; ++step) {
                dialogue = Context(nextSource, nextOutput, native);
                DialogueCallback(dialogue);
            }
            Check(g_dialoguePhase == Phase::Inactive && !g_activeDialoguePolicy.IsValid(),
                "Completed Dialogue retained policy ownership");
            writerAt(native, 4);
            DialogueCallback(dialogue);
            writerAt(native, 4); // no further setter is needed for this candidate
            Check(g_dialoguePhase == Phase::Inactive &&
                    camera::IsUsableGameplayBaseline(g_gameplayBaselineStore.Read()),
                "Same-save lifecycle leaked a post-Dialogue candidate into the next scene");
        }
    }
    void DialogueBaselineContextIntegration() {
        Memory source, output;
        Setup(source);
        g_runtimeDialogueEnabled.store(true, std::memory_order_release);
        g_runtimeDialoguePolicy.store(config::DialogueZoomPolicy::Reduced,
            std::memory_order_release);
        source.Put(kCameraWorldFovOffset, 70.0005f);
        source.Put(0x234, 70.0005f);
        source.Put(0x2C, 70.0f);

        auto seedWriter = Context(source, output, 70.0005f);
        Writer(seedWriter);
        const auto seed = g_gameplayBaselineStore.Read();
        Check(camera::IsUsableGameplayBaseline(seed) && seed.current &&
            std::fabs(seed.nativeFov.value - 70.0005f) < 0.001f,
            "Gameplay seed baseline was not established");

        auto candidate = Context(source, output);
        candidate.xmm6.f32[0] = 70.030342f;
        DialogueCallback(candidate);
        auto accepted = Context(source, output);
        accepted.xmm6.f32[0] = 70.0005f;
        DialogueCallback(accepted);
        const float dialogueOutput = accepted.xmm1.f32[0];
        Check(g_dialoguePhase == Phase::Active && std::isfinite(dialogueOutput) &&
            std::fabs(dialogueOutput - 60.9227f) < 0.02f,
            "Reduced Dialogue transition did not produce the recorded setter output");

        source.Put(kCameraWorldFovOffset, dialogueOutput);
        auto writer = Context(source, output, dialogueOutput);
        Writer(writer);
        const auto after = g_gameplayBaselineStore.Read();
        const float expectedGameplayOutput = camera::HorPlus(dialogueOutput,
            fixtureViewport, kNativeAspect);
        Check(g_dialoguePhase == Phase::Inactive && !after.current &&
            std::fabs(after.nativeFov.value - seed.nativeFov.value) < 0.001f,
            "Writer-triggered Dialogue reset admitted the mod setter output as baseline");
        Near(writer.xmm0.f32[0], expectedGameplayOutput,
            "Ambiguous baseline context disabled the independent Gameplay correction");
    }
    #include "zoom_compatibility_cases.hpp"
    void Zoom(const std::string& scenario) {
        Memory source, output; Setup(source);
        if (scenario == "zoom") ZoomResolverAndInstallation();
        source.Put(0x4C, 70.0f); source.Put(0x50, 90.0f); source.Put(0x138, 1.0f); source.Put(0x13C, 2.0f);
        if (scenario == "zoom-unreadable") source.Protect(PAGE_NOACCESS);
        const bool throwingIn = scenario == "zoom-in-throw";
        const bool throwingOut = scenario == "zoom-out-throw";
        throwOnZoomSafeRead = throwingIn;
        auto context = Context(source, output); auto before = context;
        g_runtime.zoomObserverAvailable.store(false);
        const auto sequenceBefore = g_runtime.snapshotZoomSequence.load();
        ZoomInCallback(context); UnchangedContext(before, context);
        Check(g_runtime.snapshotZoomSequence == sequenceBefore && !g_snapshotZoomActive &&
            g_zoomInHits == 0, "Uncommitted/rolled-back observer callback published state");
        g_runtime.zoomObserverAvailable.store(true);
        ZoomInCallback(context); UnchangedContext(before, context);
        Check(g_snapshotZoomActive && g_snapshotZoomHold &&
            g_zoomInHits == (diagnosticMode ? 1u : 0u), "Zoom IN observation/diagnostic counter gate");
        Check(g_runtime.snapshotZoomObservationValid ==
            (scenario != "zoom-unreadable" && !throwingIn), "Zoom read validity");
        if (throwingIn) Check(g_runtime.snapshotZoomSequence.load() == 0,
            "Zoom exception unexpectedly published post-read sequence");
        throwOnZoomSafeRead = throwingOut;
        ZoomOutCallback(context); UnchangedContext(before, context);
        Check(!g_snapshotZoomActive &&
            g_zoomOutHits == (diagnosticMode ? 1u : 0u), "Zoom OUT observation/diagnostic counter gate");
        if (throwingOut) Check(!g_runtime.snapshotZoomObservationValid,
            "Zoom OUT exception unexpectedly validated its observation");
    }
    void SettingsAndWake() {
        Memory source, output; Setup(source);
        auto context = Context(source, output);
        for (int sample=0; sample<4; ++sample) { context.xmm0.f32[0] = 90.0f; Writer(context); }
        const auto before = ReadFacts();
        Check(before.cameraState.evidence.gameplayFov.valid, "Qualified Gameplay role invalid");
        const auto stableWakes = wakes;
        context.xmm0.f32[0] = 90.0f; Writer(context);
        Check(wakes == stableWakes, "Unchanged writer woke Overlay");
        MarkCameraStateFreshness({camera::CameraStateFreshnessGroup::GameplayFov});
        Check(wakes > stableWakes, "Freshness-only mutation did not wake");
        const auto historical = ReadFacts();
        Near(historical.cameraState.evidence.gameplayFov.value, before.cameraState.evidence.gameplayFov.value, "Freshness changed value");
        // Gameplay baseline is retained, not a historical writer fact.
        Check(historical.cameraState.evidence.gameplayFov.freshness == camera::SnapshotFreshness::Retained, "Retained baseline metadata not read back");
        const auto priorEpoch = g_dialogueSettingsEpoch.load();
        const auto disabled = ApplyRuntimeSetting({plugin::RuntimeSettingKind::DialogueEnabled, false}, nullptr);
        Check(disabled.accepted && disabled.changed && !g_runtimeDialogueEnabled && g_dialogueSettingsEpoch == priorEpoch + 1, "Actual setting handler/epoch");
        plugin::RuntimeSettingsSnapshot settings{};
        Check(ReadRuntimeSettings(settings, nullptr) && !settings.dialogueEnabled, "Actual settings reader differs");
        Check(!ApplyRuntimeSetting({plugin::RuntimeSettingKind::OverlayFontSize, -1}, nullptr).accepted, "Invalid setting accepted");
        Check(!g_cameraCorrectionGate.IsHeldByCurrentThread(), "Settings retained gate");
    }
    void Serialization(const std::string& scenario) {
        Memory source, output; Setup(source);
        auto context = Context(source, output);
        Writer(context);
        context.xmm0.f32[0] = 90.0f;
        const auto previousLogs = logCalls;
        std::promise<void> started;
        std::future<void> completion;
        bool waited{};
        {
            auto lock = g_cameraCorrectionGate.Acquire();
            Log("V0: production logging helper under the runtime gate");
            Check(logCalls == previousLogs, "Log helper did not defer while gate held");
            completion = std::async(std::launch::async, [&] {
                started.set_value();
                if (scenario == "serialization-dialogue") DialogueCallback(context);
                else if (scenario == "serialization-enter") TraceCinematicEnter(context);
                else if (scenario == "serialization-exit") TraceCinematicExit(context);
                else if (scenario == "serialization-aspect") ApplyCinematicAspectStore(context);
                else if (scenario == "serialization-settings") ApplyRuntimeSetting({plugin::RuntimeSettingKind::DialogueEnabled, false}, nullptr);
                else if (scenario == "serialization-reader") { plugin::OverlaySemanticSnapshot facts{}; ReadOverlaySemanticSnapshot(facts, nullptr); }
                else Writer(context);
            });
            started.get_future().wait();
            waited = completion.wait_for(std::chrono::milliseconds(30)) == std::future_status::timeout;
        }
        Check(completion.wait_for(std::chrono::seconds(2)) == std::future_status::ready, "Callback did not resume after gate release");
        completion.get();
        Check(waited && g_cameraStateSnapshotValid, "Real writer bypassed runtime-owned gate");
        Check(logCalls > previousLogs && !logHeldGate, "Production logging helper did not emit after gate release");
    }
    void HistoricalTarget() {
        Memory source, output; Setup(source);
        auto context = Context(source, output); Writer(context);
        const auto target = ReadFacts().cameraState.evidence.horPlusTargetFov;
        Check(target.valid && target.freshness == camera::SnapshotFreshness::Current, "No initial Current target");
        source.Put(kAspectOffset, kNativeAspect);
        context.xmm0.f32[0] = 90.0f; const auto before = context; Writer(context);
        UnchangedContext(before, context);
        const auto fact = ReadFacts().cameraState.evidence.horPlusTargetFov;
        // Full Gameplay pass-through publication demotes the old target to
        // Historical; ENTER/EXIT transaction retention is a separate contract.
        Check(fact.valid && fact.freshness == camera::SnapshotFreshness::Historical, "Pass-through target not Historical");
        Near(fact.value, target.value, "Historical target changed");
    }
    void Recovery(const std::string& scenario) {
        Memory source, output; Setup(source);
        g_gameplayRecoveryObservationAvailable = true;
        g_runtimeGameplayMode = config::GameplayMode::RuntimeCombine;
        auto context = Context(source, output);
        for (int sample=0; sample<3; ++sample) { context.xmm0.f32[0] = 90.0f; Writer(context); }
        const auto baseline = ReadFacts().cameraState.evidence.gameplayFov;
        Check(baseline.valid, "Recovery fixture baseline not qualified");
        context = Context(source, output); auto before = context;
        TraceCinematicEnter(context); UnchangedContext(before, context, true);
        ApplyCinematicAspectStore(context);
        const auto cinematicTarget = g_cinematicTransformedFov.load();
        auto cinematicWriter = Context(source, output); before = cinematicWriter;
        Writer(cinematicWriter); UnchangedContext(before, cinematicWriter, true);
        Near(cinematicWriter.xmm0.f32[0], cinematicTarget, "Validated Cinematic writer target");
        Check(g_coordinator == CoordinatorState::CinematicActive, "Cinematic writer lost ownership");
        const auto cinematic = ReadFacts();
        Check(cinematic.cameraState.evidence.gameplayFov.freshness == camera::SnapshotFreshness::Retained, "Cinematic baseline not Retained");
        Near(cinematic.cameraState.evidence.gameplayFov.value, baseline.value, "Retained baseline value changed");
        Near(cinematic.cameraState.evidence.nativeFov.value, 90.0f, "Cinematic native observation");
        Near(cinematic.cameraState.evidence.horPlusTargetFov.value, cinematicTarget, "Cinematic target publication");
        Check(cinematic.cameraState.evidence.nativeFov.freshness == camera::SnapshotFreshness::Historical &&
            cinematic.cameraState.evidence.nativeFov.boundary == camera::CameraFovBoundary::CinematicEnter &&
            cinematic.cameraState.evidence.writerInputFov.freshness == camera::SnapshotFreshness::Current &&
            cinematic.cameraState.evidence.horPlusTargetFov.freshness == camera::SnapshotFreshness::Current &&
            cinematic.cameraState.evidence.currentOutputFov.freshness == camera::SnapshotFreshness::Current,
            "Cinematic live roles not Current");
        Near(cinematic.cameraState.evidence.currentOutputFov.value, cinematicTarget, "Cinematic transaction publication");
        context = Context(source, output); before = context;
        TraceCinematicExit(context); UnchangedContext(before, context);
        Check(g_coordinator == CoordinatorState::CinematicExiting, "Owned EXIT did not enter recovery");
        const auto recoveryOwner = g_cinematicRecoveryOwner.Read();
        Check(recoveryOwner.valid && recoveryOwner.writerRsi == source.Address(),
            "EXIT did not retain the associated source as recovery owner");
        if (scenario == "recovery-foreign-source") {
            Memory foreignSource;
            foreignSource.Put(kAspectOffset, fixtureViewport);
            foreignSource.Put(kFlagsOffset, std::uint8_t{4});
            foreignSource.Put(kCameraWorldFovOffset, 95.0f);
            auto foreignSample = Context(foreignSource, output, 95.0f);
            before = foreignSample; Writer(foreignSample);
            UnchangedContext(before, foreignSample, true);
            Check(g_coordinator == CoordinatorState::Gameplay &&
                !g_cinematicRecoveryOwner.Read().valid,
                "Foreign RSI did not retire the prior-source Cinematic recovery handoff");
            return;
        }
        source.Put(kAspectOffset, fixtureViewport);
        auto interpolation = Context(source, output, 95.0f); before = interpolation;
        Writer(interpolation); UnchangedContext(before, interpolation, true);
        Check(g_coordinator == CoordinatorState::CinematicExiting, "Interpolation completed recovery early");
        Near(ReadFacts().cameraState.evidence.gameplayFov.value, baseline.value, "Recovery contaminated shared Gameplay baseline");
        auto endpoint = Context(source, output); before = endpoint;
        Writer(endpoint); UnchangedContext(before, endpoint, true);
        Check(g_coordinator == CoordinatorState::Gameplay, "Native endpoint did not complete recovery");
        Near(endpoint.xmm0.f32[0], camera::HorPlus(90.0f, fixtureViewport, kNativeAspect), "Gameplay after handoff output");
        for (int sample=0; sample<3; ++sample) { endpoint.xmm0.f32[0] = 90.0f; Writer(endpoint); }
        const auto gameplay = ReadFacts().cameraState.evidence;
        Check(gameplay.gameplayFov.valid && gameplay.gameplayFov.freshness == camera::SnapshotFreshness::Current,
            "Gameplay after handoff never re-qualified");
        Near(gameplay.nativeFov.value, 90.0f, "Gameplay native after handoff");
        Near(gameplay.horPlusTargetFov.value, endpoint.xmm0.f32[0], "Gameplay target after handoff");
        Near(gameplay.currentOutputFov.value, endpoint.xmm0.f32[0], "Gameplay output after handoff");
        Check(ReadFacts().cameraTransitionBoundary.value.cinematicValid, "Recovery lost independent Evidence");
    }
    void SettingsApi() {
        Memory source, output; Setup(source);
        for (int sample = 0; sample < 4; ++sample) {
            auto context = Context(source, output);
            Writer(context);
        }
        Check(g_runtimeSettings.Publish({&ApplyRuntimeSetting, nullptr,
            &ReadRuntimeSettings, nullptr, &ReadOverlaySemanticSnapshot, nullptr,
            &PersistRuntimeSetting, nullptr}), "Production settings API publication rejected");
        Check(!g_runtimeSettings.Publish({&ApplyRuntimeSetting, nullptr,
            &ReadRuntimeSettings, nullptr, &ReadOverlaySemanticSnapshot, nullptr,
            &PersistRuntimeSetting, nullptr}), "Production settings API accepted duplicate publication");

        plugin::RuntimeSettingsSnapshot settings{};
        Check(g_runtimeSettings.Snapshot(settings), "Published production settings reader failed");
        plugin::OverlaySemanticSnapshot semantic{};
        Check(g_runtimeSettings.SemanticSnapshot(semantic) && semantic.cameraStateValid,
            "Published production semantic reader failed");
        const auto applied = g_runtimeSettings.Apply(
            {plugin::RuntimeSettingKind::DialogueEnabled, false});
        Check(applied.accepted && !g_runtimeDialogueEnabled,
            "Published production mutation handler was bypassed");
        Check(g_runtimeSettings.Snapshot(settings) && !settings.dialogueEnabled,
            "Published readback did not reflect accepted mutation");

        WCHAR tempPath[MAX_PATH]{};
        Check(GetTempPathW(MAX_PATH, tempPath) != 0, "GetTempPathW");
        g_configPath = std::filesystem::path(tempPath) /
            (L"runtime-settings-v0-" + std::to_wstring(GetCurrentProcessId()) + L".ini");
        {
            std::ofstream config(g_configPath, std::ios::binary | std::ios::trunc);
            Check(static_cast<bool>(config), "Create fixture INI");
            config << "[Overlay]\nFontSize = 13\n";
        }
        const plugin::RuntimeSettingMutation fontSize{
            plugin::RuntimeSettingKind::OverlayFontSize, 17};
        Check(g_runtimeSettings.Persist(fontSize), "Production settings persistence handler failed on valid file");
        auto readFile = [] {
            std::ifstream input(g_configPath, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(input), {});
        };
        Check(readFile().find("FontSize = 17") != std::string::npos,
            "Production persistence did not update fixture value");

        const auto lastKnownGood = readFile();
        HANDLE lock = CreateFileW(g_configPath.c_str(), GENERIC_READ, FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        Check(lock != INVALID_HANDLE_VALUE, "Lock fixture INI for atomic-replace failure");
        const plugin::RuntimeSettingMutation nextFontSize{
            plugin::RuntimeSettingKind::OverlayFontSize, 18};
        const bool persistedWhileLocked = g_runtimeSettings.Persist(nextFontSize);
        CloseHandle(lock);
        Check(!persistedWhileLocked, "Locked-file atomic replacement unexpectedly succeeded");
        Check(readFile() == lastKnownGood, "Failed atomic replacement damaged last-known-good INI");
        const auto missingPath = g_configPath;
        g_configPath += L".missing";
        Check(!g_runtimeSettings.Persist(fontSize), "Persistence accepted a missing configuration file");
        g_configPath = missingPath;
        Check(!g_cameraCorrectionGate.IsHeldByCurrentThread(),
            "Published persistence path retained correction gate");
    }
    void DialogueLifecycle(const std::string& scenario) {
        Memory source, output, foreignSource;
        Setup(source);
        auto sample = [&](std::uintptr_t callbackSource, float fov) {
            auto context = Context(source, output);
            context.rsi = callbackSource;
            context.xmm6.f32[0] = fov;
            const auto before = context;
            DialogueCallback(context);
            UnchangedContext(before, context, false, true);
            return context;
        };
        for (const float fov : {90.0f, 88.0f, 85.0f, 80.0f, 75.0f, 70.0f})
            sample(source.Address(), fov);
        Check(g_dialoguePhase == Phase::Active, "Dialogue lifecycle did not reach Active");
        if (scenario == "dialogue-disabled-in-flight") {
            const auto disabled = ApplyRuntimeSetting(
                {plugin::RuntimeSettingKind::DialogueEnabled, false}, nullptr);
            Check(disabled.accepted && !g_runtimeDialogueEnabled,
                "Actual production setting handler did not disable Dialogue");
            const auto callback = sample(source.Address(), 68.0f);
            const auto untouchedContext = Context(source, output);
            Check(callback.xmm1.f32[0] == untouchedContext.xmm1.f32[0],
                "Disabled in-flight Dialogue changed XMM1");
            Check(g_dialoguePhase == Phase::Active,
                "Disabling correction discarded the observed in-flight lifecycle");
            return;
        }
        sample(source.Address(), 75.0f);
        Check(g_dialoguePhase == Phase::Exiting, "Ascending Dialogue trajectory did not enter Exiting");
        sample(source.Address(), 80.0f);
        sample(source.Address(), 90.0f);
        Check(g_dialoguePhase == Phase::RearmPending,
            "Returning to baseline did not enter Dialogue RearmPending");
        if (scenario == "dialogue-rearm-source-change") {
            foreignSource.Put(0x2C, 70.0f);
            sample(foreignSource.Address(), 89.0f);
            Check(g_dialoguePhase == Phase::Inactive && !g_dialogueRecoveryRearm.IsPending(),
                "Foreign source did not cancel Dialogue re-arm");
        } else {
            source.Put(0x2C, 90.0f);
            sample(source.Address(), 90.0f);
            Check(g_dialoguePhase == Phase::Inactive && !g_dialogueRecoveryRearm.IsPending(),
                "Native endpoint did not complete Dialogue re-arm");
        }
        Check(g_coordinator == CoordinatorState::Gameplay,
            "Dialogue lifecycle altered camera coordinator");
    }
    #include "cinematic_consumer_cases.hpp"
    #include "post_exit_blend_observation_cases.hpp"
    #include "post_exit_blend_activation_cases.hpp"
    #include "u2_shadow_cases.hpp"
    #include "cinematic_diagnostic_aggregation_cases.hpp"
    void DiagnosticWork() {
        Memory source, output;
        Setup(source);
        if (!diagnosticMode) {
            std::unique_lock telemetryLock(g_horPlusFovTelemetryMutex);
            plugin::CameraWriterGameplayResult diagnosticInput{};
            TraceHorPlusFovState(diagnosticInput);
        }
        const auto readCount = [&] {
            return static_cast<std::size_t>(std::count_if(nativeEvents.begin(),
                nativeEvents.end(), [](const NativeEvent& event) {
                    return event.effect == NativeEffect::Read;
                }));
        };

        g_coordinator = CoordinatorState::CinematicActive;
        auto writer = Context(source, output);
        const auto beforeWriterReads = readCount();
        TraceHorPlusCinematicWriterBefore(writer);
        const auto writerReads = readCount() - beforeWriterReads;
        Check(writerReads == (diagnosticMode ? 6u : 0u),
            "Cinematic writer diagnostic memory reads escaped the OFF gate");
        TraceHorPlusCinematicWriterAfter(writer, writer.xmm0.f32[0]);
        if (diagnosticMode) {
            Check(std::any_of(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
                return line.find("matchGameplayCandidateAvailable=") != std::string::npos;
            }), "MatchGameplay prediction was absent from the ordinary adapter build");
        }

        g_coordinator = CoordinatorState::Gameplay;
        if (diagnosticMode) {
            plugin::CameraWriterGameplayResult diagnosticInput{};
            diagnosticInput.inputFov = 90.0f;
            diagnosticInput.aspect = fixtureViewport;
            diagnosticInput.reason = "diagnostic-fixture";
            TraceHorPlusFovState(diagnosticInput);
            Check(std::any_of(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
                return line.find("HORPLUS_STATE") != std::string::npos;
            }), "HorPlus FOV state trace was absent from the ordinary adapter build");
        }
        auto dialogue = Context(source, output);
        dialogue.xmm6.f32[0] = 90.0f;
        const auto beforeCallbacks = g_dialogueDiagnosticCallbacks.load(
            std::memory_order_relaxed);
        DialogueCallback(dialogue);
        Check(g_dialogueDiagnosticCallbacks.load(std::memory_order_relaxed) ==
                beforeCallbacks + (diagnosticMode ? 1u : 0u),
            "Dialogue diagnostic callback counter did not follow runtime gate");

        ArmDialogueRecoveryEndpointTrace(source.Address());
        dialogue = Context(source, output);
        dialogue.rsi = source.Address();
        const auto beforeRecoveryReads = readCount();
        ObserveDialogueRecoveryEndpointTrace(dialogue, DialoguePhase::RearmPending,
            89.0f, 90.0f, 88.0f, 1, false);
        const auto recoveryReads = readCount() - beforeRecoveryReads;
        Check(recoveryReads == (diagnosticMode ? 3u : 0u),
            "Dialogue recovery diagnostic reads escaped the OFF gate");
        if (diagnosticMode) {
            auto* trace = GetCinematicContinuationTrace();
            trace->Begin(true, 1, source.Address(), 90.0f, 100.0f);
            RecordCinematicContinuationTrace(true, true, source.Address(), true,
                95.0f, 100.0f, 90.0f, 1);
            const auto snapshot = trace->Finish(true, "adapter-gate-test");
            Check(snapshot.storedSamples == 1 && snapshot.totalSamples == 1,
                "Enabled continuation trace did not record the actual adapter sample");
        }
        PostExitBlendObservationCases();
        std::cout << "diagnostic_work diagnostic=" << (diagnosticMode ? "on" : "off")
            << " cinematic_writer_reads=" << writerReads
            << " dialogue_callbacks=" << (diagnosticMode ? 1 : 0)
            << " recovery_reads=" << recoveryReads << "\n";
    }
    void DiagnosticPerformance() {
        Memory source, output;
        diagnosticMode = true;
        Setup(source);
        constexpr std::size_t iterations = 4096;
        constexpr std::size_t repetitions = 7;
        const diagnostics::ContinuationTraceInput sample{
            source.Address(), true, 95.0f, 100.0f, 90.0f, 100.0f,
            static_cast<std::uint8_t>(cinematics::CinematicWriterAction::RetainContinuationTarget),
            true, false};
        diagnostics::CinematicContinuationTrace preservedBaseline;
        std::vector<double> baselineNs, disabledNs, enabledNs;
        baselineNs.reserve(repetitions);
        disabledNs.reserve(repetitions);
        enabledNs.reserve(repetitions);
        for (std::size_t repetition = 0; repetition < repetitions; ++repetition) {
            auto start = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < iterations; ++i) {
                const auto lower = (std::min)(sample.continuationStartFov,
                    sample.cinematicTargetFov);
                const auto upper = (std::max)(sample.continuationStartFov,
                    sample.cinematicTargetFov);
                const bool finite = std::isfinite(sample.rawInputFov) &&
                    std::isfinite(sample.continuationStartFov) &&
                    std::isfinite(sample.cinematicTargetFov);
                diagnostics::ContinuationTraceInput prepared = sample;
                prepared.inProductionRange = finite && sample.rawInputFov >= lower &&
                    sample.rawInputFov <= upper;
                prepared.inSemanticTargetRegion = std::isfinite(sample.rawInputFov) &&
                    std::isfinite(sample.cinematicTargetFov) &&
                    camera::AreFovValuesSemanticallyEquivalent(sample.rawInputFov,
                        sample.cinematicTargetFov);
                static_cast<void>(preservedBaseline.Record(false, prepared));
            }
            baselineNs.push_back(std::chrono::duration<double, std::nano>(
                std::chrono::steady_clock::now() - start).count() / iterations);

            diagnostics::SetEnabled(false);
            start = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < iterations; ++i)
                RecordCinematicContinuationTrace(false, true, source.Address(), true,
                    95.0f, 100.0f, 90.0f, 1);
            disabledNs.push_back(std::chrono::duration<double, std::nano>(
                std::chrono::steady_clock::now() - start).count() / iterations);

            diagnostics::SetEnabled(true);
            auto* trace = GetCinematicContinuationTrace();
            Check(trace != nullptr, "Enabled performance fixture lacks trace storage");
            trace->Begin(true, repetition + 1, source.Address(), 90.0f, 100.0f);
            start = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < iterations; ++i)
                RecordCinematicContinuationTrace(true, true, source.Address(), true,
                    95.0f, 100.0f, 90.0f, 1);
            enabledNs.push_back(std::chrono::duration<double, std::nano>(
                std::chrono::steady_clock::now() - start).count() / iterations);
            const auto snapshot = trace->Finish(true, "performance-fixture");
            Check(snapshot.storedSamples == diagnostics::kContinuationTraceCapacity &&
                snapshot.totalSamples == iterations && snapshot.overflow,
                "Enabled continuation workload was not bounded at the sample capacity");
        }
        const auto median = [](std::vector<double>& values) {
            std::sort(values.begin(), values.end());
            return values[values.size() / 2];
        };
        std::cout << "continuation_trace_ns_per_sample baseline_off=" << median(baselineNs)
            << " current_off=" << median(disabledNs)
            << " current_on=" << median(enabledNs)
            << " iterations_per_repetition=" << iterations
            << " repetitions=" << repetitions
            << " enabled_capacity=" << diagnostics::kContinuationTraceCapacity
            << " off_trace_owner=" << (GetCinematicContinuationTrace() ? "allocated_for_on_fixture" : "null")
            << "\n";
    }

    void CinematicContinuationTraceLogSizing() {
        Memory source;
        Setup(source);
        observedLogs.clear();

        diagnostics::ContinuationTraceSnapshot trace{};
        trace.active = true;
        trace.generation = 42;
        trace.expectedSource = (std::numeric_limits<std::uintptr_t>::max)();
        trace.continuationStartFov = (std::numeric_limits<float>::max)();
        trace.cinematicTargetFov = -(std::numeric_limits<float>::max)();
        trace.storedSamples = diagnostics::kContinuationTraceCapacity;
        trace.totalSamples = trace.storedSamples;
        trace.overflow = true;
        std::memcpy(trace.clearReason.data(), "oversized-regression", sizeof("oversized-regression"));
        for (std::size_t i = 0; i < trace.storedSamples; ++i) {
            auto& sample = trace.samples[i];
            sample.sequence = i + 1;
            sample.generation = trace.generation;
            sample.source = (std::numeric_limits<std::uintptr_t>::max)() - i;
            sample.expectedSource = trace.expectedSource;
            sample.rawInputFov = (i & 1) ? -(std::numeric_limits<float>::max)() :
                (std::numeric_limits<float>::max)();
            sample.outputFov = (std::numeric_limits<float>::max)();
            sample.continuationStartFov = trace.continuationStartFov;
            sample.cinematicTargetFov = trace.cinematicTargetFov;
            sample.distanceToTarget = (std::numeric_limits<float>::max)();
            sample.productionAction = static_cast<std::uint8_t>(
                cinematics::CinematicWriterAction::RetainContinuationTarget);
            sample.direction = diagnostics::ContinuationTraceDirection::Down;
            sample.sourceMatch = (i & 1) == 0;
            sample.inProductionRange = true;
            sample.inSemanticTargetRegion = (i & 1) != 0;
            sample.events = static_cast<diagnostics::ContinuationTraceEvent>(0x3f);
        }

        LogCompletedCinematicContinuationTrace(trace);
        constexpr std::size_t MaximumTraceRecordBytes = 8 * 1024;
        Check(observedLogs.size() > 2,
            "Full continuation trace was not divided into bounded records");
        for (const auto& record : observedLogs)
            Check(record.size() <= MaximumTraceRecordBytes,
                "Continuation trace formatter emitted an oversized log record");
        Check(observedLogs.front().starts_with("CINEMATIC_CONTINUATION_TRACE_BEGIN generation=42") &&
            observedLogs.back().starts_with("CINEMATIC_CONTINUATION_TRACE_END generation=42"),
            "Continuation trace boundaries were not preserved in order");

        std::uint64_t expectedSequence = 1;
        std::size_t sampleCount{};
        std::size_t samplePayloadBytes{};
        std::size_t maximumRecordBytes{};
        std::size_t chunkRecordCount{};
        for (const auto& record : observedLogs) {
            maximumRecordBytes = (std::max)(maximumRecordBytes, record.size());
            if (!record.starts_with("CINEMATIC_CONTINUATION_TRACE_CHUNK ")) continue;
            ++chunkRecordCount;
            const auto headerEnd = record.find('\n');
            Check(headerEnd != std::string::npos,
                "Continuation trace chunk omitted its sample boundary");
            samplePayloadBytes += record.size() - headerEnd - 1;
            unsigned long long generation{}, firstSequence{}, lastSequence{}, declaredCount{};
            const auto header = record.substr(0, headerEnd);
            Check(sscanf_s(header.c_str(),
                "CINEMATIC_CONTINUATION_TRACE_CHUNK generation=%llu first_sequence=%llu last_sequence=%llu count=%llu",
                &generation, &firstSequence, &lastSequence, &declaredCount) == 4 &&
                generation == trace.generation,
                "Continuation trace chunk correlation header is invalid");
            std::size_t chunkCount{};
            std::uint64_t chunkFirst{}, chunkLast{};
            std::istringstream samples(record.substr(headerEnd + 1));
            std::string line;
            while (std::getline(samples, line)) {
                if (!line.starts_with("CINEMATIC_CONTINUATION_TRACE_SAMPLE generation=42 sequence="))
                    continue;
                const auto field = line.find(" sequence=");
                Check(field != std::string::npos, "Trace sample sequence field is missing");
                const auto valueStart = field + sizeof(" sequence=") - 1;
                const auto valueEnd = line.find(' ', valueStart);
                const auto sequence = std::stoull(line.substr(valueStart, valueEnd - valueStart));
                Check(sequence == expectedSequence++, "Trace samples were lost or reordered");
                if (chunkCount == 0) chunkFirst = sequence;
                chunkLast = sequence;
                ++chunkCount;
                ++sampleCount;
            }
            Check(chunkCount == declaredCount && chunkFirst == firstSequence &&
                chunkLast == lastSequence,
                "Continuation trace chunk sample range does not match its header");
        }
        Check(sampleCount == trace.storedSamples,
            "Trace serialization did not preserve every stored sample");
        const auto originalCombinedPayloadBytes = observedLogs.front().size() +
            samplePayloadBytes + chunkRecordCount + 1 + observedLogs.back().size();
        Check(originalCombinedPayloadBytes > 16384,
            "Regression fixture no longer demonstrates the original sink-limit violation");
        std::cout << "trace_log_serialization samples=" << sampleCount
            << " records=" << observedLogs.size()
            << " max_record_bytes=" << maximumRecordBytes
            << " original_combined_bytes=" << originalCombinedPayloadBytes << '\n';
        observedLogs.clear();
        ResetAllRuntimeResources();
    }

    void Sha256AllocationOwnership() {
        wchar_t tempDirectory[MAX_PATH]{};
        wchar_t tempPath[MAX_PATH]{};
        const DWORD directoryLength = GetTempPathW(
            static_cast<DWORD>(std::size(tempDirectory)), tempDirectory);
        Check(directoryLength && directoryLength < std::size(tempDirectory) &&
            GetTempFileNameW(tempDirectory, L"cth", 0, tempPath) != 0,
            "Could not create SHA-256 fixture file");
        struct DeleteFixtureFile {
            wchar_t* path;
            ~DeleteFixtureFile() { DeleteFileW(path); }
        } deleteFixture{tempPath};

        const HANDLE output = CreateFileW(tempPath, GENERIC_WRITE, 0, nullptr,
            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        Check(output != INVALID_HANDLE_VALUE, "Could not open SHA-256 fixture output");
        constexpr char payload[] = "abc";
        DWORD written{};
        const bool wrote = WriteFile(output, payload, 3, &written, nullptr) != FALSE &&
            written == 3;
        const bool outputClosed = CloseHandle(output) != FALSE;
        Check(wrote && outputClosed, "Could not write/close SHA-256 fixture input");

        std::string digest;
        Check(platform::win32::ComputeSha256(tempPath, digest),
            "SHA-256 normal path failed");
        Check(digest == "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD",
            "SHA-256 digest mismatch");
        const auto fileCanBeOpenedExclusively = [&]() {
            const HANDLE verification = CreateFileW(tempPath, GENERIC_READ, 0,
                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (verification == INVALID_HANDLE_VALUE) return false;
            return CloseHandle(verification) != FALSE;
        };
        Check(fileCanBeOpenedExclusively(),
            "Successful SHA-256 left its source file handle open");

        constexpr unsigned allocationCheckpoints[]{1, 2, 3};
        for (const unsigned checkpoint : allocationCheckpoints) {
            sha256AllocationFaultPoint = checkpoint;
            std::string preservedResult = "previous-digest";
            const bool hashed = platform::win32::detail::ComputeSha256WithTestCheckpoint(
                tempPath, preservedResult,
                &RuntimeAdapterFixtureSha256AllocationCheckpoint);
            sha256AllocationFaultPoint = 0;
            Check(!hashed && preservedResult == "previous-digest",
                "Injected SHA allocation failure was reported as success or changed output");
            Check(fileCanBeOpenedExclusively(),
                "SHA allocation exception left its source file handle open");
        }
    }

    void NativeCallbackResetDrain() {
        Memory source, output;
        Setup(source);
        nativeResetCallbackEntered.store(false, std::memory_order_release);
        nativeResetCallbackRelease.store(false, std::memory_order_release);
        nativeResetCallbackMutated.store(false, std::memory_order_release);
        nativeResetCompleted.store(false, std::memory_order_release);
        auto context = Context(source, output, 90.0f);
        const auto initialContext = context;

        std::thread callback([&] {
            SafeMidHookEntry<&RuntimeAdapterNativeResetBarrierCallback>(context);
        });
        const auto callbackDeadline = GetTickCount64() + 3000;
        while (!nativeResetCallbackEntered.load(std::memory_order_acquire) &&
            GetTickCount64() < callbackDeadline)
            Sleep(1);
        Check(nativeResetCallbackEntered.load(std::memory_order_acquire),
            "Native callback did not acquire admission before reset");

        std::thread reset([&] {
            ResetAllRuntimeResources();
            nativeResetCompleted.store(true, std::memory_order_release);
        });
        const auto closeDeadline = GetTickCount64() + 3000;
        while (!g_nativeCallbackAdmission.IsClosed() && GetTickCount64() < closeDeadline)
            Sleep(1);
        const bool gateClosed = g_nativeCallbackAdmission.IsClosed();
        const bool resetWaitedForCallback = !nativeResetCompleted.load(std::memory_order_acquire);
        const bool readinessClosedDuringDrain = g_stopping.load(std::memory_order_acquire) &&
            !g_runtimeInitializationComplete.load(std::memory_order_acquire) &&
            !g_cameraWriterHookGate.load(std::memory_order_acquire) &&
            !g_cinematicHookGate.load(std::memory_order_acquire);
        nativeResetCallbackRelease.store(true, std::memory_order_release);
        callback.join();
        reset.join();

        Check(gateClosed && resetWaitedForCallback && readinessClosedDuringDrain,
            "Reset did not close admission and wait for the previously admitted callback");
        Check(nativeResetCompleted.load(std::memory_order_acquire) &&
            !nativeResetCallbackMutated.load(std::memory_order_acquire) &&
            !g_runtimeInitializationComplete.load(std::memory_order_acquire) &&
            !g_cameraWriterHookGate.load(std::memory_order_acquire) &&
            !g_cinematicHookGate.load(std::memory_order_acquire),
            "Callback mutated or republished readiness after reset admission closed");
        UnchangedContext(initialContext, context);
        auto rejected = g_nativeCallbackAdmission.TryEnter();
        Check(!rejected, "Closed native callback admission accepted a new callback");

        Check(g_nativeCallbackAdmission.Open(),
            "Drained native callback gate could not be reopened for the self-reset check");
        nativeSelfResetReturned.store(false, std::memory_order_release);
        nativeSelfResetClosed.store(false, std::memory_order_release);
        auto selfContext = Context(source, output, 90.0f);
        SafeMidHookEntry<&RuntimeAdapterSelfResetCallback>(selfContext);
        Check(nativeSelfResetReturned.load(std::memory_order_acquire) &&
            nativeSelfResetClosed.load(std::memory_order_acquire),
            "Reset called from its own callback did not return with admission closed");
        ResetAllRuntimeResources();
        Check(g_nativeCallbackAdmission.CloseAndDrain(100) ==
            plugin::NativeCallbackAdmission::DrainResult::Drained,
            "Self-callback exit did not allow a subsequent control-thread reset");

        source.Put(kAspectOffset, fixtureViewport);
        auto aspectContext = Context(source, output, 90.0f);
        aspectContext.rax = source.Address();
        aspectContext.rip = 0x123400;
        SafeMidHookEntry<&ApplyCinematicAspectStore, &PassThroughCinematicAspectStore>(aspectContext);
        Near(source.Get<float>(kAspectOffset), kNativeAspect,
            "Closed admission did not preserve the cinematic store's native value");
        Check(aspectContext.rip == 0x123400 + kCinematicStoreInstructionLength,
            "Closed admission did not preserve the native cinematic-store continuation");
    }

#include "runtime_native_evidence_cases.hpp"
}

namespace {
    LONG CALLBACK SafetyHookTestVehProxy(PEXCEPTION_POINTERS exception) {
        if (safetyHookDelayExecuteFault.load(std::memory_order_acquire) &&
            exception && exception->ExceptionRecord &&
            exception->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
            exception->ExceptionRecord->NumberParameters >= 2 &&
            exception->ExceptionRecord->ExceptionInformation[0] == 8 &&
            exception->ExceptionRecord->ExceptionInformation[1] ==
                safetyHookDelayedFaultAddress.load(std::memory_order_acquire)) {
            const auto observed = safetyHookDelayedFaultCount.fetch_add(1,
                std::memory_order_acq_rel) + 1;
            if (observed >= safetyHookExpectedDelayedFaults && safetyHookFaultsEnteredEvent)
                SetEvent(safetyHookFaultsEnteredEvent);
            if (!safetyHookReleaseFaultsEvent ||
                WaitForSingleObject(safetyHookReleaseFaultsEvent, 5000) != WAIT_OBJECT_0)
                safetyHookDelayedFaultTimedOut.store(true, std::memory_order_release);
        }
        const auto callback = safetyHookVehCallback.load(std::memory_order_acquire);
        return callback ? callback(exception) : EXCEPTION_CONTINUE_SEARCH;
    }

    DWORD WINAPI SafetyHookDelayedExecuteWorker(void* parameter) {
        auto& call = *static_cast<SafetyHookDelayedExecuteCall*>(parameter);
        if (WaitForSingleObject(call.start, 5000) != WAIT_OBJECT_0) {
            call.error = ERROR_TIMEOUT;
            return 1;
        }
        call.result = call.entry();
        return 0;
    }

    DWORD WINAPI SafetyHookRetryGenerationWorker(void* parameter) {
        auto& call = *static_cast<SafetyHookRetryGenerationCall*>(parameter);
        for (unsigned generation = 0; generation < 2; ++generation) {
            if (WaitForSingleObject(call.nxReady, 5000) != WAIT_OBJECT_0) {
                call.errors[generation] = ERROR_TIMEOUT;
                return 1;
            }
            call.results[generation] = call.entry();
            if (generation == 0) {
                SetEvent(call.firstCallDone);
                if (WaitForSingleObject(call.secondCallStart, 5000) != WAIT_OBJECT_0) {
                    call.errors[generation] = ERROR_TIMEOUT;
                    return 1;
                }
            }
        }
        return 0;
    }

    DWORD WINAPI SafetyHookEnableThread(void* parameter) {
        auto& call = *static_cast<SafetyHookEnableThreadCall*>(parameter);
        call.succeeded = call.hook->enable().has_value();
        SetEvent(call.done);
        return 0;
    }

    void SafetyHookNativeRouteBarrier() {
        if (safetyHookRouteObservedEvent) SetEvent(safetyHookRouteObservedEvent);
        if (!safetyHookReleaseRouteEvent ||
            WaitForSingleObject(safetyHookReleaseRouteEvent, 5000) != WAIT_OBJECT_0)
            safetyHookRouteCallbackTimedOut.store(true, std::memory_order_release);
    }
    void SafetyHookNoopMidCallback(SafetyHookContext&) {}
}

extern "C" BOOL WINAPI SafetyHookTestVirtualProtect(LPVOID address, SIZE_T size,
    DWORD protection, PDWORD previous) {
    const auto call = ++safetyHookVirtualProtectCalls;
    if ((call == safetyHookFailVirtualProtectAt && !safetyHookFailAfterVirtualProtect) ||
        call == safetyHookFailVirtualProtectAtSecond)
        return FALSE;
    const auto result = ::VirtualProtect(address, size, protection, previous);
    if (result && safetyHookHoldPrewriteProtection.load(std::memory_order_acquire) &&
        protection == PAGE_READWRITE && reinterpret_cast<std::uintptr_t>(address) ==
            safetyHookPrewriteTarget) {
        if (safetyHookNxReadyEvent) SetEvent(safetyHookNxReadyEvent);
        if (safetyHookPrewriteProtectionChangedEvent)
            SetEvent(safetyHookPrewriteProtectionChangedEvent);
        if (!safetyHookContinuePrewriteProtectionEvent ||
            WaitForSingleObject(safetyHookContinuePrewriteProtectionEvent, 5000) != WAIT_OBJECT_0)
            safetyHookPrewriteProtectionTimedOut.store(true, std::memory_order_release);
    }
    if (result && safetyHookDelayExecuteFault.load(std::memory_order_acquire) &&
        reinterpret_cast<std::uintptr_t>(address) ==
            safetyHookDelayedFaultAddress.load(std::memory_order_acquire)) {
        if (protection == PAGE_READWRITE) {
            if (safetyHookNxReadyEvent) SetEvent(safetyHookNxReadyEvent);
            if (!safetyHookFaultsEnteredEvent ||
                WaitForSingleObject(safetyHookFaultsEnteredEvent, 5000) != WAIT_OBJECT_0)
                safetyHookDelayedFaultTimedOut.store(true, std::memory_order_release);
        } else if (protection == PAGE_EXECUTE_READ) {
            if (safetyHookRxRestoredEvent) SetEvent(safetyHookRxRestoredEvent);
        }
    }
    if (call == safetyHookFailVirtualProtectAt && safetyHookFailAfterVirtualProtect && result)
        return FALSE;
    return result;
}

extern "C" BOOL WINAPI SafetyHookTestFlushInstructionCache(HANDLE process,
    LPCVOID address, SIZE_T size) {
    Check(process == GetCurrentProcess() && address && size,
        "Hook cache synchronization escaped its current-process byte range");
    if (++safetyHookFlushCalls == safetyHookFailFlushAt) return FALSE;
    return ::FlushInstructionCache(process, address, size);
}

extern "C" PVOID WINAPI SafetyHookTestAddVectoredExceptionHandler(ULONG first,
    PVECTORED_EXCEPTION_HANDLER handler) {
    if (safetyHookRefuseVeh) return nullptr;
    safetyHookVehCallback.store(handler, std::memory_order_release);
    return ::AddVectoredExceptionHandler(first, SafetyHookTestVehProxy);
}

extern "C" void SafetyHookTestAllocationRelease(void* address, std::size_t size,
    int returnedToAllocator) {
    safetyHookAllocationReleases.push_back({address, size, returnedToAllocator != 0});
}
extern "C" int SafetyHookTestAllocationOwnershipCheckpoint(void* address,
    std::size_t size) {
    safetyHookInjectedAllocationAddress = address;
    safetyHookInjectedAllocationSize = size;
    return safetyHookInjectOwnedAllocationBadAlloc ? 1 : 0;
}
namespace platform::win32 {
    float RuntimeAdapterFixtureViewport() { return fixtureViewport; }
    float RuntimeAdapterFixtureAutoViewport() { return fixtureViewport; }
    bool RuntimeAdapterFixtureReadMemory(std::uintptr_t address, void* destination, std::size_t size) {
        // The only simulated memory failure is an explicit post-write readback case.
        const bool result = !(refuseReadback && aspectWriteSucceeded && address == fixtureSource + kAspectOffset) &&
            ReadMemory(address, destination, size);
        nativeEvents.push_back({NativeEffect::Read, address, result});
        return result;
    }
}
namespace gameplay {
    bool RuntimeAdapterFixtureWriteAspectOnly(std::uintptr_t source, std::uintptr_t offset,
        float aspect, WritablePredicate writable) {
        const bool result = WriteAspectOnly(source, offset, aspect, writable);
        aspectWriteSucceeded |= result;
        nativeEvents.push_back({NativeEffect::WriteAspect, source+offset, result});
        return result;
    }
}
extern "C" void RuntimeAdapterFixtureWake() noexcept {
    ++wakes;
    wakeHeldGate = g_cameraCorrectionGate.IsHeldByCurrentThread();
    wakeSawPublication = g_cameraStateSnapshotValid;
    if (currentContext) xmmAtWake = currentContext->xmm0.f32[0];
    if (currentContext) xmm1AtWake = currentContext->xmm1.f32[0];
    nativeEvents.push_back({NativeEffect::Wake, 0, true});
}
#ifdef RUNTIME_AUTHORITY_CUTOVER_FIXTURE
namespace {
    thread_local bool failDiagnosticAllocation{};
    std::uint8_t* startupWriterCode{};
    bool failStartupPostStore{};
    bool startupPostStoreReached{};
}

namespace gameplay {
    CameraWriterResolution RuntimeAdapterFixtureResolveCameraWriter(void* image, bool observe)
    {
        if (!startupWriterCode) return ResolveCameraWriter(image, observe);
        return {startupWriterCode + 11, 1, true,
            observe ? startupWriterCode + 16 : nullptr};
    }
}

void* operator new(std::size_t size)
{
    if (!failDiagnosticAllocation)
        if (auto* memory = std::malloc(size == 0 ? 1 : size)) return memory;
    throw std::bad_alloc{};
}

void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace {
    std::expected<safetyhook::MidHook, safetyhook::MidHook::Error>
        CreateFixtureWriterPostStoreHook(void* target, safetyhook::MidHookFn callback,
            safetyhook::MidHook::Flags flags)
    {
        startupPostStoreReached = true;
        if (failStartupPostStore) throw std::bad_alloc{};
        return safetyhook::MidHook::create(target, callback, flags);
    }

    void CheckWorkerWithFormattingFailure();

    int CheckStartupFault(bool logBlocked, bool workerFault = false)
    {
        g_module = GetModuleHandleW(nullptr);
        wchar_t executablePath[MAX_PATH]{};
        const auto size = GetModuleFileNameW(g_module, executablePath, MAX_PATH);
        Check(size != 0 && size < MAX_PATH, "isolated fixture module path");
        const auto directory = std::filesystem::path(executablePath).parent_path();
        Check(std::filesystem::is_directory(directory / "STALKER2CameraTweaks.log") == logBlocked &&
            std::filesystem::is_regular_file(directory / "STALKER2CameraTweaks.ini"),
            "requires an isolated fixture with the expected log path and an INI");
        Memory executable, receiver, output;
        constexpr std::uint8_t writer[] = {
            0x56, 0x53, 0x48, 0x8B, 0xF1, 0x48, 0x8B, 0xDA, 0x0F, 0x28, 0xC2,
            0xF3, 0x0F, 0x11, 0x43, 0x30, 0x90, 0x90, 0x90, 0x90, 0x90,
            0x5B, 0x5E, 0xC3
        };
        std::memcpy(executable.bytes, writer, sizeof(writer));
        executable.Protect(PAGE_EXECUTE_READ);
        Check(FlushInstructionCache(GetCurrentProcess(), executable.bytes, sizeof(writer)),
            "startup Writer fixture instructions");
        startupWriterCode = executable.bytes;
        failStartupPostStore = !logBlocked && !workerFault;
        fixtureViewport = 32.0f / 9.0f;
        receiver.Put(kAspectOffset, fixtureViewport);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, 90.0f);
        const auto result = Initialize(nullptr);
        const bool initialized = g_runtimeInitializationComplete.load();
        if (workerFault && initialized) CheckWorkerWithFormattingFailure();
        const bool writerReady = g_cameraWriterHookGate && g_gameplayRecoveryObservationAvailable;
        if (initialized && writerReady) {
            using NativeWriter = void (*)(void*, void*, float);
            reinterpret_cast<NativeWriter>(executable.bytes)(receiver.bytes, output.bytes, 90.0f);
        }
        const auto fov = output.Get<float>(0x30);
        ResetAllRuntimeResources();
        if (result == ERROR_OPEN_FAILED) {
            std::cerr << "blocked main log aborted production initialization (ERROR_OPEN_FAILED)\n";
            return 85;
        }
        Check(result == ERROR_SUCCESS && initialized, "production initialization must complete");
        Check(startupPostStoreReached, "Writer post-store hook installation must be attempted with Diagnostics OFF and ON");
        if (!writerReady && failStartupPostStore) {
            std::cerr << "optional post-store installation exception withdrew required Writer and recovery\n";
            return 87;
        }
        Check(writerReady, "required Writer and Gameplay recovery capability must survive");
        Near(fov, 126.8699f, "required Writer must store corrected FOV");
        return 0;
    }

    void CheckWorkerWithFormattingFailure()
    {
        diagnostics::SetEnabled(true);
        Check(CreateWorkerStopEvent(), "diagnostic worker stop event");
        g_runtime.cameraStateWriterLogWorkerAvailable = true;
        diagnostics::CameraStateWriterEvent event{};
        event.kind = static_cast<std::uint8_t>(
            diagnostics::CameraStateWriterEventKind::PostStoreUnavailable);
        Check(g_runtime.cameraStateWriterLog.TryPush(event), "queue record for formatting");
        g_workers.SignalStop();
        std::set_terminate([] { std::_Exit(86); });
        failDiagnosticAllocation = true;
        const auto result = CameraStateWriterLogLoop(nullptr);
        failDiagnosticAllocation = false;
        Check(result == ERROR_UNHANDLED_EXCEPTION, "expected a local formatting failure");
        Check(!g_runtime.cameraStateWriterLogWorkerAvailable.load(),
            "failed diagnostic worker must withdraw observation capability");
        Check(g_workers.StopAndJoin(), "release diagnostic worker stop event");
    }

    // Independent optical reference. Values are calculated from the product
    // contract, not the production Dialogue or Gameplay FOV helpers.
    float ExpectedDialogueWriter(float sample, float baseline, config::DialogueZoomPolicy policy,
        bool enabled, float viewport, float exitStart = NAN, float exitEndpoint = NAN)
    {
        constexpr double radians = 3.14159265358979323846 / 180.0;
        const auto projection = [](double fov) { return std::tan(fov * radians / 2.0); };
        double target = 70.0;
        if (enabled) {
            const double zoom = projection(90.0) / projection(70.0);
            if (policy == config::DialogueZoomPolicy::Adaptive)
                target = 2.0 * std::atan(projection(baseline) / zoom) / radians;
            else if (policy == config::DialogueZoomPolicy::Reduced)
                target = 2.0 * std::atan(projection(baseline) / std::sqrt(zoom)) / radians;
            else if (policy == config::DialogueZoomPolicy::Disabled) target = baseline;
        }
        double mapped{};
        // Outside the native entry interval only Gameplay may transform the sample.
        // The product contract permits a 0.25 degree boundary tolerance.
        const bool inEntryInterval = sample >= (baseline < 70.0f ? static_cast<double>(baseline) : 70.0) - 0.25 &&
            sample <= (baseline > 70.0f ? static_cast<double>(baseline) : 70.0) + 0.25;
        if (!enabled || policy == config::DialogueZoomPolicy::Native ||
            (!std::isfinite(exitStart) && !inEntryInterval)) {
            mapped = projection(sample);
        } else if (std::isfinite(exitStart)) {
            const double endpoint = std::isfinite(exitEndpoint) ? exitEndpoint : baseline;
            const double progress = std::clamp((projection(sample) - projection(exitStart)) /
                (projection(endpoint) - projection(exitStart)), 0.0, 1.0);
            mapped = projection(target) + progress * (projection(endpoint) - projection(target));
        } else if (policy == config::DialogueZoomPolicy::Disabled) {
            mapped = projection(baseline);
        } else {
            const double span = projection(70.0) - projection(baseline);
            const double progress = std::clamp((projection(sample) - projection(baseline)) / span, 0.0, 1.0);
            mapped = projection(baseline) + progress * (projection(target) - projection(baseline));
        }
        return static_cast<float>(2.0 * std::atan(mapped * viewport / (16.0 / 9.0)) / radians);
    }

    int CheckDialoguePolicy(bool enabled, config::DialogueZoomPolicy policy, float baseline = 110.0f)
    {
        diagnostics::SetEnabled(diagnosticMode);
        Memory receiver, output, component, vtable, code;
        receiver.Put(kAspectOffset, 32.0f / 9.0f);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, baseline);
        receiver.Put(0, vtable.Address());
        // Win64 wrapper for the production setter CALL and following UCOMISS.
        // The simulated engine setter writes the received argument to its
        // receiver, so a correct XMM1 in the callback alone cannot pass.
        constexpr std::uint8_t wrapper[]{
            0x56,                               // push rsi
            0x48, 0x83, 0xEC, 0x30,             // sub rsp, 30h
            0xF3, 0x0F, 0x7F, 0x74, 0x24, 0x20, // movdqu [rsp+20h], xmm6
            0x48, 0x8B, 0xF2,                   // mov rsi, rdx
            0x48, 0x8B, 0x01,                   // mov rax, [rcx]
            0x0F, 0x28, 0xF2,                   // movaps xmm6, xmm2
            0x0F, 0x28, 0xCA,                   // movaps xmm1, xmm2
            0xFF, 0x90, 0x08, 0x06, 0x00, 0x00, // call [rax+608h]
            0x0F, 0x2E, 0x76, 0x2C,             // ucomiss xmm6, [rsi+2Ch]
            0x75, 0x02, 0x7B, 0x1A,             // jne fallthrough; jnp equal
            0x31, 0xC0, 0xEB, 0x1B,             // fallthrough: xor eax,eax; jmp epilogue
            0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
            0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
            0x90, 0x90, 0x90, 0x90, 0x90, 0x90, // padding to the native branch target
            0xB8, 0x01, 0x00, 0x00, 0x00,       // equal: mov eax, 1
            0xF3, 0x0F, 0x6F, 0x74, 0x24, 0x20, // movdqu xmm6, [rsp+20h]
            0x48, 0x83, 0xC4, 0x30,             // add rsp, 30h
            0x5E, 0xC3                          // pop rsi; ret
        };
        constexpr std::uint8_t setter[]{0xF3, 0x0F, 0x11, 0x89, 0x30, 0x02, 0x00, 0x00, 0xC3};
        constexpr std::size_t callOffset = 23, returnOffset = callOffset + 6, setterOffset = 128;
        std::memcpy(code.bytes, wrapper, sizeof(wrapper));
        std::memcpy(code.bytes + setterOffset, setter, sizeof(setter));
        vtable.Put(0x608, code.Address() + setterOffset);
        code.Protect(PAGE_EXECUTE_READ);
        Check(FlushInstructionCache(GetCurrentProcess(), code.bytes, 4096), "flush Dialogue code fixture");
        const auto returnSite = hooks::ResolvePostExitBlendPostSetter({code.bytes, 4096});
        Check(returnSite && returnSite.hook == code.bytes + returnOffset,
            "production resolver must validate the Dialogue return instruction pair");
        component.Put(0x54, 70.0f);
        component.Put(0x58, baseline);
        fixtureViewport = 32.0f / 9.0f;
        g_logger = std::make_shared<spdlog::logger>("operation-fixture", std::make_shared<ObservingSink>());
        Check(g_nativeCallbackAdmission.Open(), "Dialogue fixture admission");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig settings;
            settings.dialogueZoomPolicy = config::DialogueZoomPolicy::Disabled;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, settings), "Dialogue fixture initialization");
        }
        g_runtimeInitializationComplete = g_cameraWriterHookGate = true;
        g_gameplayRecoveryObservationAvailable = g_dialogueNonNativeCapabilityAvailable = true;
        if (!diagnosticMode) {
            SafetyHookContext invalid{};
            SafeMidHookEntry<&TraceDialogueBoundary>(invalid);
            SafeMidHookEntry<&TraceDialogueBoundary>(invalid);
            DrainCameraOperationLog();
            Check(std::count_if(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
                return line.find("reason=authority-rejected") != std::string::npos;
            }) == 1, "ordinary log must report a rejection without repeating it");
            observedLogs.clear();
        }
        auto primary = safetyhook::MidHook::create(code.bytes + callOffset,
            SafeMidHookEntry<&TraceDialogueBoundary>, safetyhook::MidHook::StartDisabled);
        Check(primary && primary->original_bytes().size() == 6 && bool(primary->enable()),
            "install actual Dialogue setter CALL trampoline");
        safetyhook::MidHook post;
        if (diagnosticMode) {
            auto observer = safetyhook::MidHook::create(returnSite.hook,
                SafeMidHookEntry<&TracePostExitBlendSetterReturn>, safetyhook::MidHook::StartDisabled);
            Check(observer && bool(observer->enable()), "install Diagnostics ON setter return trampoline");
            post = std::move(*observer);
            g_runtime.postExitBlendSetterReturnAvailable = true;
        }
        const auto selected = ApplyRuntimeSetting(plugin::RuntimeSettingMutation::Dialogue(policy), nullptr);
        Check(selected.accepted, "Dialogue policy setting was rejected");
        if (!enabled)
            Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::DialogueEnabled(false), nullptr).accepted,
                "Dialogue disable was rejected");
        plugin::RuntimeSettingsSnapshot settings;
        Check(ReadRuntimeSettings(settings, nullptr) && settings.dialogueZoomPolicy == policy &&
            settings.dialogueEnabled == enabled, "setting must be committed before the new Dialogue");

        const auto nativeStore = [&](Memory& source, Memory& destination, float sample) {
            auto context = Context(source, destination, sample);
            Writer(context);
            // The native MOVSS writes to RBX+30h, independently of the
            // receiver's camera field and the setter's native trajectory.
            destination.Put(0x30, context.xmm0.f32[0]);
            ObserveCameraWriterPostStore(context);
            ObserveCameraWriterPostProcess(context);
            return destination.Get<float>(0x30);
        };
        auto initialWriter = Context(receiver, output, baseline);
        Writer(initialWriter);
        float endpoint{};
        using NativeDialogue = unsigned (*)(void*, void*, float);
        const auto call = reinterpret_cast<NativeDialogue>(code.bytes);
        using Phase = plugin::OverlayDialoguePhase;
        const auto checkPhase = [](Phase expected, const char* message) {
            const auto facts = ReadFacts();
            Check(facts.dialoguePhase.valid && facts.dialoguePhase.value == expected, message);
            if (expected == Phase::Candidate)
                Check(!facts.activeDialogueZoomPolicy.valid, "candidate must not capture an active policy");
        };
        const auto setterSample = [&](float sample, float target) {
            component.Put(0x54, target);
            Check(call(receiver.bytes, component.bytes + 0x28, sample) == unsigned(sample == target),
                "setter continuation must preserve the native comparison");
            Near(receiver.Get<float>(kCameraWorldFovOffset), sample,
                "unconfirmed setter must store the native argument");
        };
        const auto field = [](const std::string& line, const char* key) -> const char* {
            const auto pos = line.find(key);
            Check(pos != std::string::npos, "missing lifecycle field");
            return line.c_str() + pos + std::strlen(key);
        };
        std::uint64_t lastLifecycleSequence = 0;
        const auto checkSetterRecord = [&](const char* reason, const char* phase,
            float sample, float target, float expectedBaseline, float previousTarget) {
            DrainCameraOperationLog();
            const auto count = std::count_if(observedLogs.begin(), observedLogs.end(),
                [](const auto& line) { return line.starts_with("DIALOGUE_LIFECYCLE"); });
            Check(count == (diagnosticMode ? 1 : 0), "setter event must have one detailed record only when enabled");
            if (diagnosticMode) {
                const auto& line = *std::find_if(observedLogs.begin(), observedLogs.end(),
                    [](const auto& entry) { return entry.starts_with("DIALOGUE_LIFECYCLE"); });
                Check(line.find("event=setter") != std::string::npos &&
                    line.find(reason) != std::string::npos && line.find(phase) != std::string::npos,
                    "setter record must describe this transition");
                const auto sequence = std::strtoull(field(line, "seq="), nullptr, 10);
                Check(sequence > lastLifecycleSequence && std::strtoull(field(line, "rev="), nullptr, 10) != 0,
                    "setter record must have a fresh sequence and revision");
                lastLifecycleSequence = sequence;
                Check(std::strtoull(field(line, "receiver="), nullptr, 0) == receiver.Address() &&
                    std::strtoull(field(line, "source="), nullptr, 0) == component.Address() + 0x28,
                    "setter record must identify the current receiver and source");
                Check(std::strtof(field(line, "input="), nullptr) == sample &&
                    std::strtof(field(line, "argument="), nullptr) == sample &&
                    std::strtof(field(line, "native_target="), nullptr) == target &&
                    std::strtof(field(line, "baseline="), nullptr) == expectedBaseline &&
                    (std::isnan(previousTarget) ? std::isnan(std::strtof(field(line, "previous_target="), nullptr)) :
                     std::strtof(field(line, "previous_target="), nullptr) == previousTarget),
                    "setter record must identify the current sample, target and candidate baseline");
            }
            observedLogs.clear();
        };
        DrainCameraOperationLog();
        observedLogs.clear();
        setterSample(baseline, 70.0f);
        checkPhase(Phase::Candidate, "initial setter must capture a candidate");
        checkSetterRecord("reason=candidate-captured", "phase=0->1", baseline, 70.0f, baseline, NAN);
        const float replacementStart = baseline - 1.0f;
        setterSample(replacementStart, 75.0f);
        checkPhase(Phase::Candidate, "changed target must recapture without activating Dialogue");
        // The old Inactive assertion must reject this actual state.
        Check(ReadFacts().dialoguePhase.value != Phase::Inactive, "old inactive expectation must fail");
        checkSetterRecord("reason=setter-sample", "phase=1->1", replacementStart, 75.0f, replacementStart, 70.0f);
        setterSample(replacementStart, replacementStart);
        checkPhase(Phase::Inactive, "target at the new baseline must cancel the candidate");
        checkSetterRecord("reason=native-target-changed", "phase=1->0",
            replacementStart, replacementStart, replacementStart, 75.0f);

        // A stationary candidate has its native target at the Gameplay reference.
        setterSample(baseline, baseline);
        checkPhase(Phase::Candidate, "stationary Writer requires a fresh valid candidate");
        checkSetterRecord("reason=candidate-captured", "phase=0->1", baseline, baseline, baseline, NAN);
        auto stationaryWriter = Context(receiver, output, baseline);
        Writer(stationaryWriter);
        checkPhase(Phase::Inactive, "current stationary Gameplay Writer must retire the candidate");
        DrainCameraOperationLog();
        const auto writerRecords = std::count_if(observedLogs.begin(), observedLogs.end(),
            [](const auto& line) { return line.starts_with("DIALOGUE_LIFECYCLE"); });
        Check(writerRecords == (diagnosticMode ? 1 : 0), "stationary Writer detail follows Diagnostics");
        if (diagnosticMode) {
            const auto& line = *std::find_if(observedLogs.begin(), observedLogs.end(),
                [](const auto& entry) { return entry.starts_with("DIALOGUE_LIFECYCLE"); });
            Check(line.find("event=writer reason=stationary-gameplay-writer") != std::string::npos &&
                line.find("phase=1->0") != std::string::npos &&
                std::strtoull(field(line, "receiver="), nullptr, 0) == receiver.Address() &&
                std::strtoull(field(line, "output="), nullptr, 0) == output.Address() &&
                std::strtoull(field(line, "writer_id="), nullptr, 10) != 0 &&
                std::strtoull(field(line, "seq="), nullptr, 10) > lastLifecycleSequence,
                "stationary record must correlate to this Writer and candidate");
        }
        observedLogs.clear();
        component.Put(0x54, 70.0f);
        unsigned entryIndex = 0;
        for (const float sample : {baseline, baseline - 2.0f, baseline - 5.0f,
                (baseline + 70.0f) * 0.5f, 70.0f}) {
            Check(call(receiver.bytes, component.bytes + 0x28, sample) == unsigned(sample == 70.0f),
                "relocated continuation must preserve the native FOV comparison");
            Near(receiver.Get<float>(kCameraWorldFovOffset), sample,
                "ordinary setter must preserve the independent native trajectory");
            endpoint = nativeStore(receiver, output, sample);
            const auto phase = ReadFacts().dialoguePhase;
            const bool active = entryIndex++ != 0;
            checkPhase(active ? Phase::Active : Phase::Candidate, "entry must promote on the first descending sample");
            if (active && enabled) {
                const auto captured = ReadFacts().activeDialogueZoomPolicy;
                Check(captured.valid && captured.value == policy, "entry must capture the selected policy");
            }
            const float expected = ExpectedDialogueWriter(sample, baseline, policy, enabled && active, fixtureViewport);
            Near(endpoint, expected, "final native store must reflect the active Dialogue policy exactly once");
            const auto published = ReadFacts();
            if (active) {
                const auto& planned = published.cameraState.evidence.currentOutputFov;
                Check(planned.valid, "Camera State must publish the final Writer proposal");
                Near(planned.value, expected, "published Writer proposal must match the final native store");
            }
        }
        const float expectedEndpoint = ExpectedDialogueWriter(70.0f, baseline, policy, enabled, fixtureViewport);
        Near(endpoint, expectedEndpoint, "ordinary Dialogue final endpoint");
        const float wideViewport = fixtureViewport;
        fixtureViewport = 16.0f / 9.0f;
        receiver.Put(kAspectOffset, fixtureViewport);
        Near(nativeStore(receiver, output, 70.0f),
            ExpectedDialogueWriter(70.0f, baseline, policy, enabled, fixtureViewport),
            "native-aspect final store must apply Dialogue without HorPlus");
        fixtureViewport = wideViewport;
        receiver.Put(kAspectOffset, fixtureViewport);
        const auto facts = ReadFacts();
        Check(facts.dialoguePhase.value == plugin::OverlayDialoguePhase::Active,
            "ordinary Dialogue must commit Active");
        if (enabled)
            Check(facts.activeDialogueZoomPolicy.valid && facts.activeDialogueZoomPolicy.value == policy,
                "committed Dialogue must report the selected policy");
#ifdef RUNTIME_AUTHORITY_CUTOVER_FIXTURE
        Check(g_runtimeSettings.Publish({&ApplyRuntimeSetting, nullptr,
            &ReadRuntimeSettings, nullptr, &ReadOverlaySemanticSnapshot, nullptr,
            [](const plugin::RuntimeSettingMutation&, void*) { return true; }, nullptr}),
            "publish shared settings path");
        const auto nextPolicy = policy == config::DialogueZoomPolicy::Adaptive
            ? config::DialogueZoomPolicy::Disabled : config::DialogueZoomPolicy::Adaptive;
        const auto beforeSettingWake = wakes;
        const auto overlayChange = g_runtimeSettings.ApplyAndPersist(
            plugin::RuntimeSettingMutation::Dialogue(nextPolicy));
        plugin::RuntimeSettingsSnapshot selectedSettings{};
        plugin::OverlaySemanticSnapshot active{};
        Check(overlayChange.mutation.changed && overlayChange.persisted &&
            wakes == beforeSettingWake + 1 && !wakeHeldGate &&
            g_runtimeSettings.Snapshot(selectedSettings) && selectedSettings.dialogueZoomPolicy == nextPolicy &&
            g_runtimeSettings.SemanticSnapshot(active) &&
            (!enabled || (active.activeDialogueZoomPolicy.valid &&
                active.activeDialogueZoomPolicy.value == policy)),
            "Overlay selection wakes once after the gate and preserves active policy");
        const auto hotkeyChange = g_runtimeSettings.ApplyAndPersist(
            plugin::RuntimeSettingMutation::Dialogue(policy));
        const auto unchanged = g_runtimeSettings.ApplyAndPersist(
            plugin::RuntimeSettingMutation::Dialogue(policy));
        Check(hotkeyChange.mutation.changed && !unchanged.mutation.changed &&
            wakes == beforeSettingWake + 2 && !wakeHeldGate &&
            g_runtimeSettings.Snapshot(selectedSettings) && selectedSettings.dialogueZoomPolicy == policy,
            "hotkey settings path wakes once and ignores unchanged selection");
#endif
        for (unsigned i = 0; i < 100; ++i) {
            auto guard = g_cameraCorrectionGate.Acquire();
            PublishAuthorityCameraState();
        }
        DrainCameraOperationLog();
        const auto records = std::count_if(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
            return line.find("CAMERA_STATE_COMMITTED") != std::string::npos;
        });
        Check(records <= 5, "ordinary operational log must suppress repeated state");
        Check(std::any_of(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
            return line.find("reason=native-fov-descent phase=1->2") != std::string::npos;
        }), "ordinary log must identify native descent promoting Candidate to Active");
        if (!diagnosticMode) {
            Check(std::none_of(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
                return line.find("setter-sample") != std::string::npos ||
                    line.find("candidate-captured") != std::string::npos ||
                    line.find("stationary-gameplay-writer") != std::string::npos ||
                    line.find("writer_scope=0x") != std::string::npos;
            }), "ordinary operational log must omit diagnostic samples and candidate churn");
        } else {
            Check(std::any_of(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
                return line.find("setter-sample") != std::string::npos;
            }), "Diagnostics ON must retain detailed setter samples");
        }
        for (unsigned i = 0; i < 64; ++i)
            Check(g_runtime.cameraOperationLog.TryPush({}), "fill bounded operational log");
        const auto dropped = g_runtime.cameraOperationLog.Counters().droppedFull;
        const auto mode = ApplyRuntimeSetting(
            plugin::RuntimeSettingMutation::Gameplay(config::GameplayMode::HorPlus), nullptr);
        Check(mode.accepted && mode.changed && ReadRuntimeSettings(settings, nullptr) &&
            settings.gameplayMode == config::GameplayMode::HorPlus &&
            g_runtime.cameraOperationLog.Counters().droppedFull > dropped,
            "a full operational log must not block a committed camera setting");
        DrainCameraOperationLog();
        Check(std::any_of(observedLogs.begin(), observedLogs.end(), [](const auto& line) {
            return line.find("CAMERA_OPERATION_LOG_DROPPED full=") != std::string::npos;
        }), "the operational log must report lost records regardless of Diagnostics");
        if (enabled && policy == config::DialogueZoomPolicy::Adaptive && baseline == 110.0f) {
            const auto verifyWriter = [&](float sample, config::DialogueZoomPolicy captured,
                    bool correcting, float exitStart = NAN) {
                const auto actual = nativeStore(receiver, output, sample);
                const auto expected = ExpectedDialogueWriter(sample, baseline, captured, correcting,
                    fixtureViewport, exitStart);
                Near(actual, expected, "sequential Dialogue final native store");
            };
            const auto verifyPolicy = [&](config::DialogueZoomPolicy captured) {
                const auto facts = ReadFacts();
                Check(facts.activeDialogueZoomPolicy.valid && facts.activeDialogueZoomPolicy.value == captured,
                    "active Dialogue must retain its captured policy");
            };
            // This fixture has an independently initialized receiver, output, valid flags,
            // 32:9 viewport and enabled Gameplay HorPlus. Candidate alone cannot own
            // Dialogue correction or suppress the independent Gameplay correction.
            Near(receiver.Get<float>(kAspectOffset), fixtureViewport, "candidate native aspect guard");
            Check((receiver.Get<std::uint8_t>(kFlagsOffset) & 4) != 0 &&
                receiver.Address() != output.Address(), "candidate native receiver and flags guards");
            plugin::RuntimeSettingsSnapshot gameplaySettings{};
            Check(ReadRuntimeSettings(gameplaySettings, nullptr) &&
                gameplaySettings.gameplayMode == config::GameplayMode::HorPlus &&
                gameplaySettings.gameplayEnabled, "candidate independent Gameplay guards");
            auto activePolicy = policy;
            for (auto next : {config::DialogueZoomPolicy::Reduced, config::DialogueZoomPolicy::Disabled,
                              config::DialogueZoomPolicy::Adaptive}) {
                Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::Dialogue(next), nullptr).accepted,
                    "select next Dialogue policy");
                verifyPolicy(activePolicy);
                component.Put(0x54, baseline);
                const float exitStart = 70.0f + (baseline - 70.0f) * 0.16f;
                const float exitMiddle = (baseline + exitStart) * 0.5f;
                for (unsigned step = 0; step < 3; ++step) {
                    const float sample = step == 0 ? exitStart : step == 1 ? exitMiddle : baseline;
                    Check(call(receiver.bytes, component.bytes + 0x28, sample) == unsigned(sample == baseline),
                        "exit setter preserves native comparison");
                    Near(receiver.Get<float>(kCameraWorldFovOffset), sample, "exit setter preserves native argument");
                    if (step == 0) {
                        checkPhase(Phase::Active, "first exit sample must remain Active");
                        verifyPolicy(activePolicy);
                        verifyWriter(sample, activePolicy, true);
                    } else if (step == 1) {
                        checkPhase(Phase::Exiting, "second rising sample must confirm exit");
                        verifyPolicy(activePolicy);
                        verifyWriter(sample, activePolicy, true, exitStart);
                    } else {
                        verifyWriter(sample, activePolicy, false);
                        checkPhase(Phase::Inactive, "native return must retire the old Dialogue lifecycle");
                        Check(!ReadFacts().activeDialogueZoomPolicy.valid, "retired policy must be invalid");
                    }
                }
                component.Put(0x54, 70.0f);
                unsigned nextStep = 0;
                for (float sample : {baseline, baseline - 2.0f, baseline - 5.0f,
                        (baseline + 70.0f) * 0.5f, 70.0f}) {
                    Check(call(receiver.bytes, component.bytes + 0x28, sample) == unsigned(sample == 70.0f),
                        "next entry preserves native comparison");
                    Near(receiver.Get<float>(kCameraWorldFovOffset), sample, "next entry preserves native argument");
                    checkPhase(nextStep == 0 ? Phase::Candidate : Phase::Active,
                        "next entry must activate on first descending sample");
                    if (nextStep != 0) verifyPolicy(next);
                    verifyWriter(sample, next, nextStep != 0);
                    ++nextStep;
                }
                verifyPolicy(next);
                activePolicy = next;
            }
        }
        // Output buffers may change while the camera receiver stays the same.
        // A different receiver must never inherit the Dialogue policy.
        Memory alternateOutput, foreignReceiver;
        foreignReceiver.Put(kAspectOffset, fixtureViewport);
        foreignReceiver.Put(kFlagsOffset, std::uint8_t{4});
        foreignReceiver.Put(kCameraWorldFovOffset, 70.0f);
        Near(nativeStore(foreignReceiver, output, 70.0f),
            ExpectedDialogueWriter(70.0f, baseline, policy, false, fixtureViewport),
            "foreign camera receiver must not inherit Dialogue correction");
        Near(nativeStore(receiver, alternateOutput, 70.0f), expectedEndpoint,
            "the bound camera retains its Dialogue policy with a new output buffer");
        std::cout << std::setprecision(9) << "baseline=" << baseline << " expected=" << expectedEndpoint
            << " dialogue endpoint=" << endpoint << " phase=active policy="
            << static_cast<unsigned>(policy) << " enabled=" << enabled << '\n';
        post.reset();
        primary->reset();
        ResetAllRuntimeResources();
        return 0;
    }

    int CheckDialogueEpisode(config::GameplayMode mode, config::DialogueZoomPolicy policy, bool recorded, int cancellationCase = 0)
    {
        diagnostics::SetEnabled(diagnosticMode);
        g_stopping.store(false, std::memory_order_release);
        Memory receiver, otherReceiver, output, a, b, c, vtable, code;
        const float baseline = recorded ? 90.6382828f : 110.0f;
        const float endpoint = recorded ? 90.655739f : 105.0f;
        const auto nextPolicy = policy == config::DialogueZoomPolicy::Adaptive
            ? config::DialogueZoomPolicy::Reduced : config::DialogueZoomPolicy::Adaptive;
        fixtureViewport = 32.0f / 9.0f;
        receiver.Put(kAspectOffset, mode == config::GameplayMode::RuntimeCombine ? 16.0f / 9.0f : fixtureViewport);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, baseline);
        receiver.Put(0, vtable.Address());
        otherReceiver.Put(0, vtable.Address());
        code.bytes[0] = 0xC3; code.Protect(PAGE_EXECUTE_READ);
        vtable.Put(0x608, code.Address());
        for (auto* component : {&a, &b, &c}) {
            component->Put(0x54, 70.0f);
            component->Put(0x58, baseline);
        }
        b.Put(0x54, endpoint);
        Check(g_nativeCallbackAdmission.Open(), "episode admission");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig settings;
            settings.gameplayMode = mode; settings.dialogueZoomPolicy = policy;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, settings), "episode initialization");
        }
        g_runtimeInitializationComplete = g_cameraWriterHookGate = g_cinematicHookGate = true;
        g_gameplayRecoveryObservationAvailable = g_dialogueNonNativeCapabilityAvailable = true;
        const auto setter = [&](Memory& component, float sample) {
            auto context = Context(receiver, output, sample);
            context.rcx = receiver.Address(); context.rsi = component.Address() + 0x28;
            context.xmm6.f32[0] = sample; context.xmm1.f32[0] = sample;
            SafeMidHookEntry<&TraceDialogueBoundary>(context);
            Near(context.xmm1.f32[0], sample, "ordinary setter remains native");
        };
        const auto store = [&](float sample) {
            auto context = Context(receiver, output, sample);
            Writer(context);
            output.Put(0x30, context.xmm0.f32[0]);
            ObserveCameraWriterPostStore(context);
            ObserveCameraWriterPostProcess(context);
            return output.Get<float>(0x30);
        };
        const auto expected = [&](float sample, config::DialogueZoomPolicy selected, bool active, float exit = NAN) {
            const float aspect = mode == config::GameplayMode::AspectRecalculation
                ? 16.0f / 9.0f : fixtureViewport;
            return ExpectedDialogueWriter(sample, baseline, selected, active, aspect, exit, endpoint);
        };
        auto seed = Context(receiver, output, baseline); Writer(seed);
        for (float f : {baseline, baseline - 2, baseline - 5, (baseline + 70) * 0.5f, 70.0f}) setter(a, f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "A active");
        Near(store(70), expected(70, policy, true), "A endpoint");
        if (cancellationCase) {
            const auto direct = [&](Memory& component, float sample, float target, bool readable,
                std::uint32_t thread, std::uintptr_t who, bool validated) {
                auto guard = g_cameraCorrectionGate.Acquire();
                float argument = sample;
                const auto result = g_cameraLifecycle.DialogueBoundary(g_cameraCorrectionGate).ProcessNative(
                    {component.Address() + 0x28, component.Address(), who, thread,
                        sample, baseline, target, validated, readable}, argument);
                Check(std::bit_cast<std::uint32_t>(argument) == std::bit_cast<std::uint32_t>(sample) &&
                    !result.prepareArgument, "ordinary setter preserves native argument");
                return result;
            };
            const auto thread = GetCurrentThreadId();
            const auto who = receiver.Address();
            const auto first = direct(b, 70.020088f, endpoint, true, thread, who, true);
            Check(first.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Active,
                "B1 is an unconfirmed candidate");
            if (cancellationCase <= 3) {
                const float invalid = cancellationCase == 2 ? NAN : 70.08f;
                const float target = cancellationCase == 3 ? NAN : endpoint;
                const auto cancelled = direct(b, invalid, target, cancellationCase != 1, thread, who, true);
                const auto repeated = direct(b, invalid, target, cancellationCase != 1, thread, who, true);
                Check(!repeated.decision.accepted && repeated.decision.revision == cancelled.decision.revision,
                    "repeated invalid B does not commit again");
                const auto second = direct(b, 70.121719f, endpoint, true, thread, who, true);
                const float secondStore = store(70.121719f);
                Check(second.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Active,
                    "B2 after invalid is first sample, not a confirmed exit");
                Check(!cancelled.decision.accepted && cancelled.decision.revision == first.decision.revision + 1,
                    "invalid B cancels candidate with one revision");
                Near(secondStore, expected(70.121719f, policy, true),
                    "unconfirmed B keeps captured Dialogue policy");
                const auto third = direct(b, 70.251068f, endpoint, true, thread, who, true);
                Check(third.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Exiting,
                    "B3 confirms the new pair");
                Near(store(70.251068f), expected(70.251068f, policy, true, 70.121719f),
                    "new pair uses captured Dialogue policy");
            } else if (cancellationCase == 4) {
                const auto foreignSource = direct(c, 70.08f, endpoint, false, thread, who, true);
                const auto foreignThread = direct(b, 70.08f, endpoint, false, thread + 1, who, true);
                const auto foreignReceiver = direct(b, 70.08f, endpoint, false, thread, otherReceiver.Address(), true);
                const auto unvalidated = direct(b, 70.08f, endpoint, false, thread, who, false);
                const auto second = direct(b, 70.121719f, endpoint, true, thread, who, true);
                Check(second.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Exiting,
                    "foreign callbacks cannot break B pair");
                for (const auto& rejected : {foreignSource, foreignThread, foreignReceiver, unvalidated}) {
                    if (rejected.decision.accepted || rejected.decision.revision != first.decision.revision)
                        std::cerr << "foreign invalid accepted=" << rejected.decision.accepted
                            << " revision=" << rejected.decision.revision << " expected=" << first.decision.revision << std::endl;
                    Check(!rejected.decision.accepted && rejected.decision.revision == first.decision.revision,
                        "foreign invalid callback leaves candidate and revision unchanged");
                }
                const auto invalid = direct(b, 70.2f, NAN, false, thread, who, true);
                Check(!invalid.decision.accepted && invalid.decision.revision == second.decision.revision,
                    "invalid confirmed B does not commit");
                Near(store(70.121719f), expected(70.121719f, policy, true, 70.020088f),
                    "confirmed B survives invalid callback");
            } else if (cancellationCase == 5) {
                const auto changed = direct(b, 70.08f, endpoint - 1, true, thread, who, true);
                Check(changed.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Active,
                    "changed target starts a new pair");
                const auto next = direct(b, 70.12f, endpoint - 1, true, thread, who, true);
                Check(next.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Exiting,
                    "changed target pair confirms");
            } else if (cancellationCase == 6) {
                const auto falling = direct(b, 70.01f, endpoint, true, thread, who, true);
                const auto next = direct(b, 70.08f, endpoint, true, thread, who, true);
                Check(falling.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Active &&
                    next.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Active,
                    "falling sample breaks the old pair");
                const auto last = direct(b, 70.12f, endpoint, true, thread, who, true);
                Check(last.phaseAfter == plugin::lifecycle_authority::DialoguePhase::Exiting,
                    "new rising pair confirms");
            } else if (cancellationCase == 8) {
                const auto resumed = direct(a, 70.0f, 70.0f, true, thread, who, true);
                const auto invalid = direct(b, 70.08f, endpoint, false, thread, who, true);
                Check(!invalid.decision.accepted && invalid.decision.revision == resumed.decision.revision,
                    "invalid without pending candidate leaves revision unchanged");
                Near(store(70.0f), expected(70.0f, policy, true), "no candidate preserves episode");
            } else if (cancellationCase == 7) {
                direct(b, 70.08f, endpoint, false, thread, who, true);
                setter(a, 70.0f);
                Near(store(70.0f), expected(70.0f, policy, true), "A resumes after cancellation");
            }
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle);
            std::construct_at(&g_cameraLifecycle);
            std::cout << "Dialogue cancellation PASS " << cancellationCase;
            return 0;
        }
        // One unrelated observation cannot close or permanently block A.
        setter(b, 70.020088f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "single B keeps A");
        Near(store(70.020088f), expected(70.020088f, policy, true), "unconfirmed B retains contextual policy");
        setter(a, 70.0f);
        Near(store(70.0f), expected(70.0f, policy, true), "A resumes without delay");
        // A matching scalar does not establish a foreign Writer's provenance.
        setter(b, 107.042f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active,
            "one high-valued B cannot start an exit");
        Near(store(107.042f), expected(107.042f, policy, true),
            "out-of-interval B uses Gameplay only");
        setter(a, 70.0f);
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            float argument = 70.12f;
            const auto result = g_cameraLifecycle.DialogueBoundary(g_cameraCorrectionGate).ProcessNative(
                {b.Address() + 0x28, b.Address(), receiver.Address(), GetCurrentThreadId() + 1,
                    70.12f, baseline, endpoint, true, true}, argument);
            Check(!result.prepareArgument && argument == 70.12f,
                "foreign thread cannot prepare the setter");
        }
        setter(a, 70.0f);
        Near(store(70.0f), expected(70.0f, policy, true), "A resumes after foreign thread");
        b.Put(0x54, NAN); setter(b, 70.1f);
        b.Put(0x54, endpoint); setter(b, 70.1f); setter(b, 70.1f);
        b.Put(0x54, endpoint - 1.0f); setter(b, 70.2f);
        setter(a, 70.0f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active,
            "invalid, stationary and changed-target B cannot end A");
        b.Put(0x54, endpoint);
        Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::Dialogue(nextPolicy),
            nullptr).accepted, "select next policy");
        setter(b, 70.020088f);
        setter(b, 70.121719f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Exiting, "B confirmed");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            float argument = 70.2f;
            const auto rejected = g_cameraLifecycle.DialogueBoundary(g_cameraCorrectionGate).ProcessNative(
                {c.Address() + 0x28, c.Address(), receiver.Address(), GetCurrentThreadId() + 1,
                    70.2f, baseline, endpoint, true, true}, argument);
            Check(!rejected.decision.accepted && !rejected.prepareArgument && argument == 70.2f,
                "foreign thread rejected during confirmed exit");
        }
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            float argument = 70.2f;
            const auto rejected = g_cameraLifecycle.DialogueBoundary(g_cameraCorrectionGate).ProcessNative(
                {b.Address() + 0x28, b.Address(), receiver.Address(), GetCurrentThreadId() + 1,
                    70.2f, baseline, endpoint, true, true}, argument);
            Check(!rejected.decision.accepted && !rejected.prepareArgument && argument == 70.2f,
                "foreign thread cannot revoke the same-source exit");
            const auto invalid = g_cameraLifecycle.DialogueBoundary(g_cameraCorrectionGate).ProcessNative(
                {b.Address() + 0x28, b.Address(), receiver.Address(), GetCurrentThreadId(),
                    70.2f, baseline, NAN, true, false}, argument);
            Check(!invalid.decision.accepted && !invalid.prepareArgument,
                "unreadable target cannot revoke a confirmed exit");
        }
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Exiting,
            "foreign thread preserves confirmed exit");
        setter(b, 70.251068f);
        Near(store(70.251068f), expected(70.251068f, policy, true, 70.020088f), "B exit mapping");
        Check(ReadFacts().activeDialogueZoomPolicy.value == policy, "episode retains captured policy");
        setter(b, endpoint);
        Near(store(70.020088f), expected(70.020088f, policy, true, 70.020088f),
            "delayed Writer does not retire endpoint");
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Exiting,
            "endpoint waits for matching native Writer");
        Near(store(endpoint), expected(endpoint, policy, true, 70.020088f), "endpoint uses exit policy");
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Inactive, "endpoint closes episode");
        Near(store(endpoint), expected(endpoint, policy, false), "post-endpoint native Writer is continuous");
        for (float f : {baseline, baseline - 2, baseline - 5, (baseline + 70) * 0.5f, 70.0f}) setter(c, f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active &&
            ReadFacts().activeDialogueZoomPolicy.value == nextPolicy,
            "C captures selected policy");
        Near(store(70), expected(70, nextPolicy, true), "C endpoint");
        setter(b, 70.02f); setter(b, 70.12f); setter(b, endpoint);
        // No Writer follows the endpoint. A new valid entry closes it locally.
        for (float f : {baseline, baseline - 2, baseline - 5, (baseline + 70) * 0.5f, 70.0f}) setter(a, f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active,
            "next entry closes endpoint without Writer");
        Near(store(70), expected(70, nextPolicy, true), "next entry store");
        Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::GameplayEnabled(false), nullptr).accepted,
            "disable Gameplay independently");
        Near(store(70), ExpectedDialogueWriter(70, baseline, nextPolicy, true, 16.0f / 9.0f),
            "Dialogue remains active without Gameplay");
        ResetAllRuntimeResources();
        std::destroy_at(&g_cameraLifecycle);
        std::construct_at(&g_cameraLifecycle);
        std::cout << "Dialogue episode PASS";
        return 0;
    }

    int CheckDialogueEpisodes(config::GameplayMode mode)
    {
        for (const auto policy : {config::DialogueZoomPolicy::Native, config::DialogueZoomPolicy::Adaptive,
                config::DialogueZoomPolicy::Reduced, config::DialogueZoomPolicy::Disabled})
            for (bool recorded : {false, true})
                CheckDialogueEpisode(mode, policy, recorded);
        for (int cancellationCase = 1; cancellationCase <= 8; ++cancellationCase)
            CheckDialogueEpisode(mode, config::DialogueZoomPolicy::Reduced, false, cancellationCase);
        return 0;
    }

    int CheckDialogueOwnershipAndGameplayToggle(config::GameplayMode mode, bool checkOwnership)
    {
        diagnostics::SetEnabled(diagnosticMode);
        Memory receiver, output, alternateOutput, componentA, componentB, vtable, code;
        fixtureViewport = 32.0f / 9.0f;
        receiver.Put(kAspectOffset, mode == config::GameplayMode::HorPlus ? fixtureViewport : 16.0f / 9.0f);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, 110.0f);
        receiver.Put(0, vtable.Address());
        // A valid executable setter target for the production receiver check.
        code.bytes[0] = 0xC3;
        code.Protect(PAGE_EXECUTE_READ);
        vtable.Put(0x608, code.Address());
        for (auto* component : {&componentA, &componentB}) {
            component->Put(0x54, 70.0f);
            component->Put(0x58, 110.0f);
        }
        Check(g_nativeCallbackAdmission.Open(), "ownership fixture admission");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig settings;
            settings.gameplayMode = mode;
            settings.dialogueZoomPolicy = config::DialogueZoomPolicy::Reduced;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, settings), "ownership fixture initialize");
        }
        g_runtimeInitializationComplete = g_cameraWriterHookGate = g_cinematicHookGate = true;
        g_gameplayRecoveryObservationAvailable = g_dialogueNonNativeCapabilityAvailable = true;
        const auto setter = [&](Memory& component, float sample) {
            auto context = Context(receiver, output, sample);
            context.rcx = receiver.Address();
            context.rsi = component.Address() + 0x28;
            context.xmm6.f32[0] = sample;
            context.xmm1.f32[0] = sample;
            SafeMidHookEntry<&TraceDialogueBoundary>(context);
            Near(context.xmm1.f32[0], sample, "ordinary setter stays native");
        };
        const auto store = [&](float sample, bool alternate = false) {
            auto& destination = alternate ? alternateOutput : output;
            auto context = Context(receiver, destination, sample);
            Writer(context);
            // Model the validated native MOVSS [RBX+30h], XMM0 destination.
            destination.Put(0x30, context.xmm0.f32[0]);
            ObserveCameraWriterPostStore(context);
            ObserveCameraWriterPostProcess(context);
            return destination.Get<float>(0x30);
        };
        const auto expected = [&](float sample, bool dialogue, float aspect) {
            return ExpectedDialogueWriter(sample, 110.0f, config::DialogueZoomPolicy::Reduced,
                dialogue, aspect);
        };
        auto seed = Context(receiver, output, 110.0f);
        Writer(seed);
        setter(componentA, 110.0f);
        setter(componentA, 100.0f);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "A activates");
        Near(store(95.0f), expected(95.0f, true, mode == config::GameplayMode::AspectRecalculation ? 16.0f / 9.0f : fixtureViewport), "A Writer uses Reduced");
        if (checkOwnership) {
            const auto takeTrace = [&](bool writer, bool post, std::string_view reason) {
                bool found = false;
                plugin::detail::CameraOperation operation;
                while (g_runtime.cameraOperationLog.TryPop(operation)) {
                    if (!operation.dialogueTrace) continue;
                    const auto& t = *operation.dialogueTrace;
                    if (t.writer == writer && t.postStore == post && t.gate.reason == reason) {
                        Check(t.gate.selectedPolicy ==
                            static_cast<unsigned>(config::DialogueZoomPolicy::Adaptive) &&
                            t.gate.capturedPolicy == static_cast<unsigned>(config::DialogueZoomPolicy::Reduced),
                            "trace must distinguish selected and captured policy");
                        if (writer) Check(t.writerId != 0, "trace must identify the Writer");
                        if (post) Check(t.parentSequence && t.storedValid, "trace must correlate native store");
                        found = true;
                    }
                }
                return found;
            };
            Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::Dialogue(
                config::DialogueZoomPolicy::Adaptive), nullptr).accepted, "select next policy");
            g_runtime.postStoreObservationAvailable = true;
            // The foreign setter shares receiver, thread, generation and even
            // the numerical sample. Its Writer may arrive after that callback.
            setter(componentB, 95.0f);
            const auto afterForeign = ReadFacts();
            Check(afterForeign.dialoguePhase.value == plugin::OverlayDialoguePhase::Active &&
                afterForeign.activeDialogueZoomPolicy.value == config::DialogueZoomPolicy::Reduced,
                "foreign setter must retain A lifecycle");
            Check(takeTrace(false, false, "exit-unconfirmed") == diagnosticMode,
                "foreign setter trace follows Diagnostics");
            Near(store(95.0f, true), expected(95.0f, true, fixtureViewport), "contextual Writer uses captured policy");
            // Inspect the paired records together before draining the queue.
            bool writerTrace = false, postTrace = false;
            std::uint64_t writerId = 0, writerSequence = 0, postWriterId = 0, postParent = 0;
            plugin::detail::CameraOperation operation;
            while (g_runtime.cameraOperationLog.TryPop(operation)) {
                if (!operation.dialogueTrace) continue;
                const auto& t = *operation.dialogueTrace;
                if (t.writer) {
                    Check(t.writerId && t.gate.selectedPolicy == static_cast<unsigned>(config::DialogueZoomPolicy::Adaptive) &&
                        t.gate.capturedPolicy == static_cast<unsigned>(config::DialogueZoomPolicy::Reduced),
                        "Writer trace identity and captured policy");
                    if (!t.postStore) {
                        Check(t.gate.continuation && t.gate.sameReceiver && t.gate.sameThread &&
                            t.gate.sameGeneration && t.gate.provenanceAllowed,
                            "Writer trace must report contextual admission");
                        writerTrace = true; writerId = t.writerId; writerSequence = t.sequence;
                    } else if (t.parentSequence && t.storedValid) {
                        postTrace = true; postWriterId = t.writerId; postParent = t.parentSequence;
                    }
                }
            }
            Check(writerTrace == diagnosticMode && postTrace == diagnosticMode,
                "Writer and post-store traces follow Diagnostics");
            if (diagnosticMode) Check(writerId == postWriterId && writerSequence == postParent,
                "post-store trace correlates to the same Writer");
            Near(store(94.0f), expected(94.0f, true, fixtureViewport), "delayed Writer retains captured policy");
            setter(componentA, 93.0f);
            Near(store(93.0f), expected(93.0f, true, fixtureViewport), "confirmed A resumes correction");
        } else {
            Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::GameplayEnabled(false), nullptr).accepted,
                "disable Gameplay only");
            Near(store(70.0f), expected(70.0f, true, 16.0f / 9.0f), "first Writer after Gameplay disable");
            // The engine may retain its ultrawide aspect while restoration
            // is deferred. Dialogue must still map the independent FOV sample.
            // Model the next native aspect update separately.
            Near(receiver.Get<float>(kAspectOffset),
                mode == config::GameplayMode::AspectRecalculation ? 16.0f / 9.0f : fixtureViewport,
                "deferred restoration must not overwrite native aspect");

            receiver.Put(kAspectOffset, 16.0f / 9.0f);
            Near(store(90.0f), expected(90.0f, true, 16.0f / 9.0f), "subsequent Writer after Gameplay disable");
            Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active,
                "Gameplay toggle retains Dialogue lifecycle");
        }
        ResetAllRuntimeResources();
        std::cout << "Dialogue ownership/toggle PASS\n";
        return 0;
    }

    int CheckCameraPolicy(config::GameplayMode mode, bool nativeCinematic)
    {
        using Mode = config::GameplayMode;
        diagnostics::SetEnabled(diagnosticMode);
        Memory receiver, output;
        fixtureSource = receiver.Address();
        fixtureViewport = 32.0f / 9.0f;
        receiver.Put(kAspectOffset, mode == Mode::RuntimeCombine ? 16.0f / 9.0f : fixtureViewport);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, 110.0f);
        Check(g_nativeCallbackAdmission.Open(), "camera policy fixture admission");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig settings;
            settings.gameplayMode = mode;
            settings.cinematicFovMode = config::CinematicFovMode::NativeHorPlus;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, settings), "camera policy initialization");
        }
        g_runtimeInitializationComplete = g_cameraWriterHookGate = g_cinematicHookGate = true;
        auto context = Context(receiver, output, 110.0f);
        Writer(context);
        Near(context.xmm0.f32[0], mode == Mode::AspectRecalculation ? 110.0f : 141.40931f,
            "independent Gameplay writer argument");
        if (mode == Mode::RuntimeCombine)
            Near(receiver.Get<float>(kAspectOffset), fixtureViewport, "RuntimeCombine physically synchronized aspect");
        const float writerArgument = context.xmm0.f32[0];
        if (nativeCinematic) {
            context = Context(receiver, output, 90.0f);
            SafeMidHookEntry<&TraceCinematicEnter>(context);
            Near(context.xmm0.f32[0], 126.86990f, "NativeHorPlus must correct the authored ENTER argument");
            Check(ReadFacts().coordinator.value == plugin::OverlayCoordinatorState::CinematicActive,
                "Cinematic ENTER must publish active ownership");
        }
        std::cout << "camera policy=" << static_cast<unsigned>(mode) << " writer=" << writerArgument
            << " aspect=" << receiver.Get<float>(kAspectOffset)
            << " flags=" << static_cast<unsigned>(receiver.Get<std::uint8_t>(kFlagsOffset))
            << " cinematic=" << (nativeCinematic ? context.xmm0.f32[0] : 0.0f) << '\n';
        ResetAllRuntimeResources();
        return 0;
    }
}

int main(int argc, char** argv)
{
    try {
        Check(argc == 2 || argc == 3, "expected a scenario and optional Diagnostics mode");
        const std::string_view scenario = argv[1];
        if (scenario == "fault-log-open") return CheckStartupFault(true);
        if (scenario == "fault-optional-writer-hook") return CheckStartupFault(false);
        if (scenario == "fault-worker-format") return CheckStartupFault(false, true);
        if (argc == 3) {
            diagnosticMode = std::string_view(argv[2]) == "on";
            using Policy = config::DialogueZoomPolicy;
            if (scenario == "native-90") return CheckDialoguePolicy(true, Policy::Native, 90.0f);
            if (scenario == "adaptive-90") return CheckDialoguePolicy(true, Policy::Adaptive, 90.0f);
            if (scenario == "reduced-90") return CheckDialoguePolicy(true, Policy::Reduced, 90.0f);
            if (scenario == "disabled-90") return CheckDialoguePolicy(true, Policy::Disabled, 90.0f);
            if (scenario == "adaptive-recorded") return CheckDialoguePolicy(true, Policy::Adaptive, 90.631874f);
            if (scenario == "reduced-recorded") return CheckDialoguePolicy(true, Policy::Reduced, 90.631874f);
            if (scenario == "disabled-recorded") return CheckDialoguePolicy(true, Policy::Disabled, 90.631874f);
            if (scenario == "native") return CheckDialoguePolicy(true, Policy::Native);
            if (scenario == "native-recorded") return CheckDialoguePolicy(true, Policy::Native, 90.631874f);
            if (scenario == "adaptive") return CheckDialoguePolicy(true, Policy::Adaptive);
            if (scenario == "reduced") return CheckDialoguePolicy(true, Policy::Reduced);
            if (scenario == "disabled") return CheckDialoguePolicy(true, Policy::Disabled);
            if (scenario == "module-off") return CheckDialoguePolicy(false, Policy::Adaptive);
            using Mode = config::GameplayMode;
            if (scenario == "cancel-target-changed") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 5);
            if (scenario == "cancel-falling") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 6);
            if (scenario == "cancel-resume") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 7);
            if (scenario == "cancel-no-candidate") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 8);
            if (scenario == "cancel-c3") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 4);
            if (scenario == "cancel-c1") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 1);
            if (scenario == "cancel-c2-input") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 2);
            if (scenario == "cancel-c2-target") return CheckDialogueEpisode(config::GameplayMode::HorPlus, config::DialogueZoomPolicy::Reduced, false, 3);
            if (scenario == "episode-horplus") return CheckDialogueEpisodes(config::GameplayMode::HorPlus);
            if (scenario == "episode-combine") return CheckDialogueEpisodes(config::GameplayMode::RuntimeCombine);
            if (scenario == "episode-aspect") return CheckDialogueEpisodes(config::GameplayMode::AspectRecalculation);
            if (scenario == "dialogue-ownership") return CheckDialogueOwnershipAndGameplayToggle(Mode::RuntimeCombine, true);
            if (scenario == "dialogue-off-horplus") return CheckDialogueOwnershipAndGameplayToggle(Mode::HorPlus, false);
            if (scenario == "dialogue-off-combine") return CheckDialogueOwnershipAndGameplayToggle(Mode::RuntimeCombine, false);
            if (scenario == "dialogue-off-aspect") return CheckDialogueOwnershipAndGameplayToggle(Mode::AspectRecalculation, false);
            if (scenario == "gameplay-horplus") return CheckCameraPolicy(Mode::HorPlus, false);
            if (scenario == "gameplay-combine") return CheckCameraPolicy(Mode::RuntimeCombine, false);
            if (scenario == "gameplay-aspect") return CheckCameraPolicy(Mode::AspectRecalculation, false);
            if (scenario == "native-cinematic") return CheckCameraPolicy(Mode::HorPlus, true);
        }
        Check(scenario == "off" || scenario == "on", "unknown cutover fixture scenario");
        diagnosticMode = std::string_view(argv[1]) == "on";
        diagnostics::SetEnabled(diagnosticMode);
        fixtureViewport = 32.0f / 9.0f;
        Memory receiver, output, provider, vtable, stack;
        fixtureSource = receiver.Address();
        receiver.Put(kAspectOffset, fixtureViewport);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, 130.311f);
        receiver.Put(0, vtable.Address());
        vtable.Put(0x608, reinterpret_cast<std::uintptr_t>(&Writer));
        Check(g_nativeCallbackAdmission.Open(), "native admission must open");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig config;
            config.gameplayEnabled = config.cinematicsEnabled = config.dialogueEnabled = true;
            config.gameplayMode = config::GameplayMode::RuntimeCombine;
            config.cinematicAspectPolicy = config::CinematicAspectPolicy::Auto;
            config.cinematicFovMode = config::CinematicFovMode::GameplayHorPlus;
            config.dialogueZoomPolicy = config::DialogueZoomPolicy::Reduced;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, config), "authority startup");
        }
        g_runtimeInitializationComplete = true;
        g_cameraWriterHookGate = g_cinematicHookGate = true;
        g_gameplayRecoveryObservationAvailable = true;
        g_dialogueNonNativeCapabilityAvailable = g_dialogueBoundaryHookAvailable = true;
        nativeEvents.reserve(256);
        const auto write = [&](float fov, float expected) {
            auto context = Context(receiver, output, fov);
            const auto before = context;
            Writer(context);
            UnchangedContext(before, context, true);
            Near(context.xmm0.f32[0], expected, "writer argument");
            return context;
        };

        constexpr float gameplay = 130.311f;
        constexpr float cinematic = 153.931f;
        constexpr float dialogue = 149.071f;
        // Wrong legacy values are intentional. The live adapter must use
        // Authority's settings, revision and ownership.
        g_runtimeGameplayEnabled = false;
        g_runtimeGameplayMode = config::GameplayMode::AspectRecalculation;
        // Exercise the generated SafetyHook trampoline at the exact five-byte
        // MOVSS writer shape. The body executes the native store once.
        {
            Memory executable;
            constexpr std::uint8_t instructions[] = {
                0x56, 0x53,                   // push rsi; push rbx
                0x48, 0x8B, 0xF1,             // mov rsi, rcx
                0x48, 0x8B, 0xDA,             // mov rbx, rdx
                0x0F, 0x28, 0xC2,             // movaps xmm0, xmm2
                0xF3, 0x0F, 0x11, 0x43, 0x30, // movss [rbx+30h], xmm0
                0x90, 0x90, 0x90, 0x90, 0x90, // post-store hook span
                0x5B, 0x5E, 0xC3              // pop rbx; pop rsi; ret
            };
            std::memcpy(executable.bytes, instructions, sizeof(instructions));
            executable.Protect(PAGE_EXECUTE_READ);
            Check(FlushInstructionCache(GetCurrentProcess(), executable.bytes, sizeof(instructions)),
                "flush native fixture instructions");
            auto* code = executable.bytes;
            auto primary = safetyhook::MidHook::create(code + 11, SafeMidHookEntry<&ReplayManualTransition>,
                safetyhook::MidHook::StartDisabled);
            Check(primary && primary->original_bytes().size() == 5, "native primary MOVSS hook span");
            auto post = safetyhook::MidHook::create(code + 16, SafeMidHookEntry<&ObserveCameraWriterPostStore>,
                safetyhook::MidHook::StartDisabled);
            Check(post && bool(post->enable()), "native post-store hook");
            g_runtime.postStoreObservationAvailable = diagnosticMode;
            Check(bool(primary->enable()), "native primary enable");
            using NativeWriter = void (*)(void*, void*, float);
            reinterpret_cast<NativeWriter>(code)(receiver.bytes, output.bytes, gameplay);
            Near(output.Get<float>(0x30), cinematic, "native MOVSS stores Authority's XMM0 lane");
            const auto evidence = ReadFacts().cameraState.evidence;
            Check(evidence.postStoreFov.valid == diagnosticMode, "diagnostic readback availability");
            if (diagnosticMode) Near(evidence.postStoreFov.value, cinematic, "physical post-store FOV");
            g_runtime.postStoreObservationAvailable = false;
        }
        Near(ReadFacts().cameraState.evidence.gameplayFov.value, gameplay, "gameplay reference publication");
        g_logger = std::make_shared<spdlog::logger>("camera-operation-fixture", std::make_shared<ObservingSink>());
        Memory outputB, outputC;
        DrainCameraOperationLog();
        const auto operationLogStart = observedLogs.size();
        for (auto* writerOutput : {&outputB, &output, &outputC, &output, &outputB, &outputC}) {
            auto writer = Context(receiver, *writerOutput, gameplay);
            Writer(writer);
            Near(writer.xmm0.f32[0], cinematic, "Camera State logging changed Gameplay correction");
            const auto identity = ReadFacts().cameraState.evidence.writerTransaction;
            Check(identity.Valid() && identity.output == writerOutput->Address() &&
                identity.receiver == receiver.Address(),
                "Suppressing repeated operations left Camera State writer identity stale");
        }
        DrainCameraOperationLog();
        const auto operationCount = [&] {
            return std::count_if(observedLogs.begin() + operationLogStart, observedLogs.end(),
                [](const auto& line) {
                    return line.find("CAMERA_STATE_COMMITTED") != std::string::npos;
                });
        };
        Check(operationCount() == (diagnosticMode ? 2 : 0),
            "Only newly seen stable outputs should emit operational entries in Diagnostics ON");
        {
            auto changed = *g_runtime.lastCameraOperation;
            changed.aspectWriteFailed = true;
            QueueCameraStateOperation(changed, diagnosticMode);
            DrainCameraOperationLog();
            Check(operationCount() == (diagnosticMode ? 3 : 1),
                "A real operational change with the same output was suppressed");
            changed.aspectWriteFailed = false;
            QueueCameraStateOperation(changed, diagnosticMode);
            DrainCameraOperationLog();
        }
        g_logger.reset();
        const auto enter = [&] {
            auto context = Context(receiver, output, 90);
            const auto before = context;
            SafeMidHookEntry<&TraceCinematicEnter>(context);
            UnchangedContext(before, context, true);
            Near(context.xmm0.f32[0], cinematic, "Cinematic GameplayHorPlus");
            const auto aspectBefore = context;
            nativeEvents.clear();
            SafeMidHookEntry<&ApplyCinematicAspectStore, &PassThroughCinematicAspectStore>(context);
            UnchangedContext(aspectBefore, context, false, false, true);
            Check(context.rip == aspectBefore.rip + kCinematicStoreInstructionLength, "aspect RIP advance");
            Check(std::count_if(nativeEvents.begin(), nativeEvents.end(), [](const NativeEvent& event) {
                return event.effect == NativeEffect::WriteAspect;
            }) == 1, "Cinematic aspect effect executed twice or skipped");
        };
        enter();
        write(90, cinematic);
        auto exit = Context(receiver, output, gameplay);
        const auto beforeExit = exit;
        SafeMidHookEntry<&TraceCinematicExit>(exit);
        UnchangedContext(beforeExit, exit);
        Check(ReadFacts().coordinator.value == plugin::OverlayCoordinatorState::CinematicExiting,
            "Cinematic EXIT must publish recovery");

        // The game's cinematic recovery can finish several seconds before
        // the provider armer, with another writer tick before the first setter.
        write(gameplay, cinematic);
        Check(ReadFacts().coordinator.value == plugin::OverlayCoordinatorState::Gameplay,
            "cinematic recovery must precede the delayed provider");
        write(gameplay, cinematic);
        provider.Put(0x54, 70.0f);
        provider.Put(0x58, gameplay);
        auto armer = Context(receiver, output);
        armer.rsi = provider.Address();
        armer.rdi = receiver.Address();
        armer.rsp = stack.Address();
        g_runtime.postExitBlendProducerReturn = 0x123456;
        g_runtime.postExitBlendActivationAvailable = true;
        stack.Put(diagnostics::kBlendArmerReturnSlotOffset, g_runtime.postExitBlendProducerReturn);
        const auto beforeArm = armer;
        SafeMidHookEntry<&TracePostExitBlendStartCapture>(armer);
        UnchangedContext(beforeArm, armer);
        auto beforeSetter = Context(receiver, output, gameplay);
        Writer(beforeSetter);
        const bool keptEntryFov = std::fabs(beforeSetter.xmm0.f32[0] - cinematic) < 0.005f;

        const auto setter = [&](float incoming) {
            auto context = Context(receiver, output, incoming);
            context.rsi = provider.Address() + 0x28;
            context.xmm1.f32[0] = incoming;
            const auto before = context;
            SafeMidHookEntry<&TraceDialogueBoundary>(context);
            UnchangedContext(before, context, false, true);
            return context.xmm1.f32[0];
        };
        Near(setter(130.264f), 130.264f, "pre-confirmation setter remains native");
        auto first = Context(receiver, output, 130.264f);
        Writer(first);
        Check(first.xmm0.f32[0] > 152.0f, "provider starts at corrected Cinematic continuity");
        write(70, dialogue);
        const float prepared = setter(70);
        Near(prepared, 122.087f, "provider setter must prepare Reduced");
        write(prepared, dialogue);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active,
            "committed Dialogue ownership publication");
        provider.Put(0x54, gameplay);
        for (const float sample : {75.0f, 110.0f, 129.8f, 130.277f, 130.292f, gameplay}) {
            auto returning = Context(receiver, output, setter(sample));
            Writer(returning);
        }
        auto resumed = Context(receiver, output, gameplay);
        Writer(resumed);
        const auto resumedFacts = ReadFacts();
        const bool resumedGameplay = std::fabs(resumed.xmm0.f32[0] - cinematic) < 0.005f &&
            resumedFacts.dialoguePhase.value == plugin::OverlayDialoguePhase::Inactive &&
            resumedFacts.cameraState.evidence.gameplayFov.freshness == camera::SnapshotFreshness::Current;
        if (!keptEntryFov) std::cerr << "Delayed provider entry dropped to " << beforeSetter.xmm0.f32[0] << '\n';
        if (!resumedGameplay) std::cerr << "Gameplay after provider return was " << resumed.xmm0.f32[0] << '\n';
        Check(keptEntryFov && resumedGameplay, "delayed provider must preserve entry and restore Gameplay");

        enter();
        write(cinematic, cinematic);

        Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::CinematicsEnabled(false), nullptr).accepted,
            "runtime Cinematic setting");
        auto passThrough = Context(receiver, output, 90);
        Writer(passThrough);
        Near(passThrough.xmm0.f32[0], 90, "Cinematic setting revokes correction immediately");
        plugin::RuntimeSettingsSnapshot settings;
        Check(ReadRuntimeSettings(settings, nullptr) && !settings.cinematicsEnabled,
            "Runtime settings must read back committed gate");
        ResetAllRuntimeResources();
        auto stopped = Context(receiver, output, 90);
        const auto beforeStop = stopped;
        Writer(stopped);
        UnchangedContext(beforeStop, stopped);
        Check(!ReadRuntimeSettings(settings, nullptr), "reset closes public lifecycle readback");
        std::cout << "Authority runtime cutover passed Diagnostics " << argv[1] << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Authority runtime cutover failed: " << error.what() << '\n';
        return 1;
    }
}
#else
int main(int argc, char** argv) {
    if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--non-graphics")) {
        const bool nonGraphics = argc == 2;
        const char* cases[] = {"overlay-wndproc-input", "u2-shadow", "writer-wide", "writer-native", "writer-combine", "writer-combine-readonly",
            "writer-combine-invalid-viewport", "writer-aspect", "writer-off", "writer-gate-off", "writer-stopping",
            "writer-unreadable", "aspect-wide", "aspect-off", "aspect-readonly", "aspect-unreadable",
            "lifecycle", "lifecycle-off", "lifecycle-gate-off", "lifecycle-chain", "dialogue-active", "dialogue-off",
            "dialogue-baseline-context", "dialogue-candidate-gameplay-return",
            "dialogue-cinematic", "dialogue-unreadable", "zoom", "zoom-unreadable", "zoom-in-throw", "zoom-out-throw", "settings-wake", "serialization", "writer-invalid-fov",
            "writer-combine-readback-failure", "historical-target", "serialization-dialogue", "serialization-enter", "serialization-exit",
            "serialization-aspect", "serialization-settings", "serialization-reader", "recovery",
            "settings-api", "dialogue-exiting", "dialogue-rearm-source-change", "dialogue-disabled-in-flight",
            "lifecycle-foreign-association", "recovery-foreign-source",
            "cinematic-initial-gameplay-baseline", "cinematic-initial-combine-empty-generations", "cinematic-initial-foreign-source",
            "cinematic-initial-stale-generation", "cinematic-initial-missing-baseline",
            "cinematic-initial-invalid-baseline", "restoration-logging",
            "cinematic-continuation-baseline", "cinematic-continuation-combine",
            "cinematic-continuation-chain", "cinematic-continuation-foreign-source",
            "cinematic-continuation-output-b-persists",
            "cinematic-continuation-output-roundtrip",
            "cinematic-continuation-invalid-output",
            "cinematic-continuation-stale-generation",
            "cinematic-continuation-no-association", "cinematic-continuation-invalid-baseline",
            "cinematic-continuation-native-mode", "cinematic-continuation-target-change",
            "cinematic-continuation-outside-low", "cinematic-continuation-outside-high",
            "cinematic-continuation-correction-off", "cinematic-continuation-exit-departure",
            "cinematic-continuation-no-validated-exit", "cinematic-continuation-policy-change",
            "cinematic-trace-log-sizing",
            "evidence-dialogue-identities", "evidence-dialogue-invalid-fov",
            "evidence-dialogue-invalid-target", "evidence-dialogue-source-change",
            "evidence-dialogue-reset", "evidence-dialogue-policy-snapshot",
            "evidence-dialogue-reenable", "evidence-dialogue-exclusion",
            "evidence-writer-identities", "evidence-writer-invalid-fields",
            "evidence-writer-ads", "evidence-runtime-resize",
            "evidence-cinematic-invalid-enter", "evidence-cinematic-rejected-exit",
            "evidence-cinematic-indexed-exit", "evidence-cinematic-cancel",
            "evidence-cinematic-aspect-targets", "evidence-settings-kinds",
            "evidence-settings-lock-order", "evidence-persistence-kinds",
            "evidence-reset-empty", "evidence-exception-boundary",
            "evidence-nested-deferral", "evidence-native-trampoline", "evidence-zoom-native-continuation",
            "evidence-safetyhook-lifetime-faults", "evidence-safetyhook-protection-recovery", "evidence-safetyhook-veh-admission", "evidence-safetyhook-rx-publication", "evidence-safetyhook-failed-create",
            "evidence-safetyhook-allocation-ownership", "evidence-safetyhook-delayed-execute",
            "evidence-safetyhook-disable-postwrite", "evidence-reset-self-join",
            "evidence-reset-native-hook", "evidence-install-transaction-order",
            "evidence-sha256-allocation-ownership", "evidence-native-callback-reset-drain",
            "evidence-partial-imgui-cleanup",
            "diagnostic-work", "diagnostic-aggregation",
            "startup-fatal-early", "startup-fatal-partial",
            "startup-fatal-cleanup-throws", "startup-fatal-retained-worker"};
        wchar_t executable[MAX_PATH]{};
        const auto length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
        if (!length || length >= MAX_PATH) return 1;
        unsigned executed{};
        for (auto scenario : cases) for (auto mode : {"off", "on"}) {
            if (nonGraphics && std::string_view(scenario) == "evidence-partial-imgui-cleanup")
                continue;
            const std::string arguments = std::string(scenario) + " " + mode;
            std::wstring command = std::wstring(L"\"") + executable + L"\" " +
                std::wstring(arguments.begin(), arguments.end());
            STARTUPINFOW startup{}; startup.cb = sizeof(startup);
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
            startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
            PROCESS_INFORMATION child{};
            if (!CreateProcessW(executable, command.data(), nullptr, nullptr, TRUE,
                    CREATE_NO_WINDOW, nullptr, nullptr, &startup, &child)) return 1;
            CloseHandle(child.hThread);
            const auto wait = WaitForSingleObject(child.hProcess, 10000);
            DWORD code = 1;
            if (wait == WAIT_OBJECT_0) {
                if (!GetExitCodeProcess(child.hProcess, &code)) {
                    std::cerr << scenario << ": FAIL: could not read child exit code\n";
                }
            }
            else {
                // Only this fixture-owned child may be terminated; a gate
                // regression must fail the harness rather than hang test.cmd.
                TerminateProcess(child.hProcess, 1);
                const auto cleanupWait = WaitForSingleObject(child.hProcess, 2000);
                if (cleanupWait != WAIT_OBJECT_0) {
                    std::cerr << scenario << ": FAIL: timed-out child cleanup unverified; PID="
                        << child.dwProcessId << " wait=" << cleanupWait << "\n";
                    CloseHandle(child.hProcess);
                    return 2;
                }
                std::cerr << scenario << ": FAIL: fixture timed out; child cleanup verified\n";
            }
            CloseHandle(child.hProcess);
            if (code != 0) return 1;
            ++executed;
        }
        std::cout << "runtime_native_adapter_harness: PASS (" << executed
            << " fresh processes; Diagnostic Mode OFF/ON; graphics_cases_omitted="
            << (nonGraphics ? 1 : 0) << ")\n"; return 0;
    }
    if (argc == 3 && std::string(argv[1]) == "diagnostics-performance") {
        try {
            diagnosticMode = std::string(argv[2]) == "on";
            DiagnosticPerformance();
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "diagnostics-performance: FAIL: " << error.what() << '\n';
            return 1;
        }
    }
    try {
        const std::string scenario = argv[1];
        diagnosticMode = argc > 2 && std::string(argv[2]) == "on";
        diagnostics::SetEnabled(diagnosticMode);
        if (scenario == "overlay-wndproc-input") ProductionOverlayWindowProcInput();
        else if (scenario == "consumer-resolver-image") CinematicConsumerImageCase();
        else if (scenario == "u2-shadow") U2ShadowCases();
        else if (scenario == "diagnostic-work") DiagnosticWork();
        else if (scenario == "diagnostic-aggregation") DiagnosticAggregation();
        else if (scenario == "cinematic-trace-log-sizing") CinematicContinuationTraceLogSizing();
        else if (scenario == "evidence-sha256-allocation-ownership") Sha256AllocationOwnership();
        else if (scenario == "evidence-partial-imgui-cleanup") PartialImGuiCleanup();
        else if (scenario == "evidence-native-callback-reset-drain") NativeCallbackResetDrain();
        else if (scenario.starts_with("evidence-")) NativeEvidence(scenario);
        else if (scenario.starts_with("startup-fatal-")) StartupFailure(scenario);
        else if (scenario == "restoration-logging") RestorationLogging();
        else if (scenario.starts_with("writer-")) Gameplay(scenario);
        else if (scenario.starts_with("aspect-")) Aspect(scenario);
        else if (scenario.starts_with("lifecycle")) Lifecycle(scenario);
        else if (scenario.starts_with("cinematic-initial-")) CinematicInitialGameplayBaseline(scenario);
        else if (scenario.starts_with("cinematic-continuation-")) CinematicGameplayBaselineContinuation(scenario);
        else if (scenario == "dialogue-exiting" || scenario == "dialogue-rearm-source-change" ||
            scenario == "dialogue-disabled-in-flight") DialogueLifecycle(scenario);
        else if (scenario == "dialogue-candidate-gameplay-return") DialogueCandidateGameplayReturn();
        else if (scenario == "dialogue-baseline-context") DialogueBaselineContextIntegration();
        else if (scenario.starts_with("dialogue-")) Dialogue(scenario);
        else if (scenario.starts_with("zoom")) Zoom(scenario);
        else if (scenario == "settings-wake") SettingsAndWake();
        else if (scenario == "settings-api") SettingsApi();
        else if (scenario.starts_with("serialization")) Serialization(scenario);
        else if (scenario == "historical-target") HistoricalTarget();
        else if (scenario == "recovery" || scenario == "recovery-foreign-source") Recovery(scenario);
        else throw std::runtime_error("Unknown case");
        Check(!logHeldGate, "Production Log emitted while gate held");
        std::cout << scenario << " diagnostic=" << (diagnosticMode ? "on" : "off") << ": PASS\n"; return 0;
    } catch (const std::exception& error) { std::cerr << argv[1] << ": FAIL: " << error.what() << '\n'; return 1; }
}

#endif
