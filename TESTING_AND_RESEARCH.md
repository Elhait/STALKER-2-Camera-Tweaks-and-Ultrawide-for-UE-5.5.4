# Testing and Research

This document summarizes the project's testing and research work across its major development stages: what was investigated, what the evidence established, what was validated, and what remains unknown. It is not a product overview or a transcript of every run. Exact procedures, raw logs and provenance remain in the linked reports and evidence; current product behavior and architecture belong in [`SUMMARY.md`](SUMMARY.md).

## Stage overview

- **Camera and native-runtime validation:** Gameplay, Cinematics, Dialogue, native hooks, camera ownership and selected transition/recovery paths were examined through source review, deterministic policy tests, production-adapter harnesses, recorded evidence and bounded live observations. The supported executable and callback assumptions are maintained in [`docs/SUPPORTED_BUILD_MANIFEST.md`](docs/SUPPORTED_BUILD_MANIFEST.md).
- **G0–G5 Overlay migration:** feasibility and failure-handoff fixtures preceded the Overlay-owned HWND integration. Offline work covered input admission, owner-thread cleanup, host lifecycle, geometry/scheduler behavior and regression. Integrated use then confirmed the Overlay/menu and NVIDIA HUD coexisting in the observed scenario; the accepted G-SYNC Indicator behavior and compatibility evidence limits are recorded below.
- **F2–F4 remediation:** the final-release hardening sequence addressed identified runtime, hook, configuration, input, viewport and test-containment findings. F4 preflight and remediation added bounded lifecycle/configuration checks and a cumulative non-graphics regression run.
- **F3 configuration lifecycle:** INI generation, preservation/migration, idempotence, malformed-file recovery and release-ownership behavior were tested separately from runtime camera behavior.
- **F5–F8 startup notification:** lifecycle diagnostics and deterministic state tests examined toast readiness, attachment, redraw/commit and TTL. A later user-observed startup run supplied positive visual evidence, while cross-run reliability and the physical presentation boundary remain unresolved.
- **Camera State UI:** the read-only third-column inspector, internal scrolling, responsive layout and localized open/close control were exercised through focused layout/localization checks and user visual review. This does not constitute a full DPI/aspect-ratio matrix.
- **Shutdown closure:** SL01/SL02 paths were traced to concrete CRT/file and static-container teardown mechanisms, hardened, then checked with focused tests, the safe non-graphics suite, a production build and an ordinary user-run game exit. The demonstrated contract and remaining process-termination limits are stated below.

## Test infrastructure and current evidence

- `test.cmd` is the canonical suite. CMake + Ninja builds isolated harnesses; the runner executes registered invocations serially, supervises process trees and propagates nonzero child results, including Windows exception codes and timeouts.
- The v4.0.1 canonical non-graphics run passed **64/64 invocations** across **60 harness targets**, including **232 fresh native-adapter processes** across Diagnostics OFF and ON. One hardlink subcase was skipped after Windows error 5. The non-graphics profile omitted WARP.
- The runner continues independent checks after a failure, reports skips separately and returns an aggregate exit code. The interactive entry point reports the result before waiting for a keypress. ZIP and ASI publication contract checks cover payload identity, user-owned INI exclusion, invalid paths and preservation of the previous ZIP on failure.
- Hybrid migration established dependency-tracked incremental builds. The recorded warm-run medians (about 119 seconds versus about 391 seconds in the earlier runner) characterize the measured machine/setup, not universal performance.
- Exit-contract fixtures cover success, positive/negative failures, access violation, timeout and prevention of running stale executables after compile failure. Localization/resource audits cover 18 locale catalogs and embedded resources; they do not prove perfect Arabic shaping, RTL layout or all runtime glyph rendering.
- Focused policy, adapter and native-hook fixtures prove only their named contracts. Offline PASS does not prove game callback scheduling, live hook behavior, graphics presentation or full process/driver teardown.

## v4.1 validation

