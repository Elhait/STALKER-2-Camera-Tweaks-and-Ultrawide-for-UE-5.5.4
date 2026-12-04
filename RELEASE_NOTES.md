# STALKER 2 Camera Tweaks v4.1

## What's new

- Added **Diagnostics** below **Hotkeys** in the Overlay. It shows the current session's status and saves your choice for the next launch. Restart the game to apply the change. Camera corrections and regular logs remain available with Diagnostics off.
- Fixed an issue where camera control required an extra click after loading a save.
- Improved how the Overlay returns mouse and keyboard input to the game when the menu closes, focus changes, or the game window is replaced.
- Added status messages for RuntimeCombine and restored the **Cinematic FOV** binding to **Hotkeys** (F11 by default). Updated all 18 language catalogs.
- Improved logging reliability. The three logs use fixed filenames and share a session across overlapping processes and quick restarts. Writes run asynchronously, repeat entries are grouped, and long cinematic traces are saved in ordered sections.

## Installation and update

For an existing installation, close the game and replace STALKER2CameraTweaks.asi in Stalker2\Binaries\Win64. Keep your existing STALKER2CameraTweaks.ini. The ZIP includes the ASI (4.1.0), installation README and licenses. For a fresh install, see the [installation guide](README.md#download-and-installation).

## Verification

Before packaging, the canonical suite passed **64/64** invocations, including WARP, with one hardlink subcase skipped. The user confirmed the save-load input fix on the final input-fix build. The 4.1 ZIP was verified after extraction.

[Changelog](CHANGELOG.md#version-41) · [Validation details](TESTING_AND_RESEARCH.md#v41-validation)
