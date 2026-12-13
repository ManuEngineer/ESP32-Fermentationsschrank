#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <new>
#include <set>
#include <utility>

#include <unity.h>

#include "run_persistence_coordinator.hpp"
#include "run_persistence_codec.hpp"
#include "run_recovery.hpp"
#include "boot_classification.hpp"
#include "qualification_orchestrator.hpp"
#include "control_context.hpp"
#include "mock_bidirectional_actuator_sink.hpp"
#include "mock_binary_output_sink.hpp"
// PR-#99-Abschlussreview-Korrektur: der manuelle Transportvertrag-
// Integrationstest (persistCommand fuer ApplySensorSelectionAction) braucht
// CrossRolePlausibilityContext/decideApplySensorSelectionAction - beides nur
// ueber sensor_selection.hpp vollstaendig sichtbar, da run_commands.hpp den
// Typ laut Plan Abschnitt 7 nur vorwaertsdeklariert.
#include "sensor_selection.hpp"
#include "simulated_persistent_state_store.hpp"
#include "state_store.hpp"
#include "state_store_key.hpp"
#include "standard_program_catalog.hpp"
#include "storage_envelope.hpp"
#include "actuation_interlock.hpp"
#include "temperature_control_orchestrator.hpp"
#include "fermentation_application.hpp"
#include "device_platform.hpp"
#include "virtual_time_source.hpp"
#include "mock_time_zone_resolver.hpp"

namespace {

// Armable failure of large nothrow allocations (>= 3000 B), used to prove the
// authorised epoch handoff fails closed when its heap scratch is unavailable.
bool g_failNextLargeNothrowNew = false;
std::size_t g_failedLargeNothrowNewCount = 0U;
constexpr std::size_t kLargeNothrowNewThreshold = 3000U;

}  // namespace

void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    if (g_failNextLargeNothrowNew && size >= kLargeNothrowNewThreshold) {
        g_failNextLargeNothrowNew = false;
        ++g_failedLargeNothrowNewCount;
        return nullptr;
    }
    return std::malloc(size == 0U ? 1U : size);
}

namespace fermentation {

class FixedRecoveryProgressModel final : public RecoveryProgressWeightingModel {
   public:
    mutable std::uint32_t calls{0U};
    RunSensorMode sourceRole{RunSensorMode::Product};
    WeightedProgressConfidence confidence{
        WeightedProgressConfidence::ProductPreferred};

    [[nodiscard]] std::optional<WeightedProgressContribution> evaluate(
        const RecoveryProgressWeightingInput& input) const override {
        ++calls;
        if (!hasUsableRecoveryProgressEvidence(input)) return std::nullopt;
        return WeightedProgressContribution{WeightedProgressBounds{10U, 20U},
                                            sourceRole, confidence, 7U};
    }
};

class RunPersistenceCoordinatorTestAccess {
   public:
    static auto borrow(RunPersistenceCoordinator& c) {
        return c.beginCommandOperation();
    }
    static RunCommandState* candidate(
        RunPersistenceCoordinator& c,
        RunPersistenceCoordinator::CommandOperation& op) {
        return c.commandCandidate(op);
    }
    static RunPersistenceResult persistBorrowed(
        RunPersistenceCoordinator& c,
        RunPersistenceCoordinator::CommandOperation& op, RunCommandState& state,
        const CommandDecisionView& d, const RunCheckpointTime& time) {
        const auto provenance = FreshStartSnapshotProvenance::absent();
        return c.persistBorrowedCommand(op, state, d, time, nullptr,
                                        &provenance);
    }

    static AuthorizedRunEpochHandoffProof epochHandoffProof(
        device_platform::StorageEpoch previous,
        device_platform::StorageEpoch current) {
        return AuthorizedRunEpochHandoffProof(
            previous, current, AuthorizedRunEpochHandoffPhase::Pending);
    }

    static void promoteHandoffProof(AuthorizedRunEpochHandoffProof& proof) {
        proof.promoteToCommitted();
    }

    static RunPersistenceResult writeSnapshotCore(
        RunPersistenceCoordinator& coordinator,
        const RunPersistenceSnapshot& snapshot, const RunCheckpointTime& time,
        bool periodic, const RunCommandState& before,
        RunPersistenceMutationKind mutationKind,
        std::optional<CommandId> commandId,
        std::optional<std::size_t> targetSlotOverride,
        RunPersistenceFallbackDirective fallbackDirective,
        RunPersistenceCoordinatorState rollbackState) {
        return coordinator.writeSnapshotCore(
            snapshot, time, periodic, before, mutationKind, commandId,
            targetSlotOverride, fallbackDirective, rollbackState);
    }

    static RunCheckpointReference currentReference(
        const RunPersistenceCoordinator& coordinator) {
        return coordinator.currentHead_->current;
    }

    static RunCheckpointReference fallbackReference(
        const RunPersistenceCoordinator& coordinator) {
        return *coordinator.currentHead_->fallback;
    }

    static std::optional<RunCheckpointReference> fallbackReferenceOptional(
        const RunPersistenceCoordinator& coordinator) {
        return coordinator.currentHead_->fallback;
    }

    static std::uint64_t nextCheckpointRevision(
        const RunPersistenceCoordinator& coordinator) {
        return coordinator.nextCheckpointRevision_;
    }

    static std::size_t persistedIdCount(
        const RunPersistenceCoordinator& coordinator) {
        return coordinator.persistedIdCount_;
    }

    static bool slotLoaded(const RunPersistenceCoordinator& coordinator,
                           std::size_t slot) {
        return coordinator.slots_[slot].has_value();
    }

    static CommandId persistedId(const RunPersistenceCoordinator& coordinator,
                                 std::size_t index) {
        return coordinator.persistedIds_[index];
    }
};

class ApplicationRunIdentityTestAccess {
   public:
    static ApplicationCommandIdentity allocate(ApplicationRunIdentity& value) {
        return *value.allocateForApplication().identity;
    }
};
}  // namespace fermentation

namespace {

using namespace fermentation;
using fermentation::ApplicationRunIdentityTestAccess;

RunCheckpointTime trustedCheckpointTime(const std::uint64_t monotonicMillis) {
    return {monotonicMillis, 1'700'000'000LL + static_cast<std::int64_t>(
                                                   monotonicMillis / 1'000U)};
}

class SequencedWriteStore final : public device_platform::IStateStore {
   public:
    using WriteFault =
        device_platform_test_support::SimulatedPersistentStateStore::WriteFault;

    enum class ReadFault {
        None,
        NotFound,
        ReadError,
        CapacityError,
        ForeignBytes
    };

    std::function<void(std::size_t)> afterWrite;

    device_platform::StateStoreWriteStatus write(
        const device_platform::StateStoreKey& key,
        const std::string& value) override {
        ++writeCount_;
        const auto readFault = readFaults_.find(writeCount_);
        if (readFault != readFaults_.end())
            readFaultByKey_[key] = readFault->second;
        if (unknownWithoutCommit_.find(writeCount_) !=
            unknownWithoutCommit_.end())
            return device_platform::StateStoreWriteStatus::CommitOutcomeUnknown;
        const auto fault = faults_.find(writeCount_);
        if (fault != faults_.end()) backing_.setNextWriteFault(fault->second);
        const auto result = backing_.write(key, value);
        if (afterWrite) afterWrite(writeCount_);
        return result;
    }

    device_platform::StateStoreReadResult read(
        const device_platform::StateStoreKey& key,
        std::size_t maxBytes) const override {
        const auto fault = readFaultByKey_.find(key);
        if (fault != readFaultByKey_.end()) {
            switch (fault->second) {
                case ReadFault::NotFound:
                    return {device_platform::StateStoreReadStatus::NotFound,
                            {}};
                case ReadFault::ReadError:
                    return {device_platform::StateStoreReadStatus::ReadError,
                            {}};
                case ReadFault::CapacityError:
                    return {
                        device_platform::StateStoreReadStatus::CapacityError,
                        {}};
                case ReadFault::ForeignBytes:
                    return {device_platform::StateStoreReadStatus::Success,
                            "foreign-readback"};
                case ReadFault::None:
                    break;
            }
        }
        return backing_.read(key, maxBytes);
    }

    void faultAt(std::size_t writeNumber, WriteFault fault) {
        faults_[writeNumber] = fault;
    }

    void clearFaults() { faults_.clear(); }

    void unknownWithoutCommitAt(std::size_t writeNumber) {
        unknownWithoutCommit_.insert(writeNumber);
    }

    void readFaultAt(std::size_t writeNumber, ReadFault fault) {
        readFaults_[writeNumber] = fault;
    }

    [[nodiscard]] std::size_t writeCount() const { return writeCount_; }

    void restart() {
        backing_.restart();
        writeCount_ = 0U;
        faults_.clear();
        unknownWithoutCommit_.clear();
        readFaults_.clear();
        readFaultByKey_.clear();
    }

    void forceNotFound(const device_platform::StateStoreKey& key, bool force) {
        backing_.forceNotFound(key, force);
    }

    void injectReadFailure(const device_platform::StateStoreKey& key,
                           bool fail) {
        backing_.injectReadFailure(key, fail);
    }

    [[nodiscard]] auto& backing() { return backing_; }

   private:
    device_platform_test_support::SimulatedPersistentStateStore backing_;
    std::map<std::size_t, WriteFault> faults_;
    std::set<std::size_t> unknownWithoutCommit_;
    std::map<std::size_t, ReadFault> readFaults_;
    mutable std::map<device_platform::StateStoreKey, ReadFault> readFaultByKey_;
    std::size_t writeCount_{0U};
};

ProgramDocument runnableProgram() {
    auto document = FactoryProgramCatalog::find("water-kefir");
    TEST_ASSERT_TRUE(document.has_value());
    auto& program = document->program;
    program.productSensorFailure.fallbackDelaySeconds = 30U;
    program.fermentationStages.front().targetTemperatureCelsius = 38.0;
    program.fermentationStages.front().durationMinutes = 120U;
    program.targetQualification.bandCelsius = 0.5;
    program.targetQualification.durationMinutes = 10U;
    program.maximumTargetReachMinutes = 180U;
    TEST_ASSERT_TRUE(validateProgram(*document).valid());
    return *document;
}

// Only the product-wait tests need a preheat-qualified program; every other
// coordinator test keeps using the plain runnableProgram() fixture above.
ProgramDocument preheatProgram() {
    auto document = runnableProgram();
    document.program.preheat = true;
    document.program.maximumProductWaitMinutes = 30U;
    TEST_ASSERT_TRUE(validateProgram(document).valid());
    return document;
}

TemperatureControlParameters bridgeTemperatureParameters() {
    TemperatureControlParameters result;
    result.airHeating = {0.10, 0.01, 1.0, 0.8};
    result.airCooling = {0.10, 0.01, 1.0, 0.8};
    result.productHeating = {0.20, 0.02, 1.0, 0.8};
    result.productCooling = {0.20, 0.02, 1.0, 0.8};
    result.maximumIntegrationStepMillis = 10'000U;
    result.airLimitLowerBlockCelsius = 5.0;
    result.airLimitLowerReduceStartCelsius = 10.0;
    result.airLimitUpperReduceStartCelsius = 30.0;
    result.airLimitUpperBlockCelsius = 35.0;
    return result;
}

IntegratorTransitionPolicy bridgeTemperaturePolicy() {
    return {IntegratorTransitionAction::Reset,
            IntegratorTransitionAction::Reset,
            IntegratorTransitionAction::Reset, 0.2};
}

ActuatorPlannerParameters bridgeActuatorPlannerParameters() {
    // Test-only timing values; no hardware or production commissioning value
    // is inferred from this integration fixture.
    ActuatorPlannerParameters result;
    result.switchingWindowMillis = 10'000U;
    result.minimumOnMillis = 2'000U;
    result.minimumOffMillis = 1'000U;
    result.polarityDeadTimeMillis = 3'000U;
    result.pulseAccumulatorCapMillis = 10'000U;
    result.counterDirectionConfirmationQuoteThreshold = 0.5;
    result.counterDirectionConfirmationDurationMillis = 2'000U;
    result.requestWatchdogMillis = 60'000U;
    result.outerFanPostRunMillis = 1'000U;
    result.innerFanPostRunMillis = 500U;
    return result;
}

void allowActuatorSafetyForTest(ActuatorPlanner& planner,
                                device_platform::SensorQualitySnapshot& sensor,
                                SensorSelectionRuntimeState& selection) {
    ActuationEvidence input;
    input.bootValidationComplete = true;
    input.configurationValidated = true;
    input.configurationRecoveryStatus =
        ConfigurationRecoveryStatus::RuntimeReady;
    input.persistenceValidated = true;
    input.persistenceLoadStatus = RunPersistenceLoadStatus::Current;
    input.loadDisposition = RunLoadDisposition::ResumeOffer;
    input.persistenceCoordinatorState = RunPersistenceCoordinatorState::Ready;
    input.activationKind = SafetyActivationKind::Resume;
    input.activationPersistenceResult = RunPersistenceResultStatus::Applied;
    input.processActivationApplied = true;
    input.sensorEvidenceValidated = true;
    input.explicitActivationRequested = true;
    input.plannerEvidenceValidated = true;
    input.thermalSafety = ThermalSafetyStatus::Ok;
    sensor.quality = device_platform::SensorQuality::Valid;
    selection.permission = SensorPeltierPermission::Allowed;
    input.peltierSensor = &sensor;
    input.sensorSelectionRuntime = &selection;
    input.actuatorPlanner = &planner;
    const auto evaluation = ActuationInterlock::evaluate(input);
    TEST_ASSERT_TRUE(evaluation.permission ==
                     ActuatorSafetyGateStatus::Allowed);
}

// Owner-Review F4: evaluateTemperatureControl() fails closed without a
// planner (Abschnitt 6.1/9.4); any fixture exercising it as the public
// Application API therefore needs the full planner-/driver-bound
// construction, not just the persistence-only 3-argument orchestrator.
// Bundles one instance of every collaborator so evaluateTemperatureControl()
// call sites do not need to hand-repeat this wiring.
struct ActuatorHandoffFixture {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator;
    TargetQualificationEvaluator evaluator;
    TemperatureController controller;
    ActuatorPlanner planner;
    device_platform_test_support::MockBidirectionalActuatorSink peltier;
    device_platform_test_support::MockBinaryOutputSink outerFan;
    device_platform_test_support::MockBinaryOutputSink innerFan;
    ActuatorPlanSinkDriver driver;
    device_platform::SensorQualitySnapshot safetySensor;
    SensorSelectionRuntimeState safetySelection;
    TemperatureControlApplicationOrchestrator application;

    ActuatorHandoffFixture()
        : coordinator(store, device_platform::StorageEpoch(1U),
                      RunCheckpointSchedule{}),
          controller(bridgeTemperatureParameters(), bridgeTemperaturePolicy()),
          planner(bridgeActuatorPlannerParameters()),
          driver(peltier, outerFan, innerFan),
          application(coordinator, controller, evaluator, planner, driver) {
        static_cast<void>(coordinator.loadAndInitialize());
        allowActuatorSafetyForTest(planner, safetySensor, safetySelection);
    }
};

TemperatureControlInput bridgeAirInput(std::uint64_t timestamp, double target,
                                       double measured) {
    TemperatureControlInput input;
    input.sampleTimestampMonotonicMillis = timestamp;
    input.targetCelsius = target;
    input.controlSensorRole = ControlSensorRole::Air;
    input.air.quality = device_platform::SensorQuality::Valid;
    // Per #20/FR2, only filteredCelsius is a normal control value.
    input.air.filteredCelsius = measured;
    input.air.rawCelsius = measured;
    return input;
}

void buildQualifierCredit(TargetQualificationEvaluator& evaluator) {
    TargetQualificationInput first;
    first.phase = QualificationPhase::Preheating;
    first.sampleTimestampMonotonicMillis = 100U;
    first.targetCelsius = 20.0;
    first.bandCelsius = 0.5;
    first.qualificationDurationMillis = 1'000U;
    first.effectiveGraceMillis = 500U;
    first.maximumAcceptedSampleGapMillis = 2'000U;
    first.controlSensorRole = ControlSensorRole::Air;
    first.air.quality = device_platform::SensorQuality::Valid;
    // Per #20/FR2, only filteredCelsius is a normal control value.
    first.air.filteredCelsius = 20.0;
    first.air.rawCelsius = 20.0;
    auto firstDecision = evaluator.evaluate(first);
    TEST_ASSERT_TRUE(evaluator.applyRamOnly(
        firstDecision, {{20.0, 0.5, ControlSensorRole::Air}, 0U, 0U}));

    first.sampleTimestampMonotonicMillis = 1'100U;
    auto credited = evaluator.evaluate(first);
    TEST_ASSERT_TRUE(credited.creditedInBandMillis > 0U);
    TEST_ASSERT_TRUE(evaluator.applyRamOnly(
        credited, {{20.0, 0.5, ControlSensorRole::Air}, 0U, 0U}));
}

ControlRequestContext lifecyclePlannerContext() {
    ControlRequestContext context;
    context.controlSensorRole = ControlSensorRole::Air;
    return context;
}

TemperatureControlResult lifecyclePlannerDemand(
    AbstractControlDirection direction, double quote, std::uint64_t sequence,
    std::uint64_t createdAt, const ControlRequestContext& context) {
    TemperatureControlResult result;
    result.status = TemperatureControlStatus::Demand;
    result.reason = TemperatureControlReason::None;
    result.airLimitState = AirLimitState::NotApplied;
    result.direction = direction;
    result.timeQuote = quote;
    ControlRequest request;
    request.identity.sequence = sequence;
    request.identity.createdAtMonotonicMillis = createdAt;
    request.context = context;
    request.direction = direction;
    request.timeQuote = quote;
    result.controlRequest = request;
    return result;
}

RunCommandState readyActiveRunWithSensorSelection(
    RunPersistenceCoordinator& coordinator, CommandId startId);
RunCommandState persistedFermentingRun(RunPersistenceCoordinator& coordinator,
                                       CommandId startId);
RunCommandState persistedCoolHoldingRun(RunPersistenceCoordinator& coordinator,
                                        CommandId startId);
RunCommandState readyActiveManualRunWithSensorSelection(
    RunPersistenceCoordinator& coordinator, CommandId startId);
CommandDecision continueWithAirDecision(const RunCommandState& state,
                                        CommandId id,
                                        std::uint64_t monotonicMillis);
CrossRolePlausibilityContext recoveryPlausibility(
    std::uint64_t evaluatedAtMonotonicMillis, bool productValid = true);

CommandDecision startDecision(
    const RunCommandState& state, CommandId id,
    std::uint64_t monotonicMillis = 100U,
    std::optional<ProgramDocument> program = std::nullopt,
    RunSensorMode sensorMode = RunSensorMode::Product) {
    ProgramStartRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        monotonicMillis,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.runId = "persisted-run";
    request.program = program.has_value() ? *program : runnableProgram();
    request.sourceProgramRevision =
        ::fermentation::RunProgramSourceRevision{1U};
    request.sensorMode = sensorMode;
    request.safetyAllowsStart = true;
    request.airSensorValid = true;
    request.coolingSensorValid = true;
    request.productSensorValid = true;
    return decideProgramStart(state, request);
}

ManualTimedRunSource manualTimedRecoverySource() {
    ManualTimedRunSource source;
    source.stage.targetTemperatureCelsius = 30.0;
    source.stage.durationMinutes = 60U;
    source.preheatEnabled = true;
    source.maximumProductWaitMinutes = 30U;
    source.targetQualification.bandCelsius = 0.5;
    source.targetQualification.durationMinutes = 10U;
    source.maximumTargetReachMinutes = 180U;
    source.completion.mode = CompletionMode::FinishWithoutCooling;
    return source;
}

CommandDecision manualTimedRecoveryStartDecision(const RunCommandState& state,
                                                 CommandId id,
                                                 bool productSensorValid) {
    ProgramStartRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        100U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.runId = "manual-timed-recovery";
    request.program = manualTimedRecoverySource();
    request.sourceProgramRevision.reset();
    request.sensorMode = RunSensorMode::Product;
    request.safetyAllowsStart = true;
    request.airSensorValid = true;
    request.coolingSensorValid = true;
    request.productSensorValid = productSensorValid;
    return decideProgramStart(state, request);
}

CommandDecision manualStartDecision(const RunCommandState& state,
                                    CommandId id) {
    ManualStartRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        100U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.plan.runId = "manual-persisted-run";
    request.plan.targetTemperatureCelsius = 12.0;
    request.plan.sensorMode = RunSensorMode::Air;
    request.plan.qualificationBandCelsius = 0.5;
    request.plan.qualificationDurationMinutes = 10U;
    request.plan.maximumTargetReachMinutes = 180U;
    request.safetyAllowsStart = true;
    request.airSensorValid = true;
    request.coolingSensorValid = true;
    request.productSensorValid = true;
    return decideManualStart(state, request);
}

CommandDecision stopDecision(const RunCommandState& state, CommandId id,
                             std::uint64_t monotonicMillis = 200U) {
    StopRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        monotonicMillis,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.option = StopOption::AbortAndTurnOff;
    return decideStop(state, request);
}

device_platform::StateStoreKey slotKey(const char* name) {
    const auto created = device_platform::StateStoreKey::create(name);
    TEST_ASSERT_TRUE(created.key.has_value());
    return *created.key;
}

std::string encodeCheckpointForTest(const RunPersistenceSnapshot& snapshot,
                                    device_platform::StorageEpoch epoch,
                                    std::uint32_t schema,
                                    std::uint64_t revision) {
    std::string payload;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCodecStatus::Success),
        static_cast<int>(encodeRunPersistenceSnapshot(snapshot, payload)));
    device_platform::StorageEnvelope envelope{device_platform::RecordTypeId{7U},
                                              schema,
                                              epoch,
                                              revision,
                                              std::nullopt,
                                              payload};
    std::string bytes;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(
            device_platform::encodeEnvelope(envelope, bytes, 8240U)));
    return bytes;
}

std::string encodeLegacyHeadForTest(const RunCheckpointReference& current,
                                    device_platform::StorageEpoch epoch) {
    RunPersistenceHead head;
    head.state = RunPersistenceHeadState::Committed;
    head.revision = 1U;
    head.current = current;
    const auto modern = encodeRunPersistenceHead(head, epoch);
    TEST_ASSERT_TRUE(modern.has_value());
    const auto decoded = device_platform::decodeEnvelope(*modern);
    TEST_ASSERT_TRUE(decoded.envelope.has_value());
    TEST_ASSERT_FALSE(decoded.envelope->payload.empty());
    auto payload = decoded.envelope->payload;
    // The current head encoder appends the explicit schema-4 HWM presence
    // byte. Removing its absent tag yields the historical schema-3 payload;
    // no legacy writer is part of production.
    payload.pop_back();
    device_platform::StorageEnvelope envelope{device_platform::RecordTypeId{8U},
                                              3U,
                                              epoch,
                                              1U,
                                              std::nullopt,
                                              std::move(payload)};
    std::string bytes;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(
            device_platform::encodeEnvelope(envelope, bytes, 256U)));
    return bytes;
}

void commitTombstone(
    device_platform_test_support::SimulatedPersistentStateStore& store) {
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 601U),
                                             trustedCheckpointTime(100U))
                             .status));
    StopRequest stop;
    stop.envelope = {602U,
                     CommandSource::LocalDisplay,
                     200U,
                     state.processState.transitionSequence,
                     state.runRevision,
                     std::nullopt,
                     std::nullopt,
                     true,
                     std::nullopt};
    stop.option = StopOption::AbortAndTurnOff;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, decideStop(state, stop),
                                             trustedCheckpointTime(200U))
                             .status));
}

void test_load_empty_then_commit_and_restore_run_projection() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(loaded.status));
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    auto program = runnableProgram();
    program.program.fermentationStages.front().targetTemperatureCelsius = 75.0;
    const auto decision = startDecision(state, 42U, 100U, program);
    TEST_ASSERT_TRUE(decision.proposed());
    const auto result = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_UINT32(1U, result.effectCount);

    store.restart();
    RunPersistenceCoordinator restored(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
    const auto afterBoot = restored.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(afterBoot.status));
    TEST_ASSERT_TRUE(afterBoot.snapshot.has_value());
    const auto runtime = restoreRunPersistenceSnapshot(*afterBoot.snapshot);
    TEST_ASSERT_TRUE(runtime.has_value());
    TEST_ASSERT_EQUAL_STRING("persisted-run", runtime->activeRunId.c_str());
    TEST_ASSERT_TRUE(runtime->activeProgramRun.has_value());
    const auto* source =
        storedProgram(runtime->activeProgramRun->snapshot().source);
    TEST_ASSERT_NOT_NULL(source);
    const auto target =
        source->program.fermentationStages.front().targetTemperatureCelsius;
    TEST_ASSERT_TRUE(target.has_value());
    TEST_ASSERT_EQUAL_DOUBLE(75.0, *target);
    TEST_ASSERT_EQUAL_DOUBLE(
        75.0,
        runtime->activeProgramRun->effectiveValues().targetTemperatureCelsius);
    // #21, 6.12: die persistierte Auswahl (sensorSelection) wird
    // uebernommen, der RAM-only-Laufzeitzustand (sensorSelectionRuntime)
    // dagegen fail-closed neu gesetzt - kein Wireformat traegt ihn, und
    // bootlokale Timer sind ueber einen Boot hinweg nicht gueltig. #18 muss
    // diesen Zustand vor jeder Peltier-Freigabe explizit neu bewerten.
    TEST_ASSERT_TRUE(runtime->sensorSelection.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionPhase::RestartRevalidationPending),
        static_cast<int>(runtime->sensorSelectionRuntime.phase));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(runtime->sensorSelectionRuntime.permission));
    TEST_ASSERT_FALSE(runtime->sensorSelectionRuntime
                          .fallbackWaitStartedAtMonotonicMillis.has_value());
    TEST_ASSERT_FALSE(
        runtime->sensorSelectionRuntime.lastAppliedMonotonicMillis.has_value());
}

void test_load_result_into_clears_stale_snapshot_on_reuse() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    RunPersistenceLoadResult destination;
    coordinator.loadAndInitializeInto(destination);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(destination.status));
    TEST_ASSERT_FALSE(destination.snapshot.has_value());

    destination.snapshot = RunPersistenceSnapshot{};
    coordinator.loadAndInitializeInto(destination);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::AlreadyInitialized),
        static_cast<int>(destination.status));
    TEST_ASSERT_FALSE(destination.snapshot.has_value());
}

void test_load_result_error_never_exposes_a_stale_snapshot() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    RunPersistenceLoadResult destination;
    destination.snapshot = RunPersistenceSnapshot{};
    store.injectReadFailure(slotKey("rh0"), true);

    coordinator.loadAndInitializeInto(destination);

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::ReadFailed),
        static_cast<int>(destination.status));
    TEST_ASSERT_FALSE(destination.snapshot.has_value());
}

void test_apply_recovery_time_correction_uses_persist_command_atomically() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());

    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 43U),
                                             trustedCheckpointTime(100U))
                             .status));
    state.processState.state = ProcessState::Fermenting;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 0U;
    state.processState.targetReachWarningIssued = false;
    state.processState.qualificationValidSinceMillis.reset();
    state.priorBootPhaseElapsed = TaggedPriorBootPhaseElapsed{
        ProcessState::Fermenting, PriorBootPhaseElapsed{100U, 300U}};
    state.recoveryEpisodeRevision = 2U;

    ApplyRecoveryTimeCorrectionRequest request;
    request.envelope.id = 44U;
    request.envelope.source = CommandSource::LocalDisplay;
    request.envelope.monotonicMillis = 200U;
    request.envelope.expectedStateSequence =
        state.processState.transitionSequence;
    request.envelope.expectedRunRevision = state.runRevision;
    request.envelope.expectedRecoveryEpisodeRevision =
        state.recoveryEpisodeRevision;
    request.envelope.confirmed = true;
    request.secondsDelta = 50U;
    const auto decision = decideApplyRecoveryTimeCorrection(state, request);
    TEST_ASSERT_TRUE(decision.proposed());

    const auto persisted = coordinator.persistCommand(
        state, decision, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(persisted.status));
    TEST_ASSERT_TRUE(state.nominalRecoveryAdjustment.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        50U, state.nominalRecoveryAdjustment->cumulativeAppliedSeconds);

    store.restart();
    RunPersistenceCoordinator restored(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
    const auto loaded = restored.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    TEST_ASSERT_TRUE(loaded.snapshot->nominalRecoveryAdjustment.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        50U,
        loaded.snapshot->nominalRecoveryAdjustment->cumulativeAppliedSeconds);
}

void test_unknown_outcome_is_resolved_by_exact_readback_and_duplicate_is_safe() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto decision = startDecision(state, 77U);
    store.setNextWriteFault(
        device_platform_test_support::SimulatedPersistentStateStore::
            WriteFault::PowerCutAfterCommitBeforeReturn);
    const auto result = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    const auto retry = coordinator.persistCommand(state, decision,
                                                  trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::AlreadyPersisted),
        static_cast<int>(retry.status));
}

void test_mutation_before_initialization_writes_nothing() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto result = coordinator.persistCommand(
        state, startDecision(state, 101U), trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotInitialized),
        static_cast<int>(result.status));
}

void test_load_is_single_use_and_does_not_reinitialize_live_state() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(coordinator.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::AlreadyInitialized),
        static_cast<int>(coordinator.loadAndInitialize().status));
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 150U),
                                             trustedCheckpointTime(100U))
                             .status));
}

void test_periodic_non_writes_are_truthful_and_do_not_apply() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState empty;
    empty.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NoActiveRun),
        static_cast<int>(
            coordinator.checkpointPeriodic(empty, trustedCheckpointTime(10U))
                .status));

    RunCommandState active;
    active.processState.state = ProcessState::Standby;
    const auto decision = startDecision(active, 202U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(active, decision, trustedCheckpointTime(100U))
                .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotDue),
        static_cast<int>(
            coordinator.checkpointPeriodic(active, trustedCheckpointTime(101U))
                .status));
}

void test_manual_completed_transition_commits_before_releasing_messages() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto start = manualStartDecision(state, 303U);
    TEST_ASSERT_TRUE(start.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state, start, trustedCheckpointTime(100U))
                .status));

    // The state machine produces this only after a real manual hold.  The
    // transition still has to pass the persistence gate before its message is
    // exposed to a caller.
    state.processState.state = ProcessState::ManualHolding;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 0U;
    ProcessSignals signals;
    const auto transition = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, signals,
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_TRUE(transition.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(TransitionReason::HoldFinishedByUser),
        static_cast<int>(transition.reason));
    store.setNextWriteFault(
        device_platform_test_support::SimulatedPersistentStateStore::
            WriteFault::FailBeforeBegin);
    const auto failed = coordinator.persistTransition(
        state, transition, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_EQUAL_UINT32(0U, failed.messageCount);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ManualHolding),
                          static_cast<int>(state.processState.state));

    const auto result = coordinator.persistTransition(
        state, transition, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Completed),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_UINT32(1U, result.messageCount);

    store.restart();
    RunPersistenceCoordinator restored(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
    const auto loaded = restored.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Completed),
        static_cast<int>(loaded.snapshot->processState.state));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunCheckpointVariant::ManualRun),
                          static_cast<int>(loaded.snapshot->variant));
}

void test_tombstone_boot_resets_schedule_to_the_new_boot_timebase() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto start = startDecision(state, 401U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state, start, trustedCheckpointTime(100U))
                .status));
    StopRequest stop;
    stop.envelope = {402U,
                     CommandSource::LocalDisplay,
                     200U,
                     state.processState.transitionSequence,
                     state.runRevision,
                     std::nullopt,
                     std::nullopt,
                     true,
                     std::nullopt};
    stop.option = StopOption::AbortAndTurnOff;
    const auto abort = decideStop(state, stop);
    TEST_ASSERT_TRUE(abort.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state, abort, trustedCheckpointTime(200U))
                .status));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto tombstone = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(tombstone.status));
    TEST_ASSERT_TRUE(tombstone.snapshot.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunCheckpointVariant::NoActiveRun),
                          static_cast<int>(tombstone.snapshot->variant));
    TEST_ASSERT_FALSE(
        tombstone.snapshot->actuatorPlannerParametersSnapshot.has_value());
    RunCommandState newRun;
    newRun.processState.state = ProcessState::Standby;
    const auto nextStart = startDecision(newRun, 403U, 10U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            afterBoot
                .persistCommand(newRun, nextStart, trustedCheckpointTime(10U))
                .status));
}

// Proves idempotency after a real restart without #18: the persisted
// command-ID window survives a tombstone load (loadAndInitialize populates
// persistedIds_ before the NoActiveRun/ReadyEmpty return), so replaying the
// same start command ID against a freshly booted coordinator is rejected
// without any write, RAM apply or effect -- no recovery API required.
void test_already_persisted_command_id_is_rejected_after_restart_via_tombstone() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const CommandId startId = 910U;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             startDecision(state, startId),
                                             trustedCheckpointTime(100U))
                             .status));
    StopRequest stop;
    stop.envelope = {911U,
                     CommandSource::LocalDisplay,
                     200U,
                     state.processState.transitionSequence,
                     state.runRevision,
                     std::nullopt,
                     std::nullopt,
                     true,
                     std::nullopt};
    stop.option = StopOption::AbortAndTurnOff;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, decideStop(state, stop),
                                             trustedCheckpointTime(200U))
                             .status));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(afterBoot.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(afterBoot.state()));

    RunCommandState newStandby;
    newStandby.processState.state = ProcessState::Standby;
    const auto writesBeforeRetry = store.writeCount();
    const auto retried = afterBoot.persistCommand(
        newStandby, startDecision(newStandby, startId, 10U),
        trustedCheckpointTime(10U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::AlreadyPersisted),
        static_cast<int>(retried.status));
    TEST_ASSERT_EQUAL_UINT32(0U, retried.effectCount);
    TEST_ASSERT_FALSE(newStandby.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeRetry),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(afterBoot.state()));

    // The stop command's ID is likewise remembered on the same level.
    const auto retriedStop = afterBoot.persistCommand(
        newStandby, startDecision(newStandby, 911U, 11U),
        trustedCheckpointTime(11U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::AlreadyPersisted),
        static_cast<int>(retriedStop.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeRetry),
                           static_cast<unsigned>(store.writeCount()));
}

void test_orphan_checkpoint_revision_is_never_reused_after_restart() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 501U),
                                             trustedCheckpointTime(100U))
                             .status));
    StopRequest stop;
    stop.envelope = {502U,
                     CommandSource::LocalDisplay,
                     200U,
                     state.processState.transitionSequence,
                     state.runRevision,
                     std::nullopt,
                     std::nullopt,
                     true,
                     std::nullopt};
    stop.option = StopOption::AbortAndTurnOff;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, decideStop(state, stop),
                                             trustedCheckpointTime(200U))
                             .status));

    // rc1 is the committed tombstone.  rc0 is no longer referenced; inject a
    // valid physical orphan with a deliberately higher envelope revision.
    const auto tombstoneBytes = store.read(slotKey("rc1"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(tombstoneBytes.status));
    const auto tombstoneEnvelope =
        device_platform::decodeEnvelope(tombstoneBytes.value);
    TEST_ASSERT_TRUE(tombstoneEnvelope.envelope.has_value());
    auto orphanEnvelope = *tombstoneEnvelope.envelope;
    orphanEnvelope.versionValue = 100U;
    std::string orphanBytes;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(device_platform::encodeEnvelope(orphanEnvelope,
                                                         orphanBytes, 8240U)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(store.write(slotKey("rc0"), orphanBytes)));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(afterBoot.loadAndInitialize().status));
    RunCommandState next;
    next.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(afterBoot
                             .persistCommand(next,
                                             startDecision(next, 503U, 10U),
                                             trustedCheckpointTime(10U))
                             .status));
    const auto replacement = store.read(slotKey("rc0"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(replacement.status));
    const auto replacementEnvelope =
        device_platform::decodeEnvelope(replacement.value);
    TEST_ASSERT_TRUE(replacementEnvelope.envelope.has_value());
    TEST_ASSERT_EQUAL_UINT64(101U, replacementEnvelope.envelope->versionValue);
}

void test_orphan_max_revision_is_sticky_and_blocks_new_writes() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    commitTombstone(store);
    const auto existing = store.read(slotKey("rc0"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(existing.status));
    const auto decoded = device_platform::decodeEnvelope(existing.value);
    TEST_ASSERT_TRUE(decoded.envelope.has_value());
    auto maxEnvelope = *decoded.envelope;
    maxEnvelope.versionValue = std::numeric_limits<std::uint64_t>::max();
    std::string maxBytes;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(
            device_platform::encodeEnvelope(maxEnvelope, maxBytes, 8240U)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(store.write(slotKey("rc0"), maxBytes)));
    store.restart();

    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(afterBoot.loadAndInitialize().status));
    RunCommandState next;
    next.processState.state = ProcessState::Standby;
    const auto result = afterBoot.persistCommand(
        next, startDecision(next, 603U, 10U), trustedCheckpointTime(10U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CounterOverflow),
        static_cast<int>(result.status));
}

void test_unknown_orphan_high_watermark_blocks_mutation() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    commitTombstone(store);
    store.restart();
    store.injectReadFailure(slotKey("rc0"), true);
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::ReadFailed),
        static_cast<int>(afterBoot.loadAndInitialize().status));
    RunCommandState next;
    next.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Blocked),
        static_cast<int>(afterBoot
                             .persistCommand(next,
                                             startDecision(next, 604U, 10U),
                                             trustedCheckpointTime(10U))
                             .status));
}

void test_empty_boot_always_disarms_injected_schedule() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunCheckpointSchedule schedule{};
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunCheckpointScheduleStatus::Success),
        static_cast<int>(schedule.confirm(100U)));
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), std::move(schedule));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(coordinator.loadAndInitialize().status));
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             startDecision(state, 605U, 10U),
                                             trustedCheckpointTime(10U))
                             .status));
}

void test_mutation_write_faults_at_each_cutpoint_are_classified() {
    using Fault = SequencedWriteStore::WriteFault;
    for (std::size_t writeNumber = 1U; writeNumber <= 3U; ++writeNumber) {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
            static_cast<int>(coordinator.loadAndInitialize().status));
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        store.faultAt(writeNumber, Fault::FailBeforeBegin);
        const auto result = coordinator.persistCommand(
            state, startDecision(state, 700U + writeNumber),
            trustedCheckpointTime(100U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                              static_cast<int>(state.processState.state));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                writeNumber == 1U
                    ? RunPersistenceCoordinatorState::ReadyEmpty
                    : RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
    }
}

void test_unknown_outcome_at_each_mutation_write_is_resolved() {
    using Fault = SequencedWriteStore::WriteFault;
    for (std::size_t writeNumber = 1U; writeNumber <= 3U; ++writeNumber) {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        store.faultAt(writeNumber, Fault::PowerCutAfterCommitBeforeReturn);
        const auto result = coordinator.persistCommand(
            state, startDecision(state, 710U + writeNumber),
            trustedCheckpointTime(100U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(result.status));
        TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_UINT32(1U, result.effectCount);
    }
}

void test_unknown_outcome_with_exact_old_bytes_is_not_written() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 715U),
                                             trustedCheckpointTime(100U))
                             .status));
    // The sixth write is the next Committed-Head write.  Its old value is the
    // already committed Prepared-Head bytes, so this is an Existing+old-bytes
    // readback rather than an absent-key NotFound case.
    store.unknownWithoutCommitAt(6U);
    const auto result = coordinator.persistCommand(
        state, stopDecision(state, 716U), trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Changed),
                          static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
}

void test_capacity_faults_at_each_mutation_cutpoint_are_classified() {
    using Fault = SequencedWriteStore::WriteFault;
    for (std::size_t writeNumber = 1U; writeNumber <= 3U; ++writeNumber) {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        store.faultAt(writeNumber, Fault::CapacityExceeded);
        const auto result = coordinator.persistCommand(
            state, startDecision(state, 718U + writeNumber),
            trustedCheckpointTime(100U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CapacityExceeded),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                              static_cast<int>(state.processState.state));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                writeNumber == 1U
                    ? RunPersistenceCoordinatorState::ReadyEmpty
                    : RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
    }
}

void test_unknown_outcome_not_found_distinguishes_absent_and_existing_head() {
    using Fault = SequencedWriteStore::WriteFault;
    const auto head = slotKey("rh0");

    SequencedWriteStore absent;
    RunPersistenceCoordinator emptyCoordinator(
        absent, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(emptyCoordinator.loadAndInitialize());
    absent.forceNotFound(head, true);
    absent.faultAt(1U, Fault::PowerCutAfterCommitBeforeReturn);
    RunCommandState emptyState;
    emptyState.processState.state = ProcessState::Standby;
    const auto absentResult = emptyCoordinator.persistCommand(
        emptyState, startDecision(emptyState, 720U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(absentResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Unchanged),
                          static_cast<int>(absentResult.durability));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(emptyCoordinator.state()));

    SequencedWriteStore existing;
    RunPersistenceCoordinator existingCoordinator(
        existing, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(existingCoordinator.loadAndInitialize());
    RunCommandState active;
    active.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(existingCoordinator
                             .persistCommand(active,
                                             startDecision(active, 721U),
                                             trustedCheckpointTime(100U))
                             .status));
    existing.forceNotFound(head, true);
    existing.faultAt(existing.writeCount() + 1U,
                     Fault::PowerCutAfterCommitBeforeReturn);
    const auto existingResult = existingCoordinator.persistCommand(
        active, stopDecision(active, 722U), trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(existingResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceDurability::MayHaveChanged),
        static_cast<int>(existingResult.durability));
    TEST_ASSERT_EQUAL_UINT32(0U, existingResult.effectCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(existingCoordinator.state()));
}

void test_unknown_outcome_unresolvable_readbacks_block_every_mutation_step() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    for (const auto readFault : {ReadFault::ForeignBytes, ReadFault::ReadError,
                                 ReadFault::CapacityError}) {
        for (std::size_t writeNumber = 1U; writeNumber <= 3U; ++writeNumber) {
            SequencedWriteStore store;
            RunPersistenceCoordinator coordinator(
                store, device_platform::StorageEpoch(1U),
                RunCheckpointSchedule{});
            static_cast<void>(coordinator.loadAndInitialize());
            RunCommandState state;
            state.processState.state = ProcessState::Standby;
            store.faultAt(writeNumber, Fault::PowerCutAfterCommitBeforeReturn);
            store.readFaultAt(writeNumber, readFault);
            const auto result = coordinator.persistCommand(
                state, startDecision(state, 760U + writeNumber),
                trustedCheckpointTime(100U));
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(
                    RunPersistenceResultStatus::PersistenceIndeterminate),
                static_cast<int>(result.status));
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(
                    RunPersistenceCoordinatorState::BlockedIndeterminate),
                static_cast<int>(coordinator.state()));
            TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
            TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                                  static_cast<int>(state.processState.state));
        }
    }
}

void test_unknown_outcome_absent_slot_not_found_is_not_indeterminate() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    store.faultAt(2U, Fault::PowerCutAfterCommitBeforeReturn);
    store.readFaultAt(2U, ReadFault::NotFound);
    const auto result = coordinator.persistCommand(
        state, startDecision(state, 764U), trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Changed),
                          static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
}

// Closes the remaining resolvable-outcome cells the review flagged as
// missing: exact old bytes at a Prepared-Head that already had a committed
// predecessor, and exact old bytes at a target checkpoint slot that a prior
// command already occupied (the target slot alternates 0 -> 1 -> 0, so a
// third command's target lands back on the first command's real content).
void test_unknown_outcome_old_bytes_at_prepared_head_and_occupied_target_slot() {
    // Prepared-Head: the second command's Prepared-Head write always reads
    // its `old` argument from the coordinator's in-memory currentHead_, so
    // it is real/Existing (the first command's committed head) here.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 startDecision(state, 870U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        store.unknownWithoutCommitAt(4U);
        const auto result = coordinator.persistCommand(
            state, stopDecision(state, 871U), trustedCheckpointTime(200U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::PreparedHead),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Unchanged),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
        TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_UINT(4U, static_cast<unsigned>(store.writeCount()));
    }

    // Target checkpoint slot: a fresh read precedes every slot write, so a
    // third command's target (back at the first command's physical slot)
    // genuinely observes real old content. By this point the Prepared-Head
    // for this command is already durably staged, so any slot-step outcome
    // -- old bytes or not -- leaves the coordinator blocked pending reboot.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 startDecision(state, 872U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 stopDecision(state, 873U),
                                                 trustedCheckpointTime(200U))
                                 .status));
        store.unknownWithoutCommitAt(8U);
        const auto result =
            coordinator.persistCommand(state, startDecision(state, 874U, 300U),
                                       trustedCheckpointTime(300U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::CheckpointSlot),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_UINT(8U, static_cast<unsigned>(store.writeCount()));
        // The third command's RAM apply never ran: the run stopped by the
        // second command stays stopped, no new run was installed.
        TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                              static_cast<int>(state.processState.state));
    }
}

// A NotFound readback at a target checkpoint slot that a prior command
// already occupied is not equivalent to the never-written (Absent) case --
// only the Absent+NotFound combination resolves cleanly. Existing+NotFound
// stays unresolvable.
void test_unknown_outcome_not_found_at_a_previously_occupied_target_slot() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 880U),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, stopDecision(state, 881U),
                                             trustedCheckpointTime(200U))
                             .status));
    store.faultAt(8U, Fault::PowerCutAfterCommitBeforeReturn);
    store.readFaultAt(8U, ReadFault::NotFound);
    const auto result = coordinator.persistCommand(
        state, startDecision(state, 882U, 300U), trustedCheckpointTime(300U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::CheckpointSlot),
                          static_cast<int>(result.step));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Changed),
                          static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_UINT(8U, static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(state.processState.state));
}

// The periodic new-bytes cells the review flagged as missing: an ambiguous
// status that actually did commit resolves via exact-new-bytes readback to
// a successful CheckpointWritten, for both the periodic slot and the
// periodic Committed-Head.
void test_periodic_unknown_outcome_resolves_to_written_for_slot_and_head() {
    using Fault = SequencedWriteStore::WriteFault;
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 startDecision(state, 890U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        store.faultAt(4U, Fault::PowerCutAfterCommitBeforeReturn);
        const auto result = coordinator.checkpointPeriodic(
            state, trustedCheckpointTime(300100U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::CommittedHead),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
        // Pins the exact write numbering the fault targets: 3 command writes
        // plus periodic slot(4) and head(5). A status-only assertion could
        // not distinguish "the ambiguous slot write resolved via exact-new-
        // bytes readback" from "the fault never fired at all".
        TEST_ASSERT_EQUAL_UINT(5U, static_cast<unsigned>(store.writeCount()));
    }
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 startDecision(state, 891U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        store.faultAt(5U, Fault::PowerCutAfterCommitBeforeReturn);
        const auto result = coordinator.checkpointPeriodic(
            state, trustedCheckpointTime(300100U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::CommittedHead),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_UINT(5U, static_cast<unsigned>(store.writeCount()));
    }
}

// The periodic old-bytes cells the review flagged as missing: a second
// periodic checkpoint's slot target cycles back to the slot the first
// command originally wrote, and its Committed-Head old value is the first
// periodic checkpoint's real committed head -- both genuinely Existing. An
// ambiguous status that never actually wrote resolves to that untouched old
// content, and (unlike the non-periodic Prepared/Committed transaction)
// resolves cleanly back to Ready rather than blocking.
void test_periodic_unknown_outcome_old_bytes_preserve_existing_slot_and_head() {
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 startDecision(state, 900U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(
                coordinator
                    .checkpointPeriodic(state, trustedCheckpointTime(300100U))
                    .status));
        store.unknownWithoutCommitAt(6U);
        const auto result = coordinator.checkpointPeriodic(
            state, trustedCheckpointTime(600200U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::CheckpointSlot),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Unchanged),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
        TEST_ASSERT_EQUAL_UINT32(0U, result.messageCount);
        TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_UINT(6U, static_cast<unsigned>(store.writeCount()));
    }
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(coordinator
                                 .persistCommand(state,
                                                 startDecision(state, 901U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(
                coordinator
                    .checkpointPeriodic(state, trustedCheckpointTime(300100U))
                    .status));
        store.unknownWithoutCommitAt(7U);
        const auto result = coordinator.checkpointPeriodic(
            state, trustedCheckpointTime(600200U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::CommittedHead),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
        TEST_ASSERT_EQUAL_UINT32(0U, result.messageCount);
        TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_UINT(7U, static_cast<unsigned>(store.writeCount()));
    }
}

// Periodic target slot was never written (Absent): a fresh read precedes the
// write, so the ambiguous status resolves via the NotFound+Absent branch to
// a clean, fully recoverable rejection.
void test_periodic_target_slot_absent_not_found_resolves_cleanly() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 910U),
                                             trustedCheckpointTime(100U))
                             .status));
    store.faultAt(4U, Fault::PowerCutAfterCommitBeforeReturn);
    store.readFaultAt(4U, ReadFault::NotFound);
    const auto result =
        coordinator.checkpointPeriodic(state, trustedCheckpointTime(300100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::CheckpointSlot),
                          static_cast<int>(result.step));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Unchanged),
                          static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
    TEST_ASSERT_EQUAL_UINT32(0U, result.messageCount);
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    // Proves the head write never even started: WriteFailed at the slot
    // cutpoint is exactly one write, not two.
    TEST_ASSERT_EQUAL_UINT(4U, static_cast<unsigned>(store.writeCount()));
}

// Periodic Committed-Head old value is always Existing once currentHead_ is
// set (it is read from memory, never re-read live): an ambiguous status
// resolved by a NotFound readback is a genuine, unresolvable mismatch.
void test_periodic_committed_head_existing_not_found_is_indeterminate() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 911U),
                                             trustedCheckpointTime(100U))
                             .status));
    store.faultAt(5U, Fault::PowerCutAfterCommitBeforeReturn);
    store.readFaultAt(5U, ReadFault::NotFound);
    const auto result =
        coordinator.checkpointPeriodic(state, trustedCheckpointTime(300100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::CommittedHead),
                          static_cast<int>(result.step));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Changed),
                          static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
    TEST_ASSERT_EQUAL_UINT32(0U, result.messageCount);
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_UINT(5U, static_cast<unsigned>(store.writeCount()));
}

// Periodic target slot was already occupied by an earlier periodic
// checkpoint's counterpart (slot rotation 0 -> 1 -> 0): a fresh read
// precedes the write and genuinely observes real old content, so a
// NotFound readback after the ambiguous write is an unresolvable mismatch,
// not a clean rollback -- unlike the Absent case above.
void test_periodic_target_slot_existing_not_found_is_indeterminate() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 912U),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            coordinator
                .checkpointPeriodic(state, trustedCheckpointTime(300100U))
                .status));
    store.faultAt(6U, Fault::PowerCutAfterCommitBeforeReturn);
    store.readFaultAt(6U, ReadFault::NotFound);
    const auto result =
        coordinator.checkpointPeriodic(state, trustedCheckpointTime(600200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::CheckpointSlot),
                          static_cast<int>(result.step));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceDurability::MayHaveChanged),
        static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
    TEST_ASSERT_EQUAL_UINT32(0U, result.messageCount);
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_UINT(6U, static_cast<unsigned>(store.writeCount()));
}

void test_load_fallback_orphan_and_schema_epoch_matrix() {
    SequencedWriteStore orphan;
    RunPersistenceCoordinator seed(orphan, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistCommand(state, startDecision(state, 770U),
                                             trustedCheckpointTime(100U))
                             .status));
    orphan.restart();
    orphan.forceNotFound(slotKey("rh0"), true);
    RunPersistenceCoordinator orphanBoot(
        orphan, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceLoadStatus::NotReconstructibleOrphanedState),
        static_cast<int>(orphanBoot.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(orphanBoot.state()));

    SequencedWriteStore fallback;
    RunPersistenceCoordinator running(
        fallback, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(running.loadAndInitialize());
    RunCommandState active;
    active.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(running
                             .persistCommand(active,
                                             startDecision(active, 771U),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            running.checkpointPeriodic(active, trustedCheckpointTime(300100U))
                .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            running.checkpointPeriodic(active, trustedCheckpointTime(600200U))
                .status));
    // The current reference is now rc0/revision 3; the fallback is
    // rc1/revision 2, so the fallback-side reconstruction cannot accidentally
    // keep its initial checkpoint revision of 1.
    fallback.backing().injectCorruption(slotKey("rc0"), "damaged-current");
    fallback.restart();
    RunPersistenceCoordinator recovered(
        fallback, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(recovered.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_FALSE(RunPersistenceCoordinatorTestAccess::slotLoaded(
        recovered,
        RunPersistenceCoordinatorTestAccess::currentReference(recovered).slot));
    TEST_ASSERT_TRUE(RunPersistenceCoordinatorTestAccess::slotLoaded(
        recovered,
        RunPersistenceCoordinatorTestAccess::fallbackReference(recovered)
            .slot));
    TEST_ASSERT_EQUAL_UINT64(
        4U,
        RunPersistenceCoordinatorTestAccess::nextCheckpointRevision(recovered));
    TEST_ASSERT_EQUAL_UINT(
        1U,
        static_cast<unsigned>(
            RunPersistenceCoordinatorTestAccess::persistedIdCount(recovered)));
    TEST_ASSERT_EQUAL_UINT64(
        771U, RunPersistenceCoordinatorTestAccess::persistedId(recovered, 0U));
    // The first externally writing FallbackRecoveryPending API is Commit 7;
    // its end-to-end write must assert that this reconstructed high-watermark
    // is used and that this persisted command ID is deduplicated.
    RunCommandState blockedState;
    blockedState.processState.state = ProcessState::Standby;
    const auto writesBeforeRecovery = fallback.writeCount();
    const auto blockedMutation = recovered.persistCommand(
        blockedState, startDecision(blockedState, 773U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(blockedMutation.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(blockedMutation.coordinatorState));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeRecovery),
                           static_cast<unsigned>(fallback.writeCount()));

    fallback.backing().injectCorruption(slotKey("rc1"), "damaged-fallback");
    fallback.restart();
    RunPersistenceCoordinator unrecoverable(
        fallback, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NotReconstructible),
        static_cast<int>(unrecoverable.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(unrecoverable.state()));

    SequencedWriteStore foreign;
    RunPersistenceCoordinator foreignSeed(
        foreign, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(foreignSeed.loadAndInitialize());
    RunCommandState foreignState;
    foreignState.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(foreignSeed
                             .persistCommand(foreignState,
                                             startDecision(foreignState, 772U),
                                             trustedCheckpointTime(100U))
                             .status));
    const auto bytes = foreign.read(slotKey("rc0"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(bytes.status));
    const auto decoded = device_platform::decodeEnvelope(bytes.value);
    TEST_ASSERT_TRUE(decoded.envelope.has_value());
    auto foreignEnvelope = *decoded.envelope;
    foreignEnvelope.storageEpoch = device_platform::StorageEpoch(99U);
    std::string foreignBytes;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(device_platform::encodeEnvelope(foreignEnvelope,
                                                         foreignBytes, 8240U)));
    foreign.backing().injectCorruption(slotKey("rc0"), foreignBytes);
    foreign.restart();
    RunPersistenceCoordinator foreignBoot(
        foreign, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::ForeignEpoch),
        static_cast<int>(foreignBoot.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(foreignBoot.state()));

    auto unsupportedEnvelope = *decoded.envelope;
    unsupportedEnvelope.storageEpoch = device_platform::StorageEpoch(1U);
    unsupportedEnvelope.schemaVersion = 99U;
    std::string unsupportedBytes;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(device_platform::encodeEnvelope(
            unsupportedEnvelope, unsupportedBytes, 8240U)));
    foreign.backing().injectCorruption(slotKey("rc0"), unsupportedBytes);
    foreign.restart();
    RunPersistenceCoordinator unsupportedBoot(
        foreign, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::UnsupportedSchema),
        static_cast<int>(unsupportedBoot.loadAndInitialize().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(unsupportedBoot.state()));
}

void test_tombstone_fallback_does_not_enter_recovery_pending() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());

    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 990U),
                                             trustedCheckpointTime(100U))
                             .status));

    StopRequest stop;
    stop.envelope = {991U,
                     CommandSource::LocalDisplay,
                     200U,
                     state.processState.transitionSequence,
                     state.runRevision,
                     std::nullopt,
                     std::nullopt,
                     true,
                     std::nullopt};
    stop.option = StopOption::AbortAndTurnOff;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, decideStop(state, stop),
                                             trustedCheckpointTime(200U))
                             .status));

    // Start another run so the valid active Current carries the valid
    // NoActiveRun tombstone as its fallback.
    RunCommandState nextRun;
    nextRun.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(nextRun,
                                             startDecision(nextRun, 992U, 300U),
                                             trustedCheckpointTime(300U))
                             .status));
    const auto current =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
    const auto fallback =
        RunPersistenceCoordinatorTestAccess::fallbackReference(coordinator);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunCheckpointVariant::ProgramRun),
                          static_cast<int>(current.variant));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunCheckpointVariant::NoActiveRun),
                          static_cast<int>(fallback.variant));

    store.backing().injectCorruption(
        current.slot == 0U ? slotKey("rc0") : slotKey("rc1"),
        "damaged-current");
    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NotReconstructible),
        static_cast<int>(loaded.status));
    TEST_ASSERT_FALSE(loaded.snapshot.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(afterBoot.state()));
}

void test_current_fallback_snapshot_identity_contract() {
    const auto epoch = device_platform::StorageEpoch{1U};
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, epoch, RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedFermentingRun(seed, 995U);
    const auto initialReference =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    const auto initialBytes =
        store.read(slotKey(initialReference.slot == 0U ? "rc0" : "rc1"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(initialBytes.status));
    auto initialRecord = decodeRunPersistenceRecord(initialBytes.value, epoch);
    TEST_ASSERT_TRUE(initialRecord.has_value());

    auto currentSnapshot = initialRecord->snapshot;
    currentSnapshot.actuatorPlannerParametersSnapshot =
        bridgeActuatorPlannerParameters();
    ++currentSnapshot.runRevision;
    const auto currentBytes = encodeCheckpointForTest(
        currentSnapshot, epoch, kCurrentRunPersistenceSchema, 2U);
    const auto currentRecord = decodeRunPersistenceRecord(currentBytes, epoch);
    TEST_ASSERT_TRUE(currentRecord.has_value());

    auto installFallback = [&](RunPersistenceSnapshot fallbackSnapshot) {
        const auto fallbackBytes = encodeCheckpointForTest(
            fallbackSnapshot, epoch, kCurrentRunPersistenceSchema, 1U);
        const auto fallbackRecord =
            decodeRunPersistenceRecord(fallbackBytes, epoch);
        if (!fallbackRecord.has_value()) return false;
        RunPersistenceHead head;
        head.state = RunPersistenceHeadState::Committed;
        head.revision = 3U;
        head.current = makeRunCheckpointReference(1U, *currentRecord, epoch);
        head.fallback = makeRunCheckpointReference(0U, *fallbackRecord, epoch);
        const auto headBytes = encodeRunPersistenceHead(head, epoch);
        if (!headBytes.has_value()) return false;
        return store.backing().write(slotKey("rc0"), fallbackBytes) ==
                   device_platform::StateStoreWriteStatus::Success &&
               store.backing().write(slotKey("rc1"), currentBytes) ==
                   device_platform::StateStoreWriteStatus::Success &&
               store.backing().write(slotKey("rh0"), *headBytes) ==
                   device_platform::StateStoreWriteStatus::Success;
    };

    // An older run owns its own snapshot; it is not compared with Current.
    auto olderRun = initialRecord->snapshot;
    olderRun.activeRunId = "older-run";
    olderRun.actuatorPlannerParametersSnapshot =
        bridgeActuatorPlannerParameters();
    olderRun.actuatorPlannerParametersSnapshot->minimumOnMillis += 1U;
    TEST_ASSERT_TRUE(installFallback(olderRun));
    store.restart();
    RunPersistenceCoordinator olderRunBoot(store, epoch,
                                           RunCheckpointSchedule{});
    const auto olderLoaded = olderRunBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(olderLoaded.status));
    TEST_ASSERT_TRUE(olderLoaded.snapshot.has_value());
    TEST_ASSERT_TRUE(
        olderLoaded.snapshot->actuatorPlannerParametersSnapshot.has_value());
    TEST_ASSERT_TRUE(*olderLoaded.snapshot->actuatorPlannerParametersSnapshot ==
                     *currentSnapshot.actuatorPlannerParametersSnapshot);

    // Same logical run, different run revisions: the immutable snapshot is
    // identical and therefore remains loadable.
    auto sameRunFallback = currentSnapshot;
    --sameRunFallback.runRevision;
    TEST_ASSERT_TRUE(installFallback(sameRunFallback));
    store.restart();
    RunPersistenceCoordinator sameRunBoot(store, epoch,
                                          RunCheckpointSchedule{});
    const auto sameRunLoaded = sameRunBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(sameRunLoaded.status));
    TEST_ASSERT_TRUE(sameRunLoaded.snapshot.has_value());
    TEST_ASSERT_TRUE(
        sameRunLoaded.snapshot->actuatorPlannerParametersSnapshot.has_value());

    // A changed snapshot for the same run is a reconstruction blocker.
    auto mismatchedFallback = sameRunFallback;
    mismatchedFallback.actuatorPlannerParametersSnapshot->minimumOnMillis += 1U;
    TEST_ASSERT_TRUE(installFallback(mismatchedFallback));
    store.restart();
    RunPersistenceCoordinator mismatchBoot(store, epoch,
                                           RunCheckpointSchedule{});
    const auto mismatchLoaded = mismatchBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NotReconstructible),
        static_cast<int>(mismatchLoaded.status));
    TEST_ASSERT_FALSE(mismatchLoaded.snapshot.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(mismatchBoot.state()));
}

enum class CorePreCommitFailure {
    Codec,
    Write,
    Capacity,
    NotWritten,
};

void test_write_snapshot_core_rolls_back_loaded_active_run_before_commit() {
    using Fault = SequencedWriteStore::WriteFault;
    for (const auto failure :
         {CorePreCommitFailure::Codec, CorePreCommitFailure::Write,
          CorePreCommitFailure::Capacity, CorePreCommitFailure::NotWritten}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(seed.persistCommand(state,
                                                 startDecision(state, 993U),
                                                 trustedCheckpointTime(100U))
                                 .status));

        store.restart();
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::Current),
            static_cast<int>(loaded.status));
        TEST_ASSERT_TRUE(loaded.snapshot.has_value());
        const auto before = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(before.has_value());
        auto snapshot = *loaded.snapshot;
        if (failure == CorePreCommitFailure::Codec) {
            snapshot = RunPersistenceSnapshot{};
        } else if (failure == CorePreCommitFailure::Write) {
            store.faultAt(1U, Fault::FailBeforeBegin);
        } else if (failure == CorePreCommitFailure::Capacity) {
            store.faultAt(1U, Fault::CapacityExceeded);
        } else {
            store.unknownWithoutCommitAt(1U);
        }

        const auto result =
            RunPersistenceCoordinatorTestAccess::writeSnapshotCore(
                coordinator, snapshot, trustedCheckpointTime(200U), false,
                *before, RunPersistenceMutationKind::Recovery, std::nullopt,
                std::nullopt, RunPersistenceFallbackDirective{},
                RunPersistenceCoordinatorState::LoadedActiveRun);
        const auto expectedStatus =
            failure == CorePreCommitFailure::Codec
                ? RunPersistenceResultStatus::InvalidDecision
            : failure == CorePreCommitFailure::Capacity
                ? RunPersistenceResultStatus::CapacityExceeded
                : RunPersistenceResultStatus::WriteFailed;
        TEST_ASSERT_EQUAL_INT(static_cast<int>(expectedStatus),
                              static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
            static_cast<int>(result.coordinatorState));
        TEST_ASSERT_EQUAL_UINT(failure == CorePreCommitFailure::Codec ? 0U : 1U,
                               static_cast<unsigned>(store.writeCount()));
    }
}

void test_write_snapshot_core_rolls_back_fallback_recovery_before_commit() {
    using Fault = SequencedWriteStore::WriteFault;
    for (const auto failure :
         {CorePreCommitFailure::Codec, CorePreCommitFailure::Write,
          CorePreCommitFailure::Capacity, CorePreCommitFailure::NotWritten}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(seed.persistCommand(state,
                                                 startDecision(state, 994U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(
                seed.checkpointPeriodic(state, trustedCheckpointTime(300100U))
                    .status));

        store.backing().injectCorruption(slotKey("rc1"), "damaged-current");
        store.restart();
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
            static_cast<int>(loaded.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::FallbackRecoveryPending),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_TRUE(loaded.snapshot.has_value());
        const auto before = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(before.has_value());
        const auto current =
            RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
        const auto fallback =
            RunPersistenceCoordinatorTestAccess::fallbackReference(coordinator);
        auto snapshot = *loaded.snapshot;
        if (failure == CorePreCommitFailure::Codec) {
            snapshot = RunPersistenceSnapshot{};
        } else if (failure == CorePreCommitFailure::Write) {
            store.faultAt(1U, Fault::FailBeforeBegin);
        } else if (failure == CorePreCommitFailure::Capacity) {
            store.faultAt(1U, Fault::CapacityExceeded);
        } else {
            store.unknownWithoutCommitAt(1U);
        }

        const auto result =
            RunPersistenceCoordinatorTestAccess::writeSnapshotCore(
                coordinator, snapshot, trustedCheckpointTime(200U), false,
                *before, RunPersistenceMutationKind::Recovery, std::nullopt,
                current.slot,
                RunPersistenceFallbackDirective{
                    RunPersistenceFallbackMode::SetExplicitReference, fallback},
                RunPersistenceCoordinatorState::FallbackRecoveryPending);
        const auto expectedStatus =
            failure == CorePreCommitFailure::Codec
                ? RunPersistenceResultStatus::InvalidDecision
            : failure == CorePreCommitFailure::Capacity
                ? RunPersistenceResultStatus::CapacityExceeded
                : RunPersistenceResultStatus::WriteFailed;
        TEST_ASSERT_EQUAL_INT(static_cast<int>(expectedStatus),
                              static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::FallbackRecoveryPending),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::FallbackRecoveryPending),
            static_cast<int>(result.coordinatorState));
        TEST_ASSERT_EQUAL_UINT(failure == CorePreCommitFailure::Codec ? 0U : 1U,
                               static_cast<unsigned>(store.writeCount()));
    }
}

void test_write_snapshot_core_indeterminate_always_blocks_loaded_and_fallback() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;

    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(seed.persistCommand(state,
                                                 startDecision(state, 995U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        store.restart();
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        TEST_ASSERT_TRUE(loaded.snapshot.has_value());
        const auto before = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(before.has_value());
        store.faultAt(1U, Fault::PowerCutAfterCommitBeforeReturn);
        store.readFaultAt(1U, ReadFault::ReadError);
        const auto result =
            RunPersistenceCoordinatorTestAccess::writeSnapshotCore(
                coordinator, *loaded.snapshot, trustedCheckpointTime(200U),
                false, *before, RunPersistenceMutationKind::Recovery,
                std::nullopt, std::nullopt, RunPersistenceFallbackDirective{},
                RunPersistenceCoordinatorState::LoadedActiveRun);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceResultStatus::PersistenceIndeterminate),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
    }

    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(seed.persistCommand(state,
                                                 startDecision(state, 996U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(
                seed.checkpointPeriodic(state, trustedCheckpointTime(300100U))
                    .status));
        store.backing().injectCorruption(slotKey("rc1"), "damaged-current");
        store.restart();
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        TEST_ASSERT_TRUE(loaded.snapshot.has_value());
        const auto before = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(before.has_value());
        const auto current =
            RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
        const auto fallback =
            RunPersistenceCoordinatorTestAccess::fallbackReference(coordinator);
        store.faultAt(1U, Fault::PowerCutAfterCommitBeforeReturn);
        store.readFaultAt(1U, ReadFault::ReadError);
        const auto result =
            RunPersistenceCoordinatorTestAccess::writeSnapshotCore(
                coordinator, *loaded.snapshot, trustedCheckpointTime(200U),
                false, *before, RunPersistenceMutationKind::Recovery,
                std::nullopt, current.slot,
                RunPersistenceFallbackDirective{
                    RunPersistenceFallbackMode::SetExplicitReference, fallback},
                RunPersistenceCoordinatorState::FallbackRecoveryPending);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceResultStatus::PersistenceIndeterminate),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
    }
}

void test_same_slot_overrides_fail_closed_before_any_write() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 980U),
                                             trustedCheckpointTime(100U))
                             .status));

    const auto current =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
    const auto writesBefore = store.writeCount();
    const RunPersistenceSnapshot snapshot;
    const RunCommandState before;
    const auto reject = [&](bool periodic,
                            RunPersistenceMutationKind mutationKind,
                            std::optional<RunCheckpointReference> fallback) {
        const auto fallbackDirective =
            fallback.has_value()
                ? RunPersistenceFallbackDirective{RunPersistenceFallbackMode::
                                                      SetExplicitReference,
                                                  fallback}
                : RunPersistenceFallbackDirective{};
        return RunPersistenceCoordinatorTestAccess::writeSnapshotCore(
            coordinator, snapshot, trustedCheckpointTime(200U), periodic,
            before, mutationKind, std::nullopt, current.slot, fallbackDirective,
            RunPersistenceCoordinatorState::Ready);
    };

    const auto recoveryWithoutFallback =
        reject(false, RunPersistenceMutationKind::Recovery, std::nullopt);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(recoveryWithoutFallback.status));

    const auto recoveryWithSameSlotFallback =
        reject(false, RunPersistenceMutationKind::Recovery, current);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(recoveryWithSameSlotFallback.status));

    const auto periodicSameSlot =
        reject(true, RunPersistenceMutationKind::Recovery, std::nullopt);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(periodicSameSlot.status));

    const auto nonRecoverySameSlot =
        reject(false, RunPersistenceMutationKind::Command, std::nullopt);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(nonRecoverySameSlot.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(coordinator.state()));
}

void test_fallback_directive_rejects_invalid_mode_reference_combinations() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 997U),
                                             trustedCheckpointTime(100U))
                             .status));

    const auto current =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
    const RunPersistenceSnapshot snapshot;
    const auto writesBefore = store.writeCount();
    const auto reject = [&](RunPersistenceFallbackDirective directive) {
        return RunPersistenceCoordinatorTestAccess::writeSnapshotCore(
            coordinator, snapshot, trustedCheckpointTime(200U), false, state,
            RunPersistenceMutationKind::Recovery, std::nullopt,
            1U - current.slot, directive,
            RunPersistenceCoordinatorState::Ready);
    };

    for (const auto directive :
         {RunPersistenceFallbackDirective{
              RunPersistenceFallbackMode::UseStandardFallback, current},
          RunPersistenceFallbackDirective{
              RunPersistenceFallbackMode::ClearFallback, current},
          RunPersistenceFallbackDirective{
              RunPersistenceFallbackMode::SetExplicitReference, std::nullopt},
          RunPersistenceFallbackDirective{
              RunPersistenceFallbackMode::SetExplicitReference, current},
          RunPersistenceFallbackDirective{
              static_cast<RunPersistenceFallbackMode>(99U), std::nullopt}}) {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
            static_cast<int>(reject(directive).status));
    }
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(coordinator.state()));
}

// The head-vs-slot reference binding (slot, revision, length, CRC, variant)
// is only checked at load time (runCheckpointReferenceMatches). A
// structurally valid but mis-bound reference -- one that passes
// encodeRunPersistenceHead()'s own invariants yet no longer describes the
// physically stored record -- must be rejected as both Current and
// Fallback, not silently accepted. The codec-level encode-rejection tests
// only prove the encoder refuses inconsistent inputs; they never exercise
// this load-time binding check against a real store.
void test_load_rejects_a_structurally_valid_but_mismatched_current_reference() {
    // Case 1: `current` and `fallback` have their slot fields swapped. Both
    // physical slots hold real, valid, distinct checkpoints, and the
    // structural head contract (two distinct slots) still holds -- but each
    // reference's revision/length/CRC now describes the slot it no longer
    // points at. Neither the corrupted current nor the corrupted fallback
    // reference may be accepted.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(seed.persistCommand(state,
                                                 startDecision(state, 950U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        const auto tracking = decideProcessTransition(
            state.processState, &*state.processRunSnapshot,
            ProcessSignals{QualificationProgress::InBand, false, false},
            TransitionRequest{}, 100U);
        TEST_ASSERT_TRUE(tracking.proposed());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(seed.persistTransition(state, tracking,
                                                    trustedCheckpointTime(100U))
                                 .status));

        const auto headBytes = store.read(slotKey("rh0"), 256U);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(device_platform::StateStoreReadStatus::Success),
            static_cast<int>(headBytes.status));
        auto head = decodeRunPersistenceHead(headBytes.value,
                                             device_platform::StorageEpoch(1U));
        TEST_ASSERT_TRUE(head.has_value());
        TEST_ASSERT_TRUE(head->fallback.has_value());
        // Swap only the slot fields: `current` and `fallback` remain
        // structurally distinct (required by validCommittedHead), but each
        // now names the physical slot holding the OTHER reference's
        // content -- both revision/length/CRC pairs go stale at once.
        std::swap(head->current.slot, head->fallback->slot);
        const auto corruptedHead =
            encodeRunPersistenceHead(*head, device_platform::StorageEpoch(1U));
        TEST_ASSERT_TRUE(corruptedHead.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(device_platform::StateStoreWriteStatus::Success),
            static_cast<int>(
                store.backing().write(slotKey("rh0"), *corruptedHead)));

        store.restart();
        RunPersistenceCoordinator afterBoot(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = afterBoot.loadAndInitialize();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::NotReconstructible),
            static_cast<int>(loaded.status));
        TEST_ASSERT_FALSE(loaded.snapshot.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(afterBoot.state()));
    }

    // Case 2: the reference's variant lies about the physically stored
    // record's variant (slot/revision/length/CRC otherwise correct).
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(
                seed.persistCommand(state, manualStartDecision(state, 951U),
                                    trustedCheckpointTime(100U))
                    .status));

        const auto headBytes = store.read(slotKey("rh0"), 256U);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(device_platform::StateStoreReadStatus::Success),
            static_cast<int>(headBytes.status));
        auto head = decodeRunPersistenceHead(headBytes.value,
                                             device_platform::StorageEpoch(1U));
        TEST_ASSERT_TRUE(head.has_value());
        TEST_ASSERT_EQUAL_INT(static_cast<int>(RunCheckpointVariant::ManualRun),
                              static_cast<int>(head->current.variant));
        head->current.variant = RunCheckpointVariant::ProgramRun;
        const auto corruptedHead =
            encodeRunPersistenceHead(*head, device_platform::StorageEpoch(1U));
        TEST_ASSERT_TRUE(corruptedHead.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(device_platform::StateStoreWriteStatus::Success),
            static_cast<int>(
                store.backing().write(slotKey("rh0"), *corruptedHead)));

        store.restart();
        RunPersistenceCoordinator afterBoot(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = afterBoot.loadAndInitialize();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::NotReconstructible),
            static_cast<int>(loaded.status));
        TEST_ASSERT_FALSE(loaded.snapshot.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(afterBoot.state()));
    }
}

void test_loaded_active_run_blocks_all_mutations_after_restart() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 780U),
                                             trustedCheckpointTime(100U))
                             .status));
    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    const auto writes = store.writeCount();
    const auto commandResult = afterBoot.persistCommand(
        state, startDecision(state, 780U), trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(commandResult.status));
    TEST_ASSERT_EQUAL_UINT32(0U, commandResult.effectCount);
    TEST_ASSERT_EQUAL_UINT32(0U, commandResult.messageCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(commandResult.coordinatorState));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(afterBoot.state()));

    TransitionDecision transition;
    const auto transitionResult = afterBoot.persistTransition(
        state, transition, trustedCheckpointTime(101U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(transitionResult.status));
    TEST_ASSERT_EQUAL_UINT32(0U, transitionResult.effectCount);
    TEST_ASSERT_EQUAL_UINT32(0U, transitionResult.messageCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(transitionResult.coordinatorState));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(afterBoot.state()));

    const auto periodicResult =
        afterBoot.checkpointPeriodic(state, trustedCheckpointTime(400000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(periodicResult.status));
    TEST_ASSERT_EQUAL_UINT32(0U, periodicResult.effectCount);
    TEST_ASSERT_EQUAL_UINT32(0U, periodicResult.messageCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(periodicResult.coordinatorState));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(afterBoot.state()));

    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writes),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    TEST_ASSERT_EQUAL_UINT32(1U, loaded.snapshot->persistedRunCommandCount);
    TEST_ASSERT_EQUAL_UINT64(780U, loaded.snapshot->persistedRunCommandIds[0]);
}

// Shared prefix for both product-path scenarios below: a preheat-qualified
// program run driven by real decisions to a durably confirmed
// WaitingForProduct. Each scenario starts its own store/coordinator and
// calls this once; neither scenario resets the other's already-advanced RAM
// state.
RunCommandState reachDurablyWaitingForProduct(
    RunPersistenceCoordinator& coordinator, CommandId startId,
    RunSensorMode sensorMode = RunSensorMode::Product) {
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state,
                                startDecision(state, startId, 100U,
                                              preheatProgram(), sensorMode),
                                trustedCheckpointTime(100U))
                .status));
    const auto tracking = decideProcessTransition(
        state.processState, &*state.processRunSnapshot,
        ProcessSignals{QualificationProgress::InBand, false, false},
        TransitionRequest{}, 100U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(TransitionReason::QualificationTrackingStarted),
        static_cast<int>(tracking.reason));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, tracking, trustedCheckpointTime(100U))
                .status));
    const auto waiting = decideProcessTransition(
        state.processState, &*state.processRunSnapshot,
        ProcessSignals{QualificationProgress::Complete, false, false},
        TransitionRequest{}, 600100U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(TransitionReason::PreheatQualified),
                          static_cast<int>(waiting.reason));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, waiting,
                                                trustedCheckpointTime(600100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(state.processState.state));
    return state;
}

TargetQualificationInput preheatQualificationInput(const RunCommandState& state,
                                                   std::uint64_t timestamp) {
    TargetQualificationInput input;
    input.phase = QualificationPhase::Preheating;
    input.sampleTimestampMonotonicMillis = timestamp;
    input.runRevision = state.runRevision;
    input.processTransitionSequence = state.processState.transitionSequence;
    input.targetCelsius = 38.0;
    // Must match the canonical run contract (preheatProgram():
    // targetQualification.bandCelsius/durationMinutes) so
    // evaluateAndApplyTargetQualification()'s canonical-context check
    // (FR4) accepts it; effectiveGraceMillis/maximumAcceptedSampleGapMillis
    // stay free Commissioning-style test values (not canonically bound).
    input.bandCelsius = 0.5;
    input.qualificationDurationMillis = 600'000U;
    input.effectiveGraceMillis = 500U;
    input.maximumAcceptedSampleGapMillis = 700'000U;
    input.controlSensorRole = ControlSensorRole::Air;
    input.air.quality = device_platform::SensorQuality::Valid;
    // Per #20/FR2, only filteredCelsius is a normal control value.
    input.air.filteredCelsius = 38.0;
    input.air.rawCelsius = 38.0;
    input.product = input.air;
    return input;
}

RunAdjustmentCommandRequest targetAdjustmentRequest(
    const RunCommandState& state, CommandId id, std::uint64_t timestamp,
    double target) {
    RunAdjustmentCommandRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        timestamp,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.targetTemperatureCelsius = target;
    return request;
}

void test_persist_command_hands_off_target_context_only_after_apply() {
    for (const auto phase :
         {ProcessState::ReachingTarget, ProcessState::Fermenting}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        TargetQualificationEvaluator evaluator;
        TemperatureController controller(
            {}, {IntegratorTransitionAction::Reset,
                 IntegratorTransitionAction::Reset,
                 IntegratorTransitionAction::Reset, 0.2});
        TemperatureControlApplicationOrchestrator application(
            coordinator, controller, evaluator);
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(application
                                 .persistCommand(state,
                                                 startDecision(state, 1210U),
                                                 trustedCheckpointTime(100U))
                                 .status));
        state.processState.state = phase;
        state.processState.stateEnteredAtMillis = 100U;
        if (phase == ProcessState::Fermenting) {
            state.processState.targetReachStartedAtMillis = 0U;
            state.processState.targetReachWarningIssued = false;
        }
        const auto decision = decideRunAdjustment(
            state, targetAdjustmentRequest(state, 1211U, 200U, 37.5));
        TEST_ASSERT_TRUE(decision.proposed());

        const auto oldTarget =
            state.activeProgramRun->effectiveValues().targetTemperatureCelsius;
        store.faultAt(store.writeCount() + 1U,
                      SequencedWriteStore::WriteFault::FailBeforeBegin);
        const auto failed = application.persistCommand(
            state, decision, trustedCheckpointTime(200U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(failed.status));
        TEST_ASSERT_FALSE(failed.committedControlContextTransition.has_value());
        TEST_ASSERT_DOUBLE_WITHIN(
            0.0001, oldTarget,
            state.activeProgramRun->effectiveValues().targetTemperatureCelsius);
        TEST_ASSERT_FALSE(
            controller.state().pendingContextTransition.has_value());

        store.clearFaults();
        auto committed = application.persistCommand(
            state, decision, trustedCheckpointTime(200U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(committed.status));
        TEST_ASSERT_FALSE(
            committed.committedControlContextTransition.has_value());
        TEST_ASSERT_TRUE(
            controller.state().pendingContextTransition.has_value());
        TEST_ASSERT_TRUE(
            *controller.state().pendingContextTransition ==
            CommittedControlContextTransition::TargetContextChange);
    }
}

void test_qualification_orchestrator_discards_failed_candidate_and_retries() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(
                    state, startDecision(state, 1200U, 100U, preheatProgram()),
                    trustedCheckpointTime(100U))
                .status));
    TargetQualificationEvaluator evaluator;
    TemperatureController temperatureController({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, temperatureController, evaluator);

    const auto writesBeforeMismatchedInput = store.writeCount();
    auto mismatchedInput = preheatQualificationInput(state, 100U);
    mismatchedInput.targetCelsius = 37.0;
    const auto mismatched = evaluateAndApplyTargetQualification(
        application, state, mismatchedInput, trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(mismatched.status ==
                     TargetQualificationOrchestrationStatus::InvalidDecision);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeMismatchedInput),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));

    auto mismatchedRole = preheatQualificationInput(state, 100U);
    mismatchedRole.controlSensorRole = ControlSensorRole::Product;
    const auto roleMismatch = evaluateAndApplyTargetQualification(
        application, state, mismatchedRole, trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(roleMismatch.status ==
                     TargetQualificationOrchestrationStatus::InvalidDecision);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeMismatchedInput),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));

    const auto tracking = evaluateAndApplyTargetQualification(
        application, state, preheatQualificationInput(state, 100U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(tracking.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_TRUE(tracking.qualification.lifecycle ==
                     TargetQualificationDecisionLifecycle::Applied);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));
    const auto beforeFailure = evaluator.state();

    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    // FR4: the canonical duration is the real 10-minute program contract
    // (600'000ms), so completion needs a matching elapsed gap, not the
    // previous arbitrary short one.
    const auto failed = evaluateAndApplyTargetQualification(
        application, state, preheatQualificationInput(state, 600'100U),
        trustedCheckpointTime(600'100U));
    TEST_ASSERT_TRUE(failed.status ==
                     TargetQualificationOrchestrationStatus::PersistenceFailed);
    TEST_ASSERT_TRUE(failed.qualification.lifecycle ==
                     TargetQualificationDecisionLifecycle::Discarded);
    TEST_ASSERT_TRUE(evaluator.state().lastUsableTimestampMillis ==
                     beforeFailure.lastUsableTimestampMillis);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));

    store.clearFaults();
    const auto retry = evaluateAndApplyTargetQualification(
        application, state, preheatQualificationInput(state, 600'100U),
        trustedCheckpointTime(600'100U));
    TEST_ASSERT_TRUE(retry.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_TRUE(retry.qualification.progress ==
                     QualificationProgress::Complete);
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(state.processState.state));

    const auto inserted = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{ProcessEvent::ProductInsertedConfirmed, std::nullopt},
        600'200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, inserted,
                                                trustedCheckpointTime(600'200U))
                             .status));
    auto targetInput = preheatQualificationInput(state, 600'300U);
    targetInput.phase = QualificationPhase::Target;
    targetInput.controlSensorRole = ControlSensorRole::Product;
    targetInput.product.filteredCelsius = 38.0;
    targetInput.product.rawCelsius = 38.0;
    const auto targetTracking = evaluateAndApplyTargetQualification(
        application, state, targetInput, trustedCheckpointTime(600'300U));
    TEST_ASSERT_TRUE(targetTracking.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);

    targetInput.processTransitionSequence =
        state.processState.transitionSequence;
    targetInput.sampleTimestampMonotonicMillis = 1'200'300U;
    const auto targetComplete = evaluateAndApplyTargetQualification(
        application, state, targetInput, trustedCheckpointTime(1'200'300U));
    TEST_ASSERT_TRUE(targetComplete.qualification.progress ==
                     QualificationProgress::Complete);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);
}

device_platform::SensorQualitySnapshot bridgeSensorSample(double celsius) {
    device_platform::SensorQualitySnapshot snapshot;
    snapshot.quality = device_platform::SensorQuality::Valid;
    snapshot.filteredCelsius = celsius;
    return snapshot;
}

TargetQualificationInput manualQualificationInput(const RunCommandState& state,
                                                  std::uint64_t timestamp) {
    const auto& values = state.activeManualRun->values;
    TargetQualificationInput input;
    input.phase = QualificationPhase::Target;
    input.sampleTimestampMonotonicMillis = timestamp;
    input.runRevision = state.runRevision;
    input.processTransitionSequence = state.processState.transitionSequence;
    input.targetCelsius = values.targetTemperatureCelsius;
    input.bandCelsius = values.qualificationBandCelsius;
    input.qualificationDurationMillis =
        static_cast<std::uint64_t>(values.qualificationDurationMinutes) *
        60'000U;
    input.effectiveGraceMillis = 500U;
    input.maximumAcceptedSampleGapMillis = 700'000U;
    input.controlSensorRole = values.sensorMode == RunSensorMode::Product
                                  ? ControlSensorRole::Product
                                  : ControlSensorRole::Air;
    input.air = bridgeSensorSample(values.targetTemperatureCelsius);
    input.product = input.air;
    return input;
}

TargetQualificationInput programTargetQualificationInput(
    const RunCommandState& state, std::uint64_t timestamp) {
    const auto values = state.activeProgramRun->effectiveValues();
    const auto& program =
        storedProgram(state.activeProgramRun->snapshot().source)->program;
    TargetQualificationInput input;
    input.phase = QualificationPhase::Target;
    input.sampleTimestampMonotonicMillis = timestamp;
    input.runRevision = state.runRevision;
    input.processTransitionSequence = state.processState.transitionSequence;
    input.targetCelsius = values.targetTemperatureCelsius;
    input.bandCelsius = *program.targetQualification.bandCelsius;
    input.qualificationDurationMillis =
        static_cast<std::uint64_t>(
            *program.targetQualification.durationMinutes) *
        60'000U;
    input.effectiveGraceMillis = 500U;
    input.maximumAcceptedSampleGapMillis = 700'000U;
    input.controlSensorRole =
        *state.activeRunSensorMode == RunSensorMode::Product
            ? ControlSensorRole::Product
            : ControlSensorRole::Air;
    input.air = bridgeSensorSample(20.0);
    input.product = bridgeSensorSample(input.targetCelsius);
    return input;
}

// FR1: the only canonical PI-evaluation boundary. It resolves target/role
// from the live RunCommandState via resolveEffectiveControlContext() - a
// caller cannot supply a freely-chosen target/role/context, closing the gap
// where TemperatureController::evaluate() alone could still be fed a stale
// or fabricated source-program target.
void test_evaluate_temperature_control_uses_canonical_context_per_phase() {
    ActuatorHandoffFixture fixture;
    auto& application = fixture.application;

    // Programme run, ReachingTarget: canonical target 38.0, role Product.
    auto state = readyActiveRunWithSensorSelection(fixture.coordinator, 900U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));
    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    evidence.air = bridgeSensorSample(20.0);
    evidence.product = bridgeSensorSample(20.0);
    const auto reaching =
        application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(reaching.status == TemperatureControlStatus::Demand);
    TEST_ASSERT_TRUE(reaching.direction == AbstractControlDirection::Heating);
    TEST_ASSERT_TRUE(reaching.controlRequest.has_value());
    TEST_ASSERT_TRUE(reaching.controlRequest->context.controlSensorRole ==
                     ControlSensorRole::Product);
    TEST_ASSERT_EQUAL_UINT32(state.runRevision,
                             reaching.controlRequest->context.runRevision);
    TEST_ASSERT_EQUAL_UINT32(
        state.processState.transitionSequence,
        reaching.controlRequest->context.processTransitionSequence);
}

void test_evaluate_temperature_control_target_changed_uses_new_value_only() {
    // FR1/#20-consistent: after a live TargetChanged commit, only the new
    // effective target may drive the PI evaluation - no leftover old
    // source-program target.
    ActuatorHandoffFixture fixture;
    auto& application = fixture.application;
    auto state = readyActiveRunWithSensorSelection(fixture.coordinator, 901U);

    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    evidence.air = bridgeSensorSample(37.9);
    evidence.product = bridgeSensorSample(37.9);
    const auto beforeChange =
        application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(beforeChange.status == TemperatureControlStatus::Off);
    // Consume the outstanding evaluation so the second public
    // evaluateTemperatureControl() call below is not fail-closed by the
    // single-outstanding-evaluation guard (Abschnitt 6.1).
    static_cast<void>(application.tickActuatorPlan(
        state, 100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed}));

    const auto decision = decideRunAdjustment(
        state, targetAdjustmentRequest(state, 902U, 200U, 20.0));
    TEST_ASSERT_TRUE(decision.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            application
                .persistCommand(state, decision, trustedCheckpointTime(200U))
                .status));

    evidence.sampleTimestampMonotonicMillis = 300U;
    const auto afterChange =
        application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(afterChange.status == TemperatureControlStatus::Demand);
    TEST_ASSERT_TRUE(afterChange.direction ==
                     AbstractControlDirection::Cooling);
}

void test_evaluate_temperature_control_cooling_uses_completion_target_only() {
    ActuatorHandoffFixture fixture;
    auto& application = fixture.application;
    auto state = persistedCoolHoldingRun(fixture.coordinator, 903U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::CoolHolding),
                          static_cast<int>(state.processState.state));

    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 700'000U;
    // Would be Heating against the 38.0 fermentation target, but Cooling
    // must exclusively use the completion target (20.0) - Idle at 25.0.
    evidence.air = bridgeSensorSample(25.0);
    evidence.product = bridgeSensorSample(25.0);
    const auto result = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(result.direction == AbstractControlDirection::Cooling ||
                     result.status == TemperatureControlStatus::Off);
    TEST_ASSERT_TRUE(result.direction != AbstractControlDirection::Heating);
}

void test_evaluate_temperature_control_manual_run_uses_manual_target() {
    ActuatorHandoffFixture fixture;
    auto& application = fixture.application;
    auto state =
        readyActiveManualRunWithSensorSelection(fixture.coordinator, 904U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));

    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    // ManualRun target is 12.0 (manualStartDecision()); 20.0 must read as
    // Cooling against it, not as Heating against a nonexistent fermentation
    // source.
    evidence.air = bridgeSensorSample(20.0);
    const auto result = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(result.status == TemperatureControlStatus::Demand);
    TEST_ASSERT_TRUE(result.direction == AbstractControlDirection::Cooling);
}

void test_evaluate_temperature_control_fails_closed_outside_temperature_control() {
    ActuatorHandoffFixture fixture;
    auto& application = fixture.application;
    RunCommandState standby;
    standby.processState.state = ProcessState::Standby;

    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    evidence.air = bridgeSensorSample(20.0);
    const auto notControlled =
        application.evaluateTemperatureControl(standby, evidence);
    TEST_ASSERT_TRUE(notControlled.status ==
                     TemperatureControlStatus::InvalidInput);
    TEST_ASSERT_FALSE(notControlled.controlRequest.has_value());

    // Run-/Snapshot-Widerspruch: a temperature-controlled phase without a
    // matching run/snapshot is structurally inconsistent, not merely
    // "not yet configured".
    RunCommandState contradictory;
    contradictory.processState.state = ProcessState::ReachingTarget;
    const auto contradictoryResult =
        application.evaluateTemperatureControl(contradictory, evidence);
    TEST_ASSERT_TRUE(contradictoryResult.status ==
                     TemperatureControlStatus::InvalidInput);
    TEST_ASSERT_FALSE(contradictoryResult.controlRequest.has_value());
}

void test_evaluate_temperature_control_invalid_context_resets_runtime() {
    ActuatorHandoffFixture fixture;
    auto& application = fixture.application;
    auto& controller = fixture.controller;
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            application
                .persistCommand(state,
                                startDecision(state, 905U, 100U, std::nullopt,
                                              RunSensorMode::Air),
                                trustedCheckpointTime(100U))
                .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));

    TemperatureControlEvaluationEvidence firstEvidence;
    firstEvidence.sampleTimestampMonotonicMillis = 100U;
    firstEvidence.air = bridgeSensorSample(35.0);
    firstEvidence.product = bridgeSensorSample(35.0);
    const auto first =
        application.evaluateTemperatureControl(state, firstEvidence);
    TEST_ASSERT_TRUE(first.controlRequest.has_value());
    // Consume the outstanding evaluation so the next public
    // evaluateTemperatureControl() call below is not fail-closed by the
    // single-outstanding-evaluation guard (Abschnitt 6.1); this test targets
    // context-validity resets, not the planner's own physical output.
    static_cast<void>(application.tickActuatorPlan(
        state, 100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed}));

    TemperatureControlEvaluationEvidence secondEvidence = firstEvidence;
    secondEvidence.sampleTimestampMonotonicMillis = 1'100U;
    const auto context = resolveEffectiveControlContext(state);
    TemperatureControlInput secondInput;
    secondInput.sampleTimestampMonotonicMillis =
        secondEvidence.sampleTimestampMonotonicMillis;
    secondInput.targetCelsius = context.target.targetCelsius;
    secondInput.controlSensorRole = context.controlSensorRole;
    secondInput.air = secondEvidence.air;
    secondInput.product = secondEvidence.product;
    secondInput.previousControlRequestFeedback = PreviousControlRequestFeedback{
        first.controlRequest->identity.sequence,
        PreviousControlRequestFeedback::Disposition::NoIntegratorConstraint};
    secondInput.processTransitionSequence =
        context.requestContext.processTransitionSequence;
    secondInput.runRevision = context.requestContext.runRevision;
    const auto second = controller.evaluate(secondInput);
    TEST_ASSERT_TRUE(second.integralContributionQuote > 0.0);
    TEST_ASSERT_TRUE(controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_TRUE(controller.state().feedbackWindow.has_value());
    TEST_ASSERT_TRUE(controller.markCommittedControlContextTransitionPending(
        CommittedControlContextTransition::TargetContextChange));

    // Keep the phase temperature-controlled while making the otherwise
    // valid snapshot stale relative to the active program run.
    state.processRunSnapshot->qualificationDurationMinutes = 5U;
    TemperatureControlEvaluationEvidence invalidEvidence = firstEvidence;
    invalidEvidence.sampleTimestampMonotonicMillis = 2'100U;
    const auto invalid =
        application.evaluateTemperatureControl(state, invalidEvidence);
    TEST_ASSERT_TRUE(invalid.status == TemperatureControlStatus::InvalidInput);
    TEST_ASSERT_FALSE(invalid.controlRequest.has_value());
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_FALSE(controller.state().feedbackWindow.has_value());
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_FALSE(
        controller.state().lastSampleTimestampMonotonicMillis.has_value());
    // Consume this outstanding (fail-closed) evaluation too, for the same
    // reason as above.
    static_cast<void>(application.tickActuatorPlan(
        state, 2'100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed}));

    state.processRunSnapshot = makeProcessRunSnapshot(*state.activeProgramRun);
    TEST_ASSERT_TRUE(state.processRunSnapshot.has_value());
    TemperatureControlEvaluationEvidence restoredEvidence = firstEvidence;
    restoredEvidence.sampleTimestampMonotonicMillis = 3'100U;
    const auto restored =
        application.evaluateTemperatureControl(state, restoredEvidence);
    TEST_ASSERT_TRUE(restored.controlRequest.has_value());
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0, restored.integralContributionQuote);
    TEST_ASSERT_EQUAL_UINT64(first.controlRequest->identity.sequence + 2U,
                             restored.controlRequest->identity.sequence);
}

// Owner-Review R6: a direct, dedicated proof that the 3-argument
// (plannerless) orchestrator never runs #22's PI core for an active
// evaluation - not just on the first call, but repeatedly, so a caller can
// never observe a silent "PI running without feedback" mode.
void test_evaluate_temperature_control_without_planner_fails_closed_unconditionally() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveRunWithSensorSelection(coordinator, 951U);

    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    evidence.air = bridgeSensorSample(20.0);
    evidence.product = bridgeSensorSample(20.0);
    const auto first = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(first.status == TemperatureControlStatus::Unavailable);
    TEST_ASSERT_TRUE(first.reason == TemperatureControlReason::NoCommissioning);
    TEST_ASSERT_FALSE(first.controlRequest.has_value());
    TEST_ASSERT_TRUE(first.direction == AbstractControlDirection::Idle);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0, first.integralContributionQuote);
    // The #22 core itself must never have been invoked: its own runtime
    // state stays completely untouched.
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_FALSE(controller.state().feedbackWindow.has_value());
    TEST_ASSERT_FALSE(
        controller.state().lastSampleTimestampMonotonicMillis.has_value());

    // A second call repeats the exact scenario that would otherwise freeze
    // #22's integrator silently after only the first call; it must fail
    // closed identically, not run the PI core "just this once more".
    evidence.sampleTimestampMonotonicMillis = 2'100U;
    const auto second = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(second.status == TemperatureControlStatus::Unavailable);
    TEST_ASSERT_TRUE(second.reason ==
                     TemperatureControlReason::NoCommissioning);
    TEST_ASSERT_FALSE(second.controlRequest.has_value());
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(controller.state().lastActiveDirection.has_value());
}

void test_qualification_orchestrator_rejects_band_and_duration_mismatch() {
    SequencedWriteStore programStore;
    RunPersistenceCoordinator programCoordinator(
        programStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    static_cast<void>(programCoordinator.loadAndInitialize());
    TargetQualificationEvaluator programEvaluator;
    TemperatureController programController({}, {});
    TemperatureControlApplicationOrchestrator programApplication(
        programCoordinator, programController, programEvaluator);
    RunCommandState programState;
    programState.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            programApplication
                .persistCommand(
                    programState,
                    startDecision(programState, 906U, 100U, preheatProgram()),
                    trustedCheckpointTime(100U))
                .status));

    const auto writesBeforeProgram = programStore.writeCount();
    auto wrongBand = preheatQualificationInput(programState, 100U);
    wrongBand.bandCelsius = 0.6;
    const auto rejectedBand = evaluateAndApplyTargetQualification(
        programApplication, programState, wrongBand,
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(rejectedBand.status ==
                     TargetQualificationOrchestrationStatus::InvalidDecision);
    TEST_ASSERT_TRUE(rejectedBand.qualification.lifecycle ==
                     TargetQualificationDecisionLifecycle::Discarded);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeProgram),
                           static_cast<unsigned>(programStore.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(programState.processState.state));
    TEST_ASSERT_FALSE(programEvaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, programEvaluator.state().creditedInBandMillis);

    auto wrongDuration = preheatQualificationInput(programState, 100U);
    wrongDuration.qualificationDurationMillis = 300'000U;
    const auto rejectedDuration = evaluateAndApplyTargetQualification(
        programApplication, programState, wrongDuration,
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(rejectedDuration.status ==
                     TargetQualificationOrchestrationStatus::InvalidDecision);
    TEST_ASSERT_TRUE(rejectedDuration.qualification.lifecycle ==
                     TargetQualificationDecisionLifecycle::Discarded);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeProgram),
                           static_cast<unsigned>(programStore.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(programState.processState.state));
    TEST_ASSERT_FALSE(programEvaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, programEvaluator.state().creditedInBandMillis);

    SequencedWriteStore manualStore;
    RunPersistenceCoordinator manualCoordinator(
        manualStore, device_platform::StorageEpoch(2U),
        RunCheckpointSchedule{});
    static_cast<void>(manualCoordinator.loadAndInitialize());
    TargetQualificationEvaluator manualEvaluator;
    TemperatureController manualController({}, {});
    TemperatureControlApplicationOrchestrator manualApplication(
        manualCoordinator, manualController, manualEvaluator);
    auto manualState =
        readyActiveManualRunWithSensorSelection(manualCoordinator, 907U);
    const auto writesBeforeManual = manualStore.writeCount();

    auto manualWrongBand = manualQualificationInput(manualState, 100U);
    manualWrongBand.bandCelsius = 0.6;
    const auto manualRejectedBand = evaluateAndApplyTargetQualification(
        manualApplication, manualState, manualWrongBand,
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(manualRejectedBand.status ==
                     TargetQualificationOrchestrationStatus::InvalidDecision);
    TEST_ASSERT_TRUE(manualRejectedBand.qualification.lifecycle ==
                     TargetQualificationDecisionLifecycle::Discarded);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeManual),
                           static_cast<unsigned>(manualStore.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(manualState.processState.state));
    TEST_ASSERT_FALSE(manualEvaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, manualEvaluator.state().creditedInBandMillis);

    auto manualWrongDuration = manualQualificationInput(manualState, 100U);
    manualWrongDuration.qualificationDurationMillis = 300'000U;
    const auto manualRejectedDuration = evaluateAndApplyTargetQualification(
        manualApplication, manualState, manualWrongDuration,
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(manualRejectedDuration.status ==
                     TargetQualificationOrchestrationStatus::InvalidDecision);
    TEST_ASSERT_TRUE(manualRejectedDuration.qualification.lifecycle ==
                     TargetQualificationDecisionLifecycle::Discarded);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeManual),
                           static_cast<unsigned>(manualStore.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(manualState.processState.state));
    TEST_ASSERT_FALSE(manualEvaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, manualEvaluator.state().creditedInBandMillis);
}

void test_manual_run_qualification_reaches_holding_via_application_path() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(3U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveManualRunWithSensorSelection(coordinator, 908U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));

    const auto tracking = evaluateAndApplyTargetQualification(
        application, state, manualQualificationInput(state, 100U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(tracking.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_TRUE(tracking.processDecision.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::QualifyingTarget),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_TRUE(state.activeManualRun.has_value());
    TEST_ASSERT_DOUBLE_WITHIN(
        0.0001, state.activeManualRun->values.targetTemperatureCelsius,
        tracking.qualification.candidateEvaluatorState.context->targetCelsius);

    const auto complete = evaluateAndApplyTargetQualification(
        application, state, manualQualificationInput(state, 600'100U),
        trustedCheckpointTime(600'100U));
    TEST_ASSERT_TRUE(complete.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_TRUE(complete.processDecision.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ManualHolding),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_TRUE(state.activeManualRun.has_value());
    TEST_ASSERT_TRUE(state.processRunSnapshot.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        state.activeManualRun->values.qualificationDurationMinutes,
        state.processRunSnapshot->qualificationDurationMinutes);
}

void test_product_inserted_commits_before_advancing_and_restores() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = reachDurablyWaitingForProduct(coordinator, 790U);

    auto inserted = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{ProcessEvent::ProductInsertedConfirmed, std::nullopt},
        600200U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(TransitionReason::ProductInserted),
                          static_cast<int>(inserted.reason));
    TargetQualificationEvaluator evaluator;
    TemperatureController controller(
        {},
        {IntegratorTransitionAction::Reset, IntegratorTransitionAction::Reset,
         IntegratorTransitionAction::Reset, 0.2});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = application.persistTransition(
        state, inserted, trustedCheckpointTime(600200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_EQUAL_UINT32(0U, failed.messageCount);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());

    auto committed = application.persistTransition(
        state, inserted, trustedCheckpointTime(600200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_FALSE(committed.committedControlContextTransition.has_value());
    TEST_ASSERT_TRUE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_TRUE(*controller.state().pendingContextTransition ==
                     CommittedControlContextTransition::ProductInserted);

    const auto insertedRecord = store.read(slotKey("rc1"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(insertedRecord.status));
    const auto insertedEnvelope =
        device_platform::decodeEnvelope(insertedRecord.value);
    TEST_ASSERT_TRUE(insertedEnvelope.envelope.has_value());
    const auto insertedSnapshot =
        decodeRunPersistenceSnapshot(insertedEnvelope.envelope->payload,
                                     insertedEnvelope.envelope->schemaVersion);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceCodecStatus::Success),
                          static_cast<int>(insertedSnapshot.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(insertedSnapshot.snapshot->processState.state));

    const auto restored =
        restoreRunPersistenceSnapshot(*insertedSnapshot.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(restored->processState.state));
}

void test_air_run_product_inserted_is_air_to_air_without_pi_transition() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state =
        reachDurablyWaitingForProduct(coordinator, 792U, RunSensorMode::Air);
    const auto inserted = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{ProcessEvent::ProductInsertedConfirmed, std::nullopt},
        600200U);
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    const auto committed = application.persistTransition(
        state, inserted, trustedCheckpointTime(600200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_FALSE(committed.committedControlContextTransition.has_value());
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
}

void test_application_bridge_hands_off_cooling_context_once() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto program = runnableProgram();
    program.program.completion.mode = CompletionMode::CoolThenFinish;
    program.program.completion.coolingTargetCelsius = 20.0;
    TEST_ASSERT_TRUE(validateProgram(program).valid());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state,
                                startDecision(state, 793U, 100U, program),
                                trustedCheckpointTime(100U))
                .status));
    state.processState.state = ProcessState::Fermenting;
    state.processState.stateEnteredAtMillis = 100U;

    const auto transition = completeTimedRun(
        state.processState, *state.processRunSnapshot, 600'000U);
    TEST_ASSERT_TRUE(transition.proposed());
    TEST_ASSERT_TRUE(transition.committedControlContextTransition.has_value());

    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = application.persistTransition(
        state, transition, trustedCheckpointTime(600'000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(state.processState.state));

    store.clearFaults();
    const auto committed = application.persistTransition(
        state, transition, trustedCheckpointTime(600'000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Cooling),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_FALSE(committed.committedControlContextTransition.has_value());
    TEST_ASSERT_TRUE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_TRUE(
        *controller.state().pendingContextTransition ==
        CommittedControlContextTransition::CoolingTargetContextChange);
}

void test_application_actuator_handoff_and_lifecycle_boundary() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    ActuatorPlanner planner(bridgeActuatorPlannerParameters());
    device_platform_test_support::MockBidirectionalActuatorSink peltier;
    device_platform_test_support::MockBinaryOutputSink outerFan;
    device_platform_test_support::MockBinaryOutputSink innerFan;
    ActuatorPlanSinkDriver driver(peltier, outerFan, innerFan);
    device_platform::SensorQualitySnapshot safetySensor;
    SensorSelectionRuntimeState safetySelection;
    allowActuatorSafetyForTest(planner, safetySensor, safetySelection);
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator, planner, driver);

    auto state = readyActiveRunWithSensorSelection(coordinator, 797U);
    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    evidence.air = bridgeSensorSample(20.0);
    evidence.product = bridgeSensorSample(36.0);

    const auto first = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(first.controlRequest.has_value());
    const auto repeatedBeforeTick =
        application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(repeatedBeforeTick.status ==
                     TemperatureControlStatus::InvalidInput);
    TEST_ASSERT_FALSE(repeatedBeforeTick.controlRequest.has_value());

    const auto firstPlan = application.tickActuatorPlan(
        state, 100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(firstPlan.acceptedCommandSequence.has_value());
    TEST_ASSERT_EQUAL_UINT64(first.controlRequest->identity.sequence,
                             *firstPlan.acceptedCommandSequence);
    TEST_ASSERT_TRUE(firstPlan.appliedDirection ==
                     AbstractControlDirection::Heating);
    TEST_ASSERT_TRUE(peltier.forward());
    TEST_ASSERT_FALSE(peltier.reverse());
    TEST_ASSERT_TRUE(outerFan.enabled());
    TEST_ASSERT_TRUE(innerFan.enabled());

    evidence.sampleTimestampMonotonicMillis = 2'100U;
    const auto second = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(second.controlRequest.has_value());
    TEST_ASSERT_EQUAL_UINT64(first.controlRequest->identity.sequence + 1U,
                             second.controlRequest->identity.sequence);
    TEST_ASSERT_TRUE(second.integralContributionQuote > 0.0);
    const auto secondPlan = application.tickActuatorPlan(
        state, 2'100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_EQUAL_UINT64(second.controlRequest->identity.sequence,
                             *secondPlan.acceptedCommandSequence);

    const auto stop = stopDecision(state, 798U, 2'200U);
    TEST_ASSERT_TRUE(stop.proposed());
    const auto stopped =
        application.persistCommand(state, stop, trustedCheckpointTime(2'200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(stopped.status));
    TEST_ASSERT_FALSE(planner.state().acceptedCommand.has_value());
    TEST_ASSERT_FALSE(peltier.forward());
    TEST_ASSERT_FALSE(peltier.reverse());
    // The lifecycle boundary applies the fail-closed Peltier stop immediately;
    // both fan outputs may remain in their configured post-run windows.
    TEST_ASSERT_TRUE(outerFan.enabled());
    TEST_ASSERT_TRUE(innerFan.enabled());
}

void test_actuation_interlock_fault_forces_idle_after_allowed_output() {
    ActuatorHandoffFixture fixture;
    auto state = readyActiveRunWithSensorSelection(fixture.coordinator, 798U);
    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 100U;
    evidence.air = bridgeSensorSample(20.0);
    evidence.product = bridgeSensorSample(36.0);

    const auto evaluation =
        fixture.application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(evaluation.controlRequest.has_value());
    const auto allowedPlan = fixture.application.tickActuatorPlan(
        state, 100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(allowedPlan.appliedDirection ==
                     AbstractControlDirection::Heating);

    const auto watchdogPlan = fixture.application.tickActuatorPlan(
        state, 60'101U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(watchdogPlan.reason ==
                     ActuatorPlanReason::StaleRequestWatchdog);
    TEST_ASSERT_TRUE(fixture.planner.state().latchedWatchdogFault.has_value());

    ActuationEvidence faultInput;
    faultInput.bootValidationComplete = true;
    faultInput.configurationValidated = true;
    faultInput.configurationRecoveryStatus =
        ConfigurationRecoveryStatus::RuntimeReady;
    faultInput.persistenceValidated = true;
    faultInput.persistenceLoadStatus = RunPersistenceLoadStatus::Current;
    faultInput.loadDisposition = RunLoadDisposition::ResumeOffer;
    faultInput.persistenceCoordinatorState =
        RunPersistenceCoordinatorState::Ready;
    faultInput.activationKind = SafetyActivationKind::Resume;
    faultInput.activationPersistenceResult =
        RunPersistenceResultStatus::Applied;
    faultInput.processActivationApplied = true;
    faultInput.sensorEvidenceValidated = true;
    faultInput.explicitActivationRequested = true;
    faultInput.plannerEvidenceValidated = true;
    faultInput.thermalSafety = ThermalSafetyStatus::Ok;
    faultInput.peltierSensor = &fixture.safetySensor;
    faultInput.sensorSelectionRuntime = &fixture.safetySelection;
    faultInput.actuatorPlanner = &fixture.planner;
    const auto fault = ActuationInterlock::evaluate(faultInput);
    TEST_ASSERT_TRUE(fault.faultCode == FaultCode::ActuatorRequestWatchdog);
    TEST_ASSERT_TRUE(fault.permission == ActuatorSafetyGateStatus::Unresolved);

    const auto stoppedPlan = fixture.application.tickActuatorPlan(
        state, 60'200U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Unresolved});
    TEST_ASSERT_TRUE(stoppedPlan.appliedDirection ==
                     AbstractControlDirection::Idle);
    TEST_ASSERT_FALSE(fixture.peltier.forward());
    TEST_ASSERT_FALSE(fixture.peltier.reverse());
}

// Owner-Review R1 test 6: a stale-on-arrival B closes A's episode and hands
// {B, Rejected} to the Application. A further planner tick driven by an
// unconditional fail-closed safety event, with no new #22 evaluation in
// between, must not resurrect A's sequence into the Application's feedback
// slot - #22 itself hard-fails with InvalidSample on any sequence mismatch
// against its own last-emitted request (temperature_control.cpp), so a
// corrupted slot would not merely be a wrong value but would break the next
// #22 evaluation outright.
//
// Timing is deliberately chosen so B's own admission-staleness
// (now - B.createdAt) and the running H-heartbeat staleness (now - H) are
// two genuinely different gaps, not the same one observed twice: A and B
// share the same #22 evidence timestamp (0; repeated timestamps are valid),
// while A's planner tick - and thus H - lands close to the watchdog
// boundary (999 of 1000ms). This is the only way to trip B's own
// stale-on-arrival admission at t=1000 without the running watchdog (I-5)
// also tripping in the very same tick, which would otherwise call
// rejectToIdle() through its own correct freshTrustedActiveSequence path
// and mask the acceptedCommand-fallback bug this test targets.
void test_application_repeated_i_tick_after_stale_b_does_not_corrupt_next_evaluation() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    auto parameters = bridgeActuatorPlannerParameters();
    parameters.requestWatchdogMillis = 1'000U;
    ActuatorPlanner planner(parameters);
    device_platform_test_support::MockBidirectionalActuatorSink peltier;
    device_platform_test_support::MockBinaryOutputSink outerFan;
    device_platform_test_support::MockBinaryOutputSink innerFan;
    ActuatorPlanSinkDriver driver(peltier, outerFan, innerFan);
    device_platform::SensorQualitySnapshot safetySensor;
    SensorSelectionRuntimeState safetySelection;
    allowActuatorSafetyForTest(planner, safetySensor, safetySelection);
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator, planner, driver);
    auto state = readyActiveRunWithSensorSelection(coordinator, 950U);

    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 0U;
    evidence.air = bridgeSensorSample(20.0);
    evidence.product = bridgeSensorSample(36.0);
    const auto a = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(a.controlRequest.has_value());
    const auto aPlan = application.tickActuatorPlan(
        state, 999U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(aPlan.appliedDirection ==
                     AbstractControlDirection::Heating);

    const auto b = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(b.controlRequest.has_value());
    TEST_ASSERT_EQUAL_UINT64(a.controlRequest->identity.sequence + 1U,
                             b.controlRequest->identity.sequence);

    // B is only observed by the planner exactly at its own watchdog boundary
    // (createdAt 0, now 1000) - stale on arrival - while the running
    // heartbeat (H = 999, from A's own admission tick) is not yet due.
    const auto bPlan = application.tickActuatorPlan(
        state, 1'000U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(bPlan.admissionOutcome ==
                     ActuatorAdmissionOutcome::StaleOnArrivalWatchdog);

    // A second planner tick, still well before H's own boundary (999+1000 =
    // 1999), with no new #22 evaluation in between.
    static_cast<void>(application.tickActuatorPlan(
        state, 1'500U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed}));

    evidence.sampleTimestampMonotonicMillis = 1'500U;
    const auto next = application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_FALSE(next.status == TemperatureControlStatus::InvalidInput);
    TEST_ASSERT_FALSE(next.reason == TemperatureControlReason::InvalidSample);
}

void test_application_multi_rate_windows_and_downstream_minimum_off_probe() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    // Owner-Review F6: this fixture keeps a constant, unmoving sensor error
    // for 45 cycles (the test evidence never simulates the temperature
    // actually approaching target); with the shared
    // bridgeTemperatureParameters() gain, that sustained error would clamp
    // the integrator to its headroom within a handful of cycles, well
    // before the required three switching windows have elapsed. Only this
    // fixture's own copy gets a much smaller integral gain so genuine
    // multi-window progression can be observed without a future parameter
    // drift silently making the strict progression assertion vacuous
    // through early saturation; bridgeTemperatureParameters() itself stays
    // untouched for every other fixture.
    auto temperatureParameters = bridgeTemperatureParameters();
    temperatureParameters.productHeating.integralGainQuotePerCelsiusSecond =
        0.001;
    TemperatureController controller(temperatureParameters,
                                     bridgeTemperaturePolicy());
    auto parameters = bridgeActuatorPlannerParameters();
    parameters.switchingWindowMillis = 30'000U;
    parameters.minimumOnMillis = 2'000U;
    parameters.minimumOffMillis = 1'000U;
    parameters.polarityDeadTimeMillis = 3'000U;
    parameters.pulseAccumulatorCapMillis = 30'000U;
    ActuatorPlanner planner(parameters);
    device_platform_test_support::MockBidirectionalActuatorSink peltier;
    device_platform_test_support::MockBinaryOutputSink outerFan;
    device_platform_test_support::MockBinaryOutputSink innerFan;
    ActuatorPlanSinkDriver driver(peltier, outerFan, innerFan);
    device_platform::SensorQualitySnapshot safetySensor;
    SensorSelectionRuntimeState safetySelection;
    allowActuatorSafetyForTest(planner, safetySensor, safetySelection);
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator, planner, driver);
    auto state = readyActiveRunWithSensorSelection(coordinator, 799U);

    std::uint64_t windowSourceSequence = 0U;
    double previousIntegral = 0.0;
    for (std::uint32_t sample = 0U; sample <= 45U; ++sample) {
        const std::uint64_t timestamp =
            100U + static_cast<std::uint64_t>(sample) * 2'000U;
        TemperatureControlEvaluationEvidence evidence;
        evidence.sampleTimestampMonotonicMillis = timestamp;
        evidence.air = bridgeSensorSample(20.0);
        evidence.product = bridgeSensorSample(36.0);
        const auto evaluation =
            application.evaluateTemperatureControl(state, evidence);
        TEST_ASSERT_TRUE(evaluation.controlRequest.has_value());
        if (sample > 0U) {
            // Owner-Review F6: strict positive progression at every one of
            // these 45 non-saturated cycles (spanning three 30s switching
            // windows and two window boundaries at sample 15/30) - a stalled
            // sequence like 0.01, 0.01, ... would pass a ">=" check but is
            // exactly the integrator-freezing class Revision 8 exists to
            // rule out. Non-saturation is asserted explicitly so the
            // parameters cannot silently drift into a state where clamping,
            // not real progression, makes this pass.
            TEST_ASSERT_TRUE(evaluation.integralContributionQuote >
                             previousIntegral);
            TEST_ASSERT_TRUE(evaluation.reason !=
                             TemperatureControlReason::Saturated);
        }
        previousIntegral = evaluation.integralContributionQuote;

        const auto plan = application.tickActuatorPlan(
            state, timestamp,
            ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
        TEST_ASSERT_TRUE(plan.acceptedCommandSequence.has_value());
        TEST_ASSERT_EQUAL_UINT64(evaluation.controlRequest->identity.sequence,
                                 *plan.acceptedCommandSequence);
        TEST_ASSERT_TRUE(planner.state().activeWindow.has_value());
        if (sample == 0U || sample % 15U == 0U) {
            windowSourceSequence = evaluation.controlRequest->identity.sequence;
        }
        TEST_ASSERT_EQUAL_UINT64(
            windowSourceSequence,
            planner.state().activeWindow->sourceRequestSequence);
        TEST_ASSERT_TRUE(plan.reason !=
                         ActuatorPlanReason::CounterDirectionConfirming);
        TEST_ASSERT_TRUE(plan.reason != ActuatorPlanReason::MinimumOffTimeHeld);
        TEST_ASSERT_TRUE(plan.reason !=
                         ActuatorPlanReason::PolarityDeadTimeHeld);
        TEST_ASSERT_FALSE(peltier.simultaneousActivationObserved());
    }

    // One equal-direction Application -> #22 -> Planner -> Sink probe closes
    // the anti-windup gap with a real Minimum-Off limitation. The planner
    // direct matrix already proves that this reason maps to
    // DeferredOrLimited; this fixture proves the internal handoff freezes the
    // following #22 integrator cycle without a direction-reset shortcut.
    SequencedWriteStore limitedStore;
    RunPersistenceCoordinator limitedCoordinator(
        limitedStore, device_platform::StorageEpoch(2U),
        RunCheckpointSchedule{});
    static_cast<void>(limitedCoordinator.loadAndInitialize());
    TargetQualificationEvaluator limitedEvaluator;
    TemperatureController limitedController(bridgeTemperatureParameters(),
                                            bridgeTemperaturePolicy());
    auto limitedParameters = bridgeActuatorPlannerParameters();
    limitedParameters.switchingWindowMillis = 5'000U;
    limitedParameters.minimumOffMillis = 20'000U;
    limitedParameters.polarityDeadTimeMillis = 3'000U;
    ActuatorPlanner limitedPlanner(limitedParameters);
    device_platform_test_support::MockBidirectionalActuatorSink limitedPeltier;
    device_platform_test_support::MockBinaryOutputSink limitedOuterFan;
    device_platform_test_support::MockBinaryOutputSink limitedInnerFan;
    ActuatorPlanSinkDriver limitedDriver(limitedPeltier, limitedOuterFan,
                                         limitedInnerFan);
    device_platform::SensorQualitySnapshot limitedSafetySensor;
    SensorSelectionRuntimeState limitedSafetySelection;
    allowActuatorSafetyForTest(limitedPlanner, limitedSafetySensor,
                               limitedSafetySelection);
    TemperatureControlApplicationOrchestrator limitedApplication(
        limitedCoordinator, limitedController, limitedEvaluator, limitedPlanner,
        limitedDriver);
    auto limitedState =
        readyActiveRunWithSensorSelection(limitedCoordinator, 800U);
    TemperatureControlEvaluationEvidence limitedEvidence;
    limitedEvidence.air = bridgeSensorSample(20.0);
    limitedEvidence.product = bridgeSensorSample(34.0);
    limitedEvidence.sampleTimestampMonotonicMillis = 100U;
    const auto firstLimited = limitedApplication.evaluateTemperatureControl(
        limitedState, limitedEvidence);
    TEST_ASSERT_TRUE(firstLimited.controlRequest.has_value());
    const auto firstLimitedPlan = limitedApplication.tickActuatorPlan(
        limitedState, 100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(firstLimitedPlan.appliedDirection ==
                     AbstractControlDirection::Heating);

    limitedEvidence.sampleTimestampMonotonicMillis = 2'100U;
    const auto secondLimited = limitedApplication.evaluateTemperatureControl(
        limitedState, limitedEvidence);
    TEST_ASSERT_TRUE(secondLimited.controlRequest.has_value());
    TEST_ASSERT_TRUE(secondLimited.integralContributionQuote > 0.0);
    const double integralBeforeGate = secondLimited.integralContributionQuote;
    const auto secondLimitedPlan = limitedApplication.tickActuatorPlan(
        limitedState, 2'100U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_EQUAL_UINT64(secondLimited.controlRequest->identity.sequence,
                             *secondLimitedPlan.acceptedCommandSequence);
    TEST_ASSERT_TRUE(secondLimitedPlan.appliedDirection ==
                     AbstractControlDirection::Heating);
    TEST_ASSERT_TRUE(limitedPlanner.state().activeWindow.has_value());
    TEST_ASSERT_TRUE(limitedPlanner.state().activeWindow->scheduledOnMillis <
                     limitedParameters.switchingWindowMillis);

    const auto windowStart =
        limitedPlanner.state().activeWindow->startMonotonicMillis;
    const auto scheduledOn =
        limitedPlanner.state().activeWindow->scheduledOnMillis;
    const auto physicalOffAt = windowStart + scheduledOn + 1U;
    TEST_ASSERT_TRUE(physicalOffAt <
                     windowStart + limitedParameters.switchingWindowMillis);
    const auto offPortion = limitedApplication.tickActuatorPlan(
        limitedState, physicalOffAt,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(offPortion.appliedDirection ==
                     AbstractControlDirection::Idle);
    TEST_ASSERT_TRUE(
        limitedPlanner.state()
            .lastPhysicalDeactivationAtMonotonicMillis.has_value());

    const auto nextWindow =
        windowStart + limitedParameters.switchingWindowMillis;
    const auto limitedPlan = limitedApplication.tickActuatorPlan(
        limitedState, nextWindow,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(limitedPlan.reason ==
                     ActuatorPlanReason::MinimumOffTimeHeld);
    TEST_ASSERT_TRUE(limitedPlan.appliedDirection ==
                     AbstractControlDirection::Idle);

    limitedEvidence.sampleTimestampMonotonicMillis = nextWindow + 1U;
    const auto limitedContinuation =
        limitedApplication.evaluateTemperatureControl(limitedState,
                                                      limitedEvidence);
    // The next #22 call consumes the planner's internal DeferredOrLimited
    // handoff for the still-open equal-direction request. Its positive,
    // non-saturated integral must not advance while Minimum-Off is held.
    TEST_ASSERT_TRUE(limitedContinuation.controlRequest.has_value());
    TEST_ASSERT_DOUBLE_WITHIN(0.000001, integralBeforeGate,
                              limitedContinuation.integralContributionQuote);
}

void test_application_bridge_resets_runtime_at_committed_lifecycle_boundaries() {
    // One planner-/driver-bound fixture exercises the real persistence
    // boundary. The planner state is deliberately rich before the stop:
    // active window, accumulator, counter-direction candidate and physical
    // Peltier output coexist, while #22 has non-zero PI runtime and an open
    // feedback window.
    ActuatorHandoffFixture fixture;
    RunCommandState state =
        readyActiveRunWithSensorSelection(fixture.coordinator, 794U);
    buildQualifierCredit(fixture.evaluator);

    const auto firstControl =
        fixture.controller.evaluate(bridgeAirInput(100U, 25.0, 20.0));
    TEST_ASSERT_TRUE(firstControl.controlRequest.has_value());
    auto secondInput = bridgeAirInput(1'100U, 25.0, 20.0);
    secondInput.previousControlRequestFeedback = PreviousControlRequestFeedback{
        firstControl.controlRequest->identity.sequence,
        PreviousControlRequestFeedback::Disposition::NoIntegratorConstraint};
    const auto secondControl = fixture.controller.evaluate(secondInput);
    TEST_ASSERT_TRUE(secondControl.integralContributionQuote > 0.0);
    TEST_ASSERT_TRUE(fixture.controller.state().feedbackWindow.has_value());

    const auto context = lifecyclePlannerContext();
    auto plannerTick = [&](std::uint64_t now,
                           std::optional<TemperatureControlResult> evaluation) {
        ActuatorPlanTickInput input;
        input.nowMonotonicMillis = now;
        input.newEvaluation = std::move(evaluation);
        input.currentCanonicalContext = context;
        input.temperatureControlledPhase = true;
        input.safetyGate.status = ActuatorSafetyGateStatus::Allowed;
        return fixture.planner.tick(input);
    };

    auto firstPlan = plannerTick(
        0U, lifecyclePlannerDemand(AbstractControlDirection::Heating, 0.05, 1U,
                                   0U, context));
    fixture.driver.apply(firstPlan);
    // The first small window contributes 500ms without starting a physical
    // pulse. A second same-direction window raises the accumulator to 1s.
    static_cast<void>(plannerTick(10'000U, std::nullopt));
    auto fullPlan = plannerTick(
        20'000U, lifecyclePlannerDemand(AbstractControlDirection::Heating, 1.0,
                                        2U, 20'000U, context));
    fixture.driver.apply(fullPlan);
    const auto counterPlan = plannerTick(
        20'100U, lifecyclePlannerDemand(AbstractControlDirection::Cooling, 0.8,
                                        3U, 20'100U, context));
    fixture.driver.apply(counterPlan);

    TEST_ASSERT_TRUE(fixture.planner.state().acceptedCommand.has_value());
    TEST_ASSERT_TRUE(fixture.planner.state().activeWindow.has_value());
    TEST_ASSERT_TRUE(fixture.planner.state().accumulator.accumulatedMillis >
                     0.0);
    TEST_ASSERT_TRUE(
        fixture.planner.state().counterDirectionCandidate.has_value());
    TEST_ASSERT_TRUE(fixture.peltier.forward());
    TEST_ASSERT_FALSE(fixture.peltier.reverse());

    // Register, but do not consume, one new #22 evaluation. complete() must
    // pass this same successful transition through both runtime resets; the
    // planner must see ClosedByOutstandingEvaluation and keep no stale
    // feedback handoff for the next episode.
    TemperatureControlEvaluationEvidence evidence;
    evidence.sampleTimestampMonotonicMillis = 10'000U;
    evidence.air = bridgeSensorSample(20.0);
    evidence.product = bridgeSensorSample(36.0);
    const auto outstanding =
        fixture.application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(outstanding.controlRequest.has_value());
    TEST_ASSERT_TRUE(fixture.controller.state().feedbackWindow.has_value());

    const auto stop = stopDecision(state, 795U, 20'300U);
    TEST_ASSERT_TRUE(stop.proposed());
    const auto stopped = fixture.application.persistCommand(
        state, stop, trustedCheckpointTime(20'300U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(stopped.status));

    TEST_ASSERT_DOUBLE_WITHIN(
        0.0001, 0.0, fixture.controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(
        fixture.controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_FALSE(fixture.controller.state().feedbackWindow.has_value());
    TEST_ASSERT_EQUAL_UINT64(0U,
                             fixture.evaluator.state().creditedInBandMillis);
    TEST_ASSERT_FALSE(fixture.planner.state().acceptedCommand.has_value());
    TEST_ASSERT_FALSE(fixture.planner.state().activeWindow.has_value());
    TEST_ASSERT_TRUE(fixture.planner.state().accumulator.direction ==
                     AbstractControlDirection::Idle);
    TEST_ASSERT_DOUBLE_WITHIN(
        0.0001, 0.0, fixture.planner.state().accumulator.accumulatedMillis);
    TEST_ASSERT_FALSE(
        fixture.planner.state().counterDirectionCandidate.has_value());
    TEST_ASSERT_FALSE(fixture.planner.state().counterDirectionConfirmed);
    TEST_ASSERT_FALSE(fixture.planner.state().pendingFeedback.has_value());
    TEST_ASSERT_FALSE(fixture.peltier.forward());
    TEST_ASSERT_FALSE(fixture.peltier.reverse());
    // forceStop() starts the post-run anchor at the physical Active->Idle
    // edge; the committed boundary must not cut that fan handoff short.
    TEST_ASSERT_TRUE(fixture.outerFan.enabled());

    // A fresh committed run and evaluation prove that neither the
    // outstanding #22 result nor the old planner disposition entered the new
    // episode. A leftover outstandingEvaluation would make this call fail
    // closed before producing a ControlRequest.
    const auto restarted = fixture.application.persistCommand(
        state, startDecision(state, 796U, 30'000U),
        trustedCheckpointTime(30'000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(restarted.status));
    evidence.sampleTimestampMonotonicMillis = 30'000U;
    const auto fresh =
        fixture.application.evaluateTemperatureControl(state, evidence);
    TEST_ASSERT_TRUE(fresh.controlRequest.has_value());
    TEST_ASSERT_FALSE(fresh.status == TemperatureControlStatus::InvalidInput);
    const auto freshPlan = fixture.application.tickActuatorPlan(
        state, 30'000U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_EQUAL_UINT64(fresh.controlRequest->identity.sequence,
                             *freshPlan.acceptedCommandSequence);

    // Finally create a latched watchdog fault in the same fixture and cross a
    // second real committed boundary. The lifecycle reset is not an external
    // #24 fault reset: the latch must survive it.
    const auto watchdog = fixture.application.tickActuatorPlan(
        state, 90'001U,
        ActuatorSafetyGateInput{ActuatorSafetyGateStatus::Allowed});
    TEST_ASSERT_TRUE(watchdog.reason ==
                     ActuatorPlanReason::StaleRequestWatchdog);
    TEST_ASSERT_TRUE(fixture.planner.state().latchedWatchdogFault.has_value());

    const auto faultStop = stopDecision(state, 797U, 90'100U);
    const auto stoppedAfterFault = fixture.application.persistCommand(
        state, faultStop, trustedCheckpointTime(90'100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(stoppedAfterFault.status));
    TEST_ASSERT_TRUE(fixture.planner.state().latchedWatchdogFault.has_value());
}

void test_abort_and_cool_is_a_new_active_run_boundary() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(23U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveRunWithSensorSelection(coordinator, 1250U);

    const auto first = controller.evaluate(bridgeAirInput(100U, 25.0, 20.0));
    auto secondInput = bridgeAirInput(1'100U, 25.0, 20.0);
    secondInput.previousControlRequestFeedback = PreviousControlRequestFeedback{
        first.controlRequest->identity.sequence,
        PreviousControlRequestFeedback::Disposition::NoIntegratorConstraint};
    TEST_ASSERT_TRUE(
        controller.evaluate(secondInput).integralContributionQuote > 0.0);
    TEST_ASSERT_TRUE(controller.state().feedbackWindow.has_value());
    TEST_ASSERT_TRUE(controller.markCommittedControlContextTransitionPending(
        CommittedControlContextTransition::TargetContextChange));
    buildQualifierCredit(evaluator);

    ManualRunPlanRequest coolingPlan;
    coolingPlan.runId = "abort-cooling-run";
    coolingPlan.targetTemperatureCelsius = 12.0;
    coolingPlan.sensorMode = RunSensorMode::Air;
    coolingPlan.qualificationBandCelsius = 0.5;
    coolingPlan.qualificationDurationMinutes = 10U;
    coolingPlan.maximumTargetReachMinutes = 180U;
    StopRequest request;
    request.envelope = {1251U,
                        CommandSource::LocalDisplay,
                        2'000U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.option = StopOption::AbortAndCool;
    request.coolingPlan = coolingPlan;
    request.safetyAllowsCooling = true;
    request.airSensorValid = true;
    request.coolingSensorValid = true;
    const auto decision = decideStop(state, request);
    TEST_ASSERT_TRUE(decision.proposed());

    const auto result = application.persistCommand(
        state, decision, trustedCheckpointTime(2'000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    bool hasRunStarted = false;
    for (std::size_t index = 0U; index < result.effectCount; ++index) {
        hasRunStarted =
            hasRunStarted || result.effects[index] == CommandEffect::RunStarted;
    }
    TEST_ASSERT_TRUE(hasRunStarted);
    TEST_ASSERT_TRUE(state.activeManualRun.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_FALSE(controller.state().feedbackWindow.has_value());
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_FALSE(evaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);

    const auto firstAfter =
        controller.evaluate(bridgeAirInput(2'100U, 25.0, 20.0));
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              firstAfter.integralContributionQuote);
}

void test_application_bridge_resets_runtime_on_recovery_activation() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(persistedFermentingRun(seed, 796U));

    store.restart();
    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = persistence.loadAndInitialize();
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());

    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    const auto first = controller.evaluate(bridgeAirInput(100U, 25.0, 20.0));
    auto secondInput = bridgeAirInput(1'100U, 25.0, 20.0);
    secondInput.previousControlRequestFeedback = PreviousControlRequestFeedback{
        first.controlRequest->identity.sequence,
        PreviousControlRequestFeedback::Disposition::NoIntegratorConstraint};
    TEST_ASSERT_TRUE(
        controller.evaluate(secondInput).integralContributionQuote > 0.0);
    buildQualifierCredit(evaluator);

    TemperatureControlApplicationOrchestrator application(
        persistence, controller, evaluator);
    RunRecoveryCoordinator recovery;
    RunCommandState current = *restored;
    const auto result = application.activateRecovery(
        recovery, current, trustedCheckpointTime(700'000U),
        recoveryPlausibility(700'000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);
}

void test_qualification_orchestrator_preserves_fault_signal_and_binds_sample_time() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(
                    state, startDecision(state, 1201U, 100U, preheatProgram()),
                    trustedCheckpointTime(100U))
                .status));

    TargetQualificationEvaluator faultEvaluator;
    TemperatureController faultController(bridgeTemperatureParameters(),
                                          bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator faultApplication(
        coordinator, faultController, faultEvaluator);
    const auto faultFirst =
        faultController.evaluate(bridgeAirInput(100U, 25.0, 20.0));
    auto faultSecondInput = bridgeAirInput(1'100U, 25.0, 20.0);
    faultSecondInput
        .previousControlRequestFeedback = PreviousControlRequestFeedback{
        faultFirst.controlRequest->identity.sequence,
        PreviousControlRequestFeedback::Disposition::NoIntegratorConstraint};
    TEST_ASSERT_TRUE(
        faultController.evaluate(faultSecondInput).integralContributionQuote >
        0.0);
    buildQualifierCredit(faultEvaluator);
    ProcessSignals baseline;
    baseline.criticalFault = true;
    const auto fault = evaluateAndApplyTargetQualification(
        faultApplication, state, preheatQualificationInput(state, 200U),
        trustedCheckpointTime(200U), baseline);
    TEST_ASSERT_TRUE(fault.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fault),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(TransitionReason::CriticalFault),
                          static_cast<int>(fault.processDecision->reason));
    TEST_ASSERT_FALSE(faultEvaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, faultEvaluator.state().creditedInBandMillis);
    TEST_ASSERT_DOUBLE_WITHIN(
        0.0001, 0.0, faultController.state().integralContributionQuote);
    TEST_ASSERT_FALSE(faultController.state().lastActiveDirection.has_value());

    RunCommandState timeState;
    timeState.processState.state = ProcessState::Standby;
    SequencedWriteStore timeStore;
    RunPersistenceCoordinator timeCoordinator(
        timeStore, device_platform::StorageEpoch(2U), RunCheckpointSchedule{});
    static_cast<void>(timeCoordinator.loadAndInitialize());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            timeCoordinator
                .persistCommand(
                    timeState,
                    startDecision(timeState, 1202U, 300U, preheatProgram()),
                    trustedCheckpointTime(300U))
                .status));
    TargetQualificationEvaluator timeEvaluator;
    TemperatureController timeController({}, {});
    TemperatureControlApplicationOrchestrator timeApplication(
        timeCoordinator, timeController, timeEvaluator);
    const auto beforeWrites = timeStore.writeCount();
    const auto mismatch = evaluateAndApplyTargetQualification(
        timeApplication, timeState, preheatQualificationInput(timeState, 400U),
        trustedCheckpointTime(401U));
    TEST_ASSERT_TRUE(mismatch.status ==
                     TargetQualificationOrchestrationStatus::StaleDecision);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(beforeWrites),
                           static_cast<unsigned>(timeStore.writeCount()));
    TEST_ASSERT_FALSE(timeEvaluator.state().episodeActive);

    const auto futureSample = evaluateAndApplyTargetQualification(
        timeApplication, timeState, preheatQualificationInput(timeState, 500U),
        trustedCheckpointTime(499U));
    TEST_ASSERT_TRUE(futureSample.status ==
                     TargetQualificationOrchestrationStatus::StaleDecision);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(beforeWrites),
                           static_cast<unsigned>(timeStore.writeCount()));
}

void test_critical_fault_precedes_invalid_qualification_evidence() {
    for (int faultCase = 0; faultCase < 9; ++faultCase) {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(10U + faultCase),
            RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(
                coordinator
                    .persistCommand(state,
                                    startDecision(state, 1210U + faultCase,
                                                  100U, preheatProgram()),
                                    trustedCheckpointTime(100U))
                    .status));

        TargetQualificationEvaluator evaluator;
        TemperatureController controller({}, {});
        TemperatureControlApplicationOrchestrator application(
            coordinator, controller, evaluator);
        auto input = preheatQualificationInput(state, 200U);
        ProcessSignals baseline;
        baseline.criticalFault = true;
        switch (faultCase) {
            case 0:
                input.targetCelsius = 37.0;
                break;
            case 1:
                input.controlSensorRole = ControlSensorRole::Product;
                break;
            case 2:
                input.bandCelsius = 0.6;
                break;
            case 3:
                input.qualificationDurationMillis = 1U;
                break;
            case 4:
                ++input.runRevision;
                break;
            case 5:
                ++input.processTransitionSequence;
                break;
            case 6:
                input.sampleTimestampMonotonicMillis = 201U;
                break;
            case 7:
                input.air.quality = device_platform::SensorQuality::Stale;
                input.air.filteredCelsius.reset();
                break;
            case 8:
                input.air.filteredCelsius =
                    std::numeric_limits<double>::quiet_NaN();
                break;
        }

        const auto fault = evaluateAndApplyTargetQualification(
            application, state, input, trustedCheckpointTime(200U), baseline);
        TEST_ASSERT_TRUE(fault.processDecision.has_value());
        TEST_ASSERT_EQUAL_INT(static_cast<int>(TransitionReason::CriticalFault),
                              static_cast<int>(fault.processDecision->reason));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                TargetQualificationOrchestrationStatus::AppliedPersisted),
            static_cast<int>(fault.status));
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fault),
                              static_cast<int>(state.processState.state));
        TEST_ASSERT_FALSE(fault.signals.qualificationProgress ==
                          QualificationProgress::Complete);
        TEST_ASSERT_FALSE(evaluator.state().episodeActive);
        TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);
    }
}

void test_critical_fault_persistence_failure_does_not_apply_process_fault() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(20U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(
                    state, startDecision(state, 1220U, 100U, preheatProgram()),
                    trustedCheckpointTime(100U))
                .status));
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    ProcessSignals baseline;
    baseline.criticalFault = true;
    auto input = preheatQualificationInput(state, 200U);
    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = evaluateAndApplyTargetQualification(
        application, state, input, trustedCheckpointTime(200U), baseline);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            TargetQualificationOrchestrationStatus::PersistenceFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_FALSE(evaluator.state().episodeActive);
}

void test_committed_target_changes_reset_qualification_without_a_sample() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(21U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveRunWithSensorSelection(coordinator, 1230U);
    buildQualifierCredit(evaluator);
    TEST_ASSERT_TRUE(evaluator.state().creditedInBandMillis > 0U);

    auto targetB = decideRunAdjustment(
        state, targetAdjustmentRequest(state, 1231U, 200U, 37.5));
    TEST_ASSERT_TRUE(targetB.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            application
                .persistCommand(state, targetB, trustedCheckpointTime(200U))
                .status));
    TEST_ASSERT_DOUBLE_WITHIN(
        0.0001, 0.0,
        static_cast<double>(evaluator.state().creditedInBandMillis));

    auto targetA = decideRunAdjustment(
        state, targetAdjustmentRequest(state, 1232U, 300U, 38.0));
    TEST_ASSERT_TRUE(targetA.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            application
                .persistCommand(state, targetA, trustedCheckpointTime(300U))
                .status));
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);

    const auto next = evaluateAndApplyTargetQualification(
        application, state, programTargetQualificationInput(state, 400U),
        trustedCheckpointTime(400U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(QualificationProgress::InBand),
                          static_cast<int>(next.qualification.progress));
    TEST_ASSERT_EQUAL_UINT64(0U, next.qualification.creditedInBandMillis);
}

void test_failed_target_context_commit_keeps_qualification_credit() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(22U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveRunWithSensorSelection(coordinator, 1240U);
    buildQualifierCredit(evaluator);
    const auto beforeCredit = evaluator.state().creditedInBandMillis;
    const auto beforeTarget =
        state.activeProgramRun->effectiveValues().targetTemperatureCelsius;
    const auto target = decideRunAdjustment(
        state, targetAdjustmentRequest(state, 1241U, 200U, 37.5));
    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed =
        application.persistCommand(state, target, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_EQUAL_UINT64(beforeCredit,
                             evaluator.state().creditedInBandMillis);
    TEST_ASSERT_DOUBLE_WITHIN(
        0.0001, beforeTarget,
        state.activeProgramRun->effectiveValues().targetTemperatureCelsius);
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
}

void test_product_wait_expired_tombstones_and_does_not_revive_after_restart() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = reachDurablyWaitingForProduct(coordinator, 791U);
    // #21, 6.14.6: clearActiveRunState must reset these too - populate them
    // first so the assertions below are not a vacuous no-op check.
    state.sensorSelectionRuntime.phase = SensorSelectionPhase::NormalProduct;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Allowed;
    state.sensorSelection = PersistedSensorSelectionState{
        SensorSelectionProvenance::InitialSelection,
        SensorSelectionDecisionCause::StartSelection, state.runRevision};

    // Let the state machine produce its automatic ProductWaitExpired
    // decision from the genuinely reached WaitingForProduct state -- no
    // manual state reset.
    const auto expired = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{}, 2400201U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(TransitionReason::ProductWaitExpired),
        static_cast<int>(expired.reason));

    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto expiredFailure = coordinator.persistTransition(
        state, expired, trustedCheckpointTime(2400201U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(expiredFailure.status));
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(state.processState.state));

    const auto expiredCommit = coordinator.persistTransition(
        state, expired, trustedCheckpointTime(2400201U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(expiredCommit.status));
    TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
    TEST_ASSERT_TRUE(state.activeRunId.empty());
    // #21, 6.14.6: clearActiveRunState resets the sensor-selection fields on
    // this terminal path too, not just on the command-layer abort/complete
    // paths (test_run_commands.cpp already covers those).
    TEST_ASSERT_FALSE(state.sensorSelection.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorSelectionPhase::NoActiveRun),
                          static_cast<int>(state.sensorSelectionRuntime.phase));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(state.sensorSelectionRuntime.permission));

    store.restart();
    RunPersistenceCoordinator tombstoneBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(tombstoneBoot.loadAndInitialize().status));
}

void test_periodic_unknown_outcomes_at_slot_and_head_are_unresolvable() {
    using Fault = SequencedWriteStore::WriteFault;
    using ReadFault = SequencedWriteStore::ReadFault;
    for (const auto readFault : {ReadFault::ForeignBytes, ReadFault::ReadError,
                                 ReadFault::CapacityError}) {
        for (const std::size_t writeNumber : {4U, 5U}) {
            SequencedWriteStore store;
            RunPersistenceCoordinator coordinator(
                store, device_platform::StorageEpoch(1U),
                RunCheckpointSchedule{});
            static_cast<void>(coordinator.loadAndInitialize());
            RunCommandState state;
            state.processState.state = ProcessState::Standby;
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(
                    coordinator
                        .persistCommand(state, startDecision(state, 810U),
                                        trustedCheckpointTime(100U))
                        .status));
            store.faultAt(writeNumber, Fault::PowerCutAfterCommitBeforeReturn);
            store.readFaultAt(writeNumber, readFault);
            const auto result = coordinator.checkpointPeriodic(
                state, trustedCheckpointTime(300100U));
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(
                    RunPersistenceResultStatus::PersistenceIndeterminate),
                static_cast<int>(result.status));
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(
                    RunPersistenceCoordinatorState::BlockedIndeterminate),
                static_cast<int>(coordinator.state()));
        }
    }
}

void test_stale_invalid_and_time_mismatched_decisions_write_nothing() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto beforeWrites = store.writeCount();
    auto stale = startDecision(state, 800U);
    state.runRevision = 1U;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::StaleDecision),
        static_cast<int>(
            coordinator
                .persistCommand(state, stale, trustedCheckpointTime(100U))
                .status));
    CommandDecision invalid;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(
            coordinator
                .persistCommand(state, invalid, trustedCheckpointTime(100U))
                .status));
    state.runRevision = 0U;
    auto mismatch = startDecision(state, 801U, 100U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::TimeMismatch),
        static_cast<int>(
            coordinator
                .persistCommand(state, mismatch, trustedCheckpointTime(101U))
                .status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(beforeWrites),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
}

void test_stale_invalid_and_time_mismatched_transitions_write_nothing() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             manualStartDecision(state, 850U),
                                             trustedCheckpointTime(100U))
                             .status));
    // The state machine produces this only after a real manual hold.
    state.processState.state = ProcessState::ManualHolding;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 0U;
    ProcessSignals signals;
    const auto beforeWrites = store.writeCount();

    const auto legitimate = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, signals,
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_TRUE(legitimate.proposed());

    const auto mismatched = coordinator.persistTransition(
        state, legitimate, trustedCheckpointTime(201U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::TimeMismatch),
        static_cast<int>(mismatched.status));
    TEST_ASSERT_EQUAL_UINT32(0U, mismatched.messageCount);

    TransitionDecision invalid;
    const auto rejectedInvalid = coordinator.persistTransition(
        state, invalid, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(rejectedInvalid.status));
    TEST_ASSERT_EQUAL_UINT32(0U, rejectedInvalid.messageCount);

    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(beforeWrites),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ManualHolding),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(coordinator.state()));

    // Genuinely advance the run with a second, later-computed decision so
    // `legitimate` (captured against the earlier `before`) becomes stale
    // relative to the now-current process state -- a real race between two
    // decisions, not a manual state edit.
    const auto second = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, signals,
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        201U);
    TEST_ASSERT_TRUE(second.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, second, trustedCheckpointTime(201U))
                .status));
    const auto afterSecondWrites = store.writeCount();
    // applyProcessTransition increments transitionSequence by exactly one on
    // a real RAM apply and nothing else does; capturing it here proves the
    // stale attempt below does not apply, regardless of which ProcessState
    // `second` actually landed on.
    const auto sequenceAfterSecond = state.processState.transitionSequence;

    const auto stale = coordinator.persistTransition(
        state, legitimate, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::StaleDecision),
        static_cast<int>(stale.status));
    TEST_ASSERT_EQUAL_UINT32(0U, stale.messageCount);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(afterSecondWrites),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_UINT32(sequenceAfterSecond,
                             state.processState.transitionSequence);
}

void test_restart_after_prepared_or_slot_cut_is_interrupted() {
    using Fault = SequencedWriteStore::WriteFault;
    for (std::size_t writeNumber : {2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        static_cast<void>(coordinator.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        store.faultAt(writeNumber, Fault::FailBeforeBegin);
        const auto result = coordinator.persistCommand(
            state, startDecision(state, 730U + writeNumber),
            trustedCheckpointTime(100U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
        store.restart();
        RunPersistenceCoordinator afterBoot(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::PreparedInterrupted),
            static_cast<int>(afterBoot.loadAndInitialize().status));
        TEST_ASSERT_FALSE(afterBoot.commandIdHighWater().has_value());
    }
}

void test_periodic_slot_and_head_faults_preserve_cutpoint_truth() {
    using Fault = SequencedWriteStore::WriteFault;

    SequencedWriteStore slotFailure;
    RunPersistenceCoordinator slotCoordinator(slotFailure,
                                              device_platform::StorageEpoch(1U),
                                              RunCheckpointSchedule{});
    static_cast<void>(slotCoordinator.loadAndInitialize());
    RunCommandState slotState;
    slotState.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(slotCoordinator
                             .persistCommand(slotState,
                                             startDecision(slotState, 740U),
                                             trustedCheckpointTime(100U))
                             .status));
    slotFailure.faultAt(4U, Fault::FailBeforeBegin);
    const auto slotResult = slotCoordinator.checkpointPeriodic(
        slotState, trustedCheckpointTime(300100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(slotResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Unchanged),
                          static_cast<int>(slotResult.durability));

    SequencedWriteStore headFailure;
    RunPersistenceCoordinator headCoordinator(headFailure,
                                              device_platform::StorageEpoch(1U),
                                              RunCheckpointSchedule{});
    static_cast<void>(headCoordinator.loadAndInitialize());
    RunCommandState headState;
    headState.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(headCoordinator
                             .persistCommand(headState,
                                             startDecision(headState, 741U),
                                             trustedCheckpointTime(100U))
                             .status));
    headFailure.faultAt(5U, Fault::FailBeforeBegin);
    const auto headResult = headCoordinator.checkpointPeriodic(
        headState, trustedCheckpointTime(300100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(headResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Changed),
                          static_cast<int>(headResult.durability));
    const auto orphan = headFailure.read(slotKey("rc1"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(orphan.status));
    const auto orphanEnvelope = device_platform::decodeEnvelope(orphan.value);
    TEST_ASSERT_TRUE(orphanEnvelope.envelope.has_value());
    const auto orphanRevision = orphanEnvelope.envelope->versionValue;
    const auto retry = headCoordinator.checkpointPeriodic(
        headState, trustedCheckpointTime(300200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(retry.status));
    const auto replacement = headFailure.read(slotKey("rc1"), 8240U);
    const auto replacementEnvelope =
        device_platform::decodeEnvelope(replacement.value);
    TEST_ASSERT_TRUE(replacementEnvelope.envelope.has_value());
    TEST_ASSERT_TRUE(replacementEnvelope.envelope->versionValue >
                     orphanRevision);
}

void test_invalid_effect_and_message_counts_are_rejected_before_writes() {
    device_platform_test_support::SimulatedPersistentStateStore commandStore;
    RunPersistenceCoordinator commandCoordinator(
        commandStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    static_cast<void>(commandCoordinator.loadAndInitialize());
    RunCommandState commandState;
    commandState.processState.state = ProcessState::Standby;
    auto command = startDecision(commandState, 750U);
    command.effectCount = command.effects.size() + 1U;
    const auto commandResult = commandCoordinator.persistCommand(
        commandState, command, trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(commandResult.status));
    TEST_ASSERT_EQUAL_UINT32(0U, commandResult.effectCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(commandCoordinator.state()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::NotFound),
        static_cast<int>(commandStore.read(slotKey("rh0"), 256U).status));

    device_platform_test_support::SimulatedPersistentStateStore transitionStore;
    RunPersistenceCoordinator transitionCoordinator(
        transitionStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    static_cast<void>(transitionCoordinator.loadAndInitialize());
    RunCommandState transitionState;
    transitionState.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            transitionCoordinator
                .persistCommand(transitionState,
                                manualStartDecision(transitionState, 751U),
                                trustedCheckpointTime(100U))
                .status));
    transitionState.processState.state = ProcessState::ManualHolding;
    transitionState.processState.stateEnteredAtMillis = 100U;
    transitionState.processState.targetReachStartedAtMillis = 0U;
    ProcessSignals signals;
    auto transition = decideProcessTransition(
        transitionState.processState, &*transitionState.processRunSnapshot,
        signals,
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_TRUE(transition.proposed());
    transition.messageCount = transition.messages.size() + 1U;
    const auto transitionResult = transitionCoordinator.persistTransition(
        transitionState, transition, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(transitionResult.status));
    TEST_ASSERT_EQUAL_UINT32(0U, transitionResult.messageCount);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ManualHolding),
                          static_cast<int>(transitionState.processState.state));
}

// ---------------------------------------------------------------------------
// #21, 9.3: persistSensorSelection (automatic path)
// ---------------------------------------------------------------------------

RunCommandState readyActiveRunWithSensorSelection(
    RunPersistenceCoordinator& coordinator, CommandId startId) {
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             startDecision(state, startId),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_TRUE(state.sensorSelection.has_value());
    TEST_ASSERT_TRUE(
        state.sensorSelection ==
        (PersistedSensorSelectionState{
            SensorSelectionProvenance::InitialSelection,
            SensorSelectionDecisionCause::StartSelection, state.runRevision}));
    return state;
}

RunCommandState readyActiveManualTimedRunWithSensorSelection(
    RunPersistenceCoordinator& coordinator, CommandId startId,
    bool productSensorValid) {
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state,
                                manualTimedRecoveryStartDecision(
                                    state, startId, productSensorValid),
                                trustedCheckpointTime(100U))
                .status));
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProgramSourceKind::ManualTimed),
        static_cast<int>(state.activeProgramRun->snapshot().sourceKind));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));
    return state;
}

RunCommandState persistedPreheatingRun(RunPersistenceCoordinator& coordinator,
                                       CommandId startId) {
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             startDecision(state, startId, 100U,
                                                           preheatProgram()),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(state.processState.state));
    return state;
}

CrossRolePlausibilityContext recoveryPlausibility(
    std::uint64_t evaluatedAtMonotonicMillis, bool productValid) {
    CrossRolePlausibilityContext plausibility;
    plausibility.phase = ProcessState::RecoveryEvaluation;
    plausibility.evaluationMonotonicMillis = evaluatedAtMonotonicMillis;
    const auto valid = [](double value) {
        device_platform::SensorQualitySnapshot snapshot;
        snapshot.quality = device_platform::SensorQuality::Valid;
        snapshot.filteredCelsius = value;
        return snapshot;
    };
    plausibility.air = valid(20.0);
    plausibility.product = valid(21.0);
    plausibility.cooling = valid(19.0);
    if (!productValid) {
        plausibility.product.quality = device_platform::SensorQuality::Failed;
        plausibility.product.filteredCelsius.reset();
        plausibility.product.lastFaultReason =
            device_platform::SensorFaultReason::MissingSample;
    }
    return plausibility;
}

RunCommandState persistedWaitingForProductRun(
    RunPersistenceCoordinator& coordinator, CommandId startId) {
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state,
                                             startDecision(state, startId, 100U,
                                                           preheatProgram()),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_TRUE(coordinator.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(startId, *coordinator.commandIdHighWater());
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::InBand;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));
    TEST_ASSERT_EQUAL_UINT64(startId, *coordinator.commandIdHighWater());
    signals.qualificationProgress = QualificationProgress::Complete;
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, transition,
                                   RunCheckpointTime{600300U, std::nullopt})
                .status));
    TEST_ASSERT_EQUAL_UINT64(startId, *coordinator.commandIdHighWater());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(state.processState.state));
    return state;
}

RunCommandState persistedWaitingWithUtcCheckpoint(
    RunPersistenceCoordinator& coordinator, CommandId startId) {
    auto state = persistedWaitingForProductRun(coordinator, startId);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(coordinator
                             .checkpointPeriodic(
                                 state, RunCheckpointTime{900300U, 1700000000})
                             .status));
    return state;
}

RunCommandState persistedFermentingRun(RunPersistenceCoordinator& coordinator,
                                       CommandId startId) {
    auto state = readyActiveRunWithSensorSelection(coordinator, startId);
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                RunCheckpointTime{200U, 0})
                             .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                RunCheckpointTime{600300U, 0})
                             .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(state.processState.state));
    return state;
}

RunCommandState persistedFermentingRunWithCompletion(
    RunPersistenceCoordinator& coordinator, CommandId startId,
    CompletionMode completionMode, std::uint32_t durationMinutes = 1U) {
    auto program = runnableProgram();
    program.program.fermentationStages.front().durationMinutes =
        durationMinutes;
    program.program.completion.mode = completionMode;
    if (completionMode != CompletionMode::FinishWithoutCooling) {
        program.program.completion.coolingTargetCelsius = 20.0;
    }
    if (completionMode == CompletionMode::CoolAndHoldForDuration) {
        program.program.completion.holdDurationMinutes = 30U;
    }
    TEST_ASSERT_TRUE(validateProgram(program).valid());

    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state,
                                startDecision(state, startId, 100U, program),
                                RunCheckpointTime{100U, 0})
                .status));
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                RunCheckpointTime{200U, 0})
                             .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                RunCheckpointTime{600300U, 0})
                             .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(state.processState.state));
    return state;
}

RunCommandState persistedCoolHoldingRun(RunPersistenceCoordinator& coordinator,
                                        CommandId startId) {
    auto program = runnableProgram();
    program.program.completion.mode = CompletionMode::CoolAndHoldForDuration;
    program.program.completion.coolingTargetCelsius = 20.0;
    program.program.completion.holdDurationMinutes = 30U;
    TEST_ASSERT_TRUE(validateProgram(program).valid());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state,
                                startDecision(state, startId, 100U, program),
                                trustedCheckpointTime(100U))
                .status));
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));
    signals.qualificationProgress = QualificationProgress::Complete;
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(600300U))
                             .status));
    transition = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{}, 7800300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(7800300U))
                             .status));
    signals.qualificationProgress = QualificationProgress::Unavailable;
    signals.coolingTargetConditionValid = true;
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 7800400U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::CoolHolding),
                          static_cast<int>(transition.after.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(7800400U))
                             .status));
    return state;
}

RunCommandState persistedCoolingRun(RunPersistenceCoordinator& coordinator,
                                    CommandId startId) {
    auto program = runnableProgram();
    program.program.completion.mode = CompletionMode::CoolAndHoldForDuration;
    program.program.completion.coolingTargetCelsius = 20.0;
    program.program.completion.holdDurationMinutes = 30U;
    TEST_ASSERT_TRUE(validateProgram(program).valid());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state,
                                startDecision(state, startId, 100U, program),
                                trustedCheckpointTime(100U))
                .status));
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(600300U))
                             .status));
    transition = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{}, 7800300U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Cooling),
                          static_cast<int>(transition.after.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(7800300U))
                             .status));
    return state;
}

RunCommandState persistedQualifyingTargetRun(
    RunPersistenceCoordinator& coordinator, CommandId startId,
    bool issueTargetReachWarning) {
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveRunWithSensorSelection(coordinator, startId);
    const auto tracking = evaluateAndApplyTargetQualification(
        application, state, programTargetQualificationInput(state, 100U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_TRUE(tracking.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::QualifyingTarget),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_TRUE(
        state.processState.qualificationValidSinceMillis.has_value());

    if (issueTargetReachWarning) {
        ProcessSignals signals;
        signals.qualificationProgress = QualificationProgress::InBand;
        const auto warning = decideProcessTransition(
            state.processState, &*state.processRunSnapshot, signals,
            TransitionRequest{}, 10'800'100U);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(TransitionReason::TargetReachTimeExceeded),
            static_cast<int>(warning.reason));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(
                coordinator
                    .persistTransition(state, warning,
                                       trustedCheckpointTime(10'800'100U))
                    .status));
        TEST_ASSERT_TRUE(state.processState.targetReachWarningIssued);
    }
    return state;
}

using RecoveryPhaseSeed = RunCommandState (*)(RunPersistenceCoordinator&,
                                              CommandId);

void assertLoadedRecoveryPreservesPhase(RecoveryPhaseSeed seedPhase,
                                        ProcessState expectedState,
                                        CommandId startId) {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(seedPhase(seed, startId));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto outcome =
        afterBoot.activateLoadedRun(*restored, trustedCheckpointTime(700'000U),
                                    recoveryPlausibility(700'000U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(expectedState),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT64(
        700'000U, outcome.resultingState.processState.stateEnteredAtMillis);
    TEST_ASSERT_FALSE(outcome.resultingState.processState
                          .qualificationValidSinceMillis.has_value());
    TEST_ASSERT_FALSE(
        outcome.resultingState.processState.targetReachWarningIssued);
    TEST_ASSERT_EQUAL_UINT64(
        expectedState == ProcessState::ReachingTarget ? 700'000U : 0U,
        outcome.resultingState.processState.targetReachStartedAtMillis);
}

void test_loaded_qualifying_recovery_rebases_and_restarts_qualification() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    const auto seeded = persistedQualifyingTargetRun(seed, 1275U, true);
    TEST_ASSERT_TRUE(
        seeded.processState.qualificationValidSinceMillis.has_value());
    TEST_ASSERT_TRUE(seeded.processState.targetReachWarningIssued);

    store.restart();
    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = persistence.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::QualifyingTarget),
                          static_cast<int>(restored->processState.state));
    TEST_ASSERT_TRUE(
        restored->processState.qualificationValidSinceMillis.has_value());

    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    const auto firstControl =
        controller.evaluate(bridgeAirInput(100U, 25.0, 20.0));
    auto secondControl = bridgeAirInput(1'100U, 25.0, 20.0);
    secondControl
        .previousControlRequestFeedback = PreviousControlRequestFeedback{
        firstControl.controlRequest->identity.sequence,
        PreviousControlRequestFeedback::Disposition::NoIntegratorConstraint};
    TEST_ASSERT_TRUE(
        controller.evaluate(secondControl).integralContributionQuote > 0.0);
    buildQualifierCredit(evaluator);

    TemperatureControlApplicationOrchestrator application(
        persistence, controller, evaluator);
    RunCommandState current = *restored;
    RunRecoveryCoordinator recovery;
    const auto recovered = application.activateRecovery(
        recovery, current, trustedCheckpointTime(700'000U),
        recoveryPlausibility(700'000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(recovered.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_UINT64(700'000U,
                             current.processState.stateEnteredAtMillis);
    TEST_ASSERT_EQUAL_UINT64(700'000U,
                             current.processState.targetReachStartedAtMillis);
    TEST_ASSERT_FALSE(
        current.processState.qualificationValidSinceMillis.has_value());
    TEST_ASSERT_FALSE(current.processState.targetReachWarningIssued);
    TEST_ASSERT_DOUBLE_WITHIN(0.0001, 0.0,
                              controller.state().integralContributionQuote);
    TEST_ASSERT_FALSE(controller.state().lastActiveDirection.has_value());
    TEST_ASSERT_FALSE(controller.state().feedbackWindow.has_value());
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_FALSE(evaluator.state().episodeActive);
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);

    const auto firstAfterRecovery = evaluateAndApplyTargetQualification(
        application, current,
        programTargetQualificationInput(current, 700'100U),
        trustedCheckpointTime(700'100U));
    TEST_ASSERT_TRUE(firstAfterRecovery.status ==
                     TargetQualificationOrchestrationStatus::AppliedPersisted);
    TEST_ASSERT_TRUE(firstAfterRecovery.qualification.progress ==
                     QualificationProgress::InBand);
    TEST_ASSERT_EQUAL_UINT64(
        0U, firstAfterRecovery.qualification.creditedInBandMillis);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::QualifyingTarget),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_TRUE(
        current.processState.qualificationValidSinceMillis.has_value());
    TEST_ASSERT_EQUAL_UINT64(
        700'100U, *current.processState.qualificationValidSinceMillis);
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);
    TEST_ASSERT_TRUE(evaluator.state().episodeActive);
}

void test_fallback_qualifying_recovery_rebases_through_common_helper() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{1U});
    static_cast<void>(seed.loadAndInitialize());
    const auto seeded = persistedQualifyingTargetRun(seed, 1276U, false);
    TEST_ASSERT_TRUE(
        seeded.processState.qualificationValidSinceMillis.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(seeded, trustedCheckpointTime(60'100U))
                .status));

    const auto currentReference =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    store.backing().injectCorruption(
        slotKey(currentReference.slot == 0U ? "rc0" : "rc1"),
        "damaged-qualifying-current");
    store.restart();

    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{1U});
    const auto loaded = persistence.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::QualifyingTarget),
                          static_cast<int>(restored->processState.state));
    TEST_ASSERT_TRUE(
        restored->processState.qualificationValidSinceMillis.has_value());

    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        persistence, controller, evaluator);
    RunRecoveryCoordinator recovery;
    RunCommandState current = *restored;
    const auto recovered = application.activateRecovery(
        recovery, current, trustedCheckpointTime(80'000U),
        recoveryPlausibility(80'000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(recovered.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::QualifyingTarget),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_TRUE(
        current.processState.qualificationValidSinceMillis.has_value());
}

void test_loaded_recovery_rebase_preserves_reaching_preheating_and_fermenting() {
    assertLoadedRecoveryPreservesPhase(readyActiveRunWithSensorSelection,
                                       ProcessState::ReachingTarget, 1277U);
    assertLoadedRecoveryPreservesPhase(persistedPreheatingRun,
                                       ProcessState::Preheating, 1278U);
    assertLoadedRecoveryPreservesPhase(persistedFermentingRun,
                                       ProcessState::Fermenting, 1279U);
}

void test_resolve_recovery_outcome_waiting_assume_still_valid_resumes() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(persistedWaitingForProductRun(seed, 1006U));

    store.restart();
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated =
        coordinator.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U));
    RunCommandState current = activated.resultingState;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::RecoveryEvaluation),
                          static_cast<int>(current.processState.state));

    const ResolveRecoveryUncertaintyRequest request{
        1007U, current.runRevision, current.recoveryEpisodeRevision,
        RecoveryUncertaintyDecision::AssumeStillValid};
    const auto result = coordinator.resolveRecoveryOutcome(
        current, request, trustedCheckpointTime(700100U),
        recoveryPlausibility(700100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_TRUE(current.priorBootPhaseElapsed.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::WaitingForProduct),
        static_cast<int>(current.priorBootPhaseElapsed->taggedState));
    TEST_ASSERT_TRUE(current.pendingRecoveryAnchor.has_value());
}

void test_resolve_recovery_outcome_rejects_gate_as_no_active_run() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(persistedWaitingForProductRun(seed, 1018U));
    store.restart();

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated =
        coordinator.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U));
    RunCommandState current = activated.resultingState;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::RecoveryEvaluation),
                          static_cast<int>(current.processState.state));

    const auto writesBeforeStale = store.writeCount();
    const ResolveRecoveryUncertaintyRequest staleRequest{
        1019U, current.runRevision, current.recoveryEpisodeRevision - 1U,
        RecoveryUncertaintyDecision::AssumeStillValid};
    const auto stale = coordinator.resolveRecoveryOutcome(
        current, staleRequest, trustedCheckpointTime(700100U),
        recoveryPlausibility(700100U, false));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::StaleDecision),
        static_cast<int>(stale.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeStale),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::RecoveryEvaluation),
                          static_cast<int>(current.processState.state));

    const ResolveRecoveryUncertaintyRequest request{
        1020U, current.runRevision, current.recoveryEpisodeRevision,
        RecoveryUncertaintyDecision::AssumeStillValid};
    const auto rejected = coordinator.resolveRecoveryOutcome(
        current, request, trustedCheckpointTime(700100U),
        recoveryPlausibility(700100U, false));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(rejected.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_FALSE(current.pendingRecoveryAnchor.has_value());
    TEST_ASSERT_FALSE(current.activeProgramRun.has_value());

    const auto duplicate = coordinator.resolveRecoveryOutcome(
        current, request, trustedCheckpointTime(700200U),
        recoveryPlausibility(700200U, false));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(duplicate.status));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto rebooted = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(rebooted.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Standby),
        static_cast<int>(rebooted.snapshot->processState.state));
}

void test_waiting_definitely_expired_tombstones_before_sensor_gate() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedWaitingForProductRun(seed, 1021U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(2400300U))
                .status));

    store.restart();
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto outcome = coordinator.activateLoadedRun(
        *restored, trustedCheckpointTime(2500000U),
        recoveryPlausibility(2500000U, false));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Standby),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_FALSE(outcome.resultingState.activeProgramRun.has_value());

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(afterBoot.loadAndInitialize().status));
}

void test_resolve_recovery_outcome_waiting_threshold_crossed_tombstones() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(persistedWaitingForProductRun(seed, 1008U));
    store.restart();
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated =
        coordinator.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U));
    RunCommandState current = activated.resultingState;
    const ResolveRecoveryUncertaintyRequest request{
        1009U, current.runRevision, current.recoveryEpisodeRevision,
        RecoveryUncertaintyDecision::AssumeThresholdCrossed};
    const auto result = coordinator.resolveRecoveryOutcome(
        current, request, trustedCheckpointTime(700100U),
        recoveryPlausibility(700100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_FALSE(current.activeProgramRun.has_value());
    TEST_ASSERT_FALSE(current.pendingRecoveryAnchor.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(coordinator.state()));
}

void test_resolve_recovery_outcome_fermenting_bounds_gate_and_completion() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(seed, 1010U);
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, transition,
                                                trustedCheckpointTime(600300U))
                             .status));

    store.restart();
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated =
        coordinator.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U));
    RunCommandState current = activated.resultingState;
    const ResolveRecoveryUncertaintyRequest rejectedRequest{
        1011U, current.runRevision, current.recoveryEpisodeRevision,
        RecoveryUncertaintyDecision::AssumeThresholdCrossed};
    const auto rejected = coordinator.resolveRecoveryOutcome(
        current, rejectedRequest, trustedCheckpointTime(700100U),
        recoveryPlausibility(700100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotAllowedInState),
        static_cast<int>(rejected.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(current.processState.state));

    current.priorBootPhaseElapsed->elapsed.upperBoundSeconds = 7201U;
    const ResolveRecoveryUncertaintyRequest acceptedRequest{
        1012U, current.runRevision, current.recoveryEpisodeRevision,
        RecoveryUncertaintyDecision::AssumeThresholdCrossed};
    const auto accepted = coordinator.resolveRecoveryOutcome(
        current, acceptedRequest, trustedCheckpointTime(700200U),
        recoveryPlausibility(700200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(accepted.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Completed),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_FALSE(current.pendingRecoveryAnchor.has_value());
    TEST_ASSERT_FALSE(current.priorBootPhaseElapsed.has_value());
    TEST_ASSERT_EQUAL_UINT32(1U, accepted.messageCount);
}

void test_resolve_recovery_outcome_cool_holding_bounds_gate_completes_hold() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(persistedCoolHoldingRun(seed, 1014U));
    store.restart();
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated = coordinator.activateLoadedRun(
        *restored, trustedCheckpointTime(8000000U),
        recoveryPlausibility(8000000U));
    RunCommandState current = activated.resultingState;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::CoolHolding),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_TRUE(current.priorBootPhaseElapsed.has_value());
    const ResolveRecoveryUncertaintyRequest request{
        1015U, current.runRevision, current.recoveryEpisodeRevision,
        RecoveryUncertaintyDecision::AssumeThresholdCrossed};
    const auto rejected = coordinator.resolveRecoveryOutcome(
        current, request, trustedCheckpointTime(8000100U),
        recoveryPlausibility(8000100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotAllowedInState),
        static_cast<int>(rejected.status));

    current.priorBootPhaseElapsed->elapsed.upperBoundSeconds = 1801U;
    const auto accepted = coordinator.resolveRecoveryOutcome(
        current, request, trustedCheckpointTime(8000200U),
        recoveryPlausibility(8000200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(accepted.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Completed),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_UINT32(1U, accepted.messageCount);
}

RunCommandState readyActiveManualRunWithSensorSelection(
    RunPersistenceCoordinator& coordinator, CommandId startId);

void test_activate_loaded_completed_run_refreshes_boot_time_without_transition() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveManualRunWithSensorSelection(coordinator, 1013U);
    state.processState.state = ProcessState::ManualHolding;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 0U;
    const auto transition = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto outcome = afterBoot.activateLoadedRun(
        *restored, trustedCheckpointTime(500U), recoveryPlausibility(500U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Completed),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT64(
        500U, outcome.resultingState.processState.stateEnteredAtMillis);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceDurability::Unchanged),
        static_cast<int>(outcome.persistenceResult.durability));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(afterBoot.state()));
}

void test_activate_r1_eligible_requires_loaded_active_run() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState current;
    const auto writesBefore = store.writeCount();

    const auto result =
        coordinator.activateR1EligibleRun(current, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Boot),
                          static_cast<int>(current.processState.state));
}

void test_activate_r1_eligible_terminal_branches_are_ram_only() {
    SequencedWriteStore faultStore;
    RunPersistenceCoordinator faultSeed(
        faultStore, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(faultSeed.loadAndInitialize());
    auto faultState = persistedPreheatingRun(faultSeed, 2001U);
    const auto faultTransition =
        propose(faultState.processState, ProcessState::Fault,
                TransitionReason::CriticalFault, 200U);
    TEST_ASSERT_TRUE(faultTransition.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(faultSeed
                             .persistTransition(faultState, faultTransition,
                                                trustedCheckpointTime(200U))
                             .status));

    faultStore.restart();
    RunPersistenceCoordinator faultCoordinator(
        faultStore, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto faultLoaded = faultCoordinator.loadAndInitialize();
    auto faultRestored = restoreRunPersistenceSnapshot(*faultLoaded.snapshot);
    TEST_ASSERT_TRUE(faultRestored.has_value());
    const auto faultTransitionSequence =
        faultRestored->processState.transitionSequence;
    const auto faultWritesBefore = faultStore.writeCount();
    const auto faultResult = faultCoordinator.activateR1EligibleRun(
        *faultRestored, trustedCheckpointTime(500U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(faultResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::RamApply),
                          static_cast<int>(faultResult.step));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Unchanged),
                          static_cast<int>(faultResult.durability));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(faultWritesBefore),
                           static_cast<unsigned>(faultStore.writeCount()));
    TEST_ASSERT_EQUAL_UINT32(faultTransitionSequence,
                             faultRestored->processState.transitionSequence);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fault),
                          static_cast<int>(faultRestored->processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(faultCoordinator.state()));

    SequencedWriteStore completedStore;
    RunPersistenceCoordinator completedSeed(completedStore,
                                            device_platform::StorageEpoch(1U),
                                            RunCheckpointSchedule{});
    static_cast<void>(completedSeed.loadAndInitialize());
    auto completedState =
        readyActiveManualRunWithSensorSelection(completedSeed, 2002U);
    completedState.processState.state = ProcessState::ManualHolding;
    completedState.processState.stateEnteredAtMillis = 100U;
    completedState.processState.targetReachStartedAtMillis = 0U;
    const auto completedTransition = decideProcessTransition(
        completedState.processState, &*completedState.processRunSnapshot,
        ProcessSignals{},
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_TRUE(completedTransition.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(completedSeed
                             .persistTransition(completedState,
                                                completedTransition,
                                                trustedCheckpointTime(200U))
                             .status));

    completedStore.restart();
    RunPersistenceCoordinator completedCoordinator(
        completedStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    const auto completedLoaded = completedCoordinator.loadAndInitialize();
    auto completedRestored =
        restoreRunPersistenceSnapshot(*completedLoaded.snapshot);
    TEST_ASSERT_TRUE(completedRestored.has_value());
    const auto completedTransitionSequence =
        completedRestored->processState.transitionSequence;
    const auto completedWritesBefore = completedStore.writeCount();
    const auto completedResult = completedCoordinator.activateR1EligibleRun(
        *completedRestored, trustedCheckpointTime(500U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(completedResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::RamApply),
                          static_cast<int>(completedResult.step));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Unchanged),
                          static_cast<int>(completedResult.durability));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(completedWritesBefore),
                           static_cast<unsigned>(completedStore.writeCount()));
    TEST_ASSERT_EQUAL_UINT64(
        500U, completedRestored->processState.stateEnteredAtMillis);
    TEST_ASSERT_EQUAL_UINT32(
        completedTransitionSequence,
        completedRestored->processState.transitionSequence);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Completed),
        static_cast<int>(completedRestored->processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(completedCoordinator.state()));
}

void test_activate_r1_eligible_resumes_preheating_cooling_and_manual_holding() {
    const std::array<ProcessState, 3> expectedStates{
        ProcessState::Preheating, ProcessState::Cooling,
        ProcessState::ManualHolding};

    for (std::size_t phase = 0U; phase < expectedStates.size(); ++phase) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());

        RunCommandState state;
        if (phase == 0U) {
            state = persistedPreheatingRun(seed, 2010U + phase);
        } else if (phase == 1U) {
            state = persistedCoolingRun(seed, 2010U + phase);
        } else {
            state =
                readyActiveManualRunWithSensorSelection(seed, 2010U + phase);
            TargetQualificationEvaluator evaluator;
            TemperatureController controller({}, {});
            TemperatureControlApplicationOrchestrator application(
                seed, controller, evaluator);
            const auto tracking = evaluateAndApplyTargetQualification(
                application, state, manualQualificationInput(state, 100U),
                trustedCheckpointTime(100U));
            TEST_ASSERT_TRUE(
                tracking.status ==
                TargetQualificationOrchestrationStatus::AppliedPersisted);
            const auto complete = evaluateAndApplyTargetQualification(
                application, state, manualQualificationInput(state, 600'100U),
                trustedCheckpointTime(600'100U));
            TEST_ASSERT_TRUE(
                complete.status ==
                TargetQualificationOrchestrationStatus::AppliedPersisted);
            TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ManualHolding),
                                  static_cast<int>(state.processState.state));
        }

        store.restart();
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        TEST_ASSERT_EQUAL_INT(static_cast<int>(expectedStates[phase]),
                              static_cast<int>(restored->processState.state));
        const auto oldTransitionSequence =
            restored->processState.transitionSequence;
        const auto oldCurrent =
            RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
        const auto oldObservedRunSeconds =
            restored->runProgress.observedRunSeconds;
        const auto hadWeightedProgress =
            restored->runProgress.weightedProgress.has_value();
        const auto writesBefore = store.writeCount();
        const auto live = recoveryPlausibility(700'000U);

        const auto result = coordinator.activateR1EligibleRun(
            *restored, trustedCheckpointTime(700'000U), &live);

        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_INT(static_cast<int>(expectedStates[phase]),
                              static_cast<int>(restored->processState.state));
        TEST_ASSERT_EQUAL_UINT64(700'000U,
                                 restored->processState.stateEnteredAtMillis);
        TEST_ASSERT_EQUAL_UINT32(oldTransitionSequence,
                                 restored->processState.transitionSequence);
        TEST_ASSERT_FALSE(restored->pendingRecoveryAnchor.has_value());
        TEST_ASSERT_FALSE(
            restored->recoveryBootAnchorMonotonicMillis.has_value());
        TEST_ASSERT_FALSE(restored->lastRecoveryEpisodeEvidence.has_value());
        TEST_ASSERT_EQUAL_UINT32(0U, restored->recoveryEpisodeRevision);
        TEST_ASSERT_FALSE(restored->recoveryTemperatureEvidence.lastKnown.air
                              .filteredCelsius.has_value());
        TEST_ASSERT_FALSE(restored->recoveryTemperatureEvidence.lastKnown
                              .product.filteredCelsius.has_value());
        TEST_ASSERT_FALSE(restored->recoveryTemperatureEvidence.lastKnown
                              .cooling.filteredCelsius.has_value());
        TEST_ASSERT_EQUAL_UINT32(oldObservedRunSeconds,
                                 restored->runProgress.observedRunSeconds);
        TEST_ASSERT_EQUAL(hadWeightedProgress,
                          restored->runProgress.weightedProgress.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(SensorPeltierPermission::Allowed),
            static_cast<int>(restored->sensorSelectionRuntime.permission));
        TEST_ASSERT_TRUE(store.writeCount() > writesBefore);

        const auto fallback =
            RunPersistenceCoordinatorTestAccess::fallbackReferenceOptional(
                coordinator);
        TEST_ASSERT_TRUE(fallback.has_value());
        TEST_ASSERT_EQUAL_UINT(oldCurrent.slot, fallback->slot);
        TEST_ASSERT_EQUAL_UINT64(oldCurrent.checkpointRevision,
                                 fallback->checkpointRevision);

        store.restart();
        RunPersistenceCoordinator rebooted(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto rebootedLoad = rebooted.loadAndInitialize();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::Current),
            static_cast<int>(rebootedLoad.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(expectedStates[phase]),
            static_cast<int>(rebootedLoad.snapshot->processState.state));
        TEST_ASSERT_EQUAL_UINT64(
            700'000U, rebootedLoad.snapshot->processState.stateEnteredAtMillis);
    }
}

void test_manual_timed_restore_resume_uses_fail_closed_sensor_gate() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    const auto seeded =
        readyActiveManualTimedRunWithSensorSelection(seed, 2152U, false);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(seeded.sensorSelectionRuntime.permission));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_TRUE(restored->activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProgramSourceKind::ManualTimed),
        static_cast<int>(restored->activeProgramRun->snapshot().sourceKind));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(restored->sensorSelectionRuntime.permission));

    auto current = *restored;
    const auto invalidProduct = recoveryPlausibility(700'000U, false);
    const auto blocked = afterBoot.activateR1EligibleRun(
        current, trustedCheckpointTime(700'000U), &invalidProduct);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(blocked.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(afterBoot.state()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(current.sensorSelectionRuntime.permission));

    const auto freshProduct = recoveryPlausibility(700'100U, true);
    const auto resumed = afterBoot.activateR1EligibleRun(
        current, trustedCheckpointTime(700'100U), &freshProduct);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(resumed.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(afterBoot.state()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Allowed),
        static_cast<int>(current.sensorSelectionRuntime.permission));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Product),
                          static_cast<int>(*current.activeRunSensorMode));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProgramSourceKind::ManualTimed),
        static_cast<int>(current.activeProgramRun->snapshot().sourceKind));
}

void test_activate_r1_eligible_rejects_other_phases_and_missing_sensor_context() {
    SequencedWriteStore otherPhaseStore;
    RunPersistenceCoordinator otherPhaseSeed(otherPhaseStore,
                                             device_platform::StorageEpoch(1U),
                                             RunCheckpointSchedule{});
    static_cast<void>(otherPhaseSeed.loadAndInitialize());
    static_cast<void>(persistedFermentingRun(otherPhaseSeed, 2020U));
    otherPhaseStore.restart();
    RunPersistenceCoordinator otherPhaseCoordinator(
        otherPhaseStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    const auto otherLoaded = otherPhaseCoordinator.loadAndInitialize();
    auto otherRestored = restoreRunPersistenceSnapshot(*otherLoaded.snapshot);
    TEST_ASSERT_TRUE(otherRestored.has_value());
    const auto otherTransitionSequence =
        otherRestored->processState.transitionSequence;
    const auto otherWritesBefore = otherPhaseStore.writeCount();
    const auto otherLive = recoveryPlausibility(700'000U);
    const auto otherResult = otherPhaseCoordinator.activateR1EligibleRun(
        *otherRestored, trustedCheckpointTime(700'000U), &otherLive);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(otherResult.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(otherWritesBefore),
                           static_cast<unsigned>(otherPhaseStore.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(otherRestored->processState.state));
    TEST_ASSERT_EQUAL_UINT32(otherTransitionSequence,
                             otherRestored->processState.transitionSequence);

    SequencedWriteStore sensorStore;
    RunPersistenceCoordinator sensorSeed(sensorStore,
                                         device_platform::StorageEpoch(1U),
                                         RunCheckpointSchedule{});
    static_cast<void>(sensorSeed.loadAndInitialize());
    static_cast<void>(persistedPreheatingRun(sensorSeed, 2021U));
    sensorStore.restart();
    RunPersistenceCoordinator sensorCoordinator(
        sensorStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    const auto sensorLoaded = sensorCoordinator.loadAndInitialize();
    auto sensorRestored = restoreRunPersistenceSnapshot(*sensorLoaded.snapshot);
    TEST_ASSERT_TRUE(sensorRestored.has_value());
    const auto sensorTransitionSequence =
        sensorRestored->processState.transitionSequence;
    const auto sensorEnteredAt =
        sensorRestored->processState.stateEnteredAtMillis;
    const auto sensorRuntime = sensorRestored->sensorSelectionRuntime;
    const auto sensorWritesBefore = sensorStore.writeCount();

    const auto withoutContext = sensorCoordinator.activateR1EligibleRun(
        *sensorRestored, trustedCheckpointTime(700'000U), nullptr);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(withoutContext.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(sensorWritesBefore),
                           static_cast<unsigned>(sensorStore.writeCount()));
    TEST_ASSERT_EQUAL_UINT64(sensorEnteredAt,
                             sensorRestored->processState.stateEnteredAtMillis);
    TEST_ASSERT_EQUAL_UINT32(sensorTransitionSequence,
                             sensorRestored->processState.transitionSequence);
    TEST_ASSERT_TRUE(sensorRuntime == sensorRestored->sensorSelectionRuntime);

    auto blockedEvidence = recoveryPlausibility(700'000U, false);
    blockedEvidence.air.quality = device_platform::SensorQuality::Failed;
    blockedEvidence.air.filteredCelsius.reset();
    blockedEvidence.cooling.quality = device_platform::SensorQuality::Failed;
    blockedEvidence.cooling.filteredCelsius.reset();
    const auto blocked = sensorCoordinator.activateR1EligibleRun(
        *sensorRestored, trustedCheckpointTime(700'000U), &blockedEvidence);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(blocked.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(sensorWritesBefore),
                           static_cast<unsigned>(sensorStore.writeCount()));
    TEST_ASSERT_EQUAL_UINT64(sensorEnteredAt,
                             sensorRestored->processState.stateEnteredAtMillis);
    TEST_ASSERT_EQUAL_UINT32(sensorTransitionSequence,
                             sensorRestored->processState.transitionSequence);
    TEST_ASSERT_TRUE(sensorRuntime == sensorRestored->sensorSelectionRuntime);
}

void test_activate_r1_eligible_write_failure_leaves_current_unchanged() {
    using Fault = SequencedWriteStore::WriteFault;
    for (const auto writeOffset : {1U, 2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(persistedPreheatingRun(seed, 2030U + writeOffset));

        store.restart();
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        const auto oldEnteredAt = restored->processState.stateEnteredAtMillis;
        const auto oldTransitionSequence =
            restored->processState.transitionSequence;
        const auto oldRuntime = restored->sensorSelectionRuntime;
        const auto writesBefore = store.writeCount();
        store.faultAt(writeOffset, Fault::FailBeforeBegin);
        const auto live = recoveryPlausibility(700'000U);

        const auto result = coordinator.activateR1EligibleRun(
            *restored, trustedCheckpointTime(700'000U), &live);

        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_UINT(
            static_cast<unsigned>(writeOffset),
            static_cast<unsigned>(store.writeCount() - writesBefore));
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Preheating),
                              static_cast<int>(restored->processState.state));
        TEST_ASSERT_EQUAL_UINT64(oldEnteredAt,
                                 restored->processState.stateEnteredAtMillis);
        TEST_ASSERT_EQUAL_UINT32(oldTransitionSequence,
                                 restored->processState.transitionSequence);
        TEST_ASSERT_TRUE(oldRuntime == restored->sensorSelectionRuntime);
    }
}

void test_activate_r1_eligible_clean_failure_can_retry_but_indeterminate_cannot() {
    using Fault = SequencedWriteStore::WriteFault;

    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(persistedPreheatingRun(seed, 2040U));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        const auto oldEnteredAt = restored->processState.stateEnteredAtMillis;
        const auto live = recoveryPlausibility(700'000U);
        store.faultAt(1U, Fault::FailBeforeBegin);

        const auto failed = coordinator.activateR1EligibleRun(
            *restored, trustedCheckpointTime(700'000U), &live);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(failed.status));
        TEST_ASSERT_EQUAL_UINT64(oldEnteredAt,
                                 restored->processState.stateEnteredAtMillis);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
            static_cast<int>(failed.coordinatorState));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Unchanged),
            static_cast<int>(failed.durability));

        store.clearFaults();
        const auto retried = coordinator.activateR1EligibleRun(
            *restored, trustedCheckpointTime(700'000U), &live);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(retried.status));
        TEST_ASSERT_EQUAL_UINT64(700'000U,
                                 restored->processState.stateEnteredAtMillis);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::Ready),
            static_cast<int>(coordinator.state()));
    }

    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(persistedPreheatingRun(seed, 2041U));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        const auto oldEnteredAt = restored->processState.stateEnteredAtMillis;
        const auto live = recoveryPlausibility(700'000U);
        store.unknownWithoutCommitAt(1U);
        store.readFaultAt(1U, SequencedWriteStore::ReadFault::ReadError);

        const auto failed = coordinator.activateR1EligibleRun(
            *restored, trustedCheckpointTime(700'000U), &live);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceResultStatus::PersistenceIndeterminate),
            static_cast<int>(failed.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_UINT64(oldEnteredAt,
                                 restored->processState.stateEnteredAtMillis);
        const auto writesAfterFailure = store.writeCount();

        const auto retry = coordinator.activateR1EligibleRun(
            *restored, trustedCheckpointTime(700'000U), &live);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Blocked),
            static_cast<int>(retry.status));
        TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesAfterFailure),
                               static_cast<unsigned>(store.writeCount()));
        TEST_ASSERT_EQUAL_UINT64(oldEnteredAt,
                                 restored->processState.stateEnteredAtMillis);
    }
}

void test_inner_snapshot_decode_failure_is_not_installed_or_reused() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    const auto expectedState = persistedPreheatingRun(seed, 2050U);
    const auto currentReference =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    const auto currentKey =
        currentReference.slot == 0U ? slotKey("rc0") : slotKey("rc1");
    const auto originalRead = store.read(currentKey, 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(originalRead.status));

    const auto originalEnvelope =
        device_platform::decodeEnvelope(originalRead.value);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeDecodeStatus::Success),
        static_cast<int>(originalEnvelope.status));
    TEST_ASSERT_TRUE(originalEnvelope.envelope.has_value());
    TEST_ASSERT_EQUAL_UINT32(7U,
                             originalEnvelope.envelope->recordTypeId.value());
    TEST_ASSERT_EQUAL_UINT32(kCurrentRunPersistenceSchema,
                             originalEnvelope.envelope->schemaVersion);
    TEST_ASSERT_EQUAL_UINT64(1U,
                             originalEnvelope.envelope->storageEpoch.value());
    TEST_ASSERT_TRUE(originalEnvelope.envelope->payload.size() > 1U);

    auto innerFailureEnvelope = *originalEnvelope.envelope;
    innerFailureEnvelope.payload.pop_back();
    std::string innerFailureRecord;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeEncodeStatus::Success),
        static_cast<int>(device_platform::encodeEnvelope(
            innerFailureEnvelope, innerFailureRecord, 8240U)));
    const auto reencodedEnvelope =
        device_platform::decodeEnvelope(innerFailureRecord);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::EnvelopeDecodeStatus::Success),
        static_cast<int>(reencodedEnvelope.status));
    TEST_ASSERT_TRUE(reencodedEnvelope.envelope.has_value());

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(
            store.backing().write(currentKey, innerFailureRecord)));
    store.restart();

    RunPersistenceCoordinator failedLoad(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto failed = failedLoad.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NotReconstructible),
        static_cast<int>(failed.status));
    TEST_ASSERT_FALSE(failed.snapshot.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(failedLoad.state()));
    TEST_ASSERT_FALSE(RunPersistenceCoordinatorTestAccess::slotLoaded(
        failedLoad, currentReference.slot));
    TEST_ASSERT_FALSE(RunPersistenceCoordinatorTestAccess::slotLoaded(
        failedLoad, 1U - currentReference.slot));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(
            store.backing().write(currentKey, originalRead.value)));
    store.restart();

    RunPersistenceCoordinator validLoad(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto valid = validLoad.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(valid.status));
    TEST_ASSERT_TRUE(valid.snapshot.has_value());
    TEST_ASSERT_EQUAL_STRING(expectedState.activeRunId.c_str(),
                             valid.snapshot->activeRunId.c_str());
    TEST_ASSERT_TRUE(RunPersistenceCoordinatorTestAccess::slotLoaded(
        validLoad, currentReference.slot));
}

void test_apply_live_recovery_evidence_requires_a_value_to_latch() {
    RunCommandState state;
    state.processState.state = ProcessState::RecoveryEvaluation;
    state.pendingRecoveryAnchor = PendingRecoveryAnchor{};
    state.lastRecoveryEpisodeEvidence = RecoveryEpisodeEvidence{};

    auto plausibility = recoveryPlausibility(100U);
    plausibility.air.filteredCelsius.reset();
    applyLiveRecoveryEvidence(state, plausibility);
    TEST_ASSERT_FALSE(
        state.lastRecoveryEpisodeEvidence->firstAfterRestart.air.has_value());
    TEST_ASSERT_TRUE(state.lastRecoveryEpisodeEvidence->firstAfterRestart
                         .product.has_value());

    plausibility.air.filteredCelsius = 20.5;
    applyLiveRecoveryEvidence(state, plausibility);
    TEST_ASSERT_TRUE(
        state.lastRecoveryEpisodeEvidence->firstAfterRestart.air.has_value());
    TEST_ASSERT_EQUAL_DOUBLE(
        20.5, *state.lastRecoveryEpisodeEvidence->firstAfterRestart.air
                   ->filteredCelsius);
}

void test_activate_loaded_run_rejects_untrusted_fermenting_write() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 1001U);

    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(TransitionReason::QualificationTrackingStarted),
        static_cast<int>(transition.reason));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));

    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(TransitionReason::TargetQualified),
                          static_cast<int>(transition.reason));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(600300U))
                             .status));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());

    const auto live = recoveryPlausibility(700000U);
    const auto writesBefore = store.writeCount();
    const auto outcome = afterBoot.activateLoadedRun(
        *restored, RunCheckpointTime{700000U, std::nullopt}, live);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(afterBoot.state()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Fermenting),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_FALSE(outcome.resultingState.pendingRecoveryAnchor.has_value());
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

void test_run_recovery_coordinator_delegates_loaded_activation() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(seed, 1020U);

    store.restart();
    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = persistence.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());

    RunCommandState current = *restored;
    RunRecoveryCoordinator recovery;
    const auto result =
        recovery.activate(persistence, current, trustedCheckpointTime(700000U),
                          recoveryPlausibility(700000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(persistence.state()));
}

void test_live_fermenting_transition_folds_observed_time_once() {
    using Fault = SequencedWriteStore::WriteFault;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 1030U);
    state.processState.state = ProcessState::Fermenting;
    state.processState.stateEnteredAtMillis = 1000U;
    state.runProgress.observedRunSeconds = 7U;

    const auto transition =
        propose(state.processState, ProcessState::Completed,
                TransitionReason::FermentationCompleted, 5000U);
    TEST_ASSERT_TRUE(transition.proposed());

    store.faultAt(store.writeCount() + 1U, Fault::FailBeforeBegin);
    const auto failed = coordinator.persistTransition(
        state, transition, trustedCheckpointTime(5000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_UINT32(7U, state.runProgress.observedRunSeconds);

    const auto committed = coordinator.persistTransition(
        state, transition, trustedCheckpointTime(5000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Completed),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_UINT32(11U, state.runProgress.observedRunSeconds);

    store.restart();
    RunPersistenceCoordinator restoredPersistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = restoredPersistence.loadAndInitialize();
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    TEST_ASSERT_EQUAL_UINT32(11U,
                             loaded.snapshot->runProgress.observedRunSeconds);
}

void test_real_fermenting_hop_one_folds_only_this_boot_local_seconds() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedFermentingRun(seed, 1031U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(900300U))
                .status));

    store.restart();
    RunPersistenceCoordinator firstBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = firstBoot.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated =
        firstBoot.activateLoadedRun(*restored, trustedCheckpointTime(1000000U),
                                    recoveryPlausibility(1000000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(activated.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Fermenting),
        static_cast<int>(activated.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT32(
        300U, activated.resultingState.runProgress.observedRunSeconds);

    // A persisted Hop-1-only episode is refreshed, not re-entered. It must
    // not fold the old N1 a second time.
    store.restart();
    RunPersistenceCoordinator refreshedBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto refreshedLoaded = refreshedBoot.loadAndInitialize();
    const auto refreshedState =
        restoreRunPersistenceSnapshot(*refreshedLoaded.snapshot);
    TEST_ASSERT_TRUE(refreshedState.has_value());
    const auto refreshed = refreshedBoot.activateLoadedRun(
        *refreshedState, trustedCheckpointTime(1100000U),
        recoveryPlausibility(1100000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(refreshed.persistenceResult.status));
    TEST_ASSERT_EQUAL_UINT32(
        300U, refreshed.resultingState.runProgress.observedRunSeconds);
}

void test_three_real_fermenting_reboots_fold_exactly_n1_plus_n2_plus_n3() {
    SequencedWriteStore store;
    RunPersistenceCoordinator firstSeed(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(firstSeed.loadAndInitialize());
    auto state = persistedFermentingRun(firstSeed, 1032U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(firstSeed
                             .checkpointPeriodic(
                                 state, RunCheckpointTime{900300U, 1700000000})
                             .status));

    // Keep each coordinator alive in the explicit sequence below; the
    // checkpoints are the three concrete N1/N2/N3 fold points.
    store.restart();
    RunPersistenceCoordinator boot1(store, device_platform::StorageEpoch(1U),
                                    RunCheckpointSchedule{});
    const auto loaded1 = boot1.loadAndInitialize();
    const auto restored1 = restoreRunPersistenceSnapshot(*loaded1.snapshot);
    TEST_ASSERT_TRUE(restored1.has_value());
    auto outcome1 = boot1.activateLoadedRun(
        *restored1, RunCheckpointTime{1000000U, 1700000400},
        recoveryPlausibility(1000000U));
    TEST_ASSERT_EQUAL_UINT32(
        300U, outcome1.resultingState.runProgress.observedRunSeconds);
    auto current = outcome1.resultingState;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            boot1
                .checkpointPeriodic(current,
                                    RunCheckpointTime{1350300U, 1700000400})
                .status));

    store.restart();
    RunPersistenceCoordinator boot2(store, device_platform::StorageEpoch(1U),
                                    RunCheckpointSchedule{});
    const auto loaded2 = boot2.loadAndInitialize();
    const auto restored2 = restoreRunPersistenceSnapshot(*loaded2.snapshot);
    TEST_ASSERT_TRUE(restored2.has_value());
    auto outcome2 = boot2.activateLoadedRun(
        *restored2, RunCheckpointTime{1450000U, 1700000850},
        recoveryPlausibility(1450000U));
    TEST_ASSERT_EQUAL_UINT32(
        650U, outcome2.resultingState.runProgress.observedRunSeconds);
    current = outcome2.resultingState;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            boot2
                .checkpointPeriodic(current,
                                    RunCheckpointTime{1800100U, 1700000850})
                .status));

    store.restart();
    RunPersistenceCoordinator boot3(store, device_platform::StorageEpoch(1U),
                                    RunCheckpointSchedule{});
    const auto loaded3 = boot3.loadAndInitialize();
    const auto restored3 = restoreRunPersistenceSnapshot(*loaded3.snapshot);
    TEST_ASSERT_TRUE(restored3.has_value());
    const auto outcome3 = boot3.activateLoadedRun(
        *restored3, RunCheckpointTime{1900000U, 1700001400},
        recoveryPlausibility(1900000U));
    TEST_ASSERT_EQUAL_UINT32(
        1000U, outcome3.resultingState.runProgress.observedRunSeconds);
}

void test_hop_one_waiting_utc_reevaluation_has_single_gate_and_tombstone_rules() {
    // Same-boot definite expiry: no Gate-A context is required.
    SequencedWriteStore expiredStore;
    RunPersistenceCoordinator expiredSeed(expiredStore,
                                          device_platform::StorageEpoch(1U),
                                          RunCheckpointSchedule{});
    static_cast<void>(expiredSeed.loadAndInitialize());
    static_cast<void>(persistedWaitingWithUtcCheckpoint(expiredSeed, 1033U));
    expiredStore.restart();
    RunPersistenceCoordinator expiredBoot(expiredStore,
                                          device_platform::StorageEpoch(1U),
                                          RunCheckpointSchedule{});
    const auto expiredLoaded = expiredBoot.loadAndInitialize();
    const auto expiredRestored =
        restoreRunPersistenceSnapshot(*expiredLoaded.snapshot);
    TEST_ASSERT_TRUE(expiredRestored.has_value());
    const auto expiredActivation = expiredBoot.activateLoadedRun(
        *expiredRestored, RunCheckpointTime{1000000U, std::nullopt},
        recoveryPlausibility(1000000U));
    RunCommandState expiredCurrent = expiredActivation.resultingState;
    TEST_ASSERT_TRUE(expiredCurrent.pendingRecoveryAnchor.has_value());
    expiredCurrent.pendingRecoveryAnchor->accumulatedBeforeEpisode =
        PriorBootPhaseElapsed{1800U, 1800U};
    const auto writesBeforeExpiry = expiredStore.writeCount();
    const auto expired =
        RunRecoveryCoordinator(expiredBoot)
            .reevaluateRecoveryTime(expiredCurrent,
                                    trustedCheckpointTime(1000100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(expired.status));
    TEST_ASSERT_TRUE(expiredStore.writeCount() > writesBeforeExpiry);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(expiredCurrent.processState.state));
    TEST_ASSERT_FALSE(expiredCurrent.activeProgramRun.has_value());
    TEST_ASSERT_FALSE(
        RunPersistenceCoordinatorTestAccess::fallbackReferenceOptional(
            expiredBoot)
            .has_value());

    // Same-boot valid result: no-context remains fail-closed; fresh context
    // alone enables the existing Gate-A resume path.
    SequencedWriteStore validStore;
    RunPersistenceCoordinator validSeed(
        validStore, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(validSeed.loadAndInitialize());
    static_cast<void>(persistedWaitingWithUtcCheckpoint(validSeed, 1034U));
    validStore.restart();
    RunPersistenceCoordinator validBoot(
        validStore, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto validLoaded = validBoot.loadAndInitialize();
    const auto validRestored =
        restoreRunPersistenceSnapshot(*validLoaded.snapshot);
    TEST_ASSERT_TRUE(validRestored.has_value());
    const auto validActivation = validBoot.activateLoadedRun(
        *validRestored, RunCheckpointTime{1000000U, std::nullopt},
        recoveryPlausibility(1000000U));
    RunCommandState validCurrent = validActivation.resultingState;
    const auto revisionBefore = validCurrent.runRevision;
    const auto writesBeforeNoContext = validStore.writeCount();
    auto validRecovery = RunRecoveryCoordinator(validBoot);
    const auto noContext = validRecovery.reevaluateRecoveryTime(
        validCurrent, RunCheckpointTime{1000100U, 1700000500});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotAllowedInState),
        static_cast<int>(noContext.status));
    TEST_ASSERT_EQUAL_UINT32(revisionBefore, validCurrent.runRevision);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeNoContext),
                           static_cast<unsigned>(validStore.writeCount()));
    const auto resumed = validRecovery.reevaluateRecoveryTime(
        validCurrent, RunCheckpointTime{1000100U, 1700000500},
        recoveryPlausibility(1000100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(resumed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::WaitingForProduct),
                          static_cast<int>(validCurrent.processState.state));
    TEST_ASSERT_FALSE(validCurrent.pendingRecoveryAnchor.has_value());
}

void test_run_recovery_coordinator_reevaluates_resumed_time_without_biological_fold() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(seed, 1021U);
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            seed.persistTransition(state, transition,
                                   RunCheckpointTime{200U, 1700000200})
                .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            seed.persistTransition(state, transition,
                                   RunCheckpointTime{600300U, 1700000600})
                .status));

    store.restart();
    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = persistence.loadAndInitialize();
    auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto writesBefore = store.writeCount();
    const auto activated = persistence.activateLoadedRun(
        *restored, RunCheckpointTime{700000U, std::nullopt},
        recoveryPlausibility(700000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(activated.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Fermenting),
        static_cast<int>(activated.resultingState.processState.state));
    TEST_ASSERT_FALSE(
        activated.resultingState.pendingRecoveryAnchor.has_value());
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

void test_run_recovery_coordinator_books_weighting_atomically_once() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(seed, 1022U);
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    auto beforeEvidence = recoveryPlausibility(600300U);
    state.recoveryTemperatureEvidence.lastKnown.air = {
        beforeEvidence.air.filteredCelsius, beforeEvidence.air.quality};
    state.recoveryTemperatureEvidence.lastKnown.product = {
        beforeEvidence.product.filteredCelsius, beforeEvidence.product.quality};
    state.recoveryTemperatureEvidence.lastKnown.cooling = {
        beforeEvidence.cooling.filteredCelsius, beforeEvidence.cooling.quality};
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, transition,
                                                trustedCheckpointTime(600300U),
                                                &beforeEvidence)
                             .status));

    store.restart();
    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = persistence.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto activated =
        persistence.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U));
    RunCommandState current = activated.resultingState;
    TEST_ASSERT_TRUE(current.lastRecoveryEpisodeEvidence.has_value());
    TEST_ASSERT_TRUE(current.lastRecoveryEpisodeEvidence
                         ->weightedProgressSegmentId.has_value());
    current.runProgress.observedRunSeconds = 12U;
    current.nominalRecoveryAdjustment =
        NominalRecoveryAdjustmentState{5U, 1U, 5U};
    const auto observedBefore = current.runProgress.observedRunSeconds;
    const auto nominalBefore = *current.nominalRecoveryAdjustment;
    const auto segmentId =
        *current.lastRecoveryEpisodeEvidence->weightedProgressSegmentId;

    RecoveryProgressWeightingInput input;
    input.phase = ProcessState::Fermenting;
    input.outage = RecoveryOutageBounds{200U, 100U};
    input.usableSensorRole = RunSensorMode::Product;
    FixedRecoveryProgressModel model;
    RunRecoveryCoordinator recovery(persistence);
    const auto booked = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        segmentId, trustedCheckpointTime(700100U), input, model);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(booked.status));
    TEST_ASSERT_EQUAL_UINT32(1U, model.calls);
    TEST_ASSERT_EQUAL_UINT32(observedBefore,
                             current.runProgress.observedRunSeconds);
    TEST_ASSERT_TRUE(current.nominalRecoveryAdjustment.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        nominalBefore.cumulativeAppliedSeconds,
        current.nominalRecoveryAdjustment->cumulativeAppliedSeconds);
    TEST_ASSERT_TRUE(current.runProgress.weightedProgress.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WeightedProgressCoverage::Complete),
        static_cast<int>(current.runProgress.weightedProgress->coverage));
    TEST_ASSERT_EQUAL_UINT64(
        10U,
        current.runProgress.weightedProgress->cumulative.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT64(
        20U,
        *current.runProgress.weightedProgress->cumulative.upperBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(segmentId,
                             current.runProgress.weightedProgress->lastApplied
                                 ->lastAppliedSegmentId);

    const auto duplicate = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        segmentId, trustedCheckpointTime(700200U), input, model);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::AlreadyProcessed),
        static_cast<int>(duplicate.status));
    TEST_ASSERT_EQUAL_UINT32(2U, model.calls);

    const UnavailableRecoveryProgressWeightingModel unavailable;
    const auto unavailableResult = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        segmentId, trustedCheckpointTime(700300U), input, unavailable);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(unavailableResult.status));
}

void test_activate_loaded_run_resolved_resume_clears_anchor() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 1002U);

    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, transition,
                                   RunCheckpointTime{200U, 1700000200})
                .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistTransition(state, transition,
                                   RunCheckpointTime{600300U, 1700000600})
                .status));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto outcome = afterBoot.activateLoadedRun(
        *restored, RunCheckpointTime{700000U, 1700000700},
        recoveryPlausibility(700000U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_TRUE(outcome.resultingState.priorBootPhaseElapsed.has_value());
    TEST_ASSERT_TRUE(outcome.resultingState.priorBootPhaseElapsed->elapsed
                         .upperBoundSeconds.has_value());
    TEST_ASSERT_FALSE(outcome.resultingState.pendingRecoveryAnchor.has_value());
    TEST_ASSERT_FALSE(
        outcome.resultingState.recoveryBootAnchorMonotonicMillis.has_value());
}

void test_activate_loaded_run_episode_refreshes_hop_one_anchor() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(
                    state, startDecision(state, 1003U, 100U, preheatProgram()),
                    trustedCheckpointTime(100U))
                .status));

    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::InBand;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(TransitionReason::QualificationTrackingStarted),
        static_cast<int>(transition.reason));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(200U))
                             .status));
    signals.qualificationProgress = QualificationProgress::Complete;
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(TransitionReason::PreheatQualified),
                          static_cast<int>(transition.reason));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistTransition(state, transition,
                                                trustedCheckpointTime(600300U))
                             .status));

    store.restart();
    RunPersistenceCoordinator firstBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto firstLoaded = firstBoot.loadAndInitialize();
    const auto firstRestored =
        restoreRunPersistenceSnapshot(*firstLoaded.snapshot);
    TEST_ASSERT_TRUE(firstRestored.has_value());
    const auto live = recoveryPlausibility(700000U);
    const auto first = firstBoot.activateLoadedRun(
        *firstRestored, RunCheckpointTime{700000U, std::nullopt}, live);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(first.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::RecoveryEvaluation),
        static_cast<int>(first.resultingState.processState.state));
    TEST_ASSERT_TRUE(first.resultingState.pendingRecoveryAnchor.has_value());
    const auto firstRevision = first.resultingState.recoveryEpisodeRevision;
    const auto firstAnchor = *first.resultingState.pendingRecoveryAnchor;

    store.restart();
    RunPersistenceCoordinator secondBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto secondLoaded = secondBoot.loadAndInitialize();
    const auto secondRestored =
        restoreRunPersistenceSnapshot(*secondLoaded.snapshot);
    TEST_ASSERT_TRUE(secondRestored.has_value());
    const auto second = secondBoot.activateLoadedRun(
        *secondRestored, trustedCheckpointTime(800000U),
        recoveryPlausibility(800000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(second.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::RecoveryEvaluation),
        static_cast<int>(second.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT32(firstRevision + 1U,
                             second.resultingState.recoveryEpisodeRevision);
    TEST_ASSERT_TRUE(
        second.resultingState.recoveryBootAnchorMonotonicMillis.has_value());
    TEST_ASSERT_EQUAL_UINT64(
        800000U, *second.resultingState.recoveryBootAnchorMonotonicMillis);
    const auto& secondAnchor = *second.resultingState.pendingRecoveryAnchor;
    TEST_ASSERT_TRUE(equalProcessRuntimeState(
        firstAnchor.originalProcessState, secondAnchor.originalProcessState));
    TEST_ASSERT_EQUAL_UINT64(
        firstAnchor.knownPhaseSecondsAtOriginalCheckpoint,
        secondAnchor.knownPhaseSecondsAtOriginalCheckpoint);
    TEST_ASSERT_EQUAL_UINT64(firstAnchor.knownSecondsSinceOriginalCheckpoint,
                             secondAnchor.knownSecondsSinceOriginalCheckpoint);
}

void test_activate_loaded_run_discards_sensor_gate_rejection_as_no_active_run() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    const auto state = readyActiveRunWithSensorSelection(coordinator, 1004U);
    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    auto invalidEvidence = recoveryPlausibility(700000U, false);
    const auto writesBefore = store.writeCount();

    const auto outcome = afterBoot.activateLoadedRun(
        *restored, trustedCheckpointTime(700000U), invalidEvidence);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Standby),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(afterBoot.state()));
    TEST_ASSERT_TRUE(store.writeCount() > writesBefore);

    store.restart();
    RunPersistenceCoordinator rebooted(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
    const auto rebootedLoad = rebooted.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(rebootedLoad.status));
    TEST_ASSERT_TRUE(rebootedLoad.snapshot.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Standby),
        static_cast<int>(rebootedLoad.snapshot->processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(rebooted.state()));
}

void test_loaded_gate_rejection_keeps_persistence_cutpoint_contract() {
    using Fault = SequencedWriteStore::WriteFault;
    for (const auto offset : {1U, 2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(
            readyActiveRunWithSensorSelection(seed, 1023U + offset));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        store.faultAt(offset, Fault::FailBeforeBegin);
        const auto outcome = coordinator.activateLoadedRun(
            *restored, trustedCheckpointTime(700000U),
            recoveryPlausibility(700000U, false));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(outcome.persistenceResult.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                offset == 1U
                    ? RunPersistenceCoordinatorState::LoadedActiveRun
                    : RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(offset == 1U ? RunPersistenceDurability::Unchanged
                                          : RunPersistenceDurability::Changed),
            static_cast<int>(outcome.persistenceResult.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(ProcessState::ReachingTarget),
            static_cast<int>(outcome.resultingState.processState.state));
    }

    SequencedWriteStore indeterminateStore;
    RunPersistenceCoordinator seed(indeterminateStore,
                                   device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(readyActiveRunWithSensorSelection(seed, 1027U));
    indeterminateStore.restart();
    RunPersistenceCoordinator coordinator(indeterminateStore,
                                          device_platform::StorageEpoch(1U),
                                          RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    indeterminateStore.unknownWithoutCommitAt(1U);
    indeterminateStore.readFaultAt(1U,
                                   SequencedWriteStore::ReadFault::ReadError);
    const auto outcome =
        coordinator.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U, false));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
}

void test_activate_fallback_rejects_non_r1_reaching_target_state() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistCommand(state, startDecision(state, 1005U),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(300100U))
                .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(600200U))
                .status));

    store.backing().injectCorruption(slotKey("rc0"), "damaged-current");
    store.restart();
    RunPersistenceCoordinator recovered(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = recovered.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto writesBefore = store.writeCount();
    const auto outcome = recovered.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(700000U),
        recoveryPlausibility(700000U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

void test_activate_fallback_rejects_non_r1_standby_state() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistCommand(state, startDecision(state, 1016U),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(300200U))
                .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(600200U))
                .status));

    store.backing().injectCorruption(slotKey("rc0"), "damaged-current");
    store.restart();
    RunPersistenceCoordinator recovered(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = recovered.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto writesBefore = store.writeCount();
    const auto outcome = recovered.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(700000U),
        recoveryPlausibility(700000U, false));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::ReachingTarget),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

void test_activate_fallback_rejects_completed_state_without_r1_resume_rule() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveManualRunWithSensorSelection(seed, 1017U);
    state.processState.state = ProcessState::ManualHolding;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 0U;
    const auto completed = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, completed,
                                                trustedCheckpointTime(200U))
                             .status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Completed),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(300200U))
                .status));

    store.backing().injectCorruption(slotKey("rc0"), "damaged-completed");
    store.restart();
    RunPersistenceCoordinator recovered(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = recovered.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto writesBefore = store.writeCount();
    const auto outcome = recovered.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(400U),
        recoveryPlausibility(400U, false));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Completed),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

RunCommandState checkpointCurrentFermenting(
    RunPersistenceCoordinator& coordinator, CommandId startId,
    std::uint32_t liveSeconds, std::int64_t checkpointUtc,
    CompletionMode completionMode = CompletionMode::FinishWithoutCooling,
    std::uint32_t durationMinutes = 120U);
SensorSelectionStateMutation modeChangeMutation(
    const RunCommandState& state, RunSensorMode newMode,
    SensorSelectionDecisionCause cause, std::uint64_t nowMonotonicMillis);

void test_selected_fermenting_fallback_uses_r1_exact_time_core() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{1U});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(
        checkpointCurrentFermenting(seed, 1290U, 120U, 1'700'000'120LL));
    const auto currentReference =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    store.backing().injectCorruption(
        slotKey(currentReference.slot == 0U ? "rc0" : "rc1"),
        "damaged-r1-current");
    store.restart();

    RunPersistenceCoordinator recovered(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{1U});
    const auto loaded = recovered.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(restored->processState.state));
    TEST_ASSERT_EQUAL_UINT32(
        120U, *restored->processRunSnapshot->fermentationDurationMinutes);
    const auto writesBefore = store.writeCount();
    const auto waiting = recovered.activateFallbackRecoveredRun(
        *restored, RunCheckpointTime{130'000U, std::nullopt},
        recoveryPlausibility(130'000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(waiting.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    const auto outcome = recovered.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(130'000U),
        recoveryPlausibility(130'000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_FALSE(outcome.resultingState.activeProgramRun.has_value());
    TEST_ASSERT_FALSE(outcome.resultingState.activeManualRun.has_value());
    TEST_ASSERT_TRUE(outcome.resultingState.processState.state !=
                     ProcessState::RecoveryEvaluation);
    TEST_ASSERT_FALSE(outcome.resultingState.pendingRecoveryAnchor.has_value());
}

void test_selected_r1_eligible_fallback_uses_existing_resume_rules() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedPreheatingRun(seed, 1291U);
    const auto mutation =
        modeChangeMutation(state, RunSensorMode::Air,
                           SensorSelectionDecisionCause::FallbackToAir, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistSensorSelection(
                                 state, mutation, trustedCheckpointTime(200U))
                             .status));
    const auto currentReference =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    store.backing().injectCorruption(
        slotKey(currentReference.slot == 0U ? "rc0" : "rc1"),
        "damaged-r1-eligible-current");
    store.restart();

    RunPersistenceCoordinator recovered(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = recovered.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto outcome = recovered.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(400U), recoveryPlausibility(400U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Preheating),
        static_cast<int>(outcome.resultingState.processState.state));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(recovered.state()));
    TEST_ASSERT_EQUAL_UINT64(1291U, *recovered.commandIdHighWater());
}

void test_selected_fallback_rereads_live_source_before_mutation() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto seededState = persistedPreheatingRun(seed, 1292U);
    static_cast<void>(
        seed.checkpointPeriodic(seededState, trustedCheckpointTime(300200U)));
    const auto currentReference =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    const auto fallbackReference =
        RunPersistenceCoordinatorTestAccess::fallbackReference(seed);
    store.backing().injectCorruption(
        slotKey(currentReference.slot == 0U ? "rc0" : "rc1"),
        "damaged-live-source-current");
    store.restart();

    RunPersistenceCoordinator recovered(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = recovered.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    store.backing().injectCorruption(
        slotKey(fallbackReference.slot == 0U ? "rc0" : "rc1"),
        "damaged-live-source-fallback");
    const auto writesBefore = store.writeCount();
    const auto rejected = recovered.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(400U), recoveryPlausibility(400U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(rejected.persistenceResult.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(recovered.state()));
}

void test_selected_r1_fallback_write_cutpoints_are_exercised_on_allowed_path() {
    using Fault = SequencedWriteStore::WriteFault;
    for (const auto offset : {1U, 2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        auto seededState = persistedPreheatingRun(seed, 1293U + offset);
        static_cast<void>(seed.checkpointPeriodic(
            seededState, trustedCheckpointTime(300200U)));
        const auto currentReference =
            RunPersistenceCoordinatorTestAccess::currentReference(seed);
        store.backing().injectCorruption(
            slotKey(currentReference.slot == 0U ? "rc0" : "rc1"),
            "damaged-cutpoint-current");
        store.restart();
        RunPersistenceCoordinator recovered(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = recovered.loadAndInitialize();
        const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        const auto writesBefore = store.writeCount();
        store.faultAt(writesBefore + offset, Fault::FailBeforeBegin);
        const auto outcome = recovered.activateFallbackRecoveredRun(
            *restored, trustedCheckpointTime(400U), recoveryPlausibility(400U));
        TEST_ASSERT_TRUE(outcome.persistenceResult.status !=
                         RunPersistenceResultStatus::Applied);
        TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore + offset),
                               static_cast<unsigned>(store.writeCount()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(ProcessState::Preheating),
            static_cast<int>(outcome.resultingState.processState.state));
        TEST_ASSERT_TRUE(
            recovered.state() ==
            (offset == 1U
                 ? RunPersistenceCoordinatorState::FallbackRecoveryPending
                 : RunPersistenceCoordinatorState::BlockedIndeterminate));
    }

    for (const auto offset : {1U, 2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        auto seededState = persistedPreheatingRun(seed, 1300U + offset);
        static_cast<void>(seed.checkpointPeriodic(
            seededState, trustedCheckpointTime(300200U)));
        const auto currentReference =
            RunPersistenceCoordinatorTestAccess::currentReference(seed);
        store.backing().injectCorruption(
            slotKey(currentReference.slot == 0U ? "rc0" : "rc1"),
            "damaged-unknown-cutpoint-current");
        store.restart();
        RunPersistenceCoordinator recovered(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = recovered.loadAndInitialize();
        const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(restored.has_value());
        const auto writesBefore = store.writeCount();
        store.unknownWithoutCommitAt(writesBefore + offset);
        // A readback error turns the unknown write outcome into the explicit
        // indeterminate durability branch instead of resolving it as the
        // exact old bytes.
        store.readFaultAt(writesBefore + offset,
                          SequencedWriteStore::ReadFault::ReadError);
        const auto outcome = recovered.activateFallbackRecoveredRun(
            *restored, trustedCheckpointTime(400U), recoveryPlausibility(400U));
        TEST_ASSERT_TRUE(outcome.persistenceResult.status !=
                         RunPersistenceResultStatus::Applied);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(recovered.state()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(ProcessState::Preheating),
            static_cast<int>(outcome.resultingState.processState.state));
    }
}

void seed_completed_fallback(SequencedWriteStore& store, CommandId startId) {
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveManualRunWithSensorSelection(seed, startId);
    state.processState.state = ProcessState::ManualHolding;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 0U;
    const auto completed = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{ProcessEvent::FinishHoldConfirmed, std::nullopt},
        200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, completed,
                                                trustedCheckpointTime(200U))
                             .status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            seed.checkpointPeriodic(state, trustedCheckpointTime(300200U))
                .status));
    store.backing().injectCorruption(slotKey("rc0"), "damaged-completed");
}

void test_fallback_completed_selection_is_rejected_without_write() {
    SequencedWriteStore store;
    seed_completed_fallback(store, 1022U);
    store.restart();

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::FallbackRecovered),
        static_cast<int>(loaded.status));
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    const auto writesBefore = store.writeCount();
    const auto outcome = coordinator.activateFallbackRecoveredRun(
        *restored, trustedCheckpointTime(400U),
        recoveryPlausibility(400U, false));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(outcome.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceCoordinatorState::FallbackRecoveryPending),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceDurability::Unchanged),
        static_cast<int>(outcome.persistenceResult.durability));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceStep::CandidateApply),
                          static_cast<int>(outcome.persistenceResult.step));
}

RunCommandState readyActiveManualRunWithSensorSelection(
    RunPersistenceCoordinator& coordinator, CommandId startId) {
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            coordinator
                .persistCommand(state, manualStartDecision(state, startId),
                                trustedCheckpointTime(100U))
                .status));
    TEST_ASSERT_TRUE(state.sensorSelection.has_value());
    TEST_ASSERT_TRUE(
        state.sensorSelection ==
        (PersistedSensorSelectionState{
            SensorSelectionProvenance::InitialSelection,
            SensorSelectionDecisionCause::StartSelection, state.runRevision}));
    return state;
}

SensorSelectionStateMutation modeChangeMutation(
    const RunCommandState& state, RunSensorMode newMode,
    SensorSelectionDecisionCause cause, std::uint64_t nowMonotonicMillis) {
    SensorSelectionStateMutation mutation;
    mutation.status = SensorSelectionApplyStatus::AppliedPersistentCandidate;
    mutation.runtime.phase = SensorSelectionPhase::NormalProduct;
    mutation.runtime.permission = SensorPeltierPermission::Allowed;
    mutation.runtime.lastAppliedMonotonicMillis = nowMonotonicMillis;
    mutation.activeMode = newMode;
    mutation.resultingRunRevision = state.runRevision + 1U;
    mutation.persisted = PersistedSensorSelectionState{
        SensorSelectionProvenance::InitialSelection, cause,
        mutation.resultingRunRevision};
    mutation.event = SensorSelectionEvent{*state.activeRunSensorMode,
                                          newMode,
                                          cause,
                                          mutation.resultingRunRevision,
                                          nowMonotonicMillis,
                                          std::nullopt};
    return mutation;
}

void test_effective_sensor_role_change_controls_pi_handoff() {
    TEST_ASSERT_FALSE(resolveControlSensorRoleTransition(
        ProcessState::Preheating, RunSensorMode::Product,
        ProcessState::Preheating, RunSensorMode::Air));
    TEST_ASSERT_FALSE(resolveControlSensorRoleTransition(
        ProcessState::WaitingForProduct, RunSensorMode::Product,
        ProcessState::WaitingForProduct, RunSensorMode::Air));
    TEST_ASSERT_TRUE(resolveControlSensorRoleTransition(
        ProcessState::ReachingTarget, RunSensorMode::Product,
        ProcessState::ReachingTarget, RunSensorMode::Air));
    TEST_ASSERT_TRUE(resolveControlSensorRoleTransition(
        ProcessState::QualifyingTarget, RunSensorMode::Air,
        ProcessState::QualifyingTarget, RunSensorMode::Product));

    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(24U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);

    RunCommandState preheating;
    preheating.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            application
                .persistCommand(
                    preheating,
                    startDecision(preheating, 1260U, 100U, preheatProgram(),
                                  RunSensorMode::Product),
                    trustedCheckpointTime(100U))
                .status));
    auto preheatMutation =
        modeChangeMutation(preheating, RunSensorMode::Air,
                           SensorSelectionDecisionCause::FallbackToAir, 200U);
    preheatMutation.runtime.phase = SensorSelectionPhase::NormalAir;
    const auto preheatResult = application.persistSensorSelection(
        preheating, preheatMutation, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(preheatResult.status));
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());

    SequencedWriteStore waitingStore;
    RunPersistenceCoordinator waitingCoordinator(
        waitingStore, device_platform::StorageEpoch(25U),
        RunCheckpointSchedule{});
    static_cast<void>(waitingCoordinator.loadAndInitialize());
    TargetQualificationEvaluator waitingEvaluator;
    TemperatureController waitingController({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator waitingApplication(
        waitingCoordinator, waitingController, waitingEvaluator);
    auto waiting = reachDurablyWaitingForProduct(waitingCoordinator, 1261U,
                                                 RunSensorMode::Product);
    auto waitingMutation = modeChangeMutation(
        waiting, RunSensorMode::Air,
        SensorSelectionDecisionCause::FallbackToAir, 600200U);
    waitingMutation.runtime.phase = SensorSelectionPhase::NormalAir;
    const auto waitingResult = waitingApplication.persistSensorSelection(
        waiting, waitingMutation, trustedCheckpointTime(600200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(waitingResult.status));
    TEST_ASSERT_FALSE(
        waitingController.state().pendingContextTransition.has_value());

    SequencedWriteStore manualStore;
    RunPersistenceCoordinator manualCoordinator(
        manualStore, device_platform::StorageEpoch(26U),
        RunCheckpointSchedule{});
    static_cast<void>(manualCoordinator.loadAndInitialize());
    TargetQualificationEvaluator manualEvaluator;
    TemperatureController manualController({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator manualApplication(
        manualCoordinator, manualController, manualEvaluator);
    auto manual =
        readyActiveManualRunWithSensorSelection(manualCoordinator, 1262U);
    manual.activeRunSensorMode = RunSensorMode::Product;
    manual.activeManualRun->values.sensorMode = RunSensorMode::Product;
    manual.sensorSelectionRuntime.phase =
        SensorSelectionPhase::UserDecisionRequired;
    manual.sensorSelectionRuntime.permission = SensorPeltierPermission::Blocked;
    const auto manualDecision = continueWithAirDecision(manual, 1263U, 700U);
    TEST_ASSERT_TRUE(manualDecision.proposed());
    const auto manualResult = manualApplication.persistCommand(
        manual, manualDecision, trustedCheckpointTime(700U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(manualResult.status));
    TEST_ASSERT_TRUE(
        manualController.state().pendingContextTransition.has_value());
    TEST_ASSERT_TRUE(*manualController.state().pendingContextTransition ==
                     CommittedControlContextTransition::SensorRoleChange);
}

void test_qualifying_sensor_role_change_resets_state_marker_and_qualifier_atomically() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(25U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    auto state = readyActiveRunWithSensorSelection(coordinator, 1270U);
    state.processState.state = ProcessState::QualifyingTarget;
    state.processState.stateEnteredAtMillis = 100U;
    state.processState.targetReachStartedAtMillis = 100U;
    state.processState.qualificationValidSinceMillis = 150U;
    buildQualifierCredit(evaluator);
    const auto beforeState = state.processState;
    const auto beforeEvaluator = evaluator.state();
    auto mutation =
        modeChangeMutation(state, RunSensorMode::Air,
                           SensorSelectionDecisionCause::FallbackToAir, 200U);
    mutation.runtime.phase = SensorSelectionPhase::NormalAir;

    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = application.persistSensorSelection(
        state, mutation, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_TRUE(equalProcessRuntimeState(state.processState, beforeState));
    TEST_ASSERT_TRUE(evaluator.state().creditedInBandMillis ==
                     beforeEvaluator.creditedInBandMillis);
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());

    store.clearFaults();
    const auto committed = application.persistSensorSelection(
        state, mutation, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::ReachingTarget),
                          static_cast<int>(state.processState.state));
    TEST_ASSERT_FALSE(
        state.processState.qualificationValidSinceMillis.has_value());
    TEST_ASSERT_EQUAL_UINT64(0U, evaluator.state().creditedInBandMillis);
    TEST_ASSERT_FALSE(evaluator.state().episodeActive);
    TEST_ASSERT_TRUE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_TRUE(*controller.state().pendingContextTransition ==
                     CommittedControlContextTransition::SensorRoleChange);
}

void test_weighted_progress_keeps_cumulative_confidence_conservative() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(seed, 1035U);
    ProcessSignals signals;
    signals.qualificationProgress = QualificationProgress::Complete;
    auto transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            seed.persistTransition(state, transition,
                                   RunCheckpointTime{200U, 1700000200})
                .status));
    transition =
        decideProcessTransition(state.processState, &*state.processRunSnapshot,
                                signals, TransitionRequest{}, 600300U);
    const auto evidence = recoveryPlausibility(600300U);
    state.recoveryTemperatureEvidence.lastKnown = CrossRoleEvidence{
        {evidence.air.filteredCelsius, evidence.air.quality},
        {evidence.product.filteredCelsius, evidence.product.quality},
        {evidence.cooling.filteredCelsius, evidence.cooling.quality}};
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistTransition(state, transition,
                                                trustedCheckpointTime(600300U),
                                                &evidence)
                             .status));

    store.restart();
    RunPersistenceCoordinator persistence(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = persistence.loadAndInitialize();
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    auto activation =
        persistence.activateLoadedRun(*restored, trustedCheckpointTime(700000U),
                                      recoveryPlausibility(700000U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(activation.persistenceResult.status));
    auto current = activation.resultingState;
    TEST_ASSERT_TRUE(current.lastRecoveryEpisodeEvidence.has_value());
    const auto initialSegment =
        *current.lastRecoveryEpisodeEvidence->weightedProgressSegmentId;
    RecoveryProgressWeightingInput input;
    input.phase = ProcessState::Fermenting;
    input.outage = RecoveryOutageBounds{200U, 100U};
    input.usableSensorRole = RunSensorMode::Product;
    FixedRecoveryProgressModel model;
    RunRecoveryCoordinator recovery(persistence);

    const auto productOne = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        initialSegment, trustedCheckpointTime(700100U), input, model);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(productOne.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WeightedProgressConfidence::ProductPreferred),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->confidence));

    auto nextSegment = [&]() {
        ++current.lastRecoveryEpisodeEvidence->weightedProgressSegmentId
              .value();
        return *current.lastRecoveryEpisodeEvidence->weightedProgressSegmentId;
    };
    const auto productTwo = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        nextSegment(), trustedCheckpointTime(700200U), input, model);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(productTwo.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WeightedProgressConfidence::ProductPreferred),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->confidence));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            persistence
                .persistSensorSelection(
                    current,
                    modeChangeMutation(
                        current, RunSensorMode::Air,
                        SensorSelectionDecisionCause::FallbackToAir, 700300U),
                    trustedCheckpointTime(700300U))
                .status));
    model.sourceRole = RunSensorMode::Air;
    model.confidence = WeightedProgressConfidence::AirReduced;
    input.usableSensorRole = RunSensorMode::Air;
    const auto airOne = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        nextSegment(), trustedCheckpointTime(700400U), input, model);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(airOne.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunSensorMode::Air),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->lastSourceRole));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WeightedProgressConfidence::AirReduced),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->confidence));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            persistence
                .persistSensorSelection(
                    current,
                    modeChangeMutation(
                        current, RunSensorMode::Product,
                        SensorSelectionDecisionCause::AutomaticValidatedReturn,
                        700500U),
                    trustedCheckpointTime(700500U))
                .status));
    model.sourceRole = RunSensorMode::Product;
    model.confidence = WeightedProgressConfidence::ProductPreferred;
    input.usableSensorRole = RunSensorMode::Product;
    const auto productAfterAir = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        nextSegment(), trustedCheckpointTime(700600U), input, model);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(productAfterAir.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunSensorMode::Product),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->lastSourceRole));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WeightedProgressConfidence::AirReduced),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->confidence));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            persistence
                .persistSensorSelection(
                    current,
                    modeChangeMutation(
                        current, RunSensorMode::Air,
                        SensorSelectionDecisionCause::FallbackToAir, 700700U),
                    trustedCheckpointTime(700700U))
                .status));
    model.sourceRole = RunSensorMode::Air;
    model.confidence = WeightedProgressConfidence::AirReduced;
    input.usableSensorRole = RunSensorMode::Air;
    const auto airAfterAir = recovery.applyRecoveryProgressWeighting(
        current, current.runRevision, current.recoveryEpisodeRevision,
        nextSegment(), trustedCheckpointTime(700800U), input, model);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(airAfterAir.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(WeightedProgressConfidence::AirReduced),
        static_cast<int>(
            current.runProgress.weightedProgress->lastApplied->confidence));
}

SensorSelectionStateMutation recoveryRevalidationMutation(
    const RunCommandState& state, std::uint64_t nowMonotonicMillis) {
    SensorSelectionStateMutation mutation;
    mutation.status = SensorSelectionApplyStatus::AppliedPersistentCandidate;
    mutation.runtime.phase = SensorSelectionPhase::NormalProduct;
    mutation.runtime.permission = SensorPeltierPermission::Allowed;
    mutation.runtime.lastAppliedMonotonicMillis = nowMonotonicMillis;
    mutation.activeMode = *state.activeRunSensorMode;
    mutation.resultingRunRevision = state.runRevision + 1U;
    mutation.persisted = PersistedSensorSelectionState{
        SensorSelectionProvenance::InitialSelection,
        SensorSelectionDecisionCause::RecoveryRevalidation,
        mutation.resultingRunRevision};
    mutation.notice = SensorSelectionNotice{
        SensorSelectionDecisionCause::RecoveryRevalidation, nowMonotonicMillis,
        mutation.resultingRunRevision, *state.activeRunSensorMode,
        SensorSelectionBlockReason::None};
    return mutation;
}

SensorSelectionStateMutation productFailureBlockMutation(
    const RunCommandState& state, std::uint64_t nowMonotonicMillis) {
    SensorSelectionStateMutation mutation;
    mutation.status = SensorSelectionApplyStatus::AppliedPersistentCandidate;
    mutation.runtime.phase = SensorSelectionPhase::ProductFailureDetected;
    mutation.runtime.permission = SensorPeltierPermission::Blocked;
    mutation.runtime.fallbackWaitStartedAtMonotonicMillis = nowMonotonicMillis;
    mutation.runtime.lastAppliedMonotonicMillis = nowMonotonicMillis;
    mutation.activeMode = *state.activeRunSensorMode;
    mutation.resultingRunRevision = state.runRevision + 1U;
    mutation.persisted = PersistedSensorSelectionState{
        SensorSelectionProvenance::InitialSelection,
        SensorSelectionDecisionCause::ProductFailureBlock,
        mutation.resultingRunRevision};
    mutation.notice = SensorSelectionNotice{
        SensorSelectionDecisionCause::ProductFailureBlock, nowMonotonicMillis,
        mutation.resultingRunRevision, *state.activeRunSensorMode,
        SensorSelectionBlockReason::ProductSensorUnusable};
    return mutation;
}

void test_persist_sensor_selection_writes_schema_two_and_reports_permission_blocked() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 900U);
    const auto mutation = productFailureBlockMutation(state, 500U);

    const auto result = coordinator.persistSensorSelection(
        state, mutation, RunCheckpointTime{500U, 1700000500});

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT32(1U, result.effectCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(CommandEffect::SensorSelectionPermissionBlocked),
        static_cast<int>(result.effects[0]));
    TEST_ASSERT_FALSE(result.sensorSelectionEvent.has_value());
    TEST_ASSERT_TRUE(result.sensorSelectionNotice.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionDecisionCause::ProductFailureBlock),
        static_cast<int>(result.sensorSelectionNotice->cause));
    TEST_ASSERT_TRUE(state.sensorSelection.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionDecisionCause::ProductFailureBlock),
        static_cast<int>(state.sensorSelection->lastDecisionCause));
    TEST_ASSERT_EQUAL_UINT32(mutation.resultingRunRevision, state.runRevision);
    // Korrekturauftrag Befund 1, Pflichttest "Kernentscheidung ->
    // persistSensorSelection -> aktueller RAM-Zustand": vor der Korrektur
    // uebernahm persistSensorSelection mutation.runtime nie in current -
    // sensorSelectionRuntime blieb auf dem alten Wert stehen.
    TEST_ASSERT_TRUE(state.sensorSelectionRuntime == mutation.runtime);

    const auto reference = coordinator.state();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::Ready),
        static_cast<int>(reference));

    const auto currentSlotRead = store.read(slotKey("rc1"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(currentSlotRead.status));
    const auto envelope =
        device_platform::decodeEnvelope(currentSlotRead.value);
    TEST_ASSERT_TRUE(envelope.envelope.has_value());
    TEST_ASSERT_EQUAL_UINT32(kCurrentRunPersistenceSchema,
                             envelope.envelope->schemaVersion);
    const auto decoded = decodeRunPersistenceSnapshot(
        envelope.envelope->payload, envelope.envelope->schemaVersion);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceCodecStatus::Success),
                          static_cast<int>(decoded.status));
    TEST_ASSERT_TRUE(decoded.snapshot->sensorSelection.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionDecisionCause::ProductFailureBlock),
        static_cast<int>(decoded.snapshot->sensorSelection->lastDecisionCause));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunCheckpointTrigger::SensorSelection),
        static_cast<int>(decoded.snapshot->trigger));
}

void test_persist_sensor_selection_mode_change_fills_event_and_updates_mode() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 905U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Product),
                          static_cast<int>(*state.activeRunSensorMode));
    const auto mutation =
        modeChangeMutation(state, RunSensorMode::Air,
                           SensorSelectionDecisionCause::FallbackToAir, 500U);

    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = application.persistSensorSelection(
        state, mutation, RunCheckpointTime{500U, 1700000600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
    store.clearFaults();
    const auto result = application.persistSensorSelection(
        state, mutation, RunCheckpointTime{500U, 1700000600});

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_TRUE(result.sensorSelectionEvent.has_value());
    TEST_ASSERT_FALSE(result.sensorSelectionNotice.has_value());
    TEST_ASSERT_FALSE(result.committedControlContextTransition.has_value());
    TEST_ASSERT_TRUE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_TRUE(*controller.state().pendingContextTransition ==
                     CommittedControlContextTransition::SensorRoleChange);
    TEST_ASSERT_TRUE(result.sensorSelectionEvent->utcUnixSeconds.has_value());
    TEST_ASSERT_EQUAL_INT64(1700000600,
                            *result.sensorSelectionEvent->utcUnixSeconds);
    TEST_ASSERT_TRUE(state.activeRunSensorMode.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Air),
                          static_cast<int>(*state.activeRunSensorMode));
    TEST_ASSERT_EQUAL_UINT64(905U, *coordinator.commandIdHighWater());
}

void test_persist_sensor_selection_mode_change_on_manual_run() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveManualRunWithSensorSelection(coordinator, 906U);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Air),
                          static_cast<int>(*state.activeRunSensorMode));
    const auto mutation = modeChangeMutation(
        state, RunSensorMode::Product,
        SensorSelectionDecisionCause::AutomaticValidatedReturn, 500U);

    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = application.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_FALSE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Air),
                          static_cast<int>(*state.activeRunSensorMode));
    store.clearFaults();
    auto result = application.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_TRUE(state.activeRunSensorMode.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Product),
                          static_cast<int>(*state.activeRunSensorMode));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunSensorMode::Product),
        static_cast<int>(state.activeManualRun->values.sensorMode));
    TEST_ASSERT_FALSE(result.committedControlContextTransition.has_value());
    TEST_ASSERT_TRUE(controller.state().pendingContextTransition.has_value());
    TEST_ASSERT_TRUE(*controller.state().pendingContextTransition ==
                     CommittedControlContextTransition::SensorRoleChange);
}

void test_persist_sensor_selection_recovery_revalidation_restores_permission() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 907U);
    // Korrekturauftrag Befund 1: der Effekt wird jetzt aus dem tatsaechlichen
    // Before/After-Permission-Uebergang abgeleitet statt aus der Ursache -
    // die Fixture muss die "vorher Blocked" Ausgangslage einer echten
    // Wiederherstellung deshalb explizit abbilden.
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Blocked;
    const auto mutation = recoveryRevalidationMutation(state, 500U);

    const auto result = coordinator.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT32(1U, result.effectCount);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(CommandEffect::SensorSelectionPermissionRestored),
        static_cast<int>(result.effects[0]));
    TEST_ASSERT_TRUE(result.sensorSelectionNotice.has_value());
    TEST_ASSERT_FALSE(result.sensorSelectionEvent.has_value());
}

void test_persist_sensor_selection_from_ready_empty_reports_no_active_run() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(loaded.status));
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    SensorSelectionStateMutation mutation;
    mutation.status = SensorSelectionApplyStatus::AppliedPersistentCandidate;

    const auto result = coordinator.persistSensorSelection(
        state, mutation, trustedCheckpointTime(100U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NoActiveRun),
        static_cast<int>(result.status));
    TEST_ASSERT_FALSE(state.sensorSelection.has_value());
}

// Korrekturauftrag Befund 1, Pflichttest "keine Wiederholung desselben
// automatischen Writes": die zweite Anwendung derselben, bereits
// verarbeiteten Mutation auf denselben Coordinator wird durch die
// Revisionsfolgepruefung als StaleDecision abgelehnt statt den Write zu
// wiederholen - `mutation.resultingRunRevision` passt nach dem ersten Write
// nicht mehr zu `current.runRevision + 1`.
void test_persist_sensor_selection_same_mutation_is_not_replayed() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 908U);
    const auto mutation = productFailureBlockMutation(state, 500U);

    const auto first = coordinator.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(first.status));
    const auto writesAfterFirst = store.writeCount();

    const auto second = coordinator.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::StaleDecision),
        static_cast<int>(second.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesAfterFirst),
                           static_cast<unsigned>(store.writeCount()));
}

void test_persist_sensor_selection_requires_active_run_fields() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(coordinator
                             .persistCommand(state, startDecision(state, 901U),
                                             trustedCheckpointTime(100U))
                             .status));
    // #21 Commit 5: decideProgramStart now always populates sensorSelection,
    // so this eligibility gate is exercised directly against a state that
    // deliberately lacks it (e.g. a not-yet-#18-reactivated restore) rather
    // than relying on it being absent by default.
    state.sensorSelection.reset();
    const auto mutation = productFailureBlockMutation(state, 500U);
    const auto writesBefore = store.writeCount();

    const auto result = coordinator.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

void test_persist_sensor_selection_from_loaded_active_run_stays_recovery_pending() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 902U);
    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    const auto writesBefore = store.writeCount();
    const auto mutation = productFailureBlockMutation(state, 500U);

    const auto result = afterBoot.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
        static_cast<int>(afterBoot.state()));
}

void test_persist_sensor_selection_rejects_manual_causes() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 903U);
    auto mutation = productFailureBlockMutation(state, 500U);
    mutation.persisted->lastDecisionCause =
        SensorSelectionDecisionCause::ManualUserFallback;
    const auto writesBefore = store.writeCount();

    const auto result = coordinator.persistSensorSelection(
        state, mutation, trustedCheckpointTime(500U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::NotEligible),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

void test_persist_sensor_selection_rejects_non_persistent_status() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 904U);
    const auto writesBefore = store.writeCount();
    for (const auto status : {SensorSelectionApplyStatus::NoChange,
                              SensorSelectionApplyStatus::AppliedRamOnly}) {
        auto mutation = productFailureBlockMutation(state, 500U);
        mutation.status = status;

        const auto result = coordinator.persistSensorSelection(
            state, mutation, trustedCheckpointTime(500U));

        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
            static_cast<int>(result.status));
    }
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
}

// ---------------------------------------------------------------------------
// PR-#99-Abschlussreview-Korrektur, Plan 9.7: manueller Transportvertrag -
// AppliedPersistentCandidate -> persistCommand. Die obigen
// test_persist_sensor_selection_*-Faelle pruefen ausschliesslich den
// automatischen Pfad (RunPersistenceCoordinator::persistSensorSelection);
// bis hierhin gab es keinen Coordinator-Integrationstest fuer den manuellen
// Pfad (decideApplySensorSelectionAction -> persistCommand). Die folgenden
// beiden Tests schliessen diese Luecke direkt am Coordinator statt nur auf
// RunCommandState-Ebene (wie in test_run_commands.cpp).
// ---------------------------------------------------------------------------

device_platform::SensorQualitySnapshot coordinatorValidSensorSnapshot() {
    device_platform::SensorQualitySnapshot snapshot;
    snapshot.quality = device_platform::SensorQuality::Valid;
    return snapshot;
}

device_platform::SensorQualitySnapshot coordinatorFailedSensorSnapshot() {
    device_platform::SensorQualitySnapshot snapshot;
    snapshot.quality = device_platform::SensorQuality::Failed;
    snapshot.lastFaultReason =
        device_platform::SensorFaultReason::MissingSample;
    return snapshot;
}

CommandDecision continueWithAirDecision(const RunCommandState& state,
                                        CommandId id,
                                        std::uint64_t monotonicMillis) {
    SensorSelectionCommandRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        monotonicMillis,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.action = SensorSelectionUserAction::ContinueWithAir;
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorFailedSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = monotonicMillis;
    return decideApplySensorSelectionAction(state, request, plausibility);
}

void test_persist_command_applies_and_writes_manual_continue_with_air() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 910U);
    // Vorbedingung fuer ContinueWithAir: Produkt ausgefallen, Bediener wird
    // um Entscheidung gebeten, Permission gesperrt.
    state.sensorSelectionRuntime.phase =
        SensorSelectionPhase::UserDecisionRequired;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Blocked;

    const auto decision = continueWithAirDecision(state, 911U, 600U);
    TEST_ASSERT_TRUE(decision.proposed());
    TEST_ASSERT_TRUE(decision.sensorSelectionApplyStatus.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            SensorSelectionApplyStatus::AppliedPersistentCandidate),
        static_cast<int>(*decision.sensorSelectionApplyStatus));

    const auto writesBefore = store.writeCount();
    const auto result = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(600U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_TRUE(store.writeCount() > writesBefore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionPhase::AirFallbackActive),
        static_cast<int>(state.sensorSelectionRuntime.phase));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Allowed),
        static_cast<int>(state.sensorSelectionRuntime.permission));
    TEST_ASSERT_TRUE(state.activeRunSensorMode.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunSensorMode::Air),
                          static_cast<int>(*state.activeRunSensorMode));

    // Ueberlebt einen Neustart - Beweis fuer den tatsaechlichen Store-Write,
    // nicht nur die RAM-Mutation.
    RunPersistenceCoordinator restarted(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto afterBoot = restarted.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(afterBoot.status));
    TEST_ASSERT_TRUE(afterBoot.snapshot.has_value());
    TEST_ASSERT_TRUE(afterBoot.snapshot->sensorSelection.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionDecisionCause::ManualUserFallback),
        static_cast<int>(
            afterBoot.snapshot->sensorSelection->lastDecisionCause));
}

// PR-#99-letzter-Abschlussblocker: RecheckProduct in AirFallbackActive mit
// unvollstaendiger/veralteter thermischer Evidenz ist der einzige manuelle
// Pfad, der AppliedRamOnly erreicht (test_recheck_product_from_air_fallback_
// with_incomplete_evidence_is_ram_only in test_sensor_selection.cpp deckt
// das auf reiner Kernfunktionsebene ab). Dieser Coordinator-Integrationstest
// belegt den korrigierten Transportvertrag (Plan 9.7): AppliedRamOnly wird
// stale-geprueft genau einmal nur im RAM angewendet - kein Store-Write,
// keine persistierte CommandId, keine Laufrevisionserhoehung; dieselbe
// CommandId bleibt innerhalb desselben Boots fluechtig idempotent
// (AlreadyProcessed statt AlreadyPersisted) und ueberlebt keinen Neustart.
void test_persist_command_manual_recheck_product_ram_only_is_ram_only_and_idempotent() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 920U);
    state.sensorSelectionRuntime.phase =
        SensorSelectionPhase::AirFallbackActive;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Allowed;
    state.activeRunSensorMode = RunSensorMode::Air;
    if (state.activeManualRun.has_value()) {
        state.activeManualRun->values.sensorMode = RunSensorMode::Air;
    }

    SensorSelectionCommandRequest request;
    request.envelope = {921U,
                        CommandSource::LocalDisplay,
                        700U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.action = SensorSelectionUserAction::RecheckProduct;
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorValidSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = 700U;
    plausibility.thermalCompatibility.status = ThermalCompatibility::Stale;
    plausibility.thermalCompatibility.profileRevision = 9U;

    const auto decision =
        decideApplySensorSelectionAction(state, request, plausibility);
    TEST_ASSERT_TRUE(decision.proposed());
    TEST_ASSERT_TRUE(decision.sensorSelectionApplyStatus.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionApplyStatus::AppliedRamOnly),
        static_cast<int>(*decision.sensorSelectionApplyStatus));

    const auto sensorSelectionBefore = state.sensorSelection;
    const auto runRevisionBefore = state.runRevision;
    const auto writesBefore = store.writeCount();

    const auto result = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(700U));

    // Genau einmal im RAM angewendet, kein Store-Write.
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceDurability::Unchanged),
                          static_cast<int>(result.durability));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionPhase::ReturnValidationPending),
        static_cast<int>(state.sensorSelectionRuntime.phase));

    // Fachinhalt (persistierbares Feld und Laufrevision) bleibt unveraendert
    // - AppliedRamOnly aendert per Definition weder sensorSelection noch
    // runRevision.
    TEST_ASSERT_TRUE(state.sensorSelection == sensorSelectionBefore);
    TEST_ASSERT_EQUAL_UINT32(runRevisionBefore, state.runRevision);

    // Dieselbe CommandId bleibt innerhalb desselben Boots fluechtig
    // idempotent: der zweite Versuch mit identischer Entscheidung liefert
    // AlreadyProcessed (RAM-only, ueber RunCommandState::
    // processedCommandIds), nicht AlreadyPersisted (das wuerde einen
    // Eintrag in der dauerhaften persistedIds_-Liste voraussetzen, die hier
    // nie beruehrt wurde).
    const auto replay = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(700U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::AlreadyProcessed),
        static_cast<int>(replay.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));

    // Nach einem Neustart gilt die CommandId nicht als dauerhaft
    // persistiert: die zuletzt tatsaechlich geschriebene Kommando-CommandId
    // ist weiterhin die des Laufstarts (920U aus
    // readyActiveRunWithSensorSelection), nicht die des RAM-only-Versuchs
    // (921U) - und der laufzeitseitige Zustand ist wie geplant fail-closed
    // verworfen (RestartRevalidationPending/Blocked statt
    // ReturnValidationPending/Allowed).
    RunPersistenceCoordinator restarted(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto afterBoot = restarted.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(afterBoot.status));
    TEST_ASSERT_TRUE(afterBoot.snapshot.has_value());
    TEST_ASSERT_EQUAL_UINT32(1U, afterBoot.snapshot->persistedRunCommandCount);
    TEST_ASSERT_EQUAL_UINT32(920U,
                             afterBoot.snapshot->persistedRunCommandIds[0]);
    const auto restoredState =
        restoreRunPersistenceSnapshot(*afterBoot.snapshot);
    TEST_ASSERT_TRUE(restoredState.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionPhase::RestartRevalidationPending),
        static_cast<int>(restoredState->sensorSelectionRuntime.phase));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(restoredState->sensorSelectionRuntime.permission));
}

SensorSelectionCommandRequest borrowedSensorRequest(
    const RunCommandState& state, CommandId id,
    SensorSelectionUserAction action, std::uint64_t monotonicMillis) {
    SensorSelectionCommandRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        monotonicMillis,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.action = action;
    return request;
}

CrossRolePlausibilityContext borrowedProductFailedPlausibility(
    std::uint64_t monotonicMillis) {
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorFailedSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = monotonicMillis;
    return plausibility;
}

// Value (persistCommand) and borrowed View (persistBorrowedCommand) must give
// the same result, durability, run state and persisted-id bookkeeping for the
// persistent manual sensor-selection command under every write outcome.
void test_borrowed_view_persistent_sensor_selection_matches_value_path() {
    using Access = RunPersistenceCoordinatorTestAccess;
    using Fault = SequencedWriteStore::WriteFault;
    for (unsigned failure = 0; failure < 4; ++failure) {
        SequencedWriteStore a, b;
        RunPersistenceCoordinator ca(a, device_platform::StorageEpoch(1U),
                                     RunCheckpointSchedule{});
        RunPersistenceCoordinator cb(b, device_platform::StorageEpoch(1U),
                                     RunCheckpointSchedule{});
        static_cast<void>(ca.loadAndInitialize());
        static_cast<void>(cb.loadAndInitialize());
        auto x = readyActiveRunWithSensorSelection(ca, 940U);
        auto y = readyActiveRunWithSensorSelection(cb, 940U);
        for (auto* state : {&x, &y}) {
            state->sensorSelectionRuntime.phase =
                SensorSelectionPhase::UserDecisionRequired;
            state->sensorSelectionRuntime.permission =
                SensorPeltierPermission::Blocked;
        }
        const auto next = a.writeCount() + 1U;
        for (auto* store : {&a, &b}) {
            if (failure == 1) store->faultAt(next, Fault::FailBeforeBegin);
            if (failure == 2)
                store->faultAt(next, Fault::PowerCutAfterCommitBeforeReturn);
            if (failure == 3) store->unknownWithoutCommitAt(next);
        }
        const auto plausibility = borrowedProductFailedPlausibility(600U);
        const auto request = borrowedSensorRequest(
            x, 941U, SensorSelectionUserAction::ContinueWithAir, 600U);
        const auto value =
            decideApplySensorSelectionAction(x, request, plausibility);
        TEST_ASSERT_TRUE(value.proposed());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                SensorSelectionApplyStatus::AppliedPersistentCandidate),
            static_cast<int>(*value.sensorSelectionApplyStatus));
        auto op = Access::borrow(cb);
        TEST_ASSERT_TRUE(op.has_value());
        auto* candidate = Access::candidate(cb, *op);
        TEST_ASSERT_NOT_NULL(candidate);
        CommandDecisionView view(y, *candidate);
        decideApplySensorSelectionActionInto(y, request, plausibility, view);
        TEST_ASSERT_TRUE(view.proposed());
        const auto ra =
            ca.persistCommand(x, value, trustedCheckpointTime(600U));
        const auto rb = Access::persistBorrowed(cb, *op, y, view,
                                                trustedCheckpointTime(600U));
        TEST_ASSERT_TRUE(ra.status == rb.status && ra.step == rb.step &&
                         ra.technicalReason == rb.technicalReason &&
                         ra.durability == rb.durability &&
                         ra.coordinatorState == rb.coordinatorState);
        TEST_ASSERT_EQUAL_UINT32(ra.effectCount, rb.effectCount);
        for (std::size_t i = 0; i < ra.effectCount; ++i)
            TEST_ASSERT_TRUE(ra.effects[i] == rb.effects[i]);
        TEST_ASSERT_TRUE(ra.sensorSelectionEvent.has_value() ==
                         rb.sensorSelectionEvent.has_value());
        TEST_ASSERT_EQUAL_UINT32(x.commandSequence, y.commandSequence);
        TEST_ASSERT_EQUAL_UINT32(x.runRevision, y.runRevision);
        TEST_ASSERT_TRUE(x.sensorSelectionRuntime.phase ==
                         y.sensorSelectionRuntime.phase);
        TEST_ASSERT_TRUE(x.activeRunSensorMode == y.activeRunSensorMode);
        TEST_ASSERT_TRUE(x.sensorSelection == y.sensorSelection);
        TEST_ASSERT_EQUAL(Access::persistedIdCount(ca),
                          Access::persistedIdCount(cb));
        TEST_ASSERT_EQUAL_UINT(a.writeCount(), b.writeCount());
    }
}

// AppliedRamOnly through the borrowed View: applied once in RAM, no store
// write, no persisted command id, unchanged run revision.
void test_borrowed_view_sensor_selection_ram_only_has_no_write_or_persisted_id() {
    using Access = RunPersistenceCoordinatorTestAccess;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 920U);
    state.sensorSelectionRuntime.phase =
        SensorSelectionPhase::AirFallbackActive;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Allowed;
    state.activeRunSensorMode = RunSensorMode::Air;
    if (state.activeManualRun.has_value())
        state.activeManualRun->values.sensorMode = RunSensorMode::Air;
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorValidSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = 700U;
    plausibility.thermalCompatibility.status = ThermalCompatibility::Stale;
    plausibility.thermalCompatibility.profileRevision = 9U;
    const auto request = borrowedSensorRequest(
        state, 921U, SensorSelectionUserAction::RecheckProduct, 700U);
    const auto sensorSelectionBefore = state.sensorSelection;
    const auto runRevisionBefore = state.runRevision;
    const auto writesBefore = store.writeCount();
    const auto idsBefore = Access::persistedIdCount(coordinator);
    {
        auto op = Access::borrow(coordinator);
        TEST_ASSERT_TRUE(op.has_value());
        auto* candidate = Access::candidate(coordinator, *op);
        TEST_ASSERT_NOT_NULL(candidate);
        CommandDecisionView view(state, *candidate);
        decideApplySensorSelectionActionInto(state, request, plausibility,
                                             view);
        TEST_ASSERT_TRUE(view.proposed());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(SensorSelectionApplyStatus::AppliedRamOnly),
            static_cast<int>(*view.sensorSelectionApplyStatus));
        const auto result = Access::persistBorrowed(
            coordinator, *op, state, view, trustedCheckpointTime(700U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Unchanged),
            static_cast<int>(result.durability));
    }
    TEST_ASSERT_EQUAL_UINT(writesBefore, store.writeCount());
    TEST_ASSERT_EQUAL_UINT(idsBefore, Access::persistedIdCount(coordinator));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionPhase::ReturnValidationPending),
        static_cast<int>(state.sensorSelectionRuntime.phase));
    TEST_ASSERT_TRUE(state.sensorSelection == sensorSelectionBefore);
    TEST_ASSERT_EQUAL_UINT32(runRevisionBefore, state.runRevision);
    // The same id decides AlreadyProcessed on the next borrowed attempt.
    auto op = Access::borrow(coordinator);
    TEST_ASSERT_TRUE(op.has_value());
    CommandDecisionView again(state, *Access::candidate(coordinator, *op));
    decideApplySensorSelectionActionInto(state, request, plausibility, again);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandStatus::AlreadyProcessed),
                          static_cast<int>(again.status));
}

// A View whose `after` is not the borrowed candidate must be rejected before
// the RAM-only apply could move foreign state into the live run state.
void test_borrowed_view_with_foreign_after_is_rejected_before_ram_only_apply() {
    using Access = RunPersistenceCoordinatorTestAccess;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 930U);
    state.sensorSelectionRuntime.phase =
        SensorSelectionPhase::AirFallbackActive;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Allowed;
    state.activeRunSensorMode = RunSensorMode::Air;
    if (state.activeManualRun.has_value())
        state.activeManualRun->values.sensorMode = RunSensorMode::Air;
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorValidSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = 700U;
    plausibility.thermalCompatibility.status = ThermalCompatibility::Stale;
    plausibility.thermalCompatibility.profileRevision = 9U;
    const auto request = borrowedSensorRequest(
        state, 931U, SensorSelectionUserAction::RecheckProduct, 700U);
    auto op = Access::borrow(coordinator);
    TEST_ASSERT_TRUE(op.has_value());
    RunCommandState foreign;
    CommandDecisionView view(state, foreign);
    decideApplySensorSelectionActionInto(state, request, plausibility, view);
    TEST_ASSERT_TRUE(view.proposed());
    const auto writesBefore = store.writeCount();
    const auto result = Access::persistBorrowed(coordinator, *op, state, view,
                                                trustedCheckpointTime(700U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionPhase::AirFallbackActive),
        static_cast<int>(state.sensorSelectionRuntime.phase));
    TEST_ASSERT_EQUAL_UINT(writesBefore, store.writeCount());
}

// Recovery-time correction through the borrowed View: same persisted result
// as the Value path, including a failed write before apply.
void test_borrowed_view_recovery_time_correction_matches_value_path() {
    using Access = RunPersistenceCoordinatorTestAccess;
    using Fault = SequencedWriteStore::WriteFault;
    for (unsigned failure = 0; failure < 3; ++failure) {
        SequencedWriteStore a, b;
        RunPersistenceCoordinator ca(a, device_platform::StorageEpoch(1U),
                                     RunCheckpointSchedule{});
        RunPersistenceCoordinator cb(b, device_platform::StorageEpoch(1U),
                                     RunCheckpointSchedule{});
        static_cast<void>(ca.loadAndInitialize());
        static_cast<void>(cb.loadAndInitialize());
        RunCommandState x, y;
        x.processState.state = y.processState.state = ProcessState::Standby;
        const auto setup = [](RunPersistenceCoordinator& coordinator,
                              RunCommandState& state) {
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(
                    coordinator
                        .persistCommand(state, startDecision(state, 43U),
                                        trustedCheckpointTime(100U))
                        .status));
            state.processState.state = ProcessState::Fermenting;
            state.processState.stateEnteredAtMillis = 100U;
            state.processState.targetReachStartedAtMillis = 0U;
            state.processState.targetReachWarningIssued = false;
            state.processState.qualificationValidSinceMillis.reset();
            state.priorBootPhaseElapsed = TaggedPriorBootPhaseElapsed{
                ProcessState::Fermenting, PriorBootPhaseElapsed{100U, 300U}};
            state.recoveryEpisodeRevision = 2U;
        };
        setup(ca, x);
        setup(cb, y);
        const auto next = a.writeCount() + 1U;
        for (auto* store : {&a, &b}) {
            if (failure == 1) store->faultAt(next, Fault::FailBeforeBegin);
            if (failure == 2) store->unknownWithoutCommitAt(next);
        }
        ApplyRecoveryTimeCorrectionRequest request;
        request.envelope.id = 44U;
        request.envelope.source = CommandSource::LocalDisplay;
        request.envelope.monotonicMillis = 200U;
        request.envelope.expectedStateSequence =
            x.processState.transitionSequence;
        request.envelope.expectedRunRevision = x.runRevision;
        request.envelope.expectedRecoveryEpisodeRevision =
            x.recoveryEpisodeRevision;
        request.envelope.confirmed = true;
        request.secondsDelta = 50U;
        const auto value = decideApplyRecoveryTimeCorrection(x, request);
        TEST_ASSERT_TRUE(value.proposed());
        auto op = Access::borrow(cb);
        TEST_ASSERT_TRUE(op.has_value());
        auto* candidate = Access::candidate(cb, *op);
        TEST_ASSERT_NOT_NULL(candidate);
        CommandDecisionView view(y, *candidate);
        decideApplyRecoveryTimeCorrectionInto(y, request, view);
        TEST_ASSERT_TRUE(view.proposed());
        const auto ra =
            ca.persistCommand(x, value, trustedCheckpointTime(200U));
        const auto rb = Access::persistBorrowed(cb, *op, y, view,
                                                trustedCheckpointTime(200U));
        TEST_ASSERT_TRUE(ra.status == rb.status && ra.step == rb.step &&
                         ra.technicalReason == rb.technicalReason &&
                         ra.durability == rb.durability);
        if (failure == 0) {
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(rb.status));
            TEST_ASSERT_TRUE(y.nominalRecoveryAdjustment.has_value());
        }
        TEST_ASSERT_EQUAL_UINT32(x.commandSequence, y.commandSequence);
        TEST_ASSERT_TRUE(x.nominalRecoveryAdjustment.has_value() ==
                         y.nominalRecoveryAdjustment.has_value());
        if (x.nominalRecoveryAdjustment.has_value()) {
            TEST_ASSERT_EQUAL_UINT32(
                x.nominalRecoveryAdjustment->cumulativeAppliedSeconds,
                y.nominalRecoveryAdjustment->cumulativeAppliedSeconds);
        }
        TEST_ASSERT_EQUAL(Access::persistedIdCount(ca),
                          Access::persistedIdCount(cb));
        TEST_ASSERT_EQUAL_UINT(a.writeCount(), b.writeCount());
    }
}

// PR-#99-letzter-Abschlussblocker: "stale-geprueft" ist ein eigenstaendiger
// Teil des Auftrags, nicht nur eine Folge des once-only-Verhaltens oben -
// dieser Test belegt ihn direkt. Zwischen Entscheidung und Anwendung
// veraendert sich der laufzeitseitige Zustand (z. B. durch eine
// zwischenzeitliche automatische Bewertung); applyRunCommand's bestehende
// before/after-Pruefung muss das erkennen und ablehnen, genau wie fuer jeden
// anderen Kommandotyp.
void test_persist_command_manual_recheck_product_ram_only_rejects_stale_decision() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = readyActiveRunWithSensorSelection(coordinator, 930U);
    state.sensorSelectionRuntime.phase =
        SensorSelectionPhase::AirFallbackActive;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Allowed;
    state.activeRunSensorMode = RunSensorMode::Air;
    if (state.activeManualRun.has_value()) {
        state.activeManualRun->values.sensorMode = RunSensorMode::Air;
    }

    SensorSelectionCommandRequest request;
    request.envelope = {931U,
                        CommandSource::LocalDisplay,
                        700U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.action = SensorSelectionUserAction::RecheckProduct;
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorValidSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = 700U;
    plausibility.thermalCompatibility.status = ThermalCompatibility::Stale;
    plausibility.thermalCompatibility.profileRevision = 9U;

    const auto decision =
        decideApplySensorSelectionAction(state, request, plausibility);
    TEST_ASSERT_TRUE(decision.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorSelectionApplyStatus::AppliedRamOnly),
        static_cast<int>(*decision.sensorSelectionApplyStatus));

    // Zwischenzeitliche Aenderung nach der Entscheidung, vor der Anwendung -
    // macht `decision` stale gegenueber dem jetzigen `state`.
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Blocked;
    const auto writesBefore = store.writeCount();

    const auto result = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(700U));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::StaleDecision),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    // Die zwischenzeitliche Aenderung bleibt bestehen - eine abgelehnte
    // stale Entscheidung darf sie nicht ueberschreiben.
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(SensorPeltierPermission::Blocked),
        static_cast<int>(state.sensorSelectionRuntime.permission));
}

// #21, 6.5 Zeile 2/6.11: decideProgramStart's automatischer Ersatz auf Luft.
CommandDecision substitutedStartDecision(const RunCommandState& state,
                                         CommandId id) {
    auto program = runnableProgram();
    program.program.sensorPreference =
        SensorPreference::ProductIfAvailableElseAir;
    ProgramStartRequest request;
    request.envelope = {id,
                        CommandSource::LocalDisplay,
                        100U,
                        state.processState.transitionSequence,
                        state.runRevision,
                        std::nullopt,
                        std::nullopt,
                        true,
                        std::nullopt};
    request.runId = "persisted-run";
    request.program = program;
    request.sourceProgramRevision =
        ::fermentation::RunProgramSourceRevision{1U};
    request.sensorMode = RunSensorMode::Product;
    request.safetyAllowsStart = true;
    request.airSensorValid = true;
    request.coolingSensorValid = true;
    request.productSensorValid = false;
    return decideProgramStart(state, request);
}

// #21, 6.11: RunPersistenceResult::startSensorSelectionNotice nur nach
// erfolgreichem Commit sichtbar - ein Schreibfehler beim Start darf keine
// scheinbar ausgefuehrte Start-Notice erzeugen.
void test_start_sensor_selection_notice_only_visible_after_successful_commit() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;

    const auto decision = substitutedStartDecision(state, 910U);
    TEST_ASSERT_TRUE(decision.proposed());
    TEST_ASSERT_TRUE(decision.startSensorSelectionNotice.has_value());

    store.faultAt(store.writeCount() + 1U,
                  SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto failed = coordinator.persistCommand(state, decision,
                                                   trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(failed.status));
    TEST_ASSERT_FALSE(failed.startSensorSelectionNotice.has_value());
    TEST_ASSERT_FALSE(state.activeProgramRun.has_value());

    const auto retryDecision = substitutedStartDecision(state, 910U);
    const auto committed = coordinator.persistCommand(
        state, retryDecision, trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    TEST_ASSERT_TRUE(committed.startSensorSelectionNotice.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunSensorMode::Product),
        static_cast<int>(committed.startSensorSelectionNotice->requestedMode));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunSensorMode::Air),
        static_cast<int>(committed.startSensorSelectionNotice->effectiveMode));
    TEST_ASSERT_EQUAL_UINT32(state.runRevision,
                             committed.startSensorSelectionNotice->runRevision);
}

void test_r1_discard_no_active_run_preserves_transaction_cutpoints() {
    using Fault = SequencedWriteStore::WriteFault;

    // A failure before PreparedHead leaves the loaded active run and the
    // coordinator state unchanged: no durable mutation exists yet.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(readyActiveRunWithSensorSelection(seed, 1201U));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto current = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(current.has_value());
        TEST_ASSERT_TRUE(current->activeProgramRun.has_value());
        store.faultAt(1U, Fault::FailBeforeBegin);

        const auto result = coordinator.discardAsNoActiveRun(
            *current, trustedCheckpointTime(700000U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::PreparedHead),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Unchanged),
            static_cast<int>(result.durability));
        TEST_ASSERT_TRUE(current->activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::LoadedActiveRun),
            static_cast<int>(coordinator.state()));
    }

    // Once PreparedHead is definitely written, every later single-write
    // failure leaves a durable partial transaction. The aggregate result is
    // therefore blocked/indeterminate; it is not an old-state guarantee.
    for (const std::size_t writeNumber : {2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(
            readyActiveRunWithSensorSelection(seed, 1201U + writeNumber));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto current = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(current.has_value());
        store.faultAt(writeNumber, Fault::FailBeforeBegin);

        const auto result = coordinator.discardAsNoActiveRun(
            *current, trustedCheckpointTime(700000U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::WriteFailed),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(writeNumber == 2U
                                 ? RunPersistenceStep::CheckpointSlot
                                 : RunPersistenceStep::CommittedHead),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_TRUE(current->activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
    }

    // An unresolved single write is resolved only by writeExact's existing
    // readback path. If that readback is not resolvable, the aggregate path
    // remains blocked and does not apply the detached candidate.
    for (const std::size_t writeNumber : {1U, 2U, 3U}) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(
            readyActiveRunWithSensorSelection(seed, 1210U + writeNumber));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto current = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(current.has_value());
        store.unknownWithoutCommitAt(writeNumber);
        store.readFaultAt(writeNumber,
                          SequencedWriteStore::ReadFault::ReadError);

        const auto result = coordinator.discardAsNoActiveRun(
            *current, trustedCheckpointTime(700000U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceResultStatus::PersistenceIndeterminate),
            static_cast<int>(result.status));
        TEST_ASSERT_TRUE(current->activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(coordinator.state()));
    }

    // Only the complete coordinator result permits the detached candidate to
    // become the live NoActiveRun/Standby state.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(readyActiveRunWithSensorSelection(seed, 1220U));
        store.restart();

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto loaded = coordinator.loadAndInitialize();
        auto current = restoreRunPersistenceSnapshot(*loaded.snapshot);
        TEST_ASSERT_TRUE(current.has_value());
        const auto result = coordinator.discardAsNoActiveRun(
            *current, trustedCheckpointTime(700000U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(result.status));
        TEST_ASSERT_FALSE(current->activeProgramRun.has_value());
        TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                              static_cast<int>(current->processState.state));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
            static_cast<int>(coordinator.state()));

        store.restart();
        RunPersistenceCoordinator afterBoot(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        const auto tombstone = afterBoot.loadAndInitialize();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
            static_cast<int>(tombstone.status));
    }
}

void test_orchestrator_reconciles_non_resumable_current_before_standby() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(readyActiveRunWithSensorSelection(seed, 1230U));
    store.restart();

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    TEST_ASSERT_TRUE(boot_classification::classifyRunLoad(loaded.status,
                                                          &*loaded.snapshot) ==
                     RunLoadDisposition::NoActiveRun);
    auto current = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(current.has_value());

    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    const auto result = application.reconcileR1LoadedRun(
        loaded, *current, trustedCheckpointTime(700000U));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(current->processState.state));
    TEST_ASSERT_FALSE(current->activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(coordinator.state()));

    store.restart();
    RunPersistenceCoordinator afterBoot(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto afterDiscard = afterBoot.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(afterDiscard.status));
}

void test_orchestrator_fresh_start_uses_existing_command_commit_boundary() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    RunCommandState current;
    current.processState.state = ProcessState::Standby;
    const auto decision = startDecision(current, 1231U);
    TEST_ASSERT_TRUE(decision.proposed());

    const auto result = application.persistFreshStartCommand(
        current, decision, trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_TRUE(current.activeProgramRun.has_value());
    // The existing command contract selects the first executable phase for
    // the supplied program (this fixture reaches the target directly). The
    // fresh-start boundary must preserve that canonical decision rather than
    // inventing a second process-state transition.
    TEST_ASSERT_EQUAL_INT(static_cast<int>(decision.after.processState.state),
                          static_cast<int>(current.processState.state));
}

ActuationEvidence freshStartSafetyInput(
    RunPersistenceLoadStatus loadStatus,
    const RunPersistenceResult& persistenceResult, bool processApplied,
    device_platform::SensorQualitySnapshot& sensor,
    SensorSelectionRuntimeState& selection, ActuatorPlanner& planner) {
    ActuationEvidence input;
    input.bootValidationComplete = true;
    input.configurationValidated = true;
    input.configurationRecoveryStatus =
        ConfigurationRecoveryStatus::RuntimeReady;
    input.configurationServiceMode = ConfigurationServiceMode::Operational;
    input.persistenceValidated = true;
    input.persistenceLoadStatus = loadStatus;
    input.loadDisposition = RunLoadDisposition::Standby;
    input.persistenceCoordinatorState = persistenceResult.coordinatorState;
    input.explicitActivationRequested = true;
    input.activationKind = SafetyActivationKind::FreshStart;
    input.activationPersistenceResult = persistenceResult.status;
    input.processActivationApplied = processApplied;
    input.sensorEvidenceValidated = true;
    input.plannerEvidenceValidated = true;
    input.thermalSafety = ThermalSafetyStatus::Ok;
    sensor.quality = device_platform::SensorQuality::Valid;
    selection.permission = SensorPeltierPermission::Allowed;
    input.peltierSensor = &sensor;
    input.sensorSelectionRuntime = &selection;
    input.actuatorPlanner = &planner;
    return input;
}

void test_fresh_start_bridge_reaches_safety_only_after_real_apply() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(loaded.status));

    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    ActuatorPlanner planner(bridgeActuatorPlannerParameters());
    device_platform::SensorQualitySnapshot sensor;
    SensorSelectionRuntimeState selection;

    RunCommandState current;
    current.processState.state = ProcessState::Standby;
    const auto decision = startDecision(current, 1232U);
    TEST_ASSERT_TRUE(decision.proposed());

    RunPersistenceResult notApplied;
    notApplied.status = RunPersistenceResultStatus::WriteFailed;
    notApplied.coordinatorState = RunPersistenceCoordinatorState::ReadyEmpty;
    auto beforeApply = freshStartSafetyInput(loaded.status, notApplied, false,
                                             sensor, selection, planner);
    const auto beforeCommit = ActuationInterlock::evaluate(beforeApply);
    TEST_ASSERT_TRUE(beforeCommit.permission ==
                     ActuatorSafetyGateStatus::Unresolved);
    TEST_ASSERT_TRUE(beforeApply.loadDisposition ==
                     RunLoadDisposition::Standby);

    const auto applied = application.persistFreshStartCommand(
        current, decision, trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(applied.status));
    TEST_ASSERT_TRUE(current.activeProgramRun.has_value());
    TEST_ASSERT_TRUE(current.processState.state != ProcessState::Standby);

    auto afterApply = freshStartSafetyInput(loaded.status, applied, true,
                                            sensor, selection, planner);
    const auto allowed = ActuationInterlock::evaluate(afterApply);
    TEST_ASSERT_TRUE(allowed.permission == ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(afterApply.loadDisposition == RunLoadDisposition::Standby);
    TEST_ASSERT_TRUE(afterApply.activationKind ==
                     SafetyActivationKind::FreshStart);
}

void test_fresh_start_bridge_write_error_and_unresolved_unknown_never_allow() {
    using Fault = SequencedWriteStore::WriteFault;

    SequencedWriteStore writeErrorStore;
    RunPersistenceCoordinator writeErrorCoordinator(
        writeErrorStore, device_platform::StorageEpoch(1U),
        RunCheckpointSchedule{});
    const auto writeErrorLoad = writeErrorCoordinator.loadAndInitialize();
    TargetQualificationEvaluator writeErrorEvaluator;
    TemperatureController writeErrorController(bridgeTemperatureParameters(),
                                               bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator writeErrorApplication(
        writeErrorCoordinator, writeErrorController, writeErrorEvaluator);
    RunCommandState writeErrorState;
    writeErrorState.processState.state = ProcessState::Standby;
    writeErrorStore.faultAt(writeErrorStore.writeCount() + 1U,
                            Fault::FailBeforeBegin);
    const auto writeError = writeErrorApplication.persistFreshStartCommand(
        writeErrorState, startDecision(writeErrorState, 1233U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(writeError.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(writeErrorState.processState.state));

    ActuatorPlanner writeErrorPlanner(bridgeActuatorPlannerParameters());
    device_platform::SensorQualitySnapshot writeErrorSensor;
    SensorSelectionRuntimeState writeErrorSelection;
    auto writeErrorInput = freshStartSafetyInput(
        writeErrorLoad.status, writeError, false, writeErrorSensor,
        writeErrorSelection, writeErrorPlanner);
    const auto writeErrorEvaluation =
        ActuationInterlock::evaluate(writeErrorInput);
    TEST_ASSERT_TRUE(writeErrorEvaluation.permission ==
                     ActuatorSafetyGateStatus::Unresolved);
    TEST_ASSERT_TRUE(writeErrorInput.loadDisposition ==
                     RunLoadDisposition::Standby);

    SequencedWriteStore unknownStore;
    RunPersistenceCoordinator unknownCoordinator(
        unknownStore, device_platform::StorageEpoch(2U),
        RunCheckpointSchedule{});
    const auto unknownLoad = unknownCoordinator.loadAndInitialize();
    TargetQualificationEvaluator unknownEvaluator;
    TemperatureController unknownController(bridgeTemperatureParameters(),
                                            bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator unknownApplication(
        unknownCoordinator, unknownController, unknownEvaluator);
    RunCommandState unknownState;
    unknownState.processState.state = ProcessState::Standby;
    const auto unknownWrite = unknownStore.writeCount() + 1U;
    unknownStore.unknownWithoutCommitAt(unknownWrite);
    unknownStore.readFaultAt(unknownWrite,
                             SequencedWriteStore::ReadFault::ReadError);
    const auto unknown = unknownApplication.persistFreshStartCommand(
        unknownState, startDecision(unknownState, 1234U),
        trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(unknown.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(unknownState.processState.state));

    ActuatorPlanner unknownPlanner(bridgeActuatorPlannerParameters());
    device_platform::SensorQualitySnapshot unknownSensor;
    SensorSelectionRuntimeState unknownSelection;
    auto unknownInput =
        freshStartSafetyInput(unknownLoad.status, unknown, false, unknownSensor,
                              unknownSelection, unknownPlanner);
    const auto unknownEvaluation = ActuationInterlock::evaluate(unknownInput);
    TEST_ASSERT_TRUE(unknownEvaluation.faultCode ==
                     FaultCode::RunPersistenceUntrusted);
    TEST_ASSERT_TRUE(unknownEvaluation.permission ==
                     ActuatorSafetyGateStatus::Unresolved);
}

void test_recovery_candidate_cannot_change_active_run_planner_snapshot() {
    // Recovery without a persisted snapshot remains actor-free; no live
    // planner configuration is consulted as a fallback.
    {
        SequencedWriteStore absentStore;
        RunPersistenceCoordinator absentCoordinator(
            absentStore, device_platform::StorageEpoch(1U),
            RunCheckpointSchedule{});
        static_cast<void>(absentCoordinator.loadAndInitialize());
        auto absentCurrent = persistedFermentingRun(absentCoordinator, 1233U);
        auto absentCandidate = absentCurrent;
        ++absentCandidate.runRevision;
        const auto absentPersisted = absentCoordinator.persistRecoveryCandidate(
            absentCurrent, absentCandidate,
            RunCheckpointTime{
                absentCurrent.processState.stateEnteredAtMillis + 1'000U,
                1'700'000'001LL});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(absentPersisted.status));
        TEST_ASSERT_FALSE(
            absentCurrent.actuatorPlannerParametersSnapshot.has_value());
    }

    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto current = persistedFermentingRun(coordinator, 1234U);
    current.actuatorPlannerParametersSnapshot =
        bridgeActuatorPlannerParameters();
    auto unchanged = current;
    ++unchanged.runRevision;
    const auto persisted = coordinator.persistRecoveryCandidate(
        current, unchanged,
        RunCheckpointTime{current.processState.stateEnteredAtMillis + 1'000U,
                          1'700'000'001LL});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(persisted.status));
    TEST_ASSERT_TRUE(current.actuatorPlannerParametersSnapshot.has_value());

    auto mutated = current;
    ++mutated.runRevision;
    mutated.actuatorPlannerParametersSnapshot->minimumOnMillis += 1U;
    const auto writesBeforeMutation = store.writeCount();
    const auto rejectedMutation = coordinator.persistRecoveryCandidate(
        current, mutated,
        RunCheckpointTime{current.processState.stateEnteredAtMillis + 2'000U,
                          1'700'000'002LL});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(rejectedMutation.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceTechnicalReason::InvalidProjection),
        static_cast<int>(rejectedMutation.technicalReason));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeMutation),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_UINT64(
        2'000U, current.actuatorPlannerParametersSnapshot->minimumOnMillis);

    auto removed = current;
    ++removed.runRevision;
    removed.actuatorPlannerParametersSnapshot.reset();
    const auto writesBeforeRemoval = store.writeCount();
    const auto rejectedRemoval = coordinator.persistRecoveryCandidate(
        current, removed,
        RunCheckpointTime{current.processState.stateEnteredAtMillis + 3'000U,
                          1'700'000'003LL});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::InvalidDecision),
        static_cast<int>(rejectedRemoval.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBeforeRemoval),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_TRUE(current.actuatorPlannerParametersSnapshot.has_value());
}

void test_discarded_no_active_run_can_use_real_fresh_start_bridge() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(readyActiveRunWithSensorSelection(seed, 1235U));
    store.restart();

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    auto current = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(current.has_value());

    TargetQualificationEvaluator evaluator;
    TemperatureController controller(bridgeTemperatureParameters(),
                                     bridgeTemperaturePolicy());
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);
    const auto discarded = application.reconcileR1LoadedRun(
        loaded, *current, trustedCheckpointTime(700000U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(discarded.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(current->processState.state));

    const auto decision = startDecision(*current, 1236U, 700100U);
    const auto started = application.persistFreshStartCommand(
        *current, decision, trustedCheckpointTime(700100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(started.status));
    TEST_ASSERT_TRUE(current->activeProgramRun.has_value());

    ActuatorPlanner planner(bridgeActuatorPlannerParameters());
    device_platform::SensorQualitySnapshot sensor;
    SensorSelectionRuntimeState selection;
    auto input =
        freshStartSafetyInput(RunPersistenceLoadStatus::NoActiveRun, started,
                              true, sensor, selection, planner);
    const auto evaluation = ActuationInterlock::evaluate(input);
    TEST_ASSERT_TRUE(evaluation.permission ==
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(input.loadDisposition == RunLoadDisposition::Standby);
}

RunCommandState checkpointCurrentFermenting(
    RunPersistenceCoordinator& coordinator, CommandId startId,
    std::uint32_t liveSeconds, std::int64_t checkpointUtc,
    CompletionMode completionMode, std::uint32_t durationMinutes) {
    auto state = persistedFermentingRunWithCompletion(
        coordinator, startId, completionMode, durationMinutes);
    const auto checkpointMillis =
        state.processState.stateEnteredAtMillis +
        static_cast<std::uint64_t>(liveSeconds) * 1000U;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(
            coordinator
                .checkpointPeriodic(
                    state, RunCheckpointTime{checkpointMillis, checkpointUtc})
                .status));
    return state;
}

RunCommandState restoreCurrentForR1(SequencedWriteStore& store,
                                    RunPersistenceCoordinator& coordinator) {
    store.restart();
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(loaded.status));
    TEST_ASSERT_TRUE(loaded.snapshot.has_value());
    const auto restored = restoreRunPersistenceSnapshot(*loaded.snapshot);
    TEST_ASSERT_TRUE(restored.has_value());
    return *restored;
}

R1RecoveryEvaluation evaluateR1PersistedPrior(
    const std::optional<TaggedPriorBootPhaseElapsed>& prior,
    std::uint32_t liveSeconds = 1U, std::int64_t checkpointUtc = 1'000) {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedFermentingRunWithCompletion(
        seed, 12430U, CompletionMode::FinishWithoutCooling, 120U);
    auto candidate = state;
    candidate.priorBootPhaseElapsed = prior;
    ++candidate.runRevision;
    const auto checkpointMillis =
        state.processState.stateEnteredAtMillis +
        static_cast<std::uint64_t>(liveSeconds) * 1'000U;
    const auto persisted = seed.persistRecoveryCandidate(
        state, candidate, RunCheckpointTime{checkpointMillis, checkpointUtc});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(persisted.status));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    return coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, checkpointUtc});
}

void test_r1_new_start_requires_trusted_utc_at_application_boundary() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    TargetQualificationEvaluator evaluator;
    TemperatureController controller({}, {});
    TemperatureControlApplicationOrchestrator application(
        coordinator, controller, evaluator);

    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto decision = startDecision(state, 12'600U);
    const auto writesBefore = store.writeCount();
    const auto rejected = application.persistFreshStartCommand(
        state, decision, RunCheckpointTime{100U, std::nullopt});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(rejected.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceTechnicalReason::TrustedAbsoluteTimeRequired),
        static_cast<int>(rejected.technicalReason));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(state.processState.state));

    const auto accepted = application.persistFreshStartCommand(
        state, decision, trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(accepted.status));
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    const auto current =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
    const auto bytes =
        store.read(slotKey(current.slot == 0U ? "rc0" : "rc1"), 8240U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(bytes.status));
    const auto envelope = device_platform::decodeEnvelope(bytes.value);
    TEST_ASSERT_TRUE(envelope.envelope.has_value());
    TEST_ASSERT_TRUE(envelope.envelope->utcUnixSeconds.has_value());
}

void test_r1_periodic_fermenting_checkpoint_skips_without_trusted_utc() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{1U});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = persistedFermentingRun(coordinator, 12'601U);
    const auto before =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
    const auto dueMillis = state.processState.stateEnteredAtMillis + 60'000U;
    const auto writesBefore = store.writeCount();

    const auto skipped = coordinator.checkpointPeriodic(
        state, RunCheckpointTime{dueMillis, std::nullopt});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(skipped.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceTechnicalReason::TrustedAbsoluteTimeRequired),
        static_cast<int>(skipped.technicalReason));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_UINT64(
        before.checkpointRevision,
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator)
            .checkpointRevision);

    // The skipped attempt did not confirm the schedule.  The same due point
    // is therefore still eligible once trusted UTC is available again.
    const auto written = coordinator.checkpointPeriodic(
        state, RunCheckpointTime{dueMillis, 1'700'000'660LL});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(written.status));
    const auto after =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);
    TEST_ASSERT_TRUE(before.checkpointRevision != after.checkpointRevision);
    const auto bytes =
        store.read(slotKey(after.slot == 0U ? "rc0" : "rc1"), 8240U);
    const auto envelope = device_platform::decodeEnvelope(bytes.value);
    TEST_ASSERT_TRUE(envelope.envelope.has_value());
    TEST_ASSERT_TRUE(envelope.envelope->utcUnixSeconds.has_value());
}

void test_r1_time_trust_gap_retains_current_for_recovery() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{1U});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedFermentingRun(seed, 12'602U);
    const auto retained =
        RunPersistenceCoordinatorTestAccess::currentReference(seed);
    const auto retainedFallback =
        RunPersistenceCoordinatorTestAccess::fallbackReferenceOptional(seed);
    const auto dueMillis = state.processState.stateEnteredAtMillis + 60'000U;
    const auto skipped = seed.checkpointPeriodic(
        state, RunCheckpointTime{dueMillis, std::nullopt});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(skipped.status));
    TEST_ASSERT_EQUAL_UINT64(
        retained.checkpointRevision,
        RunPersistenceCoordinatorTestAccess::currentReference(seed)
            .checkpointRevision);
    const auto fallbackAfterSkip =
        RunPersistenceCoordinatorTestAccess::fallbackReferenceOptional(seed);
    TEST_ASSERT_EQUAL(retainedFallback.has_value(),
                      fallbackAfterSkip.has_value());
    if (retainedFallback.has_value() && fallbackAfterSkip.has_value()) {
        TEST_ASSERT_EQUAL_UINT(retainedFallback->slot, fallbackAfterSkip->slot);
        TEST_ASSERT_EQUAL_UINT64(retainedFallback->checkpointRevision,
                                 fallbackAfterSkip->checkpointRevision);
    }

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{1U});
    auto current = restoreCurrentForR1(store, coordinator);
    const auto recovered = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(recovered.disposition));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(current.processState.state));
}

void test_r1_fermenting_mutation_requires_trusted_utc_before_apply() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = persistedFermentingRun(coordinator, 12'603U);
    const auto beforeRevision = state.runRevision;
    const auto beforeReference =
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator);

    RunAdjustmentCommandRequest adjustment;
    adjustment.envelope = {12'604U,
                           CommandSource::LocalDisplay,
                           state.processState.stateEnteredAtMillis + 1U,
                           state.processState.transitionSequence,
                           state.runRevision,
                           std::nullopt,
                           std::nullopt,
                           true,
                           std::nullopt};
    adjustment.remainingDurationMinutes = 80U;
    const auto decision = decideRunAdjustment(state, adjustment);
    TEST_ASSERT_TRUE(decision.proposed());

    const auto rejected = coordinator.persistCommand(
        state, decision,
        RunCheckpointTime{adjustment.envelope.monotonicMillis, std::nullopt});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(rejected.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            RunPersistenceTechnicalReason::TrustedAbsoluteTimeRequired),
        static_cast<int>(rejected.technicalReason));
    TEST_ASSERT_EQUAL_UINT32(beforeRevision, state.runRevision);
    TEST_ASSERT_EQUAL_UINT64(
        beforeReference.checkpointRevision,
        RunPersistenceCoordinatorTestAccess::currentReference(coordinator)
            .checkpointRevision);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(state.processState.state));

    const auto accepted = coordinator.persistCommand(
        state, decision,
        RunCheckpointTime{adjustment.envelope.monotonicMillis,
                          1'700'000'600LL});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(accepted.status));
    TEST_ASSERT_TRUE(state.runRevision != beforeRevision);
}

void test_r1_terminal_stop_is_not_blocked_by_utc_guard() {
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    auto state = persistedFermentingRun(coordinator, 12'605U);
    const auto stop = stopDecision(
        state, 12'606U, state.processState.stateEnteredAtMillis + 1U);
    TEST_ASSERT_TRUE(stop.proposed());
    const auto result = coordinator.persistCommand(
        state, stop,
        RunCheckpointTime{stop.envelope.monotonicMillis, std::nullopt});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(result.status));
    TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Standby),
                          static_cast<int>(state.processState.state));
}

void test_r1_prior_phase_elapsed_requires_exact_fermenting_bounds() {
    const auto exact = evaluateR1PersistedPrior(
        TaggedPriorBootPhaseElapsed{ProcessState::Fermenting,
                                    PriorBootPhaseElapsed{600U, 600U}},
        1'200U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(exact.disposition));

    const auto missingUpper = evaluateR1PersistedPrior(
        TaggedPriorBootPhaseElapsed{ProcessState::Fermenting,
                                    PriorBootPhaseElapsed{10U, std::nullopt}});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
        static_cast<int>(missingUpper.disposition));

    const auto bounded = evaluateR1PersistedPrior(TaggedPriorBootPhaseElapsed{
        ProcessState::Fermenting, PriorBootPhaseElapsed{10U, 11U}});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
        static_cast<int>(bounded.disposition));

    // A wrong tag cannot be a valid active snapshot. It must nevertheless
    // remain fail-closed when a caller presents such a stale/mutated copy.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(
            checkpointCurrentFermenting(seed, 12431U, 1'200U, 1'000));
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        auto current = restoreCurrentForR1(store, coordinator);
        current.priorBootPhaseElapsed = TaggedPriorBootPhaseElapsed{
            ProcessState::Cooling, PriorBootPhaseElapsed{0U, 0U}};
        const auto rejected = coordinator.evaluateCurrentFermentingRecovery(
            current, RunCheckpointTime{0U, 1'000});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
            static_cast<int>(rejected.disposition));
    }

    // PartialUnknownHistory is never converted into an exact R1 phase time.
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(
            checkpointCurrentFermenting(seed, 12432U, 1'200U, 1'000));
        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        auto current = restoreCurrentForR1(store, coordinator);
        current.runProgress.basis = RunProgressBasis::PartialUnknownHistory;
        const auto rejected = coordinator.evaluateCurrentFermentingRecovery(
            current, RunCheckpointTime{0U, 1'000});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
            static_cast<int>(rejected.disposition));
    }

    const auto overflow = evaluateR1PersistedPrior(
        TaggedPriorBootPhaseElapsed{
            ProcessState::Fermenting,
            PriorBootPhaseElapsed{std::numeric_limits<std::uint32_t>::max(),
                                  std::numeric_limits<std::uint32_t>::max()}},
        1U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
        static_cast<int>(overflow.disposition));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CounterOverflow),
        static_cast<int>(overflow.persistenceResult.status));
}

void test_r1_missing_or_backwards_checkpoint_utc_fails_closed() {
    {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        auto state = persistedFermentingRunWithCompletion(
            seed, 12433U, CompletionMode::FinishWithoutCooling);
        const auto checkpointMillis =
            state.processState.stateEnteredAtMillis + 1'200'000U;
        const auto checkpoint = seed.checkpointPeriodic(
            state, trustedCheckpointTime(checkpointMillis));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
            static_cast<int>(checkpoint.status));

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        auto current = restoreCurrentForR1(store, coordinator);
        const auto writesBeforeMissingCurrentUtc = store.writeCount();
        const auto rejectedWithoutAnyUtc =
            coordinator.evaluateCurrentFermentingRecovery(
                current, trustedCheckpointTime(0U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
            static_cast<int>(rejectedWithoutAnyUtc.disposition));
        TEST_ASSERT_NOT_EQUAL(
            static_cast<int>(RecoveryDisposition::WaitingForTrustedTime),
            static_cast<int>(rejectedWithoutAnyUtc.disposition));
        TEST_ASSERT_EQUAL_UINT(
            static_cast<unsigned>(writesBeforeMissingCurrentUtc),
            static_cast<unsigned>(store.writeCount()));

        const auto rejected = coordinator.evaluateCurrentFermentingRecovery(
            current, RunCheckpointTime{0U, 1'000});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
            static_cast<int>(rejected.disposition));
    }

    // The helper evaluates at the checkpoint UTC. Recreate the same trusted
    // record with a lower current UTC to exercise the signed subtraction gate.
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12434U, 1'200U, 1'000));
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    const auto rejected = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 999});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
        static_cast<int>(rejected.disposition));
}

void test_r1_recovery_write_unknown_keeps_ram_fail_closed() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12435U, 1'200U, 1'000));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    const auto before = current;
    const auto unknownWrite = store.writeCount() + 1U;
    store.unknownWithoutCommitAt(unknownWrite);
    store.readFaultAt(unknownWrite, SequencedWriteStore::ReadFault::ReadError);
    const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
        static_cast<int>(evaluation.disposition));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::PersistenceIndeterminate),
        static_cast<int>(evaluation.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_UINT32(before.runRevision, current.runRevision);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::BlockedIndeterminate),
        static_cast<int>(coordinator.state()));
}

void test_r1_adjust_run_rebases_phase_timer_without_observed_runtime_reuse() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedFermentingRunWithCompletion(
        seed, 12436U, CompletionMode::FinishWithoutCooling, 90U);

    RunAdjustmentCommandRequest adjustment;
    adjustment.envelope = {12437U,
                           CommandSource::LocalDisplay,
                           state.processState.stateEnteredAtMillis + 900'000U,
                           state.processState.transitionSequence,
                           state.runRevision,
                           std::nullopt,
                           std::nullopt,
                           true,
                           std::nullopt};
    adjustment.remainingDurationMinutes = 80U;
    const auto decision = decideRunAdjustment(state, adjustment);
    TEST_ASSERT_TRUE(decision.proposed());
    const auto adjusted = seed.persistCommand(
        state, decision,
        RunCheckpointTime{adjustment.envelope.monotonicMillis, 1'000});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(adjusted.status));
    TEST_ASSERT_EQUAL_UINT32(900U, state.runProgress.observedRunSeconds);
    TEST_ASSERT_TRUE(state.priorBootPhaseElapsed.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        0U, state.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);

    const auto checkpointMillis =
        state.processState.stateEnteredAtMillis + 600'000U;
    const auto checkpoint = seed.checkpointPeriodic(
        state, RunCheckpointTime{checkpointMillis, 2'000});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(checkpoint.status));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    TEST_ASSERT_EQUAL_UINT64(1'500'300U,
                             current.processState.stateEnteredAtMillis);
    const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 2'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(evaluation.disposition));
    // Current phase time is 10 minutes live after the rebaseline plus the
    // observable 10-minute wall-clock delta. The older observed total is not
    // the phase timer and therefore must not turn this into 25 minutes.
    TEST_ASSERT_EQUAL_UINT32(
        1'200U, current.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(1'500U, current.runProgress.observedRunSeconds);
}

void test_r1_legacy_recovery_fields_do_not_change_wall_clock_elapsed() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    auto state = persistedFermentingRunWithCompletion(
        seed, 12438U, CompletionMode::FinishWithoutCooling, 120U);
    auto candidate = state;
    candidate.nominalRecoveryAdjustment =
        NominalRecoveryAdjustmentState{999U, 7U, 999U};
    candidate.recoveryTemperatureEvidence = RecoveryTemperatureEvidence{
        CrossRoleEvidence{RoleTemperatureEvidence{
                              20.0, device_platform::SensorQuality::Valid},
                          {},
                          {}}};
    candidate.lastRecoveryEpisodeEvidence = RecoveryEpisodeEvidence{};
    candidate.lastRecoveryEpisodeEvidence->beforeOutage.air =
        RoleTemperatureEvidence{20.0, device_platform::SensorQuality::Valid};
    WeightedProgressState weighted;
    weighted.cumulative = WeightedProgressBounds{100U, 200U};
    weighted.coverage = WeightedProgressCoverage::Complete;
    weighted.lastApplied = WeightedProgressProvenance{
        RunSensorMode::Product, WeightedProgressConfidence::ProductPreferred,
        1U, 1U};
    candidate.runProgress.weightedProgress = weighted;
    ++candidate.runRevision;
    const auto persisted = seed.persistRecoveryCandidate(
        state, candidate,
        RunCheckpointTime{state.processState.stateEnteredAtMillis + 1'200'000U,
                          1'000});
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(persisted.status));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    TEST_ASSERT_EQUAL_UINT64(600'300U,
                             current.processState.stateEnteredAtMillis);
    const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(evaluation.disposition));
    TEST_ASSERT_EQUAL_UINT32(
        1'800U, current.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(1'200U, current.runProgress.observedRunSeconds);
}

void test_r1_current_fermenting_exact_time_keeps_observed_runtime_separate() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12401U, 1'200U, 1'000));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'600});

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(evaluation.disposition));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(evaluation.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ProcessState::Fermenting),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_UINT64(0U, current.processState.stateEnteredAtMillis);
    TEST_ASSERT_TRUE(current.priorBootPhaseElapsed.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        1'800U, current.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(
        1'800U, *current.priorBootPhaseElapsed->elapsed.upperBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(1'200U, current.runProgress.observedRunSeconds);
}

void test_r1_checkpoint_to_powerloss_gap_is_not_called_exact_outage() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12402U, 1'200U, 1'000));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    // The physical example is 4 minutes powered after checkpoint plus 6
    // minutes without power. Only the 10-minute wall-clock delta is
    // observable to this contract; the physical cut duration is unknown.
    const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(evaluation.disposition));
    TEST_ASSERT_EQUAL_UINT32(
        1'800U, current.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(1'200U, current.runProgress.observedRunSeconds);
}

void test_r1_recovery_prior_is_used_by_the_running_fsm_timer() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(
        checkpointCurrentFermenting(seed, 12403U, 1'200U, 1'000,
                                    CompletionMode::FinishWithoutCooling, 60U));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(evaluation.disposition));
    TEST_ASSERT_EQUAL_UINT32(
        1'800U, current.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);

    auto decision = decideProcessTransition(
        current.processState, &*current.processRunSnapshot, ProcessSignals{},
        TransitionRequest{}, 1'740'000U,
        current.priorBootPhaseElapsed->elapsed);
    TEST_ASSERT_FALSE(decision.proposed());
    decision = decideProcessTransition(
        current.processState, &*current.processRunSnapshot, ProcessSignals{},
        TransitionRequest{}, 1'800'000U,
        current.priorBootPhaseElapsed->elapsed);
    TEST_ASSERT_TRUE(decision.proposed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(TransitionReason::FermentationCompleted),
        static_cast<int>(decision.reason));
}

void test_r1_multiple_reboots_keep_phase_and_observed_time_distinct() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12404U, 1'200U, 1'000));

    RunPersistenceCoordinator firstRecovery(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto first = restoreCurrentForR1(store, firstRecovery);
    const auto firstEvaluation =
        firstRecovery.evaluateCurrentFermentingRecovery(
            first, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(firstEvaluation.disposition));
    TEST_ASSERT_EQUAL_UINT32(
        1'800U, first.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(1'200U, first.runProgress.observedRunSeconds);

    // The ordinary periodic checkpoint does not write every sensor-cycle
    // delta into observedRunSeconds. The next R1 evaluation folds this boot's
    // live segment once, while phase time starts from the exact prior offset.
    const auto secondCheckpoint = firstRecovery.checkpointPeriodic(
        first, RunCheckpointTime{900'000U, 1'900});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(secondCheckpoint.status));

    RunPersistenceCoordinator secondRecovery(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto second = restoreCurrentForR1(store, secondRecovery);
    const auto secondEvaluation =
        secondRecovery.evaluateCurrentFermentingRecovery(
            second, RunCheckpointTime{0U, 2'200});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(secondEvaluation.disposition));
    TEST_ASSERT_EQUAL_UINT32(
        3'000U, second.priorBootPhaseElapsed->elapsed.lowerBoundSeconds);
    TEST_ASSERT_EQUAL_UINT32(2'100U, second.runProgress.observedRunSeconds);
}

void test_r1_recovery_completion_modes_use_normal_fsm_semantics() {
    const std::array<CompletionMode, 4> modes = {
        CompletionMode::FinishWithoutCooling, CompletionMode::CoolThenFinish,
        CompletionMode::CoolAndHoldForDuration,
        CompletionMode::CoolAndHoldUntilManualStop};
    const std::array<ProcessState, 4> expected = {
        ProcessState::Completed, ProcessState::Cooling, ProcessState::Cooling,
        ProcessState::Cooling};

    for (std::size_t index = 0U; index < modes.size(); ++index) {
        SequencedWriteStore store;
        RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                       RunCheckpointSchedule{});
        static_cast<void>(seed.loadAndInitialize());
        static_cast<void>(checkpointCurrentFermenting(
            seed, static_cast<CommandId>(12410U + index), 600U, 1'000,
            modes[index], 1U));

        RunPersistenceCoordinator coordinator(
            store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
        auto current = restoreCurrentForR1(store, coordinator);
        const auto evaluation = coordinator.evaluateCurrentFermentingRecovery(
            current, RunCheckpointTime{0U, 1'000});
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
            static_cast<int>(evaluation.disposition));
        TEST_ASSERT_EQUAL_INT(static_cast<int>(expected[index]),
                              static_cast<int>(current.processState.state));
        TEST_ASSERT_FALSE(current.priorBootPhaseElapsed.has_value());
    }
}

void test_r1_time_pending_is_ram_only_and_rechecks_same_revision() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12420U, 1'200U, 1'000));

    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, coordinator);
    const auto before = current;
    const auto writesBefore = store.writeCount();
    const auto pending = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, std::nullopt});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::WaitingForTrustedTime),
        static_cast<int>(pending.disposition));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::RecoveryPending),
        static_cast<int>(pending.persistenceResult.status));
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                           static_cast<unsigned>(store.writeCount()));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(before.processState.state),
                          static_cast<int>(current.processState.state));
    TEST_ASSERT_EQUAL_UINT32(before.runRevision, current.runRevision);

    const auto resumed = coordinator.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(resumed.disposition));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(resumed.persistenceResult.status));
}

void test_r1_pending_revision_change_is_fail_closed() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12421U, 1'200U, 1'000));

    RunPersistenceCoordinator waiting(store, device_platform::StorageEpoch(1U),
                                      RunCheckpointSchedule{});
    auto current = restoreCurrentForR1(store, waiting);
    const auto pending = waiting.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, std::nullopt});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::WaitingForTrustedTime),
        static_cast<int>(pending.disposition));

    RunPersistenceCoordinator writer(store, device_platform::StorageEpoch(1U),
                                     RunCheckpointSchedule{});
    auto writerCurrent = restoreCurrentForR1(store, writer);
    const auto advanced = writer.evaluateCurrentFermentingRecovery(
        writerCurrent, RunCheckpointTime{0U, 1'600});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(advanced.disposition));

    const auto stale = waiting.evaluateCurrentFermentingRecovery(
        current, RunCheckpointTime{0U, 1'700});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::RecoveryRejectedOrFailClosed),
        static_cast<int>(stale.disposition));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::StaleDecision),
        static_cast<int>(stale.persistenceResult.status));
}

void test_r1_application_waits_for_utc_and_rechecks_without_user_confirmation() {
    SequencedWriteStore store;
    RunPersistenceCoordinator seed(store, device_platform::StorageEpoch(1U),
                                   RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    static_cast<void>(checkpointCurrentFermenting(seed, 12422U, 1'200U, 1'000));
    store.restart();

    device_platform::DevicePlatform platform;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource timeSource;
    fermentation::FermentationApplication application;
    TEST_ASSERT_TRUE(platform.begin({true}));
    TEST_ASSERT_TRUE(
        application.begin(platform, store, timeZoneResolver, timeSource));
    TEST_ASSERT_TRUE(application.ready());
    TEST_ASSERT_TRUE(application.recoveryDisposition().has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::WaitingForTrustedTime),
        static_cast<int>(*application.recoveryDisposition()));
    TEST_ASSERT_TRUE(application.publishedProcessState().has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::RecoveryEvaluation),
        static_cast<int>(application.publishedProcessState()->state));

    timeSource.setUnixTimeSeconds(1'600);
    application.update();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RecoveryDisposition::CurrentRunRecoverable),
        static_cast<int>(*application.recoveryDisposition()));
    TEST_ASSERT_TRUE(application.publishedProcessState().has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(ProcessState::Fermenting),
        static_cast<int>(application.publishedProcessState()->state));
}

void test_issue144_empty_store_allocates_hwm_and_restarts_after_one() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    const auto epoch = device_platform::StorageEpoch{41U};
    RunPersistenceCoordinator coordinator(store, epoch,
                                          RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(loaded.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceCoordinatorState::ReadyEmpty),
        static_cast<int>(coordinator.state()));
    TEST_ASSERT_TRUE(coordinator.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(0U, *coordinator.commandIdHighWater());

    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto first = startDecision(state, 1U, 100U);
    const auto applied =
        coordinator.persistCommand(state, first, trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(applied.status));
    const auto headBytes = store.read(slotKey("rh0"), 256U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(headBytes.status));
    const auto head = decodeRunPersistenceHead(headBytes.value, epoch);
    TEST_ASSERT_TRUE(head.has_value());
    TEST_ASSERT_TRUE(head->commandIdHighWater.has_value());
    TEST_ASSERT_EQUAL_UINT64(1U, *head->commandIdHighWater);

    store.restart();
    RunPersistenceCoordinator restarted(store, epoch, RunCheckpointSchedule{});
    const auto restartedLoad = restarted.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceLoadStatus::Current),
                          static_cast<int>(restartedLoad.status));
    TEST_ASSERT_TRUE(restarted.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(1U, *restarted.commandIdHighWater());
    auto next =
        ApplicationRunIdentity::create(epoch, restarted.commandIdHighWater());
    TEST_ASSERT_TRUE(next.has_value());
    auto allocator = std::move(*next);
    TEST_ASSERT_EQUAL_UINT64(
        2U, ApplicationRunIdentityTestAccess::allocate(allocator).commandId());
}

void test_issue144_legacy_hwm_unknown_blocks_new_command() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    const auto epoch = device_platform::StorageEpoch{42U};
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    std::array<CommandId, kMaximumPersistedRunCommandIds> ids{};
    for (std::size_t index = 0U; index < ids.size(); ++index)
        ids[index] = static_cast<CommandId>(index + 1U);
    const auto snapshot = makeRunPersistenceSnapshot(
        state, ids, ids.size(), RunCheckpointTrigger::Command,
        trustedCheckpointTime(100U), 5U);
    TEST_ASSERT_TRUE(snapshot.has_value());
    const auto record = encodeCheckpointForTest(*snapshot, epoch, 3U, 1U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(store.write(slotKey("rc0"), record)));
    RunPersistenceRawRecord raw;
    TEST_ASSERT_TRUE(decodeRunPersistenceRecordInto(record, epoch, raw));
    const auto reference = makeRunCheckpointReference(0U, raw, epoch);
    const auto head = encodeLegacyHeadForTest(reference, epoch);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(store.write(slotKey("rh0"), head)));

    RunPersistenceCoordinator coordinator(store, epoch,
                                          RunCheckpointSchedule{});
    const auto loaded = coordinator.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(loaded.status));
    TEST_ASSERT_FALSE(coordinator.commandIdHighWater().has_value());
    const auto rejected = coordinator.persistCommand(
        state, startDecision(state, 33U, 200U), trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(rejected.status));
}

void test_issue144_committed_maximum_hwm_fails_closed_on_next_command() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    const auto epoch = device_platform::StorageEpoch{42U};
    RunPersistenceCoordinator coordinator(store, epoch,
                                          RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    constexpr CommandId maximum = std::numeric_limits<CommandId>::max();
    const auto first =
        coordinator.persistCommand(state, startDecision(state, maximum, 100U),
                                   trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(first.status));
    TEST_ASSERT_TRUE(coordinator.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(maximum, *coordinator.commandIdHighWater());

    StopRequest stopRequest;
    stopRequest.envelope = {1U,
                            CommandSource::LocalDisplay,
                            200U,
                            state.processState.transitionSequence,
                            state.runRevision,
                            std::nullopt,
                            std::nullopt,
                            true,
                            std::nullopt};
    stopRequest.option = StopOption::AbortAndTurnOff;
    const auto stopped = decideStop(state, stopRequest);
    TEST_ASSERT_TRUE(stopped.proposed());
    const auto rejected =
        coordinator.persistCommand(state, stopped, trustedCheckpointTime(200U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CounterOverflow),
        static_cast<int>(rejected.status));
}

void test_issue144_periodic_checkpoint_keeps_committed_hwm_not_fifo_max() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    const auto epoch = device_platform::StorageEpoch{43U};
    RunPersistenceCoordinator seed(store, epoch, RunCheckpointSchedule{});
    static_cast<void>(seed.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(seed.persistCommand(state,
                                             startDecision(state, 1000U, 100U),
                                             trustedCheckpointTime(100U))
                             .status));
    TEST_ASSERT_TRUE(state.activeProgramRun.has_value());
    for (std::size_t index = 0U; index < 33U; ++index) {
        const auto commandId = static_cast<CommandId>(1001U + index * 2U);
        StopRequest stopRequest;
        stopRequest.envelope = {
            commandId,         CommandSource::LocalDisplay,
            200U + index * 2U, state.processState.transitionSequence,
            state.runRevision, std::nullopt,
            std::nullopt,      true,
            std::nullopt};
        stopRequest.option = StopOption::AbortAndTurnOff;
        const auto stop = decideStop(state, stopRequest);
        TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandStatus::Proposed),
                              static_cast<int>(stop.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(
                seed.persistCommand(state, stop,
                                    trustedCheckpointTime(200U + index * 2U))
                    .status));
        const auto nextStartId = static_cast<CommandId>(1002U + index * 2U);
        const auto start = startDecision(state, nextStartId, 201U + index * 2U);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(
                seed.persistCommand(state, start,
                                    trustedCheckpointTime(201U + index * 2U))
                    .status));
    }
    TEST_ASSERT_TRUE(seed.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(1066U, *seed.commandIdHighWater());
    TEST_ASSERT_EQUAL_UINT(
        32U, static_cast<unsigned>(
                 RunPersistenceCoordinatorTestAccess::persistedIdCount(seed)));
    TEST_ASSERT_EQUAL_UINT64(
        1066U, RunPersistenceCoordinatorTestAccess::persistedId(seed, 31U));

    const auto before = seed.commandIdHighWater();
    const auto periodic =
        seed.checkpointPeriodic(state, trustedCheckpointTime(300'300U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::CheckpointWritten),
        static_cast<int>(periodic.status));
    TEST_ASSERT_TRUE(before.has_value());
    TEST_ASSERT_TRUE(seed.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(*before, *seed.commandIdHighWater());
}

void test_issue144_authorized_epoch_handoff_restarts_identity_at_one() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    const auto oldEpoch = device_platform::StorageEpoch{50U};
    const auto newEpoch = device_platform::StorageEpoch{51U};
    RunPersistenceCoordinator oldCoordinator(store, oldEpoch,
                                             RunCheckpointSchedule{});
    static_cast<void>(oldCoordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(oldCoordinator
                             .persistCommand(state,
                                             startDecision(state, 9U, 100U),
                                             trustedCheckpointTime(100U))
                             .status));
    store.restart();

    RunPersistenceCoordinator handoff(store, newEpoch, RunCheckpointSchedule{});
    auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
        oldEpoch, newEpoch);
    const auto prepared = handoff.prepareAuthorizedEpochHandoff(proof);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(prepared.persistenceResult.status));
    TEST_ASSERT_TRUE(prepared.evidence.has_value());
    RunPersistenceCoordinatorTestAccess::promoteHandoffProof(proof);
    const auto applied = handoff.finalizeAuthorizedEpochHandoff(proof);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(applied.persistenceResult.status));
    TEST_ASSERT_TRUE(applied.evidence.has_value());
    const auto repeated = handoff.finalizeAuthorizedEpochHandoff(proof);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(repeated.persistenceResult.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceDurability::Unchanged),
        static_cast<int>(repeated.persistenceResult.durability));
    const auto loaded = handoff.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoActiveRun),
        static_cast<int>(loaded.status));
    TEST_ASSERT_TRUE(handoff.commandIdHighWater().has_value());
    TEST_ASSERT_EQUAL_UINT64(0U, *handoff.commandIdHighWater());
    auto identity =
        ApplicationRunIdentity::create(newEpoch, handoff.commandIdHighWater());
    TEST_ASSERT_TRUE(identity.has_value());
    auto allocator = std::move(*identity);
    TEST_ASSERT_EQUAL_UINT64(
        1U, ApplicationRunIdentityTestAccess::allocate(allocator).commandId());
}

void test_issue144_foreign_epoch_and_failed_handoff_stay_fail_closed() {
    device_platform_test_support::SimulatedPersistentStateStore store;
    const auto oldEpoch = device_platform::StorageEpoch{60U};
    const auto newEpoch = device_platform::StorageEpoch{61U};
    RunPersistenceCoordinator oldCoordinator(store, oldEpoch,
                                             RunCheckpointSchedule{});
    static_cast<void>(oldCoordinator.loadAndInitialize());
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(oldCoordinator
                             .persistCommand(state,
                                             startDecision(state, 4U, 100U),
                                             trustedCheckpointTime(100U))
                             .status));
    store.restart();

    RunPersistenceCoordinator foreign(store, device_platform::StorageEpoch{62U},
                                      RunCheckpointSchedule{});
    const auto foreignLoad = foreign.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::ForeignEpoch),
        static_cast<int>(foreignLoad.status));
    TEST_ASSERT_FALSE(foreign.commandIdHighWater().has_value());

    RunPersistenceCoordinator failed(store, newEpoch, RunCheckpointSchedule{});
    store.setNextWriteFault(
        device_platform_test_support::SimulatedPersistentStateStore::
            WriteFault::FailBeforeBegin);
    const auto failure = failed.prepareAuthorizedEpochHandoff(
        RunPersistenceCoordinatorTestAccess::epochHandoffProof(oldEpoch,
                                                               newEpoch));
    TEST_ASSERT_NOT_EQUAL(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(failure.persistenceResult.status));
    store.restart();
    RunPersistenceCoordinator afterFailure(store, newEpoch,
                                           RunCheckpointSchedule{});
    const auto afterFailureLoad = afterFailure.loadAndInitialize();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::ForeignEpoch),
        static_cast<int>(afterFailureLoad.status));
    TEST_ASSERT_FALSE(afterFailure.commandIdHighWater().has_value());
}

void seedHandoffSource(SequencedWriteStore& store,
                       device_platform::StorageEpoch oldEpoch) {
    RunPersistenceCoordinator source(store, oldEpoch, RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(source.loadAndInitialize().status));
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    const auto committed = source.persistCommand(
        state, startDecision(state, 19U, 100U), trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(committed.status));
    store.restart();
}

std::string makePreparedHeadForTest(device_platform::StorageEpoch epoch) {
    SequencedWriteStore store;
    RunPersistenceCoordinator source(store, epoch, RunCheckpointSchedule{});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceLoadStatus::NoPersistedRun),
        static_cast<int>(source.loadAndInitialize().status));
    RunCommandState state;
    state.processState.state = ProcessState::Standby;
    // A non-periodic mutation writes PreparedHead before its checkpoint slot.
    // Stop at the slot so the store retains a codec-valid Prepared head.
    store.faultAt(2U, SequencedWriteStore::WriteFault::FailBeforeBegin);
    const auto interrupted = source.persistCommand(
        state, startDecision(state, 23U, 100U), trustedCheckpointTime(100U));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::WriteFailed),
        static_cast<int>(interrupted.status));
    const auto head = store.read(slotKey("rh0"), 256U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(head.status));
    const auto decoded = decodeRunPersistenceHead(head.value, epoch);
    TEST_ASSERT_TRUE(decoded.has_value());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceHeadState::Prepared),
                          static_cast<int>(decoded->state));
    return head.value;
}

std::string toHexForTest(const std::string& bytes) {
    static const char digits[] = "0123456789abcdef";
    std::string hex;
    for (const char byte : bytes) {
        const auto value = static_cast<unsigned char>(byte);
        hex.push_back(digits[value >> 4U]);
        hex.push_back(digits[value & 0x0FU]);
    }
    return hex;
}

void test_issue192_handoff_target_bytes_are_stable() {
    const auto oldEpoch = device_platform::StorageEpoch{60U};
    const auto newEpoch = device_platform::StorageEpoch{61U};
    SequencedWriteStore store;
    seedHandoffSource(store, oldEpoch);
    RunPersistenceCoordinator handoff(store, newEpoch, RunCheckpointSchedule{});
    auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
        oldEpoch, newEpoch);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(handoff.prepareAuthorizedEpochHandoff(proof)
                             .persistenceResult.status));
    RunPersistenceCoordinatorTestAccess::promoteHandoffProof(proof);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(handoff.finalizeAuthorizedEpochHandoff(proof)
                             .persistenceResult.status));

    const auto slot0 = store.read(slotKey("rc0"), 8240U);
    const auto slot1 = store.read(slotKey("rc1"), 8240U);
    const auto head = store.read(slotKey("rh0"), 256U);
    // Golden bytes of the empty-run handoff target for epoch 61; the wire
    // format must not change when the target construction is refactored.
    const std::string expectedSlot0 =
        "445052460001000700000007000000000000003d00000000000000010000003f"
        "0066471665030100000000000000000005000000000000030000000000000000"
        "0000000000000000000000000001000000000200020002000000000000000100"
        "00000000";
    const std::string expectedSlot1 =
        "445052460001000700000007000000000000003d00000000000000020000003f"
        "00c23994a0030100000000000000000005000000000000030000000000000000"
        "0000000000000000000000000001000000000200020002000000000000000100"
        "00000000";
    const std::string expectedHead =
        "445052460001000800000007000000000000003d000000000000000100000029"
        "007eb002a7020000000007000000000000003d00000000000000010000003fb6"
        "1442210300010000000000000000";
    TEST_ASSERT_EQUAL_STRING(expectedSlot0.c_str(),
                             toHexForTest(slot0.value).c_str());
    TEST_ASSERT_EQUAL_STRING(expectedSlot1.c_str(),
                             toHexForTest(slot1.value).c_str());
    TEST_ASSERT_EQUAL_STRING(expectedHead.c_str(),
                             toHexForTest(head.value).c_str());
}

void test_issue192_handoff_scratch_allocation_failure_fails_closed() {
    const auto oldEpoch = device_platform::StorageEpoch{62U};
    const auto newEpoch = device_platform::StorageEpoch{63U};
    const auto snapshotStore = [](SequencedWriteStore& store) {
        return std::array<std::string, 3U>{
            store.read(slotKey("rc0"), 8240U).value,
            store.read(slotKey("rc1"), 8240U).value,
            store.read(slotKey("rh0"), 256U).value};
    };
    const auto expectBlockedUnchanged = [](const RunPersistenceResult& result) {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Blocked),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceStep::CandidateApply),
            static_cast<int>(result.step));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceTechnicalReason::InvalidProjection),
            static_cast<int>(result.technicalReason));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceDurability::Unchanged),
            static_cast<int>(result.durability));
    };

    // prepare: allocation failure before any write, retry then succeeds.
    {
        SequencedWriteStore store;
        seedHandoffSource(store, oldEpoch);
        RunPersistenceCoordinator handoff(store, newEpoch,
                                          RunCheckpointSchedule{});
        auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
            oldEpoch, newEpoch);
        const auto before = snapshotStore(store);
        const auto writesBefore = store.writeCount();
        g_failedLargeNothrowNewCount = 0U;
        g_failNextLargeNothrowNew = true;
        const auto failed = handoff.prepareAuthorizedEpochHandoff(proof);
        g_failNextLargeNothrowNew = false;
        TEST_ASSERT_EQUAL_UINT(
            1U, static_cast<unsigned>(g_failedLargeNothrowNewCount));
        expectBlockedUnchanged(failed.persistenceResult);
        TEST_ASSERT_FALSE(failed.evidence.has_value());
        TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                               static_cast<unsigned>(store.writeCount()));
        TEST_ASSERT_TRUE(before == snapshotStore(store));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(handoff.prepareAuthorizedEpochHandoff(proof)
                                 .persistenceResult.status));
    }

    // finalize: allocation failure leaves the prepared state untouched and
    // the same call succeeds afterwards.
    {
        SequencedWriteStore store;
        seedHandoffSource(store, oldEpoch);
        RunPersistenceCoordinator handoff(store, newEpoch,
                                          RunCheckpointSchedule{});
        auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
            oldEpoch, newEpoch);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(handoff.prepareAuthorizedEpochHandoff(proof)
                                 .persistenceResult.status));
        RunPersistenceCoordinatorTestAccess::promoteHandoffProof(proof);
        const auto before = snapshotStore(store);
        const auto writesBefore = store.writeCount();
        g_failedLargeNothrowNewCount = 0U;
        g_failNextLargeNothrowNew = true;
        const auto failed = handoff.finalizeAuthorizedEpochHandoff(proof);
        g_failNextLargeNothrowNew = false;
        TEST_ASSERT_EQUAL_UINT(
            1U, static_cast<unsigned>(g_failedLargeNothrowNewCount));
        expectBlockedUnchanged(failed.persistenceResult);
        TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(writesBefore),
                               static_cast<unsigned>(store.writeCount()));
        TEST_ASSERT_TRUE(before == snapshotStore(store));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(handoff.finalizeAuthorizedEpochHandoff(proof)
                                 .persistenceResult.status));
    }
}

void test_issue144_committed_handoff_rejects_previous_prepared_head() {
    const auto oldEpoch = device_platform::StorageEpoch{76U};
    const auto newEpoch = device_platform::StorageEpoch{77U};
    SequencedWriteStore store;
    seedHandoffSource(store, oldEpoch);

    RunPersistenceCoordinator handoff(store, newEpoch, RunCheckpointSchedule{});
    auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
        oldEpoch, newEpoch);
    const auto prepared = handoff.prepareAuthorizedEpochHandoff(proof);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Applied),
                          static_cast<int>(prepared.persistenceResult.status));
    TEST_ASSERT_TRUE(prepared.evidence.has_value());
    RunPersistenceCoordinatorTestAccess::promoteHandoffProof(proof);

    // Model a persisted Committed bootstrap phase with both exact target
    // slots already present, but a mixed previous-epoch Prepared head.
    const auto preparedHead = makePreparedHeadForTest(oldEpoch);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreWriteStatus::Success),
        static_cast<int>(store.backing().write(slotKey("rh0"), preparedHead)));
    store.restart();

    const auto finalized = handoff.finalizeAuthorizedEpochHandoff(proof);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RunPersistenceResultStatus::Blocked),
                          static_cast<int>(finalized.persistenceResult.status));
    TEST_ASSERT_FALSE(finalized.evidence.has_value());
    const auto head = store.read(slotKey("rh0"), 256U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::StateStoreReadStatus::Success),
        static_cast<int>(head.status));
    TEST_ASSERT_EQUAL_STRING(preparedHead.c_str(), head.value.c_str());
}

void test_issue144_epoch_handoff_durability_matches_each_write_cutpoint() {
    using Fault = SequencedWriteStore::WriteFault;
    const auto oldEpoch = device_platform::StorageEpoch{70U};
    const auto newEpoch = device_platform::StorageEpoch{71U};

    for (const auto& failure : std::array<std::pair<std::size_t, Fault>, 3>{
             std::pair{1U, Fault::FailBeforeBegin},
             std::pair{2U, Fault::FailBeforeBegin},
             std::pair{3U, Fault::FailBeforeBegin}}) {
        SequencedWriteStore store;
        seedHandoffSource(store, oldEpoch);
        RunPersistenceCoordinator handoff(store, newEpoch,
                                          RunCheckpointSchedule{});
        auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
            oldEpoch, newEpoch);
        store.faultAt(failure.first, failure.second);
        RunPersistenceResult result;
        if (failure.first <= 2U) {
            const auto prepared = handoff.prepareAuthorizedEpochHandoff(proof);
            result = prepared.persistenceResult;
        } else {
            const auto prepared = handoff.prepareAuthorizedEpochHandoff(proof);
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(prepared.persistenceResult.status));
            TEST_ASSERT_TRUE(prepared.evidence.has_value());
            RunPersistenceCoordinatorTestAccess::promoteHandoffProof(proof);
            result =
                handoff.finalizeAuthorizedEpochHandoff(proof).persistenceResult;
        }
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Blocked),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(failure.first == 1U
                                 ? RunPersistenceDurability::Unchanged
                                 : RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));

        store.restart();
        RunPersistenceCoordinator retry(store, newEpoch,
                                        RunCheckpointSchedule{});
        auto retryProof =
            RunPersistenceCoordinatorTestAccess::epochHandoffProof(oldEpoch,
                                                                   newEpoch);
        if (failure.first <= 2U) {
            const auto resumed =
                retry.prepareAuthorizedEpochHandoff(retryProof);
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(resumed.persistenceResult.status));
            TEST_ASSERT_TRUE(resumed.evidence.has_value());
            RunPersistenceCoordinatorTestAccess::promoteHandoffProof(
                retryProof);
        } else {
            RunPersistenceCoordinatorTestAccess::promoteHandoffProof(
                retryProof);
        }
        const auto resumed = retry.finalizeAuthorizedEpochHandoff(retryProof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(resumed.persistenceResult.status));
    }
}

void test_issue144_epoch_handoff_power_cuts_resume_after_each_partial_write() {
    using Fault = SequencedWriteStore::WriteFault;
    const auto oldEpoch = device_platform::StorageEpoch{74U};
    const auto newEpoch = device_platform::StorageEpoch{75U};
    for (const auto powerCutWrite : {1U, 2U}) {
        SequencedWriteStore store;
        seedHandoffSource(store, oldEpoch);
        RunPersistenceCoordinator handoff(store, newEpoch,
                                          RunCheckpointSchedule{});
        auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
            oldEpoch, newEpoch);
        store.faultAt(powerCutWrite, Fault::PowerCutBeforeCommit);
        const auto interrupted = handoff.prepareAuthorizedEpochHandoff(proof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Blocked),
            static_cast<int>(interrupted.persistenceResult.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(powerCutWrite == 1U
                                 ? RunPersistenceDurability::Unchanged
                                 : RunPersistenceDurability::Changed),
            static_cast<int>(interrupted.persistenceResult.durability));

        store.restart();
        RunPersistenceCoordinator retry(store, newEpoch,
                                        RunCheckpointSchedule{});
        auto retryProof =
            RunPersistenceCoordinatorTestAccess::epochHandoffProof(oldEpoch,
                                                                   newEpoch);
        const auto resumed = retry.prepareAuthorizedEpochHandoff(retryProof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(resumed.persistenceResult.status));
        TEST_ASSERT_TRUE(resumed.evidence.has_value());
        RunPersistenceCoordinatorTestAccess::promoteHandoffProof(retryProof);
        const auto finalized = retry.finalizeAuthorizedEpochHandoff(retryProof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(finalized.persistenceResult.status));
    }
}

void test_issue144_epoch_handoff_indeterminate_write_is_honest_and_resumable() {
    const auto oldEpoch = device_platform::StorageEpoch{72U};
    const auto newEpoch = device_platform::StorageEpoch{73U};
    for (const auto unknownWrite : {1U, 2U, 3U}) {
        SequencedWriteStore store;
        seedHandoffSource(store, oldEpoch);
        RunPersistenceCoordinator handoff(store, newEpoch,
                                          RunCheckpointSchedule{});
        store.unknownWithoutCommitAt(unknownWrite);
        store.readFaultAt(unknownWrite,
                          SequencedWriteStore::ReadFault::ReadError);
        auto proof = RunPersistenceCoordinatorTestAccess::epochHandoffProof(
            oldEpoch, newEpoch);
        RunPersistenceResult result;
        if (unknownWrite <= 2U) {
            result =
                handoff.prepareAuthorizedEpochHandoff(proof).persistenceResult;
        } else {
            const auto prepared = handoff.prepareAuthorizedEpochHandoff(proof);
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(prepared.persistenceResult.status));
            TEST_ASSERT_TRUE(prepared.evidence.has_value());
            RunPersistenceCoordinatorTestAccess::promoteHandoffProof(proof);
            result =
                handoff.finalizeAuthorizedEpochHandoff(proof).persistenceResult;
        }
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Blocked),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(unknownWrite == 1U
                                 ? RunPersistenceDurability::MayHaveChanged
                                 : RunPersistenceDurability::Changed),
            static_cast<int>(result.durability));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                RunPersistenceCoordinatorState::BlockedIndeterminate),
            static_cast<int>(handoff.state()));

        store.restart();
        RunPersistenceCoordinator retry(store, newEpoch,
                                        RunCheckpointSchedule{});
        auto retryProof =
            RunPersistenceCoordinatorTestAccess::epochHandoffProof(oldEpoch,
                                                                   newEpoch);
        if (unknownWrite <= 2U) {
            const auto prepared =
                retry.prepareAuthorizedEpochHandoff(retryProof);
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(RunPersistenceResultStatus::Applied),
                static_cast<int>(prepared.persistenceResult.status));
            TEST_ASSERT_TRUE(prepared.evidence.has_value());
            RunPersistenceCoordinatorTestAccess::promoteHandoffProof(
                retryProof);
        } else {
            RunPersistenceCoordinatorTestAccess::promoteHandoffProof(
                retryProof);
        }
        const auto resumed = retry.finalizeAuthorizedEpochHandoff(retryProof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::Applied),
            static_cast<int>(resumed.persistenceResult.status));
    }
}

ProgramStartRequest borrowedStartRequest(const RunCommandState& state,
                                         CommandId id) {
    const auto value = startDecision(state, id, 1000);
    ProgramStartRequest request;
    request.envelope = value.envelope;
    request.runId = value.after.activeRunId;
    request.program = value.after.activeProgramRun->snapshot().source;
    request.sourceProgramRevision = RunProgramSourceRevision{1};
    request.sensorMode = RunSensorMode::Product;
    request.safetyAllowsStart = request.airSensorValid =
        request.coolingSensorValid = request.productSensorValid = true;
    return request;
}

void test_borrowed_value_transaction_bytes_and_complete_failure_matrix_match() {
    using Access = RunPersistenceCoordinatorTestAccess;
    using Fault = SequencedWriteStore::WriteFault;
    using Read = SequencedWriteStore::ReadFault;
    for (bool existing : {false, true})
        for (std::size_t cut = 1; cut <= 3; ++cut)
            for (unsigned failure = 0; failure < 9; ++failure) {
                SequencedWriteStore a, b;
                if (existing) {
                    commitTombstone(a.backing());
                    commitTombstone(b.backing());
                }
                RunPersistenceCoordinator ca(a,
                                             device_platform::StorageEpoch{1},
                                             RunCheckpointSchedule{});
                RunPersistenceCoordinator cb(b,
                                             device_platform::StorageEpoch{1},
                                             RunCheckpointSchedule{});
                static_cast<void>(ca.loadAndInitialize());
                static_cast<void>(cb.loadAndInitialize());
                for (auto* store : {&a, &b}) {
                    if (failure == 1)
                        store->faultAt(cut, Fault::FailBeforeBegin);
                    if (failure == 2)
                        store->faultAt(cut,
                                       Fault::PowerCutAfterCommitBeforeReturn);
                    if (failure >= 3 && failure <= 6)
                        store->unknownWithoutCommitAt(cut);
                    if (failure == 4) store->readFaultAt(cut, Read::ReadError);
                    if (failure == 5) store->readFaultAt(cut, Read::NotFound);
                    if (failure == 6)
                        store->readFaultAt(cut, Read::ForeignBytes);
                    if (failure == 7)
                        store->faultAt(cut, Fault::CapacityExceeded);
                    if (failure == 8)
                        store->faultAt(cut, Fault::PowerCutBeforeCommit);
                }
                RunCommandState x, y;
                x.processState.state = y.processState.state =
                    ProcessState::Standby;
                auto request = borrowedStartRequest(x, 9000);
                const auto value = decideProgramStart(x, request);
                auto op = Access::borrow(cb);
                TEST_ASSERT_TRUE(op.has_value());
                auto* candidate = Access::candidate(cb, *op);
                TEST_ASSERT_NOT_NULL(candidate);
                CommandDecisionView view(y, *candidate);
                decideProgramStartInto(y, request, view);
                TEST_ASSERT_TRUE(view.proposed());
                TEST_ASSERT_EQUAL_UINT32(0, y.processedCommandCount);
                const auto oldIds = Access::persistedIdCount(cb);
                const auto ra =
                    ca.persistCommand(x, value, trustedCheckpointTime(1000));
                const auto rb = Access::persistBorrowed(
                    cb, *op, y, view, trustedCheckpointTime(1000));
                TEST_ASSERT_TRUE(ra.status == rb.status && ra.step == rb.step &&
                                 ra.technicalReason == rb.technicalReason &&
                                 ra.durability == rb.durability &&
                                 ra.coordinatorState == rb.coordinatorState);
                TEST_ASSERT_EQUAL_UINT32(ra.effectCount, rb.effectCount);
                for (std::size_t i = 0; i < ra.effectCount; ++i)
                    TEST_ASSERT_TRUE(ra.effects[i] == rb.effects[i]);
                TEST_ASSERT_EQUAL_UINT32(x.commandSequence, y.commandSequence);
                TEST_ASSERT_EQUAL_UINT32(x.processedCommandCount,
                                         y.processedCommandCount);
                TEST_ASSERT_EQUAL_UINT32(x.runRevision, y.runRevision);
                TEST_ASSERT_TRUE(x.activeRunId == y.activeRunId);
                TEST_ASSERT_EQUAL(Access::persistedIdCount(ca),
                                  Access::persistedIdCount(cb));
                if (rb.status != RunPersistenceResultStatus::Applied)
                    TEST_ASSERT_EQUAL(oldIds, Access::persistedIdCount(cb));
                for (const char* name : {"rh0", "rc0", "rc1"}) {
                    const auto key =
                        *device_platform::StateStoreKey::create(name).key;
                    const auto ba = a.backing().read(key, 8240);
                    const auto bb = b.backing().read(key, 8240);
                    TEST_ASSERT_TRUE(ba.status == bb.status &&
                                     ba.value == bb.value);
                }
                op.reset();
                TEST_ASSERT_FALSE(candidate->activeProgramRun.has_value());
                TEST_ASSERT_TRUE(candidate->activeRunId.empty());
                TEST_ASSERT_TRUE(Access::borrow(cb).has_value());
            }
}

void test_borrow_reentrancy_foreign_token_and_post_commit_safety_stale() {
    using Access = RunPersistenceCoordinatorTestAccess;
    for (unsigned mutate = 0; mutate < 3; ++mutate) {
        SequencedWriteStore store, otherStore;
        RunPersistenceCoordinator c(store, device_platform::StorageEpoch{1},
                                    RunCheckpointSchedule{});
        RunPersistenceCoordinator other(otherStore,
                                        device_platform::StorageEpoch{1},
                                        RunCheckpointSchedule{});
        static_cast<void>(c.loadAndInitialize());
        static_cast<void>(other.loadAndInitialize());
        RunCommandState state;
        state.processState.state = ProcessState::Standby;
        const auto request = borrowedStartRequest(state, 55);
        const auto value = decideProgramStart(state, request);
        auto op = Access::borrow(c);
        TEST_ASSERT_TRUE(op.has_value());
        auto unrelated = Access::borrow(other);
        TEST_ASSERT_TRUE(unrelated.has_value());
        TEST_ASSERT_NULL(Access::candidate(c, *unrelated));
        unrelated.reset();
        auto* candidate = Access::candidate(c, *op);
        CommandDecisionView view(state, *candidate);
        decideProgramStartInto(state, request, view);
        unsigned callbacks = 0;
        store.afterWrite = [&](std::size_t number) {
            ++callbacks;
            TEST_ASSERT_FALSE(Access::borrow(c).has_value());
            TEST_ASSERT_TRUE(Access::borrow(other).has_value());
            const auto rejected =
                c.persistCommand(state, value, trustedCheckpointTime(1000));
            TEST_ASSERT_TRUE(rejected.status ==
                             RunPersistenceResultStatus::Busy);
            TEST_ASSERT_EQUAL_UINT32(0, state.processedCommandCount);
            TEST_ASSERT_EQUAL_UINT32(0, Access::persistedIdCount(c));
            if (number == 3 && mutate == 1)
                state.criticalSafetyEventPending = true;
            if (number == 3 && mutate == 2)
                state.sensorSelectionRuntime.phase =
                    SensorSelectionPhase::SafeLocked;
        };
        const auto result = Access::persistBorrowed(
            c, *op, state, view, trustedCheckpointTime(1000));
        TEST_ASSERT_EQUAL_UINT32(3, callbacks);
        TEST_ASSERT_TRUE(result.durability ==
                         RunPersistenceDurability::Changed);
        if (mutate == 0) {
            TEST_ASSERT_TRUE(result.status ==
                             RunPersistenceResultStatus::Applied);
            TEST_ASSERT_EQUAL_UINT32(1, state.processedCommandCount);
            TEST_ASSERT_EQUAL_UINT32(1, Access::persistedIdCount(c));
        } else {
            TEST_ASSERT_TRUE(
                result.status ==
                RunPersistenceResultStatus::PersistenceCommittedApplyFailed);
            TEST_ASSERT_FALSE(state.activeProgramRun.has_value());
            TEST_ASSERT_EQUAL_UINT32(0, state.processedCommandCount);
            TEST_ASSERT_EQUAL_UINT32(0, Access::persistedIdCount(c));
            const auto head = store.backing().read(
                *device_platform::StateStoreKey::create("rh0").key, 256);
            const auto decoded = decodeRunPersistenceHead(
                head.value, device_platform::StorageEpoch{1});
            TEST_ASSERT_TRUE(decoded.has_value() &&
                             decoded->state ==
                                 RunPersistenceHeadState::Committed);
        }
        op.reset();
        TEST_ASSERT_TRUE(Access::borrow(c).has_value());
    }
}

// A durably persisted command id wins over the RAM-only sensor path: the
// borrowed View must report AlreadyPersisted without write, live mutation or a
// new persisted id. The empty RAM id window is the controlled fixture for a
// state that no longer remembers the id (e.g. after a restart).
void test_borrowed_view_persisted_id_has_priority_over_sensor_ram_only() {
    using Access = RunPersistenceCoordinatorTestAccess;
    SequencedWriteStore store;
    RunPersistenceCoordinator coordinator(
        store, device_platform::StorageEpoch(1U), RunCheckpointSchedule{});
    static_cast<void>(coordinator.loadAndInitialize());
    constexpr CommandId kPersistedStartId = 920U;
    auto state =
        readyActiveRunWithSensorSelection(coordinator, kPersistedStartId);
    state.sensorSelectionRuntime.phase =
        SensorSelectionPhase::AirFallbackActive;
    state.sensorSelectionRuntime.permission = SensorPeltierPermission::Allowed;
    state.activeRunSensorMode = RunSensorMode::Air;
    if (state.activeManualRun.has_value())
        state.activeManualRun->values.sensorMode = RunSensorMode::Air;
    state.processedCommandCount = 0U;
    CrossRolePlausibilityContext plausibility;
    plausibility.air = coordinatorValidSensorSnapshot();
    plausibility.product = coordinatorValidSensorSnapshot();
    plausibility.cooling = coordinatorValidSensorSnapshot();
    plausibility.evaluationMonotonicMillis = 700U;
    plausibility.thermalCompatibility.status = ThermalCompatibility::Stale;
    plausibility.thermalCompatibility.profileRevision = 9U;
    const auto request =
        borrowedSensorRequest(state, kPersistedStartId,
                              SensorSelectionUserAction::RecheckProduct, 700U);
    const auto idsBefore = Access::persistedIdCount(coordinator);
    TEST_ASSERT_TRUE(idsBefore > 0U);
    const auto writesBefore = store.writeCount();
    const auto commandSequenceBefore = state.commandSequence;
    for (unsigned attempt = 0; attempt < 2; ++attempt) {
        auto op = Access::borrow(coordinator);
        TEST_ASSERT_TRUE(op.has_value());
        auto* candidate = Access::candidate(coordinator, *op);
        TEST_ASSERT_NOT_NULL(candidate);
        CommandDecisionView view(state, *candidate);
        decideApplySensorSelectionActionInto(state, request, plausibility,
                                             view);
        // Without the persisted-id gate this decision would be RAM-only.
        TEST_ASSERT_TRUE(view.proposed());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(SensorSelectionApplyStatus::AppliedRamOnly),
            static_cast<int>(*view.sensorSelectionApplyStatus));
        const auto result = Access::persistBorrowed(
            coordinator, *op, state, view, trustedCheckpointTime(700U));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(RunPersistenceResultStatus::AlreadyPersisted),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_UINT(writesBefore, store.writeCount());
        TEST_ASSERT_EQUAL_UINT(idsBefore,
                               Access::persistedIdCount(coordinator));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(SensorSelectionPhase::AirFallbackActive),
            static_cast<int>(state.sensorSelectionRuntime.phase));
        TEST_ASSERT_EQUAL_UINT32(0U, state.processedCommandCount);
        TEST_ASSERT_EQUAL_UINT32(commandSequenceBefore, state.commandSequence);
    }
}

// Live state changes between the durable write and the second guard: the
// borrowed View reports PersistenceCommittedApplyFailed with Changed
// durability and neither releases the sensor path nor adopts the command id.
void test_borrowed_view_post_commit_guard_failure_for_sensor_and_recovery() {
    using Access = RunPersistenceCoordinatorTestAccess;
    for (const bool sensor : {true, false})
        for (unsigned mutate = 0; mutate < 3; ++mutate) {
            SequencedWriteStore store;
            RunPersistenceCoordinator c(store, device_platform::StorageEpoch{1},
                                        RunCheckpointSchedule{});
            static_cast<void>(c.loadAndInitialize());
            RunCommandState state;
            if (sensor) {
                state = readyActiveRunWithSensorSelection(c, 950U);
                state.sensorSelectionRuntime.phase =
                    SensorSelectionPhase::UserDecisionRequired;
                state.sensorSelectionRuntime.permission =
                    SensorPeltierPermission::Blocked;
            } else {
                state.processState.state = ProcessState::Standby;
                TEST_ASSERT_EQUAL_INT(
                    static_cast<int>(RunPersistenceResultStatus::Applied),
                    static_cast<int>(
                        c.persistCommand(state, startDecision(state, 43U),
                                         trustedCheckpointTime(100U))
                            .status));
                state.processState.state = ProcessState::Fermenting;
                state.processState.stateEnteredAtMillis = 100U;
                state.processState.targetReachStartedAtMillis = 0U;
                state.processState.targetReachWarningIssued = false;
                state.processState.qualificationValidSinceMillis.reset();
                state.priorBootPhaseElapsed = TaggedPriorBootPhaseElapsed{
                    ProcessState::Fermenting,
                    PriorBootPhaseElapsed{100U, 300U}};
                state.recoveryEpisodeRevision = 2U;
            }
            auto op = Access::borrow(c);
            TEST_ASSERT_TRUE(op.has_value());
            auto* candidate = Access::candidate(c, *op);
            TEST_ASSERT_NOT_NULL(candidate);
            CommandDecisionView view(state, *candidate);
            if (sensor) {
                decideApplySensorSelectionActionInto(
                    state,
                    borrowedSensorRequest(
                        state, 951U, SensorSelectionUserAction::ContinueWithAir,
                        600U),
                    borrowedProductFailedPlausibility(600U), view);
            } else {
                ApplyRecoveryTimeCorrectionRequest request;
                request.envelope.id = 44U;
                request.envelope.source = CommandSource::LocalDisplay;
                request.envelope.monotonicMillis = 200U;
                request.envelope.expectedStateSequence =
                    state.processState.transitionSequence;
                request.envelope.expectedRunRevision = state.runRevision;
                request.envelope.expectedRecoveryEpisodeRevision =
                    state.recoveryEpisodeRevision;
                request.envelope.confirmed = true;
                request.secondsDelta = 50U;
                decideApplyRecoveryTimeCorrectionInto(state, request, view);
            }
            TEST_ASSERT_TRUE(view.proposed());
            const auto idsBefore = Access::persistedIdCount(c);
            const auto processedBefore = state.processedCommandCount;
            const auto base = store.writeCount();
            unsigned callbacks = 0;
            store.afterWrite = [&](std::size_t number) {
                if (number <= base) return;
                ++callbacks;
                if (number != base + 3U) return;
                if (mutate == 1) state.criticalSafetyEventPending = true;
                if (mutate == 2) ++state.recoveryEpisodeRevision;
            };
            const auto result = Access::persistBorrowed(
                c, *op, state, view,
                trustedCheckpointTime(sensor ? 600U : 200U));
            std::printf(
                "DBG sensor=%d mutate=%u status=%d step=%d cb=%u base=%zu "
                "writes=%zu\n",
                sensor, mutate, static_cast<int>(result.status),
                static_cast<int>(result.step), callbacks, base,
                store.writeCount());
            TEST_ASSERT_EQUAL_UINT32(3U, callbacks);
            TEST_ASSERT_TRUE(result.durability ==
                             RunPersistenceDurability::Changed);
            if (mutate == 0) {
                TEST_ASSERT_TRUE(result.status ==
                                 RunPersistenceResultStatus::Applied);
                TEST_ASSERT_EQUAL_UINT(idsBefore + 1U,
                                       Access::persistedIdCount(c));
                continue;
            }
            TEST_ASSERT_TRUE(
                result.status ==
                RunPersistenceResultStatus::PersistenceCommittedApplyFailed);
            TEST_ASSERT_EQUAL_UINT(idsBefore, Access::persistedIdCount(c));
            TEST_ASSERT_EQUAL_UINT32(processedBefore,
                                     state.processedCommandCount);
            TEST_ASSERT_EQUAL_UINT32(0U, result.effectCount);
            if (sensor) {
                TEST_ASSERT_FALSE(result.sensorSelectionEvent.has_value());
                TEST_ASSERT_EQUAL_INT(
                    static_cast<int>(
                        SensorSelectionPhase::UserDecisionRequired),
                    static_cast<int>(state.sensorSelectionRuntime.phase));
                TEST_ASSERT_EQUAL_INT(
                    static_cast<int>(SensorPeltierPermission::Blocked),
                    static_cast<int>(state.sensorSelectionRuntime.permission));
                TEST_ASSERT_EQUAL_INT(
                    static_cast<int>(RunSensorMode::Product),
                    static_cast<int>(*state.activeRunSensorMode));
            } else {
                TEST_ASSERT_FALSE(state.nominalRecoveryAdjustment.has_value());
            }
        }
}

}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(
        test_borrowed_value_transaction_bytes_and_complete_failure_matrix_match);
    RUN_TEST(test_borrow_reentrancy_foreign_token_and_post_commit_safety_stale);
    RUN_TEST(test_load_empty_then_commit_and_restore_run_projection);
    RUN_TEST(test_load_result_into_clears_stale_snapshot_on_reuse);
    RUN_TEST(test_load_result_error_never_exposes_a_stale_snapshot);
    RUN_TEST(
        test_apply_recovery_time_correction_uses_persist_command_atomically);
    RUN_TEST(
        test_unknown_outcome_is_resolved_by_exact_readback_and_duplicate_is_safe);
    RUN_TEST(test_mutation_before_initialization_writes_nothing);
    RUN_TEST(test_load_is_single_use_and_does_not_reinitialize_live_state);
    RUN_TEST(test_periodic_non_writes_are_truthful_and_do_not_apply);
    RUN_TEST(
        test_manual_completed_transition_commits_before_releasing_messages);
    RUN_TEST(test_tombstone_boot_resets_schedule_to_the_new_boot_timebase);
    RUN_TEST(
        test_already_persisted_command_id_is_rejected_after_restart_via_tombstone);
    RUN_TEST(test_orphan_checkpoint_revision_is_never_reused_after_restart);
    RUN_TEST(test_orphan_max_revision_is_sticky_and_blocks_new_writes);
    RUN_TEST(test_unknown_orphan_high_watermark_blocks_mutation);
    RUN_TEST(test_empty_boot_always_disarms_injected_schedule);
    RUN_TEST(test_mutation_write_faults_at_each_cutpoint_are_classified);
    RUN_TEST(test_unknown_outcome_at_each_mutation_write_is_resolved);
    RUN_TEST(test_unknown_outcome_with_exact_old_bytes_is_not_written);
    RUN_TEST(test_capacity_faults_at_each_mutation_cutpoint_are_classified);
    RUN_TEST(
        test_unknown_outcome_not_found_distinguishes_absent_and_existing_head);
    RUN_TEST(
        test_unknown_outcome_unresolvable_readbacks_block_every_mutation_step);
    RUN_TEST(test_unknown_outcome_absent_slot_not_found_is_not_indeterminate);
    RUN_TEST(
        test_unknown_outcome_old_bytes_at_prepared_head_and_occupied_target_slot);
    RUN_TEST(
        test_unknown_outcome_not_found_at_a_previously_occupied_target_slot);
    RUN_TEST(
        test_periodic_unknown_outcome_resolves_to_written_for_slot_and_head);
    RUN_TEST(
        test_periodic_unknown_outcome_old_bytes_preserve_existing_slot_and_head);
    RUN_TEST(test_periodic_target_slot_absent_not_found_resolves_cleanly);
    RUN_TEST(test_periodic_committed_head_existing_not_found_is_indeterminate);
    RUN_TEST(test_periodic_target_slot_existing_not_found_is_indeterminate);
    RUN_TEST(test_load_fallback_orphan_and_schema_epoch_matrix);
    RUN_TEST(test_tombstone_fallback_does_not_enter_recovery_pending);
    RUN_TEST(test_current_fallback_snapshot_identity_contract);
    RUN_TEST(
        test_write_snapshot_core_rolls_back_loaded_active_run_before_commit);
    RUN_TEST(
        test_write_snapshot_core_rolls_back_fallback_recovery_before_commit);
    RUN_TEST(
        test_write_snapshot_core_indeterminate_always_blocks_loaded_and_fallback);
    RUN_TEST(test_same_slot_overrides_fail_closed_before_any_write);
    RUN_TEST(
        test_fallback_directive_rejects_invalid_mode_reference_combinations);
    RUN_TEST(
        test_load_rejects_a_structurally_valid_but_mismatched_current_reference);
    RUN_TEST(test_loaded_active_run_blocks_all_mutations_after_restart);
    RUN_TEST(test_persist_command_hands_off_target_context_only_after_apply);
    RUN_TEST(
        test_qualification_orchestrator_discards_failed_candidate_and_retries);
    RUN_TEST(
        test_qualification_orchestrator_preserves_fault_signal_and_binds_sample_time);
    RUN_TEST(test_critical_fault_precedes_invalid_qualification_evidence);
    RUN_TEST(
        test_critical_fault_persistence_failure_does_not_apply_process_fault);
    RUN_TEST(
        test_committed_target_changes_reset_qualification_without_a_sample);
    RUN_TEST(test_failed_target_context_commit_keeps_qualification_credit);
    RUN_TEST(
        test_evaluate_temperature_control_uses_canonical_context_per_phase);
    RUN_TEST(
        test_evaluate_temperature_control_target_changed_uses_new_value_only);
    RUN_TEST(
        test_evaluate_temperature_control_cooling_uses_completion_target_only);
    RUN_TEST(test_evaluate_temperature_control_manual_run_uses_manual_target);
    RUN_TEST(
        test_evaluate_temperature_control_fails_closed_outside_temperature_control);
    RUN_TEST(test_evaluate_temperature_control_invalid_context_resets_runtime);
    RUN_TEST(
        test_evaluate_temperature_control_without_planner_fails_closed_unconditionally);
    RUN_TEST(
        test_qualification_orchestrator_rejects_band_and_duration_mismatch);
    RUN_TEST(
        test_manual_run_qualification_reaches_holding_via_application_path);
    RUN_TEST(test_product_inserted_commits_before_advancing_and_restores);
    RUN_TEST(test_air_run_product_inserted_is_air_to_air_without_pi_transition);
    RUN_TEST(test_application_bridge_hands_off_cooling_context_once);
    RUN_TEST(test_application_actuator_handoff_and_lifecycle_boundary);
    RUN_TEST(test_actuation_interlock_fault_forces_idle_after_allowed_output);
    RUN_TEST(
        test_application_repeated_i_tick_after_stale_b_does_not_corrupt_next_evaluation);
    RUN_TEST(
        test_application_multi_rate_windows_and_downstream_minimum_off_probe);
    RUN_TEST(
        test_application_bridge_resets_runtime_at_committed_lifecycle_boundaries);
    RUN_TEST(test_abort_and_cool_is_a_new_active_run_boundary);
    RUN_TEST(test_application_bridge_resets_runtime_on_recovery_activation);
    RUN_TEST(
        test_product_wait_expired_tombstones_and_does_not_revive_after_restart);
    RUN_TEST(test_periodic_unknown_outcomes_at_slot_and_head_are_unresolvable);
    RUN_TEST(test_stale_invalid_and_time_mismatched_decisions_write_nothing);
    RUN_TEST(test_stale_invalid_and_time_mismatched_transitions_write_nothing);
    RUN_TEST(test_restart_after_prepared_or_slot_cut_is_interrupted);
    RUN_TEST(test_periodic_slot_and_head_faults_preserve_cutpoint_truth);
    RUN_TEST(test_r1_discard_no_active_run_preserves_transaction_cutpoints);
    RUN_TEST(test_orchestrator_reconciles_non_resumable_current_before_standby);
    RUN_TEST(
        test_orchestrator_fresh_start_uses_existing_command_commit_boundary);
    RUN_TEST(test_fresh_start_bridge_reaches_safety_only_after_real_apply);
    RUN_TEST(
        test_fresh_start_bridge_write_error_and_unresolved_unknown_never_allow);
    RUN_TEST(test_recovery_candidate_cannot_change_active_run_planner_snapshot);
    RUN_TEST(test_discarded_no_active_run_can_use_real_fresh_start_bridge);
    RUN_TEST(test_invalid_effect_and_message_counts_are_rejected_before_writes);
    RUN_TEST(
        test_persist_sensor_selection_writes_schema_two_and_reports_permission_blocked);
    RUN_TEST(
        test_persist_sensor_selection_mode_change_fills_event_and_updates_mode);
    RUN_TEST(test_persist_sensor_selection_mode_change_on_manual_run);
    RUN_TEST(
        test_persist_sensor_selection_recovery_revalidation_restores_permission);
    RUN_TEST(
        test_persist_sensor_selection_from_ready_empty_reports_no_active_run);
    RUN_TEST(test_persist_sensor_selection_same_mutation_is_not_replayed);
    RUN_TEST(test_persist_sensor_selection_requires_active_run_fields);
    RUN_TEST(test_activate_r1_eligible_requires_loaded_active_run);
    RUN_TEST(test_activate_r1_eligible_terminal_branches_are_ram_only);
    RUN_TEST(
        test_activate_r1_eligible_resumes_preheating_cooling_and_manual_holding);
    RUN_TEST(test_manual_timed_restore_resume_uses_fail_closed_sensor_gate);
    RUN_TEST(
        test_activate_r1_eligible_rejects_other_phases_and_missing_sensor_context);
    RUN_TEST(test_activate_r1_eligible_write_failure_leaves_current_unchanged);
    RUN_TEST(
        test_activate_r1_eligible_clean_failure_can_retry_but_indeterminate_cannot);
    RUN_TEST(test_inner_snapshot_decode_failure_is_not_installed_or_reused);
    RUN_TEST(test_apply_live_recovery_evidence_requires_a_value_to_latch);
    RUN_TEST(test_activate_loaded_run_rejects_untrusted_fermenting_write);
    RUN_TEST(
        test_loaded_qualifying_recovery_rebases_and_restarts_qualification);
    RUN_TEST(test_r1_new_start_requires_trusted_utc_at_application_boundary);
    RUN_TEST(test_r1_periodic_fermenting_checkpoint_skips_without_trusted_utc);
    RUN_TEST(test_r1_time_trust_gap_retains_current_for_recovery);
    RUN_TEST(test_r1_fermenting_mutation_requires_trusted_utc_before_apply);
    RUN_TEST(test_r1_terminal_stop_is_not_blocked_by_utc_guard);
    RUN_TEST(test_fallback_qualifying_recovery_rebases_through_common_helper);
    RUN_TEST(
        test_loaded_recovery_rebase_preserves_reaching_preheating_and_fermenting);
    RUN_TEST(test_run_recovery_coordinator_delegates_loaded_activation);
    RUN_TEST(test_live_fermenting_transition_folds_observed_time_once);
    RUN_TEST(test_real_fermenting_hop_one_folds_only_this_boot_local_seconds);
    RUN_TEST(
        test_three_real_fermenting_reboots_fold_exactly_n1_plus_n2_plus_n3);
    RUN_TEST(
        test_hop_one_waiting_utc_reevaluation_has_single_gate_and_tombstone_rules);
    RUN_TEST(
        test_run_recovery_coordinator_reevaluates_resumed_time_without_biological_fold);
    RUN_TEST(test_run_recovery_coordinator_books_weighting_atomically_once);
    RUN_TEST(test_weighted_progress_keeps_cumulative_confidence_conservative);
    RUN_TEST(test_activate_loaded_run_resolved_resume_clears_anchor);
    RUN_TEST(test_activate_loaded_run_episode_refreshes_hop_one_anchor);
    RUN_TEST(
        test_activate_loaded_run_discards_sensor_gate_rejection_as_no_active_run);
    RUN_TEST(test_loaded_gate_rejection_keeps_persistence_cutpoint_contract);
    RUN_TEST(test_activate_fallback_rejects_non_r1_reaching_target_state);
    RUN_TEST(test_selected_fermenting_fallback_uses_r1_exact_time_core);
    RUN_TEST(test_selected_r1_eligible_fallback_uses_existing_resume_rules);
    RUN_TEST(test_selected_fallback_rereads_live_source_before_mutation);
    RUN_TEST(
        test_selected_r1_fallback_write_cutpoints_are_exercised_on_allowed_path);
    RUN_TEST(test_activate_fallback_rejects_non_r1_standby_state);
    RUN_TEST(
        test_activate_fallback_rejects_completed_state_without_r1_resume_rule);
    RUN_TEST(test_fallback_completed_selection_is_rejected_without_write);
    RUN_TEST(test_resolve_recovery_outcome_waiting_assume_still_valid_resumes);
    RUN_TEST(test_resolve_recovery_outcome_rejects_gate_as_no_active_run);
    RUN_TEST(test_waiting_definitely_expired_tombstones_before_sensor_gate);
    RUN_TEST(
        test_resolve_recovery_outcome_waiting_threshold_crossed_tombstones);
    RUN_TEST(
        test_resolve_recovery_outcome_fermenting_bounds_gate_and_completion);
    RUN_TEST(
        test_activate_loaded_completed_run_refreshes_boot_time_without_transition);
    RUN_TEST(
        test_resolve_recovery_outcome_cool_holding_bounds_gate_completes_hold);
    RUN_TEST(
        test_persist_sensor_selection_from_loaded_active_run_stays_recovery_pending);
    RUN_TEST(test_persist_sensor_selection_rejects_manual_causes);
    RUN_TEST(test_persist_sensor_selection_rejects_non_persistent_status);
    RUN_TEST(test_effective_sensor_role_change_controls_pi_handoff);
    RUN_TEST(
        test_qualifying_sensor_role_change_resets_state_marker_and_qualifier_atomically);
    RUN_TEST(test_persist_command_applies_and_writes_manual_continue_with_air);
    RUN_TEST(
        test_persist_command_manual_recheck_product_ram_only_is_ram_only_and_idempotent);
    RUN_TEST(test_borrowed_view_persistent_sensor_selection_matches_value_path);
    RUN_TEST(
        test_borrowed_view_sensor_selection_ram_only_has_no_write_or_persisted_id);
    RUN_TEST(
        test_borrowed_view_with_foreign_after_is_rejected_before_ram_only_apply);
    RUN_TEST(test_borrowed_view_recovery_time_correction_matches_value_path);
    RUN_TEST(test_borrowed_view_persisted_id_has_priority_over_sensor_ram_only);
    RUN_TEST(
        test_borrowed_view_post_commit_guard_failure_for_sensor_and_recovery);
    RUN_TEST(
        test_persist_command_manual_recheck_product_ram_only_rejects_stale_decision);
    RUN_TEST(
        test_start_sensor_selection_notice_only_visible_after_successful_commit);
    RUN_TEST(test_r1_prior_phase_elapsed_requires_exact_fermenting_bounds);
    RUN_TEST(test_r1_missing_or_backwards_checkpoint_utc_fails_closed);
    RUN_TEST(test_r1_recovery_write_unknown_keeps_ram_fail_closed);
    RUN_TEST(
        test_r1_adjust_run_rebases_phase_timer_without_observed_runtime_reuse);
    RUN_TEST(test_r1_legacy_recovery_fields_do_not_change_wall_clock_elapsed);
    RUN_TEST(
        test_r1_current_fermenting_exact_time_keeps_observed_runtime_separate);
    RUN_TEST(test_r1_checkpoint_to_powerloss_gap_is_not_called_exact_outage);
    RUN_TEST(test_r1_recovery_prior_is_used_by_the_running_fsm_timer);
    RUN_TEST(test_r1_multiple_reboots_keep_phase_and_observed_time_distinct);
    RUN_TEST(test_r1_recovery_completion_modes_use_normal_fsm_semantics);
    RUN_TEST(test_r1_time_pending_is_ram_only_and_rechecks_same_revision);
    RUN_TEST(test_r1_pending_revision_change_is_fail_closed);
    RUN_TEST(
        test_r1_application_waits_for_utc_and_rechecks_without_user_confirmation);
    RUN_TEST(test_issue144_empty_store_allocates_hwm_and_restarts_after_one);
    RUN_TEST(test_issue144_legacy_hwm_unknown_blocks_new_command);
    RUN_TEST(test_issue144_committed_maximum_hwm_fails_closed_on_next_command);
    RUN_TEST(
        test_issue144_periodic_checkpoint_keeps_committed_hwm_not_fifo_max);
    RUN_TEST(test_issue144_authorized_epoch_handoff_restarts_identity_at_one);
    RUN_TEST(test_issue192_handoff_target_bytes_are_stable);
    RUN_TEST(test_issue192_handoff_scratch_allocation_failure_fails_closed);
    RUN_TEST(test_issue144_foreign_epoch_and_failed_handoff_stay_fail_closed);
    RUN_TEST(
        test_issue144_epoch_handoff_durability_matches_each_write_cutpoint);
    RUN_TEST(
        test_issue144_epoch_handoff_power_cuts_resume_after_each_partial_write);
    RUN_TEST(
        test_issue144_epoch_handoff_indeterminate_write_is_honest_and_resumable);
    RUN_TEST(test_issue144_committed_handoff_rejects_previous_prepared_head);
    return UNITY_END();
}
