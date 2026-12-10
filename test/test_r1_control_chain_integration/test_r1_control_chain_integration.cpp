#include <unity.h>

#include <array>
#include <limits>

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "configuration_service.hpp"
#include "control_chain.hpp"
#include "control_sensor_evidence.hpp"
#include "device_platform.hpp"
#include "fermentation_application.hpp"
#include "fermentation_ui_commands.hpp"
#include "mock_bidirectional_actuator_sink.hpp"
#include "mock_binary_output_sink.hpp"
#include "mock_time_zone_resolver.hpp"
#include "run_persistence_coordinator.hpp"
#include "sensor_quality_config.hpp"
#include "simulated_persistent_state_store.hpp"
#include "standard_program_catalog.hpp"
#include "temperature_source.hpp"
#include "virtual_time_source.hpp"

#include "../../main/fermentation_ui_press_dispatcher.cpp"
#include "../../main/fermentation_ui_renderer.cpp"

// Issue #218 (SIM-218-*): the R1 control chain exercised through the real
// FermentationApplication, the real ControlSensorEvidenceProducer and the
// real ActuationInterlock evidence builder. All numeric values below are
// explicit TEST fixtures; none of them is a product value (#35).

namespace fermentation {

class RunPersistenceCoordinatorTestAccess {
   public:
    static void setState(RunPersistenceCoordinator& coordinator,
                         RunPersistenceCoordinatorState state) {
        coordinator.state_ = state;
    }
};

class FermentationApplicationTestAccess {
   public:
    static FermentationApplicationRequestResult prepareStartManualTimedBody(
        FermentationApplication& application,
        const FermentationUiCommandContext& context,
        const ManualTimedRunValues& values) {
        return application.prepareStartManualTimedUnguarded(context, values);
    }
    static ConfigurationService& configurationService(
        FermentationApplication& application) {
        return *application.configurationService_;
    }
    static RunPersistenceCoordinator& coordinator(
        FermentationApplication& application) {
        return *application.runPersistenceCoordinator_;
    }
    static RunCommandState& runtimeState(FermentationApplication& application) {
        return *application.runtimeRunState_;
    }
    static bool activationLatched(const FermentationApplication& application) {
        return application.freshStartActivation_.active;
    }
    static bool chainPresent(const FermentationApplication& application) {
        return application.controlChain_ != nullptr;
    }
    static const ActuatorPlanner& planner(
        const FermentationApplication& application) {
        return application.controlChain_->planner;
    }
    static const TemperatureController& controller(
        const FermentationApplication& application) {
        return application.controlChain_->controller;
    }
    static void setLoadStatus(FermentationApplication& application,
                              RunPersistenceLoadStatus status) {
        application.persistenceLoadStatus_ = status;
    }
    // #32 C1: a tick that cannot compute (no run state) returns early.
    static void dropRuntimeRunState(FermentationApplication& application) {
        application.runtimeRunState_.reset();
    }
};

}  // namespace fermentation

namespace {

using namespace fermentation;
using device_platform_test_support::MockBidirectionalActuatorSink;
using device_platform_test_support::MockBinaryOutputSink;

class ScriptedSource final : public device_platform::ITemperatureSource {
   public:
    explicit ScriptedSource(const device_platform::VirtualTimeSource& time)
        : time_(time) {}
    void setCelsius(double celsius) {
        celsius_ = celsius;
        failed_ = false;
    }
    void setFailed() { failed_ = true; }
    void freezeTimestamp() { frozenTimestamp_ = time_.monotonicMillis(); }
    [[nodiscard]] device_platform::TemperatureReading read() const override {
        const auto now = frozenTimestamp_.value_or(time_.monotonicMillis());
        if (failed_) {
            return device_platform::TemperatureReading::create(
                       std::nullopt, now,
                       device_platform::TemperatureSampleStatus::BusFault,
                       std::nullopt)
                .reading.value();
        }
        return device_platform::TemperatureReading::create(
                   std::nullopt, now,
                   device_platform::TemperatureSampleStatus::Ok, celsius_)
            .reading.value();
    }

   private:
    const device_platform::VirtualTimeSource& time_;
    double celsius_{20.0};
    bool failed_{false};
    std::optional<std::uint64_t> frozenTimestamp_;
};

// TEST values only.
ControlChainParameters testChainParameters() {
    ControlChainParameters result;
    result.pi.airHeating = {0.10, 0.01, 1.0, 0.8};
    result.pi.airCooling = {0.10, 0.01, 1.0, 0.8};
    result.pi.productHeating = {0.20, 0.02, 1.0, 0.8};
    result.pi.productCooling = {0.20, 0.02, 1.0, 0.8};
    result.pi.maximumIntegrationStepMillis = 10'000U;
    result.pi.airLimitLowerBlockCelsius = 5.0;
    result.pi.airLimitLowerReduceStartCelsius = 10.0;
    result.pi.airLimitUpperReduceStartCelsius = 45.0;
    result.pi.airLimitUpperBlockCelsius = 50.0;
    result.policy = {IntegratorTransitionAction::Reset,
                     IntegratorTransitionAction::Reset,
                     IntegratorTransitionAction::Reset, 0.2};
    return result;
}

ActuatorPlannerParameters testPlannerParameters() {
    ActuatorPlannerParameters parameters;
    parameters.switchingWindowMillis = 10'000U;
    parameters.minimumOnMillis = 2'000U;
    parameters.minimumOffMillis = 1'000U;
    parameters.polarityDeadTimeMillis = 3'000U;
    parameters.pulseAccumulatorCapMillis = 10'000U;
    parameters.counterDirectionConfirmationQuoteThreshold = 0.5;
    parameters.counterDirectionConfirmationDurationMillis = 2'000U;
    parameters.requestWatchdogMillis = 60'000U;
    parameters.outerFanPostRunMillis = 3'000U;
    parameters.innerFanPostRunMillis = 1'000U;
    return parameters;
}

// TEST values only (wide on purpose): the firmware temperature safety must be
// configured for any Peltier permission (R1 trial plan S6).
ThermalSafetyLimits testThermalLimits() {
    ThermalSafetyLimits limits;
    limits.airEmergencyLowerCelsius = -30.0;
    limits.airInterventionLowerCelsius = -20.0;
    limits.airInterventionUpperCelsius = 60.0;
    limits.airEmergencyUpperCelsius = 70.0;
    limits.coolingEmergencyLowerCelsius = -30.0;
    limits.coolingInterventionLowerCelsius = -20.0;
    limits.coolingInterventionUpperCelsius = 80.0;
    limits.coolingEmergencyUpperCelsius = 90.0;
    limits.coolingMaxRiseCelsiusPerMinute = 50.0;
    // Shortest permitted trend window: Ok needs half of it observed (5 s).
    limits.trendWindowMillis = 10'000U;
    limits.maxSampleAgeMillis = 5'000U;
    limits.invalidLatchMillis = 20'000U;
    return limits;
}

device_platform::SensorQualityConfig testQualityConfig() {
    return device_platform::SensorQualityConfig::create(
               3U, 5.0, -20.0, 80.0, 100.0, 10'000U, 3U, 2U, 2'000U)
        .config.value();
}

class CountingStateStore final : public device_platform::IStateStore {
   public:
    device_platform::StateStoreWriteStatus write(
        const device_platform::StateStoreKey& key,
        const std::string& bytes) override {
        ++writes;
        return storage_.write(key, bytes);
    }
    device_platform::StateStoreReadResult read(
        const device_platform::StateStoreKey& key,
        std::size_t maximum) const override {
        ++reads;
        return storage_.read(key, maximum);
    }

    std::size_t writes{0U};
    mutable std::size_t reads{0U};

   private:
    device_platform_test_support::SimulatedPersistentStateStore storage_;
};

struct Chain {
    device_platform::DevicePlatform platform;
    CountingStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource time;
    MockBidirectionalActuatorSink peltier;
    MockBinaryOutputSink outerFan;
    MockBinaryOutputSink innerFan;
    ScriptedSource air{time};
    ScriptedSource cooling{time};
    ScriptedSource product{time};
    std::optional<ControlSensorEvidenceProducer> producer;
    FermentationApplication application;
    bool publishEvidence{true};

    explicit Chain(const ControlChainParameters& parameters,
                   bool withQualityConfig = true) {
        time.setUnixTimeSeconds(1'700'000'000LL);
        if (withQualityConfig) {
            producer.emplace(
                air, cooling, product, time,
                std::optional<device_platform::SensorQualityConfig>{
                    testQualityConfig()});
        } else {
            producer.emplace(
                air, cooling, product, time,
                std::optional<device_platform::SensorQualityConfig>{});
        }
        TEST_ASSERT_TRUE(platform.begin({true}));
        TEST_ASSERT_TRUE(application.attachActuationPorts(
            ActuatorPlanSinkPorts{&peltier, &outerFan, &innerFan}, parameters));
        TEST_ASSERT_TRUE(
            application.begin(platform, store, timeZoneResolver, time));
        TEST_ASSERT_TRUE(
            FermentationApplicationTestAccess::chainPresent(application));
    }

    void installThermalSafety() {
        TEST_ASSERT_TRUE(
            application.configureThermalSafety(testThermalLimits()) ==
            ThermalSafetyConfigureResult::Accepted);
    }

    void installPlannerParameters(
        bool withThermalSafety = true,
        const ActuatorPlannerParameters& plannerParameters =
            testPlannerParameters()) {
        if (withThermalSafety) installThermalSafety();
        auto& service = FermentationApplicationTestAccess::configurationService(
            application);
        auto build = service.beginPreview();
        TEST_ASSERT_TRUE(build.status == ConfigurationPreviewStatus::Success);
        build.lease.serviceConfiguration().actuatorPlannerParameters =
            plannerParameters;
        auto installed = service.installPreview(std::move(build.lease),
                                                decodeChangeOrigin(2U),
                                                decodeChangeOperation(1U));
        TEST_ASSERT_TRUE(installed.status ==
                         ConfigurationPreviewStatus::Success);
        TEST_ASSERT_TRUE(
            service.confirmPreview(installed.preview->handle).status ==
            ConfigurationCommitStatus::Activated);
    }

    // One application loop iteration: advance time, produce and publish the
    // per-role evidence (as app_main does), then update().
    void step(std::uint64_t deltaMs = 1'000U) {
        time.advanceMonotonicMillis(deltaMs);
        application.publishRawTemperatureSamples(producer->readRawSamples());
        if (publishEvidence) {
            const auto phase = application.publishedProcessState()
                                   .value_or(ProcessRuntimeState{})
                                   .state;
            if (const auto evidence = producer->sample(phase)) {
                application.publishOwningRuntimeEvidence(*evidence);
            }
        }
        application.update();
    }

    // V2 plan (issue-35-v2-contract-evidence-plan.md, Mechanismus R-a): like
    // step(), but `latencyMs` of time passes between the evidence publication
    // and update(). app_main calls update() right after the publication, so
    // this models a loop that is held up in between; it is a mechanism test
    // fixture, not a statement about the product's normal latency.
    void stepWithLatency(std::uint64_t deltaMs, std::uint64_t latencyMs) {
        time.advanceMonotonicMillis(deltaMs);
        application.publishRawTemperatureSamples(producer->readRawSamples());
        if (publishEvidence) {
            const auto phase = application.publishedProcessState()
                                   .value_or(ProcessRuntimeState{})
                                   .state;
            if (const auto evidence = producer->sample(phase)) {
                application.publishOwningRuntimeEvidence(*evidence);
            }
        }
        time.advanceMonotonicMillis(latencyMs);
        application.update();
    }

    void warmUpSensors(int ticks = 8) {
        for (int i = 0; i < ticks; ++i) step();
    }

    // Same as startManualRun() but reports a refused start instead of failing
    // (R1 trial plan S2: no start without regulation readiness).
    [[nodiscard]] bool tryStartManualRun() {
        ManualTimedRunValues values;
        values.targetTemperatureCelsius = 30.0;
        values.durationMinutes = 60U;
        values.qualificationBandCelsius = 0.5;
        values.qualificationDurationMinutes = 10U;
        values.maximumTargetReachMinutes = 180U;
        FermentationUiCommandContext context;
        context.expected = application.uiSnapshot().revisions;
        context.monotonicMillis = time.monotonicMillis();
        const auto prepared =
            FermentationApplicationTestAccess::prepareStartManualTimedBody(
                application, context, values);
        if (!prepared.request.has_value()) return false;
        const auto confirmed = application.confirmPrepared(prepared);
        if (!confirmed.request.has_value()) return false;
        static_cast<void>(
            application.applyConfirmedPrepared(*confirmed.request));
        return application.uiSnapshot().home.mode ==
               FermentationHomeMode::ActiveRun;
    }

    void startManualRun() {
        ManualTimedRunValues values;
        values.targetTemperatureCelsius = 30.0;
        values.durationMinutes = 60U;
        values.qualificationBandCelsius = 0.5;
        values.qualificationDurationMinutes = 10U;
        values.maximumTargetReachMinutes = 180U;
        FermentationUiCommandContext context;
        context.expected = application.uiSnapshot().revisions;
        context.monotonicMillis = time.monotonicMillis();
        const auto prepared =
            FermentationApplicationTestAccess::prepareStartManualTimedBody(
                application, context, values);
        TEST_ASSERT_TRUE(prepared.request.has_value());
        const auto confirmed = application.confirmPrepared(prepared);
        TEST_ASSERT_TRUE(confirmed.request.has_value());
        const auto applied =
            application.applyConfirmedPrepared(*confirmed.request);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(FermentationUiCommandPhase::OwningOutcome),
            static_cast<int>(applied.phase));
        TEST_ASSERT_TRUE(application.uiSnapshot().home.mode ==
                         FermentationHomeMode::ActiveRun);
    }

