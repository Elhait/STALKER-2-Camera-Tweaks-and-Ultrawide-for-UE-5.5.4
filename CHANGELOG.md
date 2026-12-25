# Changelog

[Changelog on Nexus Mods](https://www.nexusmods.com/stalker2heartofchornobyl/mods/2416?tab=logs)

## Version 4.1.1

### Dialogue and camera

- Restored Dialogue compatibility with the game update that changed its hook signature.
- Fixed incorrect application of Adaptive, Reduced and Disabled Dialogue modes, including loss of correction during active and subsequent dialogues.
- Fixed an unconfirmed Dialogue transition blocking eligible Gameplay correction and preserved independent Dialogue correction when Gameplay is disabled.
- Improved Dialogue entry and exit handling and coordination between Gameplay, Dialogue and Cinematics.

### Overlay and diagnostics

- Improved synchronization of settings and camera state in the Overlay, including displaying changed settings in the same frame.
- Reduced repeated Camera State log records when camera outputs alternate, while retaining source, state-change and repeat information.

### Reliability and validation

- Improved signature validation and safe rejection of invalid or ambiguous hook matches, including malformed signature patterns.
- Expanded camera-transition and logging regression coverage, corrected test expectations and improved independent camera-correction checks.
- Improved test registry coverage and reporting of truncated output.
- Passed 66/66 canonical entries, 238/238 native adapter scenarios and 29/29 additional cutover CTest scenarios. HWND and WARP checks passed; hardlink ownership was skipped in the canonical run and passed separately outside the restricted environment.

### Known issue

- The Dialogue status indicator has sometimes remained at “Waiting” after the module was disabled and enabled again. Its cause is unconfirmed; camera correction continued to work in the reported observation.

## Version 4.1

### Overlay and input

- Added a **Diagnostics** toggle below **Hotkeys**. It saves your choice for the next launch and shows the status of the current session.
- Fixed an issue where camera control required an extra click after loading a save.
- Improved how the Overlay hands mouse and keyboard input back to the game when the menu closes, focus changes, or the game window is replaced.
- Added mode-specific status text for `RuntimeCombine` and restored the **Cinematic FOV** binding in the Overlay's hotkey list (`F11` by default). Updated all 18 language catalogs.

### Diagnostics and logging

- Camera corrections and regular logs work with extended Diagnostics off. Failures in optional diagnostics or file logging no longer prevent the required camera components from starting.
- Runtime, Overlay and startup logs keep fixed filenames and share one session across overlapping processes and quick restarts.
- Moved log writes off the camera and Overlay input paths. Repeated events are grouped, and dropped records are reported.
- Preserved long cinematic continuation traces by writing them in smaller, ordered sections.

### Documentation

- Updated installation, Diagnostics and support information.

## Version 4.0.1

- Fixed Gameplay Hor+ correction failing to resume on the same camera after changing the in-game FOV.
- Improved Gameplay FOV recovery after dialogues when the native FOV target has changed.
- Improved cinematic FOV continuity and reduced unwanted FOV shifts after dialogue interruptions.
- Improved handling of temporary projection state changes during cinematic transitions.
- Improved camera hook installation safety by validating actual patch boundaries and rejecting guarded memory pages.
- Improved fallback logging reliability.
- Added more detailed cinematic transition diagnostics.
- Expanded regression test coverage for camera transitions, FOV recovery, hook safety, and logging failures.
- Passed all 64 canonical non-graphics regression tests.

## Version 4.0.0

- Introduced Lifecycle Authority for unified camera correction management.
- Reworked camera ownership, FOV tracking, and state transitions.
- Improved handling of rapid cinematic transitions and repeated callbacks.
- Improved handling of camera source changes and receiver replacements.
- Improved gameplay camera recovery after cinematics and dialogue.
- Prevented reuse of outdated camera FOV references.
- Improved FOV, aspect ratio, and native camera state synchronization.
- Fixed incorrect FOV during gameplay, cinematic, and dialogue transitions.
- Prevented duplicate Hor+ and Reduced FOV corrections.
- Improved FOV preservation during cinematic blends.
- Improved post-cinematic FOV recovery.
- Improved dialogue handling during and after cinematics.
- Improved FOV consistency during overlapping camera callbacks.
- Preserved native cinematic FOV behavior.
- Improved ultrawide correction when switching camera receivers.
- Expanded the Camera State panel with detailed FOV information.
- Added native, reference, input, planned, and effective FOV indicators.
- Improved camera state descriptions and diagnostic indicators.
- Updated all 18 supported localizations.
- Updated multilingual font resources.
- Improved initialization when multiple game processes access log files.
- Added process-specific fallback logging.
- Added log size limits and repetitive event aggregation.
- Improved native hook validation and callback safety.
- Improved shutdown and camera state recovery.
- Improved configuration-change safety.
- Improved zoom transition detection and diagnostics.
- Preserved existing camera correction modes.
- Statically validated core hook signatures against STALKER 2 versions 2.0.2–2.1.
- Improved signature-based compatibility across game versions.
- Added safer rejection of invalid or ambiguous hook signatures.
- Introduced automated camera lifecycle testing.
- Added callback-sequence generation and mutation testing.
- Validated 3,008 callback sequences and 68,432 simulated FOV frames.
- Expanded camera transition and runtime regression coverage.
- Improved release packaging and automated verification.

## Version 3.2.2

- Updated Auto (Game Language) detection to use validated code signatures instead of fixed addresses.
- Confirmed working on the latest game patch (2.1).

## Version 3.2.1

- Hardened SafetyHook memory protection, exception handling, and rollback safety.
- Fixed potential trampoline lifetime and stale retry issues during hook installation and recovery.
- Improved Overlay startup reliability with event-driven window discovery and more robust refresh handling.
- Fixed potential lost Overlay refresh requests during game window initialization.
- Improved hotkey handling when switching between the game and other applications.
- Strengthened configuration file validation, persistence, and native logging.
- Improved runtime lifecycle management and error handling.
- Added additional regression tests and internal diagnostics.
- Updated version metadata and optimized production build configuration.

## Version 3.2.0

- Rebuilt Overlay architecture: Introduced a dedicated display window with DirectComposition for improved rendering stability, input handling, and compatibility with third-party graphics tools.
- Enhanced Camera State: Added an expandable third panel with detailed real-time camera information, independent scrolling, and localized controls across all 18 supported languages.
- Improved startup notifications: Added readiness checks to ensure the welcome notification is displayed only after the runtime and Overlay are ready.
- Improved Overlay lifecycle: More reliable handling of window activation, minimization, restoration, resolution changes, DPI scaling, and display positioning.
- Strengthened input safety: Improved mouse and keyboard handling, callback synchronization, and reliable restoration of game controls when closing the Overlay.
- Improved configuration management: Added safer INI migration, automatic preservation of existing settings, backup handling, and atomic configuration updates.
- Improved mod manager compatibility: The INI is now generated and managed by the mod, preventing installation tools such as Vortex from overwriting user settings.
- Strengthened shutdown safety: Eliminated identified CRT file-stream and global-object destruction risks, improving reliability during normal game termination.
- Improved native hook lifecycle: Strengthened callback ownership, resource lifetime management, and protection against unsafe DLL unloading.
- Improved error recovery: Added safeguards for partial initialization, Overlay failures, and resource cleanup without unnecessarily affecting camera corrections.
- Enhanced diagnostics: Expanded startup and Overlay lifecycle logging while preserving configurable passive diagnostics.
- Expanded automated testing: Improved process isolation, timeout handling, cleanup verification, and regression coverage for Overlay, configuration, native hooks, and shutdown behavior.
- Preserved existing camera behavior: Gameplay, Cinematics, and Dialogue correction modes remain unchanged, with compatible user settings retained automatically.

## Version 3.1.0

- Improved internal runtime architecture for better maintainability and reliability.
- Strengthened native hook safety and exception handling.
- Improved protection around dialogue zoom callbacks.
- Refined startup error handling and cleanup behavior.
- Unified passive camera diagnostics with minimal overhead when disabled.
- Improved internal camera correction and recovery infrastructure.
- Modernized the build system with CMake and Ninja.
- Optimized the automated test infrastructure, reducing full test execution time by approximately 74%.
- Preserved existing gameplay, cinematic, dialogue, overlay, and configuration behavior.
- No new settings or configuration migration required.

## Version 3.0.0

- RuntimeCombine (new recommended default): Synchronizes Gameplay camera aspect with the current viewport, verifies the result, then applies Hor+ correction. Supports arbitrary valid aspect ratios and runtime resolution changes.
- Independent modules: Gameplay, Cinematics, Dialogue and Overlay can be enabled or disabled separately without disabling the other features.
- Improved cinematics: More reliable cinematic FOV correction, aspect-policy switching, transitions and post-cinematic recovery.
- Optional Overlay: Completely disable the Overlay subsystem through the INI ([Overlay] Enabled=false, restart required), while keeping camera corrections and hotkeys available. This option was introduced to help avoid potential compatibility issues with third-party overlays, Frame Generation, VRR/G-Sync, and other graphics technologies.
- Enhanced Overlay & Camera State: Improved settings menu and redesigned right-side runtime information panel, now finally working as originally intended. The panel dynamically updates in response to gameplay events and camera changes, including aiming (ADS), binoculars, dialogues, cinematics, resolution and aspect-ratio changes, and other FOV-related transitions. Camera Integration and Camera State provide live feedback on camera behavior, correction status, and relevant FOV/aspect values. Panel labels remain in English for consistency, while hovering over individual values reveals detailed, fully localized explanations available in 18 languages.
- Reliability improvements: Additional validation and safeguards for camera transitions, source identification and FOV recovery.

## Version 2.1.0

- Completely rebuilt the in-game Overlay around an independent D3D11 + DirectComposition renderer.
- Restored compatibility with Frame Generation in tested configurations; the Overlay no longer hooks the game's Present/ResizeBuffers pipeline or owns game backbuffers.
- Reworked Overlay lifecycle, startup notifications, mouse/keyboard/focus handling, and high-refresh-rate frame pacing.
- Added demand-driven rendering, damage-region updates, improved DPI scaling, and automatic game-language startup handling.
- Fixed post-cinematic Gameplay HorPlus transitions that could briefly fall back toward native FOV before HorPlus resumed.
- Camera modes, settings, and INI configuration remain unchanged.

## Version 2.0.1

- Fixed an intermittent issue where the in-game Overlay could fail to initialize with certain DXGI hook stacks and third-party graphics wrappers such as ReShade/OptiScaler.
- Fixed an Overlay renderer recovery issue after swapchain resize that could leave input active while the Overlay itself was not rendered.
- Fixed a post-cinematic Gameplay Hor+ transition issue that could briefly apply an incorrect FOV after leaving a cinematic.
- Fixed a related recovery case where Gameplay Hor+ could remain inactive after a cinematic until aiming down sights or another FOV change occurred.
- Improved DXGI factory and swapchain discovery for better compatibility with third-party graphics wrappers.
- Improved Overlay startup, renderer, resource-lifetime and failure handling.
- Improved post-cinematic FOV recovery while preserving ADS and other dynamic gameplay FOV transitions.
- Added lightweight STALKER2CameraTweaksStartup.log diagnostics to make Overlay startup issues easier to investigate.
- No configuration changes are required when updating from v2.0.0.

## Version 2.0.0

- Added a full in-game settings overlay for Gameplay, Cinematics, Dialogue, Overlay and Hotkeys
- Added read-only Camera State with runtime camera information
- Added runtime status descriptions, selector help with examples and notifications
- Added configurable overlay text size, language and draggable window placement
- Added hotkey rebinding through the in-game overlay
- Added Delete as the default overlay toggle and Esc handling for dismissing the overlay
- Added 18 embedded interface languages with Auto detection of the game's Interface Language
- Added embedded locale-specific font profiles with no dependency on system-installed fonts
- Added persistent overlay settings for toggle key, language, font size and window position
- Added generated INI documentation synchronized with the canonical in-game settings documentation
- Added one-time import of legacy overlay toggle and placement settings
- Added additional Camera State evidence for active zoom and retained Gameplay FOV
- Improved Gameplay enable/disable transitions and camera-state handling
- Unified hotkey binding identities, defaults and INI configuration
- Unified runtime settings application, reading and persistence through a typed settings interface
- Standardized forced 21:9 framing to the 3440x1440 aspect ratio
- Expanded guarded runtime diagnostics and failure-state handling

## Version 1.0.0

- Added Gameplay HorPlus as a new gameplay correction mode, providing real-time aspect-aware FOV correction while preserving native FOV changes such as ADS and binocular zoom.
- Added arbitrary/custom runtime aspect-ratio support for Gameplay HorPlus.
- Added GameplayHorPlus and NativeHorPlus cinematic FOV modes, allowing cinematics to follow the current Gameplay FOV baseline or use the native/authored cinematic FOV independently.
- Improved Gameplay and Cinematic HorPlus integration, including seamless transitions when the effective Gameplay and Cinematic aspect ratios match.
- AspectRecalculation remains available as an alternative Gameplay correction mode, while HorPlus is now the default.
- Improved camera recovery and transitions between Gameplay, Cinematics, Dialogue, ADS and other camera states.
- Improved Dialogue zoom behavior and lifecycle handling, including more reliable recovery after Cinematics and other camera transitions.
- Changed the default Dialogue zoom mode to Adaptive.
- Added runtime switching for Gameplay mode and Cinematic FOV mode alongside the existing Cinematic aspect and Dialogue controls.
- Added configurable F9–F12 runtime hotkeys for Gameplay mode, Cinematic aspect, Cinematic FOV mode and Dialogue zoom.
- Runtime hotkey selections are now saved to the INI.
- Improved signature resolution, validation and fail-safe behavior for unsupported or unexpected game code.
- Added substantially expanded automated regression coverage for Gameplay, Cinematics, Dialogue, arbitrary aspect ratios, mode switching and camera recovery.
- Known limitation: AspectRecalculation may restore a custom windowed resolution to the display's native aspect/size when the custom aspect is not represented by a native game aspect mode. This does not affect HorPlus arbitrary/custom aspect-ratio support.

## Version 0.6.0

- Replaced the staged gameplay aspect transition with a single atomic apply.
- Added a single RecoveryStart gameplay handoff after cinematic EXIT.
- Removed the mod-induced secondary post-cinematic FOV flick.
- Preserved the game's native FOV recovery and user-selected gameplay FOV.
- Improved INI descriptions for true/false options and supported hotkey keys.
- Validated on Steam build 2.0.5.

## Version 0.5.2

- Added support for Steam game version 2.0.5 and updated gameplay, cinematic and dialogue camera/FOV signature resolution.

## Version 0.5.1

- Hotfix: corrected Auto cinematic aspect cache after gameplay aspect restore.

## Version 0.5.0

- Added FOV-aware dialogue zoom: Native, Adaptive, Reduced and Disabled.
- Smooth EXIT recovery for dialogue lifecycle.
- Configurable F9/F10 next-lifecycle hotkeys.
- Renamed production identity to STALKER2CameraTweaks.

## Version 0.4.0

- Released v0.4.0 with unified gameplay and cinematic ultrawide correction.
- Added dynamic Auto aspect switching between 16:9, 21:9 and 32:9 without restarting the game.
- Added cinematic aspect and Hor+ FOV correction with Auto, Native, 16:9, 21:9 and 32:9 framing modes.
- Improved signature-based resolution, runtime validation and SHA-256 identity logging.

## Version 0.3.0

- Unified gameplay and cinematic ultrawide fix in STALKER2UltrawideFix.asi.
- Added gameplay correction for 21:9 and 32:9, including death/load camera rebuilds.
- Added cinematic runtime aspect correction and Hor+ FOV correction.
- Added custom cinematic framing: Auto, Native, 16:9, 21:9 and 32:9.
- Added automatic INI creation, guarded signature resolution and SHA-256 logging.

## Version 0.1.2

- Packaging correction: added README.md and LICENSE.md to the release archive.
- No gameplay fix changes from v0.1.1.

## Version 0.1.1

- Replaced fixed executable address with validated camera-writer signature resolver.
- Added safe refusal when the signature is missing, ambiguous, or no longer matches.
- Updated compatibility for the current tested Steam 2.0.3

## Version 0.1.0

- Initial release.
- Fixes the incorrect 32:9 gameplay camera state.
- Preserves the in-game FOV setting.
- Tested on Steam 2.0.2 / UE 5.5.4.
- Cutscene fixes are still in development.
