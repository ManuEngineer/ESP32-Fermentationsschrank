#include <unity.h>

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>
#include <variant>

#include "authentication_records.hpp"
#include "configuration_bootstrap_store.hpp"
#include "device_platform.hpp"
#include "fermentation_application.hpp"
#include "fermentation_ui_text.hpp"
#include "mock_time_zone_resolver.hpp"
#include "mock_network_lifecycle.hpp"
#include "mock_secure_random_source.hpp"
#include "run_persistence_codec.hpp"
#include "run_persistence_coordinator.hpp"
#include "simulated_persistent_state_store.hpp"
#include "standard_program_catalog.hpp"
#include "state_store_key.hpp"
#include "virtual_time_source.hpp"

#include "../../main/fermentation_ui_press_dispatcher.hpp"

namespace fermentation {

class FermentationApplicationTestAccess {
   public:
    // A manual run needs the technical run limits of a commissioning-released
    // owner (O5, #172 S9) that does not exist, so the public entries refuse
    // it. This reaches the private body behind that guard to keep the
    // downstream owner path (confirm, persist, replay) covered.
    static FermentationApplicationRequestResult prepareStartManualTimedBody(
        FermentationApplication& application,
        const FermentationUiCommandContext& context,
        const ManualTimedRunValues& values) {
        return application.prepareStartManualTimedUnguarded(context, values);
    }

    static RunCommandState& runtimeState(FermentationApplication& application) {
        return *application.runtimeRunState_;
    }

    static RunPersistenceCoordinator& runPersistenceCoordinator(
        FermentationApplication& application) {
        return *application.runPersistenceCoordinator_;
    }

    static ApplicationCallSerializer::Guard enter(
        FermentationApplication& application) {
        return application.applicationCallSerializer_.enter();
    }

    // Issue #188 A: entry-predicate states for the local service area.
    static void setActiveManualRun(FermentationApplication& application,
                                   bool active) {
        TEST_ASSERT_NOT_NULL(application.runtimeRunState_.get());
        if (active) {
            application.runtimeRunState_->activeManualRun = ManualRunPlan{};
        } else {
            application.runtimeRunState_->activeManualRun.reset();
        }
    }

    static void requireService(FermentationApplication& application) {
        const auto guard = application.applicationCallSerializer_.enter();
        application.requireService(FaultCode::None);
    }

    static void setRecoveryDisposition(
        FermentationApplication& application,
        std::optional<RecoveryDisposition> disposition) {
        const auto guard = application.applicationCallSerializer_.enter();
        application.recoveryDisposition_ = disposition;
    }

    // Replaces the authentication domain within the same epoch, as the
    // runtime re-initialisation after a reset handoff does.
    static void reinitializeAuthentication(
        FermentationApplication& application) {
        const auto guard = application.applicationCallSerializer_.enter();
        application.initializeAuthentication(*application.stateStore_);
    }
};

}  // namespace fermentation

namespace {

using namespace fermentation;
using namespace fermentation::main_ui;

device_platform::StateStoreKey persistenceKey(const char* name) {
    const auto created = device_platform::StateStoreKey::create(name);
    TEST_ASSERT_TRUE(created.key.has_value());
    return *created.key;
}

device_platform::StateStoreReadResult readHead(
    device_platform_test_support::SimulatedPersistentStateStore& store) {
    return store.read(persistenceKey("rh0"), 8240U);
}

void assertSameHead(const device_platform::StateStoreReadResult& expected,
                    const device_platform::StateStoreReadResult& actual) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected.status),
                          static_cast<int>(actual.status));
    TEST_ASSERT_EQUAL_STRING(expected.value.c_str(), actual.value.c_str());
}

void installMessage(FermentationApplication& application, std::uint32_t id) {
    auto& state = FermentationApplicationTestAccess::runtimeState(application);
    state.messageCount = 1U;
    state.messageRevision = 0U;
    state.messages[0] = RuntimeMessage{};
    state.messages[0].id = id;
}

FermentationApplicationRequestResult prepareConfirmedMessage(
    FermentationApplication& application, std::uint32_t messageId, bool mute) {
    const auto snapshot = application.uiSnapshot();
    FermentationUiCommandContext context;
    context.expected = snapshot.revisions;
    context.monotonicMillis = 10U;
    const FermentationUiEnvelopePayload payload =
        mute ? FermentationUiEnvelopePayload{FermentationUiMuteMessageIntent{
                   messageId}}
             : FermentationUiEnvelopePayload{
                   FermentationUiAcknowledgeMessageIntent{messageId}};
    const auto prepared = application.prepareEnvelope(context, payload);
    TEST_ASSERT_TRUE(prepared.request.has_value());
    const auto confirmed = application.confirmPrepared(prepared);
    TEST_ASSERT_TRUE(confirmed.request.has_value());
    return confirmed;
}

void assertCommandStatus(const FermentationUiCommandResult& result,
                         CommandStatus expected,
                         FermentationUiCommandPhase phase) {
    TEST_ASSERT_TRUE(std::holds_alternative<CommandStatus>(result.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(expected),
        static_cast<int>(std::get<CommandStatus>(result.detail)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(phase),
                          static_cast<int>(result.phase));
}

// Matches the existing test_renderer_boundary.cpp/test_local_touch_ui.cpp
// bottom-slot coordinate convention (index*80 + 20, y=220).
std::uint16_t bottomX(std::uint8_t index) {
    return static_cast<std::uint16_t>(index * 80U + 20U);
}
constexpr std::uint16_t kBottomY = 220U;

class MockHttpServerLifecycle final
    : public device_platform::IHttpServerLifecycle {
   public:
    [[nodiscard]] bool start(device_platform::IHttpRouteSink&) override {
        running_ = true;
        return true;
    }
    [[nodiscard]] bool stop() override {
        ++stopCalls;
        running_ = false;
        return true;
    }
    [[nodiscard]] bool running() const override { return running_; }

    std::size_t stopCalls{0U};

   private:
    bool running_{false};
};

class TestKdf final : public IAuthenticationKdf {
   public:
    bool derive(
        const std::string& secret, const AuthVerifier& parameters,
        std::array<std::uint8_t, kAuthenticationVerifierBytes>& out) override {
        ++calls;
        if (onDerive) {
            onDerive();
        }
        std::uint32_t state = 2166136261U;
        for (const auto byte : secret) {
            state = (state ^ static_cast<std::uint8_t>(byte)) * 16777619U;
        }
        for (const auto byte : parameters.salt) {
            state = (state ^ byte) * 16777619U;
        }
        for (auto& byte : out) {
            state = state * 1664525U + 1013904223U;
            byte = static_cast<std::uint8_t>(state >> 24U);
        }
        return true;
    }

    unsigned calls{0U};
    // Runs inside the slow KDF window (test-local hook, Issue #188 A).
    std::function<void()> onDerive;
};

// Application with the authentication stack, so the web first-time setup can
// be released from the local UI.
struct WebAccessFixture {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource timeSource;
    device_platform_test_support::MockNetworkLifecycle network;
    device_platform_test_support::MockSecureRandomSource randomSource;
    MockHttpServerLifecycle http;
    TestKdf kdf;
    FermentationApplication application;

    WebAccessFixture() {
        TEST_ASSERT_TRUE(platform.begin({true}));
        TEST_ASSERT_TRUE(application.begin(platform, store, timeZoneResolver,
                                           timeSource, network, http,
                                           randomSource, kdf));
    }
};

struct AppFixture {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    FermentationApplication application;

    AppFixture() {
        TEST_ASSERT_TRUE(platform.begin({true}));
        TEST_ASSERT_TRUE(application.begin(platform, store, timeZoneResolver));
    }
};

ManualTimedRunValues validManualTimedValues() {
    ManualTimedRunValues values;
    values.targetTemperatureCelsius = 30.0;
    values.durationMinutes = 60U;
    values.qualificationBandCelsius = 0.5;
    values.qualificationDurationMinutes = 10U;
    values.maximumTargetReachMinutes = 180U;
    return values;
}

CrossRolePlausibilityContext validOwningEvidence() {
    CrossRolePlausibilityContext evidence;
    evidence.air.fromQualityPipeline = true;
    evidence.cooling.fromQualityPipeline = true;
    evidence.product.fromQualityPipeline = true;
    evidence.air.quality = device_platform::SensorQuality::Valid;
    evidence.cooling.quality = device_platform::SensorQuality::Valid;
    evidence.product.quality = device_platform::SensorQuality::Valid;
    return evidence;
}

struct OwningAppFixture {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource timeSource;
    FermentationApplication application;

    OwningAppFixture() {
        TEST_ASSERT_TRUE(platform.begin({true}));
        timeSource.setUnixTimeSeconds(1'700'000'000LL);
        TEST_ASSERT_TRUE(
            application.begin(platform, store, timeZoneResolver, timeSource));
        application.publishOwningRuntimeEvidence(validOwningEvidence());
    }
};

// WaitingForProduct reached through the application's own persistence
// coordinator and runtime state (the same real decisions the production
// loop would take): a preheat program is started, qualification is tracked
// and completed.  The product-insertion owner under test is not involved.
RunCheckpointTime waitingFixtureTime(const std::uint64_t monotonicMillis) {
    return {monotonicMillis, 1'700'000'000LL + static_cast<std::int64_t>(
                                                   monotonicMillis / 1'000U)};
}

ProgramDocument preheatProgramDocument() {
    auto document = FactoryProgramCatalog::find("water-kefir");
    TEST_ASSERT_TRUE(document.has_value());
    auto& program = document->program;
    program.preheat = true;
    program.maximumProductWaitMinutes = 30U;
    program.productSensorFailure.fallbackDelaySeconds = 30U;
    program.fermentationStages.front().targetTemperatureCelsius = 38.0;
    program.fermentationStages.front().durationMinutes = 120U;
    program.targetQualification.bandCelsius = 0.5;
    program.targetQualification.durationMinutes = 10U;
    program.maximumTargetReachMinutes = 180U;
    TEST_ASSERT_TRUE(validateProgram(*document).valid());
    return *document;
}

void driveToWaitingForProduct(FermentationApplication& application) {
    auto& state = FermentationApplicationTestAccess::runtimeState(application);
    auto& coordinator =
        FermentationApplicationTestAccess::runPersistenceCoordinator(
            application);
    state.processState.state = ProcessState::Standby;
    ProgramStartRequest request;
    request.envelope = {1U,
                        CommandSource::LocalDisplay,
                        100U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.runId = "persisted-run";
    request.program = preheatProgramDocument();
    request.sourceProgramRevision = RunProgramSourceRevision{1U};
    request.sensorMode = RunSensorMode::Product;
    request.safetyAllowsStart = true;
    request.airSensorValid = true;
    request.coolingSensorValid = true;
    request.productSensorValid = true;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             decideProgramStart(state, request),
                                             waitingFixtureTime(100U))
                             .status));
    const auto tracking = decideProcessTransition(
        state.processState, &*state.processRunSnapshot,
        ProcessSignals{QualificationProgress::InBand, false, false},
        TransitionRequest{}, 100U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, tracking, waitingFixtureTime(100U))
                .status));
    const auto waiting = decideProcessTransition(
        state.processState, &*state.processRunSnapshot,
        ProcessSignals{QualificationProgress::Complete, false, false},
        TransitionRequest{}, 600100U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, waiting, waitingFixtureTime(600100U))
                .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(state.processState.state));
}

FermentationUiCommandContext productInsertedContext(
    const FermentationApplication& application, const std::uint64_t now) {
    FermentationUiCommandContext context;
    context.surface = device_platform::UiSurface::LocalDisplay;
    context.monotonicMillis = now;
    context.expected = application.uiSnapshot().revisions;
    return context;
}

ProcessState runtimeProcessState(FermentationApplication& application) {
    return FermentationApplicationTestAccess::runtimeState(application)
        .processState.state;
}

void assertAppliedOwningResult(const WorkspacePressDispatchResult& result) {
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(result.outcome));
    TEST_ASSERT_TRUE(result.commandResult.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(result.commandResult->phase));
    TEST_ASSERT_TRUE(std::holds_alternative<RunPersistenceResultStatus>(
        result.commandResult->detail));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(std::get<RunPersistenceResultStatus>(
                              result.commandResult->detail)));
}

FermentationApplicationRequestResult prepareManualRunBody(
    OwningAppFixture& fixture) {
    FermentationUiCommandContext context;
    context.expected = fixture.application.uiSnapshot().revisions;
    context.monotonicMillis = fixture.timeSource.monotonicMillis();
    return FermentationApplicationTestAccess::prepareStartManualTimedBody(
        fixture.application, context, validManualTimedValues());
}

FermentationUiCommandResult startManualRunViaOwnerBody(
    OwningAppFixture& fixture) {
    const auto prepared = prepareManualRunBody(fixture);
    TEST_ASSERT_TRUE(prepared.request.has_value());
    const auto confirmed = fixture.application.confirmPrepared(prepared);
    TEST_ASSERT_TRUE(confirmed.request.has_value());
    return fixture.application.applyConfirmedPrepared(*confirmed.request);
}

void assertAppliedCommandResult(const FermentationUiCommandResult& result) {
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(result.phase));
    TEST_ASSERT_TRUE(
        std::holds_alternative<RunPersistenceResultStatus>(result.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(result.detail)));
}

void test_dispatch_no_typed_payload_is_reported_as_such() {
    AppFixture fixture;
    FermentationUiWorkspacePress press;
    const auto result =
        dispatchWorkspacePress(fixture.application, {}, press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
        static_cast<int>(result.outcome));
    TEST_ASSERT_FALSE(result.prepareStatus.has_value());
    TEST_ASSERT_FALSE(result.confirmStatus.has_value());
    TEST_ASSERT_FALSE(result.resumeFallbackStatus.has_value());
}

// S1: choosing a program row is pure navigation. It yields no typed payload,
// so the dispatcher reaches neither an envelope nor an owning application path
// for the start or the management intent.
void test_dispatch_program_row_selection_yields_no_typed_payload() {
    AppFixture fixture;
    auto catalog = makeFactoryProgramCatalog();
    FermentationUiSnapshot snapshot;
    snapshot.home.mode = FermentationHomeMode::Standby;
    for (const auto intent :
         {FermentationUiWorkspaceSlotAction::NavigateProgramList,
          FermentationUiWorkspaceSlotAction::NavigateProgramManagement}) {
        FermentationTouchWorkspace workspace;
        const auto home = workspace.view(snapshot, &catalog);
        const std::size_t slotIndex = home.slotActions[0] == intent ? 0U : 1U;
        TEST_ASSERT_EQUAL_INT(static_cast<int>(intent),
                              static_cast<int>(home.slotActions[slotIndex]));
        TEST_ASSERT_TRUE(
            workspace
                .press(snapshot,
                       {device_platform::DeviceUiTargetKind::BottomSlot,
                        static_cast<std::uint8_t>(slotIndex)},
                       &catalog)
                .navigated);
        const auto press = workspace.press(
            snapshot,
            {device_platform::DeviceUiTargetKind::ContentCell, 0U, 0U, 0U},
            &catalog);
        TEST_ASSERT_TRUE(press.navigated);
        const auto result =
            dispatchWorkspacePress(fixture.application, snapshot, press, 1000U);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
            static_cast<int>(result.outcome));
        TEST_ASSERT_FALSE(result.commandResult.has_value());
        TEST_ASSERT_FALSE(result.prepareStatus.has_value());
    }
}

void test_dispatch_action_reaches_prepare_and_confirm() {
    AppFixture fixture;
    FermentationUiWorkspacePress press;
    FermentationUiStopRunIntent stopIntent;
    stopIntent.option = StopOption::AbortAndTurnOff;
    press.action = FermentationUiEnvelopePayload{stopIntent};
    FermentationUiSnapshot snapshot;
    snapshot.revisions.expectedStateSequence = 0U;

    const auto result =
        dispatchWorkspacePress(fixture.application, snapshot, press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::DecisionOnly),
        static_cast<int>(result.outcome));
    TEST_ASSERT_TRUE(result.prepareStatus.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationApplicationRequestStatus::Prepared),
        static_cast<int>(*result.prepareStatus));
    // confirmPrepared() is genuinely reached (proving both prepare AND
    // confirm are wired): stopping needs no sensor evidence, so the existing
    // application logic confirms it and forwards that real outcome untouched.
    TEST_ASSERT_TRUE(result.confirmStatus.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationApplicationRequestStatus::Prepared),
        static_cast<int>(*result.confirmStatus));
}

void test_dispatch_resume_fallback_is_forwarded_unmodified() {
    AppFixture fixture;
    FermentationUiWorkspacePress press;
    // The workspace always produces confirmed=false for a fresh
    // resume-fallback press (see FermentationTouchWorkspace); the
    // dispatcher must forward it exactly, not invent confirmation.
    press.resumeFallback = FermentationUiResumeFallbackCommand{{}, false};

    const auto result =
        dispatchWorkspacePress(fixture.application, {}, press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::DecisionOnly),
        static_cast<int>(result.outcome));
    TEST_ASSERT_FALSE(result.prepareStatus.has_value());
    TEST_ASSERT_TRUE(result.resumeFallbackStatus.has_value());
    // No recovery is pending in this fresh application: the existing
    // resumeFallback() path itself rejects with NotInitialized
    // (pendingFallbackResume_ == nullptr), not a status this dispatcher
    // invents.
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotInitialized),
        static_cast<int>(*result.resumeFallbackStatus));
}

void test_prepared_request_has_no_owning_mutation_before_handoff() {
    OwningAppFixture fixture;
    const auto before = fixture.application.uiSnapshot();
    FermentationUiCommandContext context;
    context.expected = before.revisions;
    context.monotonicMillis = fixture.timeSource.monotonicMillis();
    const auto prepared = prepareManualRunBody(fixture);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationApplicationRequestStatus::Prepared),
        static_cast<int>(prepared.status));
    TEST_ASSERT_TRUE(prepared.request.has_value());
    TEST_ASSERT_FALSE(prepared.request->commandEnvelope().confirmed);

    const auto after = fixture.application.uiSnapshot();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Standby),
                          static_cast<int>(after.home.mode));
    TEST_ASSERT_EQUAL_UINT32(before.revisions.expectedStateSequence,
                             after.revisions.expectedStateSequence);
}

void test_confirmed_manual_start_reaches_existing_owning_persist_path() {
    OwningAppFixture fixture;
    assertAppliedCommandResult(startManualRunViaOwnerBody(fixture));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationHomeMode::ActiveRun),
        static_cast<int>(fixture.application.uiSnapshot().home.mode));
}

void test_confirmed_start_reuses_prepared_envelope_monotonic_time() {
    OwningAppFixture fixture;
    const auto prepared = prepareManualRunBody(fixture);
    TEST_ASSERT_TRUE(prepared.request.has_value());
    const auto envelopeMonotonicMillis =
        prepared.request->commandEnvelope().monotonicMillis;
    const auto confirmed = fixture.application.confirmPrepared(prepared);
    TEST_ASSERT_TRUE(confirmed.request.has_value());

    fixture.timeSource.advanceMonotonicMillis(5U);
    const auto applied =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(applied.phase));
    TEST_ASSERT_TRUE(
        std::holds_alternative<RunPersistenceResultStatus>(applied.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(applied.detail)));

    const auto headRead = readHead(fixture.store);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(headRead.status));
    const auto head = decodeRunPersistenceHead(
        headRead.value, device_platform::StorageEpoch(1U));
    TEST_ASSERT_TRUE(head.has_value());
    const auto recordName = head->current.slot == 0U ? "rc0" : "rc1";
    const auto recordRead =
        fixture.store.read(persistenceKey(recordName), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(recordRead.status));
    const auto record = decodeRunPersistenceRecord(
        recordRead.value, device_platform::StorageEpoch(1U));
    TEST_ASSERT_TRUE(record.has_value());
    TEST_ASSERT_EQUAL_UINT64(envelopeMonotonicMillis,
                             record->snapshot.checkpointMonotonicMillis);
}

void test_confirmed_stop_reaches_existing_owning_persist_path() {
    OwningAppFixture fixture;
    assertAppliedCommandResult(startManualRunViaOwnerBody(fixture));

    fixture.timeSource.advanceMonotonicMillis(1U);
    FermentationUiWorkspacePress stop;
    FermentationUiStopRunIntent stopIntent;
    stopIntent.option = StopOption::AbortAndTurnOff;
    stop.action = FermentationUiEnvelopePayload{stopIntent};
    const auto stopped = dispatchWorkspacePress(
        fixture.application, fixture.application.uiSnapshot(), stop,
        fixture.timeSource.monotonicMillis());
    assertAppliedOwningResult(stopped);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationHomeMode::Standby),
        static_cast<int>(fixture.application.uiSnapshot().home.mode));
}

void test_revalidation_failure_does_not_enter_owning_path() {
    OwningAppFixture fixture;
    const auto prepared = prepareManualRunBody(fixture);
    TEST_ASSERT_TRUE(prepared.request.has_value());

    fixture.application.publishOwningRuntimeEvidence(
        CrossRolePlausibilityContext{});
    const auto rejected = fixture.application.confirmPrepared(prepared);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationApplicationRequestStatus::Unavailable),
        static_cast<int>(rejected.status));
    TEST_ASSERT_FALSE(rejected.request.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationHomeMode::Standby),
        static_cast<int>(fixture.application.uiSnapshot().home.mode));
}