| Evidence | Result and scope |
| --- | --- |
| Overlay input, before packaging | The real `OverlayWindowProc` ran in the Win32 harness with Diagnostics OFF and ON. Tests reproduced split mouse gestures, dropped mixed Raw Input packets, premature capture and lost cursor return before the fix, then passed afterward. The harness supplies controlled readiness and input conditions. WARP coverage is separate from the WndProc fixture. [Input lifecycle plan](research/plans/OVERLAY_NATIVE_INPUT_LIFECYCLE_2026-12-04.md) |
| Canonical suite, before packaging | `test.cmd` passed **64/64 invocations**, including WARP. The native adapter ran **238 child processes** across Diagnostics OFF and ON. One hardlink subcase was skipped with Windows error 5. [Recorded audit results](research/reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md) |
| Diagnostics and logging | Targeted checks covered the saved Diagnostics setting versus the current session state, restart behavior, initialization failures and 18 locale catalogs. Separate fixtures covered required camera startup after logging or observer failure, asynchronous log write failures and queue limits, overlapping log sessions and full cinematic trace records. [Overlay setting checks](research/plans/DIAGNOSTICS_OVERLAY_CONTROL_2026-12-04.md) · [Runtime and logging evidence](research/plans/DIAGNOSTICS_PRODUCTION_INDEPENDENCE_2026-12-03.md) |
| User gameplay acceptance | On the final Overlay input-fix build, the user confirmed that mouse camera control resumed without an extra click after loading a save. The startup click and the separate Nexus controller report were outside that check. [Acceptance record](research/reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md#ігрове-приймання-користувачем) |
| v4.1 release ZIP | The production ASI was rebuilt with updated version metadata. The extracted binary reports ProductVersion `4.1.0` and FileVersion `4.1.0.0`, and its SHA-256 matches the build output. The archive contains four files: the ASI, installation README, license and third-party notices. The user-owned INI is excluded. The canonical suite and gameplay results above were recorded before this packaging build. |

- ASI SHA-256: `E0222479185B724FBA41C8790F645A31CB8E3ECAAB5C018BA4296F440B694B48`.
- ZIP SHA-256: `7B17373394FF56B00393856FF69E1D647F7B4199077FEFDDE859130B9680B105`.

## Earlier resolver and compatibility evidence

The v4 production resolver set was statically checked against retained game images 2.0.2–2.0.6 and the installed image reported as 2.1. Required Gameplay, Cinematic, Dialogue and provider activation patterns were unique and passed their applicable byte/instruction contracts. The optional Zoom observer pair was absent on 2.0.2–2.0.4; failure to install that observer does not abort camera correction, but Camera State cannot report those zoom observations on those builds. The audit covered static resolution, and 2.0.0/2.0.1 images were unavailable. The [v4.0.1 in-game checks](#v401-camera-lifecycle-regression-checks) are documented separately. The acceptance report does not identify the game executable as the image used in the 2.1 resolver audit. See the [cross-build resolver audit](research/evidence/v4-resolver-cross-build-2026-11-19/README.md).

The Auto Interface Language resolver was checked statically against all retained Ghidra game images except 1.9: 2.0.2–2.0.6. The reader signature and game-buffer release anchor each had exactly one executable-image match on all five images. The release anchor mapped through each AMD64 PE exception table to the expected function entry; its offset varies between versions, so production resolves the entry from function metadata instead of a fixed offset. The reader signature and anchor also matched the installed image reported as 2.1, but function-entry mapping and runtime language behavior on that image were not validated. See the [Supported Build Manifest](docs/SUPPORTED_BUILD_MANIFEST.md#build-support-and-evidence-matrix) for the scope of this check.

Infrastructure details: [test architecture audit](research/reports/TEST_INFRASTRUCTURE_ARCHITECTURE_AUDIT.md), [performance baseline](research/reports/TEST_EXECUTION_PERFORMANCE_BASELINE.md), [hybrid migration plan](research/reports/TEST_INFRASTRUCTURE_HYBRID_MIGRATION_PLAN.md) and [implementation report](research/reports/TEST_INFRASTRUCTURE_HYBRID_MIGRATION_IMPLEMENTATION_REPORT.md).

## Research findings by subsystem

### Lifecycle Authority and transition validation

- The production cutover exercises the Writer, Cinematic, Dialogue, provider and settings paths under one Authority. Focused checks cover parity with prior behavior, native argument preparation, committed state and projection reads, and separation of execution from optional observation. The cutover fixture exercises a SafetyHook trampoline and verifies registers and store results in Diagnostics OFF and ON. [Production cutover evidence](research/reports/LIFECYCLE_AUTHORITY_M2_PROGRESS_2026-11-17.md#production-cutover-2026-11-18)
- The M3 matrix covered 388 sequences, 23,020 event checkpoints and 8,548 modeled FOV frames. The independent event generator covered 28 states, 54 edges, 3,008 sequences, 99,536 checkpoints and 68,432 FOV frames, including 48 seeded runs. Mutation testing detected all five injected failures. [M3 findings](research/reports/LIFECYCLE_AUTHORITY_M3_VALIDATION_2026-11-18.md) · [Callback generation and mutation results](research/reports/LIFECYCLE_CALLBACK_GENERATION_2026-11-18.md)
- All 6 focused CTest checks passed. The camera receiver replacement regression verifies that the first eligible writer applies Hor+ after aspect read-back and that FOV correction and baseline admission are decided separately. [Change record and validation details](research/reports/CHANGES_SINCE_3.2.2_to_4.md#зафіксовані-результати-й-межі)
- The receiver replacement fix has offline coverage. Earlier reports of brief transition hitches still lack frame-level attribution. [Frame correlation plan](research/plans/CAMERA_TRANSITION_FRAME_CORRELATION_2026-11-19.md)

### v4.0.1 Camera Lifecycle regression checks

| Scenario | Evidence |
| --- | --- |
| Gameplay OFF, game FOV change between dialogues, Gameplay ON | On the same receiver, the first eligible Writer corrected 90.967° to 127.640°. Gameplay returned to the same corrected FOV after the following dialogue. The session recorded 3,899 correlated readbacks with zero mismatches. |
| Cinematic, Dialogue and Gameplay continuity | The user observed smooth transitions. After the Cinematic dialogue insert, the first Writer passed through the existing 154.289° target with matching readback. The game had replaced the blend component in this run. |
| Exact Cinematic continuation counterexample | Offline regression covered the earlier 0.495° start advance and transient projection flags. Focused tests exercised the inclusive 0.6° boundary in both directions, rejected 0.601°, and checked stale and conflicting evidence through activations without a Writer. |
| Native target change during active Dialogue recovery | Offline regression covered a changed return endpoint on the same receiver. Manual testing changed FOV between dialogues because the settings menu is unavailable during dialogue. |

The v4.0.1 event generator exercised **3,312 sequences**, **104,856 checkpoints** and **71,304 modeled FOV frames**. The original Gameplay report was not uniquely attributed to either offline fault. See the [Camera Lifecycle report](research/reports/V4_RUNTIME_FOV_REGRESSION_2026-11-24.md).

### Camera domains

- The Gameplay camera writer and register/source contracts are bounded by [`docs/SUPPORTED_BUILD_MANIFEST.md`](docs/SUPPORTED_BUILD_MANIFEST.md). Signature resolution fails closed when validation is ambiguous; a game executable update needs fresh resolver and runtime evidence.
- `RuntimeCombine` synchronizes Gameplay camera aspect to the current viewport, verifies read-back, then applies Hor+ FOV correction. Gameplay, Cinematics and Dialogue coordinate camera ownership and recovery. Offline transaction tests cover selected source/generation and transition contracts, not every game callback schedule.
- Cinematic framing/FOV has historical live and current deterministic coverage for automatic/forced aspect, ENTER/continuation/EXIT and Gameplay recovery. A prior baseline-acceptance defect was fixed with source/generation/ownership bounds. Current-policy selection is distinct from observed camera state.
- The selectable Dialogue modes are `Adaptive`, `Reduced` and `Disabled`. `Mode=Disabled` suppresses dialogue zoom and preserves Gameplay FOV. Setting `[Dialogue] Enabled=false` leaves the dialogue camera to the game, which normally targets 70° FOV. Adapter/domain and historical runtime evidence cover selected lifecycle, consecutive-dialogue, cinematic-isolation and ADS cases.
- Native aspect reevaluation can change the rendered result without the final stored aspect field matching physical display aspect. The engine-side reevaluation operation remains unidentified; storage-only writes are not treated as equivalent.
- Zoom IN/OUT resolves as a paired observer through unique signatures and decoded instruction contracts. Camera State tests distinguish neutral zoom observation from the admitted Gameplay reference and verify the provenance, freshness and transaction correlation of FOV values. [Zoom validation](research/reports/ZOOM_COMPATIBILITY_CG01_CG03_IMPLEMENTATION_2026-11-11.md) · [Camera State publication](docs/ARCHITECTURE.md#camera-state-fov-publication)

### Overlay migration G1–G5

- The Overlay renders through a dedicated, unowned top-level `OverlayHwnd` with a persistent DirectComposition target. `GameHwnd` remains the host/input/language/geometry boundary. The display window is click-through; the existing Overlay owner thread owns ImGui, D3D11, DirectComposition and display-HWND teardown. The Overlay does not hook game DXGI/Present.
- The G1–G5 Overlay-owned HWND migration and subsequent lifecycle/geometry work are complete. In observed game use, startup and menu display, input transitions and NVIDIA Performance HUD coexistence worked. The G-SYNC Indicator disappearing while the menu is open is accepted behavior and does not establish that VRR itself stops; these graphics states are not directly instrumented by mod logs.
- Current UI includes a read-only Camera State inspector in an independently scrollable third column and a localized “Camera Details / Open / Close” toggle. The user reviewed the live layout and reported the functional layout as good; offline/localization checks are not a full visual matrix across all DPI/scales.
- Compatibility evidence and its limits are recorded in [`OVERLAY_OWNED_HWND_G5_COMPATIBILITY_STATUS_2026-10-13.md`](research/reports/OVERLAY_OWNED_HWND_G5_COMPATIBILITY_STATUS_2026-10-13.md).
- The user confirmed that mouse camera control resumed without an extra click after loading a save on the final Overlay Native Input Lifecycle build. [Gameplay acceptance record](research/reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md#ігрове-приймання-користувачем)

### Configuration and release ownership

- The INI is a user-owned runtime file generated beside the ASI, not a release ZIP/Vortex payload. Known older layouts are canonicalized while compatible values are preserved; malformed/unrecognized input is backed up before supported recovery. A canonical no-op does not rewrite the file. User-authored comments are intentionally not retained; generated canonical documentation replaces them.
- Overlay persistence changes only the requested values and avoids unnecessary writes. Focused persistence/idempotence, migration, malformed recovery and packaging checks passed.
- Details: [`INI_CONFIGURATION_LIFECYCLE_F3_2026-10-14.md`](research/reports/INI_CONFIGURATION_LIFECYCLE_F3_2026-10-14.md).

## Startup notification (F5–F8)

- F5–F6 retained one-shot notification identity, Auto-locale behavior, root-attachment demand and the 10-second draw/commit-gated TTL. Deterministic coverage exercises startup-only attachment and menu transitions; it is not a physical-pixel test.
- F7 added a readiness contract separating runtime initialization, Overlay readiness, observed game data and toast eligibility. A successful Auto-locale fallback is not mislabeled as observed game language. Manual menu opening remains independent. Focused deterministic checks and the recorded canonical suite passed for that stage.
- F8 confirmed the toast and menu share ImGui → D3D11 → DirectComposition rendering, commit and reconciliation paths. Logs/vertices/commit do not establish that startup pixels reached the user's screen; toast-specific pixel evidence is not captured by current instrumentation.
- Live outcomes varied: one F7 run was not seen despite successful internal lifecycle; a later user-observed run showed the toast before Delete for approximately ten seconds. Therefore automatic toast visibility has a positive live observation, but is not established as reliable across launches. No single presentation root cause or universal fix is claimed. Keep the current readiness gate and TTL absent new evidence.
- Reports: [F5](research/reports/F5_STARTUP_OVERLAY_TOAST_FINAL_HARDENING_2026-10-15.md), [F6](research/reports/F6_STARTUP_TOAST_ROOT_CAUSE_AND_REGRESSION_2026-10-15.md), [F7](research/reports/F7_STARTUP_TOAST_READINESS_GATE_2026-10-16.md), [F8](research/reports/F8_STARTUP_TOAST_PRESENTATION_VERIFICATION_2026-10-16.md).

## F2–F4 remediation and shutdown hardening

- The F2 R1–R9 remediation addressed test containment, runtime failure paths, native reset/continuation, configuration, input and camera viewport contracts. F4 then addressed concrete preflight findings; implementation evidence is in the linked reports.
- The identified SL01/SL02 CRT teardown paths are fixed for the specifically reviewed file/logging and selected global-container cases: process-lifetime/resident storage and native file/log sinks remove those automatic destructor paths, and ImGui automatic settings I/O is disabled. Focused shutdown checks, the non-graphics canonical suite, production build and ordinary game exit passed.
- This is not an unconditional shutdown guarantee. Crashes, explicit unload, arbitrary third-party/CRT teardown, driver/DWM completion and every possible concurrent interruption remain outside the demonstrated contract. `ExitProcess` does not promise a final mod log record.
- Details: [F4 cumulative audit](research/reports/F4_PREFLIGHT_CUMULATIVE_CODE_AUDIT_2026-10-15.md), [F4 remediation](research/reports/F4_PREFLIGHT_REMEDIATION_IMPLEMENTATION_REPORT_2026-10-15.md), [shutdown closure](research/reports/FINAL_ASI_SHUTDOWN_LIFECYCLE_CLOSURE_2026-10-17.md).

## Live stability observation

- A user-confirmed game freeze occurred near the startup-toast-to-idle interval. The available ETW/PresentMon evidence records a roughly 12.95-second presentation gap and long `UserRequest` waits on the presenting thread (about 11.34 s and 1.48 s). The waited object and blocking stack/cause were not identified; the exact Overlay hide time was not captured. This remains an unresolved observation, not a proven Overlay defect and not a fixed issue.
- Do not attribute it to DComp, the toast, NVIDIA or the owner thread without new causal evidence. The recorded G1 ETW analysis is in [`OVERLAY_OWNED_HWND_G1E_BLACK_BACKGROUND_FOLLOWUP_2026-10-13.md`](research/reports/OVERLAY_OWNED_HWND_G1E_BLACK_BACKGROUND_FOLLOWUP_2026-10-13.md).

## Native runtime safety and diagnostics

Runtime, startup and Overlay use three fixed files with one session decision. A named mutex serializes session preparation across processes. If another participant is active or the newest write across the three files was no more than 15 seconds ago, the process appends to the existing session. Otherwise, it prepares fresh files. Records retain PID and source. The time window is a heuristic: two independent launches close together can share a session. Writer and Cinematic aggregation reduce repeated output, and capture boundaries distinguish planned values from confirmed read-back. [Session implementation](src/platform/win32/native_log_file.hpp) · [Logging regression evidence](research/plans/DIAGNOSTICS_PRODUCTION_INDEPENDENCE_2026-12-03.md)

Earlier startup evidence traced lost camera and Overlay initialization to an overlapping log open. The reusable `.PID.log` fallback was an earlier mitigation for those paths. [Historical startup failure assessment](research/evidence/asi-startup-failure-2026-11-16-180927/causal-assessment.md)

- Zoom IN/OUT callbacks use `SafeMidHookEntry`; production-adapter tests and a local executable-hook fixture cover normal and selected exceptional paths while preserving continuation context.
- SafetyHook state distinguishes unpatched, patched and uncertain target bytes. Trampoline/stub storage is retained where patched code could still reference it. Fault-injection coverage is selected-path evidence, not proof of every teardown schedule.
- Startup initialization has an outer exception boundary and guarded cleanup; controlled fixtures cover selected early/partial failures. Game-specific installer behavior is not fully reproduced offline.
- The ordinary ASI contains passive diagnostics controlled by `[Diagnostics] Enabled`. OFF-path checks establish gating of diagnostic-only continuation traces, counters, predictions and selected reads; shared observations required by production behavior remain active. A local continuation-trace microbenchmark is not a whole-frame or FPS measurement.
- Repeated restoration-state logging was reduced to state changes, removing the observed duplicate-log flood in the tested scenario; it does not prove logging caused earlier system-wide stalls.

### v4.0.1 hook and log checks

- Native fixtures exercise overlap detection using actual patch and relocation spans, rejection of `PAGE_GUARD` pages, and the bounds of the optional Dialogue return probe.
- A fault-injection test covers the generic fallback helper for other log names. It throws after the fallback has opened and verifies that the file remains writable.
- Local Microsoft Defender scans of the v4.0.1 ASI and ZIP found no threats. On 27 November 2026, the player who reported ASI Loader error 4556 with v4.0.0 confirmed that v4.0.1 worked on their system. The error code points to an Application Control reputation block. The exact cause on that system and the effect of any individual change remain unverified. [Security investigation](research/reports/V4_DEFENDER_ASI_LOADER_4556_2026-11-24.md)

### SafetyHook hardening and follow-up findings

- R1–R3 hardening covers page-protection recovery, execute-only VEH admission and private trampoline/stub allocation that transitions from RW to RX. WC01 addressed delayed execute faults processed after RX restoration; WC02 gives successful `VirtualAlloc` regions RAII ownership before later throwing operations.
- The later WB01/WB02 review found two additional concrete paths: retry suppression crossing transaction generations, and a continuation exposed through VEH before a pre-write failure without adequate owner lifetime. Both were corrected in the current reviewed source. Retry identity now includes source/page/allocation/type/generation; route exposure controls retention of trampoline and MidHook stub storage.
- Targeted native scenarios exercise same-address faults across generations, active-vs-completed route selection/address reuse, and a worker held inside a real trampoline while a pre-write protection failure and owner destruction occur. They check actual RX/committed state and continuation completion. The correction report records **6/6 focused process runs with diagnostics OFF and ON**.
- The subsequent canonical `test.cmd -NonGraphics` run passed **62/62 registry invocations** (112 native cases; 218 child processes). Release compilation and PE checks also passed for that engineering pass. These are offline results; they do not replace manual game qualification of the exact resulting build or establish universal thread-schedule safety.
- WB01/WB02 are closed by their targeted offline evidence. The earlier behavioral-overlap audit is an audit-time snapshot; its two findings were not established as causes of Microsoft or Cynet classifications. The later correction report is the current status reference: [WB01/WB02 correction](research/reports/SAFETYHOOK_WB01_WB02_CORRECTION_2026-10-17.md); see also [behavioral-overlap audit and follow-up](research/reports/WACATAC_BEHAVIORAL_OVERLAP_SECURITY_AUDIT_2026-10-17.md).

### Overlay startup discovery and live observations

- Startup diagnostics established that the message queue, WinEvent registration and owner-thread refresh dispatch can all succeed while no eligible game HWND exists. Discovery rejects the Overlay's own window and unsuitable invisible/zero-client candidates; it does not initialize DirectComposition until a suitable game HWND is selected.
- The refresh path now keeps a coalesced pending request and uses the owner command event as the primary wake, with checked message-post fallback and bounded reason-coded diagnostics. A deterministic policy harness covers coalescing and requests arriving during consumption; it does not emulate game window creation or DComp presentation.
- In a post-reboot live run, the initial scans still found no eligible HWND; a later refresh selected the game window and DComp, first-frame, input binding and Delete open/close were observed successfully without restarting the Overlay worker. This confirms eventual discovery in that run, not why an earlier run failed or universal launch timing. See [Overlay startup refresh diagnostics](research/reports/OVERLAY_STARTUP_REFRESH_DIAGNOSTICS_2026-10-17.md).
- Startup toast visibility was positively observed before Delete for about ten seconds in one live run. Other runs had successful internal lifecycle logs without a user-visible toast. Keep physical presentation and cross-launch reliability unresolved; no readiness-gate or TTL change is justified by current evidence.

## Closed, rejected and deferred research

- **Weapon/viewmodel FOV:** reference `.wvf` and `MPC_FOV.TanFOV` behavior were causally investigated, but a safe, patch-resilient UE reflection/invocation bridge for this standalone ASI is not established; production repair remains deferred.
- **Subtitle centering:** reproduced as a vanilla UI issue. Tested alignments/fixed offsets were not robust; no production subtitle hook or heuristic offset was added.
- **Graphics compatibility:** the dedicated Overlay avoids the game's Present path and G5 has a user-accepted NVIDIA HUD coexistence observation. Universal compatibility with all drivers, wrappers, Frame Generation/VRR combinations, or HDR/scRGB is not guaranteed.
- **Runtime decomposition B1–B7:** complete as an architecture campaign. Further splitting is not pursued solely to reduce file size; runtime-owned adapters remain with the single lifecycle owner where their ABI/state contracts require it.

Historical investigations and evidence are indexed in [`research/README.md`](research/README.md); consult the dated report for exact procedure and provenance rather than repeating settled experiments.