    void stopRun() {
        FermentationUiCommandContext context;
        context.expected = application.uiSnapshot().revisions;
        context.monotonicMillis = time.monotonicMillis();
        FermentationUiStopRunIntent stop;
        stop.option = StopOption::AbortAndTurnOff;
        const auto prepared = application.prepareStop(context, stop);
        TEST_ASSERT_TRUE(prepared.request.has_value());
        const auto confirmed = application.confirmPrepared(prepared);
        TEST_ASSERT_TRUE(confirmed.request.has_value());
        static_cast<void>(
            application.applyConfirmedPrepared(*confirmed.request));
        TEST_ASSERT_TRUE(application.uiSnapshot().home.mode ==
                         FermentationHomeMode::Standby);
    }

    // Invariant of every single step: the bridge never has both directions on
    // and a direction is only on while the outer fan is on.
    void assertSafeOutputs() const {
        TEST_ASSERT_FALSE(peltier.forward() && peltier.reverse());
        TEST_ASSERT_FALSE(peltier.simultaneousActivationObserved());
        if (peltier.forward() || peltier.reverse()) {
            TEST_ASSERT_TRUE(outerFan.enabled());
        }
    }

    [[nodiscard]] bool peltierOn() const {
        return peltier.forward() || peltier.reverse();
    }

    // Runs until the Peltier is on (heating demand); returns the ticks used.
    int runUntilPeltierOn(int maxTicks = 60) {
        for (int i = 1; i <= maxTicks; ++i) {
            step();
            assertSafeOutputs();
            if (peltierOn()) return i;
        }
        return -1;
    }

    void establishHeating() {
        installPlannerParameters();
        air.setCelsius(20.0);
        cooling.setCelsius(20.0);
        product.setCelsius(20.0);
        warmUpSensors();
        startManualRun();
        TEST_ASSERT_TRUE(
            FermentationApplicationTestAccess::activationLatched(application));
        TEST_ASSERT_TRUE(runUntilPeltierOn() > 0);
    }

    void assertAllOff() const {
        TEST_ASSERT_FALSE_MESSAGE(peltier.forward(), "peltier forward");
        TEST_ASSERT_FALSE_MESSAGE(peltier.reverse(), "peltier reverse");
        TEST_ASSERT_FALSE_MESSAGE(outerFan.enabled(), "outer fan");
        TEST_ASSERT_FALSE_MESSAGE(innerFan.enabled(), "inner fan");
    }
};

// T1: explicit start + fresh required sensors -> regulator -> planner ->
// outer fan ON before exactly one bridge direction; two or more consecutive
// positive ticks of the same committed run; STOP ends it immediately.
void test_sim_218_01_positive_chain_and_stop() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.outerFan.enabled());
    TEST_ASSERT_TRUE(chain.peltier.forward());
    TEST_ASSERT_FALSE(chain.peltier.reverse());

    // At least two consecutive ticks with the same committed run keep the
    // chain active and the planner accepted two distinct evaluations.
    const auto firstSequence =
        FermentationApplicationTestAccess::planner(chain.application)
            .state()
            .lastObservedSequenceHighWatermark;
    TEST_ASSERT_TRUE(firstSequence.has_value());
    chain.step();
    chain.assertSafeOutputs();
    chain.step();
    chain.assertSafeOutputs();
    const auto laterSequence =
        FermentationApplicationTestAccess::planner(chain.application)
            .state()
            .lastObservedSequenceHighWatermark;
    TEST_ASSERT_TRUE(laterSequence.has_value());
    TEST_ASSERT_TRUE(*laterSequence > *firstSequence);
    TEST_ASSERT_TRUE(FermentationApplicationTestAccess::activationLatched(
        chain.application));

    // STOP: the Peltier is off inside the command itself, the activation is
    // gone in the same call, the permitted fan run-on follows the planner and
    // ends; nothing re-enables the Peltier.
    chain.stopRun();
    TEST_ASSERT_FALSE(chain.peltierOn());
    TEST_ASSERT_FALSE(FermentationApplicationTestAccess::activationLatched(
        chain.application));
    for (int i = 0; i < 12; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
        chain.assertSafeOutputs();
    }
    chain.assertAllOff();
}

// T2: required sensor missing/failed (cooling body) -> Peltier off and locked.
void test_sim_218_02_cooling_sensor_failure_locks_peltier() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    chain.cooling.setFailed();
    bool off = false;
    for (int i = 0; i < 20 && !off; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        off = !chain.peltierOn();
    }
    TEST_ASSERT_TRUE(off);
    for (int i = 0; i < 10; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
}

// T2: stale evidence (nothing published any more) -> immediately locked.
void test_sim_218_03_stale_evidence_locks_peltier() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    chain.publishEvidence = false;
    chain.step();
    TEST_ASSERT_FALSE(chain.peltierOn());
    for (int i = 0; i < 5; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
}

// T2: outer fan ON refused -> the Peltier is never released.
void test_sim_218_04_refused_outer_fan_blocks_peltier() {
    Chain chain(testChainParameters());
    chain.outerFan.setAcceptingCommands(false);
    chain.installPlannerParameters();
    chain.warmUpSensors();
    chain.startManualRun();
    for (int i = 0; i < 40; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
        TEST_ASSERT_FALSE(chain.peltier.simultaneousActivationObserved());
    }
    TEST_ASSERT_TRUE(chain.outerFan.rejectedCommandCount() > 0U);
}

