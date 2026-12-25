# STALKER 2 Camera Tweaks and Ultrawide for UE 5.5.4

This repository contains `STALKER2CameraTweaks.asi`, a unified camera/FOV and ultrawide mod for **S.T.A.L.K.E.R. 2: Heart of Chornobyl**. Downloads and installation instructions are available on [Nexus Mods](https://www.nexusmods.com/stalker2heartofchornobyl/mods/2416).

Camera Tweaks are not limited to ultrawide: camera/FOV options and custom cinematic framing are also available on a standard 16:9 display.

The mod is especially useful if you play with a Gameplay FOV other than the game's default 90°. Gameplay supports arbitrary valid aspect ratios, including unusual formats such as 3:1 or 48:9. Cinematics offer 16:9, 21:9 and 32:9 framing presets.

[Changelog](CHANGELOG.md) · [Release Notes](RELEASE_NOTES.md) · [Development Story (Ukrainian)](docs/DEVELOPMENT_STORY.md)

## Features

- **Independent modules.** Gameplay, Cinematics, Dialogue and Overlay each have their own enable/disable setting. Turning one off does not disable the others. Camera modules still coordinate camera ownership during transitions when enabled.
- Gameplay correction follows the FOV you set in the game. The mod uses that setting as its baseline.
- `Gameplay.Mode` selects `HorPlus`, native `AspectRecalculation`, or `RuntimeCombine` (`RuntimeCombine` is the recommended default). `HorPlus` applies the existing Hor+ policy to the native Gameplay writer aspect. `RuntimeCombine` instead synchronizes a mismatched Gameplay camera aspect to the validated current viewport aspect, confirms the read-back, and only then applies Hor+; if synchronization cannot be confirmed, it fails closed without applying Hor+ in the unconfirmed domain.
- Supports cinematic aspect policies `Auto`, `16:9`, `21:9` and `32:9`, independently of the display aspect. Set `Cinematics.Enabled=false` to leave cinematic camera output native.
- Cinematic FOV offers `GameplayHorPlus`, which follows the current Gameplay FOV while preserving cinematic variation and falls back to `NativeHorPlus` when its required context is unavailable, and `NativeHorPlus`, which corrects each cinematic's authored ENTER FOV independently of the Gameplay setting. The FOV mode can be selected in the Overlay or cycled with the configured Cinematic FOV hotkey for the next cinematic.
- Dialogue zoom offers `Adaptive`, `Reduced` and `Disabled`. `Disabled` preserves Gameplay FOV during dialogue. Setting `[Dialogue] Enabled=false` leaves zoom to the game, which normally targets 70° FOV.
- Includes an in-game overlay for settings, runtime status, hotkeys and a read-only Camera State view in a separate, independently scrollable panel. The Overlay has its own click-through display window; the game window retains host input and discovery responsibilities.
- The Overlay waits for a suitable game window before initializing its presenter; on some launches it may become available after the game has progressed through startup.
- Ships 18 embedded overlay languages with locale-specific font profiles; `Auto (Game Language)` follows the game's interface language.
- Uses the configured Overlay Toggle (`Delete` by default). `Esc` dismisses the open overlay. The **Hotkeys** section includes **Cinematic FOV** (`F11` by default), which cycles the FOV policy for the next cinematic when mode hotkeys are enabled. Optional mode hotkeys are disabled by default.
- `[Overlay] Enabled=false` disables the Overlay subsystem after a game restart without disabling Gameplay, Cinematics or Dialogue correction.
- Includes a **Diagnostics** toggle in the Overlay for extended troubleshooting logs. The standard ASI provides both regular logging and extended diagnostics.
- Creates and documents `STALKER2CameraTweaks.ini` automatically; overlay settings are saved there as well.
- Keeps the configuration and diagnostic logs local beside the ASI; no network service is needed for normal use.
- Resolves gameplay and cinematic hooks through guarded signatures and fails safely when validation is ambiguous or unsuccessful.

## In-game settings overlay

The overlay brings the mod's settings and runtime status into the game. It includes localized selector help and examples, semantic readiness messages, hotkey rebinding and the read-only Camera State view. Open **Camera Details** to show the independently scrollable third panel; close it to return to the compact two-column layout.

### Diagnostics

Open the Overlay and scroll below **Hotkeys** to **Diagnostics**. Use **Enabled** to save your choice, then restart the game to apply it. The section shows the current session's status, including a pending change or unavailable diagnostics. Hover over the checkbox for help.

Diagnostics defaults to off. Regular logs and camera corrections remain available with Diagnostics off. Turn it on when you need detailed logs for troubleshooting or support. If you prefer editing the INI, set `Enabled=true` under `[Diagnostics]` while the game is closed.

**Overlay overview:** the main runtime settings are shown alongside Camera Integration and Camera State information.

<p align="center"><img src="screens/Overlay.jpg" alt="In-game overlay overview showing the main runtime settings alongside Camera Integration and Camera State information" width="850"></p>

**Selector documentation:** the HorPlus help and examples show how the game-selected Gameplay FOV adapts to different aspect ratios.

<p align="center"><img src="screens/Overlay tooltip.jpg" alt="HorPlus selector documentation with Gameplay FOV examples adapted to 16:9, 21:9, and 32:9 aspect ratios" width="850"></p>

**Camera State:** read-only runtime camera values include contextual help explaining their meaning and current availability.

<p align="center"><img src="screens/Overlay tooltip 2.jpg" alt="Read-only Camera State panel showing runtime camera values with contextual help" width="850"></p>

**Localization:** the overlay can switch between its embedded language catalogs in-game.

<p align="center"><img src="screens/Locales.gif" alt="Switching between embedded in-game overlay language catalogs" width="850"></p>

**Camera State panel:** expand Camera Details to view the read-only diagnostic panel beside the main settings and current-state columns.

<p align="center"><img src="screens/Overlay%20camera%20state.jpg" alt="In-game overlay with the Camera State diagnostic panel expanded" width="850"></p>

## Download and installation

Prebuilt releases and installation instructions are available on [Nexus Mods](https://www.nexusmods.com/stalker2heartofchornobyl/mods/2416).

For a manual installation:

1. Close the game.
2. Install [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) as `dsound.dll` in `Stalker2\Binaries\Win64`.
3. If you are switching from an older mod, remove `STALKER2UltrawideFix.asi` and `STALKER2GameplayAspectFix.asi` from that folder.
4. Copy `STALKER2CameraTweaks.asi` to the same folder and start the game. The mod creates `STALKER2CameraTweaks.ini` beside the ASI on first launch and migrates settings from recognized older layouts.

To update an existing installation, close the game, replace `STALKER2CameraTweaks.asi` and keep your `STALKER2CameraTweaks.ini`.

The player who reported ASI Loader error 4556 with v4.0.0 confirmed that v4.0.1 worked on their PC. [Testing notes](TESTING_AND_RESEARCH.md#v401-hook-and-log-checks)

The mod writes its runtime, Overlay and startup logs beside the game executable as `STALKER2CameraTweaks.log`, `STALKER2CameraTweaksOverlay.log` and `STALKER2CameraTweaksStartup.log`. Each record identifies its process. The three files share one session. A new process appends to the existing files if another participant is active or the most recent log write was within 15 seconds. Otherwise, the launch starts a fresh session with the same filenames.

## Configuration

Configure the mod in-game through the overlay. Press `Delete` by default to open or close it; `Esc` dismisses the open overlay. Changes are saved to the user-owned `STALKER2CameraTweaks.ini`. The INI is generated at runtime and is not part of the release archive or Vortex copy instructions. Known older layouts are rebuilt while compatible settings are retained; structurally unreadable files are backed up before recovery.

The default configuration is:

```ini
[Gameplay]
Enabled=true
Mode=RuntimeCombine

[Cinematics]
Enabled=true
Mode=Auto
FovMode=GameplayHorPlus

[Dialogue]
Enabled=true
Mode=Adaptive

[Diagnostics]
Enabled=false

[Overlay]
Enabled=true
Language=Auto
ToggleKey=VK_2E
FontSize=13

[Hotkeys]
Enabled=false
GameplayCycle=F9
CinematicCycle=F10
# When hotkeys are enabled, cycles the FOV mode for the next cinematic.
CinematicFovCycle=F11
DialogueCycle=F12
```

The generated INI documents each setting's available values and examples. Edit the INI while the game is closed. You can also change the **Cinematic FOV** binding under **Hotkeys** or select the FOV policy directly under **Cinematics**. See [Diagnostics](#diagnostics) for the restart behavior.

## Screenshots

32:9 gameplay comparison, default FOV 90:

| Without Fix | Fix Enabled |
| --- | --- |
| ![32:9 without fix](screens/32-9%20default%20fov%2090%20without%20fix%20-%20nexus.jpg) | ![32:9 fix enabled](screens/32-9%20default%20fov%2090%20fix%20on%20-%20nexus.jpg) |

16:9 baseline, default FOV 90:

![16:9 baseline](screens/16-9%20default%20fov%2090%20without%20fix.png)

## Cinematic framing comparisons

The same cinematic framing policy can be selected independently of the physical display aspect ratio. These examples show `Auto` at 16:9, and forced 16:9, 21:9 and 32:9 framing on a 32:9 display, plus forced 32:9 framing on a 16:9 display.

| Configuration | Example |
| --- | --- |
| `Auto` at 2560x1440 | ![Auto cinematic framing at 2560x1440](screens/Cutscene%20Auto-Default%20in%202560x1440.jpg) |
| Forced `16:9` at 5120x1440 | ![Forced 16:9 cinematic framing](screens/Cutscene%2016-9%20in%205120x1440.jpg) |
| Forced `21:9` at 5120x1440 | ![Forced 21:9 cinematic framing](screens/Cutscene%2021-9%20in%205120x1440%2Cjpg.jpg) |
| Forced `32:9` at 5120x1440 | ![Forced 32:9 cinematic framing](screens/Cutscene%2032-9%20in%205120x1440jpg.jpg) |
| Forced `32:9` at 2560x1440 | ![Forced 32:9 cinematic letterbox](screens/Cutscene%2032-9%20in%202560x1440.jpg) |

These clips demonstrate cinematic framing, including custom framing on a 16:9 display.

<p align="center"><img src="screens/Cutscene%20gameplay%20FOV.gif" alt="Cinematic framing and field of view demonstration" width="850"></p>

<p align="center"><img src="screens/Cutscene%2016-9%20custom%20framing.gif" alt="Custom cinematic framing on a 16:9 display" width="850"></p>

## Dialogue zoom comparisons

The examples below compare the three Dialogue modes on a `5120x1440` display.

| Configuration | Example |
| --- | --- |
| `Adaptive` compared with the game's default zoom at gameplay FOV 90 | ![Dialogue Adaptive compared with the game's default zoom](screens/Dialog%20Default%20zoom%20or%20Adaptive%20for%2090%20game%20fov%20in%205120x1440.jpg) |
| `Reduced` at gameplay FOV 90 | ![Dialogue Reduced zoom](screens/Dialog%20Reduced%20zoom%20in%205120x1440.jpg) |
| `Disabled` | ![Dialogue Disabled zoom](screens/Dialog%20Disabled%20zoom%20in%205120x1440.jpg) |

`Adaptive` preserves the game's original optical zoom strength relative to your Gameplay FOV. `Reduced` applies a weaker zoom than `Adaptive`. `Disabled` keeps your Gameplay FOV.

## Known viewmodel limitation

The game's weapon/viewmodel FOV may remain incorrectly framed after certain cinematics, loads or gameplay-camera rebuilds. Aiming down sights or opening a menu can refresh the game's viewmodel state. This mod does not change that separate viewmodel path. [Weapon Viewmodel FOV](https://www.nexusmods.com/stalker2heartofchornobyl/mods/2422) can be used alongside this mod for a more consistent viewmodel correction and custom weapon FOV settings.

## Animated demonstrations

These recordings show additional runtime behavior of the unified ASI:

| Area | Demonstration |
| --- | --- |
| Gameplay aspect correction | ![Gameplay aspect correction](screens/Gameplay.gif) |
| Cinematic framing and FOV overview | ![Cinematic framing and FOV](screens/Cutscene.gif) |
| Dialogue zoom policies | ![Dialogue zoom policies](screens/Dialog.gif) |

## Tested scope and limitations

- The Dialogue status indicator has sometimes remained at “Waiting” after the module was disabled and enabled again. Its cause is unconfirmed; camera correction continued to work in the reported observation. [Validation details](TESTING_AND_RESEARCH.md#v411-validation)
- Earlier in-game validation on Steam build `2.0.6` with Unreal Engine `5.5.4` covered Gameplay correction, cinematic transitions and recovery, Dialogue behavior, aspect changes and Overlay operation. See the [supported-build evidence matrix](docs/SUPPORTED_BUILD_MANIFEST.md).
- In-game checks for v4.0.1 confirmed that Gameplay Hor+ resumed on the same camera after changing FOV between dialogues. The tested transitions between cinematics, dialogue and gameplay were visually smooth. The receiver-replacement fix and the exact cinematic FOV drop after a dialogue insert were verified in automated tests. Earlier reports of brief transition hitches still lack a confirmed cause. [Camera Lifecycle checks](TESTING_AND_RESEARCH.md#v401-camera-lifecycle-regression-checks)
- Mouse camera control resumed without an extra click after loading a save. [Input test details](research/reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md#ігрове-приймання-користувачем)
- The v4.0.1 non-graphics suite passed 64/64 invocations. One hardlink subcase was skipped, and WARP graphics checks were outside this run. [Testing and Research](TESTING_AND_RESEARCH.md)
- The Overlay includes 18 embedded languages. Arabic shaping, bidirectional text, RTL layout and runtime rendering of every glyph are not guaranteed.
- The v4 required camera/provider resolver set statically matched on retained Steam 2.0.2–2.0.6 images and the installed image reported as 2.1. This is not proof that v4 launches or behaves correctly in-game on those builds. The optional Zoom observer signatures are absent on 2.0.2–2.0.4, which removes zoom observations from Camera State there but does not disable camera correction. See the [v4 resolver audit](research/evidence/v4-resolver-cross-build-2026-11-19/README.md).
- The game supplies the native post-cinematic recovery. Camera Tweaks can preserve corrected FOV through a validated transition and resume Gameplay correction after recovery.
- In windowed mode, a custom resolution whose aspect is not represented by a native game aspect mode may be resized by the game's native `AspectRecalculation` return to `Auto`. This does not mean arbitrary-aspect HorPlus is unsupported.
- Changing the game resolution during a session is validated for `Cinematics.Mode=Auto`; restart the game after changing the configuration file itself.

## Build requirements

- Visual Studio 2022 17.14 or newer with the Desktop development with C++ workload and the x64 MSVC tools component.
- CMake 3.31 or newer and Ninja 1.12 or newer. `build.cmd` discovers the supported Visual Studio installation and uses its bundled CMake/Ninja tools.
- The production source uses C++23-era language/library facilities. With the supported MSVC 17.14 toolset, `build.cmd` selects `/std:c++latest` because that compiler exposes the required C++23 feature set through that switch.
- `build.cmd` creates the production `STALKER2CameraTweaks.asi` with the Overlay, embedded catalogs and font profiles, Auto language detection, and extended diagnostics controlled by the startup setting. Its `OVERLAY_PRODUCTION` definition selects the shipped overlay integration.
- `tools/build/build-diagnostic.cmd` is a compatibility wrapper that uses the `STALKER2CameraTweaksDiagnostic.asi` filename. For normal support logs, use the standard ASI and its [Diagnostics](#diagnostics) setting.
- `tools/build/build-overlay-settings.cmd` is a compatibility alias to `build.cmd`.
- [SafetyHook](https://github.com/cursey/safetyhook), including its bundled Zydis source.
- [spdlog](https://github.com/gabime/spdlog).

Place dependencies under `external/safetyhook`, `external/spdlog`, and `external/imgui`, then run `build.cmd` from this directory. The script discovers the supported Visual Studio installation with `vswhere`; it does not depend on the author's local drive path. It also selects a UTF-8 console code page before CMake detects MSVC's localized `/showIncludes` prefix, so Ninja can track header dependencies correctly. Production compilation does not define research/test switches. Build objects, generated files and resources are isolated by profile/options under `build-artifacts/cm/candidate`; `CAMERA_TWEAKS_OBJECT_DIR`, when set, names the parent directory under which the isolated CMake tree is created. CMake keeps its ASI in that build tree, and `build.cmd` publishes an identical copy to the repository root by default; `CAMERA_TWEAKS_OUTPUT_NAME` selects another destination. The prior published output is retained if configuration, compilation or publication fails. `build.cmd` prints the final status and waits for a keypress before closing, on success and failure alike; its exit code is preserved.

## Development and research tools

The following tools were used during development, reverse engineering and validation of this project:

### Production development

- Visual Studio 2022 and MSVC with C++23 support.
- C++23, Windows SDK and PowerShell build/automation scripts.
- SafetyHook for guarded native hooks.
- Zydis for instruction decoding and structural signature validation.
- spdlog for runtime diagnostics and support logs.
- Ultimate ASI Loader for loading the ASI in the game.
- Git for source, research and evidence history.

### Static and runtime research

- Ghidra for executable analysis, callgraph reconstruction and static ownership research.
- UE4SS for reflected runtime inspection, object discovery, function hooks, `.usmap` generation and bounded Lua probes.
- CUE4Parse with .NET 10 for direct UE5 IoStore/Zen package inspection, cooked Blueprint export recovery and Kismet analysis.
- A custom `CUE4ParseWVF` research dumper for the targeted `WVF` and `WVF_Actor` packages.
- Custom UE4SS Lua probes for AnimScriptInstance, WVF lifecycle and `MPC_FOV.TanFOV` causal validation.
- `repak`, `retoc` and `UAssetToolRivals` for exploratory IoStore extraction attempts.
- Oodle runtime/tooling support as part of the UE5 IoStore and asset-tool investigation.

### Evaluated but not used as the final path

- UAssetGUI was considered for traditional `.uasset/.uexp` inspection, but the direct CUE4Parse path made it unnecessary.
- FModel was considered for package discovery, but it was not used as the authoritative WVF analysis path.

The research tools and probes are kept under `research/` and are not part of the production release package. Download available releases from the Nexus Mods page linked above.

## License and credits

Original v1.0+ Project material is governed by the custom source-available
[LICENSE.md](LICENSE.md), which is not an OSI-approved open-source license.
It permits research, collaboration and development, but explicit written
permission is required before publishing modified or independently rebuilt
public binaries, repackaged or rebranded releases, public derivatives,
continuations or ports, or commercial distributions. Exact, unmodified release
mirrors are allowed only when notices are retained, Elhait and the original
Project are credited and linked, and the mirror is not presented as an official
release channel. The license also has a separate attribution requirement when
Project material materially informs a publicly released work, including through
AI-assisted research. General ideas and independently developed work are not
claimed; see the license for the complete terms.

GSC Game World has a separate permission for official S.T.A.L.K.E.R. 2
development, limited to material Elhait owns or can license; it does not grant
rights to third-party or game material. See
[GSC_DEVELOPER_PERMISSION.md](GSC_DEVELOPER_PERMISSION.md).

BigChenga has separate permanent permission to use and adapt covered Project
material in WIDEBOY Fixes and successor versions. A clearly attributed
continuation of this Project is permitted only under the specific conditions
in [BIGCHENGA_PERMISSION.md](BIGCHENGA_PERMISSION.md), including permanent
cessation/abandonment (not temporary inactivity), contact attempts if status is
unclear, and retention of the main license and third-party terms. This does
not grant access to Elhait's Nexus Mods account.

Versions released before v1.0.0 were published under the MIT License. Those historical grants remain valid and are not revoked by the v1.0+ terms.

Official release channels are this project's GitHub repository and Nexus Mods
page. A modified or independently rebuilt package is not an official release
unless published under explicit permission from Elhait.

Special thanks to Lyall and [STALKER2Tweak](https://github.com/lyall/STALKER2Tweak) for providing an early reference point and inspiration for this project. The project has since grown into its own independent implementation and feature set.

Special thanks to [BigChenga](https://www.nexusmods.com/profile/BigChenga), creator of [WIDEBOY Fixes](https://www.nexusmods.com/stalker2heartofchornobyl/mods/2337), for his original work on ultrawide support and for sharing reverse-engineering references, discoveries and ideas that helped this project along the way.

WIDEBOY Fixes was also used as a research reference for dialogue/camera FOV behavior. The dialogue implementation in this project was independently reverse engineered and runtime validated.

## Contact

For development questions, collaboration, licensing permissions or other project-related inquiries, you can contact me through the links available on my GitHub profile, including LinkedIn.

## Support development

- [Ko-fi](https://ko-fi.com/elhait)
- [Donatello](https://donatello.to/Elhait)
