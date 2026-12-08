#include <unity.h>

#include "fermentation_ui_projector.hpp"

namespace {

using namespace fermentation;

device_platform::SensorQualitySnapshot quality(double value) {
    device_platform::SensorQualitySnapshot snapshot;
    snapshot.filteredCelsius = value;
    snapshot.quality = device_platform::SensorQuality::Valid;
    return snapshot;
}

void test_projector_builds_shared_snapshot_without_surface_state() {
    RunCommandState state;
    state.processState.state = ProcessState::Fermenting;
    state.activeRunId = "shared-run";
    state.activeManualRun = ManualRunPlan{};

    FermentationUiProjectionInput input;
    input.runState = &state;
    input.revisions.expectedStateSequence = 7U;
    input.temperatures.push_back(
        {FermentationTemperatureRole::CabinetAir, 21.5, quality(21.5)});
    RuntimeMessage message;
    message.id = 9U;
    message.revision = 3U;
    state.messages[0] = message;
    state.messageCount = 1U;
    input.semanticActions.push_back(
        {device_platform::TextNamespace{"fermentation"}, "start"});
    input.primaryAction = device_platform::TextKey{
        device_platform::TextNamespace{"fermentation"}, "start"};
    input.application.lifecycleState = ApplicationLifecycleState::Ready;
    const auto snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::ActiveRun),
                          static_cast<int>(snapshot.home.mode));
    TEST_ASSERT_EQUAL_STRING("shared-run", snapshot.home.activeRunId.c_str());
    TEST_ASSERT_EQUAL_UINT32(1U, snapshot.temperatures.size());
    TEST_ASSERT_EQUAL_DOUBLE(
        21.5, snapshot.temperatures.front().valueCelsius.value());
    TEST_ASSERT_EQUAL_UINT32(1U, snapshot.messages.size());
    TEST_ASSERT_EQUAL_UINT32(7U, snapshot.revisions.expectedStateSequence);
    TEST_ASSERT_TRUE(snapshot.status.ready);
    TEST_ASSERT_TRUE(snapshot.navigation.semanticActions.front().valid());
    TEST_ASSERT_TRUE(snapshot.home.primaryAction.valid());
}

void test_projector_exposes_only_the_two_selectable_network_modes() {
    FermentationUiProjectionInput input;
    input.network.currentMode = device_platform::NetworkMode::UNSELECTED;
    auto snapshot = FermentationUiProjector::project(input);

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::NetworkMode::UNSELECTED),
        static_cast<int>(snapshot.network.currentMode));
    TEST_ASSERT_TRUE(snapshot.network.selectionRequired);
    TEST_ASSERT_EQUAL_UINT32(2U, snapshot.network.selectableModes.size());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::NetworkMode::AP_ONLY),
        static_cast<int>(snapshot.network.selectableModes[0]));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::NetworkMode::HOME_WIFI),
        static_cast<int>(snapshot.network.selectableModes[1]));
    TEST_ASSERT_NOT_EQUAL(
        static_cast<int>(device_platform::NetworkMode::UNSELECTED),
        static_cast<int>(snapshot.network.selectableModes[0]));
    TEST_ASSERT_NOT_EQUAL(
        static_cast<int>(device_platform::NetworkMode::UNSELECTED),
        static_cast<int>(snapshot.network.selectableModes[1]));

    input.network.currentMode = device_platform::NetworkMode::HOME_WIFI;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::NetworkMode::HOME_WIFI),
        static_cast<int>(snapshot.network.currentMode));
    TEST_ASSERT_FALSE(snapshot.network.selectionRequired);
}

void test_projector_marks_fallback_only_from_canonical_pending_state() {
    RunCommandState state;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.application.lifecycleState = ApplicationLifecycleState::Ready;
    input.persistenceLoadStatus = RunPersistenceLoadStatus::FallbackRecovered;
    input.coordinatorState =
        RunPersistenceCoordinatorState::FallbackRecoveryPending;
    const auto snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryViewMode::FallbackSelectionRequired),
        static_cast<int>(snapshot.recovery.mode));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Recovery),
                          static_cast<int>(snapshot.home.mode));
}