void test_duplicate_confirmed_request_preserves_owner_idempotency() {
    OwningAppFixture fixture;
    const auto prepared = prepareManualRunBody(fixture);
    const auto confirmed = fixture.application.confirmPrepared(prepared);
    TEST_ASSERT_TRUE(confirmed.request.has_value());
    const auto commandId = confirmed.request->commandId();

    const auto first =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(first.phase));
    TEST_ASSERT_TRUE(
        std::holds_alternative<RunPersistenceResultStatus>(first.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(first.detail)));
    TEST_ASSERT_EQUAL_UINT64(commandId, confirmed.request->commandId());

    const auto replay =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::DecisionOnly),
        static_cast<int>(replay.phase));
    TEST_ASSERT_TRUE(std::holds_alternative<CommandStatus>(replay.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(CommandStatus::AlreadyProcessed),
        static_cast<int>(std::get<CommandStatus>(replay.detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationHomeMode::ActiveRun),
        static_cast<int>(fixture.application.uiSnapshot().home.mode));
}

void test_acknowledge_message_is_ram_owned_and_persistence_ineligible() {
    OwningAppFixture fixture;
    installMessage(fixture.application, 7U);
    const auto confirmed =
        prepareConfirmedMessage(fixture.application, 7U, false);
    const auto headBefore = readHead(fixture.store);

    CommandDecision decision;
    const auto decisionResult = FermentationUiCommandBridge::decidePrepared(
        FermentationApplicationTestAccess::runtimeState(fixture.application),
        *confirmed.request, std::nullopt, &decision);
    assertCommandStatus(decisionResult, CommandStatus::Proposed,
                        FermentationUiCommandPhase::DecisionOnly);
    const auto persistenceResult =
        FermentationApplicationTestAccess::runPersistenceCoordinator(
            fixture.application)
            .persistCommand(
                FermentationApplicationTestAccess::runtimeState(
                    fixture.application),
                decision,
                RunCheckpointTime{
                    confirmed.request->commandEnvelope().monotonicMillis,
                    1'700'000'000LL});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(persistenceResult.status));
    TEST_ASSERT_FALSE(
        FermentationApplicationTestAccess::runtimeState(fixture.application)
            .messages[0]
            .acknowledged);

    const auto applied =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    assertCommandStatus(applied, CommandStatus::Applied,
                        FermentationUiCommandPhase::OwningOutcome);
    TEST_ASSERT_TRUE(
        FermentationApplicationTestAccess::runtimeState(fixture.application)
            .messages[0]
            .acknowledged);
    assertSameHead(headBefore, readHead(fixture.store));

    const auto replay =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    assertCommandStatus(replay, CommandStatus::AlreadyProcessed,
                        FermentationUiCommandPhase::DecisionOnly);
    assertSameHead(headBefore, readHead(fixture.store));
}

void test_mute_message_is_ram_owned_and_persistence_ineligible() {
    OwningAppFixture fixture;
    installMessage(fixture.application, 8U);
    const auto confirmed =
        prepareConfirmedMessage(fixture.application, 8U, true);
    const auto headBefore = readHead(fixture.store);

    CommandDecision decision;
    const auto decisionResult = FermentationUiCommandBridge::decidePrepared(
        FermentationApplicationTestAccess::runtimeState(fixture.application),
        *confirmed.request, std::nullopt, &decision);
    assertCommandStatus(decisionResult, CommandStatus::Proposed,
                        FermentationUiCommandPhase::DecisionOnly);
    const auto persistenceResult =
        FermentationApplicationTestAccess::runPersistenceCoordinator(
            fixture.application)
            .persistCommand(
                FermentationApplicationTestAccess::runtimeState(
                    fixture.application),
                decision,
                RunCheckpointTime{
                    confirmed.request->commandEnvelope().monotonicMillis,
                    1'700'000'000LL});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(persistenceResult.status));
    TEST_ASSERT_FALSE(
        FermentationApplicationTestAccess::runtimeState(fixture.application)
            .messages[0]
            .acousticMuted);

    const auto applied =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    assertCommandStatus(applied, CommandStatus::Applied,
                        FermentationUiCommandPhase::OwningOutcome);
    TEST_ASSERT_TRUE(
        FermentationApplicationTestAccess::runtimeState(fixture.application)
            .messages[0]
            .acousticMuted);
    assertSameHead(headBefore, readHead(fixture.store));

    const auto replay =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    assertCommandStatus(replay, CommandStatus::AlreadyProcessed,
                        FermentationUiCommandPhase::DecisionOnly);
    assertSameHead(headBefore, readHead(fixture.store));
}

// S2: the message selected by a physical row press reaches the unchanged
// owning acknowledge/mute path with its canonical id.
void test_selected_message_row_reaches_the_owning_acknowledge_and_mute_path() {
    OwningAppFixture fixture;
    installMessage(fixture.application, 7U);
    const auto snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_EQUAL_UINT32(
        1U, static_cast<std::uint32_t>(snapshot.messages.size()));

    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::Messages);
    const auto selected = workspace.press(
        snapshot,
        {device_platform::DeviceUiTargetKind::ContentCell, 0U, 0U, 0U});
    TEST_ASSERT_TRUE(selected.navigated);
    TEST_ASSERT_FALSE(selected.action.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationUiPage::MessageDetail),
                          static_cast<int>(workspace.page()));

    const auto acknowledge = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U});
    TEST_ASSERT_TRUE(acknowledge.action.has_value());
    const auto* intent = std::get_if<FermentationUiAcknowledgeMessageIntent>(
        &*acknowledge.action);
    TEST_ASSERT_TRUE(intent != nullptr);
    TEST_ASSERT_EQUAL_UINT32(7U, intent->messageId);

    FermentationUiCommandContext context;
    context.expected = snapshot.revisions;
    context.monotonicMillis = 10U;
    const auto prepared =
        fixture.application.prepareEnvelope(context, *acknowledge.action);
    const auto confirmed = fixture.application.confirmPrepared(prepared);
    TEST_ASSERT_TRUE(confirmed.request.has_value());
    const auto applied =
        fixture.application.applyConfirmedPrepared(*confirmed.request);
    assertCommandStatus(applied, CommandStatus::Applied,
                        FermentationUiCommandPhase::OwningOutcome);
    TEST_ASSERT_TRUE(
        FermentationApplicationTestAccess::runtimeState(fixture.application)
            .messages[0]
            .acknowledged);

    const auto mute = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 2U});
    TEST_ASSERT_TRUE(mute.action.has_value());
    const auto* muteIntent =
        std::get_if<FermentationUiMuteMessageIntent>(&*mute.action);
    TEST_ASSERT_TRUE(muteIntent != nullptr);
    TEST_ASSERT_EQUAL_UINT32(7U, muteIntent->messageId);
}

// S3: a language row press reaches the Application's configuration path
// through the bridge and the dispatcher as an owning outcome; a stale or
// absent revision is refused and the language stays unchanged.
void test_language_row_press_reaches_the_owning_configuration_commit() {
    OwningAppFixture fixture;
    const auto current = [&fixture] {
        const auto source = fixture.application.uiPresentationSource();
        TEST_ASSERT_TRUE(source.has_value());
        return source->displayLocale.value();
    };
    TEST_ASSERT_TRUE(current() != "es");
    const auto snapshot = fixture.application.uiSnapshot();

    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::HeaderLanguage);
    const auto press = workspace.press(
        snapshot,
        {device_platform::DeviceUiTargetKind::ContentCell, 0U, 2U, 0U});
    TEST_ASSERT_TRUE(press.setDisplayLanguage.has_value());
    const auto result =
        dispatchWorkspacePress(fixture.application, snapshot, press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(result.outcome));
    TEST_ASSERT_TRUE(result.commandResult.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(result.commandResult->phase));
    TEST_ASSERT_TRUE(std::holds_alternative<ConfigurationCommitStatus>(
        result.commandResult->detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(
            std::get<ConfigurationCommitStatus>(result.commandResult->detail)));
    TEST_ASSERT_EQUAL_STRING("es", current().c_str());

    // The same (now stale) snapshot revision is refused; nothing changes.
    const auto stale = workspace.press(
        snapshot,
        {device_platform::DeviceUiTargetKind::ContentCell, 0U, 1U, 0U});
    const auto refused =
        dispatchWorkspacePress(fixture.application, snapshot, stale, 1001U);
    TEST_ASSERT_TRUE(refused.commandResult.has_value());
    TEST_ASSERT_TRUE(refused.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_STRING("es", current().c_str());

    // An absent revision is refused fail-closed as well.
    auto undecidable = fixture.application.uiSnapshot();
    undecidable.revisions.expectedUserConfigurationRevision.reset();
    const auto absent = workspace.press(
        undecidable,
        {device_platform::DeviceUiTargetKind::ContentCell, 0U, 0U, 0U});
    const auto absentResult =
        dispatchWorkspacePress(fixture.application, undecidable, absent, 1002U);
    TEST_ASSERT_TRUE(absentResult.commandResult.has_value());
    TEST_ASSERT_TRUE(absentResult.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_STRING("es", current().c_str());
}

// S10: a device name commit from the keyboard reaches the Application's
// settings path through the bridge and the dispatcher as an owning outcome;
// while a run is active the Application refuses it (the UI row is only the
// display of that gate) and the touch adapter shows the refusal.
void test_device_name_commit_reaches_the_owner_and_an_active_run_refuses_it() {
    OwningAppFixture fixture;
    const auto name = [&fixture] {
        const auto source = fixture.application.uiPresentationSource();
        TEST_ASSERT_TRUE(source.has_value());
        return source->deviceName;
    };
    const auto typeNeu = [](FermentationTouchWorkspace& workspace,
                            const FermentationUiSnapshot& snapshot) {
        // lower case: n = row 1 column 3, e = row 0 column 4, u = row 2 col 0
        for (const auto& cell : {std::pair<std::uint8_t, std::uint8_t>{1U, 3U},
                                 {0U, 4U},
                                 {2U, 0U}}) {
            TEST_ASSERT_TRUE(
                workspace
                    .press(snapshot,
                           {device_platform::DeviceUiTargetKind::ContentCell,
                            0U, cell.first, cell.second})
                    .navigated);
        }
    };
    FermentationTouchWorkspace workspace;
    workspace.adoptDeviceName(name());
    workspace.setPage(FermentationUiPage::TextEdit);
    auto snapshot = fixture.application.uiSnapshot();
    typeNeu(workspace, snapshot);
    const auto commit = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 3U});
    TEST_ASSERT_TRUE(commit.setDeviceName.has_value());
    const auto result =
        dispatchWorkspacePress(fixture.application, snapshot, commit, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(result.outcome));
    TEST_ASSERT_TRUE(result.commandResult.has_value());
    TEST_ASSERT_TRUE(std::holds_alternative<ConfigurationCommitStatus>(
        result.commandResult->detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(
            std::get<ConfigurationCommitStatus>(result.commandResult->detail)));
    TEST_ASSERT_EQUAL_STRING("neu", name().c_str());

    // With a run active the owner refuses the change; nothing changes.
    assertAppliedCommandResult(startManualRunViaOwnerBody(fixture));
    snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_FALSE(snapshot.home.activeRunId.empty());
    FermentationTouchWorkspace second;
    second.adoptDeviceName(name());
    second.setPage(FermentationUiPage::Settings);
    TEST_ASSERT_FALSE(second.view(snapshot).settings->deviceNameEditable);

    // A UI that still shows the keyboard (stale) is refused by the owner and
    // the settings page names the refusal.
    second.setPage(FermentationUiPage::TextEdit);
    typeNeu(second, snapshot);
    const auto packs = makeFermentationUiTextPacks();
    const auto touched = processWorkspaceTouch(
        fixture.application, second, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/true, bottomX(3), kBottomY,
        /*freshPressEdge=*/true, fixture.timeSource.monotonicMillis());
    TEST_ASSERT_TRUE(touched.dispatch.commandResult.has_value());
    TEST_ASSERT_TRUE(touched.dispatch.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_STRING("neu", name().c_str());
    TEST_ASSERT_TRUE(second.page() == FermentationUiPage::Settings);
    TEST_ASSERT_TRUE(second.view(snapshot).blockedReason ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("device-name-change-failed")});
}

// S10 review B1: through the real touch adapter and the S6 owner, an accepted
// save makes the editor clean; a save the owner refuses (stale catalog
// revision) keeps the candidate, the dirty state and the discard protection.
void test_program_save_outcome_decides_whether_the_editor_is_clean() {
    OwningAppFixture fixture;
    const auto packs = makeFermentationUiTextPacks();
    const auto source = fixture.application.uiPresentationSource();
    TEST_ASSERT_TRUE(source.has_value());
    const auto& catalog = source->programCatalog;
    // A user program: copy the first programs list entry via the owner first.
    FermentationUiProgramEditRequest copy;
    copy.operation = FermentationUiProgramEditOperation::Copy;
    copy.programId = catalog.programs.front().program.id;
    copy.confirmed = true;
    auto snapshot = fixture.application.uiSnapshot();
    const auto copied = fixture.application.applyProgramEdit(
        copy, snapshot.revisions.expectedProgramCatalogRevision,
        snapshot.revisions.expectedUserConfigurationRevision);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(copied.commit));
    const auto after = fixture.application.uiPresentationSource();
    const auto& userProgram = after->programCatalog.programs.back();

    FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(
        workspace.selectProgram(userProgram.program.id, after->programCatalog));
    workspace.setProgramEditOperation(FermentationUiProgramEditOperation::Edit);
    workspace.setPage(FermentationUiPage::ProgramEdit);
    auto edited = userProgram;
    edited.program.notes = "neu";
    workspace.setProgramEditCandidate(edited);
    workspace.setProgramEditDirty(true);

    const auto touchSave = [&](const FermentationUiSnapshot& shown) {
        return processWorkspaceTouch(
            fixture.application, workspace, shown, packs,
            device_platform::LocaleId{"en"}, &after->programCatalog,
            device_platform::DeviceUiNetworkStatus::Unavailable, {},
            /*contactHeld=*/true, bottomX(3), kBottomY,
            /*freshPressEdge=*/true, fixture.timeSource.monotonicMillis());
    };

    // Stale: the UI shows an older catalog revision than the owner holds.
    snapshot = fixture.application.uiSnapshot();
    auto stale = snapshot;
    stale.revisions.expectedProgramCatalogRevision = ProgramCatalogRevision{
        snapshot.revisions.expectedProgramCatalogRevision->value() + 1U};
    const auto refused = touchSave(stale);
    TEST_ASSERT_TRUE(refused.dispatch.commandResult.has_value());
    TEST_ASSERT_TRUE(refused.dispatch.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    auto view = workspace.view(snapshot, &after->programCatalog);
    TEST_ASSERT_TRUE(view.route.exitRequirement ==
                     device_platform::PageExitRequirement::ConfirmDiscard);
    TEST_ASSERT_TRUE(view.slotActions[0] ==
                     FermentationUiWorkspaceSlotAction::DiscardProgramEdit);
    TEST_ASSERT_EQUAL_STRING("", fixture.application.uiPresentationSource()
                                     ->programCatalog.programs.back()
                                     .program.notes.c_str());
    const auto blockedBack = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::Back, 0U},
        &after->programCatalog);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::DeviceUiInteractionOutcome::Blocked),
        static_cast<int>(blockedBack.interaction.outcome));

    // Release the touch, then the same save with the current revision.
    static_cast<void>(processWorkspaceTouch(
        fixture.application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, &after->programCatalog,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/false, bottomX(3), kBottomY,
        /*freshPressEdge=*/false, fixture.timeSource.monotonicMillis()));
    const auto accepted = touchSave(snapshot);
    TEST_ASSERT_TRUE(accepted.dispatch.commandResult.has_value());
    TEST_ASSERT_TRUE(accepted.dispatch.commandResult->category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_STRING("neu", fixture.application.uiPresentationSource()
                                        ->programCatalog.programs.back()
                                        .program.notes.c_str());
    view = workspace.view(
        fixture.application.uiSnapshot(),
        &fixture.application.uiPresentationSource()->programCatalog);
    TEST_ASSERT_TRUE(view.route.exitRequirement ==
                     device_platform::PageExitRequirement::None);
}