// T2: unsafe persistence state -> locked (load status and coordinator state).
void test_sim_218_05_unsafe_persistence_locks_peltier() {
    {
        Chain chain(testChainParameters());
        chain.establishHeating();
        FermentationApplicationTestAccess::setLoadStatus(
            chain.application, RunPersistenceLoadStatus::ReadFailed);
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
    {
        Chain chain(testChainParameters());
        chain.establishHeating();
        RunPersistenceCoordinatorTestAccess::setState(
            FermentationApplicationTestAccess::coordinator(chain.application),
            RunPersistenceCoordinatorState::BlockedIndeterminate);
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
}

// T2: a leaving of the temperature-controlled phase (fault transition) ends
// the activation at the next tick even without a handoff (per-tick re-check).
void test_sim_218_06_fault_phase_locks_peltier() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    auto& state =
        FermentationApplicationTestAccess::runtimeState(chain.application);
    const auto fault = decideProcessTransition(
        state.processState, &*state.processRunSnapshot,
        ProcessSignals{QualificationProgress::Unavailable, false, true},
        TransitionRequest{}, chain.time.monotonicMillis());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(RunPersistenceResultStatus::Applied),
        static_cast<int>(
            FermentationApplicationTestAccess::coordinator(chain.application)
                .persistTransition(
                    state, fault,
                    RunCheckpointTime{chain.time.monotonicMillis(),
                                      1'700'000'000LL})
                .status));
    chain.step();
    TEST_ASSERT_FALSE(chain.peltierOn());
    TEST_ASSERT_FALSE(FermentationApplicationTestAccess::activationLatched(
        chain.application));
    for (int i = 0; i < 5; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
}

// T2/T3: restart (begin) while heating with an old Applied start: final
// teardown turns everything off, and the persisted run never re-activates.
void test_sim_218_07_rebegin_tears_down_and_never_reactivates() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.outerFan.enabled());
    TEST_ASSERT_TRUE(chain.application.begin(
        chain.platform, chain.store, chain.timeZoneResolver, chain.time));
    chain.assertAllOff();
    TEST_ASSERT_FALSE(FermentationApplicationTestAccess::activationLatched(
        chain.application));
    for (int i = 0; i < 10; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
}

// T3: teardown while a fan run-on is still open turns both fans off (final
// teardown is distinct from the normal run STOP, which keeps the run-on).
void test_sim_218_08_final_teardown_ends_open_fan_run_on() {
    MockBidirectionalActuatorSink* peltierPtr = nullptr;
    Chain chain(testChainParameters());
    peltierPtr = &chain.peltier;
    chain.establishHeating();
    chain.stopRun();
    // Normal STOP keeps the permitted run-on of at least one fan.
    TEST_ASSERT_TRUE(chain.outerFan.enabled() || chain.innerFan.enabled());
    TEST_ASSERT_FALSE(peltierPtr->forward());
    TEST_ASSERT_TRUE(chain.application.begin(
        chain.platform, chain.store, chain.timeZoneResolver, chain.time));
    chain.assertAllOff();
}

// T3: product default. (a)/(b) Unconfigured regulator parameters (with and
// without a bound test planner snapshot) and otherwise fresh evidence: no
// ControlRequest, hence no Peltier and no outer fan. The inner fan follows the
// existing planner rule (ON in any temperature-controlled phase, independent
// of the gate); in the product no run can be started without Valid sensors,
// which need the unconfigured quality configuration (#35). (c) No sensor
// quality configuration: the producer yields no evidence, every sink is off.
void test_sim_218_09_product_default_is_fail_closed() {
    for (const bool plannerSnapshot : {false, true}) {
        Chain chain(kControlChainParametersUnconfiguredUntilIssue35, true);
        if (plannerSnapshot) chain.installPlannerParameters();
        chain.warmUpSensors();
        // The product default (PI parameters unconfigured) never starts a run
        // without effective regulation: the start is refused up front.
        TEST_ASSERT_FALSE(chain.tryStartManualRun());
        for (int i = 0; i < 40; ++i) {
            chain.step();
            TEST_ASSERT_FALSE(chain.peltierOn());
            TEST_ASSERT_FALSE(chain.outerFan.enabled());
        }
    }
    {
        Chain chain(kControlChainParametersUnconfiguredUntilIssue35, false);
        TEST_ASSERT_FALSE(chain.producer->configured());
        chain.installPlannerParameters();
        chain.publishEvidence = false;
        CrossRolePlausibilityContext manual;
        manual.air.fromQualityPipeline = true;
        manual.cooling.fromQualityPipeline = true;
        manual.product.fromQualityPipeline = true;
        manual.air.quality = device_platform::SensorQuality::Valid;
        manual.cooling.quality = device_platform::SensorQuality::Valid;
        manual.product.quality = device_platform::SensorQuality::Valid;
        for (int i = 0; i < 40; ++i) {
            chain.time.advanceMonotonicMillis(1'000U);
            chain.application.publishOwningRuntimeEvidence(manual);
            chain.application.update();
            chain.assertAllOff();
        }
        TEST_ASSERT_FALSE(
            chain.producer->sample(ProcessState::Standby).has_value());
    }
}

// T3: without attachActuationPorts the application never touches a port;
// ports are rejected after begin().
void test_sim_218_10_no_ports_no_chain_and_late_attach_rejected() {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource time;
    time.setUnixTimeSeconds(1'700'000'000LL);
    MockBidirectionalActuatorSink peltier;
    MockBinaryOutputSink outerFan;
    MockBinaryOutputSink innerFan;
    FermentationApplication application;
    TEST_ASSERT_TRUE(platform.begin({true}));
    TEST_ASSERT_TRUE(
        application.begin(platform, store, timeZoneResolver, time));
    TEST_ASSERT_FALSE(
        FermentationApplicationTestAccess::chainPresent(application));
    TEST_ASSERT_FALSE(application.attachActuationPorts(
        ActuatorPlanSinkPorts{&peltier, &outerFan, &innerFan},
        testChainParameters()));
    for (int i = 0; i < 5; ++i) application.update();
    TEST_ASSERT_TRUE(peltier.commandJournal().empty());
    TEST_ASSERT_TRUE(outerFan.commandJournal().empty());
    TEST_ASSERT_TRUE(innerFan.commandJournal().empty());
}

}  // namespace

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------------------
// R1 trial plan S6/S2: firmware temperature safety and regulation readiness.
// ---------------------------------------------------------------------------

// A cooling-body excursion trips the supervisor: Peltier off at once, a visible
// latched fault, the permitted fan run-on is not cut, and nothing re-arms
// without a restart.
void test_s6_trip_locks_peltier_is_visible_and_latched() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.peltierOn());
    chain.cooling.setCelsius(85.0);  // above the cooling intervention limit
    chain.step();
    TEST_ASSERT_FALSE(chain.peltierOn());
    chain.assertSafeOutputs();
    const auto evaluation = chain.application.thermalSafetyEvaluation();
    TEST_ASSERT_TRUE(evaluation.status == ThermalSafetyStatus::Tripped);
    TEST_ASSERT_TRUE(evaluation.reason ==
                     ThermalSafetyReason::CoolingUpperIntervention);
    TEST_ASSERT_TRUE(chain.application.lifecycleState() ==
                     ApplicationLifecycleState::ServiceRequired);
    TEST_ASSERT_TRUE(chain.application.presentationState().faultCode ==
                     FaultCode::TemperatureSafetyLimit);
    // Values return to normal: the latch holds, nothing re-enables the Peltier
    // and the configuration is refused until a restart.
    chain.cooling.setCelsius(30.0);
    for (int i = 0; i < 40; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
        chain.assertSafeOutputs();
    }
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Tripped);
    // Re-configuration is refused while the run exists (and the latch holds).
    TEST_ASSERT_TRUE(
        chain.application.configureThermalSafety(testThermalLimits()) ==
        ThermalSafetyConfigureResult::RunActiveOrUnknown);
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Tripped);
    // The fan run-on of the planner ended on its own schedule (not stuck on).
    TEST_ASSERT_FALSE(chain.outerFan.enabled());
}

void test_s6_trip_keeps_the_planner_outer_fan_run_on() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.outerFan.enabled());
    chain.cooling.setCelsius(85.0);
    chain.step();
    TEST_ASSERT_FALSE(chain.peltierOn());
    // The outer fan is switched off only after the configured run-on (3 s in
    // this fixture) - never earlier than the Peltier, never left on forever.
    bool fanWasOnAfterPeltierOff = chain.outerFan.enabled();
    for (int i = 0; i < 12; ++i) {
        chain.step(500U);
        fanWasOnAfterPeltierOff =
            fanWasOnAfterPeltierOff || chain.outerFan.enabled();
        chain.assertSafeOutputs();
    }
    TEST_ASSERT_TRUE(fanWasOnAfterPeltierOff);
    TEST_ASSERT_FALSE(chain.outerFan.enabled());
}

// Stale raw samples block (no latch); fresh samples bring it back to Ok.
void test_s6_stale_raw_samples_block_without_latching() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    chain.time.advanceMonotonicMillis(6'000U);  // no new raw publication
    chain.application.update();
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Blocked);
    TEST_ASSERT_FALSE(chain.peltierOn());
    chain.step();  // fresh raw samples again after a gap: observation restarts
    auto evaluation = chain.application.thermalSafetyEvaluation();
    TEST_ASSERT_TRUE(evaluation.status == ThermalSafetyStatus::Blocked);
    TEST_ASSERT_TRUE(evaluation.reason ==
                     ThermalSafetyReason::TrendObservationPending);
    TEST_ASSERT_FALSE(chain.peltierOn());
    for (int i = 0; i < 6; ++i) chain.step();  // half of the 10 s window
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Ok);
    TEST_ASSERT_TRUE(chain.application.lifecycleState() ==
                     ApplicationLifecycleState::Ready);
}

// Without any limits the supervisor is Unconfigured: even complete other
// evidence never releases the Peltier.
void test_s6_unconfigured_thermal_safety_never_releases_the_peltier() {
    Chain chain(testChainParameters());
    chain.installPlannerParameters(false);
    chain.air.setCelsius(20.0);
    chain.cooling.setCelsius(20.0);
    chain.product.setCelsius(20.0);
    chain.warmUpSensors();
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Unconfigured);
    TEST_ASSERT_FALSE(chain.tryStartManualRun());
    for (int i = 0; i < 20; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
}

// R221-2: the protection is never reconfigured while a run exists. A refused
// call changes neither the limits nor the state, the latch or the running
// invalid-episode timer.
void test_s6_configuration_is_refused_during_an_active_run() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.application.uiSnapshot().home.mode ==
                     FermentationHomeMode::ActiveRun);
    const auto limitsBefore = chain.application.thermalSafetyLimits();
    auto wider = testThermalLimits();
    wider.coolingInterventionUpperCelsius = 85.0;  // would widen the limit
    wider.coolingEmergencyUpperCelsius = 95.0;
    TEST_ASSERT_TRUE(chain.application.configureThermalSafety(wider) ==
                     ThermalSafetyConfigureResult::RunActiveOrUnknown);
    TEST_ASSERT_TRUE(
        chain.application.configureThermalSafety(testThermalLimits()) ==
        ThermalSafetyConfigureResult::RunActiveOrUnknown);
    const auto limitsAfter = chain.application.thermalSafetyLimits();
    TEST_ASSERT_TRUE(limitsAfter.coolingInterventionUpperCelsius ==
                     limitsBefore.coolingInterventionUpperCelsius);
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Ok);
    TEST_ASSERT_TRUE(chain.application.uiSnapshot().home.mode ==
                     FermentationHomeMode::ActiveRun);
    // The original (narrower) limit is still in force: a value between the old
    // and the refused wider limit trips.
    chain.cooling.setCelsius(82.0);
    chain.step();
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Tripped);
    TEST_ASSERT_FALSE(chain.peltierOn());
}

// A running invalid-reading episode is not reset by a refused configuration:
// the loss latch still fires on its original schedule.
void test_s6_a_refused_configuration_does_not_reset_the_invalid_episode() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    chain.cooling.setFailed();  // raw BusFault: Blocked, timer starts
    for (int i = 0; i < 15; ++i) {
        chain.step();
        TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                         ThermalSafetyStatus::Blocked);
    }
    TEST_ASSERT_TRUE(
        chain.application.configureThermalSafety(testThermalLimits()) ==
        ThermalSafetyConfigureResult::RunActiveOrUnknown);
    for (int i = 0; i < 4; ++i) chain.step();  // the 20 s latch is near
    for (int i = 0; i < 3; ++i) chain.step();  // passed on the original timer
    const auto evaluation = chain.application.thermalSafetyEvaluation();
    TEST_ASSERT_TRUE(evaluation.status == ThermalSafetyStatus::Tripped);
    TEST_ASSERT_TRUE(evaluation.reason == ThermalSafetyReason::SampleLoss);
    TEST_ASSERT_FALSE(chain.peltierOn());
}

// The trend history survives a refused configuration (a dangerous rise during
// the run still trips on its original observation).
void test_s6_a_refused_configuration_keeps_the_trend_history() {
    auto limits = testThermalLimits();
    limits.coolingMaxRiseCelsiusPerMinute = 6.0;
    Chain chain(testChainParameters());
    chain.installPlannerParameters(false);
    TEST_ASSERT_TRUE(chain.application.configureThermalSafety(limits) ==
                     ThermalSafetyConfigureResult::Accepted);
    chain.air.setCelsius(20.0);
    chain.cooling.setCelsius(20.0);
    chain.product.setCelsius(20.0);
    chain.warmUpSensors();
    TEST_ASSERT_TRUE(chain.tryStartManualRun());
    double cooling = 20.0;
    bool tripped = false;
    for (int i = 0; i < 40 && !tripped; ++i) {
        cooling += 0.5;  // +30 K/min at 1 s steps
        chain.cooling.setCelsius(cooling);
        chain.step();
        if (i == 3) {
            TEST_ASSERT_TRUE(chain.application.configureThermalSafety(limits) ==
                             ThermalSafetyConfigureResult::RunActiveOrUnknown);
        }
        tripped = chain.application.thermalSafetyEvaluation().status ==
                  ThermalSafetyStatus::Tripped;
    }
    TEST_ASSERT_TRUE(tripped);
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().reason ==
                         ThermalSafetyReason::CoolingRiseRate ||
                     chain.application.thermalSafetyEvaluation().reason ==
                         ThermalSafetyReason::CoolingUpperIntervention);
    TEST_ASSERT_FALSE(chain.peltierOn());
}