void test_projector_marks_recovery_home_from_canonical_disposition() {
    RunCommandState state;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.application.lifecycleState = ApplicationLifecycleState::Ready;
    input.recoveryDisposition = RecoveryDisposition::WaitingForTrustedTime;
    const auto snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Recovery),
                          static_cast<int>(snapshot.home.mode));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryViewMode::WaitingForTrustedTime),
        static_cast<int>(snapshot.recovery.mode));
}

void test_projector_maps_canonical_messages_temperatures_and_recovery_modes() {
    RunCommandState state;
    RuntimeMessage message;
    message.id = 42U;
    message.active = true;
    state.messages[0] = message;
    state.messageCount = 1U;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.temperatures.push_back(
        {FermentationTemperatureRole::Product, 18.0, quality(18.0)});

    auto snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_UINT32(1U, snapshot.messages.size());
    TEST_ASSERT_EQUAL_UINT32(42U, snapshot.messages.front().message.id);
    TEST_ASSERT_TRUE(snapshot.temperatures.front().quality.quality ==
                     device_platform::SensorQuality::Valid);

    state.processState.state = ProcessState::Cooling;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RecoveryViewMode::Cooling),
                          static_cast<int>(snapshot.recovery.mode));
    state.processState.state = ProcessState::Completed;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RecoveryViewMode::Completed),
                          static_cast<int>(snapshot.recovery.mode));
}

void test_refresh_revision_changes_only_on_new_publication() {
    RunCommandState state;
    FermentationUiRefreshRevisionTracker tracker;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.refreshTracker = &tracker;
    const auto first = FermentationUiProjector::project(input);
    const auto readAgain = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_UINT64(first.refreshRevision->value,
                             readAgain.refreshRevision->value);
    input.revisions.expectedStateSequence = 1U;
    const auto changed = FermentationUiProjector::project(input);
    TEST_ASSERT_TRUE(changed.refreshRevision->value >
                     first.refreshRevision->value);

    // The tracker owns the publication comparison; a caller-maintained
    // counter is neither needed nor sufficient. A semantic message change
    // advances the hint even when domain revision fields stay unchanged.
    state.messages[0].revision = 2U;
    state.messageCount = 1U;
    const auto messageChanged = FermentationUiProjector::project(input);
    TEST_ASSERT_TRUE(messageChanged.refreshRevision->value >
                     changed.refreshRevision->value);
    const auto readAfterMessage = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_UINT64(messageChanged.refreshRevision->value,
                             readAfterMessage.refreshRevision->value);
}

void test_fault_mask_ack_and_episode_identity_refresh_the_snapshot() {
    FermentationUiRefreshRevisionTracker tracker;
    FermentationUiProjectionInput input;
    input.refreshTracker = &tracker;
    const auto project = [&] {
        return FermentationUiProjector::project(input).refreshRevision->value;
    };
    const auto base = project();
    auto& presentation = input.application.presentation;
    const auto sensor =
        ActuationInterlock::faultBit(FaultCode::SafetySensorUnavailable);
    presentation.observedControlFaults = sensor;
    presentation.controlFaultEpisodes[0U] = 1U;
    const auto first = project();
    TEST_ASSERT_TRUE(first > base);
    TEST_ASSERT_EQUAL_UINT64(first, project());

    presentation.controlFaultEpisodes[0U] = 2U;
    const auto repeated = project();
    TEST_ASSERT_TRUE(repeated > first);
    presentation.acknowledgedControlFaults = sensor;
    TEST_ASSERT_TRUE(project() > repeated);
}

void test_catalog_revision_only_change_publishes_new_snapshot() {
    RunCommandState state;
    FermentationUiRefreshRevisionTracker tracker;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.refreshTracker = &tracker;
    input.revisions.expectedProgramCatalogRevision = ProgramCatalogRevision{1U};
    const auto first = FermentationUiProjector::project(input);
    input.revisions.expectedProgramCatalogRevision = ProgramCatalogRevision{2U};
    const auto changed = FermentationUiProjector::project(input);
    TEST_ASSERT_TRUE(changed.refreshRevision->value >
                     first.refreshRevision->value);
    TEST_ASSERT_EQUAL_UINT64(
        2U, changed.revisions.expectedProgramCatalogRevision->value());
}