// Review B1: a refused language change is shown on the language page, keeps
// the language, is replaced by the next accepted change and discarded when
// the page is left. Driven through the real touch adapter.
void test_refused_language_change_is_visible_and_cleared_by_a_success() {
    OwningAppFixture fixture;
    const auto current = [&fixture] {
        return fixture.application.uiPresentationSource()
            ->displayLocale.value();
    };
    const auto packs = makeFermentationUiTextPacks();
    const device_platform::ClockViewInput clock{1'700'000'000LL, {}};
    const auto touch = [&](FermentationTouchWorkspace& workspace,
                           const FermentationUiSnapshot& snapshot,
                           std::uint16_t y) {
        return processWorkspaceTouch(
            fixture.application, workspace, snapshot, packs,
            device_platform::LocaleId{"en"}, nullptr,
            device_platform::DeviceUiNetworkStatus::Connected, clock, true,
            100U, y, true, 1000U);
    };
    const auto failureText = [&packs](const char* locale) {
        return device_platform::resolveText(
                   packs, device_platform::LocaleId{locale},
                   fermentationTextKey("language-change-failed"))
            .value;
    };
    const auto screenHas = [&](FermentationTouchWorkspace& workspace,
                               const FermentationUiSnapshot& snapshot,
                               const char* locale, const std::string& text) {
        const auto screen = makeRepresentativeScreen(
            snapshot, workspace, packs, device_platform::LocaleId{locale});
        for (const auto& command : screen.commands)
            if (command.text == text) return true;
        return false;
    };

    // 1.-2. Open the page with a snapshot, then change the configuration so
    // that snapshot's revision is stale.
    const auto stale = fixture.application.uiSnapshot();
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::HeaderLanguage);
    TEST_ASSERT_TRUE(current() != "es");
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(
            fixture.application
                .applyDisplayLanguage(
                    "es", stale.revisions.expectedUserConfigurationRevision)
                .commit));
    TEST_ASSERT_FALSE(workspace.view(stale).blockedReason.has_value());

    // 3.-5. Row 0 ("de") with the stale revision through the touch adapter.
    const auto refused = touch(workspace, stale, 70U);
    TEST_ASSERT_TRUE(refused.dispatch.commandResult.has_value());
    TEST_ASSERT_TRUE(refused.dispatch.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_STRING("es", current().c_str());

    // 6. A localized, visible failure message on the language page.
    TEST_ASSERT_TRUE(workspace.view(stale).blockedReason.has_value());
    for (const char* locale : {"en", "de", "es"}) {
        const auto text = failureText(locale);
        TEST_ASSERT_TRUE(!text.empty());
        TEST_ASSERT_TRUE(text.find("fermentation") == std::string::npos);
        TEST_ASSERT_TRUE(screenHas(workspace, stale, locale, text));
    }

    // 7. A following accepted change takes over and removes the message.
    const auto fresh = fixture.application.uiSnapshot();
    const auto accepted = touch(workspace, fresh, 110U);
    TEST_ASSERT_TRUE(accepted.dispatch.commandResult.has_value());
    TEST_ASSERT_TRUE(accepted.dispatch.commandResult->category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_STRING("en", current().c_str());
    TEST_ASSERT_FALSE(workspace.view(fresh).blockedReason.has_value());
    TEST_ASSERT_FALSE(screenHas(workspace, fresh, "en", failureText("en")));

    // Leaving the page discards a transient failure.
    static_cast<void>(touch(workspace, stale, 70U));
    TEST_ASSERT_TRUE(workspace.view(stale).blockedReason.has_value());
    workspace.setPage(FermentationUiPage::Home);
    workspace.setPage(FermentationUiPage::HeaderLanguage);
    TEST_ASSERT_FALSE(workspace.view(stale).blockedReason.has_value());
}

void test_command_status_projection_keeps_decisions_only() {
    const auto proposed =
        FermentationUiCommandBridge::fromCommandStatus(CommandStatus::Proposed);
    assertCommandStatus(proposed, CommandStatus::Proposed,
                        FermentationUiCommandPhase::DecisionOnly);
    const auto replay = FermentationUiCommandBridge::fromCommandStatus(
        CommandStatus::AlreadyProcessed);
    assertCommandStatus(replay, CommandStatus::AlreadyProcessed,
                        FermentationUiCommandPhase::DecisionOnly);

    const auto owning =
        FermentationUiCommandBridge::fromOwningCommandApplyStatus(
            CommandStatus::Applied);
    assertCommandStatus(owning, CommandStatus::Applied,
                        FermentationUiCommandPhase::OwningOutcome);
}

void test_product_inserted_without_runtime_context_is_context_missing() {
    // An application that has not begun owns no runtime/persistence context.
    FermentationApplication application;
    FermentationUiCommandContext context;
    context.monotonicMillis = 700'000U;
    const auto result = application.confirmProductInserted(context);
    assertCommandStatus(result, CommandStatus::ContextMissing,
                        FermentationUiCommandPhase::DecisionOnly);
    TEST_ASSERT_TRUE(result.category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
}

void test_product_inserted_waiting_for_product_reaches_target_and_persists() {
    OwningAppFixture fixture;
    driveToWaitingForProduct(fixture.application);
    const auto headBefore = readHead(fixture.store);

    const auto result = fixture.application.confirmProductInserted(
        productInsertedContext(fixture.application, 700'000U));
    TEST_ASSERT_TRUE(
        std::holds_alternative<RunPersistenceResultStatus>(result.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(result.detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(result.phase));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(runtimeProcessState(fixture.application)));
    const auto headAfter = readHead(fixture.store);
    TEST_ASSERT_TRUE(headBefore.value != headAfter.value);
}

void test_product_inserted_in_wrong_state_is_rejected_without_change() {
    OwningAppFixture fixture;
    const auto headBefore = readHead(fixture.store);
    const auto before = runtimeProcessState(fixture.application);

    const auto result = fixture.application.confirmProductInserted(
        productInsertedContext(fixture.application, 700'000U));
    TEST_ASSERT_TRUE(std::holds_alternative<DecisionStatus>(result.detail));
    TEST_ASSERT_TRUE(std::get<DecisionStatus>(result.detail) !=
                     DecisionStatus::Proposed);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            device_platform::DeviceUiCommandOutcomeCategory::Rejected),
        static_cast<int>(result.category));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(before),
        static_cast<int>(runtimeProcessState(fixture.application)));
    assertSameHead(headBefore, readHead(fixture.store));
}

void test_product_inserted_stale_sequence_is_rejected_without_change() {
    OwningAppFixture fixture;
    driveToWaitingForProduct(fixture.application);
    const auto headBefore = readHead(fixture.store);
    auto context = productInsertedContext(fixture.application, 700'000U);
    context.expected.expectedStateSequence += 1U;

    const auto result = fixture.application.confirmProductInserted(context);
    assertCommandStatus(result, CommandStatus::StaleState,
                        FermentationUiCommandPhase::DecisionOnly);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::WaitingForProduct),
        static_cast<int>(runtimeProcessState(fixture.application)));
    assertSameHead(headBefore, readHead(fixture.store));
}

void test_product_inserted_persistence_failure_is_fail_closed_and_retryable() {
    OwningAppFixture fixture;
    driveToWaitingForProduct(fixture.application);
    const auto headBefore = readHead(fixture.store);

    fixture.store.setNextWriteFault(
        device_platform_test_support::SimulatedPersistentStateStore::
            WriteFault::FailBeforeBegin);
    const auto failed = fixture.application.confirmProductInserted(
        productInsertedContext(fixture.application, 700'000U));
    TEST_ASSERT_TRUE(failed.category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_TRUE(
        std::holds_alternative<RunPersistenceResultStatus>(failed.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(std::get<RunPersistenceResultStatus>(failed.detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::WaitingForProduct),
        static_cast<int>(runtimeProcessState(fixture.application)));
    assertSameHead(headBefore, readHead(fixture.store));

    const auto retried = fixture.application.confirmProductInserted(
        productInsertedContext(fixture.application, 700'000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(retried.detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(runtimeProcessState(fixture.application)));
}

void test_product_inserted_repeated_press_is_rejected() {
    OwningAppFixture fixture;
    driveToWaitingForProduct(fixture.application);
    const auto firstContext =
        productInsertedContext(fixture.application, 700'000U);
    const auto first = fixture.application.confirmProductInserted(firstContext);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(first.detail)));
    const auto headAfterFirst = readHead(fixture.store);

    // The same (now stale) press arrives again.
    const auto second =
        fixture.application.confirmProductInserted(firstContext);
    assertCommandStatus(second, CommandStatus::StaleState,
                        FermentationUiCommandPhase::DecisionOnly);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(runtimeProcessState(fixture.application)));
    assertSameHead(headAfterFirst, readHead(fixture.store));
}

void test_dispatch_transition_action_reaches_the_owning_application() {
    OwningAppFixture fixture;
    driveToWaitingForProduct(fixture.application);
    FermentationUiWorkspacePress press;
    press.transitionAction = FermentationUiProductInsertedConfirmedIntent{};

    const auto result = dispatchWorkspacePress(
        fixture.application, fixture.application.uiSnapshot(), press, 700'000U);
    assertAppliedOwningResult(result);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(runtimeProcessState(fixture.application)));
}

void test_dispatch_transition_action_without_context_is_decision_only() {
    FermentationApplication application;
    FermentationUiWorkspacePress press;
    press.transitionAction = FermentationUiProductInsertedConfirmedIntent{};

    const auto result = dispatchWorkspacePress(application, {}, press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::DecisionOnly),
        static_cast<int>(result.outcome));
    TEST_ASSERT_TRUE(result.commandResult.has_value());
    assertCommandStatus(*result.commandResult, CommandStatus::ContextMissing,
                        FermentationUiCommandPhase::DecisionOnly);
}

// ---- S6: ProgramCatalog mutation owner -----------------------------------

using ProgramEditOp = FermentationUiProgramEditOperation;

ProgramCatalog activeCatalog(const FermentationApplication& application) {
    const auto source = application.uiPresentationSource();
    TEST_ASSERT_TRUE(source.has_value());
    return source->programCatalog;
}

const ProgramDocument* findProgram(const ProgramCatalog& catalog,
                                   const std::string& id) {
    for (const auto& document : catalog.programs)
        if (document.program.id == id) return &document;
    return nullptr;
}

std::size_t userProgramCount(const ProgramCatalog& catalog) {
    std::size_t count = 0U;
    for (const auto& document : catalog.programs)
        if (!document.program.factoryCatalogEntry) ++count;
    return count;
}

ApplicationConfigurationChangeResult applyEdit(
    FermentationApplication& application, const ProgramEditOp operation,
    const std::string& programId,
    std::optional<ProgramDocument> candidate = std::nullopt,
    std::optional<std::string> name = std::nullopt, bool confirmed = true) {
    const auto revisions = application.uiSnapshot().revisions;
    return application.applyProgramEdit(
        FermentationUiProgramEditRequest{operation, programId,
                                         std::move(candidate), std::move(name),
                                         confirmed},
        revisions.expectedProgramCatalogRevision,
        revisions.expectedUserConfigurationRevision);
}

void assertActivated(const ApplicationConfigurationChangeResult& result) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ConfigurationPreviewStatus::Success),
                          static_cast<int>(result.preview));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(result.commit));
}

void assertRejectedPreview(const ApplicationConfigurationChangeResult& result,
                           const ConfigurationPreviewStatus expected) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected),
                          static_cast<int>(result.preview));
}

void activateProgramRun(FermentationApplication& application,
                        const ProgramDocument& document) {
    auto active = ActiveRun::start(document, ProgramSourceKind::FactoryCatalog,
                                   RunProgramSourceRevision{1U});
    TEST_ASSERT_TRUE(active.has_value());
    auto& state = FermentationApplicationTestAccess::runtimeState(application);
    state.processState.state = ProcessState::Fermenting;
    state.activeProgramRun = std::move(*active);
}

void test_program_copy_and_new_create_user_programs() {
    OwningAppFixture fixture;
    const auto before = activeCatalog(fixture.application);
    TEST_ASSERT_EQUAL_UINT32(
        0U, static_cast<std::uint32_t>(userProgramCount(before)));

    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
    auto after = activeCatalog(fixture.application);
    TEST_ASSERT_EQUAL_UINT32(
        1U, static_cast<std::uint32_t>(userProgramCount(after)));
    const auto* copy = findProgram(after, "user-00");
    TEST_ASSERT_TRUE(copy != nullptr);
    TEST_ASSERT_EQUAL_STRING("Joghurt mild copy", copy->program.name.c_str());
    TEST_ASSERT_TRUE(copy->program.userDeletable);

    assertActivated(applyEdit(fixture.application, ProgramEditOp::New, ""));
    after = activeCatalog(fixture.application);
    TEST_ASSERT_EQUAL_UINT32(
        2U, static_cast<std::uint32_t>(userProgramCount(after)));
    const auto* created = findProgram(after, "user-01");
    TEST_ASSERT_TRUE(created != nullptr);
    // Without a candidate or name the new program is "New program", built
    // from the water-kefir template with cleared run parameters: selectable
    // and deletable, not startable.
    TEST_ASSERT_EQUAL_STRING("New program", created->program.name.c_str());
    TEST_ASSERT_FALSE(created->program.factoryCatalogEntry);
    TEST_ASSERT_TRUE(created->program.userDeletable);
    TEST_ASSERT_FALSE(created->program.fermentationStages.front()
                          .targetTemperatureCelsius.has_value());
}

void test_program_delete_removes_user_program_but_never_a_factory_program() {
    OwningAppFixture fixture;
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Delete, "user-00"));
    TEST_ASSERT_TRUE(
        findProgram(activeCatalog(fixture.application), "user-00") == nullptr);

    const auto refused =
        applyEdit(fixture.application, ProgramEditOp::Delete, "yogurt-mild");
    assertRejectedPreview(refused,
                          ConfigurationPreviewStatus::InvalidCandidate);
    TEST_ASSERT_TRUE(findProgram(activeCatalog(fixture.application),
                                 "yogurt-mild") != nullptr);
}

void test_program_uninstall_needs_confirmation_and_reset_restores_factory() {
    OwningAppFixture fixture;
    const auto unconfirmed =
        applyEdit(fixture.application, ProgramEditOp::Uninstall, "yogurt-mild",
                  std::nullopt, std::nullopt, false);
    assertRejectedPreview(unconfirmed,
                          ConfigurationPreviewStatus::InvalidCandidate);
    TEST_ASSERT_TRUE(
        findProgram(activeCatalog(fixture.application), "yogurt-mild")
            ->program.installed);

    assertActivated(applyEdit(fixture.application, ProgramEditOp::Uninstall,
                              "yogurt-mild"));
    TEST_ASSERT_FALSE(
        findProgram(activeCatalog(fixture.application), "yogurt-mild")
            ->program.installed);

    // Edit a second standard program, then reset it to the factory values
    // (canonical wire value 6, StandardProgramReset).
    auto candidate =
        *findProgram(activeCatalog(fixture.application), "yogurt-firm");
    candidate.program.name = "Joghurt geaendert";
    assertActivated(applyEdit(fixture.application, ProgramEditOp::Edit,
                              "yogurt-firm", candidate));
    TEST_ASSERT_EQUAL_STRING(
        "Joghurt geaendert",
        findProgram(activeCatalog(fixture.application), "yogurt-firm")
            ->program.name.c_str());
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Reset, "yogurt-firm"));
    TEST_ASSERT_EQUAL_STRING(
        "Joghurt stichfest",
        findProgram(activeCatalog(fixture.application), "yogurt-firm")
            ->program.name.c_str());
}

void test_program_edit_of_the_active_program_is_blocked_before_preview() {
    OwningAppFixture fixture;
    // The run uses the runnable water-kefir values; the catalog entry with
    // the same id is the "program in use".
    activateProgramRun(fixture.application, preheatProgramDocument());
    const auto activeSnapshotName =
        storedProgram(
            FermentationApplicationTestAccess::runtimeState(fixture.application)
                .activeProgramRun->snapshot()
                .source)
            ->program.name;

    const auto blocked =
        applyEdit(fixture.application, ProgramEditOp::Uninstall, "water-kefir");
    assertRejectedPreview(blocked, ConfigurationPreviewStatus::NotAllowed);
    TEST_ASSERT_TRUE(
        findProgram(activeCatalog(fixture.application), "water-kefir")
            ->program.installed);

    // No preview slot was taken, and the running snapshot stays untouched
    // while another program is mutated.
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-firm"));
    TEST_ASSERT_EQUAL_STRING(
        activeSnapshotName.c_str(),
        storedProgram(
            FermentationApplicationTestAccess::runtimeState(fixture.application)
                .activeProgramRun->snapshot()
                .source)
            ->program.name.c_str());
}

void test_program_edit_and_reset_of_the_active_program_are_blocked() {
    OwningAppFixture fixture;
    activateProgramRun(fixture.application, preheatProgramDocument());
    const auto before =
        *findProgram(activeCatalog(fixture.application), "water-kefir");

    auto candidate = before;
    candidate.program.name = "Wasserkefir geaendert";
    assertRejectedPreview(applyEdit(fixture.application, ProgramEditOp::Edit,
                                    "water-kefir", candidate),
                          ConfigurationPreviewStatus::NotAllowed);
    assertRejectedPreview(
        applyEdit(fixture.application, ProgramEditOp::Reset, "water-kefir"),
        ConfigurationPreviewStatus::NotAllowed);
    assertRejectedPreview(
        applyEdit(fixture.application, ProgramEditOp::Delete, "water-kefir"),
        ConfigurationPreviewStatus::NotAllowed);
    TEST_ASSERT_EQUAL_STRING(
        before.program.name.c_str(),
        findProgram(activeCatalog(fixture.application), "water-kefir")
            ->program.name.c_str());

    // Copy only reads the source and New addresses no entry; neither is
    // blocked, and no preview slot stayed taken by the rejected calls.
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "water-kefir"));
    assertActivated(applyEdit(fixture.application, ProgramEditOp::New, ""));
    TEST_ASSERT_EQUAL_STRING(
        before.program.name.c_str(),
        storedProgram(
            FermentationApplicationTestAccess::runtimeState(fixture.application)
                .activeProgramRun->snapshot()
                .source)
            ->program.name.c_str());
}

void test_program_edit_with_stale_catalog_revision_is_rejected() {
    OwningAppFixture fixture;
    const auto revisions = fixture.application.uiSnapshot().revisions;
    TEST_ASSERT_TRUE(revisions.expectedProgramCatalogRevision.has_value());
    const FermentationUiProgramEditRequest request{
        ProgramEditOp::Copy, "yogurt-mild", std::nullopt, std::nullopt, true};
    const auto stale = fixture.application.applyProgramEdit(
        request,
        ProgramCatalogRevision{
            revisions.expectedProgramCatalogRevision->value() + 1U},
        revisions.expectedUserConfigurationRevision);
    assertRejectedPreview(stale, ConfigurationPreviewStatus::StateChanged);
    TEST_ASSERT_EQUAL_UINT32(0U, static_cast<std::uint32_t>(userProgramCount(
                                     activeCatalog(fixture.application))));

    // The failure released the preview slot.
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
}

// The user-configuration revision the user saw must reach the confirmation
// check; the current runtime value is never substituted.
void test_program_edit_from_a_stale_user_configuration_snapshot_is_rejected() {
    OwningAppFixture fixture;
    const auto seen = fixture.application.uiSnapshot().revisions;
    TEST_ASSERT_TRUE(seen.expectedUserConfigurationRevision.has_value());
    TEST_ASSERT_TRUE(seen.expectedProgramCatalogRevision.has_value());

    // A user-configuration change that leaves the program catalog untouched.
    const auto language = fixture.application.applyDisplayLanguage(
        "es", seen.expectedUserConfigurationRevision);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(language.commit));
    const auto current = fixture.application.uiSnapshot().revisions;
    TEST_ASSERT_TRUE(*current.expectedUserConfigurationRevision !=
                     *seen.expectedUserConfigurationRevision);
    TEST_ASSERT_TRUE(*current.expectedProgramCatalogRevision ==
                     *seen.expectedProgramCatalogRevision);

    const FermentationUiProgramEditRequest request{
        ProgramEditOp::Copy, "yogurt-mild", std::nullopt, std::nullopt, true};
    const auto stale = fixture.application.applyProgramEdit(
        request, seen.expectedProgramCatalogRevision,
        seen.expectedUserConfigurationRevision);
    TEST_ASSERT_TRUE(stale.commit != ConfigurationCommitStatus::Activated);
    TEST_ASSERT_EQUAL_UINT32(0U, static_cast<std::uint32_t>(userProgramCount(
                                     activeCatalog(fixture.application))));

    // The same press through the dispatcher with the old snapshot is rejected
    // as well.
    FermentationUiWorkspacePress press;
    press.programEdit = request;
    FermentationUiSnapshot staleSnapshot;
    staleSnapshot.revisions = seen;
    const auto dispatched = dispatchWorkspacePress(fixture.application,
                                                   staleSnapshot, press, 1000U);
    TEST_ASSERT_TRUE(dispatched.commandResult.has_value());
    TEST_ASSERT_TRUE(dispatched.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_UINT32(0U, static_cast<std::uint32_t>(userProgramCount(
                                     activeCatalog(fixture.application))));

    // No preview slot stayed taken: the current snapshot still works.
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
}

void test_program_edit_without_expected_revisions_is_fail_closed() {
    OwningAppFixture fixture;
    const auto revisions = fixture.application.uiSnapshot().revisions;
    const FermentationUiProgramEditRequest request{
        ProgramEditOp::Copy, "yogurt-mild", std::nullopt, std::nullopt, true};

    const auto noCatalog = fixture.application.applyProgramEdit(
        request, std::nullopt, revisions.expectedUserConfigurationRevision);
    assertRejectedPreview(noCatalog, ConfigurationPreviewStatus::StateChanged);
    const auto noUser = fixture.application.applyProgramEdit(
        request, revisions.expectedProgramCatalogRevision, std::nullopt);
    assertRejectedPreview(noUser, ConfigurationPreviewStatus::StateChanged);
    TEST_ASSERT_EQUAL_UINT32(0U, static_cast<std::uint32_t>(userProgramCount(
                                     activeCatalog(fixture.application))));

    // Current snapshot: the existing success path stays green.
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
}

// Waits until the worker is blocked on the shared application gate held by
// the caller, then releases it and expects the worker to finish.
template <typename Call>
void assertCallWaitsForTheApplicationGate(FermentationApplication& application,
                                          Call call) {
    std::mutex synchronization;
    std::condition_variable changed;
    bool workerStarted = false;
    bool workerDone = false;

    std::thread worker;
    {
        auto held = FermentationApplicationTestAccess::enter(application);
        worker = std::thread([&] {
            {
                std::lock_guard<std::mutex> lock(synchronization);
                workerStarted = true;
            }
            changed.notify_one();
            call();
            {
                std::lock_guard<std::mutex> lock(synchronization);
                workerDone = true;
            }
            changed.notify_one();
        });
        {
            std::unique_lock<std::mutex> lock(synchronization);
            TEST_ASSERT_TRUE(changed.wait_for(lock, std::chrono::seconds(1),
                                              [&] { return workerStarted; }));
            // Give the worker a chance to (wrongly) pass the gate.
            changed.wait_for(lock, std::chrono::milliseconds(100),
                             [&] { return workerDone; });
            TEST_ASSERT_FALSE(workerDone);
        }
    }
    {
        std::unique_lock<std::mutex> lock(synchronization);
        TEST_ASSERT_TRUE(changed.wait_for(lock, std::chrono::seconds(2),
                                          [&] { return workerDone; }));
    }
    worker.join();
}