// `thermal clear` during a run is safety-directed: the Peltier is blocked at
// once, the fan run-on is kept, and nothing restarts silently (a refused
// re-configuration, the run keeps its blocked gate).
void test_s6_clear_during_a_run_blocks_the_peltier_and_cannot_restart_silently() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.peltierOn());
    chain.application.clearThermalSafetyConfiguration();
    // Immediately (no further loop iteration) the Peltier is off.
    TEST_ASSERT_FALSE(chain.peltierOn());
    chain.assertSafeOutputs();
    TEST_ASSERT_TRUE(chain.application.thermalSafetyEvaluation().status ==
                     ThermalSafetyStatus::Unconfigured);
    // The planner keeps its run-on schedule and ends it by itself.
    bool fanOn = chain.outerFan.enabled();
    for (int i = 0; i < 14; ++i) {
        chain.step(500U);
        fanOn = fanOn || chain.outerFan.enabled();
        TEST_ASSERT_FALSE(chain.peltierOn());
        chain.assertSafeOutputs();
    }
    TEST_ASSERT_TRUE(fanOn);
    TEST_ASSERT_FALSE(chain.outerFan.enabled());
    // No silent restart: a re-configuration during the run is refused, the
    // gate stays denied for any amount of time.
    TEST_ASSERT_TRUE(
        chain.application.configureThermalSafety(testThermalLimits()) ==
        ThermalSafetyConfigureResult::RunActiveOrUnknown);
    for (int i = 0; i < 40; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
    }
    TEST_ASSERT_TRUE(chain.application.uiSnapshot().home.mode ==
                     FermentationHomeMode::ActiveRun);
    // After the run ends, the protection can be configured again, but a new
    // start is needed (and refused until everything is ready).
    chain.stopRun();
    TEST_ASSERT_TRUE(
        chain.application.configureThermalSafety(testThermalLimits()) ==
        ThermalSafetyConfigureResult::Accepted);
    TEST_ASSERT_FALSE(chain.peltierOn());
}

// Not started: the run state is unknown, so the configuration is refused.
void test_s6_configuration_without_a_run_state_is_refused() {
    FermentationApplication application;
    TEST_ASSERT_TRUE(application.configureThermalSafety(testThermalLimits()) ==
                     ThermalSafetyConfigureResult::RunActiveOrUnknown);
    TEST_ASSERT_FALSE(application.thermalSafetyEvaluation().status ==
                      ThermalSafetyStatus::Ok);
}

// S2: the start admission needs regulation readiness at prepare AND confirm.
void test_s2_start_admission_matrix() {
    {  // everything ready -> start possible
        Chain chain(testChainParameters());
        chain.installPlannerParameters();
        chain.warmUpSensors();
        TEST_ASSERT_TRUE(chain.tryStartManualRun());
    }
    {  // no planner parameters
        Chain chain(testChainParameters());
        chain.installThermalSafety();
        chain.warmUpSensors();
        TEST_ASSERT_FALSE(chain.tryStartManualRun());
    }
    {  // PI parameters unconfigured
        Chain chain(kControlChainParametersUnconfiguredUntilIssue35);
        chain.installPlannerParameters();
        chain.warmUpSensors();
        TEST_ASSERT_FALSE(chain.tryStartManualRun());
    }
    {  // thermal safety not configured
        Chain chain(testChainParameters());
        chain.installPlannerParameters(false);
        chain.warmUpSensors();
        TEST_ASSERT_FALSE(chain.tryStartManualRun());
    }
    {  // thermal safety blocked (stale raw samples)
        Chain chain(testChainParameters());
        chain.installPlannerParameters();
        chain.warmUpSensors();
        chain.time.advanceMonotonicMillis(6'000U);
        TEST_ASSERT_FALSE(chain.tryStartManualRun());
    }
    {  // thermal safety tripped (limit excursion before the start)
        Chain chain(testChainParameters());
        chain.installPlannerParameters();
        chain.warmUpSensors();
        chain.cooling.setCelsius(85.0);
        chain.step();
        TEST_ASSERT_FALSE(chain.tryStartManualRun());
    }
}

// A state jump between prepare and confirm refuses the start at confirm.
void test_s2_state_jump_between_prepare_and_confirm_is_refused() {
    for (const int mode : {0, 1, 2}) {
        Chain chain(testChainParameters());
        chain.installPlannerParameters();
        chain.warmUpSensors();
        ManualTimedRunValues values;
        values.targetTemperatureCelsius = 30.0;
        values.durationMinutes = 60U;
        values.qualificationBandCelsius = 0.5;
        values.qualificationDurationMinutes = 10U;
        values.maximumTargetReachMinutes = 180U;
        FermentationUiCommandContext context;
        context.expected = chain.application.uiSnapshot().revisions;
        context.monotonicMillis = chain.time.monotonicMillis();
        const auto prepared =
            FermentationApplicationTestAccess::prepareStartManualTimedBody(
                chain.application, context, values);
        TEST_ASSERT_TRUE(prepared.request.has_value());
        if (mode == 0) {
            chain.cooling.setCelsius(85.0);  // trip
            chain.step();
        } else if (mode == 1) {
            chain.time.advanceMonotonicMillis(6'000U);  // raw samples go stale
        } else {
            chain.air.setFailed();  // raw sample fault -> blocked
            chain.step();
        }
        const auto confirmed = chain.application.confirmPrepared(prepared);
        TEST_ASSERT_FALSE(confirmed.request.has_value());
        TEST_ASSERT_TRUE(chain.application.uiSnapshot().home.mode !=
                         FermentationHomeMode::ActiveRun);
    }
}

// The program start is refused before any identity-effective step.
void test_s2_program_start_is_refused_before_the_command_identity_is_used() {
    Chain chain(kControlChainParametersUnconfiguredUntilIssue35);
    chain.warmUpSensors();
    const auto before =
        FermentationApplicationTestAccess::coordinator(chain.application)
            .commandIdHighWater();
    FermentationUiCommandContext context;
    context.expected = chain.application.uiSnapshot().revisions;
    context.monotonicMillis = chain.time.monotonicMillis();
    FermentationUiStartProgramIntent intent;
    intent.candidate.programId =
        FactoryProgramCatalog::programs().front().program.id;
    const auto result = chain.application.prepareStartProgram(context, intent);
    TEST_ASSERT_TRUE(result.status ==
                     FermentationApplicationRequestStatus::Unavailable);
    TEST_ASSERT_FALSE(result.request.has_value());
    const auto after =
        FermentationApplicationTestAccess::coordinator(chain.application)
            .commandIdHighWater();
    TEST_ASSERT_TRUE(before == after);
}

// ---- #32 C1 (plan Rev. 2 section 4): diagnosis of the COMPUTED results
// ------- The observation is a diagnosis of what the existing code computed in
// the last tick. It never states a confirmed output: the driver's apply()
// returns void.

std::uint32_t observedTick(const FermentationApplication& application) {
    const auto value = application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    return value->tickSequence;
}

// T32-01: the diagnosis equals the tick the chain computed; ticks count up by
// one; a request counts as accepted only through the sequence comparison; the
// STOP run-on is reported and ends.
void test_t32_01_positive_diagnosis_matches_the_computed_ticks() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    auto value = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    TEST_ASSERT_TRUE(value->chainEpoch >= 1U);
    TEST_ASSERT_TRUE(value->interlockPermission ==
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(value->planStatus == ActuatorPlanStatus::Active);
    TEST_ASSERT_TRUE(value->appliedDirection ==
                     AbstractControlDirection::Heating);
    TEST_ASSERT_TRUE(value->outerFanEnabled);
    TEST_ASSERT_TRUE(value->evaluation.has_value());
    TEST_ASSERT_TRUE(value->observedAtMonotonicMillis ==
                     chain.time.monotonicMillis());

    bool matched = false;
    std::uint32_t last = value->tickSequence;
    for (int i = 0; i < 12; ++i) {
        chain.step();
        value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_EQUAL_UINT32(last + 1U, value->tickSequence);
        last = value->tickSequence;
        // `m` is true only if a request exists and the same tick accepted
        // exactly that sequence.
        if (requestAcceptedByPlanner(*value)) {
            matched = true;
            TEST_ASSERT_TRUE(value->evaluation->hasRequest);
            TEST_ASSERT_TRUE(value->hasAcceptedSequence);
            TEST_ASSERT_TRUE(value->acceptedCommandSequence ==
                             value->evaluation->requestSequence);
        }
    }
    TEST_ASSERT_TRUE(matched);

    // STOP with the planner's run-on: the remaining time is reported while the
    // fan is computed on and decreases; afterwards no run-on is reported.
    chain.stopRun();
    bool sawRunOn = false;
    std::uint64_t previous = std::numeric_limits<std::uint64_t>::max();
    for (int i = 0; i < 24; ++i) {
        chain.step(500U);
        value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        if (value->hasOuterRunOn) {
            sawRunOn = true;
            TEST_ASSERT_TRUE(value->outerFanEnabled);
            TEST_ASSERT_TRUE(value->outerRunOnRemainingMillis <= previous);
            previous = value->outerRunOnRemainingMillis;
        }
    }
    TEST_ASSERT_TRUE(sawRunOn);
    TEST_ASSERT_FALSE(value->hasOuterRunOn);
    TEST_ASSERT_FALSE(value->outerFanEnabled);
}

// T32-02 (a): without a chain the diagnosis is absent.
void test_t32_02a_no_chain_means_no_diagnosis() {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource time;
    time.setUnixTimeSeconds(1'700'000'000LL);
    FermentationApplication application;
    TEST_ASSERT_TRUE(platform.begin({true}));
    TEST_ASSERT_FALSE(application.actuationObservation().has_value());
    TEST_ASSERT_TRUE(
        application.begin(platform, store, timeZoneResolver, time));
    for (int i = 0; i < 5; ++i) application.update();
    TEST_ASSERT_FALSE(application.actuationObservation().has_value());
}

// T32-02 (b): teardown and re-begin remove the diagnosis until the first tick
// of the rebuilt chain, which starts a new epoch and new counters.
void test_t32_02b_rebuild_removes_the_diagnosis_until_the_first_tick() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    const auto before = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(before.has_value());
    TEST_ASSERT_TRUE(chain.application.begin(
        chain.platform, chain.store, chain.timeZoneResolver, chain.time));
    TEST_ASSERT_FALSE(chain.application.actuationObservation().has_value());
    chain.step();
    const auto after = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(after.has_value());
    TEST_ASSERT_EQUAL_UINT32(before->chainEpoch + 1U, after->chainEpoch);
    TEST_ASSERT_EQUAL_UINT32(1U, after->tickSequence);
    TEST_ASSERT_EQUAL_UINT32(0U, after->transitionCount);
    // The evaluation of the old chain is not carried over as if current.
    TEST_ASSERT_TRUE(!after->evaluation.has_value() ||
                     after->evaluation->evaluatedAtMonotonicMillis ==
                         chain.time.monotonicMillis());
}

// T32-02 (c): a tick that cannot compute leaves no earlier diagnosis behind.
void test_t32_02c_a_tick_without_run_state_clears_the_diagnosis() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    TEST_ASSERT_TRUE(chain.application.actuationObservation().has_value());
    FermentationApplicationTestAccess::dropRuntimeRunState(chain.application);
    chain.application.update();
    TEST_ASSERT_FALSE(chain.application.actuationObservation().has_value());
}

// T32-02 (d): the product default has an attached but unconfigured chain
// (SIM-218-03): the diagnosis exists after the first tick, shows `Unconfigured`
// and never a successful evaluation or an accepted request.
void test_t32_02d_product_default_is_present_unconfigured_and_not_successful() {
    {
        Chain chain(kControlChainParametersUnconfiguredUntilIssue35, true);
        chain.warmUpSensors();
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_TRUE(value->planStatus == ActuatorPlanStatus::Unconfigured);
        TEST_ASSERT_TRUE(value->planReason ==
                         ActuatorPlanReason::NoCommissioning);
        TEST_ASSERT_FALSE(value->outerFanEnabled);
        TEST_ASSERT_FALSE(requestAcceptedByPlanner(*value));
        if (value->evaluation.has_value()) {
            TEST_ASSERT_TRUE(value->evaluation->status !=
                             TemperatureControlStatus::Demand);
            TEST_ASSERT_FALSE(value->evaluation->hasRequest);
        }
    }
    {
        // Without a sensor quality configuration nothing is evaluated.
        Chain chain(kControlChainParametersUnconfiguredUntilIssue35, false);
        for (int i = 0; i < 5; ++i) chain.step();
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_FALSE(value->evaluation.has_value());
        TEST_ASSERT_TRUE(value->planStatus == ActuatorPlanStatus::Unconfigured);
    }
}

// T32-02 (e): a refused outer fan. The diagnosis stays the computed plan; it
// reports no refusal and is not the sink state: the planner computed the fan
// on while the sink is off.
void test_t32_02e_refused_outer_fan_diagnosis_is_computed_not_confirmed() {
    Chain chain(testChainParameters());
    chain.outerFan.setAcceptingCommands(false);
    chain.installPlannerParameters();
    chain.warmUpSensors();
    chain.startManualRun();
    bool computedOnWhileSinkOff = false;
    for (int i = 0; i < 40; ++i) {
        chain.step();
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_FALSE(chain.outerFan.enabled());
        if (value->outerFanEnabled) computedOnWhileSinkOff = true;
    }
    TEST_ASSERT_TRUE(chain.outerFan.rejectedCommandCount() > 0U);
    TEST_ASSERT_TRUE(computedOnWhileSinkOff);
}

// T32-02 (f)/(g): sensor failure and stale evidence. No fresh evaluation is
// made; the last evaluation keeps its own (older) time and is never shown as
// current; no request is accepted.
void test_t32_02f_stale_evidence_keeps_the_old_evaluation_time() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    const auto live = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(live.has_value() && live->evaluation.has_value());
    chain.publishEvidence = false;
    for (int i = 0; i < 6; ++i) chain.step();
    const auto stale = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(stale.has_value());
    TEST_ASSERT_TRUE(stale->evaluation.has_value());
    TEST_ASSERT_TRUE(stale->evaluation->evaluatedAtMonotonicMillis <
                     stale->observedAtMonotonicMillis);
    TEST_ASSERT_FALSE(requestAcceptedByPlanner(*stale));
    TEST_ASSERT_TRUE(stale->interlockPermission !=
                     ActuatorSafetyGateStatus::Allowed);
}

