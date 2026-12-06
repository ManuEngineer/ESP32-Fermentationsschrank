#include <unity.h>

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>

#include "../../main/r1_control_trial_profile.hpp"
#include "r1_trial_commands.hpp"
#include "temperature_control.hpp"

// R1 trial plan S5: the compile-time trial profile is technically valid (and
// only a proposal), and the console grammar is strict.

namespace {

using namespace fermentation;

void test_trial_pi_parameters_are_valid_with_positive_ki_everywhere() {
    const auto parameters = r1_trial::trialControlChainParameters();
    TEST_ASSERT_TRUE(classifyTemperatureControlParameters(parameters.pi) ==
                     TemperatureControlParametersValidation::Valid);
    for (const auto* set :
         {&parameters.pi.airHeating, &parameters.pi.airCooling,
          &parameters.pi.productHeating, &parameters.pi.productCooling}) {
        TEST_ASSERT_TRUE(set->integralGainQuotePerCelsiusSecond > 0.0);
        TEST_ASSERT_TRUE(set->maximumQuote > 0.0 && set->maximumQuote <= 1.0);
    }
    // The product default stays unconfigured (no trial value leaks into it).
    TEST_ASSERT_TRUE(classifyTemperatureControlParameters(
                         kControlChainParametersUnconfiguredUntilIssue35.pi) ==
                     TemperatureControlParametersValidation::Unconfigured);
}

void test_trial_quality_configs_are_valid_and_the_cooling_range_is_wider() {
    const auto configs = r1_trial::trialSensorQualityConfigs();
    TEST_ASSERT_TRUE(configs.air.has_value());
    TEST_ASSERT_TRUE(configs.cooling.has_value());
    TEST_ASSERT_TRUE(configs.product.has_value());
    TEST_ASSERT_TRUE(configs.cooling->maxPlausibleCelsius() >
                     configs.air->maxPlausibleCelsius());
}

void test_commands_parse_strictly() {
    TEST_ASSERT_TRUE(parseR1TrialCommand("trial status").kind ==
                     R1TrialCommandKind::Status);
    TEST_ASSERT_TRUE(parseR1TrialCommand("  planner   show ").kind ==
                     R1TrialCommandKind::PlannerShow);
    TEST_ASSERT_TRUE(parseR1TrialCommand("planner clear").kind ==
                     R1TrialCommandKind::PlannerClear);
    TEST_ASSERT_TRUE(parseR1TrialCommand("thermal show").kind ==
                     R1TrialCommandKind::ThermalShow);
    TEST_ASSERT_TRUE(parseR1TrialCommand("thermal clear").kind ==
                     R1TrialCommandKind::ThermalClear);
    for (const char* rejected :
         {"", "   ", "status", "trial", "trial status now", "planner",
          "planner set", "planner show extra", "thermal set 1 2 3",
          "unknown command", "planner  SET 1 2 3 4 5 0.5 6 7 8 9"}) {
        TEST_ASSERT_TRUE(parseR1TrialCommand(rejected).kind ==
                         R1TrialCommandKind::Rejected);
    }
}

void test_planner_set_parses_all_ten_fields() {
    const auto command = parseR1TrialCommand(
        "planner set 30000 3000 2000 5000 20000 0.5 4000 60000 10000 2000");
    TEST_ASSERT_TRUE(command.kind == R1TrialCommandKind::PlannerSet);
    TEST_ASSERT_EQUAL_UINT64(30000U, command.planner.switchingWindowMillis);
    TEST_ASSERT_EQUAL_UINT64(3000U, command.planner.minimumOnMillis);
    TEST_ASSERT_EQUAL_UINT64(2000U, command.planner.minimumOffMillis);
    TEST_ASSERT_EQUAL_UINT64(5000U, command.planner.polarityDeadTimeMillis);
    TEST_ASSERT_EQUAL_UINT64(20000U, command.planner.pulseAccumulatorCapMillis);
    TEST_ASSERT_EQUAL_DOUBLE(
        0.5, command.planner.counterDirectionConfirmationQuoteThreshold);
    TEST_ASSERT_EQUAL_UINT64(
        4000U, command.planner.counterDirectionConfirmationDurationMillis);
    TEST_ASSERT_EQUAL_UINT64(60000U, command.planner.requestWatchdogMillis);
    TEST_ASSERT_EQUAL_UINT64(10000U, command.planner.outerFanPostRunMillis);
    TEST_ASSERT_EQUAL_UINT64(2000U, command.planner.innerFanPostRunMillis);
}

void test_planner_set_rejects_malformed_numbers() {
    for (const char* bad :
         {"planner set 30000 3000 2000 5000 20000 0.5 4000 60000 10000",
          "planner set 30000 3000 2000 5000 20000 0.5 4000 60000 10000 2000 1",
          "planner set -1 3000 2000 5000 20000 0.5 4000 60000 10000 2000",
          "planner set 3e4 3000 2000 5000 20000 0.5 4000 60000 10000 2000",
          "planner set 0x10 3000 2000 5000 20000 0.5 4000 60000 10000 2000",
          "planner set 30000 3000 2000 5000 20000 nan 4000 60000 10000 2000",
          "planner set 30000 3000 2000 5000 20000 inf 4000 60000 10000 2000",
          "planner set 30000 3000 2000 5000 20000 0.5x 4000 60000 10000 2000",
          "planner set 30000 3000 2000 5000 20000 0.5 4000 60000 10000 2.5"}) {
        TEST_ASSERT_TRUE(parseR1TrialCommand(bad).kind ==
                         R1TrialCommandKind::Rejected);
    }
}

void test_thermal_set_parses_all_twelve_fields() {
    const auto command = parseR1TrialCommand(
        "thermal set -10 0 40 50 -20 -10 60 70 6 60000 5000 20000");
    TEST_ASSERT_TRUE(command.kind == R1TrialCommandKind::ThermalSet);
    const auto& l = command.thermal;
    TEST_ASSERT_EQUAL_DOUBLE(-10.0, l.airEmergencyLowerCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(0.0, l.airInterventionLowerCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(40.0, l.airInterventionUpperCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(50.0, l.airEmergencyUpperCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(-20.0, l.coolingEmergencyLowerCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(-10.0, l.coolingInterventionLowerCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(60.0, l.coolingInterventionUpperCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(70.0, l.coolingEmergencyUpperCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(6.0, l.coolingMaxRiseCelsiusPerMinute);
    TEST_ASSERT_EQUAL_UINT64(60000U, l.trendWindowMillis);
    TEST_ASSERT_EQUAL_UINT64(5000U, l.maxSampleAgeMillis);
    TEST_ASSERT_EQUAL_UINT64(20000U, l.invalidLatchMillis);
    TEST_ASSERT_TRUE(validateThermalSafetyLimits(l));
}

void test_thermal_set_rejects_malformed_numbers() {
    for (const char* bad :
         {"thermal set -10 0 40 50 -20 -10 60 70 6 60000 5000",
          "thermal set -10 0 40 50 -20 -10 60 70 6 60000 5000 20000 1",
          "thermal set -10 0 40 50 -20 -10 60 70 6 60.5 5000 20000",
          "thermal set -10 0 40 50 -20 -10 60 70 6 -60000 5000 20000",
          "thermal set -10 0 40 50 -20 -10 60 70 abc 60000 5000 20000",
          "thermal set -10 0 40 50 -20 -10 60 70 1e1 60000 5000 20000",
          "thermal set -10 0 40 50 -20 -10 60 70 -- 60000 5000 20000"}) {
        TEST_ASSERT_TRUE(parseR1TrialCommand(bad).kind ==
                         R1TrialCommandKind::Rejected);
    }
}

// ---- #32 C1 (plan Rev. 2 section 4): diagnosis lines, raster, semantic state
// --

// Longest name of an enumeration, found by running through every underlying
// value; unknown values are reported as `?N`.
template <typename Enum>
const char* longestName() {
    const char* longest = "";
    for (unsigned i = 0U; i < 256U; ++i) {
        const char* name = r1_trial::chain_names::of(static_cast<Enum>(i));
        if (name != nullptr && std::strlen(name) > std::strlen(longest)) {
            longest = name;
        }
    }
    return longest;
}

template <typename Enum>
Enum longestValue() {
    const char* longest = "";
    Enum value{};
    for (unsigned i = 0U; i < 256U; ++i) {
        const char* name = r1_trial::chain_names::of(static_cast<Enum>(i));
        if (name != nullptr && std::strlen(name) > std::strlen(longest)) {
            longest = name;
            value = static_cast<Enum>(i);
        }
    }
    return value;
}

ActuationObservation maximalObservation() {
    constexpr auto kMax32 = std::numeric_limits<std::uint32_t>::max();
    constexpr auto kMax64 = std::numeric_limits<std::uint64_t>::max();
    ActuationObservation o;
    o.chainEpoch = kMax32;
    o.tickSequence = kMax32;
    o.transitionCount = kMax32;
    o.observedAtMonotonicMillis = 0U;
    o.lifecycleAtTick = longestValue<ApplicationLifecycleState>();
    o.interlockPermission = longestValue<ActuatorSafetyGateStatus>();
    o.planStatus = longestValue<ActuatorPlanStatus>();
    o.planReason = longestValue<ActuatorPlanReason>();
    o.appliedDirection = longestValue<AbstractControlDirection>();
    o.admissionOutcome = longestValue<ActuatorAdmissionOutcome>();
    o.outerFanEnabled = o.innerFanEnabled = true;
    o.counterDirectionConfirming = o.watchdogFaultActive = true;
    o.hasAcceptedSequence = true;
    o.acceptedCommandSequence = kMax64;
    o.hasOuterRunOn = o.hasInnerRunOn = true;
    o.outerRunOnRemainingMillis = o.innerRunOnRemainingMillis = kMax64;
    ActuationObservationEvaluation e;
    e.evaluatedAtMonotonicMillis = 0U;
    e.status = longestValue<TemperatureControlStatus>();
    e.reason = longestValue<TemperatureControlReason>();
    e.airLimitState = longestValue<AirLimitState>();
    e.hasRequest = true;
    e.requestSequence = kMax64;
    o.evaluation = e;
    return o;
}

bool has(const char* text, const char* token) {
    return std::strstr(text, token) != nullptr;
}

// T32-05: no observation is shown as `state=none`, never as a value and never
// with a word of success.
void test_t32_chain_lines_without_observation_are_none() {
    char state[r1_trial::kChainLineCapacity];
    char detail[r1_trial::kChainLineCapacity];
    const std::optional<ActuationObservation> none;
    const auto stateLength = r1_trial::formatChainStateLine(
        state, sizeof(state), none, 1000U, r1_trial::ChainLogMemory{});
    const auto detailLength =
        r1_trial::formatChainDetailLine(detail, sizeof(detail), none, 1000U);
    TEST_ASSERT_TRUE(has(state, "R1_TRIAL_CHAIN state=none"));
    TEST_ASSERT_TRUE(has(detail, "R1_TRIAL_CHAIN_DETAIL state=none"));
    TEST_ASSERT_TRUE(stateLength < sizeof(state));
    TEST_ASSERT_TRUE(detailLength < sizeof(detail));
    for (const char* text :
         {static_cast<const char*>(state), static_cast<const char*>(detail)}) {
        TEST_ASSERT_FALSE(has(text, "ok"));
        TEST_ASSERT_FALSE(has(text, "success"));
        TEST_ASSERT_FALSE(has(text, "valid"));
    }
}

// T32-05: content, the fixed `drv=unconfirmed`, counts since the previous
// print (also across an unsigned wrap and a new epoch) and the age.
void test_t32_chain_lines_content_counts_and_age() {
    ActuationObservation o;
    o.chainEpoch = 3U;
    o.tickSequence = 2U;
    o.transitionCount = 1U;
    o.observedAtMonotonicMillis = 9000U;
    o.planStatus = ActuatorPlanStatus::Active;
    o.planReason = ActuatorPlanReason::ScheduledWithinWindow;
    o.appliedDirection = AbstractControlDirection::Heating;
    o.interlockPermission = ActuatorSafetyGateStatus::Allowed;
    o.outerFanEnabled = true;
    char state[r1_trial::kChainLineCapacity];
    r1_trial::ChainLogMemory previous;
    previous.valid = true;
    previous.epoch = 3U;
    previous.tickSequence = std::numeric_limits<std::uint32_t>::max();
    previous.transitionCount = std::numeric_limits<std::uint32_t>::max();
    static_cast<void>(r1_trial::formatChainStateLine(state, sizeof(state), o,
                                                     12000U, previous));
    // 4294967295 -> 2 across the wrap is 3 ticks and 2 transitions.
    TEST_ASSERT_TRUE(has(state, " e=3 t=2 dt=3 dx=2"));
    TEST_ASSERT_TRUE(has(state, " age=3000 "));
    TEST_ASSERT_TRUE(has(state, " gate=Allowed"));
    TEST_ASSERT_TRUE(has(state, " dir=Heating"));
    TEST_ASSERT_TRUE(has(state, " o=1 i=0 drv=unconfirmed"));
    // A new epoch counts from its own start.
    previous.epoch = 2U;
    static_cast<void>(r1_trial::formatChainStateLine(state, sizeof(state), o,
                                                     12000U, previous));
    TEST_ASSERT_TRUE(has(state, " e=3 t=2 dt=2 dx=1"));
    // Unknown enumeration values stay traceable.
    o.planReason = static_cast<ActuatorPlanReason>(200);
    static_cast<void>(r1_trial::formatChainStateLine(state, sizeof(state), o,
                                                     12000U, previous));
    TEST_ASSERT_TRUE(has(state, " why=?200"));
    // An age that is not in the past is 0, never a wrapped huge value.
    static_cast<void>(r1_trial::formatChainStateLine(state, sizeof(state), o,
                                                     1000U, previous));
    TEST_ASSERT_TRUE(has(state, " age=0 "));
}

// T32-05: the maximum combined field length of both lines fits the contract
// bound without cutting any mandatory field; a too small buffer is detected.
void test_t32_chain_lines_fit_the_buffer_at_the_maximum_combined_length() {
    const auto o = maximalObservation();
    char state[r1_trial::kChainLineCapacity];
    char detail[r1_trial::kChainLineCapacity];
    r1_trial::ChainLogMemory fresh;
    const auto stateLength = r1_trial::formatChainStateLine(
        state, sizeof(state), o, std::numeric_limits<std::uint64_t>::max(),
        fresh);
    const auto detailLength = r1_trial::formatChainDetailLine(
        detail, sizeof(detail), o, std::numeric_limits<std::uint64_t>::max());
    TEST_ASSERT_TRUE(stateLength < r1_trial::kChainLineCapacity);
    TEST_ASSERT_TRUE(detailLength < r1_trial::kChainLineCapacity);
    TEST_ASSERT_EQUAL_UINT32(stateLength, std::strlen(state));
    TEST_ASSERT_EQUAL_UINT32(detailLength, std::strlen(detail));
    // Every mandatory field is present, none cut.
    for (const char* key :
         {" e=4294967295", " t=4294967295", " dt=4294967295", " dx=4294967295",
          " age=999999999999+", " lc=", " gate=", " th=", " pl=", " why=",
          " dir=", " adm=", " o=1 i=1 drv=unconfirmed"}) {
        TEST_ASSERT_TRUE_MESSAGE(has(state, key), key);
    }
    for (const char* key :
         {" t=4294967295", " orun=999999999999+", " irun=999999999999+",
          " ev=", " eage=999999999999+", " rq=18446744073709551615",
          " ac=18446744073709551615", " m="}) {
        TEST_ASSERT_TRUE_MESSAGE(has(detail, key), key);
    }
    // The longest names of every enumeration were used.
    TEST_ASSERT_TRUE(has(state, longestName<ActuatorPlanReason>()));
    TEST_ASSERT_TRUE(has(state, longestName<ActuatorAdmissionOutcome>()));
    TEST_ASSERT_TRUE(has(detail, longestName<TemperatureControlReason>()));
    // A buffer that is too small is reported by the returned length and still
    // terminated.
    char small[16];
    const auto cut =
        r1_trial::formatChainStateLine(small, sizeof(small), o, 0U, fresh);
    TEST_ASSERT_TRUE(cut >= sizeof(small));
    TEST_ASSERT_EQUAL_UINT32(sizeof(small) - 1U, std::strlen(small));
}

// T32-05: the `m` field is set only by an accepted request with the same
// sequence, and the diagnosis has no word for success.
void test_t32_request_match_needs_the_same_sequence_in_the_same_tick() {
    ActuationObservation o;
    TEST_ASSERT_FALSE(requestAcceptedByPlanner(o));
    ActuationObservationEvaluation e;
    e.hasRequest = true;
    e.requestSequence = 7U;
    o.evaluation = e;
    TEST_ASSERT_FALSE(requestAcceptedByPlanner(o));
    o.hasAcceptedSequence = true;
    o.acceptedCommandSequence = 7U;
    TEST_ASSERT_FALSE(requestAcceptedByPlanner(o));  // not Accepted
    o.admissionOutcome = ActuatorAdmissionOutcome::Accepted;
    TEST_ASSERT_TRUE(requestAcceptedByPlanner(o));
    o.acceptedCommandSequence = 8U;
    TEST_ASSERT_FALSE(requestAcceptedByPlanner(o));
    o.acceptedCommandSequence = 7U;
    o.evaluation->hasRequest = false;
    TEST_ASSERT_FALSE(requestAcceptedByPlanner(o));
}

// T32-04: the semantic state ignores every time, sequence, quote, remainder
// and counter, and reacts to each semantic field.
void test_t32_semantic_state_ignores_time_and_reacts_to_state() {
    ActuationObservation a;
    ActuationObservationEvaluation e;
    e.hasRequest = true;
    a.evaluation = e;
    a.hasOuterRunOn = true;
    auto b = a;
    b.tickSequence += 9U;
    b.transitionCount += 5U;
    b.chainEpoch += 1U;
    b.observedAtMonotonicMillis += 123456U;
    b.acceptedCommandSequence += 3U;
    b.outerRunOnRemainingMillis += 4000U;
    b.evaluation->evaluatedAtMonotonicMillis += 777U;
    b.evaluation->requestSequence += 11U;
    b.evaluation->requestTimeQuote += 0.25;
    TEST_ASSERT_TRUE(sameSemanticState(a, b));

    const auto differs = [&a](auto&& change) {
        auto c = a;
        change(c);
        return !sameSemanticState(a, c);
    };
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.lifecycleAtTick = ApplicationLifecycleState::ServiceRequired;
    }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.interlockPermission = ActuatorSafetyGateStatus::Allowed;
    }));
    TEST_ASSERT_TRUE(differs(
        [](auto& c) { c.thermalStatus = ThermalSafetyStatus::Tripped; }));
    TEST_ASSERT_TRUE(
        differs([](auto& c) { c.planStatus = ActuatorPlanStatus::Active; }));
    TEST_ASSERT_TRUE(differs(
        [](auto& c) { c.planReason = ActuatorPlanReason::NeutralIdle; }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.appliedDirection = AbstractControlDirection::Heating;
    }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.admissionOutcome = ActuatorAdmissionOutcome::Accepted;
    }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.outerFanEnabled = true; }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.innerFanEnabled = true; }));
    TEST_ASSERT_TRUE(
        differs([](auto& c) { c.counterDirectionConfirming = true; }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.watchdogFaultActive = true; }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.hasAcceptedSequence = true; }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.hasOuterRunOn = false; }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.hasInnerRunOn = true; }));
    TEST_ASSERT_TRUE(differs([](auto& c) { c.evaluation.reset(); }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.evaluation->status = TemperatureControlStatus::Demand;
    }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.evaluation->reason = TemperatureControlReason::NeutralBand;
    }));
    TEST_ASSERT_TRUE(differs(
        [](auto& c) { c.evaluation->airLimitState = AirLimitState::Blocked; }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.evaluation->direction = AbstractControlDirection::Cooling;
    }));
    TEST_ASSERT_TRUE(
        differs([](auto& c) { c.evaluation->hasRequest = false; }));
    TEST_ASSERT_TRUE(differs([](auto& c) {
        c.evaluation->requestDirection = AbstractControlDirection::Heating;
    }));
}