// D5: like every public Application entry, the new owners wait for the shared
// application gate.
void test_confirm_product_inserted_waits_for_the_application_gate() {
    OwningAppFixture fixture;
    driveToWaitingForProduct(fixture.application);
    const auto context = productInsertedContext(fixture.application, 700'000U);
    FermentationUiCommandResult result;
    assertCallWaitsForTheApplicationGate(fixture.application, [&] {
        result = fixture.application.confirmProductInserted(context);
    });
    TEST_ASSERT_TRUE(
        std::holds_alternative<RunPersistenceResultStatus>(result.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(std::get<RunPersistenceResultStatus>(result.detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(runtimeProcessState(fixture.application)));
}

void test_apply_program_edit_waits_for_the_application_gate() {
    OwningAppFixture fixture;
    const auto revisions = fixture.application.uiSnapshot().revisions;
    ApplicationConfigurationChangeResult result;
    assertCallWaitsForTheApplicationGate(fixture.application, [&] {
        result = fixture.application.applyProgramEdit(
            FermentationUiProgramEditRequest{ProgramEditOp::Copy, "yogurt-mild",
                                             std::nullopt, std::nullopt, true},
            revisions.expectedProgramCatalogRevision,
            revisions.expectedUserConfigurationRevision);
    });
    assertActivated(result);
    TEST_ASSERT_EQUAL_UINT32(1U, static_cast<std::uint32_t>(userProgramCount(
                                     activeCatalog(fixture.application))));
}

void test_program_capacity_is_reported_and_recoverable() {
    OwningAppFixture fixture;
    for (std::size_t index = 0U; index < 12U; ++index) {
        assertActivated(
            applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
    }
    TEST_ASSERT_EQUAL_UINT32(12U, static_cast<std::uint32_t>(userProgramCount(
                                      activeCatalog(fixture.application))));
    const auto full =
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild");
    assertRejectedPreview(full, ConfigurationPreviewStatus::InvalidCandidate);
    TEST_ASSERT_EQUAL_UINT32(12U, static_cast<std::uint32_t>(userProgramCount(
                                      activeCatalog(fixture.application))));

    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Delete, "user-00"));
    assertActivated(applyEdit(fixture.application, ProgramEditOp::New, ""));
}

void test_program_edit_without_run_state_or_service_is_fail_closed() {
    FermentationApplication application;
    const auto result = application.applyProgramEdit(
        FermentationUiProgramEditRequest{ProgramEditOp::Copy, "yogurt-mild",
                                         std::nullopt, std::nullopt, true},
        ProgramCatalogRevision{1U}, UserConfigurationRevision{1U});
    assertRejectedPreview(
        result, ConfigurationPreviewStatus::ConfigurationRuntimeUnavailable);
}

void test_program_edit_persists_across_a_restart() {
    OwningAppFixture fixture;
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Copy, "yogurt-mild"));
    assertActivated(
        applyEdit(fixture.application, ProgramEditOp::Uninstall, "milk-kefir"));

    FermentationApplication restarted;
    TEST_ASSERT_TRUE(restarted.begin(fixture.platform, fixture.store,
                                     fixture.timeZoneResolver,
                                     fixture.timeSource));
    const auto catalog = activeCatalog(restarted);
    TEST_ASSERT_TRUE(findProgram(catalog, "user-00") != nullptr);
    TEST_ASSERT_FALSE(findProgram(catalog, "milk-kefir")->program.installed);
}

void test_dispatch_program_edit_reaches_the_owning_application() {
    OwningAppFixture fixture;
    FermentationUiWorkspacePress press;
    press.programEdit = FermentationUiProgramEditRequest{
        ProgramEditOp::Copy, "yogurt-mild", std::nullopt, std::nullopt, true};

    const auto result = dispatchWorkspacePress(
        fixture.application, fixture.application.uiSnapshot(), press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(result.outcome));
    TEST_ASSERT_TRUE(result.commandResult.has_value());
    TEST_ASSERT_TRUE(std::holds_alternative<ConfigurationCommitStatus>(
        result.commandResult->detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationCommitStatus::Activated),
        static_cast<int>(
            std::get<ConfigurationCommitStatus>(result.commandResult->detail)));
    TEST_ASSERT_TRUE(
        findProgram(activeCatalog(fixture.application), "user-00") != nullptr);

    // A snapshot without a catalog revision cannot authorize a change.
    const auto unauthorized =
        dispatchWorkspacePress(fixture.application, {}, press, 1000U);
    TEST_ASSERT_TRUE(unauthorized.commandResult.has_value());
    TEST_ASSERT_TRUE(unauthorized.commandResult->category !=
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_EQUAL_UINT32(1U, static_cast<std::uint32_t>(userProgramCount(
                                     activeCatalog(fixture.application))));
}

void test_dispatch_network_touch_actions_use_existing_application_bridge() {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource timeSource;
    device_platform_test_support::MockNetworkLifecycle network;
    device_platform_test_support::MockSecureRandomSource randomSource;
    MockHttpServerLifecycle http;
    FermentationApplication application;
    TEST_ASSERT_TRUE(platform.begin({true}));
    TEST_ASSERT_TRUE(application.begin(platform, store, timeZoneResolver,
                                       timeSource, network, http,
                                       randomSource));

    auto snapshot = application.uiSnapshot();
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::HeaderNetwork);
    const auto selected = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U});
    TEST_ASSERT_TRUE(selected.applyNetworkMode.has_value());
    const auto selectedResult =
        dispatchWorkspacePress(application, snapshot, selected, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(selectedResult.outcome));
    TEST_ASSERT_TRUE(selectedResult.commandResult.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NetworkConfigurationStatus::Applied),
                          static_cast<int>(std::get<NetworkConfigurationStatus>(
                              selectedResult.commandResult->detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::NetworkMode::AP_ONLY),
        static_cast<int>(application.networkMode()));

    snapshot = application.uiSnapshot();
    workspace.setPage(FermentationUiPage::HeaderNetwork);
    const auto changedToHome = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 2U});
    TEST_ASSERT_TRUE(changedToHome.applyNetworkMode.has_value());
    const auto homeResult =
        dispatchWorkspacePress(application, snapshot, changedToHome, 1001U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NetworkConfigurationStatus::Applied),
                          static_cast<int>(std::get<NetworkConfigurationStatus>(
                              homeResult.commandResult->detail)));

    snapshot = application.uiSnapshot();
    workspace.setPage(FermentationUiPage::HeaderNetwork);
    const auto reconfigure = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 3U});
    TEST_ASSERT_TRUE(reconfigure.beginHomeWifiReconfiguration.has_value());
    const auto reconfigureResult =
        dispatchWorkspacePress(application, snapshot, reconfigure, 1002U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NetworkConfigurationStatus::Applied),
                          static_cast<int>(std::get<NetworkConfigurationStatus>(
                              reconfigureResult.commandResult->detail)));
}

void test_web_access_open_runs_through_bridge_to_the_application_owner() {
    WebAccessFixture fixture;
    auto snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_TRUE(snapshot.webAccess == FermentationWebAccessState::Closed);

    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::HeaderWebAccess);
    const auto press = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U});
    TEST_ASSERT_TRUE(press.openWebProvisioningWindow.has_value());

    const auto opened =
        dispatchWorkspacePress(fixture.application, snapshot, press, 1000U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(opened.outcome));
    TEST_ASSERT_TRUE(opened.commandResult.has_value());
    TEST_ASSERT_TRUE(opened.commandResult->category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_TRUE(
        std::get<FermentationUiDetailStatus>(opened.commandResult->detail) ==
        FermentationUiDetailStatus::WebProvisioningWindowOpened);

    // The owner state is projected back into the UI snapshot and the slot.
    snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_TRUE(snapshot.webAccess ==
                     FermentationWebAccessState::WindowOpen);
    TEST_ASSERT_FALSE(workspace.view(snapshot).bottomSlots[1].enabled);
    const auto blocked = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U});
    TEST_ASSERT_FALSE(blocked.openWebProvisioningWindow.has_value());

    // Dispatching the same command again is decided by the owner: it neither
    // reopens nor extends the window.
    const auto again =
        dispatchWorkspacePress(fixture.application, snapshot, press, 1001U);
    TEST_ASSERT_TRUE(again.commandResult->category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Rejected);
    TEST_ASSERT_TRUE(
        std::get<FermentationUiDetailStatus>(again.commandResult->detail) ==
        FermentationUiDetailStatus::WebProvisioningWindowNotOpened);

    // The window expires in the Application, the UI follows.
    fixture.timeSource.advanceMonotonicMillis(kWebProvisioningWindowMs);
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().webAccess ==
                     FermentationWebAccessState::Closed);
}

void test_web_access_provisioning_success_is_projected_as_not_applicable() {
    WebAccessFixture fixture;
    auto snapshot = fixture.application.uiSnapshot();
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::HeaderWebAccess);
    const auto press = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U});
    TEST_ASSERT_TRUE(
        dispatchWorkspacePress(fixture.application, snapshot, press, 1000U)
            .commandResult->category ==
        device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_TRUE(fixture.application.provisionWebAccess(
                         WebProvisionMode::Disable, "", "1234") ==
                     WebProvisionStatus::Provisioned);
    snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_TRUE(snapshot.webAccess ==
                     FermentationWebAccessState::NotApplicable);
    TEST_ASSERT_FALSE(workspace.view(snapshot).bottomSlots[1].enabled);
}

void test_web_access_not_allowed_state_is_not_bypassed_by_the_ui() {
    // No authentication stack: web access is not applicable. Even a forged
    // command is decided by the Application owner.
    AppFixture fixture;
    auto snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_TRUE(snapshot.webAccess ==
                     FermentationWebAccessState::NotApplicable);
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::HeaderWebAccess);
    TEST_ASSERT_FALSE(workspace.view(snapshot).bottomSlots[1].enabled);
    const auto blocked = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U});
    TEST_ASSERT_FALSE(blocked.openWebProvisioningWindow.has_value());

    FermentationUiWorkspacePress forged;
    forged.openWebProvisioningWindow =
        FermentationUiOpenWebProvisioningWindowCommand{};
    const auto result =
        dispatchWorkspacePress(fixture.application, snapshot, forged, 1000U);
    TEST_ASSERT_TRUE(result.commandResult->category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Rejected);
    TEST_ASSERT_TRUE(
        std::get<FermentationUiDetailStatus>(result.commandResult->detail) ==
        FermentationUiDetailStatus::WebProvisioningWindowNotOpened);
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().webAccess ==
                     FermentationWebAccessState::NotApplicable);
}

void test_process_touch_without_contact_yields_no_target() {
    AppFixture fixture;
    FermentationTouchWorkspace workspace;
    FermentationUiSnapshot snapshot;
    snapshot.home.mode = FermentationHomeMode::Standby;
    const auto packs = makeFermentationUiTextPacks();

    const auto tick = processWorkspaceTouch(
        fixture.application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/false, 0U, 0U, /*freshPressEdge=*/false, 1000U);

    TEST_ASSERT_FALSE(tick.pressedTarget.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
        static_cast<int>(tick.dispatch.outcome));
}

void test_process_touch_held_without_fresh_edge_does_not_navigate() {
    AppFixture fixture;
    FermentationTouchWorkspace workspace;
    FermentationUiSnapshot snapshot;
    snapshot.home.mode = FermentationHomeMode::Standby;
    const auto packs = makeFermentationUiTextPacks();

    const auto tick = processWorkspaceTouch(
        fixture.application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/true, bottomX(1), kBottomY,
        /*freshPressEdge=*/false, 1000U);

    TEST_ASSERT_TRUE(tick.pressedTarget.has_value());
    TEST_ASSERT_EQUAL_UINT8(1U, tick.pressedTarget->slotIndex);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
        static_cast<int>(tick.dispatch.outcome));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationUiPage::Home),
                          static_cast<int>(workspace.page()));
}

void test_process_touch_fresh_edge_on_valid_slot_navigates() {
    AppFixture fixture;
    FermentationTouchWorkspace workspace;
    FermentationUiSnapshot snapshot;
    snapshot.home.mode = FermentationHomeMode::Standby;
    const auto packs = makeFermentationUiTextPacks();

    // Home/Standby slot 1 is "programs" -> NavigateProgramList (pure
    // navigation, no typed payload).
    const auto tick = processWorkspaceTouch(
        fixture.application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/true, bottomX(1), kBottomY,
        /*freshPressEdge=*/true, 1000U);

    TEST_ASSERT_TRUE(tick.pressedTarget.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
        static_cast<int>(tick.dispatch.outcome));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationUiPage::ProgramList),
                          static_cast<int>(workspace.page()));
}

void test_process_touch_from_home_reaches_network_page_and_application_owner() {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource timeSource;
    device_platform_test_support::MockNetworkLifecycle network;
    device_platform_test_support::MockSecureRandomSource randomSource;
    MockHttpServerLifecycle http;
    FermentationApplication application;
    TEST_ASSERT_TRUE(platform.begin({true}));
    TEST_ASSERT_TRUE(application.begin(platform, store, timeZoneResolver,
                                       timeSource, network, http,
                                       randomSource));

    auto snapshot = application.uiSnapshot();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Standby),
                          static_cast<int>(snapshot.home.mode));
    FermentationTouchWorkspace workspace;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationUiPage::Home),
                          static_cast<int>(workspace.page()));
    const auto packs = makeFermentationUiTextPacks();

    const auto headerTouch = processWorkspaceTouch(
        application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/true, 240U, 12U, /*freshPressEdge=*/true, 1000U);
    TEST_ASSERT_TRUE(headerTouch.pressedTarget.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::HeaderNetwork),
        static_cast<int>(headerTouch.pressedTarget->kind));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationUiPage::HeaderNetwork),
                          static_cast<int>(workspace.page()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
        static_cast<int>(headerTouch.dispatch.outcome));

    snapshot = application.uiSnapshot();
    const auto actionTouch = processWorkspaceTouch(
        application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/true, bottomX(1U), kBottomY,
        /*freshPressEdge=*/true, 1001U);
    TEST_ASSERT_TRUE(actionTouch.pressedTarget.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::BottomSlot),
        static_cast<int>(actionTouch.pressedTarget->kind));
    TEST_ASSERT_EQUAL_UINT8(1U, actionTouch.pressedTarget->slotIndex);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WorkspacePressDispatchOutcome::OwningOutcome),
        static_cast<int>(actionTouch.dispatch.outcome));
    TEST_ASSERT_TRUE(actionTouch.dispatch.commandResult.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
        static_cast<int>(actionTouch.dispatch.commandResult->phase));
    TEST_ASSERT_TRUE(std::holds_alternative<NetworkConfigurationStatus>(
        actionTouch.dispatch.commandResult->detail));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NetworkConfigurationStatus::Applied),
                          static_cast<int>(std::get<NetworkConfigurationStatus>(
                              actionTouch.dispatch.commandResult->detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::NetworkMode::AP_ONLY),
        static_cast<int>(application.networkMode()));
}

void test_process_touch_fresh_edge_off_target_does_not_navigate() {
    AppFixture fixture;
    FermentationTouchWorkspace workspace;
    FermentationUiSnapshot snapshot;
    snapshot.home.mode = FermentationHomeMode::Standby;
    const auto packs = makeFermentationUiTextPacks();

    const auto tick = processWorkspaceTouch(
        fixture.application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        /*contactHeld=*/true, 20U, 20U, /*freshPressEdge=*/true, 1000U);

    TEST_ASSERT_FALSE(tick.pressedTarget.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationUiPage::Home),
                          static_cast<int>(workspace.page()));
}

// S9 / O5: the technical run limits of a manual run have no owner (#34/#35),
// so no surface can start a manual run or a cooling plan: the physical touch
// sequence produces no payload, and a manual payload that reaches the
// dispatcher anyway is refused by the Application (Unavailable) before any
// identity is used.
void test_manual_start_has_no_path_without_an_owner_of_the_run_limits() {
    OwningAppFixture fixture;
    FermentationTouchWorkspace workspace;
    const auto snapshot = fixture.application.uiSnapshot();
    const auto packs = makeFermentationUiTextPacks();
    workspace.setPage(FermentationUiPage::ManualTimed);
    workspace.setManualTimedValues(validManualTimedValues());
    const auto view = workspace.view(snapshot);
    TEST_ASSERT_FALSE(view.bottomSlots[2].enabled);
    TEST_ASSERT_TRUE(view.blockedReason ==
                     fermentationTextKey("manual-parameters-not-released"));
    for (int attempt = 0; attempt < 2; ++attempt) {
        const auto start = processWorkspaceTouch(
            fixture.application, workspace, snapshot, packs,
            device_platform::LocaleId{"en"}, nullptr,
            device_platform::DeviceUiNetworkStatus::Unavailable, {},
            /*contactHeld=*/attempt == 0, bottomX(2), kBottomY,
            /*freshPressEdge=*/attempt == 0,
            fixture.timeSource.monotonicMillis());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(WorkspacePressDispatchOutcome::NoTypedPayload),
            static_cast<int>(start.dispatch.outcome));
        TEST_ASSERT_FALSE(start.dispatch.prepareStatus.has_value());
    }

    // A payload built outside the UI reaches the Application and is refused.
    FermentationUiWorkspacePress forced;
    forced.action = FermentationUiEnvelopePayload{
        FermentationUiStartManualTimedIntent{validManualTimedValues()}};
    const auto dispatched =
        dispatchWorkspacePress(fixture.application, snapshot, forced,
                               fixture.timeSource.monotonicMillis());
    TEST_ASSERT_TRUE(dispatched.prepareStatus.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationApplicationRequestStatus::Unavailable),
        static_cast<int>(*dispatched.prepareStatus));
    TEST_ASSERT_FALSE(dispatched.commandResult.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationHomeMode::Standby),
        static_cast<int>(fixture.application.uiSnapshot().home.mode));
}

}  // namespace

// The native test target does not compile the ESP-IDF main component, so
// the two app-owned main/ sources this test exercises are included here
// directly (the same way test_renderer_boundary.cpp already does for
// fermentation_ui_renderer.cpp). Unlike that narrower test, this one also
// includes fermentation_application.hpp, so PlatformIO's library dependency
// finder already links the full fermentation_app library (including
// fermentation_touch_workspace.cpp) - those production sources are
// therefore deliberately NOT inline-included again here, to avoid duplicate
// symbol definitions.
#include "../../main/fermentation_ui_press_dispatcher.cpp"
#include "../../main/fermentation_ui_renderer.cpp"

// --- Issue #19: local factory reset through the real touch adapter ---------

constexpr std::uint32_t kFactoryResetHoldMs = 1500U;  // test value only

WorkspaceTouchTickResult factoryResetTouch(
    FermentationApplication& application, FermentationTouchWorkspace& workspace,
    bool contactHeld, std::uint8_t slot, bool fresh, std::uint64_t nowMs) {
    const auto packs = makeFermentationUiTextPacks();
    const auto snapshot = application.uiSnapshot();
    return processWorkspaceTouch(
        application, workspace, snapshot, packs,
        device_platform::LocaleId{"en"}, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, contactHeld,
        bottomX(slot), kBottomY, fresh, nowMs);
}

// Issue #188 A: real touch path. The point of a target is searched on the
// rendered screen through targetAt(), never hard coded; every touch is a
// fresh edge followed by a release.
device_platform::DeviceUiTarget contentCell(std::uint8_t row,
                                            std::uint8_t column) {
    return {device_platform::DeviceUiTargetKind::ContentCell, 0U, row, column};
}

device_platform::DeviceUiTarget bottomSlot(std::uint8_t index) {
    return {device_platform::DeviceUiTargetKind::BottomSlot, index, 0U, 0U};
}

WorkspaceTouchTickResult touchUi(FermentationApplication& application,
                                 FermentationTouchWorkspace& workspace,
                                 const device_platform::DeviceUiTarget& wanted,
                                 std::uint64_t nowMs) {
    const auto packs = makeFermentationUiTextPacks();
    const device_platform::LocaleId locale{"en"};
    auto snapshot = application.uiSnapshot();
    std::optional<std::pair<std::uint16_t, std::uint16_t>> point;
    {
        const auto screen =
            makeRepresentativeScreen(snapshot, workspace, packs, locale);
        for (std::uint16_t y = 0U; y < 240U && !point.has_value(); y += 2U) {
            for (std::uint16_t x = 0U; x < 320U; x += 2U) {
                const auto hit = targetAt(screen, x, y);
                if (hit.has_value() && hit->kind == wanted.kind &&
                    hit->slotIndex == wanted.slotIndex &&
                    hit->row == wanted.row && hit->column == wanted.column) {
                    point = std::make_pair(x, y);
                    break;
                }
            }
        }
    }
    TEST_ASSERT_TRUE(point.has_value());
    const auto tick = processWorkspaceTouch(
        application, workspace, snapshot, packs, locale, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, true,
        point->first, point->second, true, nowMs);
    snapshot = application.uiSnapshot();
    static_cast<void>(processWorkspaceTouch(
        application, workspace, snapshot, packs, locale, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, false,
        point->first, point->second, false, nowMs + 1U));
    return tick;
}

// Home -> Settings (slot 3) -> scroll to the Service row -> Service (PIN).
void tapSettingsServiceRow(FermentationApplication& application,
                           FermentationTouchWorkspace& workspace,
                           std::uint64_t nowMs) {
    if (workspace.page() != FermentationUiPage::Settings) {
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Home);
        static_cast<void>(
            touchUi(application, workspace, bottomSlot(3U), nowMs));
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Settings);
    }
    while (workspace.view(application.uiSnapshot()).pager.currentIndex < 3U) {
        nowMs += 10U;
        static_cast<void>(
            touchUi(application, workspace, bottomSlot(2U), nowMs));
    }
    // Rows 3-5 visible: network, web access, service.
    static_cast<void>(
        touchUi(application, workspace, contentCell(2U, 0U), nowMs + 10U));
}

// PIN pad row 0 holds 1 2 3 4 5 6 7 8 9 0.
void typePin(FermentationApplication& application,
             FermentationTouchWorkspace& workspace, const char* digits,
             std::uint64_t nowMs) {
    for (const char* digit = digits; *digit != '\0'; ++digit) {
        const auto value = static_cast<std::uint8_t>(*digit - '0');
        const auto column =
            static_cast<std::uint8_t>(value == 0U ? 9U : value - 1U);
        nowMs += 10U;
        static_cast<void>(
            touchUi(application, workspace, contentCell(0U, column), nowMs));
    }
}

void test_forgot_pin_entry_runs_the_whole_flow_through_touch() {
    OwningAppFixture fixture;
    fixture.application.setFactoryResetHoldMillis(kFactoryResetHoldMs);
    FermentationTouchWorkspace workspace;
    // The PIN page is reached through the real Settings path while the
    // service area is locked (Issue #188 A).
    auto snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_FALSE(snapshot.service.available);
    tapSettingsServiceRow(fixture.application, workspace, 100U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Pin);
    snapshot = fixture.application.uiSnapshot();
    TEST_ASSERT_TRUE(snapshot.factoryReset.available);
    TEST_ASSERT_TRUE(workspace.view(snapshot).slotActions[3] ==
                     FermentationUiWorkspaceSlotAction::FactoryResetBegin);

    // "PIN forgotten?" starts the flow without any PIN entry.
    auto step = factoryResetTouch(fixture.application, workspace, true, 3U,
                                  true, 1000U);
    TEST_ASSERT_TRUE(step.dispatch.commandResult.has_value());
    TEST_ASSERT_TRUE(step.dispatch.commandResult->category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::FactoryReset);
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Warning);
    static_cast<void>(factoryResetTouch(fixture.application, workspace, false,
                                        3U, false, 1100U));
    // Warning -> Confirm -> Hold, one deliberate tap each.
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        2U, true, 1200U));
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Confirm);
    static_cast<void>(factoryResetTouch(fixture.application, workspace, false,
                                        2U, false, 1300U));
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        2U, true, 1400U));
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    static_cast<void>(factoryResetTouch(fixture.application, workspace, false,
                                        2U, false, 1500U));

    // The long press counts only on the hold slot and only if continuous.
    const std::uint64_t t0 = 5000U;
    static_cast<void>(
        factoryResetTouch(fixture.application, workspace, true, 1U, true, t0));
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        1U, false,
                                        t0 + kFactoryResetHoldMs - 1U));
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    // Sliding off the hold slot releases the long press.
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        3U, false, t0 + kFactoryResetHoldMs));
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        1U, false,
                                        t0 + kFactoryResetHoldMs + 10U));
    static_cast<void>(factoryResetTouch(
        fixture.application, workspace, true, 1U, false,
        t0 + kFactoryResetHoldMs + 10U + kFactoryResetHoldMs - 1U));
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    // Releasing the contact also restarts the count.
    static_cast<void>(factoryResetTouch(fixture.application, workspace, false,
                                        1U, false,
                                        t0 + 3U * kFactoryResetHoldMs));
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        1U, false,
                                        t0 + 4U * kFactoryResetHoldMs));
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    static_cast<void>(
        factoryResetTouch(fixture.application, workspace, true, 1U, false,
                          t0 + 4U * kFactoryResetHoldMs + kFactoryResetHoldMs));
    const auto done = fixture.application.uiSnapshot();
    TEST_ASSERT_TRUE(done.factoryReset.stage == FactoryResetStage::Finished);
    TEST_ASSERT_TRUE(done.factoryReset.outcome ==
                     FactoryResetOutcome::Completed);
    // Acknowledging the result returns to the home page and closes the flow.
    static_cast<void>(factoryResetTouch(fixture.application, workspace, false,
                                        0U, false,
                                        t0 + 6U * kFactoryResetHoldMs));
    static_cast<void>(factoryResetTouch(fixture.application, workspace, true,
                                        0U, true,
                                        t0 + 7U * kFactoryResetHoldMs));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Home);
    TEST_ASSERT_TRUE(fixture.application.uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Idle);
}