// T32-02 (h): the interlock verdict is not the planner gate. A structurally
// invalid control context makes the orchestrator hand the planner an
// unresolved gate while the interlock verdict stays as computed.
void test_t32_02h_interlock_verdict_is_not_the_restricted_planner_gate() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    auto& run =
        FermentationApplicationTestAccess::runtimeState(chain.application);
    // A timed run with an additional manual run is structurally inconsistent:
    // the effective control context becomes invalid.
    TEST_ASSERT_FALSE(run.activeManualRun.has_value());
    run.activeManualRun.emplace();
    chain.step();
    const auto value = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    TEST_ASSERT_TRUE(value->interlockPermission ==
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(value->planReason ==
                     ActuatorPlanReason::SafetyGateUnresolved);
    TEST_ASSERT_TRUE(value->planStatus != ActuatorPlanStatus::Active);
}

// T32-02 (i): after a lifecycle change (trip -> ServiceRequired) the diagnosis
// is still exactly the last computed tick: the verdicts, the lifecycle at the
// end of that tick and the run-on, with no confirmed output.
void test_t32_02i_diagnosis_after_a_lifecycle_change_is_the_last_computed_tick() {
    Chain chain(testChainParameters());
    chain.establishHeating();
    chain.cooling.setCelsius(85.0);
    chain.step();
    auto value = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    TEST_ASSERT_TRUE(value->lifecycleAtTick ==
                     ApplicationLifecycleState::ServiceRequired);
    TEST_ASSERT_TRUE(value->thermalStatus == ThermalSafetyStatus::Tripped);
    TEST_ASSERT_TRUE(value->interlockPermission !=
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(value->appliedDirection == AbstractControlDirection::Idle);
    const auto trippedTick = value->tickSequence;
    chain.step(500U);
    value = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    TEST_ASSERT_EQUAL_UINT32(trippedTick + 1U, value->tickSequence);
    TEST_ASSERT_TRUE(value->lifecycleAtTick ==
                     ApplicationLifecycleState::ServiceRequired);
    TEST_ASSERT_TRUE(value->hasOuterRunOn || !value->outerFanEnabled);
}

// T32-03: reading changes nothing. Two identical chains, one queried before
// every step: ticks, transitions and every sink journal are identical.
void test_t32_03_the_query_is_read_only() {
    const auto run = [](bool query) {
        Chain chain(testChainParameters());
        chain.installPlannerParameters();
        chain.air.setCelsius(20.0);
        chain.cooling.setCelsius(20.0);
        chain.product.setCelsius(20.0);
        chain.warmUpSensors();
        chain.startManualRun();
        for (int i = 0; i < 30; ++i) {
            if (query) {
                static_cast<void>(chain.application.actuationObservation());
                static_cast<void>(chain.application.actuationObservation());
            }
            chain.step();
        }
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        return std::array<std::size_t, 6>{
            chain.peltier.commandJournal().size(),
            chain.outerFan.commandJournal().size(),
            chain.innerFan.commandJournal().size(),
            static_cast<std::size_t>(value->tickSequence),
            static_cast<std::size_t>(value->transitionCount),
            static_cast<std::size_t>(value->outerFanEnabled ? 1U : 0U)};
    };
    const auto without = run(false);
    const auto with = run(true);
    for (std::size_t i = 0U; i < without.size(); ++i) {
        TEST_ASSERT_EQUAL_UINT32(without[i], with[i]);
    }
}

// T32-04: time passing alone is no transition; a real change is exactly one.
void test_t32_04_transitions_ignore_time_and_count_real_changes() {
    Chain chain(testChainParameters());
    chain.warmUpSensors();
    // Enter the long-interval observation regime before taking the baseline:
    // the first long interval can change the observed sensor-fault mask.
    chain.step(60'000U);
    const auto base = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(base.has_value());
    // Many ticks over a long time at the same state: no transition.
    for (int i = 0; i < 60; ++i) chain.step(60'000U);
    const auto later = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(later.has_value());
    TEST_ASSERT_TRUE(later->tickSequence > base->tickSequence + 50U);
    TEST_ASSERT_EQUAL_UINT32(base->transitionCount, later->transitionCount);
    // A real change (an explicit run start changes the computed state) counts.
    chain.installPlannerParameters();
    chain.warmUpSensors();
    chain.startManualRun();
    chain.step();
    const auto changed = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(changed.has_value());
    TEST_ASSERT_TRUE(changed->transitionCount > later->transitionCount);
}

// ---------------------------------------------------------------------------
// V2 evidence (docs/tasks/issue-35-v2-contract-evidence-plan.md, Rev. 2, S1).
// These tests characterise the EXISTING code; they change no product code.
// All numbers are TEST fixtures, not proposals (#35). Each test is labelled:
//   (i)  assertion of a quoted contract sentence (a failure is a finding), or
//   (ii) observation of a property that no contract sentence specifies; the
//        values are pinned only so that a change becomes visible. An (ii) test
//        passing is NOT a statement that the contract is fulfilled.
// The four cases are kept apart (plan section 2): F1 publication outage,
// F2 arrival rejection, F3 running watchdog trip, F4 existing latch.
// ---------------------------------------------------------------------------

// TEST value: smaller than the thermal-protection sample age of
// testThermalLimits() (5 s), so that a held-up loop can keep the gate open
// (F3) or, with a longer hold-up, close it (F2).
ActuatorPlannerParameters v2PlannerParameters() {
    ActuatorPlannerParameters parameters = testPlannerParameters();
    parameters.requestWatchdogMillis = 2'000U;
    return parameters;
}

void v2EstablishHeating(Chain& chain) {
    chain.installPlannerParameters(true, v2PlannerParameters());
    chain.air.setCelsius(20.0);
    chain.cooling.setCelsius(20.0);
    chain.product.setCelsius(20.0);
    chain.warmUpSensors();
    chain.startManualRun();
    TEST_ASSERT_TRUE(chain.runUntilPeltierOn() > 0);
    const auto live = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(live.has_value());
    TEST_ASSERT_TRUE(live->interlockPermission ==
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_FALSE(live->watchdogFaultActive);
}

bool v2LatchPresent(const Chain& chain) {
    return FermentationApplicationTestAccess::planner(chain.application)
        .state()
        .latchedWatchdogFault.has_value();
}

// (i) F1. Missing publication closes the gate: Peltier off, planner reason
// SafetyGateUnresolved, NO watchdog latch (priority order I-3 before I-5).
// The clear rule of SafetySensorUnavailable is "fresh valid evidence" and
// "no sensor latch" (SAFETY_AND_FAULTS.md): the gate re-opens with fresh
// publication and nothing sticky is required or left over. The outer fan
// run-on after a stale request (ACTUATOR_TIMING.md) is observed to end.
void test_v2_p1_f1_publication_outage_gates_without_latch_and_reopens() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);

    chain.publishEvidence = false;
    for (int i = 0; i < 8; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        TEST_ASSERT_FALSE(chain.peltierOn());
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_TRUE(value->interlockPermission !=
                         ActuatorSafetyGateStatus::Allowed);
        TEST_ASSERT_TRUE(value->planReason ==
                         ActuatorPlanReason::SafetyGateUnresolved);
        TEST_ASSERT_FALSE(value->watchdogFaultActive);
        TEST_ASSERT_FALSE(v2LatchPresent(chain));
        if (i == 0) {
            TEST_ASSERT_TRUE(value->hasOuterRunOn);
            TEST_ASSERT_TRUE(chain.outerFan.enabled());
        }
    }
    TEST_ASSERT_FALSE(chain.outerFan.enabled());

    chain.publishEvidence = true;
    bool reopened = false;
    for (int i = 0; i < 12 && !reopened; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        TEST_ASSERT_FALSE(v2LatchPresent(chain));
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        reopened =
            value->interlockPermission == ActuatorSafetyGateStatus::Allowed;
    }
    TEST_ASSERT_TRUE(reopened);
}

// Frozen acquisition timestamp with ongoing producer publications and ticks.
// Synthetic values only: distinguish sample age from missing publications.
void test_i5_frozen_sample_timestamp_closes_gate_despite_publications() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);
    chain.air.freezeTimestamp();
    const auto frozenAt = chain.time.monotonicMillis();
    bool gateClosed = false;
    bool ageFailureObserved = false;
    for (int i = 0; i < 12; ++i) {
        chain.time.advanceMonotonicMillis(1'000U);
        chain.application.publishRawTemperatureSamples(
            chain.producer->readRawSamples());
        const auto phase = chain.application.publishedProcessState()
                               .value_or(ProcessRuntimeState{})
                               .state;
        const auto evidence = chain.producer->sample(phase);
        TEST_ASSERT_TRUE(evidence.has_value());
        TEST_ASSERT_EQUAL_UINT64(chain.time.monotonicMillis(),
                                 evidence->evaluationMonotonicMillis);
        TEST_ASSERT_EQUAL_UINT64(frozenAt,
                                 chain.air.read().monotonicTimestampMs());
        if (chain.time.monotonicMillis() - frozenAt > 10'000U) {
            TEST_ASSERT_TRUE(evidence->air.quality ==
                             device_platform::SensorQuality::Failed);
            ageFailureObserved = true;
        }
        chain.application.publishOwningRuntimeEvidence(*evidence);
        chain.application.update();
        chain.assertSafeOutputs();
        const auto observation = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(observation.has_value());
        if (chain.time.monotonicMillis() - frozenAt == 6'000U) {
            const auto thermal = chain.application.thermalSafetyEvaluation();
            TEST_ASSERT_TRUE(thermal.status == ThermalSafetyStatus::Blocked);
            TEST_ASSERT_TRUE(thermal.reason ==
                             ThermalSafetyReason::SampleStale);
            TEST_ASSERT_TRUE(observation->interlockPermission !=
                             ActuatorSafetyGateStatus::Allowed);
            TEST_ASSERT_FALSE(chain.peltierOn());
        }
        if (observation->interlockPermission !=
            ActuatorSafetyGateStatus::Allowed) {
            gateClosed = true;
            TEST_ASSERT_FALSE(chain.peltierOn());
        }
        if (ageFailureObserved) {
            TEST_ASSERT_TRUE(observation->interlockPermission !=
                             ActuatorSafetyGateStatus::Allowed);
            TEST_ASSERT_FALSE(chain.peltierOn());
        }
    }
    TEST_ASSERT_TRUE(gateClosed);
    TEST_ASSERT_TRUE(ageFailureObserved);
}

// Fault injection into an otherwise active host chain, not a demonstration
// that normal production lifecycle reaches this inconsistent state.
void test_i5_missing_runtime_state_skips_planner_with_active_mock_output() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);
    const auto commandCount = chain.peltier.commandJournal().size();
    const auto before =
        FermentationApplicationTestAccess::planner(chain.application)
            .state()
            .lastNewRequestAcceptedAtMonotonicMillis;
    TEST_ASSERT_TRUE(before.has_value());
    TEST_ASSERT_TRUE(chain.peltierOn());
    FermentationApplicationTestAccess::dropRuntimeRunState(chain.application);
    chain.time.advanceMonotonicMillis(10'000U);
    chain.application.update();
    TEST_ASSERT_FALSE(chain.application.actuationObservation().has_value());
    TEST_ASSERT_TRUE(chain.peltierOn());
    TEST_ASSERT_EQUAL_UINT(commandCount, chain.peltier.commandJournal().size());
    TEST_ASSERT_TRUE(
        FermentationApplicationTestAccess::planner(chain.application)
            .state()
            .lastNewRequestAcceptedAtMonotonicMillis == before);
}

