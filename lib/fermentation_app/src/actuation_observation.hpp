#pragma once

#include <cstdint>
#include <optional>

#include "actuation_interlock.hpp"
#include "actuator_plan_types.hpp"
#include "application_lifecycle.hpp"
#include "temperature_control_types.hpp"
#include "thermal_safety_supervisor.hpp"

namespace fermentation {

// Diagnosis of the COMPUTED results of the last control chain tick (#32 C1,
// plan docs/tasks/issue-32-c1-integrated-fan-chain-plan.md Rev. 2, section 4).
//
// Every field is a result the existing code computed in that tick and handed
// to ActuatorPlanSinkDriver::apply(). apply() returns void and the sinks only
// report setEnabled(bool) to the driver, so nothing here is a confirmed output
// state: a downstream refusal is invisible to this value, and it never states
// a physical output. It carries no parameter and no limit, controls nothing and
// is read-only for every consumer.
//
// `interlockPermission` is the verdict of ActuationInterlock::evaluate() as
// computed by the application. The orchestrator may hand the planner a more
// restricted gate (a structurally invalid control context becomes
// Unresolved); that effective gate is not recorded here. Its visible effect is
// `planReason` (for example SafetyGateUnresolved).
struct ActuationObservationEvaluation {
    // Tick time of the evaluation. It is never refreshed by a later tick.
    std::uint64_t evaluatedAtMonotonicMillis{0U};
    TemperatureControlStatus status{TemperatureControlStatus::InvalidInput};
    TemperatureControlReason reason{TemperatureControlReason::InvalidSample};
    AirLimitState airLimitState{AirLimitState::Unavailable};
    AbstractControlDirection direction{AbstractControlDirection::Idle};
    bool hasRequest{false};
    AbstractControlDirection requestDirection{AbstractControlDirection::Idle};
    std::uint64_t requestSequence{0U};
    double requestTimeQuote{0.0};
};

struct ActuationObservation {
    // Counts buildControlChain() calls; a rebuilt chain starts a new epoch.
    std::uint32_t chainEpoch{0U};
    // Completed ticks since the chain was built.
    std::uint32_t tickSequence{0U};
    // Semantic changes between consecutive ticks since the chain was built
    // (see sameSemanticState). Time passing never counts.
    std::uint32_t transitionCount{0U};
    std::uint64_t observedAtMonotonicMillis{0U};

    // Lifecycle state at the END of the tick (a trip inside the tick that
    // requires service is already reflected).
    ApplicationLifecycleState lifecycleAtTick{
        ApplicationLifecycleState::Initializing};
    ActuatorSafetyGateStatus interlockPermission{
        ActuatorSafetyGateStatus::Unresolved};
    // Causes observed in this tick, including a latch first set by the plan.
    ActuationFaultMask observedFaults{0U};
    ThermalSafetyStatus thermalStatus{ThermalSafetyStatus::Unconfigured};

    ActuatorPlanStatus planStatus{ActuatorPlanStatus::Unconfigured};
    ActuatorPlanReason planReason{ActuatorPlanReason::NoCommissioning};
    AbstractControlDirection appliedDirection{AbstractControlDirection::Idle};
    ActuatorAdmissionOutcome admissionOutcome{
        ActuatorAdmissionOutcome::NoCandidate};
    bool outerFanEnabled{false};
    bool innerFanEnabled{false};
    bool counterDirectionConfirming{false};
    bool watchdogFaultActive{false};

    bool hasAcceptedSequence{false};
    std::uint64_t acceptedCommandSequence{0U};
    // Remaining open fan run-on at the tick time, from the planner state.
    bool hasOuterRunOn{false};
    std::uint64_t outerRunOnRemainingMillis{0U};
    bool hasInnerRunOn{false};
    std::uint64_t innerRunOnRemainingMillis{0U};

    // Last control evaluation of this chain; absent until one was made. It
    // may be older than the tick (see its own time).
    std::optional<ActuationObservationEvaluation> evaluation;
};

// One value and one semantic key per application, no history: the value size
// is bounded by contract.
static_assert(sizeof(ActuationObservation) <= 192U,
              "ActuationObservation exceeds its 192 byte contract");

// True only if the evaluation holds a request with sequence s and the same
// tick's plan accepted exactly that sequence. This does not say that a driver
// applied anything.
[[nodiscard]] inline bool requestAcceptedByPlanner(
    const ActuationObservation& value) noexcept {
    return value.evaluation.has_value() && value.evaluation->hasRequest &&
           value.admissionOutcome == ActuatorAdmissionOutcome::Accepted &&
           value.hasAcceptedSequence &&
           value.acceptedCommandSequence == value.evaluation->requestSequence;
}

// Semantic state without any time, sequence, quote, run-on remainder or
// counter: equal states in consecutive ticks are not a transition.
[[nodiscard]] inline bool sameSemanticState(
    const ActuationObservation& left,
    const ActuationObservation& right) noexcept {
    if (left.lifecycleAtTick != right.lifecycleAtTick ||
        left.interlockPermission != right.interlockPermission ||
        left.observedFaults != right.observedFaults ||
        left.thermalStatus != right.thermalStatus ||
        left.planStatus != right.planStatus ||
        left.planReason != right.planReason ||
        left.appliedDirection != right.appliedDirection ||
        left.admissionOutcome != right.admissionOutcome ||
        left.outerFanEnabled != right.outerFanEnabled ||
        left.innerFanEnabled != right.innerFanEnabled ||
        left.counterDirectionConfirming != right.counterDirectionConfirming ||
        left.watchdogFaultActive != right.watchdogFaultActive ||
        left.hasAcceptedSequence != right.hasAcceptedSequence ||
        left.hasOuterRunOn != right.hasOuterRunOn ||
        left.hasInnerRunOn != right.hasInnerRunOn ||
        left.evaluation.has_value() != right.evaluation.has_value()) {
        return false;
    }
    if (!left.evaluation.has_value()) {
        return true;
    }
    const auto& a = *left.evaluation;
    const auto& b = *right.evaluation;
    return a.status == b.status && a.reason == b.reason &&
           a.airLimitState == b.airLimitState && a.direction == b.direction &&
           a.hasRequest == b.hasRequest &&
           a.requestDirection == b.requestDirection;
}

}  // namespace fermentation