void test_safe_boot_entry_and_every_exit_end_the_flow_without_a_reset() {
    OwningAppFixture fixture;
    fixture.application.setFactoryResetHoldMillis(kFactoryResetHoldMs);
    FermentationTouchWorkspace workspace;
    auto snapshot = fixture.application.uiSnapshot();
    // SAFE_BOOT home: its own local entry, independent of the service area.
    snapshot.home.mode = FermentationHomeMode::Recovery;
    snapshot.home.processState = ProcessState::SafeBoot;
    snapshot.service.available = false;
    const auto home = workspace.view(snapshot);
    TEST_ASSERT_TRUE(home.slotActions[0] ==
                     FermentationUiWorkspaceSlotAction::FactoryResetBegin);
    TEST_ASSERT_TRUE(home.bottomSlots[0].enabled);
    // The reset is offered, so it is not listed as unavailable.
    for (const auto capability : home.unavailableCapabilities) {
        TEST_ASSERT_TRUE(
            capability !=
            FermentationUiSafeBootCapability::PersistentFactoryReset);
    }
    const auto press = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 0U});
    TEST_ASSERT_TRUE(press.factoryReset.has_value());
    const auto dispatched =
        dispatchWorkspacePress(fixture.application, snapshot, press, 1000U);
    TEST_ASSERT_TRUE(dispatched.commandResult.has_value());
    TEST_ASSERT_TRUE(fixture.application.factoryResetView(0U).stage ==
                     FactoryResetStage::Warning);

    // The generic Back target leaves the page and cancels the armed flow.
    snapshot = fixture.application.uiSnapshot();
    const auto back = workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::Back, 0U});
    TEST_ASSERT_TRUE(back.factoryReset.has_value());
    static_cast<void>(
        dispatchWorkspacePress(fixture.application, snapshot, back, 1100U));
    TEST_ASSERT_TRUE(fixture.application.factoryResetView(0U).stage ==
                     FactoryResetStage::Idle);

    // Without the owner's hold parameter the entry is offered nowhere.
    fixture.application.setFactoryResetHoldMillis(std::nullopt);
    snapshot = fixture.application.uiSnapshot();
    snapshot.home.mode = FermentationHomeMode::Recovery;
    snapshot.home.processState = ProcessState::SafeBoot;
    TEST_ASSERT_FALSE(workspace.view(snapshot).bottomSlots[0].enabled);
    workspace.setPage(FermentationUiPage::Pin);
    TEST_ASSERT_FALSE(workspace.view(snapshot).bottomSlots[3].enabled);
}

// Issue #19 review B1: the regression runs on the REAL loop decision
// (`touchLoopAction`, the one function the firmware loop branches on). A
// release that never reaches the application used to leave the old start time
// armed, so a later short contact could trigger the reset.
void test_interrupted_hold_never_survives_a_pause_in_the_real_loop_decision() {
    WebAccessFixture fixture;
    fixture.application.setFactoryResetHoldMillis(5000U);
    FermentationTouchWorkspace workspace;
    const auto packs = makeFermentationUiTextPacks();
    const auto epochOf = [&fixture] {
        const auto scan = ConfigurationBootstrapStore(fixture.store).scan();
        TEST_ASSERT_TRUE(scan.loaded.has_value());
        return scan.loaded->record.storageEpoch.value();
    };

    // One iteration of the UI loop with the given touch sample.
    const auto loopStep = [&](bool contactHeld, std::uint8_t slot, bool fresh,
                              std::uint64_t nowMs) {
        const auto snapshot = fixture.application.uiSnapshot();
        switch (touchLoopAction(contactHeld, snapshot)) {
            case TouchLoopAction::ProcessContact:
                static_cast<void>(processWorkspaceTouch(
                    fixture.application, workspace, snapshot, packs,
                    device_platform::LocaleId{"en"}, nullptr,
                    device_platform::DeviceUiNetworkStatus::Unavailable, {},
                    true, bottomX(slot), kBottomY, fresh, nowMs));
                break;
            case TouchLoopAction::ReleaseFactoryResetHold:
                releaseFactoryResetHold(fixture.application, nowMs);
                break;
            case TouchLoopAction::None:
                break;
        }
    };
    const auto stage = [&fixture] {
        return fixture.application.uiSnapshot().factoryReset.stage;
    };

    // Reach the hold stage through the real taps.
    workspace.setPage(FermentationUiPage::Pin);
    loopStep(true, 3U, true, 100U);
    loopStep(false, 0U, false, 150U);
    loopStep(true, 2U, true, 200U);
    loopStep(false, 0U, false, 250U);
    loopStep(true, 2U, true, 300U);
    loopStep(false, 0U, false, 350U);
    TEST_ASSERT_TRUE(stage() == FactoryResetStage::Hold);
    const auto epochBefore = epochOf();

    // First, partial hold (3 s of 5 s), then the release.
    loopStep(true, 1U, true, 10000U);
    loopStep(true, 1U, false, 11500U);
    loopStep(true, 1U, false, 13000U);
    loopStep(false, 0U, false, 13100U);
    // Long pause (idle iterations), then a short new contact.
    loopStep(false, 0U, false, 60000U);
    loopStep(true, 1U, true, 70000U);
    loopStep(true, 1U, false, 70100U);
    TEST_ASSERT_TRUE(stage() == FactoryResetStage::Hold);
    TEST_ASSERT_EQUAL_UINT64(epochBefore, epochOf());
    TEST_ASSERT_EQUAL_UINT32(
        0U, static_cast<std::uint32_t>(fixture.network.stopCallCount()));
    TEST_ASSERT_EQUAL_UINT32(
        0U, static_cast<std::uint32_t>(fixture.http.stopCalls));

    // Sliding off the hold target and cancelling never resets either.
    loopStep(true, 3U, false, 70200U);
    loopStep(true, 1U, false, 70300U);
    loopStep(true, 1U, false, 75200U);
    TEST_ASSERT_TRUE(stage() == FactoryResetStage::Hold);
    TEST_ASSERT_EQUAL_UINT64(epochBefore, epochOf());

    // Only 5000 ms of uninterrupted contact on the hold target trigger it.
    loopStep(false, 0U, false, 80000U);
    loopStep(true, 1U, true, 90000U);
    loopStep(true, 1U, false, 94999U);
    TEST_ASSERT_TRUE(stage() == FactoryResetStage::Hold);
    TEST_ASSERT_EQUAL_UINT64(epochBefore, epochOf());
    loopStep(true, 1U, false, 95000U);
    TEST_ASSERT_TRUE(stage() == FactoryResetStage::Finished);
    TEST_ASSERT_EQUAL_UINT64(epochBefore + 1U, epochOf());
    TEST_ASSERT_EQUAL_UINT32(
        1U, static_cast<std::uint32_t>(fixture.network.stopCallCount()));
    TEST_ASSERT_EQUAL_UINT32(
        1U, static_cast<std::uint32_t>(fixture.http.stopCalls));
}

// Issue #19 S1 (SIM-19-S1-06): the restricted no-runtime home page gains only
// the reset entry on slot 0; every other slot keeps its existing contract.
void test_restricted_no_runtime_home_adds_only_the_reset_entry() {
    OwningAppFixture fixture;
    fixture.application.setFactoryResetHoldMillis(5000U);
    FermentationTouchWorkspace workspace;
    auto base = fixture.application.uiSnapshot();
    base.home.mode = FermentationHomeMode::Restricted;
    base.home.processState = ProcessState::Boot;
    base.factoryReset.recoveryEntry = false;
    base.factoryReset.available = true;
    auto admitted = base;
    admitted.factoryReset.recoveryEntry = true;

    const auto before = workspace.view(base);
    const auto after = workspace.view(admitted);
    TEST_ASSERT_TRUE(after.slotActions[0] ==
                     FermentationUiWorkspaceSlotAction::FactoryResetBegin);
    TEST_ASSERT_TRUE(after.bottomSlots[0].enabled);
    TEST_ASSERT_TRUE(before.slotActions[0] !=
                     FermentationUiWorkspaceSlotAction::FactoryResetBegin);
    for (std::size_t slot = 1U; slot < 4U; ++slot) {
        TEST_ASSERT_TRUE(after.slotActions[slot] == before.slotActions[slot]);
        TEST_ASSERT_EQUAL(before.bottomSlots[slot].enabled,
                          after.bottomSlots[slot].enabled);
    }
    // The existing contract: status stays readable, the program list is
    // reachable at Boot, the service slot stays disabled.
    TEST_ASSERT_TRUE(after.bottomSlots[1].enabled);
    TEST_ASSERT_TRUE(after.bottomSlots[2].enabled);
    TEST_ASSERT_FALSE(after.bottomSlots[3].enabled);
    // Without the recovery-core admission nothing is added.
    admitted.factoryReset.recoveryEntry = false;
    TEST_ASSERT_TRUE(workspace.view(admitted).slotActions[0] !=
                     FermentationUiWorkspaceSlotAction::FactoryResetBegin);
}

// ---- Issue #188 A: local Service-PIN and local service lease (C1) ---------

constexpr std::uint64_t kLocalServiceInactivityMs = 10U * 60U * 1000U;

// Authentication stack plus a restartable Application on the same store.
struct LocalServiceFixture {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource timeSource;
    device_platform_test_support::MockNetworkLifecycle network;
    device_platform_test_support::MockSecureRandomSource randomSource;
    MockHttpServerLifecycle http;
    TestKdf kdf;
    std::optional<FermentationApplication> application;

    LocalServiceFixture() {
        TEST_ASSERT_TRUE(platform.begin({true}));
        timeSource.setUnixTimeSeconds(1'700'000'000LL);
        start();
    }

    void start() {
        application.emplace();
        TEST_ASSERT_TRUE(application->begin(platform, store, timeZoneResolver,
                                            timeSource, network, http,
                                            randomSource, kdf));
    }

    void restart() {
        application.reset();
        store.restart();
        start();
    }

    void provision() {
        TEST_ASSERT_TRUE(application->openWebProvisioningWindow());
        TEST_ASSERT_TRUE(application->provisionWebAccess(
                             WebProvisionMode::Disable, "", "1234") ==
                         WebProvisionStatus::Provisioned);
    }

    [[nodiscard]] FermentationApplication& app() { return *application; }
    [[nodiscard]] bool serviceAvailable() {
        return application->uiSnapshot().service.available;
    }
};

void assertPinStatus(LocalServicePinStatus expected,
                     const LocalServicePinResult& result) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected),
                          static_cast<int>(result.status));
}

void test_local_service_pin_grants_the_lease_only_after_a_correct_pin() {
    LocalServiceFixture fixture;
    fixture.provision();
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    assertPinStatus(LocalServicePinStatus::Invalid,
                    fixture.app().verifyLocalServicePin("9999"));
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
}

void test_local_service_lockout_holds_during_the_wait_and_after_restart() {
    LocalServiceFixture fixture;
    fixture.provision();
    LocalServicePinResult last;
    for (int attempt = 0; attempt < 3; ++attempt) {
        last = fixture.app().verifyLocalServicePin("9999");
    }
    assertPinStatus(LocalServicePinStatus::LockedOut, last);
    TEST_ASSERT_TRUE(last.retryAfterMs > 0U);
    // The correct PIN does not open the service area during the lockout.
    const auto blocked = fixture.app().verifyLocalServicePin("1234");
    assertPinStatus(LocalServicePinStatus::LockedOut, blocked);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());

    // The persisted lockout survives a restart; no lease comes back.
    fixture.restart();
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    assertPinStatus(LocalServicePinStatus::LockedOut,
                    fixture.app().verifyLocalServicePin("1234"));
    fixture.timeSource.advanceMonotonicMillis(31U * 1000U);
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
}

void test_local_service_pin_without_provisioning_runs_no_kdf() {
    LocalServiceFixture fixture;
    const auto callsBefore = fixture.kdf.calls;
    assertPinStatus(LocalServicePinStatus::NotProvisioned,
                    fixture.app().verifyLocalServicePin("1234"));
    TEST_ASSERT_EQUAL_UINT(callsBefore, fixture.kdf.calls);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_local_service_pin_is_refused_outside_validated_standby() {
    LocalServiceFixture fixture;
    fixture.provision();
    const auto callsBefore = fixture.kdf.calls;
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), true);
    assertPinStatus(LocalServicePinStatus::NotAllowedInState,
                    fixture.app().verifyLocalServicePin("1234"));
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), false);

    for (const auto state : {ProcessState::Fault, ProcessState::SafeBoot,
                             ProcessState::RecoveryEvaluation}) {
        auto& runtime =
            FermentationApplicationTestAccess::runtimeState(fixture.app());
        const auto saved = runtime.processState.state;
        runtime.processState.state = state;
        assertPinStatus(LocalServicePinStatus::NotAllowedInState,
                        fixture.app().verifyLocalServicePin("1234"));
        runtime.processState.state = saved;
    }
    FermentationApplicationTestAccess::setRecoveryDisposition(
        fixture.app(), RecoveryDisposition::WaitingForTrustedTime);
    assertPinStatus(LocalServicePinStatus::NotAllowedInState,
                    fixture.app().verifyLocalServicePin("1234"));
    FermentationApplicationTestAccess::setRecoveryDisposition(fixture.app(),
                                                              std::nullopt);
    // Every refusal was decided before the KDF and any auth write.
    TEST_ASSERT_EQUAL_UINT(callsBefore, fixture.kdf.calls);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_local_service_pin_refuses_a_run_started_during_the_check() {
    LocalServiceFixture fixture;
    fixture.provision();
    fixture.kdf.onDerive = [&fixture] {
        FermentationApplicationTestAccess::setActiveManualRun(fixture.app(),
                                                              true);
    };
    assertPinStatus(LocalServicePinStatus::NotAllowedInState,
                    fixture.app().verifyLocalServicePin("1234"));
    fixture.kdf.onDerive = nullptr;
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), false);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_local_service_lease_ends_after_ten_minutes_without_activity() {
    LocalServiceFixture fixture;
    fixture.provision();
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    fixture.timeSource.advanceMonotonicMillis(kLocalServiceInactivityMs - 1U);
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
    // Relevant activity restarts the inactivity window.
    fixture.app().noteLocalServiceActivity();
    fixture.timeSource.advanceMonotonicMillis(kLocalServiceInactivityMs - 1U);
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
    fixture.timeSource.advanceMonotonicMillis(1U);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    // Activity after the expiry never resurrects the lease.
    fixture.app().noteLocalServiceActivity();
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_local_service_sign_out_ends_the_lease() {
    LocalServiceFixture fixture;
    fixture.provision();
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    fixture.app().endLocalServiceSession();
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_local_service_lease_ends_for_good_when_standby_is_left() {
    LocalServiceFixture fixture;
    fixture.provision();
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), true);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    fixture.app().update();
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), false);
    // Back in STANDBY the PIN is needed again.
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_local_service_lease_ends_on_service_required_and_recovery() {
    LocalServiceFixture fixture;
    fixture.provision();
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    FermentationApplicationTestAccess::setRecoveryDisposition(
        fixture.app(), RecoveryDisposition::RecoveryRejectedOrFailClosed);
    // The predicate alone already keeps the lease from acting ...
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    // ... and the next update() ends it for good.
    fixture.app().update();
    FermentationApplicationTestAccess::setRecoveryDisposition(fixture.app(),
                                                              std::nullopt);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());

    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    const auto callsBefore = fixture.kdf.calls;
    // ServiceRequired while the run state still reports Standby.
    FermentationApplicationTestAccess::requireService(fixture.app());
    TEST_ASSERT_TRUE(
        FermentationApplicationTestAccess::runtimeState(fixture.app())
            .processState.state == ProcessState::Standby);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    assertPinStatus(LocalServicePinStatus::NotAllowedInState,
                    fixture.app().verifyLocalServicePin("1234"));
    TEST_ASSERT_EQUAL_UINT(callsBefore, fixture.kdf.calls);
}

void test_local_service_lease_ends_on_authentication_reinitialisation() {
    LocalServiceFixture fixture;
    fixture.provision();
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
    FermentationApplicationTestAccess::reinitializeAuthentication(
        fixture.app());
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    // The re-initialised domain still knows the PIN.
    assertPinStatus(LocalServicePinStatus::Authorized,
                    fixture.app().verifyLocalServicePin("1234"));
}

// ---- Issue #188 A: Service-PIN end to end through the touch path (C2) -----

device_platform::StorageEpoch currentEpoch(LocalServiceFixture& fixture) {
    const auto scan = ConfigurationBootstrapStore(fixture.store).scan();
    TEST_ASSERT_TRUE(scan.loaded.has_value());
    return scan.loaded->record.storageEpoch;
}

AuthenticationCredentialRecord credentials(LocalServiceFixture& fixture) {
    const auto read = AuthenticationRecordStore(fixture.store)
                          .readCredentials(currentEpoch(fixture));
    TEST_ASSERT_TRUE(read.value.has_value());
    return *read.value;
}

void pressConfirm(LocalServiceFixture& fixture,
                  FermentationTouchWorkspace& workspace, std::uint64_t nowMs) {
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), nowMs));
}

void test_touch_service_row_without_lease_opens_the_pin_entry() {
    LocalServiceFixture fixture;
    FermentationTouchWorkspace workspace;
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Pin);
    const auto view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(view.pinEntry.has_value());
    TEST_ASSERT_EQUAL_UINT8(0U, view.pinEntry->digitCount);
    TEST_ASSERT_TRUE(view.slotActions[2] ==
                     FermentationUiWorkspaceSlotAction::ServicePinCommit);
    TEST_ASSERT_FALSE(view.bottomSlots[2].enabled);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_touch_correct_pin_opens_the_protected_service_page() {
    LocalServiceFixture fixture;
    fixture.provision();
    FermentationTouchWorkspace workspace;
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    typePin(fixture.app(), workspace, "1234", 200U);
    TEST_ASSERT_EQUAL_UINT8(
        4U, workspace.view(fixture.app().uiSnapshot()).pinEntry->digitCount);
    pressConfirm(fixture, workspace, 400U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
    const auto view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_FALSE(view.blockedReason.has_value());
    TEST_ASSERT_TRUE(view.slotActions[1] ==
                     FermentationUiWorkspaceSlotAction::ServiceSignOut);
    TEST_ASSERT_TRUE(view.bottomSlots[3].enabled);  // recovery (G5)
    // Back returns to Settings; with the lease the row opens Service again.
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(0U), 500U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Settings);
    tapSettingsServiceRow(fixture.app(), workspace, 600U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    // Sign-out ends the lease; the page is locked again.
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(1U), 700U));
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
    TEST_ASSERT_TRUE(
        workspace.view(fixture.app().uiSnapshot()).slotActions[1] ==
        FermentationUiWorkspaceSlotAction::NavigatePin);
}

void test_touch_wrong_pin_and_lockout_keep_the_service_area_locked() {
    LocalServiceFixture fixture;
    fixture.provision();
    fixture.app().setFactoryResetHoldMillis(kFactoryResetHoldMs);
    FermentationTouchWorkspace workspace;
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    typePin(fixture.app(), workspace, "9999", 200U);
    pressConfirm(fixture, workspace, 300U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Pin);
    auto view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_EQUAL_UINT8(0U, view.pinEntry->digitCount);
    TEST_ASSERT_TRUE(view.pinEntry->message ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("pin-wrong")});
    for (std::uint64_t attempt = 0U; attempt < 2U; ++attempt) {
        typePin(fixture.app(), workspace, "9999", 400U + attempt * 100U);
        pressConfirm(fixture, workspace, 480U + attempt * 100U);
    }
    view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(view.pinEntry->message ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("pin-locked")});
    TEST_ASSERT_FALSE(view.bottomSlots[2].enabled);  // confirm
    TEST_ASSERT_TRUE(view.bottomSlots[3].enabled);   // forgot-pin
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_touch_diagnostics_route_needs_the_pin_and_returns_to_service() {
    LocalServiceFixture fixture;
    fixture.provision();
    FermentationTouchWorkspace workspace;
    // Home -> Status -> Diagnostics -> Service without a lease: locked.
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), 100U));
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), 110U));
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(3U), 120U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    auto view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(view.blockedReason.has_value());
    TEST_ASSERT_TRUE(view.slotActions[1] ==
                     FermentationUiWorkspaceSlotAction::NavigatePin);
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);  // recovery locked
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(1U), 130U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Pin);
    typePin(fixture.app(), workspace, "1234", 200U);
    pressConfirm(fixture, workspace, 300U);
    // Back on that Service page, no second Service page in the stack.
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(0U), 400U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Diagnostics);
}