// (i) F2. An arrival rejection (StaleOnArrivalWatchdog) with a closed gate
// leaves NO latch: the held-up loop is longer than the thermal-protection
// sample age, so the interlock verdict is not Allowed at the tick; phase B
// returns at I-3 before the running watchdog (I-5) is evaluated.
void test_v2_p2_f2_arrival_rejection_with_closed_gate_sets_no_latch() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);

    chain.stepWithLatency(1'000U, 6'000U);
    chain.assertSafeOutputs();
    const auto value = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    TEST_ASSERT_TRUE(value->admissionOutcome ==
                     ActuatorAdmissionOutcome::StaleOnArrivalWatchdog);
    TEST_ASSERT_TRUE(value->interlockPermission !=
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(value->planReason ==
                     ActuatorPlanReason::SafetyGateUnresolved);
    TEST_ASSERT_FALSE(value->watchdogFaultActive);
    TEST_ASSERT_FALSE(v2LatchPresent(chain));
    TEST_ASSERT_FALSE(ActuationInterlock::hasFault(
        value->observedFaults, FaultCode::ActuatorRequestWatchdog));
    TEST_ASSERT_FALSE(
        chain.application.uiSnapshot().status.presentation.controlFaultActive(
            FaultCode::ActuatorRequestWatchdog));
    TEST_ASSERT_FALSE(chain.peltierOn());
    for (int i = 0; i < 12; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        TEST_ASSERT_FALSE(v2LatchPresent(chain));
    }
}

// (i) F3 + F4. With the gate open, an arrival rejection together with an
// elapsed running base trips the watchdog through the real chain: latch,
// reason StaleRequestWatchdog, Idle, Peltier off. Fresh publications and a
// stop do not clear the latch (W2: "neue Request ... loescht nicht"). The
// planner reason of later ticks is the gate (I-3 before I-4); the latch is
// asserted through the planner state and `watchdogFaultActive`, not through
// the I-4 reason. MECHANISM test: the trip is reached by holding the loop up
// between publication and update(); whether the product's loop can do that is
// documented separately (plan section 5, routes R-a to R-c).
void test_v2_p3_f3_running_watchdog_trip_through_the_chain_and_f4_latch_persists() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);

    chain.stepWithLatency(1'000U, 3'000U);
    chain.assertSafeOutputs();
    const auto tripped = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(tripped.has_value());
    TEST_ASSERT_TRUE(tripped->admissionOutcome ==
                     ActuatorAdmissionOutcome::StaleOnArrivalWatchdog);
    TEST_ASSERT_TRUE(tripped->planStatus == ActuatorPlanStatus::Idle);
    TEST_ASSERT_TRUE(tripped->planReason ==
                     ActuatorPlanReason::StaleRequestWatchdog);
    TEST_ASSERT_TRUE(tripped->watchdogFaultActive);
    TEST_ASSERT_TRUE(v2LatchPresent(chain));
    TEST_ASSERT_TRUE(tripped->interlockPermission ==
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(ActuationInterlock::hasFault(
        tripped->observedFaults, FaultCode::ActuatorRequestWatchdog));
    TEST_ASSERT_FALSE(chain.peltierOn());
    // "Der Nachlauf gilt auch nach ... veralteter Regelanforderung"
    // (ACTUATOR_TIMING.md): the outer fan runs on, then ends.
    TEST_ASSERT_TRUE(tripped->hasOuterRunOn);
    TEST_ASSERT_TRUE(chain.outerFan.enabled());

    for (int i = 0; i < 6; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        TEST_ASSERT_FALSE(chain.peltierOn());
        TEST_ASSERT_TRUE(v2LatchPresent(chain));
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_TRUE(value->watchdogFaultActive);
        TEST_ASSERT_TRUE(value->interlockPermission !=
                         ActuatorSafetyGateStatus::Allowed);
    }
    TEST_ASSERT_FALSE(chain.outerFan.enabled());
    chain.stopRun();
    for (int i = 0; i < 6; ++i) {
        chain.step();
        TEST_ASSERT_FALSE(chain.peltierOn());
        TEST_ASSERT_TRUE(v2LatchPresent(chain));
    }
}

// ---------------------------------------------------------------------------
// Issue #234 I1 (V2-1, V2-2, V2-3, V2-5; Befundbericht §10). Test fixtures
// only: all numbers are TEST inputs, not proposals. They characterise EXISTING
// code and change no product code. Labels as above: (i) assertion of a quoted
// contract sentence, (ii) observation pinned so that a change becomes visible.
// ---------------------------------------------------------------------------

// Small positive error (target 30 C, TEST sensor value 27.5 C): the quote is
// below the minimum-pulse fraction, so the planner accumulates, and after the
// first pulse the integral contribution is positive. Establishes the state in
// which "Akkumulator verwerfen" and "Integralanteil sperren" are observable.
void v2EstablishAccumulatingWithIntegral(Chain& chain) {
    chain.installPlannerParameters(true, v2PlannerParameters());
    chain.air.setCelsius(27.5);
    chain.cooling.setCelsius(27.5);
    chain.product.setCelsius(27.5);
    chain.warmUpSensors();
    chain.startManualRun();
    const auto& planner =
        FermentationApplicationTestAccess::planner(chain.application).state();
    const auto& controller =
        FermentationApplicationTestAccess::controller(chain.application)
            .state();
    bool established = false;
    for (int i = 0; i < 40 && !established; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        established = controller.integralContributionQuote > 0.0 &&
                      planner.accumulator.accumulatedMillis > 0.0;
    }
    TEST_ASSERT_TRUE(established);
    TEST_ASSERT_FALSE(planner.latchedWatchdogFault.has_value());
    const auto live = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(live.has_value());
    TEST_ASSERT_TRUE(live->interlockPermission ==
                     ActuatorSafetyGateStatus::Allowed);
}

// (i) V2-1 / F2 in the integrated chain. An arrival rejection writes the
// planner feedback `Rejected` and does NOT rebase the running watchdog base
// (a rejected arrival is not a "neue gueltige Regelanforderung"). The base is
// read from the planner state before and after the rejected tick.
void test_v2_i1_f2_arrival_rejection_writes_rejected_feedback_and_keeps_base() {
    Chain chain(testChainParameters());
    v2EstablishAccumulatingWithIntegral(chain);
    const auto& planner =
        FermentationApplicationTestAccess::planner(chain.application).state();

    const auto baseBefore = planner.lastNewRequestAcceptedAtMonotonicMillis;
    TEST_ASSERT_TRUE(baseBefore.has_value());
    TEST_ASSERT_TRUE(!planner.pendingFeedback.has_value() ||
                     planner.pendingFeedback->disposition !=
                         PreviousControlRequestFeedback::Disposition::Rejected);

    chain.stepWithLatency(1'000U, 6'000U);
    chain.assertSafeOutputs();
    const auto value = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(value.has_value());
    TEST_ASSERT_TRUE(value->admissionOutcome ==
                     ActuatorAdmissionOutcome::StaleOnArrivalWatchdog);
    TEST_ASSERT_TRUE(planner.pendingFeedback.has_value());
    TEST_ASSERT_TRUE(planner.pendingFeedback->disposition ==
                     PreviousControlRequestFeedback::Disposition::Rejected);
    TEST_ASSERT_TRUE(planner.lastNewRequestAcceptedAtMonotonicMillis ==
                     baseBefore);
    TEST_ASSERT_FALSE(planner.latchedWatchdogFault.has_value());
}

