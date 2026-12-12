#include "fermentation_ui_models.hpp"

#include <limits>

namespace fermentation {

namespace {

bool equalEffectiveValues(const std::optional<EffectiveRunValues>& left,
                          const std::optional<EffectiveRunValues>& right) {
    if (left.has_value() != right.has_value()) return false;
    return !left.has_value() ||
           (left->targetTemperatureCelsius == right->targetTemperatureCelsius &&
            left->remainingDurationMinutes == right->remainingDurationMinutes);
}

// The phase seconds advance with time and are deliberately not semantic: they
// must not raise the UI refresh revision every second. Everything else shown
// from the run source, including the kind of the remaining time, is compared.
bool equalRunDetail(const std::optional<FermentationRunDetail>& left,
                    const std::optional<FermentationRunDetail>& right) {
    if (left.has_value() != right.has_value()) return false;
    if (!left.has_value()) return true;
    if (left->sourceKind != right->sourceKind ||
        left->targetCelsius != right->targetCelsius ||
        left->completion.has_value() != right->completion.has_value() ||
        left->time.remainingKind != right->time.remainingKind ||
        left->time.elapsedSeconds.has_value() !=
            right->time.elapsedSeconds.has_value() ||
        left->time.remainingSeconds.has_value() !=
            right->time.remainingSeconds.has_value()) {
        return false;
    }
    return !left->completion.has_value() ||
           (left->completion->mode == right->completion->mode &&
            left->completion->coolingTargetCelsius ==
                right->completion->coolingTargetCelsius &&
            left->completion->holdDurationMinutes ==
                right->completion->holdDurationMinutes);
}

bool equalRuntimeMessage(const RuntimeMessage& left,
                         const RuntimeMessage& right) {
    return left.id == right.id && left.code == right.code &&
           left.messageClass == right.messageClass &&
           left.priority == right.priority && left.trigger == right.trigger &&
           left.monotonicMillis == right.monotonicMillis &&
           left.active == right.active &&
           left.acknowledged == right.acknowledged &&
           left.resolved == right.resolved &&
           left.decisionRequired == right.decisionRequired &&
           left.acousticMuted == right.acousticMuted &&
           left.acousticIntent == right.acousticIntent &&
           left.runRevision == right.runRevision &&
           left.stateSequence == right.stateSequence &&
           left.faultRevision == right.faultRevision &&
           left.revision == right.revision;
}

bool equalQuality(const device_platform::SensorQualitySnapshot& left,
                  const device_platform::SensorQualitySnapshot& right) {
    return left.identity == right.identity && left.quality == right.quality &&
           left.rawCelsius == right.rawCelsius &&
           left.correctedCelsius == right.correctedCelsius &&
           left.filteredCelsius == right.filteredCelsius &&
           left.appliedOffset == right.appliedOffset &&
           left.lastFaultReason == right.lastFaultReason &&
           left.consecutiveInvalidCount == right.consecutiveInvalidCount &&
           left.recoveryProgressCount == right.recoveryProgressCount &&
           left.changeRateCelsiusPerSecond == right.changeRateCelsiusPerSecond;
}

bool equalPresentation(const PresentationState& left,
                       const PresentationState& right) {
    return left.faultCode == right.faultCode &&
           left.acknowledged == right.acknowledged &&
           left.resetCause == right.resetCause &&
           left.observedControlFaults == right.observedControlFaults &&
           left.acknowledgedControlFaults == right.acknowledgedControlFaults &&
           left.controlFaultEpisodes == right.controlFaultEpisodes &&
           left.applicationAllocationFailure ==
               right.applicationAllocationFailure;
}

bool equalNonTemperatureFields(const FermentationUiSnapshot& left,
                               const FermentationUiSnapshot& right) noexcept {
    if (left.revisions.expectedStateSequence !=
            right.revisions.expectedStateSequence ||
        left.revisions.expectedRunRevision !=
            right.revisions.expectedRunRevision ||
        left.revisions.expectedMessageRevision !=
            right.revisions.expectedMessageRevision ||
        left.revisions.expectedFaultRevision !=
            right.revisions.expectedFaultRevision ||
        left.revisions.expectedRecoveryEpisodeRevision !=
            right.revisions.expectedRecoveryEpisodeRevision ||
        left.revisions.expectedUserConfigurationRevision !=
            right.revisions.expectedUserConfigurationRevision ||
        left.revisions.expectedProgramCatalogRevision !=
            right.revisions.expectedProgramCatalogRevision ||
        left.home.mode != right.home.mode ||
        left.home.processState != right.home.processState ||
        left.home.activeRunId != right.home.activeRunId ||
        left.home.programName != right.home.programName ||
        !equalRunDetail(left.home.runDetail, right.home.runDetail) ||
        !equalEffectiveValues(left.home.effectiveValues,
                              right.home.effectiveValues) ||
        left.home.primaryAction != right.home.primaryAction ||
        left.navigation.semanticActions != right.navigation.semanticActions ||
        left.messages.size() != right.messages.size() ||
        left.recovery.mode != right.recovery.mode ||
        left.recovery.canonicalRecoveryDisposition !=
            right.recovery.canonicalRecoveryDisposition ||
        left.recovery.persistenceLoadStatus !=
            right.recovery.persistenceLoadStatus ||
        left.recovery.coordinatorState != right.recovery.coordinatorState ||
        !equalPresentation(left.status.presentation,
                           right.status.presentation) ||
        left.status.ready != right.status.ready ||
        left.service.available != right.service.available ||
        left.service.confirmationRequired !=
            right.service.confirmationRequired ||
        left.service.serviceAuthorizationRequired !=
            right.service.serviceAuthorizationRequired ||
        left.network.currentMode != right.network.currentMode ||
        left.network.selectionRequired != right.network.selectionRequired ||
        left.network.selectableModes != right.network.selectableModes ||
        left.webAccess != right.webAccess ||
        left.factoryReset != right.factoryReset ||
        !(left.sensors == right.sensors) ||
        left.service.unavailableReason != right.service.unavailableReason) {
        return false;
    }
    for (std::size_t i = 0U; i < left.messages.size(); ++i) {
        if (!equalRuntimeMessage(left.messages[i].message,
                                 right.messages[i].message)) {
            return false;
        }
    }
    return true;
}

}  // namespace

bool equalFermentationUiSemanticSnapshot(
    const FermentationUiSnapshot& left,
    const FermentationUiSnapshot& right) noexcept {
    if (!equalNonTemperatureFields(left, right) ||
        left.temperatures.size() != right.temperatures.size()) {
        return false;
    }
    for (std::size_t i = 0U; i < left.temperatures.size(); ++i) {
        if (left.temperatures[i].role != right.temperatures[i].role ||
            left.temperatures[i].valueCelsius !=
                right.temperatures[i].valueCelsius ||
            left.temperatures[i].basis != right.temperatures[i].basis ||
            !equalQuality(left.temperatures[i].quality,
                          right.temperatures[i].quality)) {
            return false;
        }
    }
    return true;
}

device_platform::UiRefreshRevision
FermentationUiRefreshRevisionTracker::publish(
    const FermentationUiSnapshot& snapshot) {
    if (!published_.has_value() ||
        !equalNonTemperatureFields(*published_, snapshot)) {
        if (revision_.value != std::numeric_limits<std::uint64_t>::max()) {
            ++revision_.value;
        }
        published_ = snapshot;
        published_->refreshRevision.reset();
    }
    return revision_;
}

device_platform::DeviceUiBuildCatalog makeFermentationR1DeviceUiBuildCatalog() {
    return {device_platform::BrandingId{"manuengineer"},
            {device_platform::BrandingId{"manuengineer"}},
            {device_platform::LocaleId{"de"}, device_platform::LocaleId{"en"},
             device_platform::LocaleId{"es"}},
            {device_platform::ThemeId{"manuengineer-dark"}},
            device_platform::LocaleId{"en"},
            device_platform::ThemeId{"manuengineer-dark"}};
}

std::vector<device_platform::ThemeDescriptor>
makeFermentationR1ThemeDescriptors() {
    using device_platform::ThemeDescriptor;
    using device_platform::ThemeId;
    using device_platform::ThemeToken;
    return {
        {ThemeId{"manuengineer-dark"},
         {ThemeToken::Canvas, ThemeToken::Surface, ThemeToken::PrimaryAction,
          ThemeToken::SecondaryAction, ThemeToken::TextPrimary,
          ThemeToken::TextSecondary, ThemeToken::StatusInformation,
          ThemeToken::StatusWarning, ThemeToken::StatusError,
          ThemeToken::Overlay, ThemeToken::OnCanvas, ThemeToken::OnSurface,
          ThemeToken::OnPrimaryAction, ThemeToken::OnSecondaryAction,
          ThemeToken::OnStatusInformation, ThemeToken::OnStatusWarning,
          ThemeToken::OnStatusError, ThemeToken::OnOverlay}}};
}

device_platform::ServiceSessionPolicy fermentationTouchServicePolicy() {
    return {10U * 60U * 1000U, std::nullopt};
}

device_platform::ServiceSessionPolicy fermentationWebServicePolicy() {
    return {5U * 60U * 1000U, 15U * 60U * 1000U};
}

}  // namespace fermentation