void test_touch_forgot_pin_in_lockout_and_cancel_change_nothing() {
    LocalServiceFixture fixture;
    fixture.provision();
    fixture.app().setFactoryResetHoldMillis(kFactoryResetHoldMs);
    FermentationTouchWorkspace workspace;
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    for (std::uint64_t attempt = 0U; attempt < 3U; ++attempt) {
        typePin(fixture.app(), workspace, "9999", 200U + attempt * 100U);
        pressConfirm(fixture, workspace, 280U + attempt * 100U);
    }
    // Lockout writes are legitimate; the reference is taken afterwards.
    const auto recordBefore = credentials(fixture);
    const auto epochBefore = currentEpoch(fixture);
    const auto revisionsBefore = fixture.app().uiSnapshot().revisions;
    const auto networkStopsBefore = fixture.network.stopCallCount();
    const auto httpStopsBefore = fixture.http.stopCalls;
    // "PIN forgotten?" without any entry, independent of the lockout.
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(3U), 600U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::FactoryReset);
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Warning);
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(0U), 700U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Pin);
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Idle);
    // No reset, bootstrap, configuration or authentication mutation.
    TEST_ASSERT_TRUE(currentEpoch(fixture) == epochBefore);
    TEST_ASSERT_EQUAL_UINT(networkStopsBefore, fixture.network.stopCallCount());
    TEST_ASSERT_EQUAL_UINT(httpStopsBefore, fixture.http.stopCalls);
    const auto revisionsAfter = fixture.app().uiSnapshot().revisions;
    TEST_ASSERT_TRUE(revisionsAfter.expectedUserConfigurationRevision ==
                     revisionsBefore.expectedUserConfigurationRevision);
    TEST_ASSERT_TRUE(revisionsAfter.expectedProgramCatalogRevision ==
                     revisionsBefore.expectedProgramCatalogRevision);
    const auto recordAfter = credentials(fixture);
    TEST_ASSERT_EQUAL_UINT64(recordBefore.recordSequence,
                             recordAfter.recordSequence);
    TEST_ASSERT_TRUE(recordBefore.servicePinLockout ==
                     recordAfter.servicePinLockout);
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

// Issue #19 A: unlock the service area through the real PIN page and return
// the workspace on the unlocked service page.
void openUnlockedServicePage(LocalServiceFixture& fixture,
                             FermentationTouchWorkspace& workspace) {
    fixture.provision();
    fixture.app().setFactoryResetHoldMillis(kFactoryResetHoldMs);
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    typePin(fixture.app(), workspace, "1234", 200U);
    pressConfirm(fixture, workspace, 400U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    TEST_ASSERT_TRUE(fixture.serviceAvailable());
}

// SIM-19-A-05: service page -> factory reset -> warning -> confirm -> hold,
// through the real touch adapter; the lease stays alive across the dialog.
void test_touch_service_page_runs_the_pin_protected_reset() {
    LocalServiceFixture fixture;
    FermentationTouchWorkspace workspace;
    openUnlockedServicePage(fixture, workspace);
    const auto epochBefore = currentEpoch(fixture);

    auto view = workspace.view(fixture.app().uiSnapshot());
    // Slot 2 offers the reset, `recovery` stays the run recovery.
    TEST_ASSERT_TRUE(
        view.slotActions[2] ==
        FermentationUiWorkspaceSlotAction::FactoryResetBeginPinProtected);
    TEST_ASSERT_TRUE(view.bottomSlots[2].enabled);
    TEST_ASSERT_TRUE(view.slotActions[3] ==
                     FermentationUiWorkspaceSlotAction::NavigateRecovery);
    TEST_ASSERT_TRUE(view.slotActions[1] ==
                     FermentationUiWorkspaceSlotAction::ServiceSignOut);

    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), 500U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::FactoryReset);
    auto reset = fixture.app().uiSnapshot().factoryReset;
    TEST_ASSERT_TRUE(reset.stage == FactoryResetStage::Warning);
    TEST_ASSERT_TRUE(reset.kind == FactoryResetKind::PinProtected);
    // Each deliberate step is activity: 9 minutes between the steps exceed
    // the 10 minute inactivity window in total, not per step.
    fixture.timeSource.advanceMonotonicMillis(kLocalServiceInactivityMs -
                                              60000U);
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), 600U));
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Confirm);
    fixture.timeSource.advanceMonotonicMillis(kLocalServiceInactivityMs -
                                              60000U);
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), 700U));
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    TEST_ASSERT_TRUE(fixture.serviceAvailable());

    const std::uint64_t t0 = 5000U;
    static_cast<void>(
        factoryResetTouch(fixture.app(), workspace, true, 1U, true, t0));
    static_cast<void>(factoryResetTouch(fixture.app(), workspace, true, 1U,
                                        false, t0 + kFactoryResetHoldMs));
    const auto done = fixture.app().uiSnapshot();
    TEST_ASSERT_TRUE(done.factoryReset.stage == FactoryResetStage::Finished);
    TEST_ASSERT_TRUE(done.factoryReset.outcome ==
                     FactoryResetOutcome::Completed);
    TEST_ASSERT_TRUE(currentEpoch(fixture) != epochBefore);
}

// SIM-19-A-05: the `recovery` slot never starts the reset; the locked service
// page and the PIN page keep their contracts.
void test_touch_recovery_slot_and_locked_service_page_never_start_the_reset() {
    LocalServiceFixture fixture;
    FermentationTouchWorkspace workspace;
    openUnlockedServicePage(fixture, workspace);
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(3U), 500U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Recovery);
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Idle);

    // Signed out: slot 2 is the status page again and offers no reset.
    fixture.app().endLocalServiceSession();
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(0U), 600U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    const auto locked = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(locked.slotActions[2] ==
                     FermentationUiWorkspaceSlotAction::NavigateStatus);
    TEST_ASSERT_FALSE(
        fixture.app().uiSnapshot().factoryReset.pinProtectedAvailable);
}

// SIM-19-A-04: cancel and an interrupted hold never reach the core.
void test_touch_pin_protected_reset_cancel_and_interrupted_hold_change_nothing() {
    LocalServiceFixture fixture;
    FermentationTouchWorkspace workspace;
    openUnlockedServicePage(fixture, workspace);
    const auto epochBefore = currentEpoch(fixture);
    const auto networkStopsBefore = fixture.network.stopCallCount();
    const auto httpStopsBefore = fixture.http.stopCalls;

    // Cancel in the warning stage returns to the service page.
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(2U), 500U));
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(0U), 600U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Idle);

    // Hold stage: release, slide-off and a short re-contact never trigger.
    for (int step = 0; step < 3; ++step) {
        static_cast<void>(
            touchUi(fixture.app(), workspace, bottomSlot(2U),
                    700U + static_cast<std::uint64_t>(step) * 10U));
    }
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    const std::uint64_t t0 = 5000U;
    static_cast<void>(
        factoryResetTouch(fixture.app(), workspace, true, 1U, true, t0));
    static_cast<void>(factoryResetTouch(fixture.app(), workspace, true, 3U,
                                        false, t0 + kFactoryResetHoldMs));
    static_cast<void>(factoryResetTouch(fixture.app(), workspace, true, 1U,
                                        false, t0 + kFactoryResetHoldMs + 10U));
    static_cast<void>(factoryResetTouch(
        fixture.app(), workspace, true, 1U, false,
        t0 + kFactoryResetHoldMs + 10U + kFactoryResetHoldMs - 1U));
    static_cast<void>(factoryResetTouch(fixture.app(), workspace, false, 1U,
                                        false, t0 + 3U * kFactoryResetHoldMs));
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Hold);
    static_cast<void>(touchUi(fixture.app(), workspace, bottomSlot(0U), 9000U));
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                     FactoryResetStage::Idle);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    TEST_ASSERT_TRUE(currentEpoch(fixture) == epochBefore);
    TEST_ASSERT_EQUAL_UINT(networkStopsBefore, fixture.network.stopCallCount());
    TEST_ASSERT_EQUAL_UINT(httpStopsBefore, fixture.http.stopCalls);
}

void test_touch_forgot_pin_is_disabled_without_the_factory_reset_owner() {
    LocalServiceFixture fixture;
    fixture.app().setFactoryResetHoldMillis(std::nullopt);
    FermentationTouchWorkspace workspace;
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Pin);
    const auto view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(view.slotActions[3] ==
                     FermentationUiWorkspaceSlotAction::FactoryResetBegin);
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
}

void test_touch_expired_lease_locks_the_open_service_page() {
    LocalServiceFixture fixture;
    fixture.provision();
    FermentationTouchWorkspace workspace;
    tapSettingsServiceRow(fixture.app(), workspace, 100U);
    typePin(fixture.app(), workspace, "1234", 200U);
    pressConfirm(fixture, workspace, 300U);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
    fixture.timeSource.advanceMonotonicMillis(kLocalServiceInactivityMs);
    const auto view = workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(view.blockedReason.has_value());
    TEST_ASSERT_TRUE(view.slotActions[1] ==
                     FermentationUiWorkspaceSlotAction::NavigatePin);
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
}

void test_provisional_vector_threshold_and_repeated_skip_release_evidence() {
    UiMemoryGate gate(kUiMinimumLargestBlockBytes,
                      kUiLargestBlockResumeMarginBytes);
    auto block = kUiMinimumLargestBlockBytes - 1U;
    const auto measure = [&] { return block; };
    TEST_ASSERT_FALSE(gate.allowStep(measure, 0U));
    block = kUiMinimumLargestBlockBytes;
    TEST_ASSERT_FALSE(gate.allowStep(measure, 1U));
    block += kUiLargestBlockResumeMarginBytes;
    TEST_ASSERT_TRUE(gate.allowStep(measure, 2U));

    UiResetHoldContactGate contact;
    contact.skipped(100U);
    TEST_ASSERT_FALSE(contact.observe(true, false, 101U));
    // A further skip invalidates even an already observed release.
    contact.skipped(102U);
    TEST_ASSERT_FALSE(contact.observe(false, true, 103U));
    TEST_ASSERT_FALSE(contact.observe(true, false, 101U));
    TEST_ASSERT_FALSE(contact.observe(true, false, std::nullopt));
    TEST_ASSERT_FALSE(contact.observe(true, false, 104U));
    // A contact from the same/older sample cannot reuse that release.
    TEST_ASSERT_FALSE(contact.observe(false, true, 104U));
    TEST_ASSERT_TRUE(contact.observe(false, true, 105U));
}

void test_memory_gate_hysteresis_and_skip_log_interval() {
    UiMemoryGate gate(100U, 20U);
    std::size_t block = 100U;
    const auto measure = [&] { return block; };
    TEST_ASSERT_TRUE(gate.allowStep(measure, 0U));
    block = 99U;
    TEST_ASSERT_FALSE(gate.allowStep(measure, 1U));
    TEST_ASSERT_TRUE(gate.logSkip());
    block = 119U;
    TEST_ASSERT_FALSE(gate.allowStep(measure, 10000U));
    TEST_ASSERT_FALSE(gate.logSkip());
    TEST_ASSERT_FALSE(gate.allowStep(measure, 10001U));
    TEST_ASSERT_TRUE(gate.logSkip());
    block = 120U;
    TEST_ASSERT_TRUE(gate.allowStep(measure, 10002U));
    TEST_ASSERT_FALSE(gate.logSkip());
    block = 100U;
    TEST_ASSERT_TRUE(gate.allowStep(measure, 10003U));
    TEST_ASSERT_EQUAL_UINT64(3U, gate.skippedSteps());
}

void test_memory_skip_requires_observed_release_and_new_hold_for_a_and_b() {
    for (const bool variantA : {false, true}) {
        LocalServiceFixture fixture;
        FermentationTouchWorkspace workspace;
        if (variantA) {
            openUnlockedServicePage(fixture, workspace);
            fixture.app().setFactoryResetHoldMillis(5000U);
            static_cast<void>(
                touchUi(fixture.app(), workspace, bottomSlot(2U), 500U));
        } else {
            fixture.app().setFactoryResetHoldMillis(5000U);
            workspace.setPage(FermentationUiPage::Pin);
            static_cast<void>(factoryResetTouch(fixture.app(), workspace, true,
                                                3U, true, 500U));
        }
        fixture.app().setFactoryResetHoldMillis(5000U);
        static_cast<void>(
            touchUi(fixture.app(), workspace, bottomSlot(2U), 600U));
        static_cast<void>(
            touchUi(fixture.app(), workspace, bottomSlot(2U), 700U));
        TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                         FactoryResetStage::Hold);
        const auto epochBefore = currentEpoch(fixture);
        const auto networkStops = fixture.network.stopCallCount();
        const auto httpStops = fixture.http.stopCalls;
        UiMemoryGate memory(100U, 20U);
        UiResetHoldContactGate contact;
        UiRenderGate render;
        std::size_t block = 120U;
        const auto packs = makeFermentationUiTextPacks();
        const auto step = [&](std::uint64_t now, bool held, bool release,
                              std::optional<std::uint64_t> sampledAt) {
            if (!beginProductUiStep(
                    memory, contact, [&] { return block; }, now, fixture.app(),
                    render, workspace))
                return;
            const bool allowed = contact.observe(release, held, sampledAt);
            static_cast<void>(processWorkspaceTouch(
                fixture.app(), workspace, render.snapshot(), packs,
                device_platform::LocaleId{"en"}, nullptr,
                device_platform::DeviceUiNetworkStatus::Unavailable, {}, held,
                bottomX(1U), kBottomY, false, now, allowed));
        };
        step(10000U, true, false, 10000U);
        step(12000U, true, false, 12000U);
        block = 99U;
        step(13000U, true, false, 13000U);
        block = 120U;
        step(20000U, true, false, 20000U);
        step(26000U, true, false, 26000U);         // >5 s resumed, same finger
        step(27000U, false, false, std::nullopt);  // error/timeout/uncalibrated
        step(28000U, false, true, 12999U);         // cached pre-skip NoContact
        step(34000U, true, false, 34000U);
        TEST_ASSERT_TRUE(epochBefore == currentEpoch(fixture));
        TEST_ASSERT_EQUAL_UINT32(networkStops, fixture.network.stopCallCount());
        TEST_ASSERT_EQUAL_UINT32(httpStops, fixture.http.stopCalls);
        TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                         FactoryResetStage::Hold);
        step(35000U, false, true, 35000U);
        step(36000U, true, false, 36000U);
        step(40999U, true, false, 40999U);
        TEST_ASSERT_TRUE(epochBefore == currentEpoch(fixture));
        step(41000U, true, false, 41000U);
        const auto epochAfter = currentEpoch(fixture);
        TEST_ASSERT_TRUE(epochAfter != epochBefore);
        TEST_ASSERT_TRUE(fixture.app().uiSnapshot().factoryReset.stage ==
                         FactoryResetStage::Finished);
        step(47000U, true, false, 47000U);
        TEST_ASSERT_TRUE(epochAfter == currentEpoch(fixture));
    }
}

// ---- #28: local sensor administration end to end (real touch path, real
// ConfigurationService on the simulated persistent store; synthetic data) -----

namespace sensor_admin_e2e {

constexpr device_platform::OneWireRom kAir = 0x160100000000FF28ULL;
constexpr device_platform::OneWireRom kHeat = 0xF40200000000FF28ULL;
constexpr device_platform::OneWireRom kProbe1 = 0x8B1100000000FF28ULL;
constexpr device_platform::OneWireRom kProbe2 = 0x691200000000FF28ULL;
constexpr device_platform::OneWireRom kSpareAir = 0xD100000000000A28ULL;
constexpr device_platform::OneWireRom kSpareProduct = 0xE600000000000B28ULL;

device_platform::SensorOffset offsetOf(double celsius) {
    return device_platform::SensorOffset::create(celsius).offset.value();
}

SensorCommissioningRecord seedRecord(bool withProbe) {
    SensorCommissioningRecord record;
    record.chamberAir = SensorRomOffset{kAir, offsetOf(0.5)};
    record.heatsink = SensorRomOffset{kHeat, offsetOf(-0.25)};
    if (withProbe) {
        record.productProbes.push_back(
            SensorRomOffset{kProbe1, offsetOf(0.125)});
    }
    return record;
}

device_platform::Ds18b20EnumerationReport enumeration(
    device_platform::OneWireRom productRom = kSpareProduct) {
    using device_platform::Ds18b20DriverResult;
    device_platform::Ds18b20EnumerationReport report;
    report.bindingValid = true;
    report.expectedRomBus.presence = Ds18b20DriverResult::Ok;
    report.expectedRomBus.enumeration.result = Ds18b20DriverResult::Ok;
    report.expectedRomBus.enumeration.roms = {kAir, kHeat, kSpareAir, 0U};
    report.expectedRomBus.enumeration.count = 3U;
    report.singleDeviceBus.presence = Ds18b20DriverResult::Ok;
    report.singleDeviceBus.enumeration.result = Ds18b20DriverResult::Ok;
    // Exactly one device on the product bus (several would be a wrong
    // connection): a spare probe, not the registered one.
    report.singleDeviceBus.enumeration.roms = {productRom, 0U, 0U, 0U};
    report.singleDeviceBus.enumeration.count = 1U;
    return report;
}

struct Fixture : LocalServiceFixture {
    FermentationTouchWorkspace workspace;
    std::uint64_t now{1000U};

    explicit Fixture(bool writeAuthorized = true, bool withProbe = true,
                     bool seed = true) {
        provision();
        app().setSensorCommissioningWriteAuthorized(writeAuthorized);
        app().publishSensorEnumeration(enumeration());
        if (!seed) return;
        const auto seeded =
            app().applySensorCommissioning(seedRecord(withProbe), revision());
        TEST_ASSERT_TRUE(seeded.commit == ConfigurationCommitStatus::Activated);
    }

    std::optional<ServiceConfigurationRevision> revision() {
        const auto snapshot = app().sensorCommissioning();
        TEST_ASSERT_TRUE(snapshot.has_value());
        return snapshot->revision;
    }
    std::optional<SensorCommissioningRecord> record() {
        return app().sensorCommissioning()->record;
    }
    // A restart builds a new Application: the composition feature and the
    // sampler evidence are fed again, exactly as the boot composition does.
    void restartComposition(bool writeAuthorized = true) {
        restart();
        workspace = FermentationTouchWorkspace{};
        app().setSensorCommissioningWriteAuthorized(writeAuthorized);
        app().publishSensorEnumeration(enumeration());
    }
    void signIn() {
        TEST_ASSERT_TRUE(app().verifyLocalServicePin("1234").status ==
                         LocalServicePinStatus::Authorized);
    }
    WorkspaceTouchTickResult touch(const device_platform::DeviceUiTarget& t) {
        now += 10U;
        return touchUi(app(), workspace, t, now);
    }
    void openSensorList() {
        tapSettingsServiceRow(app(), workspace, now);
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
        touch(contentCell(0U, 0U));
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    }
    // Pager to the first line of the entry, then "edit".
    void beginEdit(std::size_t entry) {
        for (std::size_t line = 0U;
             line < entry * kFermentationUiSensorLinesPerEntry; ++line) {
            touch(bottomSlot(2U));
        }
        touch(bottomSlot(3U));
    }
};

void assertRecordEquals(const std::optional<SensorCommissioningRecord>& actual,
                        const SensorCommissioningRecord& expected) {
    TEST_ASSERT_TRUE(actual.has_value());
    TEST_ASSERT_TRUE(*actual == expected);
}

// Gate result of a direct command at the Application boundary (no workspace).
FermentationUiCommandResult directCommand(
    Fixture& fixture, const FermentationUiSensorCandidate& candidate,
    std::uint64_t sessionId,
    std::optional<ServiceConfigurationRevision> revision) {
    return FermentationUiCommandBridge::applySensorCommissioning(
        fixture.app(), {candidate, sessionId, revision});
}

FermentationUiSensorCandidate storedCandidate(Fixture& fixture) {
    return fixture.app().uiSnapshot().sensors.stored;
}

void assertDetail(const FermentationUiCommandResult& result,
                  FermentationUiDetailStatus expected) {
    TEST_ASSERT_TRUE(
        std::holds_alternative<FermentationUiDetailStatus>(result.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(expected),
        static_cast<int>(std::get<FermentationUiDetailStatus>(result.detail)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(FermentationUiCommandPhase::DecisionOnly),
        static_cast<int>(result.phase));
}

}  // namespace sensor_admin_e2e

void test_sensor_source_reflects_owner_state_session_and_enumeration() {
    using namespace sensor_admin_e2e;
    LocalServiceFixture raw;
    raw.provision();
    // Before anything is published the source says "not enumerated yet" and
    // the device default is read-only.
    auto sensors = raw.app().uiSnapshot().sensors;
    TEST_ASSERT_TRUE(sensors.configurationReadable);
    TEST_ASSERT_FALSE(sensors.recordPresent);
    TEST_ASSERT_FALSE(sensors.expectedRomBus.reported);
    TEST_ASSERT_FALSE(sensors.singleDeviceBus.reported);
    TEST_ASSERT_FALSE(sensors.writeAuthorized);
    TEST_ASSERT_FALSE(sensors.runBlocksEdit);
    Fixture fixture;
    sensors = fixture.app().uiSnapshot().sensors;
    TEST_ASSERT_TRUE(sensors.recordPresent && sensors.recordValid &&
                     sensors.recordFits);
    TEST_ASSERT_TRUE(sensors.writeAuthorized);
    TEST_ASSERT_TRUE(sensors.expectedRomBus.reported);
    TEST_ASSERT_EQUAL_UINT8(3U, sensors.expectedRomBus.count);
    TEST_ASSERT_EQUAL_UINT8(1U, sensors.singleDeviceBus.count);
    TEST_ASSERT_TRUE(sensors.bindingValid);
    TEST_ASSERT_TRUE(sensors.revision == fixture.revision());
    TEST_ASSERT_EQUAL_UINT64(kAir, sensors.stored.chamberAir.rom);
    TEST_ASSERT_EQUAL_DOUBLE(0.5, sensors.stored.chamberAir.offsetCelsius);
    TEST_ASSERT_EQUAL_UINT8(1U, sensors.stored.productCount);
    // The session id advances with every grant and every end, never reused.
    const auto id0 = sensors.sessionId;
    fixture.signIn();
    const auto id1 = fixture.app().uiSnapshot().sensors.sessionId;
    TEST_ASSERT_TRUE(id1 > id0);
    fixture.app().endLocalServiceSession();
    const auto id2 = fixture.app().uiSnapshot().sensors.sessionId;
    TEST_ASSERT_TRUE(id2 > id1);
    fixture.signIn();
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().sensors.sessionId > id2);
    // A running manual run blocks editing in the source.
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), true);
    TEST_ASSERT_TRUE(fixture.app().uiSnapshot().sensors.runBlocksEdit);
    FermentationApplicationTestAccess::setActiveManualRun(fixture.app(), false);
}