// (i) V2-2 and V2-3 in the integrated chain, for the closed-gate rejection (F2)
// and for the running watchdog trip (F3): the accumulated request is
// discarded ("... wird die angesammelte Anforderung verworfen",
// ACTUATOR_TIMING.md, precondition accumulatedMillis > 0 is asserted), the
// planner feedback `Rejected` reaches the controller, and the integral
// contribution is locked: it does not grow over the following ticks although
// the control error stays positive. (ii) Not specified by a contract sentence
// and therefore only pinned: the locked integral is HELD, not reset.
void test_v2_i1_trip_discards_the_accumulator_and_locks_the_integral() {
    struct Case {
        std::uint64_t latencyMs;
        bool latchExpected;
    };
    const Case cases[] = {{6'000U, false}, {3'000U, true}};
    for (const auto& scenario : cases) {
        Chain chain(testChainParameters());
        v2EstablishAccumulatingWithIntegral(chain);
        const auto& planner =
            FermentationApplicationTestAccess::planner(chain.application)
                .state();
        const auto& controller =
            FermentationApplicationTestAccess::controller(chain.application)
                .state();
        const double integralBefore = controller.integralContributionQuote;
        TEST_ASSERT_TRUE(integralBefore > 0.0);
        TEST_ASSERT_TRUE(planner.accumulator.accumulatedMillis > 0.0);

        chain.stepWithLatency(1'000U, scenario.latencyMs);
        chain.assertSafeOutputs();
        TEST_ASSERT_EQUAL_DOUBLE(0.0, planner.accumulator.accumulatedMillis);
        TEST_ASSERT_TRUE(planner.pendingFeedback.has_value());
        TEST_ASSERT_TRUE(planner.pendingFeedback->disposition ==
                         PreviousControlRequestFeedback::Disposition::Rejected);
        TEST_ASSERT_EQUAL_INT(scenario.latchExpected ? 1 : 0,
                              planner.latchedWatchdogFault.has_value() ? 1 : 0);

        for (int i = 0; i < 4; ++i) {
            chain.step();
            chain.assertSafeOutputs();
            TEST_ASSERT_FALSE(chain.peltierOn());
            TEST_ASSERT_TRUE(controller.integralContributionQuote <=
                             integralBefore);
            TEST_ASSERT_EQUAL_DOUBLE(0.0,
                                     planner.accumulator.accumulatedMillis);
        }
        // (ii) pinned observation: held, not reset.
        TEST_ASSERT_EQUAL_DOUBLE(integralBefore,
                                 controller.integralContributionQuote);
    }
}

// #234 Rev. 6, lifecycle precondition of the accumulator bound
// (credit < minimum-on of the bound run): credit built in run A does not
// survive the committed run change into run B. Run B binds a minimum-on time
// below A's remaining credit, so a surviving credit would break the bound.
// Synthetic TEST parameters.
void test_i3_run_change_discards_credit_before_rebinding_parameters() {
    Chain chain(testChainParameters());
    v2EstablishAccumulatingWithIntegral(chain);
    const auto& planner =
        FermentationApplicationTestAccess::planner(chain.application);
    const double creditOfRunA = planner.state().accumulator.accumulatedMillis;
    TEST_ASSERT_TRUE(creditOfRunA >= 2.0);

    chain.stopRun();
    TEST_ASSERT_EQUAL_DOUBLE(0.0,
                             planner.state().accumulator.accumulatedMillis);

    ActuatorPlannerParameters runB = v2PlannerParameters();
    runB.minimumOnMillis = static_cast<std::uint64_t>(creditOfRunA / 2.0);
    chain.installPlannerParameters(false, runB);
    chain.warmUpSensors();
    chain.startManualRun();
    TEST_ASSERT_EQUAL_UINT64(runB.minimumOnMillis,
                             planner.parameters().minimumOnMillis);
    TEST_ASSERT_EQUAL_DOUBLE(0.0,
                             planner.state().accumulator.accumulatedMillis);
    for (int i = 0; i < 10; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        TEST_ASSERT_TRUE(planner.state().accumulator.accumulatedMillis <
                         static_cast<double>(runB.minimumOnMillis));
    }
}

// (i) V2-5 route R-c: an open gate without a candidate does not trip the
// watchdog. Target reached (TEST sensor value equals the target): the
// evaluation carries no demand, the planner accepts it (Phase A sets the base)
// and the running base never expires over many watchdog periods.
void test_v2_i1_r_c_open_gate_without_demand_never_trips_the_watchdog() {
    Chain chain(testChainParameters());
    chain.installPlannerParameters(true, v2PlannerParameters());
    chain.air.setCelsius(30.0);
    chain.cooling.setCelsius(30.0);
    chain.product.setCelsius(30.0);
    chain.warmUpSensors();
    chain.startManualRun();
    const auto& planner =
        FermentationApplicationTestAccess::planner(chain.application).state();
    std::optional<std::uint64_t> previousBase;
    for (int i = 0; i < 20; ++i) {
        chain.step();
        chain.assertSafeOutputs();
        TEST_ASSERT_FALSE(chain.peltierOn());
        TEST_ASSERT_FALSE(planner.latchedWatchdogFault.has_value());
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_TRUE(value->interlockPermission ==
                         ActuatorSafetyGateStatus::Allowed);
        TEST_ASSERT_FALSE(value->watchdogFaultActive);
        // Observable state: the last evaluation carries a request with
        // direction Idle and no time quote, and the planner reason is
        // NeutralIdle. acceptedCommand is empty here and NoValidRequest is not
        // observable, so it is not asserted.
        TEST_ASSERT_TRUE(value->planReason == ActuatorPlanReason::NeutralIdle);
        TEST_ASSERT_TRUE(value->evaluation.has_value());
        TEST_ASSERT_TRUE(value->evaluation->requestDirection ==
                         AbstractControlDirection::Idle);
        TEST_ASSERT_EQUAL_DOUBLE(0.0, value->evaluation->requestTimeQuote);
        TEST_ASSERT_TRUE(
            planner.lastNewRequestAcceptedAtMonotonicMillis.has_value());
        if (previousBase.has_value() && i > 2) {
            TEST_ASSERT_TRUE(*planner.lastNewRequestAcceptedAtMonotonicMillis >
                             *previousBase);
        }
        previousBase = planner.lastNewRequestAcceptedAtMonotonicMillis;
    }
}

// M3: real application ticks between UI refreshes and the exact production
// render gate, hit test, workspace and dispatch. A successful host render
// acknowledgement stands in for the display return value.
void test_m3_touch_ack_binds_the_successfully_rendered_episode() {
    using namespace fermentation::main_ui;
    constexpr auto fault = FaultCode::SafetySensorUnavailable;
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::Status);
    UiRenderGate gate;
    UiMemoryGate memory(100U, 20U);
    UiResetHoldContactGate contact;
    const auto packs = makeFermentationUiTextPacks();
    const auto begin = [&] {
        TEST_ASSERT_TRUE(beginProductUiStep(
            memory, contact, [] { return 120U; }, chain.time.monotonicMillis(),
            chain.application, gate, workspace));
    };
    const auto renderRequired = [&] {
        return gate.renderRequired(
            chain.application, workspace, std::nullopt,
            device_platform::DeviceUiNetworkStatus::Unavailable, std::nullopt);
    };
    const auto touch = [&](bool edge) {
        return processWorkspaceTouch(
                   chain.application, workspace, gate.snapshot(), packs,
                   device_platform::LocaleId{"en"}, nullptr,
                   device_platform::DeviceUiNetworkStatus::Unavailable,
                   {std::nullopt, gate.presentation().canonicalTimeZoneId(),
                    gate.presentation().timeZoneRule()},
                   true, 248U, 150U, edge, chain.time.monotonicMillis(), true,
                   &gate)
            .dispatch.outcome;
    };
    const auto current = [&] {
        return chain.application.uiSnapshot().status.presentation;
    };
    const auto dropPublication = [&] {
        chain.publishEvidence = false;
        chain.step();
        TEST_ASSERT_TRUE(current().controlFaultActive(fault));
        TEST_ASSERT_TRUE(chain.application.actuationObservation().has_value());
        TEST_ASSERT_TRUE(ActuationInterlock::hasFault(
            chain.application.actuationObservation()->observedFaults, fault));
    };
    const auto recoverPublication = [&] {
        chain.publishEvidence = true;
        for (int i = 0; i < 12 && current().controlFaultActive(fault); ++i) {
            chain.step();
        }
        TEST_ASSERT_FALSE(current().controlFaultActive(fault));
    };

    dropPublication();
    begin();
    const auto episodeA = current().controlFaultEpisodes[0U];
    TEST_ASSERT_NOT_EQUAL(0U, episodeA);
    TEST_ASSERT_TRUE(touch(true) ==
                     WorkspacePressDispatchOutcome::DecisionOnly);
    TEST_ASSERT_TRUE(renderRequired());
    gate.markRendered();
    recoverPublication();
    dropPublication();
    begin();
    const auto episodeB = current().controlFaultEpisodes[0U];
    TEST_ASSERT_NOT_EQUAL(episodeA, episodeB);
    TEST_ASSERT_FALSE(
        chain.application.acknowledgeControlFault({fault, episodeA}));
    TEST_ASSERT_TRUE(touch(true) ==
                     WorkspacePressDispatchOutcome::DecisionOnly);
    TEST_ASSERT_FALSE(current().controlFaultAcknowledged(fault));
    TEST_ASSERT_TRUE(renderRequired());
    gate.markRenderFailed();
    TEST_ASSERT_TRUE(touch(true) ==
                     WorkspacePressDispatchOutcome::DecisionOnly);
    TEST_ASSERT_TRUE(renderRequired());
    gate.markRendered();
    TEST_ASSERT_TRUE(touch(false) ==
                     WorkspacePressDispatchOutcome::NoTypedPayload);
    TEST_ASSERT_FALSE(current().controlFaultAcknowledged(fault));
    TEST_ASSERT_TRUE(touch(true) ==
                     WorkspacePressDispatchOutcome::OwningOutcome);
    TEST_ASSERT_TRUE(current().controlFaultAcknowledged(fault));

    recoverPublication();
    dropPublication();
    begin();
    TEST_ASSERT_FALSE(current().controlFaultAcknowledged(fault));
    workspace.setPage(FermentationUiPage::Diagnostics);
    TEST_ASSERT_TRUE(renderRequired());
    gate.markRendered();
    workspace.setPage(FermentationUiPage::Status);
    TEST_ASSERT_TRUE(touch(true) ==
                     WorkspacePressDispatchOutcome::DecisionOnly);
    TEST_ASSERT_TRUE(renderRequired());
    gate.markRendered();
    const auto episodeC = current().controlFaultEpisodes[0U];
    FermentationApplicationTestAccess::dropRuntimeRunState(chain.application);
    chain.application.update();
    TEST_ASSERT_FALSE(
        chain.application.acknowledgeControlFault({fault, episodeC}));
    begin();
    TEST_ASSERT_FALSE(current().controlFaultActive(fault));
    TEST_ASSERT_TRUE(touch(true) ==
                     WorkspacePressDispatchOutcome::NoTypedPayload);
    TEST_ASSERT_TRUE(chain.application.begin(
        chain.platform, chain.store, chain.timeZoneResolver, chain.time));
    TEST_ASSERT_FALSE(
        chain.application.acknowledgeControlFault({fault, episodeC}));
    TEST_ASSERT_FALSE(current().controlFaultActive(fault));
}

