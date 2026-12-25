# STALKER 2 Camera Tweaks v4.1.1

## Dialogue and camera

- Restored Dialogue compatibility with the game update that changed its hook signature.
- Fixed incorrect application of Adaptive, Reduced and Disabled Dialogue modes, including loss of correction during an active dialogue or later dialogues.
- Fixed cases where an unconfirmed Dialogue transition could block Gameplay correction, or disabling Gameplay could prevent independent Dialogue correction.
- Improved Dialogue entry and exit handling and coordination between Gameplay, Dialogue and Cinematics.

## Overlay and diagnostics

- Improved synchronization of settings and camera state in the Overlay, including displaying changed settings in the same frame.
- Reduced repeated Camera State log records when multiple camera outputs alternate, while retaining source, state-change and repeat information.

## Reliability and validation

- Improved signature validation and safe rejection of invalid or ambiguous hook matches.
- Expanded camera-transition and logging regression coverage; corrected test expectations and improved the independence of camera-correction checks.
- Improved test registry coverage and reporting so truncated output cannot be presented as a complete successful run.
- Automated checks covered camera transitions, native adapters, Overlay windows and WARP rendering.

## Known issue

The Dialogue status indicator can sometimes remain at “Waiting” after the module is disabled and enabled again. The cause is unconfirmed; the observed camera correction continued to work.

[Changelog](CHANGELOG.md#version-411) · [Validation details](TESTING_AND_RESEARCH.md#v411-validation)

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

The canonical suite passed **64/64** invocations, including WARP, with one hardlink subcase skipped. Mouse camera control resumed without an extra click after loading a save. The 4.1 ZIP was verified after extraction.

[Changelog](CHANGELOG.md#version-41) · [Validation details](TESTING_AND_RESEARCH.md#v41-validation)
