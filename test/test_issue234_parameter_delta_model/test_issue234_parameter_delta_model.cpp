#include <cstdint>
#include <limits>
#include <optional>

#include <unity.h>

#include "actuator_planner.hpp"

// Isolated, synthetic design probes. These are not a production producer,
// configuration format, fan policy, qualification or hardware interface.
namespace {
using namespace fermentation;

ActuatorPlannerParameters fixture() {
    ActuatorPlannerParameters p;
    p.switchingWindowMillis = 1'000U;
    p.minimumOnMillis = 100U;
    p.minimumOffMillis = 20U;
    p.polarityDeadTimeMillis = 30U;
    p.pulseAccumulatorCapMillis = 300U;
    p.counterDirectionConfirmationQuoteThreshold = 0.5;
    p.counterDirectionConfirmationDurationMillis = 100U;
    p.requestWatchdogMillis = 10'000U;
    p.outerFanPostRunMillis = 200U;
    p.innerFanPostRunMillis = 400U;
    return p;
}

// Hypothetical editor conversion: no second persisted source. The actual
// parameter and snapshot continue to carry the existing absolute cap.
std::optional<ActuatorPlannerParameters> makeCandidate(
    ActuatorPlannerParameters p, std::uint64_t delta) {
    if (delta > std::numeric_limits<std::uint64_t>::max() - p.minimumOnMillis)
        return std::nullopt;
    p.pulseAccumulatorCapMillis = p.minimumOnMillis + delta;
    if (classifyActuatorPlannerParameters(p) !=
        ActuatorPlannerParametersValidation::Valid)
        return std::nullopt;
    return p;
}

std::optional<std::uint64_t> displayDelta(
    const ActuatorPlannerParameters& legacy) {
    if (classifyActuatorPlannerParameters(legacy) !=
        ActuatorPlannerParametersValidation::Valid)
        return std::nullopt;
    return legacy.pulseAccumulatorCapMillis - legacy.minimumOnMillis;
}

ControlRequestContext context() {
    ControlRequestContext c;
    c.controlSensorRole = ControlSensorRole::Air;
    return c;
}

ActuatorPlanTickInput demand(std::uint64_t now, std::uint64_t sequence,
                             double quote) {
    TemperatureControlResult result;
    result.status = TemperatureControlStatus::Demand;
    result.reason = TemperatureControlReason::None;
    result.airLimitState = AirLimitState::NotApplied;
    result.direction = AbstractControlDirection::Heating;
    result.timeQuote = quote;
    ControlRequest request;
    request.identity.sequence = sequence;
    request.identity.createdAtMonotonicMillis = now;
    request.context = context();
    request.direction = result.direction;
    request.timeQuote = quote;
    result.controlRequest = request;
    ActuatorPlanTickInput in;
    in.nowMonotonicMillis = now;
    in.newEvaluation = result;
    in.currentCanonicalContext = context();
    in.temperatureControlledPhase = true;
    in.safetyGate.status = ActuatorSafetyGateStatus::Allowed;
    return in;
}

void test_delta_validation_overflow_and_legacy_roundtrip() {
    auto original = fixture();
    const auto zero = makeCandidate(original, 0U);
    TEST_ASSERT_TRUE(zero.has_value());
    TEST_ASSERT_EQUAL_UINT64(original.minimumOnMillis,
                             zero->pulseAccumulatorCapMillis);
    const auto desired = makeCandidate(original, 200U);
    TEST_ASSERT_TRUE(desired.has_value());
    TEST_ASSERT_TRUE(*desired == original);
    TEST_ASSERT_FALSE(
        makeCandidate(original, std::numeric_limits<std::uint64_t>::max())
            .has_value());
    const auto maxDelta =
        std::numeric_limits<std::uint64_t>::max() - original.minimumOnMillis;
    const auto atMax = makeCandidate(original, maxDelta);
    TEST_ASSERT_TRUE(atMax.has_value());
    TEST_ASSERT_EQUAL_UINT64(std::numeric_limits<std::uint64_t>::max(),
                             atMax->pulseAccumulatorCapMillis);
    TEST_ASSERT_TRUE(displayDelta(*atMax).has_value());
    TEST_ASSERT_EQUAL_UINT64(maxDelta, *displayDelta(*atMax));
    TEST_ASSERT_EQUAL_UINT64(200U, *displayDelta(original));
    auto invalid = original;
    invalid.pulseAccumulatorCapMillis = invalid.minimumOnMillis - 1U;
    TEST_ASSERT_FALSE(displayDelta(invalid).has_value());
    invalid = original;
    invalid.minimumOnMillis = invalid.switchingWindowMillis + 1U;
    TEST_ASSERT_FALSE(makeCandidate(invalid, 1U).has_value());
    invalid = original;
    invalid.switchingWindowMillis = 0U;
    TEST_ASSERT_FALSE(makeCandidate(invalid, 1U).has_value());
    TEST_ASSERT_TRUE(
        classifyActuatorPlannerParameters(ActuatorPlannerParameters{}) ==
        ActuatorPlannerParametersValidation::Unconfigured);
    TEST_ASSERT_FALSE(
        makeCandidate(ActuatorPlannerParameters{}, 0U).has_value());
}

void test_owner_wishes_only_as_nonactivated_fixture() {
    auto p = fixture();
    p.switchingWindowMillis = 10'000U;
    p.minimumOnMillis = 2'000U;
    p.minimumOffMillis = 2'000U;
    p.polarityDeadTimeMillis = 500U;
    p.counterDirectionConfirmationQuoteThreshold = 0.5;
    p.counterDirectionConfirmationDurationMillis = 10'000U;
    p.requestWatchdogMillis = 20'000U;
    p.outerFanPostRunMillis = 15'000U;
    // The auto tail has no approved start value; this zero is test-only.
    p.innerFanPostRunMillis = 0U;
    const auto converted = makeCandidate(p, 1'000U);
    TEST_ASSERT_TRUE(converted.has_value());
    TEST_ASSERT_EQUAL_UINT64(3'000U, converted->pulseAccumulatorCapMillis);
    TEST_ASSERT_TRUE(classifyActuatorPlannerParameters(*converted) ==
                     ActuatorPlannerParametersValidation::Valid);
    // Structural validity is not a protection, hardware or operating approval.
}

void test_delta_changes_only_the_existing_absolute_cap_effect() {
    const auto base = fixture();
    const auto tight = makeCandidate(base, 0U);
    const auto loose = makeCandidate(base, 200U);
    TEST_ASSERT_TRUE(tight.has_value());
    TEST_ASSERT_TRUE(loose.has_value());
    ActuatorPlanner a{*tight};
    ActuatorPlanner b{*loose};
    for (std::uint64_t i = 0; i < 2U; ++i) {
        const auto in = demand(i * 1'000U, i + 1U, 0.06);
        static_cast<void>(a.tick(in));
        static_cast<void>(b.tick(in));
    }
    TEST_ASSERT_EQUAL_DOUBLE(0.0, a.state().accumulator.accumulatedMillis);
    TEST_ASSERT_EQUAL_DOUBLE(20.0, b.state().accumulator.accumulatedMillis);
}

void test_same_absolute_cap_matches_planner_and_lifecycle() {
    const auto original = fixture();
    const auto converted = makeCandidate(original, *displayDelta(original));
    TEST_ASSERT_TRUE(converted.has_value());
    ActuatorPlanner oldPlanner;
    ActuatorPlanner convertedPlanner;
    TEST_ASSERT_TRUE(oldPlanner.beginRun(original));
    TEST_ASSERT_TRUE(convertedPlanner.beginRun(*converted));
    for (std::uint64_t i = 0; i < 12U; ++i) {
        const auto in = demand(i * 1'000U, i + 1U, 0.06);
        const auto left = oldPlanner.tick(in);
        const auto right = convertedPlanner.tick(in);
        TEST_ASSERT_EQUAL_DOUBLE(
            oldPlanner.state().accumulator.accumulatedMillis,
            convertedPlanner.state().accumulator.accumulatedMillis);
        TEST_ASSERT_TRUE(
            convertedPlanner.state().accumulator.accumulatedMillis <
            static_cast<double>(original.minimumOnMillis));
        TEST_ASSERT_TRUE(left.appliedDirection == right.appliedDirection);
        TEST_ASSERT_TRUE(left.reason == right.reason);
    }
    auto input = demand(12'000U, 13U, 0.05);
    static_cast<void>(convertedPlanner.tick(input));
    TEST_ASSERT_TRUE(convertedPlanner.state().accumulator.accumulatedMillis >
                     0.0);
    static_cast<void>(convertedPlanner.forceStop(
        12'001U, ActuatorFeedbackEpisodeAtStop::ExistingEpisodeOpen));
    TEST_ASSERT_EQUAL_DOUBLE(
        0.0, convertedPlanner.state().accumulator.accumulatedMillis);
    convertedPlanner.endRun();
    TEST_ASSERT_TRUE(convertedPlanner.beginRun(*converted));
    TEST_ASSERT_EQUAL_DOUBLE(
        0.0, convertedPlanner.state().accumulator.accumulatedMillis);
}

// Safety decisions are supplied to the model: it neither derives them from
// fault types nor defines what a fan should physically do in an unknown state.
enum class Mode { AlwaysOn, AlwaysOff, Automatic };
enum class Safety { NoOverride, RequireOn, RequireOff, Unresolved };
enum class Result { On, Off, DeferToSafety };
struct FanModel {
    Mode mode{Mode::AlwaysOn};
    std::uint64_t savedAutoTail{0U};
    Result select(bool automaticRequest, Safety safety) const {
        if (safety == Safety::RequireOn) return Result::On;
        if (safety == Safety::RequireOff) return Result::Off;
        if (safety != Safety::NoOverride) return Result::DeferToSafety;
        if (mode == Mode::AlwaysOn) return Result::On;
        if (mode == Mode::AlwaysOff) return Result::Off;
        if (mode == Mode::Automatic)
            return automaticRequest ? Result::On : Result::Off;
        return Result::DeferToSafety;
    }
};

void test_fan_modes_separate_tail_and_yield_to_safety() {
    FanModel model;
    model.savedAutoTail = 400U;
    TEST_ASSERT_TRUE(model.select(false, Safety::NoOverride) == Result::On);
    model.mode = Mode::AlwaysOff;
    TEST_ASSERT_TRUE(model.select(true, Safety::NoOverride) == Result::Off);
    TEST_ASSERT_TRUE(model.select(false, Safety::RequireOn) == Result::On);
    model.mode = Mode::AlwaysOn;
    TEST_ASSERT_TRUE(model.select(true, Safety::RequireOff) == Result::Off);
    TEST_ASSERT_TRUE(model.select(true, Safety::Unresolved) ==
                     Result::DeferToSafety);
    model.mode = Mode::Automatic;
    TEST_ASSERT_EQUAL_UINT64(400U, model.savedAutoTail);
    TEST_ASSERT_TRUE(model.select(true, Safety::NoOverride) == Result::On);
    TEST_ASSERT_TRUE(model.select(false, Safety::NoOverride) == Result::Off);
    model.savedAutoTail = 0U;
    model.mode = Mode::AlwaysOn;
    model.mode = Mode::Automatic;
    TEST_ASSERT_EQUAL_UINT64(0U, model.savedAutoTail);
    model.mode = static_cast<Mode>(99);
    TEST_ASSERT_TRUE(model.select(true, Safety::NoOverride) ==
                     Result::DeferToSafety);
    model.mode = Mode::AlwaysOn;
    TEST_ASSERT_TRUE(model.select(true, static_cast<Safety>(99)) ==
                     Result::DeferToSafety);
}
void test_automatic_uses_existing_planner_tail() {
    for (const std::uint64_t tail : {0U, 400U}) {
        auto params = fixture();
        params.innerFanPostRunMillis = tail;
        ActuatorPlanner planner{params};
        FanModel model;
        model.mode = Mode::Automatic;
        model.savedAutoTail = tail;
        auto in = demand(0U, 1U, 0.5);
        TEST_ASSERT_TRUE(model.select(planner.tick(in).innerFanEnabled,
                                      Safety::NoOverride) == Result::On);
        in.nowMonotonicMillis = 100U;
        in.newEvaluation.reset();
        in.temperatureControlledPhase = false;
        const auto start = planner.tick(in);
        TEST_ASSERT_TRUE(
            model.select(start.innerFanEnabled, Safety::NoOverride) ==
            (tail == 0U ? Result::Off : Result::On));
        if (tail != 0U) {
            in.nowMonotonicMillis = 499U;
            TEST_ASSERT_TRUE(model.select(planner.tick(in).innerFanEnabled,
                                          Safety::NoOverride) == Result::On);
            in.nowMonotonicMillis = 500U;
            TEST_ASSERT_TRUE(model.select(planner.tick(in).innerFanEnabled,
                                          Safety::NoOverride) == Result::Off);
        }
    }
}
}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_delta_validation_overflow_and_legacy_roundtrip);
    RUN_TEST(test_owner_wishes_only_as_nonactivated_fixture);
    RUN_TEST(test_delta_changes_only_the_existing_absolute_cap_effect);
    RUN_TEST(test_same_absolute_cap_matches_planner_and_lifecycle);
    RUN_TEST(test_fan_modes_separate_tail_and_yield_to_safety);
    RUN_TEST(test_automatic_uses_existing_planner_tail);
    return UNITY_END();
}