void test_sensor_read_view_needs_no_pin_and_edit_needs_the_lease() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    // Without a lease: Settings -> Service -> Sensors is reachable (read), the
    // edit slot is disabled with the service reason.
    tapSettingsServiceRow(fixture.app(), fixture.workspace, 100U);
    TEST_ASSERT_TRUE(fixture.workspace.page() == FermentationUiPage::Pin);
    // Back to Settings; reach the service page through the diagnostics route.
    fixture.touch(bottomSlot(0U));
    fixture.touch(bottomSlot(0U));
    TEST_ASSERT_TRUE(fixture.workspace.page() == FermentationUiPage::Home);
    fixture.touch(bottomSlot(2U));  // status
    fixture.touch(bottomSlot(2U));  // diagnostics
    fixture.touch(bottomSlot(3U));  // service
    TEST_ASSERT_TRUE(fixture.workspace.page() == FermentationUiPage::Service);
    fixture.touch(contentCell(0U, 0U));
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorList);
    auto view = fixture.workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
    TEST_ASSERT_TRUE(view.blockedReason ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("service-locked")});
    fixture.touch(bottomSlot(3U));
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(fixture.workspace.hasSensorCandidate());
    // With the lease the same slot opens the edit page.
    fixture.signIn();
    view = fixture.workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_TRUE(view.bottomSlots[3].enabled);
    fixture.touch(bottomSlot(3U));
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorEdit);
}

void test_sensor_edit_commit_and_reload_with_the_real_configuration_service() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    fixture.signIn();
    fixture.openSensorList();
    const auto before = fixture.revision();
    fixture.beginEdit(0U);  // chamber air
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorEdit);
    fixture.touch(contentCell(0U, 0U));  // next detected ROM
    fixture.touch(bottomSlot(2U));       // preview
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorPreview);
    // Nothing is written before the explicit confirmation.
    TEST_ASSERT_TRUE(fixture.revision() == before);
    assertRecordEquals(fixture.record(), seedRecord(true));
    fixture.touch(bottomSlot(3U));  // confirm
    // Result feedback on the list; the candidate is gone.
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(fixture.workspace.hasSensorCandidate());
    TEST_ASSERT_TRUE(
        fixture.workspace.view(fixture.app().uiSnapshot()).sensors->outcome ==
        FermentationUiSensorOutcome::Applied);
    // The new ROM starts with offset 0; everything else is untouched.
    auto expected = seedRecord(true);
    expected.chamberAir = SensorRomOffset{kSpareAir, offsetOf(0.0)};
    assertRecordEquals(fixture.record(), expected);
    TEST_ASSERT_TRUE(fixture.revision() != before);
    // Restart on the same store: the committed record is loaded again and the
    // sensor source shows it (commit and reload).
    const auto committedRevision = fixture.revision();
    fixture.restart();
    assertRecordEquals(fixture.record(), expected);
    TEST_ASSERT_TRUE(fixture.revision() == committedRevision);
    const auto reloaded = fixture.app().uiSnapshot().sensors;
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, reloaded.stored.chamberAir.rom);
    TEST_ASSERT_EQUAL_DOUBLE(0.0, reloaded.stored.chamberAir.offsetCelsius);
    // After the restart the old lease and session are gone.
    TEST_ASSERT_FALSE(fixture.serviceAvailable());
}

void test_sensor_offset_edit_through_the_keypad_commits_and_persists() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    fixture.signIn();
    fixture.openSensorList();
    fixture.beginEdit(1U);               // heatsink
    fixture.touch(contentCell(1U, 0U));  // offset row -> keypad
    TEST_ASSERT_TRUE(fixture.workspace.page() == FermentationUiPage::ValueEdit);
    fixture.touch(bottomSlot(2U));       // clear
    fixture.touch(contentCell(3U, 2U));  // +/-
    fixture.touch(contentCell(0U, 1U));  // 2
    fixture.touch(contentCell(3U, 0U));  // .
    fixture.touch(contentCell(1U, 1U));  // 5
    fixture.touch(bottomSlot(3U));       // ok -> edit page
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorEdit);
    fixture.touch(bottomSlot(2U));  // preview
    fixture.touch(bottomSlot(3U));  // confirm
    auto expected = seedRecord(true);
    expected.heatsink = SensorRomOffset{kHeat, offsetOf(-2.5)};
    assertRecordEquals(fixture.record(), expected);
    fixture.restart();
    assertRecordEquals(fixture.record(), expected);
}

void test_sensor_abort_leaves_configuration_and_revision_untouched() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    fixture.signIn();
    fixture.openSensorList();
    const auto before = fixture.revision();
    const auto journalHead = readHead(fixture.store);
    fixture.beginEdit(0U);
    fixture.touch(contentCell(0U, 0U));
    fixture.touch(bottomSlot(2U));  // preview
    fixture.touch(bottomSlot(1U));  // cancel
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(fixture.workspace.hasSensorCandidate());
    TEST_ASSERT_TRUE(fixture.revision() == before);
    assertRecordEquals(fixture.record(), seedRecord(true));
    assertSameHead(journalHead, readHead(fixture.store));
    // Abort from the edit page as well.
    fixture.beginEdit(0U);
    fixture.touch(contentCell(0U, 0U));
    fixture.touch(bottomSlot(0U));
    TEST_ASSERT_TRUE(fixture.revision() == before);
    assertRecordEquals(fixture.record(), seedRecord(true));
}

void test_sensor_invalid_and_inconsistent_candidates_are_rejected_without_change() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    fixture.signIn();
    const auto session = fixture.app().uiSnapshot().sensors.sessionId;
    const auto before = fixture.revision();
    const auto head = readHead(fixture.store);
    auto candidate = storedCandidate(fixture);

    const auto expectRejected = [&](const FermentationUiSensorCandidate& bad) {
        const auto result = directCommand(fixture, bad, session, before);
        TEST_ASSERT_TRUE(
            result.category ==
            device_platform::DeviceUiCommandOutcomeCategory::Rejected);
        TEST_ASSERT_TRUE(fixture.revision() == before);
        assertRecordEquals(fixture.record(), seedRecord(true));
        assertSameHead(head, readHead(fixture.store));
    };
    auto duplicate = candidate;
    duplicate.heatsink.rom = duplicate.chamberAir.rom;
    expectRejected(duplicate);
    auto zero = candidate;
    zero.chamberAir.rom = 0U;
    expectRejected(zero);
    auto badCrc = candidate;
    badCrc.chamberAir.rom ^= 0x0100000000000000ULL;
    expectRejected(badCrc);
    auto range = candidate;
    range.chamberAir.offsetCelsius = 10.5;
    expectRejected(range);
    auto nonFinite = candidate;
    nonFinite.heatsink.offsetCelsius = std::nan("");
    expectRejected(nonFinite);
    auto missingRole = candidate;
    missingRole.hasHeatsink = false;
    expectRejected(missingRole);
    auto productClash = candidate;
    productClash.products[0].rom = candidate.heatsink.rom;
    expectRejected(productClash);
    // The same candidate unchanged is accepted as "no change", not an error.
    const auto same = directCommand(fixture, candidate, session, before);
    TEST_ASSERT_TRUE(std::get<ConfigurationCommitStatus>(same.detail) ==
                     ConfigurationCommitStatus::NoChange);
}

void test_sensor_session_end_expiry_and_new_login_reject_old_candidates() {
    using namespace sensor_admin_e2e;
    // (a) sign-out between opening and confirming
    {
        Fixture fixture;
        fixture.signIn();
        fixture.openSensorList();
        const auto before = fixture.revision();
        fixture.beginEdit(0U);
        fixture.touch(contentCell(0U, 0U));
        fixture.touch(bottomSlot(2U));
        // The workspace holds a confirmable preview ...
        const auto press =
            fixture.workspace.press(fixture.app().uiSnapshot(), bottomSlot(3U));
        TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
        const auto command = *press.applySensorCommissioning;
        fixture.app().endLocalServiceSession();
        // ... and the Application refuses it on its own.
        assertDetail(FermentationUiCommandBridge::applySensorCommissioning(
                         fixture.app(), command),
                     FermentationUiDetailStatus::SensorServiceLocked);
        TEST_ASSERT_TRUE(fixture.revision() == before);
        assertRecordEquals(fixture.record(), seedRecord(true));
    }
    // (b) lease expiry without activity
    {
        Fixture fixture;
        fixture.signIn();
        const auto session = fixture.app().uiSnapshot().sensors.sessionId;
        auto candidate = storedCandidate(fixture);
        candidate.chamberAir.offsetCelsius = 1.0;
        const auto revision = fixture.revision();
        fixture.timeSource.advanceMonotonicMillis(kLocalServiceInactivityMs);
        assertDetail(directCommand(fixture, candidate, session, revision),
                     FermentationUiDetailStatus::SensorServiceLocked);
        assertRecordEquals(fixture.record(), seedRecord(true));
    }
    // (c) sign-out and a fresh login: the lease is valid again, the session is
    // another one -> the old candidate stays refused; a new one is accepted.
    {
        Fixture fixture;
        fixture.signIn();
        const auto oldSession = fixture.app().uiSnapshot().sensors.sessionId;
        auto candidate = storedCandidate(fixture);
        candidate.chamberAir.offsetCelsius = 1.0;
        const auto revision = fixture.revision();
        fixture.app().endLocalServiceSession();
        fixture.signIn();
        TEST_ASSERT_TRUE(fixture.serviceAvailable());
        assertDetail(directCommand(fixture, candidate, oldSession, revision),
                     FermentationUiDetailStatus::SensorSessionChanged);
        TEST_ASSERT_TRUE(fixture.revision() == revision);
        assertRecordEquals(fixture.record(), seedRecord(true));
        const auto newSession = fixture.app().uiSnapshot().sensors.sessionId;
        TEST_ASSERT_TRUE(newSession != oldSession);
        const auto accepted =
            directCommand(fixture, candidate, newSession, revision);
        TEST_ASSERT_TRUE(
            accepted.category ==
            device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    }
    // (d) the workspace drops the candidate on its own when the session
    // changes (no stale preview survives a re-login).
    {
        Fixture fixture;
        fixture.signIn();
        fixture.openSensorList();
        fixture.beginEdit(0U);
        fixture.touch(contentCell(0U, 0U));
        fixture.touch(bottomSlot(2U));
        TEST_ASSERT_TRUE(fixture.workspace.hasSensorCandidate());
        fixture.app().endLocalServiceSession();
        fixture.signIn();
        fixture.workspace.reconcileSensorSession(fixture.app().uiSnapshot());
        TEST_ASSERT_FALSE(fixture.workspace.hasSensorCandidate());
        TEST_ASSERT_TRUE(fixture.workspace.page() ==
                         FermentationUiPage::SensorList);
    }
}

void test_sensor_state_and_revision_changes_are_refused_by_the_application() {
    using namespace sensor_admin_e2e;
    // Run / recovery / service-required: the entry predicate fails.
    for (int kind = 0; kind < 3; ++kind) {
        Fixture fixture;
        fixture.signIn();
        const auto session = fixture.app().uiSnapshot().sensors.sessionId;
        auto candidate = storedCandidate(fixture);
        candidate.chamberAir.offsetCelsius = 1.0;
        const auto revision = fixture.revision();
        if (kind == 0) {
            FermentationApplicationTestAccess::setActiveManualRun(fixture.app(),
                                                                  true);
        } else if (kind == 1) {
            FermentationApplicationTestAccess::setRecoveryDisposition(
                fixture.app(),
                RecoveryDisposition::RecoveryRejectedOrFailClosed);
        } else {
            FermentationApplicationTestAccess::requireService(fixture.app());
        }
        assertDetail(directCommand(fixture, candidate, session, revision),
                     FermentationUiDetailStatus::SensorServiceLocked);
        if (kind == 0) {
            FermentationApplicationTestAccess::setActiveManualRun(fixture.app(),
                                                                  false);
        } else if (kind == 1) {
            FermentationApplicationTestAccess::setRecoveryDisposition(
                fixture.app(), std::nullopt);
        }
        TEST_ASSERT_TRUE(fixture.revision() == revision);
        assertRecordEquals(fixture.record(), seedRecord(true));
    }
    // Revision change between opening and confirming.
    Fixture fixture;
    fixture.signIn();
    fixture.openSensorList();
    fixture.beginEdit(0U);
    fixture.touch(contentCell(0U, 0U));
    fixture.touch(bottomSlot(2U));
    const auto press =
        fixture.workspace.press(fixture.app().uiSnapshot(), bottomSlot(3U));
    TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
    const auto command = *press.applySensorCommissioning;
    // A second change (bring-up path) moves the service revision.
    auto other = seedRecord(true);
    other.heatsink = SensorRomOffset{kHeat, offsetOf(1.0)};
    TEST_ASSERT_TRUE(fixture.app()
                         .applySensorCommissioning(other, fixture.revision())
                         .commit == ConfigurationCommitStatus::Activated);
    const auto changedRevision = fixture.revision();
    const auto result = FermentationUiCommandBridge::applySensorCommissioning(
        fixture.app(), command);
    TEST_ASSERT_TRUE(
        std::holds_alternative<ConfigurationPreviewStatus>(result.detail));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ConfigurationPreviewStatus::StateChanged),
        static_cast<int>(std::get<ConfigurationPreviewStatus>(result.detail)));
    TEST_ASSERT_TRUE(fixture.revision() == changedRevision);
    assertRecordEquals(fixture.record(), other);
    // Missing expected revision is refused as well (fail closed).
    const auto session = fixture.app().uiSnapshot().sensors.sessionId;
    const auto missing =
        directCommand(fixture, storedCandidate(fixture), session, std::nullopt);
    TEST_ASSERT_TRUE(missing.category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Rejected);
    // The workspace dropped its stale preview on the next snapshot.
    fixture.workspace.reconcileSensorSession(fixture.app().uiSnapshot());
    TEST_ASSERT_FALSE(fixture.workspace.hasSensorCandidate());
}

void test_sensor_device_path_without_write_release_stays_read_only() {
    using namespace sensor_admin_e2e;
    Fixture fixture(false);
    fixture.signIn();
    fixture.openSensorList();
    const auto before = fixture.revision();
    // The edit slot is disabled and names the permanent reason.
    const auto view = fixture.workspace.view(fixture.app().uiSnapshot());
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
    TEST_ASSERT_TRUE(view.blockedReason ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("sensor-blocked-write")});
    for (std::size_t entry = 0U; entry < 4U; ++entry) {
        fixture.beginEdit(entry);
        TEST_ASSERT_TRUE(fixture.workspace.page() ==
                         FermentationUiPage::SensorList);
        TEST_ASSERT_FALSE(fixture.workspace.hasSensorCandidate());
        fixture.workspace.setPage(FermentationUiPage::SensorList);
    }
    // A direct command at the Application is refused with a valid lease,
    // session and revision: the gate is enforced there, not in the UI.
    const auto session = fixture.app().uiSnapshot().sensors.sessionId;
    auto candidate = storedCandidate(fixture);
    candidate.chamberAir.offsetCelsius = 1.0;
    assertDetail(directCommand(fixture, candidate, session, before),
                 FermentationUiDetailStatus::SensorWriteNotAuthorized);
    TEST_ASSERT_TRUE(fixture.revision() == before);
    assertRecordEquals(fixture.record(), seedRecord(true));
    // The read view still shows the stored values.
    TEST_ASSERT_EQUAL_UINT64(
        kAir, fixture.app().uiSnapshot().sensors.stored.chamberAir.rom);
}

void test_sensor_direct_command_without_any_login_is_refused() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    const auto candidate = [&] {
        auto value = storedCandidate(fixture);
        value.chamberAir.offsetCelsius = 1.0;
        return value;
    }();
    const auto revision = fixture.revision();
    assertDetail(directCommand(fixture, candidate, 0U, revision),
                 FermentationUiDetailStatus::SensorServiceLocked);
    assertDetail(
        directCommand(fixture, candidate,
                      fixture.app().uiSnapshot().sensors.sessionId, revision),
        FermentationUiDetailStatus::SensorServiceLocked);
    assertRecordEquals(fixture.record(), seedRecord(true));
}

void test_sensor_product_probes_can_be_added_and_removed_within_capacity() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    fixture.signIn();
    fixture.openSensorList();
    // Add: last entry (air, heatsink, probe 1, add).
    fixture.beginEdit(3U);
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorEdit);
    fixture.touch(contentCell(0U, 0U));  // the detected, unassigned product ROM
    fixture.touch(bottomSlot(2U));       // preview
    fixture.touch(bottomSlot(3U));       // confirm
    auto expected = seedRecord(true);
    expected.productProbes.push_back(
        SensorRomOffset{kSpareProduct, offsetOf(0.0)});
    assertRecordEquals(fixture.record(), expected);
    fixture.restartComposition();
    assertRecordEquals(fixture.record(), expected);
    // Remove the first probe: its offset is gone with it.
    fixture.signIn();
    fixture.openSensorList();
    fixture.beginEdit(2U);
    fixture.touch(contentCell(1U, 0U));  // "remove" -> preview
    TEST_ASSERT_TRUE(fixture.workspace.page() ==
                     FermentationUiPage::SensorPreview);
    fixture.touch(bottomSlot(3U));
    auto afterRemoval = seedRecord(false);
    afterRemoval.productProbes.push_back(
        SensorRomOffset{kSpareProduct, offsetOf(0.0)});
    assertRecordEquals(fixture.record(), afterRemoval);
    // Re-adding the removed ROM starts at offset 0, not at the old 0.125. The
    // removed probe is now the (single) device on the product bus.
    fixture.app().publishSensorEnumeration(enumeration(kProbe1));
    fixture.workspace = FermentationTouchWorkspace{};
    fixture.openSensorList();
    fixture.beginEdit(3U);
    fixture.touch(contentCell(0U, 0U));
    fixture.touch(bottomSlot(2U));
    fixture.touch(bottomSlot(3U));
    TEST_ASSERT_TRUE(fixture.record().has_value());
    TEST_ASSERT_EQUAL_UINT32(2U, fixture.record()->productProbes.size());
    TEST_ASSERT_EQUAL_DOUBLE(
        0.0, fixture.record()->productProbes[1].offset.celsius());
}

