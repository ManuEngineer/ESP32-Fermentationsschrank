#include "fermentation_ui_press_dispatcher.hpp"

namespace fermentation::main_ui {

WorkspacePressDispatchResult dispatchWorkspacePress(
    FermentationApplication& application,
    const FermentationUiSnapshot& snapshot,
    const FermentationUiWorkspacePress& press, std::uint64_t monotonicMillis,
    const UiRenderGate* renderGate) {
    if (press.controlFaultAckRow.has_value()) {
        const auto row = *press.controlFaultAckRow;
        const auto rendered =
            renderGate == nullptr
                ? 0U
                : renderGate->renderedControlFaultAckTarget(row);
        WorkspacePressDispatchResult result;
        result.outcome = WorkspacePressDispatchOutcome::DecisionOnly;
        if (rendered != 0U &&
            rendered ==
                snapshot.status.presentation.controlFaultAckTarget(row) &&
            application.acknowledgeControlFault(
                {kPresentedControlFaults[row], rendered})) {
            result.outcome = WorkspacePressDispatchOutcome::OwningOutcome;
        }
        return result;
    }
    if (press.action.has_value()) {
        FermentationUiCommandContext context;
        context.surface = device_platform::UiSurface::LocalDisplay;
        context.monotonicMillis = monotonicMillis;
        context.expected = snapshot.revisions;
        // context.confirmed stays at its struct default (false): see the
        // header comment.
        const auto prepared =
            application.prepareEnvelope(context, *press.action);
        WorkspacePressDispatchResult result;
        result.prepareStatus = prepared.status;
        if (prepared.status == FermentationApplicationRequestStatus::Prepared) {
            const auto confirmed = application.confirmPrepared(prepared);
            result.confirmStatus = confirmed.status;
            if (confirmed.status ==
                    FermentationApplicationRequestStatus::Prepared &&
                confirmed.request.has_value()) {
                result.commandResult =
                    application.applyConfirmedPrepared(*confirmed.request);
                result.outcome =
                    result.commandResult->phase ==
                            FermentationUiCommandPhase::OwningOutcome
                        ? WorkspacePressDispatchOutcome::OwningOutcome
                        : WorkspacePressDispatchOutcome::DecisionOnly;
            } else {
                result.outcome = WorkspacePressDispatchOutcome::DecisionOnly;
            }
        } else {
            result.outcome = WorkspacePressDispatchOutcome::DecisionOnly;
        }
        return result;
    }
    if (press.applyNetworkMode.has_value()) {
        WorkspacePressDispatchResult result;
        result.commandResult = FermentationUiCommandBridge::applyNetworkMode(
            application, *press.applyNetworkMode);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.beginHomeWifiReconfiguration.has_value()) {
        WorkspacePressDispatchResult result;
        result.commandResult =
            FermentationUiCommandBridge::beginHomeWifiReconfiguration(
                application, *press.beginHomeWifiReconfiguration);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.setDeviceName.has_value()) {
        WorkspacePressDispatchResult result;
        result.commandResult = FermentationUiCommandBridge::setDeviceName(
            application, *press.setDeviceName);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.setDisplayLanguage.has_value()) {
        WorkspacePressDispatchResult result;
        result.commandResult = FermentationUiCommandBridge::setDisplayLanguage(
            application, *press.setDisplayLanguage);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.verifyServicePin.has_value()) {
        // Local-only Service-PIN check (Issue #188 A). The Application owns
        // the verification, the lockout and the lease; the result goes back
        // to the workspace. Neither the PIN nor the command is logged.
        WorkspacePressDispatchResult result;
        result.servicePinResult =
            application.verifyLocalServicePin(press.verifyServicePin->pin);
        result.outcome = WorkspacePressDispatchOutcome::OwningOutcome;
        return result;
    }
    if (press.applySensorCommissioning.has_value()) {
        // Local sensor commissioning (#28): every gate (lease, state, session,
        // write release, revision) is decided by the Application at execution
        // time; the UI only carries the candidate.
        WorkspacePressDispatchResult result;
        result.commandResult =
            FermentationUiCommandBridge::applySensorCommissioning(
                application, *press.applySensorCommissioning);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.endServiceSession) {
        application.endLocalServiceSession();
        WorkspacePressDispatchResult result;
        result.outcome = WorkspacePressDispatchOutcome::OwningOutcome;
        return result;
    }
    if (press.factoryReset.has_value()) {
        // Local-only step of the factory reset flow; every precondition is
        // decided by the Application, the UI carries the intent only.
        WorkspacePressDispatchResult result;
        result.commandResult = FermentationUiCommandBridge::factoryResetStep(
            application, *press.factoryReset);
        result.outcome = WorkspacePressDispatchOutcome::OwningOutcome;
        return result;
    }
    if (press.openWebProvisioningWindow.has_value()) {
        WorkspacePressDispatchResult result;
        result.commandResult =
            FermentationUiCommandBridge::openWebProvisioningWindow(
                application, *press.openWebProvisioningWindow);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.resumeFallback.has_value()) {
        WorkspacePressDispatchResult dispatched;
        dispatched.commandResult = FermentationUiCommandBridge::resumeFallback(
            application, *press.resumeFallback);
        dispatched.outcome = dispatched.commandResult->phase ==
                                     FermentationUiCommandPhase::OwningOutcome
                                 ? WorkspacePressDispatchOutcome::OwningOutcome
                                 : WorkspacePressDispatchOutcome::DecisionOnly;
        if (std::holds_alternative<RunPersistenceResultStatus>(
                dispatched.commandResult->detail)) {
            dispatched.resumeFallbackStatus =
                std::get<RunPersistenceResultStatus>(
                    dispatched.commandResult->detail);
        }
        return dispatched;
    }
    if (press.transitionAction.has_value()) {
        // The UI carries only the intent; the expected state sequence comes
        // from the snapshot the user saw.  The application owns the process
        // decision and its persistence (Issue #172, S5).
        FermentationUiCommandContext context;
        context.surface = device_platform::UiSurface::LocalDisplay;
        context.monotonicMillis = monotonicMillis;
        context.expected = snapshot.revisions;
        WorkspacePressDispatchResult result;
        result.commandResult = application.confirmProductInserted(context);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    if (press.programEdit.has_value()) {
        // The UI carries only the typed request; usage evidence and the
        // owning mutation stay in the application (Issue #172, S6).  Both
        // expected revisions are the ones the user saw.
        WorkspacePressDispatchResult result;
        result.commandResult = FermentationUiCommandBridge::applyProgramEdit(
            application, *press.programEdit,
            snapshot.revisions.expectedProgramCatalogRevision,
            snapshot.revisions.expectedUserConfigurationRevision);
        result.outcome = result.commandResult->phase ==
                                 FermentationUiCommandPhase::OwningOutcome
                             ? WorkspacePressDispatchOutcome::OwningOutcome
                             : WorkspacePressDispatchOutcome::DecisionOnly;
        return result;
    }
    return {};
}

void releaseFactoryResetHold(FermentationApplication& application,
                             std::uint64_t monotonicMillis) {
    application.updateFactoryResetHold(false, monotonicMillis);
}

WorkspaceTouchTickResult processWorkspaceTouch(
    FermentationApplication& application, FermentationTouchWorkspace& workspace,
    const FermentationUiSnapshot& snapshot,
    const std::vector<device_platform::TextPackManifest>& textPacks,
    const device_platform::LocaleId& locale, const ProgramCatalog* catalog,
    device_platform::DeviceUiNetworkStatus networkStatus,
    device_platform::ClockViewInput clock, bool contactHeld,
    std::uint16_t touchX, std::uint16_t touchY, bool freshPressEdge,
    std::uint64_t monotonicMillis, bool factoryResetHoldAllowed,
    const UiRenderGate* renderGate) {
    WorkspaceTouchTickResult result;
    if (!contactHeld) {
        // Releasing the hold target resets the long press (Issue #19).
        if (touchLoopAction(false, snapshot) ==
            TouchLoopAction::ReleaseFactoryResetHold) {
            releaseFactoryResetHold(application, monotonicMillis);
        }
        return result;
    }
    // The screen is built once here and reused for both targetAt() and
    // routePress() (when a fresh press fires), both from the current input.
    // Fault acknowledgement also requires a matching target in the last
    // successfully rendered key, since the snapshot can be newer.
    // Destroy its vector/string storage before a typed press can mutate owners.
    FermentationUiWorkspacePress press;
    const auto screenPageBefore = workspace.page();
    bool shouldDispatch = false;
    bool holdTick = false;
    bool holdTickRequired = false;
    {
        const auto screen = makeRepresentativeScreen(
            snapshot, workspace, textPacks, locale, std::nullopt, catalog,
            networkStatus, clock);
        result.pressedTarget = targetAt(screen, touchX, touchY);
        if (snapshot.factoryReset.stage == FactoryResetStage::Hold) {
            // The long press counts only while the contact is on the hold
            // slot of the factory reset page; any other contact releases it.
            const bool onHoldTarget =
                workspace.page() == FermentationUiPage::FactoryReset &&
                result.pressedTarget.has_value() &&
                result.pressedTarget->kind ==
                    device_platform::DeviceUiTargetKind::BottomSlot &&
                result.pressedTarget->slotIndex ==
                    kFermentationUiFactoryResetHoldSlot;
            holdTick = onHoldTarget && factoryResetHoldAllowed;
            holdTickRequired = true;
        }
        if (freshPressEdge && result.pressedTarget.has_value()) {
            // Same target and same press as routePress(screen, x, y); the
            // result is filled into `press` in place (no second Press).
            workspace.pressInto(snapshot, *result.pressedTarget, catalog,
                                press);
            shouldDispatch = true;
        }
    }
    if (shouldDispatch &&
        (screenPageBefore == FermentationUiPage::Service ||
         screenPageBefore == FermentationUiPage::SensorList ||
         screenPageBefore == FermentationUiPage::SensorEdit ||
         screenPageBefore == FermentationUiPage::SensorPreview ||
         // The offset keypad inside an open sensor edit.
         workspace.hasSensorCandidate() ||
         screenPageBefore == FermentationUiPage::Recovery ||
         (screenPageBefore == FermentationUiPage::FactoryReset &&
          snapshot.factoryReset.kind == FactoryResetKind::PinProtected))) {
        // Relevant operation in the protected area extends the local lease
        // (Issue #188 A), also while a PIN-protected factory reset is
        // confirmed (Issue #19 A); background updates never do.
        application.noteLocalServiceActivity();
    }
    if (holdTickRequired) {
        // Outside the screen scope: the tick may run the reset, which ends the
        // network and HTTP and must not run under any UI-local storage.
        application.updateFactoryResetHold(holdTick, monotonicMillis);
    }
    if (shouldDispatch) {
        result.dispatch = dispatchWorkspacePress(application, snapshot, press,
                                                 monotonicMillis, renderGate);
        if (press.programEdit.has_value()) {
            // The editor is only clean after the owner accepted the request.
            workspace.noteProgramEditOutcome(
                result.dispatch.commandResult.has_value() &&
                result.dispatch.commandResult->category ==
                    device_platform::DeviceUiCommandOutcomeCategory::Accepted);
        }
        if (press.setDeviceName.has_value()) {
            // The settings page shows a refused name change; an accepted one
            // replaces an earlier failure (the name itself arrives through the
            // presentation copy).
            workspace.noteDeviceNameOutcome(
                result.dispatch.commandResult.has_value() &&
                result.dispatch.commandResult->category ==
                    device_platform::DeviceUiCommandOutcomeCategory::Accepted);
        }
        if (press.verifyServicePin.has_value() &&
            result.dispatch.servicePinResult.has_value()) {
            workspace.noteServicePinOutcome(*result.dispatch.servicePinResult);
        }
        if (press.applySensorCommissioning.has_value() &&
            result.dispatch.commandResult.has_value()) {
            // The sensor list shows the verdict; the candidate is dropped
            // whatever it was.
            workspace.noteSensorCommissioningOutcome(
                *result.dispatch.commandResult);
        }
        if (press.setDisplayLanguage.has_value()) {
            // The language page shows a refused change; an accepted one
            // replaces an earlier failure.
            workspace.noteDisplayLanguageOutcome(
                result.dispatch.commandResult.has_value() &&
                result.dispatch.commandResult->category ==
                    device_platform::DeviceUiCommandOutcomeCategory::Accepted);
        }
    }
    return result;
}

}  // namespace fermentation::main_ui