// T32-05 (rate): the raster alone decides when the chain lines are printed. A
// burst of calls inside one period, a changing observation and large time
// jumps never produce more blocks than periods; every block prints exactly the
// two lines.
void test_t32_chain_lines_follow_the_status_raster_only() {
    r1_trial::StatusRaster raster;
    std::uint32_t blocks = 0U;
    std::uint32_t lines = 0U;
    char state[r1_trial::kChainLineCapacity];
    char detail[r1_trial::kChainLineCapacity];
    ActuationObservation o;
    for (std::uint64_t now = 0U; now <= 120'000U; ++now) {
        o.transitionCount = static_cast<std::uint32_t>(now);  // changes always
        o.tickSequence = static_cast<std::uint32_t>(now);
        if (raster.due(now)) {
            ++blocks;
            static_cast<void>(r1_trial::formatChainStateLine(
                state, sizeof(state), o, now, r1_trial::ChainLogMemory{}));
            static_cast<void>(r1_trial::formatChainDetailLine(
                detail, sizeof(detail), o, now));
            lines += 2U;
        }
        // A second call in the same millisecond never fires again.
        TEST_ASSERT_FALSE(raster.due(now));
    }
    // 0, 5000, ... 120000: 25 blocks in 120 s, two lines each.
    TEST_ASSERT_EQUAL_UINT32(25U, blocks);
    TEST_ASSERT_EQUAL_UINT32(50U, lines);
    // Irregular large steps: at most one block per call, none before the next
    // period.
    r1_trial::StatusRaster jumpy;
    TEST_ASSERT_TRUE(jumpy.due(1000U));
    TEST_ASSERT_FALSE(jumpy.due(5999U));
    TEST_ASSERT_TRUE(jumpy.due(6000U));
    TEST_ASSERT_TRUE(jumpy.due(1'000'000U));
    TEST_ASSERT_FALSE(jumpy.due(1'000'001U));
}

