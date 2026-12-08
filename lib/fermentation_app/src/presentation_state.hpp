#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "actuation_interlock.hpp"
#include "reset_cause.hpp"

namespace fermentation {

// The two fixed Status action rows, in display order.
inline constexpr std::array kPresentedControlFaults{
    FaultCode::SafetySensorUnavailable, FaultCode::ActuatorRequestWatchdog};
using ControlFaultEpisodes =
    std::array<std::uint32_t, kPresentedControlFaults.size()>;

struct ControlFaultAck {
    FaultCode code;
    std::uint32_t episode;
};

// Diagnostic/UI-only state. It is not an input to ActuationInterlock and
// acknowledgement can never grant an actuation permission.
struct PresentationState {
    FaultCode faultCode{FaultCode::None};
    bool acknowledged{false};
    std::optional<device_platform::ResetCause> resetCause;
    bool applicationAllocationFailure{false};
    ActuationFaultMask observedControlFaults{0U};
    ActuationFaultMask acknowledgedControlFaults{0U};
    ControlFaultEpisodes controlFaultEpisodes{};

    [[nodiscard]] bool controlFaultActive(FaultCode code) const noexcept {
        return ActuationInterlock::hasFault(observedControlFaults, code);
    }
    [[nodiscard]] bool controlFaultAcknowledged(FaultCode code) const noexcept {
        return ActuationInterlock::hasFault(acknowledgedControlFaults, code);
    }
    [[nodiscard]] std::size_t presentedControlFaultCount() const noexcept {
        std::size_t count = 0U;
        for (const auto code : kPresentedControlFaults) {
            if (controlFaultActive(code)) {
                ++count;
            }
        }
        return count;
    }
    // Zero means the display has no actionable episode for this row.
    [[nodiscard]] std::uint32_t controlFaultAckTarget(
        std::size_t row) const noexcept {
        if (row >= controlFaultEpisodes.size() ||
            controlFaultAcknowledged(kPresentedControlFaults[row])) {
            return 0U;
        }
        return controlFaultEpisodes[row];
    }
    [[nodiscard]] ControlFaultEpisodes controlFaultAckTargets() const noexcept {
        ControlFaultEpisodes targets{};
        for (std::size_t row = 0; row < targets.size(); ++row) {
            targets[row] = controlFaultAckTarget(row);
        }
        return targets;
    }
};

}  // namespace fermentation
