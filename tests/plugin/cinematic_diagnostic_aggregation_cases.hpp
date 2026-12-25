// Actual production adapter and native file sink, with synthetic camera inputs.
void DiagnosticAggregation()
{
    Memory source, a, b, foreign;
    Setup(source);
    PostExitBlendObservationCases();
    g_runtimeCinematicPolicy = config::CinematicAspectPolicy::Auto;
    g_runtimeCinematicFovMode = config::CinematicFovMode::GameplayHorPlus;
    constexpr float baseline = 95.1311f;
    source.Put(kCameraWorldFovOffset, baseline);
    for (unsigned i = 0; i < 3; ++i) {
        auto writer = Context(source, a, baseline);
        Writer(writer);
    }
    auto enter = Context(source, a, 90.0f);
    TraceCinematicEnter(enter);
    ApplyCinematicAspectStore(enter);
    const auto target = g_cinematicTransformedFov.load();

    const auto path = std::filesystem::current_path() / "build-artifacts" / "tests" /
        ("diagnostic-aggregation-" + std::to_string(GetCurrentProcessId()) + ".log");
    auto fileSink = std::make_shared<platform::win32::NativeLogSink>(path.c_str());
    g_logger->sinks().push_back(fileSink);
    const auto logStart = observedLogs.size();
    for (unsigned i = 0; i < 10000; ++i) {
        auto writer = Context(source, i % 2 ? b : a,
            baseline + static_cast<float>(i % 7) * 0.00001f);
        const auto before = writer;
        Writer(writer);
        Near(writer.xmm0.f32[0], target, "RBX aggregation altered actual correction");
        UnchangedContext(before, writer, true);
    }
    const auto count = [&](std::string_view marker) {
        return std::count_if(observedLogs.begin() + logStart, observedLogs.end(),
            [&](const auto& line) { return line.find(marker) != std::string::npos; });
    };
    Check(count("change_kind=RbxOnlyChanged") == 0,
        "Repeated output transitions still generated individual identity records");
    Check(count("HORPLUS_CINEMATIC_WRITER") <= 8 &&
        count("CINEMATIC_ASSOCIATION_WRITER_STATE") <= 4,
        "Output cycling/numeric samples flooded full diagnostic records");
    if (!diagnosticMode) Check(count("HORPLUS_CINEMATIC_WRITER") == 0 &&
        count("CINEMATIC_ASSOCIATION_WRITER_STATE") == 0,
        "Disabled diagnostics emitted cinematic samples");

    std::cout << "diagnostic_aggregation steady_callbacks=10000 writer_state_records="
        << count("CINEMATIC_ASSOCIATION_WRITER_STATE") << " before_after_records="
        << count("HORPLUS_CINEMATIC_WRITER") << '\n';

    // Source change must publish the old source's aggregate and remain visible.
    foreign.Put(kAspectOffset, fixtureViewport);
    foreign.Put(kFlagsOffset, std::uint8_t{5});
    auto unrelated = Context(foreign, a, baseline);
    Writer(unrelated);
    Near(unrelated.xmm0.f32[0], baseline, "Foreign writer gained correction");
    if (diagnosticMode) {
        Check(count("CAMERA_WRITER_IDENTITY_CHANGED") >= 1,
            "Source identity change was lost");
        Check(std::any_of(observedLogs.begin()+logStart, observedLogs.end(), [](const auto& line) {
            return line.find("output_transitions=9999 samples=10000") != std::string::npos;
        }), "Source boundary lost exact aggregated counts");
    }

    auto conflict = Context(foreign, a, baseline);
    ApplyCinematicAspectStore(conflict);
    auto rejected = Context(source, a, baseline);
    Writer(rejected);
    Near(rejected.xmm0.f32[0], baseline, "Conflict failed to preserve native output");
    if (diagnosticMode) Check(count("association_conflict=1") >= 1,
        "Ownership conflict was suppressed");

    // Exercise the actual diagnostic emission boundary with an exact Apply/Skip
    // change much smaller than either historical numeric logging threshold.
    if (diagnosticMode) {
        auto guard = g_cameraCorrectionGate.Acquire();
        const auto association = g_cinematicWriterAssociation.Read();
        const auto emit = [&](bool applied) {
            return LogCinematicDiagnosticWriterState(association,
                CoordinatorState::CinematicActive, source.Address(), a.Address(),
                90.0f, true, 90.0f, applied ? std::nextafter(90.0f, 100.0f) : 90.0f,
                cinematics::CinematicWriterAction::RetainTransformedTarget,
                true, false, false, applied);
        };
        Check(emit(true) && emit(false), "Tiny Apply-to-Skip decision was suppressed");
        Check(!emit(false), "Repeated identical decision emitted a full record");
    }

    auto exit = Context(source, a, baseline);
    TraceCinematicExit(exit);
    if (diagnosticMode) Check(count("CAMERA_WRITER_SUMMARY reason=cinematic_exit") >= 1,
        "EXIT failed to publish diagnostic tail");
    const auto afterExitSummaries = count("CAMERA_WRITER_SUMMARY");
    { auto guard = g_cameraCorrectionGate.Acquire(); FlushWriterDiagnosticSummary("empty"); }
    Check(count("CAMERA_WRITER_SUMMARY") == afterExitSummaries, "Empty flush duplicated summary");

    enter = Context(source, a, 90.0f);
    TraceCinematicEnter(enter); ApplyCinematicAspectStore(enter);
    auto writer = Context(source, a, baseline); Writer(writer);
    // A duplicate ENTER while already Active is rejected by the production
    // lifecycle. Exercise a real new generation after validated EXIT recovery,
    // leaving an output-only Gameplay aggregate for ENTER to publish.
    exit = Context(source, a, baseline); TraceCinematicExit(exit);
    writer = Context(source, a, baseline); Writer(writer);
    Check(g_coordinator == CoordinatorState::Gameplay, "Fixture did not recover before next ENTER");
    writer = Context(source, b, baseline); Writer(writer);
    enter = Context(source, a, 90.0f);
    TraceCinematicEnter(enter); ApplyCinematicAspectStore(enter);
    if (diagnosticMode) Check(count("CAMERA_WRITER_SUMMARY reason=superseded_by_accepted_generation") >= 1,
        "New generation failed to publish prior aggregate");
    writer = Context(source, a, baseline); Writer(writer);
    g_runtime.postExitBlendEnterReturn = 0x1005;
    g_runtime.postExitBlendExitReturn = 0x2005;
    g_runtime.postExitBlendEnterRelocatedReturn = 0x3005;
    g_runtime.postExitBlendExitRelocatedReturn = 0x4005;
    ResetAllRuntimeResources();
    Check(!g_runtime.postExitBlendEnterReturn && !g_runtime.postExitBlendExitReturn &&
        !g_runtime.postExitBlendEnterRelocatedReturn && !g_runtime.postExitBlendExitRelocatedReturn,
        "Actual runtime cleanup retained stale native/relocated CALL mappings");
    if (diagnosticMode) Check(count("CAMERA_WRITER_SUMMARY reason=runtime_reset") >= 1,
        "Controlled runtime cleanup failed to publish tail");
    else Check(count("CAMERA_WRITER_SUMMARY") == 0, "OFF aggregation emitted summaries");

    g_logger->sinks().pop_back();
    Check(fileSink->StopForTesting(3000), "Diagnostic file worker did not stop");
    fileSink.reset();
    std::ifstream recorded(path, std::ios::binary);
    std::size_t lines = 0; std::string line;
    while (std::getline(recorded, line)) ++lines;
    recorded.close();
    Check(lines < 200, "10000 alternating outputs generated unbounded real file records");
    std::cout << "diagnostic_aggregation callbacks=10000 file_lines=" << lines
        << " bytes=" << std::filesystem::file_size(path) << '\n';
    std::filesystem::remove(path);
    if (diagnosticMode) {
        const auto begin = observedLogs.size();
        Check(CreateWorkerStopEvent(), "camera log worker stop event");
        for (std::uint64_t i = 1; i <= 100; ++i) {
            diagnostics::CameraStateWriterEvent event{};
            event.kind = static_cast<std::uint8_t>(
                diagnostics::CameraStateWriterEventKind::PostProcess);
            event.writerTransactionId = i;
            event.observationUnixMilliseconds = 1000 + i;
            event.receiver = 0x1000;
            event.inputFov = 90.0f;
            event.actualAfterValid = event.postProcessOutputValid = true;
            event.postProcessInputValid = true;
            event.postStoreStatus = static_cast<std::uint8_t>(
                diagnostics::CameraStatePostStoreStatus::MatchedAtCorrelatedSite);
            Check(g_runtime.cameraStateWriterLog.TryPush(event),
                "camera log aggregation fixture queue");
        }
        g_workers.SignalStop();
        Check(CameraStateWriterLogLoop(nullptr) == 0,
            "camera log aggregation worker");
        Check(g_workers.StopAndJoin(), "camera log aggregation cleanup");
        const auto countFrom = [&](std::string_view marker) {
            return std::count_if(observedLogs.begin() + begin, observedLogs.end(),
                [&](const auto& line) { return line.find(marker) != std::string::npos; });
        };
        Check(countFrom("CAMERA_STATE_DIAGNOSTIC event=POST_PROCESS") == 1,
            "identical samples repeated the full camera payload");
        Check(countFrom("CAMERA_STATE_DIAGNOSTIC_REPEAT") == 1 &&
            std::any_of(observedLogs.begin() + begin, observedLogs.end(), [](const auto& line) {
                return line.find("count=100 new_repeats=99") != std::string::npos &&
                    line.find("firstWriterTransactionId=1") != std::string::npos &&
                    line.find("lastWriterTransactionId=100") != std::string::npos &&
                    line.find("firstUtc=1970-01-01T00:00:01.001Z") != std::string::npos &&
                    line.find("lastUtc=1970-01-01T00:00:01.100Z") != std::string::npos;
            }), "camera repeat lost its count or transaction range");
        const auto interleavedStart = observedLogs.size();
        Check(CreateWorkerStopEvent(), "interleaved worker stop event");
        diagnostics::CameraStateWriterEvent event{};
        event.kind = static_cast<std::uint8_t>(diagnostics::CameraStateWriterEventKind::PostProcess);
        event.receiver = 0x1000;
        event.actualAfterValid = event.postProcessOutputValid = true;
        event.postProcessInputValid = true;
        event.postStoreStatus = static_cast<std::uint8_t>(
            diagnostics::CameraStatePostStoreStatus::MatchedAtCorrelatedSite);
        for (std::uint64_t i = 0; i < 12; ++i) {
            event.writerTransactionId = 200 + i;
            event.observationUnixMilliseconds = 2000 + i;
            event.outputObject = 0x2000 + 0x1000 * (i % 3);
            event.fovFieldAddress = event.outputObject + 0x30;
            Check(g_runtime.cameraStateWriterLog.TryPush(event), "interleaved writer log input");
        }
        event.writerTransactionId = 212;
        event.postStoreStatus = static_cast<std::uint8_t>(
            diagnostics::CameraStatePostStoreStatus::DifferentAtCorrelatedSite);
        Check(g_runtime.cameraStateWriterLog.TryPush(event), "mismatch writer log input");
        event.writerTransactionId = 213;
        event.kind = static_cast<std::uint8_t>(
            diagnostics::CameraStateWriterEventKind::PostProcessUnavailable);
        Check(g_runtime.cameraStateWriterLog.TryPush(event), "unavailable writer log input");
        event.kind = static_cast<std::uint8_t>(diagnostics::CameraStateWriterEventKind::PostProcess);
        event.postStoreStatus = static_cast<std::uint8_t>(
            diagnostics::CameraStatePostStoreStatus::MatchedAtCorrelatedSite);
        event.postProcessOutputFov = 1.0f;
        for (std::uint64_t id = 214; id <= 215; ++id) {
            event.writerTransactionId = id;
            Check(g_runtime.cameraStateWriterLog.TryPush(event), "discrepant readback log input");
        }
        g_workers.SignalStop();
        Check(CameraStateWriterLogLoop(nullptr) == 0 && g_workers.StopAndJoin(),
            "interleaved writer log worker cleanup");
        const auto firstInterleaved = observedLogs.begin() + interleavedStart;
        const auto repeats = std::count_if(firstInterleaved, observedLogs.end(),
            [](const auto& line) { return line.find("count=4 new_repeats=3 coverage=interleaved") !=
                std::string::npos; });
        Check(repeats == 3 && std::any_of(firstInterleaved, observedLogs.end(), [](const auto& line) {
            return line.find("writerTransactionId=212 ") != std::string::npos &&
                line.find("postStoreStatus=DifferentAtCorrelatedSite") != std::string::npos;
        }) && std::any_of(firstInterleaved, observedLogs.end(), [](const auto& line) {
            return line.find("event=POST_PROCESS_UNAVAILABLE event_sequence=") != std::string::npos &&
                line.find("writerTransactionId=213 ") != std::string::npos;
        }) && std::count_if(firstInterleaved, observedLogs.end(), [](const auto& line) {
            return line.find("event=POST_PROCESS event_sequence=") != std::string::npos &&
                (line.find("writerTransactionId=214 ") != std::string::npos ||
                 line.find("writerTransactionId=215 ") != std::string::npos);
        }) == 2, "Worker lost interleaved checkpoints or full error records");
        const auto anomalyStart = observedLogs.size();
        Check(CreateWorkerStopEvent(), "camera anomaly worker stop event");
        g_runtime.cameraStateWriterReadbackMismatches.fetch_add(1);
        Check(g_workers.Start(CameraStateWriterLogLoop), "camera anomaly worker start");
        Sleep(200);
        Check(g_workers.StopAndJoin(), "camera anomaly worker cleanup");
        Check(std::any_of(observedLogs.begin() + anomalyStart, observedLogs.end(),
            [](const auto& line) {
                return line.find("CAMERA_STATE_DIAGNOSTIC_ANOMALY readbackMismatches=") !=
                    std::string::npos;
            }), "camera anomaly was not reported before the ten-second summary");
    }
}
