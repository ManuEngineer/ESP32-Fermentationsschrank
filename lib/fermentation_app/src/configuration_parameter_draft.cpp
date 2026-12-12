#include "configuration_parameter_draft.hpp"

#include <limits>

namespace fermentation {

std::optional<std::uint64_t> displayCapDeltaMillis(
    const ActuatorPlannerParameters& parameters) noexcept {
    if (classifyActuatorPlannerParameters(parameters) !=
        ActuatorPlannerParametersValidation::Valid) {
        return std::nullopt;
    }
    return parameters.pulseAccumulatorCapMillis - parameters.minimumOnMillis;
}

CapDeltaDraftResult previewCapDelta(
    const ActuatorPlannerParameters& source,
    std::optional<std::uint64_t> minimumOnMillis,
    std::optional<std::uint64_t> deltaMillis) noexcept {
    const auto sourceStatus = classifyActuatorPlannerParameters(source);
    if (sourceStatus == ActuatorPlannerParametersValidation::Unconfigured) {
        return {CapDeltaDraftStatus::UnconfiguredSource, std::nullopt, false};
    }
    if (sourceStatus != ActuatorPlannerParametersValidation::Valid) {
        return {CapDeltaDraftStatus::InvalidSource, std::nullopt, false};
    }
    if (!minimumOnMillis.has_value() || !deltaMillis.has_value()) {
        return {CapDeltaDraftStatus::Incomplete, std::nullopt, false};
    }
    if (*deltaMillis >
        std::numeric_limits<std::uint64_t>::max() - *minimumOnMillis) {
        return {CapDeltaDraftStatus::Overflow, std::nullopt, false};
    }
    const auto absoluteCap = *minimumOnMillis + *deltaMillis;
    auto candidate = source;
    candidate.minimumOnMillis = *minimumOnMillis;
    candidate.pulseAccumulatorCapMillis = absoluteCap;
    if (classifyActuatorPlannerParameters(candidate) !=
        ActuatorPlannerParametersValidation::Valid) {
        return {CapDeltaDraftStatus::InvalidCandidate, std::nullopt, false};
    }
    return {CapDeltaDraftStatus::StructurallyValid, absoluteCap,
            absoluteCap > source.pulseAccumulatorCapMillis};
}

std::optional<std::string> InnerFanConfigurationDraft::displayAutoRunOnMillis()
    const {
    if (!autoRunOnMillis_.has_value()) return std::nullopt;
    return std::to_string(*autoRunOnMillis_);
}

bool InnerFanConfigurationDraft::setMode(InnerFanDraftMode mode) noexcept {
    switch (mode) {
        case InnerFanDraftMode::AlwaysOn:
        case InnerFanDraftMode::AlwaysOff:
        case InnerFanDraftMode::Automatic:
            mode_ = mode;
            return true;
    }
    return false;
}

bool InnerFanConfigurationDraft::setModeCode(std::uint64_t code) noexcept {
    switch (code) {
        case 0U:
            return setMode(InnerFanDraftMode::AlwaysOn);
        case 1U:
            return setMode(InnerFanDraftMode::AlwaysOff);
        case 2U:
            return setMode(InnerFanDraftMode::Automatic);
        default:
            return false;
    }
}

bool InnerFanConfigurationDraft::setAutoRunOnMillis(
    std::string_view text) noexcept {
    if (text.empty()) return false;
    std::uint64_t result = 0U;
    for (const char c : text) {
        if (c < '0' || c > '9') return false;
        const auto digit = static_cast<std::uint64_t>(c - '0');
        if (result > (std::numeric_limits<std::uint64_t>::max() - digit) / 10U)
            return false;
        result = result * 10U + digit;
    }
    autoRunOnMillis_ = result;
    return true;
}

}  // namespace fermentation
