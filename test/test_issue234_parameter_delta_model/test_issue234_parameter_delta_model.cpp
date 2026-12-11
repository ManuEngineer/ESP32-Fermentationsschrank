#include <cstdint>
#include <unity.h>
#include "actuator_planner.hpp"
#include "configuration_parameter_draft.hpp"

namespace {
using namespace fermentation;
// Synthetic fixture only; neither values nor fan policy are product defaults.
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

void test_absolute_cap_effect_is_retained() {
    const auto source = fixture();
    const auto tight = previewCapDelta(source, source.minimumOnMillis, 0U);
    const auto same = previewCapDelta(source, source.minimumOnMillis,
                                      displayCapDeltaMillis(source));
    TEST_ASSERT_TRUE(tight.absoluteCapMillis.has_value());
    TEST_ASSERT_TRUE(same.absoluteCapMillis.has_value());
    auto first = source;
    auto second = source;
    first.pulseAccumulatorCapMillis = *tight.absoluteCapMillis;
    second.pulseAccumulatorCapMillis = *same.absoluteCapMillis;
    ActuatorPlanner a{first};
    ActuatorPlanner b{second};
    for (std::uint64_t i = 0; i < 2U; ++i) {
        const auto in = demand(i * 1'000U, i + 1U, 0.06);
        static_cast<void>(a.tick(in));
        static_cast<void>(b.tick(in));
    }
    TEST_ASSERT_EQUAL_DOUBLE(0.0, a.state().accumulator.accumulatedMillis);
    TEST_ASSERT_EQUAL_DOUBLE(20.0, b.state().accumulator.accumulatedMillis);
}

void test_equal_caps_preserve_planner_and_stop_lifecycle() {
    const auto source = fixture();
    const auto preview = previewCapDelta(source, source.minimumOnMillis,
                                         displayCapDeltaMillis(source));
    TEST_ASSERT_TRUE(preview.absoluteCapMillis.has_value());
    auto testOnly = source;
    testOnly.pulseAccumulatorCapMillis = *preview.absoluteCapMillis;
    ActuatorPlanner original;
    ActuatorPlanner rebuilt;
    TEST_ASSERT_TRUE(original.beginRun(source));
    TEST_ASSERT_TRUE(rebuilt.beginRun(testOnly));
    for (std::uint64_t i = 0; i < 12U; ++i) {
        const auto in = demand(i * 1'000U, i + 1U, 0.06);
        const auto left = original.tick(in);
        const auto right = rebuilt.tick(in);
        TEST_ASSERT_EQUAL_DOUBLE(original.state().accumulator.accumulatedMillis,
                                 rebuilt.state().accumulator.accumulatedMillis);
        TEST_ASSERT_TRUE(left.appliedDirection == right.appliedDirection);
        TEST_ASSERT_TRUE(left.reason == right.reason);
    }
    static_cast<void>(rebuilt.tick(demand(12'000U, 13U, 0.05)));
    TEST_ASSERT_TRUE(rebuilt.state().accumulator.accumulatedMillis > 0.0);
    static_cast<void>(rebuilt.forceStop(
        12'001U, ActuatorFeedbackEpisodeAtStop::ExistingEpisodeOpen));
    TEST_ASSERT_EQUAL_DOUBLE(0.0,
                             rebuilt.state().accumulator.accumulatedMillis);
    rebuilt.endRun();
    TEST_ASSERT_TRUE(rebuilt.beginRun(testOnly));
    TEST_ASSERT_EQUAL_DOUBLE(0.0,
                             rebuilt.state().accumulator.accumulatedMillis);
}

// Existing auto behavior only; the new detached mode is not connected here.
void test_existing_auto_tail_is_unchanged() {
    for (const std::uint64_t tail : {0U, 400U}) {
        auto parameters = fixture();
        parameters.innerFanPostRunMillis = tail;
        ActuatorPlanner planner{parameters};
        auto in = demand(0U, 1U, 0.5);
        TEST_ASSERT_TRUE(planner.tick(in).innerFanEnabled);
        in.nowMonotonicMillis = 100U;
        in.newEvaluation.reset();
        in.temperatureControlledPhase = false;
        TEST_ASSERT_EQUAL_INT(tail != 0U, planner.tick(in).innerFanEnabled);
        if (tail != 0U) {
            in.nowMonotonicMillis = 499U;
            TEST_ASSERT_TRUE(planner.tick(in).innerFanEnabled);
            in.nowMonotonicMillis = 500U;
            TEST_ASSERT_FALSE(planner.tick(in).innerFanEnabled);
        }
    }
}
}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_absolute_cap_effect_is_retained);
    RUN_TEST(test_equal_caps_preserve_planner_and_stop_lifecycle);
    RUN_TEST(test_existing_auto_tail_is_unchanged);
    return UNITY_END();
}