std::string readSource(const char* path) {
    std::ifstream stream(path, std::ios::binary);
    TEST_ASSERT_TRUE(stream.good());
    return std::string(std::istreambuf_iterator<char>(stream),
                       std::istreambuf_iterator<char>());
}

std::size_t countOf(const std::string& text, const char* token) {
    std::size_t count = 0U;
    for (auto at = text.find(token); at != std::string::npos;
         at = text.find(token, at + 1U)) {
        ++count;
    }
    return count;
}

// T32-06: the trial console only reads. The chain lines are printed in exactly
// one place, inside logStatus() (the status raster), the console never calls
// an actuator or planner write function, and the observation type carries no
// parameter or limit.
void test_t32_the_harness_only_reads_and_prints_from_the_raster() {
    const auto harness = readSource("main/r1_control_trial_harness.cpp");
    const auto statusBegin = harness.find("void Harness::logStatus()");
    const auto updateBegin = harness.find("void Harness::update()");
    TEST_ASSERT_TRUE(statusBegin != std::string::npos);
    TEST_ASSERT_TRUE(updateBegin != std::string::npos);
    TEST_ASSERT_TRUE(statusBegin < updateBegin);
    const auto status = harness.substr(statusBegin, updateBegin - statusBegin);
    TEST_ASSERT_EQUAL_UINT32(1U, countOf(harness, "formatChainStateLine("));
    TEST_ASSERT_EQUAL_UINT32(1U, countOf(harness, "formatChainDetailLine("));
    TEST_ASSERT_EQUAL_UINT32(1U, countOf(status, "formatChainStateLine("));
    TEST_ASSERT_EQUAL_UINT32(1U, countOf(status, "formatChainDetailLine("));
    TEST_ASSERT_TRUE(countOf(harness, "statusRaster_.due(") == 1U);
    for (const char* forbidden :
         {"setEnabled(", "setForward(", "setReverse(", "tickActuatorPlan(",
          "evaluateTemperatureControl(", "applyExternalWatchdogFaultReset(",
          "forceStop("}) {
        TEST_ASSERT_EQUAL_UINT32(0U, countOf(harness, forbidden));
    }
    const auto type =
        readSource("lib/fermentation_app/src/actuation_observation.hpp");
    for (const char* forbidden :
         {"ActuatorPlannerParameters", "TemperatureControlParameters",
          "ThermalSafetyLimits", "PiDirectionParameters",
          "ControlChainParameters"}) {
        TEST_ASSERT_EQUAL_UINT32(0U, countOf(type, forbidden));
    }
    // Nothing of the library knows the trial formatter.
    TEST_ASSERT_EQUAL_UINT32(
        0U,
        countOf(
            readSource("lib/fermentation_app/src/fermentation_application.cpp"),
            "formatChain"));
}

