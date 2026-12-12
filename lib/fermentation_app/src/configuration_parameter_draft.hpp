#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "actuator_plan_types.hpp"

namespace fermentation {

// Detached calculations for a prospective service editor. These do not
// produce a ServiceConfiguration, mutate the input, or commit/apply anything.
enum class CapDeltaDraftStatus : std::uint8_t {
    StructurallyValid,
    UnconfiguredSource,
    InvalidSource,
    Incomplete,
    Overflow,
    InvalidCandidate,
};

struct CapDeltaDraftResult {
    CapDeltaDraftStatus status{CapDeltaDraftStatus::UnconfiguredSource};
    std::optional<std::uint64_t> absoluteCapMillis;
    bool widensExistingCap{false};
};

[[nodiscard]] std::optional<std::uint64_t> displayCapDeltaMillis(
    const ActuatorPlannerParameters& parameters) noexcept;

[[nodiscard]] CapDeltaDraftResult previewCapDelta(
    const ActuatorPlannerParameters& source,
    std::optional<std::uint64_t> minimumOnMillis,
    std::optional<std::uint64_t> deltaMillis) noexcept;

// Normal-mode configuration metadata only, never an output command or safety
// decision. The explicit 0 ms default applies only to a new detached draft.
enum class InnerFanDraftMode : std::uint8_t {
    AlwaysOn,
    AlwaysOff,
    Automatic,
};

// Stable wire values: 0 means absent/legacy, 1..3 are explicit modes.
[[nodiscard]] constexpr std::optional<std::uint8_t> innerFanModeWire(
    std::optional<InnerFanDraftMode> mode) noexcept {
    if (!mode.has_value()) {
        return 0U;
    }
    switch (*mode) {
        case InnerFanDraftMode::AlwaysOn:
            return 1U;
        case InnerFanDraftMode::AlwaysOff:
            return 2U;
        case InnerFanDraftMode::Automatic:
            return 3U;
    }
    return std::nullopt;
}

[[nodiscard]] constexpr bool innerFanModeFromWire(
    std::uint8_t wire, std::optional<InnerFanDraftMode>& mode) noexcept {
    switch (wire) {
        case 0U:
            mode.reset();
            return true;
        case 1U:
            mode = InnerFanDraftMode::AlwaysOn;
            return true;
        case 2U:
            mode = InnerFanDraftMode::AlwaysOff;
            return true;
        case 3U:
            mode = InnerFanDraftMode::Automatic;
            return true;
        default:
            return false;
    }
}

class InnerFanConfigurationDraft {
   public:
    [[nodiscard]] InnerFanDraftMode mode() const noexcept { return mode_; }
    [[nodiscard]] std::optional<std::uint64_t> autoRunOnMillis()
        const noexcept {
        return autoRunOnMillis_;
    }
    [[nodiscard]] std::optional<std::string> displayAutoRunOnMillis() const;
    [[nodiscard]] bool setMode(InnerFanDraftMode mode) noexcept;
    // Reject unrepresentable/unknown input before any enum narrowing.
    [[nodiscard]] bool setModeCode(std::uint64_t code) noexcept;
    // Decimal milliseconds only; invalid/overflow input leaves the draft as-is.
    // Representation is not a qualified operating range.
    [[nodiscard]] bool setAutoRunOnMillis(std::string_view value) noexcept;

   private:
    InnerFanDraftMode mode_{InnerFanDraftMode::AlwaysOn};
    std::optional<std::uint64_t> autoRunOnMillis_{0U};
};

}  // namespace fermentation