void test_sensor_first_assignment_of_both_fixed_roles_commits_on_an_empty_store() {
    using namespace sensor_admin_e2e;
    for (const std::size_t entry : {std::size_t{0U}, std::size_t{1U}}) {
        // No record at all: the very first commissioning case.
        Fixture fixture(true, true, false);
        TEST_ASSERT_FALSE(fixture.record().has_value());
        fixture.signIn();
        fixture.openSensorList();
        const auto before = fixture.revision();
        // Both fixed roles are listed unassigned, the product bus overview
        // offers nothing to add, and the detected ROMs are named.
        const auto sensors = fixture.app().uiSnapshot().sensors;
        TEST_ASSERT_FALSE(sensorCanAddProduct(sensors));
        TEST_ASSERT_EQUAL_UINT32(2U + 1U + 4U, sensorEntryCount(sensors));
        TEST_ASSERT_EQUAL_UINT32(
            sensorEntryCount(sensors) * kFermentationUiSensorLinesPerEntry,
            fixture.workspace.view(fixture.app().uiSnapshot()).pager.itemCount);
        fixture.beginEdit(entry);
        TEST_ASSERT_TRUE(fixture.workspace.page() ==
                         FermentationUiPage::SensorEdit);
        // Both fixed roles are one candidate: with only the air ROM chosen the
        // candidate is still incomplete and the preview is not offered.
        fixture.touch(contentCell(0U, 0U));
        TEST_ASSERT_FALSE(fixture.workspace.view(fixture.app().uiSnapshot())
                              .bottomSlots[2]
                              .enabled);
        fixture.touch(contentCell(1U, 0U));
        const auto edit = fixture.workspace.view(fixture.app().uiSnapshot());
        TEST_ASSERT_TRUE(edit.bottomSlots[2].enabled);
        TEST_ASSERT_EQUAL_UINT64(kAir, edit.sensors->candidate.chamberAir.rom);
        TEST_ASSERT_EQUAL_UINT64(kHeat, edit.sensors->candidate.heatsink.rom);
        fixture.touch(bottomSlot(2U));  // preview
        TEST_ASSERT_TRUE(fixture.workspace.page() ==
                         FermentationUiPage::SensorPreview);
        TEST_ASSERT_FALSE(fixture.record().has_value());
        fixture.touch(bottomSlot(3U));  // confirm
        TEST_ASSERT_TRUE(fixture.workspace.view(fixture.app().uiSnapshot())
                             .sensors->outcome ==
                         FermentationUiSensorOutcome::Applied);
        auto zeroed = seedRecord(false);
        zeroed.chamberAir->offset = offsetOf(0.0);
        zeroed.heatsink->offset = offsetOf(0.0);
        assertRecordEquals(fixture.record(), zeroed);
        TEST_ASSERT_TRUE(fixture.revision() != before);
        fixture.restartComposition();
        assertRecordEquals(fixture.record(), zeroed);
        // Afterwards the entries are editable one by one (offset row exists).
        fixture.signIn();
        fixture.openSensorList();
        fixture.beginEdit(0U);
        TEST_ASSERT_TRUE(fixture.workspace.page() ==
                         FermentationUiPage::SensorEdit);
        TEST_ASSERT_FALSE(fixture.workspace.view(fixture.app().uiSnapshot())
                              .sensors->ref.bind);
    }
}

void test_sensor_application_enforces_the_delta_and_the_bus_observation() {
    using namespace sensor_admin_e2e;
    constexpr FermentationUiDetailStatus kNotObserved =
        FermentationUiDetailStatus::SensorIdentityNotObserved;
    constexpr FermentationUiDetailStatus kNotAllowed =
        FermentationUiDetailStatus::SensorDeltaNotAllowed;
    {
        Fixture fixture;
        fixture.signIn();
        const auto session = fixture.app().uiSnapshot().sensors.sessionId;
        const auto revision = fixture.revision();
        const auto head = readHead(fixture.store);
        const auto stored = storedCandidate(fixture);
        const auto expectRejected =
            [&](const FermentationUiSensorCandidate& bad,
                FermentationUiDetailStatus status) {
                assertDetail(directCommand(fixture, bad, session, revision),
                             status);
                TEST_ASSERT_TRUE(fixture.revision() == revision);
                assertRecordEquals(fixture.record(), seedRecord(true));
                assertSameHead(head, readHead(fixture.store));
            };
        // A valid but never observed ROM for a fixed role.
        auto unseen = stored;
        unseen.chamberAir = {kProbe2, 0.0, false};
        expectRejected(unseen, kNotObserved);
        // Observed, but on the wrong bus (a product-bus ROM for the air role).
        auto wrongBus = stored;
        wrongBus.chamberAir = {kSpareProduct, 0.0, false};
        expectRejected(wrongBus, kNotObserved);
        // A new probe that is not on the product bus.
        auto unseenProbe = stored;
        unseenProbe.products[1] = {kProbe2, 0.0, false};
        unseenProbe.productCount = 2U;
        expectRejected(unseenProbe, kNotObserved);
        // An old offset carried to a new identity without an explicit edit.
        auto carried = stored;
        carried.chamberAir = {kSpareAir, 0.5, false};
        expectRejected(carried, kNotAllowed);
        auto carriedProbe = stored;
        carriedProbe.products[1] = {kSpareProduct, 0.125, false};
        carriedProbe.productCount = 2U;
        expectRejected(carriedProbe, kNotAllowed);
        // More than one changed entry in one confirmation.
        auto two = stored;
        two.chamberAir.offsetCelsius = 1.0;
        two.heatsink.offsetCelsius = 1.0;
        expectRejected(two, kNotAllowed);
        // Replacing a probe (remove + add) is two changes, not one.
        auto replaced = stored;
        replaced.products[0] = {kSpareProduct, 0.0, false};
        expectRejected(replaced, kNotAllowed);
        // Accepted: observed identity with the reset offset, and the same value
        // after an explicit offset edit is a separate intent.
        auto good = stored;
        good.chamberAir = {kSpareAir, 0.0, false};
        TEST_ASSERT_TRUE(
            directCommand(fixture, good, session, revision).category ==
            device_platform::DeviceUiCommandOutcomeCategory::Accepted);
        auto expected = seedRecord(true);
        expected.chamberAir = SensorRomOffset{kSpareAir, offsetOf(0.0)};
        assertRecordEquals(fixture.record(), expected);
    }
    {
        // An explicitly edited offset for a new identity is accepted.
        Fixture fixture;
        fixture.signIn();
        auto candidate = storedCandidate(fixture);
        candidate.products[1] = {kSpareProduct, 0.75, true};
        candidate.productCount = 2U;
        TEST_ASSERT_TRUE(
            directCommand(fixture, candidate,
                          fixture.app().uiSnapshot().sensors.sessionId,
                          fixture.revision())
                .category ==
            device_platform::DeviceUiCommandOutcomeCategory::Accepted);
        TEST_ASSERT_EQUAL_UINT32(2U, fixture.record()->productProbes.size());
        TEST_ASSERT_EQUAL_DOUBLE(
            0.75, fixture.record()->productProbes[1].offset.celsius());
    }
    {
        // The observation changes between preview and confirmation: the
        // Application checks the current observation, not the preview's.
        Fixture fixture;
        fixture.signIn();
        fixture.openSensorList();
        const auto before = fixture.revision();
        const auto head = readHead(fixture.store);
        fixture.beginEdit(0U);
        fixture.touch(contentCell(0U, 0U));  // spare air ROM
        fixture.touch(bottomSlot(2U));       // preview
        const auto press =
            fixture.workspace.press(fixture.app().uiSnapshot(), bottomSlot(3U));
        TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
        auto changed = enumeration();
        changed.expectedRomBus.enumeration.roms = {kAir, kHeat, 0U, 0U};
        changed.expectedRomBus.enumeration.count = 2U;
        fixture.app().publishSensorEnumeration(changed);
        assertDetail(FermentationUiCommandBridge::applySensorCommissioning(
                         fixture.app(), *press.applySensorCommissioning),
                     kNotObserved);
        TEST_ASSERT_TRUE(fixture.revision() == before);
        assertRecordEquals(fixture.record(), seedRecord(true));
        assertSameHead(head, readHead(fixture.store));
        // The bus is down altogether: the same candidate is refused as well.
        auto down = enumeration();
        down.expectedRomBus.presence =
            device_platform::Ds18b20DriverResult::Timeout;
        fixture.app().publishSensorEnumeration(down);
        assertDetail(FermentationUiCommandBridge::applySensorCommissioning(
                         fixture.app(), *press.applySensorCommissioning),
                     kNotObserved);
        // The sampler's initial report (no cycle yet) counts as no observation.
        device_platform::Ds18b20EnumerationReport initial;
        fixture.app().publishSensorEnumeration(initial);
        assertDetail(FermentationUiCommandBridge::applySensorCommissioning(
                         fixture.app(), *press.applySensorCommissioning),
                     kNotObserved);
        TEST_ASSERT_FALSE(
            fixture.app().uiSnapshot().sensors.expectedRomBus.reported &&
            sensorBusObserved(
                fixture.app().uiSnapshot().sensors.expectedRomBus));
        assertRecordEquals(fixture.record(), seedRecord(true));
    }
    {
        // Unchanged registered identities stay without any current presence:
        // an offset edit of the heatsink while no bus answers is accepted.
        Fixture fixture;
        fixture.signIn();
        auto down = enumeration();
        down.expectedRomBus.presence =
            device_platform::Ds18b20DriverResult::Timeout;
        down.singleDeviceBus.presence =
            device_platform::Ds18b20DriverResult::NotFound;
        fixture.app().publishSensorEnumeration(down);
        auto candidate = storedCandidate(fixture);
        candidate.heatsink.offsetCelsius = 1.0;
        candidate.heatsink.offsetEdited = true;
        TEST_ASSERT_TRUE(
            directCommand(fixture, candidate,
                          fixture.app().uiSnapshot().sensors.sessionId,
                          fixture.revision())
                .category ==
            device_platform::DeviceUiCommandOutcomeCategory::Accepted);
        auto expected = seedRecord(true);
        expected.heatsink = SensorRomOffset{kHeat, offsetOf(1.0)};
        assertRecordEquals(fixture.record(), expected);
    }
    {
        // First assignment: unseen identities and extra probes are refused.
        Fixture fixture(true, true, false);
        fixture.signIn();
        const auto session = fixture.app().uiSnapshot().sensors.sessionId;
        const auto revision = fixture.revision();
        FermentationUiSensorCandidate bind;
        bind.hasChamberAir = bind.hasHeatsink = true;
        bind.chamberAir = {kProbe2, 0.0, false};
        bind.heatsink = {kHeat, 0.0, false};
        assertDetail(directCommand(fixture, bind, session, revision),
                     kNotObserved);
        bind.chamberAir = {kAir, 0.0, false};
        bind.productCount = 1U;
        bind.products[0] = {kSpareProduct, 0.0, false};
        assertDetail(directCommand(fixture, bind, session, revision),
                     kNotAllowed);
        TEST_ASSERT_FALSE(fixture.record().has_value());
        TEST_ASSERT_TRUE(fixture.revision() == revision);
    }
}

void test_sensor_capacity_limit_has_no_fifth_probe() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    // Four registered probes through the existing owner path.
    SensorCommissioningRecord four = seedRecord(false);
    const device_platform::OneWireRom roms[] = {
        kProbe1, kProbe2, 0x6300000000000C28ULL, 0x5400000000000D28ULL};
    for (const auto rom : roms) {
        four.productProbes.push_back(SensorRomOffset{rom, offsetOf(0.0)});
    }
    TEST_ASSERT_TRUE(fixture.app()
                         .applySensorCommissioning(four, fixture.revision())
                         .commit == ConfigurationCommitStatus::Activated);
    fixture.signIn();
    fixture.openSensorList();
    const auto view = fixture.workspace.view(fixture.app().uiSnapshot());
    // air, heatsink and four probes; no add entry.
    TEST_ASSERT_EQUAL_UINT32(
        sensorEntryCount(fixture.app().uiSnapshot().sensors) *
            kFermentationUiSensorLinesPerEntry,
        view.pager.itemCount);
    // A direct command with a fifth probe cannot even be built (fixed
    // capacity), and a sixth-entry stale index is refused by the model.
    FermentationUiSensorEntryRef add{FermentationUiSensorEntryKind::AddProduct,
                                     0U, false};
    FermentationUiSensorCandidate unchanged;
    TEST_ASSERT_FALSE(beginSensorCandidate(fixture.app().uiSnapshot().sensors,
                                           add, unchanged));
}

void test_sensor_identity_change_after_boot_is_visible_and_not_aligned() {
    using namespace sensor_admin_e2e;
    Fixture fixture;
    fixture.signIn();
    // Edit the chamber air ROM: the stored assignment changes, the identity the
    // pipeline uses (published by the sampler at boot) does not, and the page
    // classifies it as "differs" instead of aligning it.
    auto snapshot = fixture.app().uiSnapshot();
    const auto before = classifySensorEntry(
        snapshot.sensors,
        {FermentationUiSensorEntryKind::ChamberAir, 0U, false}, kAir);
    TEST_ASSERT_TRUE(before.used == FermentationUiSensorUsed::Matches);
    auto candidate = snapshot.sensors.stored;
    candidate.chamberAir = {kSpareAir, 0.0};
    const auto result =
        directCommand(fixture, candidate, snapshot.sensors.sessionId,
                      snapshot.sensors.revision);
    TEST_ASSERT_TRUE(result.category ==
                     device_platform::DeviceUiCommandOutcomeCategory::Accepted);
    snapshot = fixture.app().uiSnapshot();
    const auto after = classifySensorEntry(
        snapshot.sensors,
        {FermentationUiSensorEntryKind::ChamberAir, 0U, false}, kAir);
    TEST_ASSERT_TRUE(after.used == FermentationUiSensorUsed::Differs);
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, after.stored.rom);
    TEST_ASSERT_EQUAL_UINT64(kAir, *after.usedRom);
    // The binding of the sampler is a boot-time fact: the enumeration source
    // still reports the boot binding as valid and the application did not
    // rebind anything.
    TEST_ASSERT_TRUE(snapshot.sensors.bindingValid);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(
        test_provisional_vector_threshold_and_repeated_skip_release_evidence);
    RUN_TEST(test_memory_gate_hysteresis_and_skip_log_interval);
    RUN_TEST(
        test_memory_skip_requires_observed_release_and_new_hold_for_a_and_b);
    RUN_TEST(test_restricted_no_runtime_home_adds_only_the_reset_entry);
    RUN_TEST(
        test_interrupted_hold_never_survives_a_pause_in_the_real_loop_decision);
    RUN_TEST(test_forgot_pin_entry_runs_the_whole_flow_through_touch);
    RUN_TEST(test_safe_boot_entry_and_every_exit_end_the_flow_without_a_reset);
    RUN_TEST(test_dispatch_no_typed_payload_is_reported_as_such);
    RUN_TEST(test_dispatch_program_row_selection_yields_no_typed_payload);
    RUN_TEST(test_dispatch_action_reaches_prepare_and_confirm);
    RUN_TEST(test_dispatch_resume_fallback_is_forwarded_unmodified);
    RUN_TEST(test_prepared_request_has_no_owning_mutation_before_handoff);
    RUN_TEST(test_confirmed_manual_start_reaches_existing_owning_persist_path);
    RUN_TEST(test_confirmed_start_reuses_prepared_envelope_monotonic_time);
    RUN_TEST(test_confirmed_stop_reaches_existing_owning_persist_path);
    RUN_TEST(test_revalidation_failure_does_not_enter_owning_path);
    RUN_TEST(test_duplicate_confirmed_request_preserves_owner_idempotency);
    RUN_TEST(test_acknowledge_message_is_ram_owned_and_persistence_ineligible);
    RUN_TEST(test_mute_message_is_ram_owned_and_persistence_ineligible);
    RUN_TEST(
        test_selected_message_row_reaches_the_owning_acknowledge_and_mute_path);
    RUN_TEST(test_language_row_press_reaches_the_owning_configuration_commit);
    RUN_TEST(test_refused_language_change_is_visible_and_cleared_by_a_success);
    RUN_TEST(
        test_device_name_commit_reaches_the_owner_and_an_active_run_refuses_it);
    RUN_TEST(test_program_save_outcome_decides_whether_the_editor_is_clean);
    RUN_TEST(test_command_status_projection_keeps_decisions_only);
    RUN_TEST(test_product_inserted_without_runtime_context_is_context_missing);
    RUN_TEST(
        test_product_inserted_waiting_for_product_reaches_target_and_persists);
    RUN_TEST(test_product_inserted_in_wrong_state_is_rejected_without_change);
    RUN_TEST(test_product_inserted_stale_sequence_is_rejected_without_change);
    RUN_TEST(
        test_product_inserted_persistence_failure_is_fail_closed_and_retryable);
    RUN_TEST(test_product_inserted_repeated_press_is_rejected);
    RUN_TEST(test_dispatch_transition_action_reaches_the_owning_application);
    RUN_TEST(test_dispatch_transition_action_without_context_is_decision_only);
    RUN_TEST(test_program_copy_and_new_create_user_programs);
    RUN_TEST(
        test_program_delete_removes_user_program_but_never_a_factory_program);
    RUN_TEST(
        test_program_uninstall_needs_confirmation_and_reset_restores_factory);
    RUN_TEST(test_program_edit_of_the_active_program_is_blocked_before_preview);
    RUN_TEST(test_program_edit_and_reset_of_the_active_program_are_blocked);
    RUN_TEST(test_program_edit_with_stale_catalog_revision_is_rejected);
    RUN_TEST(
        test_program_edit_from_a_stale_user_configuration_snapshot_is_rejected);
    RUN_TEST(test_program_edit_without_expected_revisions_is_fail_closed);
    RUN_TEST(test_confirm_product_inserted_waits_for_the_application_gate);
    RUN_TEST(test_apply_program_edit_waits_for_the_application_gate);
    RUN_TEST(test_program_capacity_is_reported_and_recoverable);
    RUN_TEST(test_program_edit_without_run_state_or_service_is_fail_closed);
    RUN_TEST(test_program_edit_persists_across_a_restart);
    RUN_TEST(test_dispatch_program_edit_reaches_the_owning_application);
    RUN_TEST(
        test_dispatch_network_touch_actions_use_existing_application_bridge);
    RUN_TEST(test_web_access_open_runs_through_bridge_to_the_application_owner);
    RUN_TEST(
        test_web_access_provisioning_success_is_projected_as_not_applicable);
    RUN_TEST(test_web_access_not_allowed_state_is_not_bypassed_by_the_ui);
    RUN_TEST(test_process_touch_without_contact_yields_no_target);
    RUN_TEST(test_process_touch_held_without_fresh_edge_does_not_navigate);
    RUN_TEST(test_process_touch_fresh_edge_on_valid_slot_navigates);
    RUN_TEST(
        test_process_touch_from_home_reaches_network_page_and_application_owner);
    RUN_TEST(test_process_touch_fresh_edge_off_target_does_not_navigate);
    RUN_TEST(test_manual_start_has_no_path_without_an_owner_of_the_run_limits);
    RUN_TEST(test_local_service_pin_grants_the_lease_only_after_a_correct_pin);
    RUN_TEST(
        test_local_service_lockout_holds_during_the_wait_and_after_restart);
    RUN_TEST(test_local_service_pin_without_provisioning_runs_no_kdf);
    RUN_TEST(test_local_service_pin_is_refused_outside_validated_standby);
    RUN_TEST(test_local_service_pin_refuses_a_run_started_during_the_check);
    RUN_TEST(test_local_service_lease_ends_after_ten_minutes_without_activity);
    RUN_TEST(test_local_service_sign_out_ends_the_lease);
    RUN_TEST(test_local_service_lease_ends_for_good_when_standby_is_left);
    RUN_TEST(test_local_service_lease_ends_on_service_required_and_recovery);
    RUN_TEST(test_local_service_lease_ends_on_authentication_reinitialisation);
    RUN_TEST(test_touch_service_row_without_lease_opens_the_pin_entry);
    RUN_TEST(test_touch_correct_pin_opens_the_protected_service_page);
    RUN_TEST(test_touch_wrong_pin_and_lockout_keep_the_service_area_locked);
    RUN_TEST(test_touch_diagnostics_route_needs_the_pin_and_returns_to_service);
    RUN_TEST(test_touch_forgot_pin_in_lockout_and_cancel_change_nothing);
    RUN_TEST(test_touch_service_page_runs_the_pin_protected_reset);
    RUN_TEST(
        test_touch_recovery_slot_and_locked_service_page_never_start_the_reset);
    RUN_TEST(
        test_touch_pin_protected_reset_cancel_and_interrupted_hold_change_nothing);
    RUN_TEST(test_touch_forgot_pin_is_disabled_without_the_factory_reset_owner);
    RUN_TEST(test_touch_expired_lease_locks_the_open_service_page);
    RUN_TEST(test_sensor_source_reflects_owner_state_session_and_enumeration);
    RUN_TEST(test_sensor_read_view_needs_no_pin_and_edit_needs_the_lease);
    RUN_TEST(
        test_sensor_edit_commit_and_reload_with_the_real_configuration_service);
    RUN_TEST(test_sensor_offset_edit_through_the_keypad_commits_and_persists);
    RUN_TEST(test_sensor_abort_leaves_configuration_and_revision_untouched);
    RUN_TEST(
        test_sensor_invalid_and_inconsistent_candidates_are_rejected_without_change);
    RUN_TEST(
        test_sensor_session_end_expiry_and_new_login_reject_old_candidates);
    RUN_TEST(
        test_sensor_state_and_revision_changes_are_refused_by_the_application);
    RUN_TEST(test_sensor_device_path_without_write_release_stays_read_only);
    RUN_TEST(test_sensor_direct_command_without_any_login_is_refused);
    RUN_TEST(
        test_sensor_product_probes_can_be_added_and_removed_within_capacity);
    RUN_TEST(
        test_sensor_first_assignment_of_both_fixed_roles_commits_on_an_empty_store);
    RUN_TEST(
        test_sensor_application_enforces_the_delta_and_the_bus_observation);
    RUN_TEST(test_sensor_capacity_limit_has_no_fifth_probe);
    RUN_TEST(test_sensor_identity_change_after_boot_is_visible_and_not_aligned);
    return UNITY_END();
}