// T32-03: the getter takes the application serialization like the other
// getters, and the value is written only where the plan allows: at the end of
// the tick (recordActuationObservation); the state lives in the heap chain.
void test_t32_the_getter_is_serialized_and_the_value_has_few_writers() {
    const auto source =
        readSource("lib/fermentation_app/src/fermentation_application.cpp");
    const auto getter =
        source.find("FermentationApplication::actuationObservation()");
    TEST_ASSERT_TRUE(getter != std::string::npos);
    const auto body = source.substr(getter, 240U);
    TEST_ASSERT_TRUE(body.find("applicationCallSerializer_.enter()") !=
                     std::string::npos);
    // Assignments (writes) of the value: exactly the one in the recorder.
    TEST_ASSERT_EQUAL_UINT32(
        1U, countOf(source, "chain.diagnosis.observation = value;"));
    // The only reset in the application: the early return of the tick. Build
    // and teardown need none: the diagnosis lives in the heap-allocated chain
    // and is empty when the chain is built and gone when it is destroyed.
    TEST_ASSERT_EQUAL_UINT32(
        1U, countOf(source, "controlChain_->diagnosis.observation.reset();"));
    const auto chain = readSource("lib/fermentation_app/src/control_chain.hpp");
    TEST_ASSERT_TRUE(chain.find("struct Diagnosis") != std::string::npos);
}

}  // namespace

