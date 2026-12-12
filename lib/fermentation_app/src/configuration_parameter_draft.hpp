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

// Normal-mode design data only; never a command, persisted configuration or
// safety decision. The explicit 0 ms default applies only to this draft.
enum class InnerFanDraftMode : std::uint8_t {
    AlwaysOn,
    AlwaysOff,
    Automatic,
};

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
