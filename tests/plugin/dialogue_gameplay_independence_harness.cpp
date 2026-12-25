#define RUNTIME_AUTHORITY_CUTOVER_FIXTURE
#define main DialogueUnusedAdapterMain
#include "runtime_native_adapter_harness.cpp"
#undef main

namespace {
    float IndependentHorPlus(float fov) {
        constexpr double radians = 3.14159265358979323846 / 180.0;
        return static_cast<float>(2.0 * std::atan(std::tan(fov * radians / 2.0) * 2.0) / radians);
    }

    void CheckGameplayAfterDialogue(config::GameplayMode mode, config::DialogueZoomPolicy policy,
        bool gameplay, int repeats) {
        diagnostics::SetEnabled(diagnosticMode);
        g_stopping.store(false, std::memory_order_release);
        Memory receiver, other, output, a, b, c, vtable, code;
        constexpr float baseline = 90.6395798f, endpoint = 90.6557388f;
        fixtureViewport = 32.0f / 9.0f;
        receiver.Put(kAspectOffset, mode == config::GameplayMode::RuntimeCombine ? 16.0f / 9.0f : fixtureViewport);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, baseline);
        receiver.Put(0, vtable.Address()); other.Put(0, vtable.Address());
        code.bytes[0] = 0xC3; code.Protect(PAGE_EXECUTE_READ);
        vtable.Put(0x608, code.Address());
        for (auto* component : {&a, &b, &c}) {
            component->Put(0x54, 70.0f); component->Put(0x58, baseline);
        }
        b.Put(0x54, endpoint);
        Check(g_nativeCallbackAdmission.Open(), "independence admission");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig settings;
            settings.gameplayMode = mode; settings.gameplayEnabled = gameplay;
            settings.dialogueZoomPolicy = policy;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, settings), "independence initialize");
        }
        g_runtimeInitializationComplete = g_cameraWriterHookGate = g_cinematicHookGate = true;
        g_gameplayRecoveryObservationAvailable = g_dialogueNonNativeCapabilityAvailable = true;
        const auto setter = [&](Memory& component, float sample, Memory& who) {
            auto context = Context(who, output, sample);
            context.rcx = who.Address(); context.rsi = component.Address() + 0x28;
            context.xmm6.f32[0] = context.xmm1.f32[0] = sample;
            SafeMidHookEntry<&TraceDialogueBoundary>(context);
            Check(std::bit_cast<std::uint32_t>(context.xmm1.f32[0]) ==
                std::bit_cast<std::uint32_t>(sample), "native setter argument");
        };
        const auto store = [&](float sample) {
            auto context = Context(receiver, output, sample);
            Writer(context);
            output.Put(0x30, context.xmm0.f32[0]);
            ObserveCameraWriterPostStore(context);
            ObserveCameraWriterPostProcess(context);
            return output.Get<float>(0x30);
        };
        const auto expectedGameplay = [&](float sample) {
            return gameplay && mode != config::GameplayMode::AspectRecalculation
                ? IndependentHorPlus(sample) : sample;
        };
        const auto compareOutput = [&](float actual, float expected, const char* label) {
            if (!std::isfinite(actual) || std::fabs(actual - expected) > 0.01f)
                std::cerr << label << " actual=" << actual << " expected=" << expected
                    << " mode=" << static_cast<unsigned>(mode) << " policy=" << static_cast<unsigned>(policy)
                    << " gameplay=" << gameplay << " repeats=" << repeats << " diagnostics=" << diagnosticMode << '\n';
            Check(std::isfinite(actual) && std::fabs(actual - expected) <= 0.01f, label);
        };
        compareOutput(store(baseline), expectedGameplay(baseline), "initial gameplay");
        for (float f : {baseline, baseline - 2, baseline - 5, 80.0f, 70.0f}) setter(a, f, receiver);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "entry active");
        compareOutput(store(70), ExpectedDialogueWriter(70, baseline, policy, true,
            gameplay && mode != config::GameplayMode::AspectRecalculation ? fixtureViewport : 16.0f / 9.0f), "dialogue output");
        setter(b, 70.020088f, receiver); setter(b, 70.121719f, receiver);
        setter(b, endpoint, receiver);
        store(endpoint);
        for (int i = 0; i < repeats; ++i) setter(b, endpoint, receiver);
        for (float f : {endpoint, endpoint, endpoint}) compareOutput(store(f), expectedGameplay(f), "post-terminal gameplay store");
        setter(c, baseline, other);
        compareOutput(store(endpoint), expectedGameplay(endpoint), "foreign receiver preserves gameplay");
        for (float f : {baseline, baseline - 2, baseline - 5, 80.0f, 70.0f}) setter(c, f, receiver);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "next entry active");
        compareOutput(store(70), ExpectedDialogueWriter(70, baseline, policy, true,
            gameplay && mode != config::GameplayMode::AspectRecalculation ? fixtureViewport : 16.0f / 9.0f), "next dialogue output");
        ResetAllRuntimeResources();
        std::destroy_at(&g_cameraLifecycle);
        std::construct_at(&g_cameraLifecycle);
    }
    void CheckContextualEpisode(config::GameplayMode mode, config::DialogueZoomPolicy policy,
        bool gameplay, int scenario) {
        diagnostics::SetEnabled(diagnosticMode);
        g_stopping.store(false, std::memory_order_release);
        Memory receiver, other, output, a, b, c, vtable, code;
        constexpr float baseline = 90.6395798f, endpoint = 90.6557388f;
        fixtureViewport = 32.0f / 9.0f;
        receiver.Put(kAspectOffset, mode == config::GameplayMode::RuntimeCombine ? 16.0f / 9.0f : fixtureViewport);
        receiver.Put(kFlagsOffset, std::uint8_t{4});
        receiver.Put(kCameraWorldFovOffset, baseline);
        receiver.Put(0, vtable.Address()); other.Put(0, vtable.Address());
        code.bytes[0] = 0xC3; code.Protect(PAGE_EXECUTE_READ);
        vtable.Put(0x608, code.Address());
        for (auto* component : {&a, &b, &c}) {
            component->Put(0x54, 70.0f); component->Put(0x58, baseline);
        }
        b.Put(0x54, endpoint);
        Check(g_nativeCallbackAdmission.Open(), "independence admission");
        {
            auto guard = g_cameraCorrectionGate.Acquire();
            config::FeatureConfig settings;
            settings.gameplayMode = mode; settings.gameplayEnabled = gameplay;
            settings.dialogueZoomPolicy = policy;
            settings.cinematicFovMode = config::CinematicFovMode::NativeHorPlus;
            Check(g_cameraLifecycle.Initialize(g_cameraCorrectionGate, settings), "independence initialize");
        }
        g_runtimeInitializationComplete = g_cameraWriterHookGate = g_cinematicHookGate = true;
        g_gameplayRecoveryObservationAvailable = g_dialogueNonNativeCapabilityAvailable = true;
        const auto setter = [&](Memory& component, float sample, Memory& who) {
            auto context = Context(who, output, sample);
            context.rcx = who.Address(); context.rsi = component.Address() + 0x28;
            context.xmm6.f32[0] = context.xmm1.f32[0] = sample;
            SafeMidHookEntry<&TraceDialogueBoundary>(context);
            Check(std::bit_cast<std::uint32_t>(context.xmm1.f32[0]) ==
                std::bit_cast<std::uint32_t>(sample), "native setter argument");
        };
        const auto store = [&](float sample) {
            auto context = Context(receiver, output, sample);
            Writer(context);
            output.Put(0x30, context.xmm0.f32[0]);
            ObserveCameraWriterPostStore(context);
            ObserveCameraWriterPostProcess(context);
            return output.Get<float>(0x30);
        };
        const auto expectedGameplay = [&](float sample) {
            return gameplay && mode != config::GameplayMode::AspectRecalculation
                ? IndependentHorPlus(sample) : sample;
        };
        const auto compareOutput = [&](float actual, float expected, const char* label) {
            if (!std::isfinite(actual) || std::fabs(actual - expected) > 0.01f)
                std::cerr << label << " actual=" << actual << " expected=" << expected
                    << " mode=" << static_cast<unsigned>(mode) << " policy=" << static_cast<unsigned>(policy)
                    << " gameplay=" << gameplay << " repeats=" << scenario << " diagnostics=" << diagnosticMode << '\n';
            Check(std::isfinite(actual) && std::fabs(actual - expected) <= 0.01f, label);
        };

        compareOutput(store(baseline), expectedGameplay(baseline), "initial gameplay");
        if (scenario == 5 || scenario == 6) {
            // Invalid native aspect or flags cannot authorize Gameplay correction.
            if (scenario == 5) receiver.Put(kAspectOffset, NAN);
            else receiver.Put(kFlagsOffset, std::uint8_t{0});
            compareOutput(store(baseline), baseline, "invalid Gameplay facts");
            receiver.Put(kAspectOffset, mode == config::GameplayMode::RuntimeCombine ? 16.0f / 9.0f : fixtureViewport);
            receiver.Put(kFlagsOffset, std::uint8_t{4});
            compareOutput(store(baseline), expectedGameplay(baseline), "valid Gameplay facts restored");
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        for (float f : {baseline, baseline - 2, baseline - 5, 80.0f, 70.0f}) setter(a, f, receiver);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "entry active");
        const float aspect = gameplay && mode != config::GameplayMode::AspectRecalculation
            ? fixtureViewport : 16.0f / 9.0f;
        const auto expected = [&](float f) { return ExpectedDialogueWriter(f, baseline, policy, true, aspect); };
        if (scenario >= 13 && scenario <= 17) {
            // A single rising setter is a hypothesis, including when it is
            // the original entry source. Only a second sample confirms exit.
            constexpr float start = 73.30233f;
            Memory& exitSource = scenario == 14 ? b : a;
            exitSource.Put(0x54, baseline);
            setter(exitSource, start, receiver);
            Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active &&
                ReadFacts().activeDialogueZoomPolicy.value == policy,
                "T8 first exit sample retains captured episode");
            if (scenario == 15) {
                setter(exitSource, start + 0.5f, receiver);
                Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Exiting,
                    "T8 second A sample confirms exit");
                compareOutput(store(80.0f), ExpectedDialogueWriter(80.0f, baseline, policy,
                    true, aspect, start, baseline), "T8 confirmed exit mapping");
            } else if (scenario == 16) {
                compareOutput(store(107.042f), expectedGameplay(107.042f),
                    "T8 outside interval retains independent Gameplay");
            } else if (scenario == 17) {
                using namespace plugin::lifecycle_authority;
                for (const auto provenance : {FovProvenance::PreparedDialogue, FovProvenance::ModCorrectedOutput}) {
                    const float prepared = provenance == FovProvenance::PreparedDialogue
                        ? ExpectedDialogueWriter(80.0f, baseline, policy, true, 16.0f / 9.0f) : expected(80.0f);
                    WriterEvent event{};
                    auto& input = event.input;
                    input.scope = input.receiver = receiver.Address();
                    input.outputObject = output.Address();
                    input.thread = GetCurrentThreadId();
                    input.fov = prepared;
                    input.aspect = receiver.Get<float>(kAspectOffset);
                    input.aspectValid = input.flagsValid = true;
                    input.flags = 4;
                    input.viewportAspect = fixtureViewport;
                    input.viewportAspectValid = true;
                    input.fovBoundary = FovBoundary::PrimaryWriterInput;
                    input.fovProvenance = provenance;
                    input.evidence.callbackBoundaryValidated = input.evidence.sourceRelationValidated = true;
                    event.nativeBoundary = true;
                    float argument = prepared;
                    {
                        auto guard = g_cameraCorrectionGate.Acquire();
                        const auto receipt = g_cameraLifecycle.WriterBoundary(g_cameraCorrectionGate).Process(
                            event, argument, GetCameraWriterEngineOperations());
                        Check(receipt.decision.accepted, "T8 prepared Writer accepted");
                    }
                    output.Put(0x30, argument);
                    compareOutput(output.Get<float>(0x30),
                        provenance == FovProvenance::PreparedDialogue ? expectedGameplay(prepared) : prepared,
                        "T8 prepared input is not mapped twice");
                }
            } else {
                // Execute all three stores before checking, with no intervening setter.
                const float samples[]{start, 75.0f, 85.0f};
                const float actual[]{store(samples[0]), store(samples[1]), store(samples[2])};
                bool outputsMatch = true;
                for (unsigned i = 0; i < 3; ++i) {
                    const float wanted = expected(samples[i]);
                    if (!std::isfinite(actual[i]) || std::fabs(actual[i] - wanted) > 0.01f) {
                        outputsMatch = false;
                        std::cerr << "T8 store=" << i << " input=" << samples[i]
                            << " actual=" << actual[i] << " expected=" << wanted << '\n';
                    }
                }
                Check(outputsMatch, scenario == 13 ? "T8 same-A pending exit retains policy" :
                    "T8 foreign-B retains policy");
                Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active &&
                    ReadFacts().activeDialogueZoomPolicy.value == policy, "T8 Writer retains active policy");
            }
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        if (scenario >= 2 && scenario <= 4) {
            const float sample = scenario == 2 ? 60.0f : scenario == 3 ? 80.0f : 107.042f;
            compareOutput(store(sample), expected(sample), "interval and Gameplay composition");
            Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "interval preserves episode");
            setter(c, baseline, other);
            compareOutput(store(sample), expected(sample), "foreign receiver cannot revoke episode");
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        if (scenario == 11 || scenario == 12) {
            // Supply explicit provenance at the production Writer port. A prepared
            // Dialogue argument receives only Gameplay; a fully corrected output
            // must pass through unchanged.
            using namespace plugin::lifecycle_authority;
            const float prepared = scenario == 11
                ? ExpectedDialogueWriter(80.0f, baseline, policy, true, 16.0f / 9.0f)
                : expected(80.0f);
            WriterEvent event{};
            auto& input = event.input;
            input.scope = input.receiver = receiver.Address();
            input.outputObject = output.Address();
            input.thread = GetCurrentThreadId();
            input.fov = prepared;
            input.aspect = receiver.Get<float>(kAspectOffset);
            input.aspectValid = input.flagsValid = true;
            input.flags = 4;
            input.viewportAspect = fixtureViewport;
            input.viewportAspectValid = true;
            input.fovBoundary = FovBoundary::PrimaryWriterInput;
            input.fovProvenance = scenario == 11 ? FovProvenance::PreparedDialogue : FovProvenance::ModCorrectedOutput;
            input.evidence.callbackBoundaryValidated = input.evidence.sourceRelationValidated = true;
            event.nativeBoundary = true;
            float argument = prepared;
            {
                auto guard = g_cameraCorrectionGate.Acquire();
                const auto receipt = g_cameraLifecycle.WriterBoundary(g_cameraCorrectionGate).Process(
                    event, argument, GetCameraWriterEngineOperations());
                Check(receipt.decision.accepted, "prepared Writer accepted");
            }
            output.Put(0x30, argument);
            compareOutput(output.Get<float>(0x30), scenario == 11 ? expectedGameplay(prepared) : prepared,
                "prepared provenance prevents double correction");
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        if (scenario == 10) {
            // Cinematic ownership and its recovery remain independent of Dialogue.
            auto enter = Context(receiver, output, 90.0f);
            SafeMidHookEntry<&TraceCinematicEnter>(enter);
            Check(ReadFacts().coordinator.value == plugin::OverlayCoordinatorState::CinematicActive,
                "Cinematic owns its transition");
            compareOutput(enter.xmm0.f32[0], IndependentHorPlus(90.0f), "Cinematic enter output");
            ApplyCinematicAspectStore(enter);
            auto writer = Context(receiver, output, 90.0f);
            Writer(writer); output.Put(0x30, writer.xmm0.f32[0]);
            ObserveCameraWriterPostStore(writer); ObserveCameraWriterPostProcess(writer);
            compareOutput(output.Get<float>(0x30), IndependentHorPlus(90.0f), "Cinematic Writer excludes Dialogue");
            auto exit = Context(receiver, output, 90.0f);
            SafeMidHookEntry<&TraceCinematicExit>(exit);
            Check(ReadFacts().coordinator.value == plugin::OverlayCoordinatorState::CinematicExiting,
                "Cinematic recovery owns its transition");
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        if (scenario == 7 || scenario == 8) {
            const float sample = 85.0f;
            if (scenario == 7) {
                other.Put(kAspectOffset, mode == config::GameplayMode::RuntimeCombine ? 16.0f / 9.0f : fixtureViewport);
                other.Put(kFlagsOffset, std::uint8_t{4});
                other.Put(kCameraWorldFovOffset, baseline);
                auto foreign = Context(other, output, sample);
                Writer(foreign);
                output.Put(0x30, foreign.xmm0.f32[0]);
                ObserveCameraWriterPostStore(foreign);
                ObserveCameraWriterPostProcess(foreign);
                compareOutput(output.Get<float>(0x30), expectedGameplay(sample), "foreign receiver excludes Dialogue");
            } else {
                float actual = NAN;
                std::thread foreignThread([&] { actual = store(sample); });
                foreignThread.join();
                compareOutput(actual, expectedGameplay(sample), "foreign thread excludes Dialogue");
            }
            compareOutput(store(sample), expected(sample), "owner resumes without another setter");
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        if (scenario == 9) {
            setter(b, 70.020088f, receiver); setter(b, 70.121719f, receiver);
            Check(ApplyRuntimeSetting(plugin::RuntimeSettingMutation::Dialogue(
                policy == config::DialogueZoomPolicy::Reduced ? config::DialogueZoomPolicy::Adaptive :
                    config::DialogueZoomPolicy::Reduced), nullptr).accepted, "select next episode");
            const auto next = policy == config::DialogueZoomPolicy::Reduced ?
                config::DialogueZoomPolicy::Adaptive : config::DialogueZoomPolicy::Reduced;
            setter(b, endpoint, receiver);
            compareOutput(store(endpoint), ExpectedDialogueWriter(endpoint, baseline, policy, true, aspect,
                70.020088f, endpoint), "finish previous episode");
            for (float f : {baseline, baseline - 2, baseline - 5, 80.0f, 70.0f}) setter(c, f, receiver);
            Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active &&
                ReadFacts().activeDialogueZoomPolicy.value == next, "next entry captures selected policy");
            compareOutput(store(70.0f), ExpectedDialogueWriter(70.0f, baseline, next, true, aspect),
                "next episode output");
            ResetAllRuntimeResources();
            std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
            return;
        }
        setter(b, 70.020088f, receiver);
        Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active, "single B remains active");
        if (scenario != 1) {
            for (float f : {70.020088f, 75.0f, 85.0f}) {
                compareOutput(store(f), expected(f), "ambiguous B retains captured policy");
                Check(ReadFacts().dialoguePhase.value == plugin::OverlayDialoguePhase::Active &&
                    ReadFacts().activeDialogueZoomPolicy.value == policy, "B cannot revoke episode");
            }
        }
        setter(b, 70.121719f, receiver);
        if (scenario != 1) {
            setter(b, endpoint, receiver);
            compareOutput(store(endpoint), ExpectedDialogueWriter(endpoint, baseline, policy, true, aspect,
                70.020088f, endpoint), "confirmed B endpoint");
        } else {
            // No Writer between the first B and its confirming sample.
            setter(b, 70.251068f, receiver);
            compareOutput(store(70.251068f), ExpectedDialogueWriter(70.251068f, baseline, policy, true,
                aspect, 70.020088f, endpoint), "delayed Writer");
        }
        ResetAllRuntimeResources();
        std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
    }
}
int main(int argc, char** argv) {
    if (argc != 2 || (std::string_view(argv[1]) != "on" && std::string_view(argv[1]) != "off")) return 2;
    diagnosticMode = std::string_view(argv[1]) == "on";
    int failures = 0;
    for (auto mode : {config::GameplayMode::RuntimeCombine, config::GameplayMode::HorPlus,
                      config::GameplayMode::AspectRecalculation})
        for (auto policy : {config::DialogueZoomPolicy::Native, config::DialogueZoomPolicy::Adaptive,
                            config::DialogueZoomPolicy::Reduced, config::DialogueZoomPolicy::Disabled})
            for (bool gameplay : {false, true})
                for (int repeats : {0, 1, 4}) {
                    try { CheckGameplayAfterDialogue(mode, policy, gameplay, repeats); }
                    catch (const std::exception& error) {
                        ++failures;
                        std::cerr << "FAIL mode=" << static_cast<unsigned>(mode) << " policy="
                            << static_cast<unsigned>(policy) << " gameplay=" << gameplay
                            << " repeats=" << repeats << ": " << error.what() << '\n';
                        ResetAllRuntimeResources();
                        std::destroy_at(&g_cameraLifecycle);
                        std::construct_at(&g_cameraLifecycle);
                    }
                }
    for (auto mode : {config::GameplayMode::RuntimeCombine, config::GameplayMode::HorPlus,
                      config::GameplayMode::AspectRecalculation})
        for (auto policy : {config::DialogueZoomPolicy::Native, config::DialogueZoomPolicy::Adaptive,
                            config::DialogueZoomPolicy::Reduced, config::DialogueZoomPolicy::Disabled})
            for (bool gameplay : {false, true})
                for (int scenario : {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}) {
                    try { CheckContextualEpisode(mode, policy, gameplay, scenario); }
                    catch (const std::exception& error) {
                        ++failures;
                        std::cerr << "T5 FAIL mode=" << static_cast<unsigned>(mode) << " policy="
                            << static_cast<unsigned>(policy) << " gameplay=" << gameplay
                            << " scenario=" << scenario << ": " << error.what() << '\n';
                        ResetAllRuntimeResources();
                        std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
                    }
                }
    int t8Failures = 0;
    for (auto mode : {config::GameplayMode::RuntimeCombine, config::GameplayMode::HorPlus,
                      config::GameplayMode::AspectRecalculation})
        for (auto policy : {config::DialogueZoomPolicy::Native, config::DialogueZoomPolicy::Adaptive,
                            config::DialogueZoomPolicy::Reduced, config::DialogueZoomPolicy::Disabled})
            for (bool gameplay : {false, true})
                for (int scenario : {13, 14, 15, 16, 17}) {
                    try { CheckContextualEpisode(mode, policy, gameplay, scenario); }
                    catch (const std::exception& error) {
                        ++t8Failures;
                        std::cerr << "T8 FAIL mode=" << static_cast<unsigned>(mode) << " policy="
                            << static_cast<unsigned>(policy) << " gameplay=" << gameplay
                            << " scenario=" << scenario << ": " << error.what() << '\n';
                        ResetAllRuntimeResources();
                        std::destroy_at(&g_cameraLifecycle); std::construct_at(&g_cameraLifecycle);
                    }
                }
    std::cout << "T8 cases=120 failures=" << t8Failures << '\n';
    failures += t8Failures;
    std::cout << "dialogue gameplay independence failures=" << failures << '\n';
    return failures ? 1 : 0;
}