void setUp() {}
void tearDown() {}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_trial_pi_parameters_are_valid_with_positive_ki_everywhere);
    RUN_TEST(
        test_trial_quality_configs_are_valid_and_the_cooling_range_is_wider);
    RUN_TEST(test_commands_parse_strictly);
    RUN_TEST(test_planner_set_parses_all_ten_fields);
    RUN_TEST(test_planner_set_rejects_malformed_numbers);
    RUN_TEST(test_thermal_set_parses_all_twelve_fields);
    RUN_TEST(test_thermal_set_rejects_malformed_numbers);
    RUN_TEST(test_t32_chain_lines_without_observation_are_none);
    RUN_TEST(test_t32_chain_lines_content_counts_and_age);
    RUN_TEST(
        test_t32_chain_lines_fit_the_buffer_at_the_maximum_combined_length);
    RUN_TEST(test_t32_request_match_needs_the_same_sequence_in_the_same_tick);
    RUN_TEST(test_t32_semantic_state_ignores_time_and_reacts_to_state);
    RUN_TEST(test_t32_chain_lines_follow_the_status_raster_only);
    RUN_TEST(test_t32_the_harness_only_reads_and_prints_from_the_raster);
    RUN_TEST(test_t32_the_getter_is_serialized_and_the_value_has_few_writers);
    return UNITY_END();
}