void test_web_access_state_is_projected_and_publishes_new_snapshot() {
    RunCommandState state;
    FermentationUiRefreshRevisionTracker tracker;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.refreshTracker = &tracker;
    const auto first = FermentationUiProjector::project(input);
    TEST_ASSERT_TRUE(first.webAccess ==
                     FermentationWebAccessState::NotApplicable);

    input.webAccess = FermentationWebAccessState::Closed;
    const auto closed = FermentationUiProjector::project(input);
    TEST_ASSERT_TRUE(closed.webAccess == FermentationWebAccessState::Closed);
    TEST_ASSERT_TRUE(closed.refreshRevision->value >
                     first.refreshRevision->value);

    input.webAccess = FermentationWebAccessState::WindowOpen;
    const auto open = FermentationUiProjector::project(input);
    TEST_ASSERT_TRUE(open.webAccess == FermentationWebAccessState::WindowOpen);
    TEST_ASSERT_TRUE(open.refreshRevision->value >
                     closed.refreshRevision->value);
    const auto unchanged = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_UINT64(open.refreshRevision->value,
                             unchanged.refreshRevision->value);
}

void test_projector_home_modes_follow_lifecycle_and_process_matrix() {
    RunCommandState state;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.application.lifecycleState = ApplicationLifecycleState::Ready;

    state.processState.state = ProcessState::Standby;
    auto snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Standby),
                          static_cast<int>(snapshot.home.mode));
    state.processState.state = ProcessState::WaitingForProduct;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Waiting),
                          static_cast<int>(snapshot.home.mode));
    state.processState.state = ProcessState::Completed;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Completed),
                          static_cast<int>(snapshot.home.mode));
    state.processState.state = ProcessState::Fault;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Restricted),
                          static_cast<int>(snapshot.home.mode));
    input.application.lifecycleState =
        ApplicationLifecycleState::ServiceRequired;
    state.processState.state = ProcessState::Standby;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Restricted),
                          static_cast<int>(snapshot.home.mode));
    input.application.lifecycleState = ApplicationLifecycleState::Initializing;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Unavailable),
                          static_cast<int>(snapshot.home.mode));
}

// SIM-26-02, SIM-26-03, SIM-26-30 and SIM-26-59: Waiting is derived only
// from the canonical process state or an active unresolved decision message.
void test_projector_maps_only_canonical_decision_required_to_waiting() {
    RunCommandState state;
    state.processState.state = ProcessState::Fermenting;
    state.messages[0].code = MessageCode::UserDecisionRequired;
    state.messages[0].messageClass = MessageClass::DecisionRequired;
    state.messages[0].active = true;
    state.messages[0].decisionRequired = true;
    state.messageCount = 1U;
    FermentationUiProjectionInput input;
    input.runState = &state;
    input.application.lifecycleState = ApplicationLifecycleState::Ready;

    auto snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Waiting),
                          static_cast<int>(snapshot.home.mode));
    state.messages[0].resolved = true;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::ActiveRun),
                          static_cast<int>(snapshot.home.mode));
    state.messages[0].resolved = false;
    state.messages[0].messageClass = MessageClass::ProcessWarning;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::ActiveRun),
                          static_cast<int>(snapshot.home.mode));
    state.processState.state = ProcessState::WaitingForProduct;
    snapshot = FermentationUiProjector::project(input);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(FermentationHomeMode::Waiting),
                          static_cast<int>(snapshot.home.mode));
}

}  // namespace

void setUp() {}
void tearDown() {}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_projector_builds_shared_snapshot_without_surface_state);
    RUN_TEST(test_projector_exposes_only_the_two_selectable_network_modes);
    RUN_TEST(test_projector_marks_fallback_only_from_canonical_pending_state);
    RUN_TEST(test_projector_marks_recovery_home_from_canonical_disposition);
    RUN_TEST(
        test_projector_maps_canonical_messages_temperatures_and_recovery_modes);
    RUN_TEST(test_refresh_revision_changes_only_on_new_publication);
    RUN_TEST(test_fault_mask_ack_and_episode_identity_refresh_the_snapshot);
    RUN_TEST(test_catalog_revision_only_change_publishes_new_snapshot);
    RUN_TEST(test_web_access_state_is_projected_and_publishes_new_snapshot);
    RUN_TEST(test_projector_home_modes_follow_lifecycle_and_process_matrix);
    RUN_TEST(test_projector_maps_only_canonical_decision_required_to_waiting);
    return UNITY_END();
}