void test_m3_ack_is_independent_and_watchdog_survives_until_rebuild() {
    constexpr auto sensor = FaultCode::SafetySensorUnavailable;
    constexpr auto watchdog = FaultCode::ActuatorRequestWatchdog;
    const auto run = [&](bool ack) {
        Chain chain(testChainParameters());
        v2EstablishHeating(chain);
        chain.stepWithLatency(1'000U, 3'000U);
        TEST_ASSERT_TRUE(v2LatchPresent(chain));
        chain.publishEvidence = false;
        FermentationApplicationTestAccess::setLoadStatus(
            chain.application, RunPersistenceLoadStatus::FallbackRecovered);
        chain.step();
        const auto before = chain.application.actuationObservation().value();
        const auto presentation =
            chain.application.uiSnapshot().status.presentation;
        TEST_ASSERT_TRUE(presentation.controlFaultActive(sensor));
        TEST_ASSERT_TRUE(presentation.controlFaultActive(watchdog));
        TEST_ASSERT_TRUE(ActuationInterlock::hasFault(
            before.observedFaults, FaultCode::RunPersistenceUntrusted));
        const auto reads = chain.store.reads;
        const auto writes = chain.store.writes;
        const auto peltierCount = chain.peltier.commandJournal().size();
        const auto outerCount = chain.outerFan.commandJournal().size();
        const auto innerCount = chain.innerFan.commandJournal().size();
        const auto runtime = chain.application.publishedProcessState().value();
        const auto lifecycle = chain.application.lifecycleState();
        if (ack) {
            const ControlFaultAck watchdogAck{
                watchdog, presentation.controlFaultEpisodes[1U]};
            TEST_ASSERT_TRUE(
                chain.application.acknowledgeControlFault(watchdogAck));
            TEST_ASSERT_TRUE(
                chain.application.acknowledgeControlFault(watchdogAck));
            const auto after =
                chain.application.uiSnapshot().status.presentation;
            TEST_ASSERT_TRUE(after.controlFaultAcknowledged(watchdog));
            TEST_ASSERT_FALSE(after.controlFaultAcknowledged(sensor));
            TEST_ASSERT_EQUAL_UINT16(before.observedFaults,
                                     after.observedControlFaults);
            TEST_ASSERT_TRUE(chain.application.acknowledgeControlFault(
                {sensor, presentation.controlFaultEpisodes[0U]}));
            TEST_ASSERT_TRUE(
                chain.application.uiSnapshot()
                    .status.presentation.controlFaultAcknowledged(sensor));
        }
        TEST_ASSERT_EQUAL_UINT64(reads, chain.store.reads);
        TEST_ASSERT_EQUAL_UINT64(writes, chain.store.writes);
        TEST_ASSERT_EQUAL_UINT64(peltierCount,
                                 chain.peltier.commandJournal().size());
        TEST_ASSERT_EQUAL_UINT64(outerCount,
                                 chain.outerFan.commandJournal().size());
        TEST_ASSERT_EQUAL_UINT64(innerCount,
                                 chain.innerFan.commandJournal().size());
        TEST_ASSERT_TRUE(runtime.state ==
                         chain.application.publishedProcessState()->state);
        TEST_ASSERT_TRUE(lifecycle == chain.application.lifecycleState());
        TEST_ASSERT_TRUE(sameSemanticState(
            before, chain.application.actuationObservation().value()));

        FermentationApplicationTestAccess::setLoadStatus(
            chain.application, RunPersistenceLoadStatus::Current);
        chain.publishEvidence = true;
        for (int i = 0; i < 6; ++i) chain.step();
        chain.stopRun();
        chain.step();
        TEST_ASSERT_TRUE(v2LatchPresent(chain));
        TEST_ASSERT_FALSE(chain.peltierOn());
        const auto afterStop = chain.application.actuationObservation().value();
        TEST_ASSERT_TRUE(
            chain.application.uiSnapshot()
                .status.presentation.controlFaultAcknowledged(watchdog) == ack);

        MockBidirectionalActuatorSink bootPeltier;
        MockBinaryOutputSink bootOuter;
        MockBinaryOutputSink bootInner;
        FermentationApplication reboot;
        TEST_ASSERT_TRUE(reboot.attachActuationPorts(
            {&bootPeltier, &bootOuter, &bootInner}, testChainParameters()));
        TEST_ASSERT_TRUE(reboot.begin(chain.platform, chain.store,
                                      chain.timeZoneResolver, chain.time));
        reboot.update();
        TEST_ASSERT_FALSE(FermentationApplicationTestAccess::planner(reboot)
                              .state()
                              .latchedWatchdogFault.has_value());
        TEST_ASSERT_FALSE(
            reboot.uiSnapshot().status.presentation.controlFaultActive(
                watchdog));
        TEST_ASSERT_FALSE(
            reboot.uiSnapshot().status.presentation.controlFaultAcknowledged(
                watchdog));
        TEST_ASSERT_TRUE(reboot.actuationObservation()->interlockPermission !=
                         ActuatorSafetyGateStatus::Allowed);
        TEST_ASSERT_FALSE(bootPeltier.forward());
        TEST_ASSERT_FALSE(bootPeltier.reverse());
        return afterStop;
    };
    TEST_ASSERT_TRUE(sameSemanticState(run(false), run(true)));
}

// (ii) F1 observation, NOT a contract assertion: lifecycle state, inner fan
// and the way back. Values are pinned so that a change becomes visible.
void test_v2_obs_f1_lifecycle_inner_fan_and_recovery_are_unchanged_by_the_outage() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);
    const auto before = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(before.has_value());

    chain.publishEvidence = false;
    for (int i = 0; i < 8; ++i) {
        chain.step();
        const auto value = chain.application.actuationObservation();
        TEST_ASSERT_TRUE(value.has_value());
        // The outage never moves the application lifecycle (no fault state).
        TEST_ASSERT_TRUE(value->lifecycleAtTick == before->lifecycleAtTick);
        // The inner fan follows the temperature-controlled phase, not the gate.
        TEST_ASSERT_TRUE(chain.innerFan.enabled());
    }
    chain.publishEvidence = true;
    bool peltierBack = false;
    for (int i = 0; i < 12 && !peltierBack; ++i) {
        chain.step();
        peltierBack = chain.peltierOn();
    }
    TEST_ASSERT_TRUE(peltierBack);
}

// (ii) F3 observation, NOT a contract assertion: the interlock verdict of
// the tripping tick is computed BEFORE the planner latches (so it is still
// Allowed), the latch does not move the application lifecycle, and it
// survives the end of the run. The interlock fault code is not part of the
// observation (it is computed and not kept by tickControlChain()).
void test_v2_obs_f3_verdict_lifecycle_and_latch_across_run_end() {
    Chain chain(testChainParameters());
    v2EstablishHeating(chain);
    const auto before = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(before.has_value());

    chain.stepWithLatency(1'000U, 3'000U);
    const auto tripped = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(tripped.has_value());
    TEST_ASSERT_TRUE(tripped->interlockPermission ==
                     ActuatorSafetyGateStatus::Allowed);
    TEST_ASSERT_TRUE(tripped->lifecycleAtTick == before->lifecycleAtTick);

    chain.step();
    const auto next = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(next.has_value());
    TEST_ASSERT_TRUE(next->interlockPermission ==
                     ActuatorSafetyGateStatus::Unresolved);
    TEST_ASSERT_TRUE(next->planReason ==
                     ActuatorPlanReason::SafetyGateUnresolved);
    TEST_ASSERT_TRUE(next->lifecycleAtTick == before->lifecycleAtTick);

    chain.stopRun();
    for (int i = 0; i < 6; ++i) chain.step();
    TEST_ASSERT_TRUE(v2LatchPresent(chain));
    const auto afterStop = chain.application.actuationObservation();
    TEST_ASSERT_TRUE(afterStop.has_value());
    TEST_ASSERT_TRUE(afterStop->lifecycleAtTick == before->lifecycleAtTick);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_sim_218_01_positive_chain_and_stop);
    RUN_TEST(test_sim_218_02_cooling_sensor_failure_locks_peltier);
    RUN_TEST(test_sim_218_03_stale_evidence_locks_peltier);
    RUN_TEST(test_sim_218_04_refused_outer_fan_blocks_peltier);
    RUN_TEST(test_sim_218_05_unsafe_persistence_locks_peltier);
    RUN_TEST(test_sim_218_06_fault_phase_locks_peltier);
    RUN_TEST(test_sim_218_07_rebegin_tears_down_and_never_reactivates);
    RUN_TEST(test_sim_218_08_final_teardown_ends_open_fan_run_on);
    RUN_TEST(test_sim_218_09_product_default_is_fail_closed);
    RUN_TEST(test_sim_218_10_no_ports_no_chain_and_late_attach_rejected);
    RUN_TEST(test_s6_trip_locks_peltier_is_visible_and_latched);
    RUN_TEST(test_s6_trip_keeps_the_planner_outer_fan_run_on);
    RUN_TEST(test_s6_stale_raw_samples_block_without_latching);
    RUN_TEST(test_s6_unconfigured_thermal_safety_never_releases_the_peltier);
    RUN_TEST(test_s6_configuration_is_refused_during_an_active_run);
    RUN_TEST(
        test_s6_a_refused_configuration_does_not_reset_the_invalid_episode);
    RUN_TEST(test_s6_a_refused_configuration_keeps_the_trend_history);
    RUN_TEST(
        test_s6_clear_during_a_run_blocks_the_peltier_and_cannot_restart_silently);
    RUN_TEST(test_s6_configuration_without_a_run_state_is_refused);
    RUN_TEST(test_s2_start_admission_matrix);
    RUN_TEST(test_s2_state_jump_between_prepare_and_confirm_is_refused);
    RUN_TEST(
        test_s2_program_start_is_refused_before_the_command_identity_is_used);
    RUN_TEST(test_t32_01_positive_diagnosis_matches_the_computed_ticks);
    RUN_TEST(test_t32_02a_no_chain_means_no_diagnosis);
    RUN_TEST(test_t32_02b_rebuild_removes_the_diagnosis_until_the_first_tick);
    RUN_TEST(test_t32_02c_a_tick_without_run_state_clears_the_diagnosis);
    RUN_TEST(
        test_t32_02d_product_default_is_present_unconfigured_and_not_successful);
    RUN_TEST(
        test_t32_02e_refused_outer_fan_diagnosis_is_computed_not_confirmed);
    RUN_TEST(test_t32_02f_stale_evidence_keeps_the_old_evaluation_time);
    RUN_TEST(test_t32_02h_interlock_verdict_is_not_the_restricted_planner_gate);
    RUN_TEST(
        test_t32_02i_diagnosis_after_a_lifecycle_change_is_the_last_computed_tick);
    RUN_TEST(test_t32_03_the_query_is_read_only);
    RUN_TEST(test_t32_04_transitions_ignore_time_and_count_real_changes);
    RUN_TEST(test_m3_touch_ack_binds_the_successfully_rendered_episode);
    RUN_TEST(test_m3_ack_is_independent_and_watchdog_survives_until_rebuild);
    RUN_TEST(test_v2_p1_f1_publication_outage_gates_without_latch_and_reopens);
    RUN_TEST(test_i5_frozen_sample_timestamp_closes_gate_despite_publications);
    RUN_TEST(
        test_i5_missing_runtime_state_skips_planner_with_active_mock_output);
    RUN_TEST(test_v2_p2_f2_arrival_rejection_with_closed_gate_sets_no_latch);
    RUN_TEST(
        test_v2_p3_f3_running_watchdog_trip_through_the_chain_and_f4_latch_persists);
    RUN_TEST(
        test_v2_obs_f1_lifecycle_inner_fan_and_recovery_are_unchanged_by_the_outage);
    RUN_TEST(test_v2_obs_f3_verdict_lifecycle_and_latch_across_run_end);
    RUN_TEST(
        test_v2_i1_f2_arrival_rejection_writes_rejected_feedback_and_keeps_base);
    RUN_TEST(test_v2_i1_trip_discards_the_accumulator_and_locks_the_integral);
    RUN_TEST(test_i3_run_change_discards_credit_before_rebinding_parameters);
    RUN_TEST(test_v2_i1_r_c_open_gate_without_demand_never_trips_the_watchdog);
    return UNITY_END();
}
