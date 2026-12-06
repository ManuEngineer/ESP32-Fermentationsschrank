#pragma once

// R1 control trial profile (R1 trial plan S5; issues #32/#33/#34/#35).
//
// *** TRIAL_NOT_COMMISSIONED ***
// Included only by the dedicated bring-up trial build (APP_R1_CONTROL_TRIAL,
// scripts/build_r1_control_trial.py). Never part of the release image, never a
// commissioned value. Each number below is a technically valid PROPOSAL
// (`PROPOSAL_NOT_APPROVED`) that the owner must approve at gate G-P1 before the
// first flash of a trial image and may replace at G-P2 (new build + new flash
// gate for compile-time values). Validity: this trial image and the supervised
// trial only; replacement: the real #34/#35 values through the same injection
// points (no code change needed).
//
// Runtime values are NOT here: the planner parameters and the firmware
// temperature safety limits are set at the gates over the harness console
// (`planner set ...`, `thermal set ...`) with the numbers the owner decides.

#include <cinttypes>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>

#include "actuation_observation.hpp"
#include "control_chain.hpp"
#include "control_sensor_evidence.hpp"
#include "sensor_quality_config.hpp"

namespace fermentation::r1_trial {

// PI parameters: Kp > 0, Ki > 0 for all four sets (validDirectionParameters),
// small maximum quote for a supervised trial, integral time constant
// Ti = Kp / Ki = 50 s (well above the first switching windows).
inline ControlChainParameters trialControlChainParameters() {
    ControlChainParameters parameters;
    parameters.pi.airHeating = {0.10, 0.002, 0.5, 0.30};
    parameters.pi.airCooling = {0.10, 0.002, 0.5, 0.30};
    parameters.pi.productHeating = {0.05, 0.001, 0.5, 0.30};
    parameters.pi.productCooling = {0.05, 0.001, 0.5, 0.30};
    parameters.pi.maximumIntegrationStepMillis = 10'000U;
    parameters.pi.airLimitLowerBlockCelsius = 5.0;
    parameters.pi.airLimitLowerReduceStartCelsius = 8.0;
    parameters.pi.airLimitUpperReduceStartCelsius = 38.0;
    parameters.pi.airLimitUpperBlockCelsius = 42.0;
    parameters.policy = {IntegratorTransitionAction::Reset,
                         IntegratorTransitionAction::Reset,
                         IntegratorTransitionAction::Reset, 0.2};
    return parameters;
}

// Sensor quality per role: air and product share the cabinet range, the
// cooling body (heat sink) gets a wider plausible range.
inline ControlSensorQualityConfigs trialSensorQualityConfigs() {
    const auto create = [](double minPlausible, double maxPlausible) {
        return device_platform::SensorQualityConfig::create(
                   3U, 5.0, minPlausible, maxPlausible, 20.0, 10'000U, 3U, 2U,
                   2'000U)
            .config;
    };
    ControlSensorQualityConfigs configs;
    configs.air = create(-20.0, 60.0);
    configs.product = create(-20.0, 60.0);
    configs.cooling = create(-20.0, 100.0);
    return configs;
}

// ---- #32 C1: diagnosis of the computed control chain results ----------------
//
// Pure formatting and rate helpers of the R1 trial console (plan
// docs/tasks/issue-32-c1-integrated-fan-chain-plan.md Rev. 2, section 4). The
// lines show COMPUTED results of the last tick (ActuationObservation); they
// never state a confirmed output and carry the fixed `drv=unconfirmed`. Both
// lines are bounded to kChainLineCapacity bytes and are printed only from the
// existing status raster, never per tick or per change.

// Period of the existing status raster of the trial console.
inline constexpr std::uint64_t kStatusPeriodMs = 5000U;

// The raster decides when a status block (and with it the chain lines) is due;
// the due time advances by the period from the call that fired.
class StatusRaster {
   public:
    [[nodiscard]] bool due(std::uint64_t nowMs) noexcept {
        if (nowMs < nextMs_) return false;
        nextMs_ = nowMs + kStatusPeriodMs;
        return true;
    }

   private:
    std::uint64_t nextMs_{0U};
};

inline constexpr std::size_t kChainLineCapacity = 256U;
// Durations print with at most 12 digits; larger values print the cap and `+`.
inline constexpr std::uint64_t kChainMillisCap = 999'999'999'999ULL;

// What the previous print saw; the next print reports how much happened since.
struct ChainLogMemory {
    bool valid{false};
    std::uint32_t epoch{0U};
    std::uint32_t tickSequence{0U};
    std::uint32_t transitionCount{0U};
};

[[nodiscard]] inline ChainLogMemory nextChainLogMemory(
    const std::optional<ActuationObservation>& observation) noexcept {
    ChainLogMemory memory;
    if (observation.has_value()) {
        memory.valid = true;
        memory.epoch = observation->chainEpoch;
        memory.tickSequence = observation->tickSequence;
        memory.transitionCount = observation->transitionCount;
    }
    return memory;
}

namespace chain_names {

inline const char* of(ActuatorSafetyGateStatus value) {
    switch (value) {
        case ActuatorSafetyGateStatus::Unresolved:
            return "Unresolved";
        case ActuatorSafetyGateStatus::Allowed:
            return "Allowed";
        case ActuatorSafetyGateStatus::ImmediateStop:
            return "ImmediateStop";
    }
    return nullptr;
}
inline const char* of(ApplicationLifecycleState value) {
    switch (value) {
        case ApplicationLifecycleState::Initializing:
            return "Initializing";
        case ApplicationLifecycleState::Ready:
            return "Ready";
        case ApplicationLifecycleState::ServiceRequired:
            return "ServiceRequired";
    }
    return nullptr;
}
inline const char* of(ActuatorPlanStatus value) {
    switch (value) {
        case ActuatorPlanStatus::Active:
            return "Active";
        case ActuatorPlanStatus::Idle:
            return "Idle";
        case ActuatorPlanStatus::Unconfigured:
            return "Unconfigured";
        case ActuatorPlanStatus::InvalidInput:
            return "InvalidInput";
    }
    return nullptr;
}
inline const char* of(ActuatorPlanReason value) {
    switch (value) {
        case ActuatorPlanReason::MalformedInput:
            return "MalformedInput";
        case ActuatorPlanReason::NoCommissioning:
            return "NoCommissioning";
        case ActuatorPlanReason::InvalidConfiguration:
            return "InvalidConfiguration";
        case ActuatorPlanReason::TimeInvalid:
            return "TimeInvalid";
        case ActuatorPlanReason::SafetyGateUnresolved:
            return "SafetyGateUnresolved";
        case ActuatorPlanReason::ExternalSafetyOverride:
            return "ExternalSafetyOverride";
        case ActuatorPlanReason::RequestWatchdogFaultLatched:
            return "RequestWatchdogFaultLatched";
        case ActuatorPlanReason::StaleRequestWatchdog:
            return "StaleRequestWatchdog";
        case ActuatorPlanReason::NoValidRequest:
            return "NoValidRequest";
        case ActuatorPlanReason::StaleRequestContext:
            return "StaleRequestContext";
        case ActuatorPlanReason::MinimumOnTimeHeld:
            return "MinimumOnTimeHeld";
        case ActuatorPlanReason::MinimumOffTimeHeld:
            return "MinimumOffTimeHeld";
        case ActuatorPlanReason::PolarityDeadTimeHeld:
            return "PolarityDeadTimeHeld";
        case ActuatorPlanReason::DirectionChangeApplied:
            return "DirectionChangeApplied";
        case ActuatorPlanReason::NeutralIdle:
            return "NeutralIdle";
        case ActuatorPlanReason::AirLimitBlocked:
            return "AirLimitBlocked";
        case ActuatorPlanReason::AccumulatingBelowThreshold:
            return "AccumulatingBelowThreshold";
        case ActuatorPlanReason::MinimumPulseTriggered:
            return "MinimumPulseTriggered";
        case ActuatorPlanReason::CounterDirectionConfirming:
            return "CounterDirectionConfirming";
        case ActuatorPlanReason::WindowPulseMissed:
            return "WindowPulseMissed";
        case ActuatorPlanReason::ScheduledWithinWindow:
            return "ScheduledWithinWindow";
    }
    return nullptr;
}
inline const char* of(AbstractControlDirection value) {
    switch (value) {
        case AbstractControlDirection::Unknown:
            return "Unknown";
        case AbstractControlDirection::Heating:
            return "Heating";
        case AbstractControlDirection::Cooling:
            return "Cooling";
        case AbstractControlDirection::Idle:
            return "Idle";
    }
    return nullptr;
}
inline const char* of(ActuatorAdmissionOutcome value) {
    switch (value) {
        case ActuatorAdmissionOutcome::NoCandidate:
            return "NoCandidate";
        case ActuatorAdmissionOutcome::Accepted:
            return "Accepted";
        case ActuatorAdmissionOutcome::MalformedCandidate:
            return "MalformedCandidate";
        case ActuatorAdmissionOutcome::MalformedSafetyGate:
            return "MalformedSafetyGate";
        case ActuatorAdmissionOutcome::DuplicateOrOldSequence:
            return "DuplicateOrOldSequence";
        case ActuatorAdmissionOutcome::StaleOnArrivalWatchdog:
            return "StaleOnArrivalWatchdog";
        case ActuatorAdmissionOutcome::StaleOnArrivalContext:
            return "StaleOnArrivalContext";
    }
    return nullptr;
}
inline const char* of(TemperatureControlStatus value) {
    switch (value) {
        case TemperatureControlStatus::Demand:
            return "Demand";
        case TemperatureControlStatus::Off:
            return "Off";
        case TemperatureControlStatus::Unavailable:
            return "Unavailable";
        case TemperatureControlStatus::InvalidInput:
            return "InvalidInput";
    }
    return nullptr;
}
inline const char* of(TemperatureControlReason value) {
    switch (value) {
        case TemperatureControlReason::None:
            return "None";
        case TemperatureControlReason::NeutralBand:
            return "NeutralBand";
        case TemperatureControlReason::Saturated:
            return "Saturated";
        case TemperatureControlReason::AirLimitReduced:
            return "AirLimitReduced";
        case TemperatureControlReason::AirLimitBlocked:
            return "AirLimitBlocked";
        case TemperatureControlReason::NoCommissioning:
            return "NoCommissioning";
        case TemperatureControlReason::SensorUnavailable:
            return "SensorUnavailable";
        case TemperatureControlReason::InvalidConfiguration:
            return "InvalidConfiguration";
        case TemperatureControlReason::InvalidSample:
            return "InvalidSample";
        case TemperatureControlReason::TimeInvalid:
            return "TimeInvalid";
        case TemperatureControlReason::RequestIdentityExhausted:
            return "RequestIdentityExhausted";
    }
    return nullptr;
}
inline const char* of(AirLimitState value) {
    switch (value) {
        case AirLimitState::NotApplied:
            return "NotApplied";
        case AirLimitState::Unrestricted:
            return "Unrestricted";
        case AirLimitState::Reduced:
            return "Reduced";
        case AirLimitState::Blocked:
            return "Blocked";
        case AirLimitState::Unavailable:
            return "Unavailable";
    }
    return nullptr;
}

}  // namespace chain_names

// Bounded writer: never writes past the buffer, always terminated; `length()`
// is the length the full text would have (so a cut-off is detectable).
class ChainLineWriter {
   public:
    ChainLineWriter(char* buffer, std::size_t capacity) noexcept
        : buffer_(buffer), capacity_(capacity) {
        if (capacity_ > 0U) buffer_[0] = '\0';
    }
    void put(const char* format, ...) noexcept
        __attribute__((format(printf, 2, 3))) {
        std::va_list arguments;
        va_start(arguments, format);
        const std::size_t room = length_ < capacity_ ? capacity_ - length_ : 0U;
        const int written = std::vsnprintf(
            room > 0U ? buffer_ + length_ : nullptr, room, format, arguments);
        va_end(arguments);
        if (written > 0) length_ += static_cast<std::size_t>(written);
    }
    template <typename Enum>
    void name(const char* key, Enum value) noexcept {
        const char* text = chain_names::of(value);
        if (text != nullptr) {
            put(" %s=%s", key, text);
        } else {
            put(" %s=?%u", key, static_cast<unsigned>(value));
        }
    }
    void millis(const char* key, std::uint64_t value) noexcept {
        if (value > kChainMillisCap) {
            put(" %s=%llu+", key,
                static_cast<unsigned long long>(kChainMillisCap));
        } else {
            put(" %s=%llu", key, static_cast<unsigned long long>(value));
        }
    }
    [[nodiscard]] std::size_t length() const noexcept { return length_; }

   private:
    char* buffer_;
    std::size_t capacity_;
    std::size_t length_{0U};
};

[[nodiscard]] inline std::uint64_t chainAge(std::uint64_t nowMs,
                                            std::uint64_t then) noexcept {
    return nowMs > then ? nowMs - then : 0U;
}

// Line 1: identity, change counters, age, the computed verdicts and plan.
// `d`-fields count what happened since the previous print (a new epoch counts
// from its start); intermediate states between two prints are only counted.
[[nodiscard]] inline std::size_t formatChainStateLine(
    char* buffer, std::size_t capacity,
    const std::optional<ActuationObservation>& observation, std::uint64_t nowMs,
    const ChainLogMemory& previous) noexcept {
    ChainLineWriter writer(buffer, capacity);
    if (!observation.has_value()) {
        writer.put("R1_TRIAL_CHAIN state=none");
        return writer.length();
    }
    const auto& o = *observation;
    const bool sameEpoch = previous.valid && previous.epoch == o.chainEpoch;
    writer.put(
        "R1_TRIAL_CHAIN e=%" PRIu32 " t=%" PRIu32 " dt=%" PRIu32 " dx=%" PRIu32,
        o.chainEpoch, o.tickSequence,
        sameEpoch ? o.tickSequence - previous.tickSequence : o.tickSequence,
        sameEpoch ? o.transitionCount - previous.transitionCount
                  : o.transitionCount);
    writer.millis("age", chainAge(nowMs, o.observedAtMonotonicMillis));
    writer.name("lc", o.lifecycleAtTick);
    writer.name("gate", o.interlockPermission);
    {
        const char* thermal = thermalSafetyStatusName(o.thermalStatus);
        writer.put(" th=%s", thermal != nullptr ? thermal : "?");
    }
    writer.name("pl", o.planStatus);
    writer.name("why", o.planReason);
    writer.name("dir", o.appliedDirection);
    writer.name("adm", o.admissionOutcome);
    writer.put(" o=%d i=%d drv=unconfirmed", o.outerFanEnabled ? 1 : 0,
               o.innerFanEnabled ? 1 : 0);
    return writer.length();
}

// Line 2: open fan run-on, the last control evaluation with its own age, and
// the request/acceptance comparison. `m=1` only if the same tick's plan
// accepted exactly the evaluated request sequence; it does not say that a
// driver applied it. There is no field that means "ok" or "success".
[[nodiscard]] inline std::size_t formatChainDetailLine(
    char* buffer, std::size_t capacity,
    const std::optional<ActuationObservation>& observation,
    std::uint64_t nowMs) noexcept {
    ChainLineWriter writer(buffer, capacity);
    if (!observation.has_value()) {
        writer.put("R1_TRIAL_CHAIN_DETAIL state=none");
        return writer.length();
    }
    const auto& o = *observation;
    writer.put("R1_TRIAL_CHAIN_DETAIL t=%" PRIu32, o.tickSequence);
    if (o.hasOuterRunOn) {
        writer.millis("orun", o.outerRunOnRemainingMillis);
    } else {
        writer.put(" orun=-");
    }
    if (o.hasInnerRunOn) {
        writer.millis("irun", o.innerRunOnRemainingMillis);
    } else {
        writer.put(" irun=-");
    }
    if (!o.evaluation.has_value()) {
        writer.put(" ev=none");
    } else {
        const auto& e = *o.evaluation;
        const char* status = chain_names::of(e.status);
        const char* reason = chain_names::of(e.reason);
        const char* air = chain_names::of(e.airLimitState);
        writer.put(" ev=%s/%s/%s", status != nullptr ? status : "?",
                   reason != nullptr ? reason : "?",
                   air != nullptr ? air : "?");
        writer.millis("eage", chainAge(nowMs, e.evaluatedAtMonotonicMillis));
        if (e.hasRequest) {
            writer.put(" rq=%llu",
                       static_cast<unsigned long long>(e.requestSequence));
        } else {
            writer.put(" rq=-");
        }
    }
    if (o.hasAcceptedSequence) {
        writer.put(" ac=%llu",
                   static_cast<unsigned long long>(o.acceptedCommandSequence));
    } else {
        writer.put(" ac=-");
    }
    writer.put(" m=%d", requestAcceptedByPlanner(o) ? 1 : 0);
    return writer.length();
}

}  // namespace fermentation::r1_trial
