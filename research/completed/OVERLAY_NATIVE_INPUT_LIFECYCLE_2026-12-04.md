# Overlay native input lifecycle

**Status: complete.** The user accepted the final build in both reported gameplay scenarios.

Approved 2026-12-04. Scope and findings are recorded in the [native input audit](../reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md).

- Keep mouse and keyboard presses with their original recipient through release. Preserve mixed Raw Input packets intact.
- Use the binding's existing transition sequencing for nested focus, capture, cancellation, geometry and destruction. Readmission requires current presentation and completed native work.
- Keep cursor restoration pending through temporary obstacles. Drop obsolete ownership, and revalidate the HWND and native state after reentrant native calls.
- Add regression cases to the existing production WndProc fixture. Record failures against the pre-fix implementation, then run both diagnostic modes and the WARP-inclusive canonical suite.
- Update the audit and build the ordinary 4.0.1 ASI. Leave live gameplay and installation outside this phase.

Expected scope: Overlay composition, input binding state, existing adapter fixture, and audit records. Camera behavior, Windows settings and runtime diagnostics are outside scope.

## Implementation and evidence

- The production WndProc keeps press ownership on the game HWND thread. Revocation retires Overlay presses while preserving the decision to suppress their late releases. Native gestures keep their motion and release. Mixed Raw Input packets continue to the native procedure intact.
- The binding sequences native transitions through the predecessor, including nested calls. Capture readiness is tied to the completed sequence. Geometry work signals a presenter refresh before readmission, and renderer admission requires confirmation of its input binding.
- Cursor return checks the current binding, native focus and capture, hit target and cursor state before and after native hit testing. A temporary failure leaves the return pending. A superseded binding or native cursor decision ends the obligation.
- The initial targeted runs failed with Diagnostics OFF and ON against the pre-fix implementation. They detected both directions of split mouse presses, dropped mixed Raw Input, lost cursor return, and premature readmission inside native cancellation. The final fixture adds keyboard, nested capture, geometry and reentrant hit testing.
- Presenter readiness, Raw Input packets and cursor state are supplied by the offline fixture. The fixture installs the real production WndProc on Win32 windows and exercises the real bridge, transition and routing code. WARP in the canonical suite is separate from the WndProc fixture.

Offline implementation and verification complete. Targeted Diagnostics OFF/ON passed. Canonical suite: 64/64 including WARP, one hardlink subcase skipped with Windows error 5. The ordinary ASI has ProductVersion 4.0.1 and FileVersion 4.0.1.0.

## User gameplay acceptance

The user confirmed both results after playing with the final Overlay Native Input Lifecycle build:

- Mouse camera control resumed after loading a save without an extra click.
- The cursor stayed inside the game window while moving the camera, and the Windows auto-hidden taskbar did not appear.

The user clarified that the taskbar behavior first appeared during this series of Overlay changes. Its absence in the final build is a regression check. This acceptance covers the two scenarios above. Startup click behavior and the separate Nexus controller report are outside this evidence. [Acceptance record](../reports/OVERLAY_NATIVE_INPUT_FOCUS_AUDIT_2026-12-04.md#ігрове-приймання-користувачем)
