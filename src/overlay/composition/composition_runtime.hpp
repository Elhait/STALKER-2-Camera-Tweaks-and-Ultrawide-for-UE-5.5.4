#pragma once

#include <Windows.h>

extern "C" bool StartOverlayDiscovery(HMODULE module);
extern "C" void NotifyOverlayCameraCoreReady();
extern "C" void NotifyOverlayCameraCoreFailed() noexcept;
extern "C" void NotifyOverlayCameraStatePublished() noexcept;
extern "C" void RequestOverlayRedraw();
