#include "fermentation_ui_text.hpp"

#include <array>
#include <string>
#include <utility>

namespace fermentation {

device_platform::TextKey fermentationTextKey(const char* value) {
    return {device_platform::TextNamespace{"fermentation"}, value};
}

device_platform::TextKey messageCodeTextKey(MessageCode code) {
    switch (code) {
        case MessageCode::ProductInsertionRequested:
            return fermentationTextKey("message-product-insertion-requested");
        case MessageCode::TargetReachTimeExceeded:
            return fermentationTextKey("message-target-reach-time-exceeded");
        case MessageCode::UserDecisionRequired:
            return fermentationTextKey("message-user-decision-required");
        case MessageCode::RunCompleted:
            return fermentationTextKey("message-run-completed");
        case MessageCode::RunAborted:
            return fermentationTextKey("message-run-aborted");
        case MessageCode::RecoveryPending:
            return fermentationTextKey("message-recovery-pending");
        case MessageCode::SafetyFault:
            return fermentationTextKey("message-safety-fault");
    }
    // An unknown code stays visible as its technical key instead of a guess.
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey messageClassTextKey(MessageClass messageClass) {
    switch (messageClass) {
        case MessageClass::Information:
            return fermentationTextKey("message-class-information");
        case MessageClass::ProcessWarning:
            return fermentationTextKey("message-class-process-warning");
        case MessageClass::Recovery:
            return fermentationTextKey("message-class-recovery");
        case MessageClass::DecisionRequired:
            return fermentationTextKey("message-class-decision-required");
        case MessageClass::SafetyFault:
            return fermentationTextKey("message-class-safety-fault");
    }
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey processStateTextKey(ProcessState state) {
    switch (state) {
        case ProcessState::Boot:
            return fermentationTextKey("process-state-boot");
        case ProcessState::SafeBoot:
            return fermentationTextKey("process-state-safe-boot");
        case ProcessState::Standby:
            return fermentationTextKey("process-state-standby");
        case ProcessState::Preheating:
            return fermentationTextKey("process-state-preheating");
        case ProcessState::WaitingForProduct:
            return fermentationTextKey("process-state-waiting-for-product");
        case ProcessState::ReachingTarget:
            return fermentationTextKey("process-state-reaching-target");
        case ProcessState::QualifyingTarget:
            return fermentationTextKey("process-state-qualifying-target");
        case ProcessState::Fermenting:
            return fermentationTextKey("process-state-fermenting");
        case ProcessState::Cooling:
            return fermentationTextKey("process-state-cooling");
        case ProcessState::CoolHolding:
            return fermentationTextKey("process-state-cool-holding");
        case ProcessState::ManualHolding:
            return fermentationTextKey("process-state-manual-holding");
        case ProcessState::Completed:
            return fermentationTextKey("process-state-completed");
        case ProcessState::RecoveryEvaluation:
            return fermentationTextKey("process-state-recovery-evaluation");
        case ProcessState::Fault:
            return fermentationTextKey("process-state-fault");
        case ProcessState::ServiceMode:
            return fermentationTextKey("process-state-service-mode");
    }
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey recoveryModeTextKey(RecoveryViewMode mode) {
    switch (mode) {
        case RecoveryViewMode::Normal:
            return fermentationTextKey("recovery-mode-normal");
        case RecoveryViewMode::WaitingForTrustedTime:
            return fermentationTextKey(
                "recovery-mode-waiting-for-trusted-time");
        case RecoveryViewMode::CurrentRunRecovered:
            return fermentationTextKey("recovery-mode-current-run-recovered");
        case RecoveryViewMode::FallbackSelectionRequired:
            return fermentationTextKey(
                "recovery-mode-fallback-selection-required");
        case RecoveryViewMode::RecoveryRejectedOrFailClosed:
            return fermentationTextKey("recovery-mode-rejected-or-fail-closed");
        case RecoveryViewMode::Completed:
            return fermentationTextKey("recovery-mode-completed");
        case RecoveryViewMode::Cooling:
            return fermentationTextKey("recovery-mode-cooling");
    }
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey sensorPreferenceTextKey(SensorPreference preference) {
    switch (preference) {
        case SensorPreference::ProductIfAvailableElseAir:
            return fermentationTextKey("sensor-pref-product-else-air");
        case SensorPreference::AirProductOptional:
            return fermentationTextKey("sensor-pref-air-product-optional");
        case SensorPreference::ProductRequired:
            return fermentationTextKey("sensor-pref-product-required");
        case SensorPreference::AirOnly:
            return fermentationTextKey("sensor-pref-air-only");
    }
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey runSensorModeTextKey(RunSensorMode mode) {
    switch (mode) {
        case RunSensorMode::Product:
            return fermentationTextKey("sensor-product");
        case RunSensorMode::Air:
            return fermentationTextKey("sensor-air");
    }
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey completionModeTextKey(CompletionMode mode) {
    switch (mode) {
        case CompletionMode::FinishWithoutCooling:
            return fermentationTextKey("completion-finish");
        case CompletionMode::CoolThenFinish:
            return fermentationTextKey("completion-cool-finish");
        case CompletionMode::CoolAndHoldForDuration:
            return fermentationTextKey("completion-cool-hold-duration");
        case CompletionMode::CoolAndHoldUntilManualStop:
            return fermentationTextKey("completion-cool-hold-manual");
    }
    return fermentationTextKey("message-unknown");
}

device_platform::TextKey temperatureRoleTextKey(
    FermentationTemperatureRole role) {
    switch (role) {
        case FermentationTemperatureRole::CabinetAir:
            return fermentationTextKey("temperature-cabinet-air");
        case FermentationTemperatureRole::Product:
            return fermentationTextKey("temperature-product");
        case FermentationTemperatureRole::Cooling:
            return fermentationTextKey("temperature-cooling");
    }
    return fermentationTextKey("message-unknown");
}

namespace {

const char* sensorQualityTextId(
    device_platform::SensorQuality quality) noexcept {
    switch (quality) {
        case device_platform::SensorQuality::Valid:
            return "quality-valid";
        case device_platform::SensorQuality::Stale:
            return "quality-stale";
        case device_platform::SensorQuality::Failed:
            return "quality-failed";
    }
    return "message-unknown";
}

}  // namespace

device_platform::TextKey sensorQualityTextKey(
    device_platform::SensorQuality quality) {
    return fermentationTextKey(sensorQualityTextId(quality));
}

const char* temperatureQualityTextId(const TemperatureView& view) noexcept {
    return view.basis == TemperatureValueBasis::RawUnqualified
               ? "quality-unqualified"
               : sensorQualityTextId(view.quality.quality);
}

device_platform::TextKey temperatureQualityTextKey(
    const TemperatureView& view) {
    return fermentationTextKey(temperatureQualityTextId(view));
}

device_platform::TextKey resetCauseTextKey(device_platform::ResetCause cause) {
    switch (cause) {
        case device_platform::ResetCause::Unknown:
            return fermentationTextKey("reset-cause-unknown");
        case device_platform::ResetCause::PowerOn:
            return fermentationTextKey("reset-cause-power-on");
        case device_platform::ResetCause::External:
            return fermentationTextKey("reset-cause-external");
        case device_platform::ResetCause::Software:
            return fermentationTextKey("reset-cause-software");
        case device_platform::ResetCause::Panic:
            return fermentationTextKey("reset-cause-panic");
        case device_platform::ResetCause::InterruptWatchdog:
            return fermentationTextKey("reset-cause-int-wdt");
        case device_platform::ResetCause::TaskWatchdog:
            return fermentationTextKey("reset-cause-task-wdt");
        case device_platform::ResetCause::Watchdog:
            return fermentationTextKey("reset-cause-wdt");
        case device_platform::ResetCause::DeepSleep:
            return fermentationTextKey("reset-cause-deep-sleep");
        case device_platform::ResetCause::Brownout:
            return fermentationTextKey("reset-cause-brownout");
        case device_platform::ResetCause::PowerGlitch:
            return fermentationTextKey("reset-cause-power-glitch");
        case device_platform::ResetCause::CpuLockup:
            return fermentationTextKey("reset-cause-cpu-lockup");
        case device_platform::ResetCause::Sdio:
        case device_platform::ResetCause::Usb:
        case device_platform::ResetCause::Jtag:
        case device_platform::ResetCause::Efuse:
        case device_platform::ResetCause::Other:
            return fermentationTextKey("reset-cause-other");
    }
    return fermentationTextKey("reset-cause-unknown");
}

device_platform::TextKey diagnosticRoleShortTextKey(
    FermentationTemperatureRole role) {
    switch (role) {
        case FermentationTemperatureRole::CabinetAir:
            return fermentationTextKey("role-short-cabinet-air");
        case FermentationTemperatureRole::Product:
            return fermentationTextKey("role-short-product");
        case FermentationTemperatureRole::Cooling:
            return fermentationTextKey("role-short-cooling");
    }
    return fermentationTextKey("reset-cause-unknown");
}

namespace {

// Immutable firmware texts: constexpr tables of string-literal views, so they
// stay in read-only flash and are never copied into the heap.
constexpr std::size_t kTextCount = 290U;
using device_platform::TextTranslation;

constexpr std::array<TextTranslation, kTextCount> kEnglishTexts{{
    {"standby", "Ready"},
    {"running", "Process running"},
    {"waiting", "Waiting"},
    {"completed", "Completed"},
    {"restricted", "Restricted"},
    {"recovery", "Recovery"},
    {"slot-recovery", "Recovery"},
    {"unavailable", "Unavailable"},
    {"start", "Start"},
    {"preheat", "Preheat"},
    {"programs", "Recipes"},
    {"status", "Status"},
    {"service", "Service"},
    {"stop", "Stop"},
    {"details", "Details"},
    {"continue", "Continue"},
    {"ok", "OK"},
    {"cool-now", "Cool now"},
    {"back", "Back"},
    {"home", "Home"},
    {"up", "Up"},
    {"down", "Down"},
    {"confirm", "Confirm"},
    {"cancel", "Cancel"},
    {"service-locked", "Service unavailable"},
    {"service-home-locked", "Service off"},
    {"resume-fallback", "Resume fallback"},
    {"manual", "Manual"},
    {"manual-holding", "Manual holding"},
    {"manual-timed", "Manual timed"},
    {"technical", "Technical"},
    {"messages", "Messages"},
    {"message-detail", "Message detail"},
    {"diagnostics", "Diagnostics"},
    {"pin", "PIN"},
    {"language", "Language"},
    {"network", "WLAN"},
    {"clock", "Clock"},
    {"program-actions", "Recipe actions"},
    {"program-edit", "Edit recipe"},
    {"edit", "Edit"},
    {"copy", "Copy"},
    {"new", "New"},
    {"reset", "Reset"},
    {"delete", "Delete"},
    {"uninstall", "Uninstall"},
    {"save", "Save"},
    {"stop-turn-off", "Stop and turn off"},
    {"stop-and-cool", "Stop and cool"},
    {"acknowledge", "Acknowl-edge"},
    {"mute", "Mute"},
    {"fault-reset", "Reset fault"},
    {"program-not-installed", "Program not installed"},
    {"program-disabled", "Program disabled"},
    {"program-invalid", "Program invalid"},
    {"factory-reset-required", "Restore only via factory reset"},
    {"network-ap-only", "AP only"},
    {"network-home-wifi", "Home WiFi"},
    {"network-reconfigure", "WiFi setup"},
    {"network-current", "Current mode"},
    {"network-mode-required", "Select mode"},
    {"network-browser-setup", "Credentials: local browser setup"},
    {"network-ssid", "SSID: "},
    {"network-password", "Password: "},
    {"network-access-unavailable", "Access data unavailable"},
    {"network-ip-unavailable", "unavailable"},
    {"clock-trusted", "Time trusted"},
    {"clock-not-trusted", "Time not trusted"},
    {"web-access", "Web access"},
    {"web-access-open", "Web setup"},
    {"web-access-window-open", "Web setup allowed (10 min)"},
    {"web-access-closed", "Web setup not allowed yet"},
    {"web-access-unavailable", "Web setup not available"},
    {"message-product-insertion-requested", "Insert product"},
    {"message-target-reach-time-exceeded", "Target time exceeded"},
    {"message-user-decision-required", "Decision required"},
    {"message-run-completed", "Run completed"},
    {"message-run-aborted", "Run aborted"},
    {"message-recovery-pending", "Recovery pending"},
    {"message-safety-fault", "Safety fault"},
    {"message-class-information", "Information"},
    {"message-class-process-warning", "Process warning"},
    {"message-class-recovery", "Recovery"},
    {"message-class-decision-required", "Decision required"},
    {"message-class-safety-fault", "Safety fault"},
    {"message-acknowledged", "Acknowledged"},
    {"fault-acknowledge", "Acknowledge"},
    {"fault-active", "Active"},
    {"fault-safety-sensor", "Safety sensor missing"},
    {"fault-request-watchdog", "Request watchdog"},
    {"message-muted", "Muted"},
    {"language-de", "Deutsch"},
    {"language-en", "English"},
    {"language-es", "Espanol"},
    {"language-change-failed", "Language not changed"},
    {"recovery-time-correction-unavailable",
     "Time correction: not available (R1)"},
    {"messages-empty", "No messages"},
    {"label-target", "Target: "},
    {"label-duration", "Duration: "},
    {"label-remaining", "Remaining: "},
    {"label-preheat", "Preheat: "},
    {"label-sensor", "Sensor: "},
    {"label-completion", "End: "},
    {"label-fault-code", "Fault code: "},
    {"value-on", "On"},
    {"value-off", "Off"},
    {"sensor-air", "Air"},
    {"sensor-product", "Product"},
    {"sensor-pref-product-else-air", "Product, else air"},
    {"sensor-pref-air-product-optional", "Air, product optional"},
    {"sensor-pref-product-required", "Product required"},
    {"sensor-pref-air-only", "Air only"},
    {"completion-finish", "Finish"},
    {"completion-cool-finish", "Cool, finish"},
    {"completion-cool-hold-duration", "Cool, hold (time)"},
    {"completion-cool-hold-manual", "Cool, hold to stop"},
    {"process-state-boot", "Starting"},
    {"process-state-safe-boot", "Safe boot"},
    {"process-state-standby", "Standby"},
    {"process-state-preheating", "Preheating"},
    {"process-state-waiting-for-product", "Waiting for product"},
    {"process-state-reaching-target", "Reaching target"},
    {"process-state-qualifying-target", "Qualifying target"},
    {"process-state-fermenting", "Fermenting"},
    {"process-state-cooling", "Cooling"},
    {"process-state-cool-holding", "Cool holding"},
    {"process-state-manual-holding", "Manual holding"},
    {"process-state-completed", "Completed"},
    {"process-state-recovery-evaluation", "Recovery evaluation"},
    {"process-state-fault", "Fault"},
    {"process-state-service-mode", "Service mode"},
    {"temperature-cabinet-air", "Cabinet air"},
    {"temperature-product", "Product"},
    {"temperature-cooling", "Cooling"},
    {"home-role-cabinet", "Cabinet"},
    {"home-heatsink", "Heatsink"},
    {"quality-valid", "valid"},
    {"quality-stale", "stale"},
    {"quality-failed", "failed"},
    {"quality-unqualified", "raw"},
    {"label-cooling", "Cooling: "},
    {"label-hold", "Hold: "},
    {"field-target", "Target temp."},
    {"field-duration", "Duration"},
    {"field-cooling", "Cooling target"},
    {"field-hold", "Hold time"},
    {"backspace", "Del"},
    {"clear", "Clear"},
    {"start-values-invalid", "Start values invalid"},
    {"manual-parameters-not-released", "Run parameters not released"},
    {"settings", "Settings"},
    {"settings-page", "Settings"},
    {"settings-time-zone", "Time / zone"},
    {"device-name", "Device name"},
    {"device-name-locked-run", "locked during run"},
    {"device-name-change-failed", "Name not changed"},
    {"service-protected", "Service (PIN)"},
    {"program-name", "Name"},
    {"program-notes", "Note"},
    {"space", "Space"},
    {"kbd-lower", "abc"},
    {"kbd-upper", "ABC"},
    {"kbd-digits", "123"},
    {"kbd-symbols", "#+="},
    {"pf-name", "Name: "},
    {"pf-notes", "Note: "},
    {"pf-wait", "Product wait: "},
    {"pf-failure", "Probe fail: "},
    {"pf-delay", "Fallback in: "},
    {"pf-return", "Return: "},
    {"pf-reach", "Reach time: "},
    {"pt-wait", "Product wait"},
    {"pt-delay", "Fallback delay"},
    {"pt-reach", "Reach time"},
    {"policy-fallback", "Air after timeout"},
    {"policy-wait", "Wait for user"},
    {"policy-stop", "Stop safely"},
    {"return-air", "Stay on air"},
    {"return-manual", "Manual return"},
    {"return-auto", "Auto return"},
    {"discard", "Discard"},
    {"status-ready", "Application ready"},
    {"status-not-ready", "Application not ready"},
    {"recovery-mode-normal", "No recovery pending"},
    {"recovery-mode-waiting-for-trusted-time", "Waiting for trusted time"},
    {"recovery-mode-current-run-recovered", "Current run recovered"},
    {"recovery-mode-fallback-selection-required",
     "Fallback selection required"},
    {"recovery-mode-rejected-or-fail-closed",
     "Recovery rejected (fail-closed)"},
    {"recovery-mode-completed", "Run completed"},
    {"recovery-mode-cooling", "Cooling after recovery"},
    {"factory-reset", "Factory reset"},
    {"forgot-pin", "PIN forgotten?"},
    {"pin-enter", "Enter 4-digit PIN"},
    {"pin-wrong", "Wrong PIN"},
    {"pin-locked", "Too many attempts, wait"},
    {"pin-not-provisioned", "Set up PIN via web access"},
    {"pin-unavailable", "PIN check unavailable"},
    {"service-locked-state", "Service only in standby"},
    {"sign-out", "Sign out"},
    {"factory-reset-hold", "Hold"},
    {"factory-reset-unavailable", "Reset not available"},
    {"factory-reset-warning", "All data will be erased!"},
    {"factory-reset-warning-2", "Programs, settings, WLAN, PIN."},
    {"factory-reset-confirm", "Really erase everything?"},
    {"factory-reset-hold-prompt", "Hold the button to confirm"},
    {"factory-reset-running", "Resetting..."},
    {"factory-reset-done", "Factory reset done."},
    {"factory-reset-network-failed", "Network not ended safely."},
    {"factory-reset-power-cycle", "Switch the device off and on."},
    {"factory-reset-handoff", "Reset done, run storage unavailable."},
    {"factory-reset-failed", "Reset failed, nothing changed."},
    {"factory-reset-rejected", "Not allowed right now."},
    {"label-reset-cause", "Reset cause: "},
    {"label-state", "State: "},
    {"value-none", "none"},
    {"role-short-cabinet-air", "Air"},
    {"role-short-product", "Prod"},
    {"role-short-cooling", "Cool"},
    {"reset-cause-unknown", "unknown"},
    {"reset-cause-power-on", "Power on"},
    {"reset-cause-external", "External"},
    {"reset-cause-software", "Software"},
    {"reset-cause-panic", "Panic"},
    {"reset-cause-int-wdt", "Int. watchdog"},
    {"reset-cause-task-wdt", "Task watchdog"},
    {"reset-cause-wdt", "Watchdog"},
    {"reset-cause-deep-sleep", "Deep sleep"},
    {"reset-cause-brownout", "Brownout"},
    {"reset-cause-power-glitch", "Power glitch"},
    {"reset-cause-cpu-lockup", "CPU lockup"},
    {"reset-cause-other", "Other"},
    {"value-raw", "R"},
    {"value-corrected", "C"},
    {"value-filtered", "F"},
    {"sensors", "Sensors"},
    {"sensor-edit", "Edit sensor"},
    {"sensor-preview", "Preview"},
    {"preview", "Preview"},
    {"sensor-offset", "Offset"},
    {"sensor-add-product", "+ Add product probe"},
    {"sensor-state-unreadable", "configuration unreadable"},
    {"sensor-state-invalid", "stored record invalid"},
    {"sensor-state-not-configured", "not assigned"},
    {"sensor-state-enum-unavailable", "bus not enumerated yet"},
    {"sensor-state-bus-unreachable", "bus not reachable"},
    {"sensor-state-not-connected", "not connected"},
    {"sensor-state-conflict", "bus conflict / too many devices"},
    {"sensor-state-not-detected", "ROM not detected on bus"},
    {"sensor-state-detected", "ROM detected on bus"},
    {"sensor-stored", "Stored: "},
    {"sensor-used", "Used: "},
    {"sensor-used-none", "no sample yet"},
    {"sensor-used-differs", "differs - effective after restart"},
    {"sensor-rom-none", "no ROM"},
    {"sensor-hint", "offset effect unproven; not qualified"},
    {"sensor-hint-restart", "ROM change effective after restart"},
    {"sensor-unassigned", "detected, unassigned: "},
    {"sensor-add-hint", "edit: choose a detected ROM"},
    {"sensor-blocked-unreadable", "Sensor data not readable"},
    {"sensor-blocked-record", "Record cannot be edited here"},
    {"sensor-blocked-write", "Sensor writing not released"},
    {"sensor-blocked-run", "Locked: a run is active"},
    {"sensor-result-applied", "Saved. Effective after restart"},
    {"sensor-result-nochange", "No change"},
    {"sensor-result-invalid", "Rejected: invalid values"},
    {"sensor-result-changed", "Rejected: configuration changed"},
    {"sensor-result-run", "Rejected: a run is active"},
    {"sensor-result-locked", "Rejected: service locked"},
    {"sensor-result-session", "Rejected: session changed"},
    {"sensor-result-write", "Rejected: writing not released"},
    {"sensor-result-failed", "Not saved: storage error"},
    {"sensor-result-discarded", "Edit dropped (session or state)"},
    {"sensor-edit-rom", "ROM: "},
    {"sensor-edit-remove", "Remove product probe"},
    {"sensor-edit-no-choice", "no detected ROM selectable"},
    {"sensor-offset-reset", "new ROM: offset starts at 0"},
    {"sensor-change-rom", "ROM changed"},
    {"sensor-change-offset", "Offset changed"},
    {"sensor-change-added", "Probe added"},
    {"sensor-change-removed", "Probe removed"},
    {"sensor-assigned", "assigned"},
    {"sensor-bus", "Bus: "},
    {"sensor-bus-observed", "observed, nothing assigned to compare"},
    {"sensor-product-bus", "Product probes (bus)"},
    {"sensor-detected-unassigned", "Detected, unassigned"},
    {"sensor-bus-fixed", "fixed-ROM bus"},
    {"sensor-bus-single", "single bus"},
    {"sensor-detected-hint", "choose it when editing a role"},
    {"sensor-result-observed", "Rejected: ROM not observed on its bus"},
    {"sensor-result-delta", "Rejected: change not permitted"},
}};

constexpr std::array<TextTranslation, kTextCount> kGermanTexts{{
    {"standby", "Bereit"},
    {"running", "Prozess laeuft"},
    {"waiting", "Wartet"},
    {"completed", "Abgeschlossen"},
    {"restricted", "Eingeschraenkt"},
    {"recovery", "Wiederherstellung"},
    {"slot-recovery", "Wieder-herstellung"},
    {"unavailable", "Nicht verfuegbar"},
    {"start", "Start"},
    {"preheat", "Vorheizen"},
    {"programs", "Rezepte"},
    {"status", "Status"},
    {"service", "Service"},
    {"stop", "Stop"},
    {"details", "Details"},
    {"continue", "Weiter"},
    {"ok", "OK"},
    {"cool-now", "Jetzt kuehlen"},
    {"back", "Zurueck"},
    {"home", "Home"},
    {"up", "Auf"},
    {"down", "Ab"},
    {"confirm", "Bestaetigen"},
    {"cancel", "Abbrechen"},
    {"service-locked", "Service gesperrt"},
    {"service-home-locked", "Service aus"},
    {"resume-fallback", "Fallback fortsetzen"},
    {"manual", "Manuell"},
    {"manual-holding", "Manuelles Halten"},
    {"manual-timed", "Manueller Zeitlauf"},
    {"technical", "Technik"},
    {"messages", "Meldungen"},
    {"message-detail", "Meldungsdetail"},
    {"diagnostics", "Diagnose"},
    {"pin", "PIN"},
    {"language", "Sprache"},
    {"network", "WLAN"},
    {"clock", "Uhrzeit"},
    {"program-actions", "Rezeptaktionen"},
    {"program-edit", "Rezept bearbeiten"},
    {"edit", "Bearbeiten"},
    {"copy", "Kopieren"},
    {"new", "Neu"},
    {"reset", "Reset"},
    {"delete", "Loeschen"},
    {"uninstall", "Deinstallieren"},
    {"save", "Speichern"},
    {"stop-turn-off", "Stop und ausschalten"},
    {"stop-and-cool", "Stop und kuehlen"},
    {"acknowledge", "Quittieren"},
    {"mute", "Stumm-schalten"},
    {"fault-reset", "Fehlerreset"},
    {"program-not-installed", "Programm nicht installiert"},
    {"program-disabled", "Programm deaktiviert"},
    {"program-invalid", "Programm ungueltig"},
    {"factory-reset-required", "Wiederherstellung nur durch Werksreset"},
    {"network-ap-only", "Nur AP"},
    {"network-home-wifi", "Heimnetz"},
    {"network-reconfigure", "Setup"},
    {"network-current", "Aktueller Modus"},
    {"network-mode-required", "Modus waehlen"},
    {"network-browser-setup", "Zugangsdaten: lokales Browser-Setup"},
    {"network-ssid", "SSID: "},
    {"network-password", "Passwort: "},
    {"network-access-unavailable", "Zugangsdaten nicht verfuegbar"},
    {"network-ip-unavailable", "nicht verfuegbar"},
    {"clock-trusted", "Zeit vertrauenswuerdig"},
    {"clock-not-trusted", "Zeit nicht vertrauenswuerdig"},
    {"web-access", "Webzugang"},
    {"web-access-open", "Web-Setup"},
    {"web-access-window-open", "Web-Setup frei (10 Min)"},
    {"web-access-closed", "Web-Setup nicht freigegeben"},
    {"web-access-unavailable", "Web-Setup nicht verfuegbar"},
    {"message-product-insertion-requested", "Produkt einlegen"},
    {"message-target-reach-time-exceeded", "Zielzeit ueberschritten"},
    {"message-user-decision-required", "Entscheidung noetig"},
    {"message-run-completed", "Lauf abgeschlossen"},
    {"message-run-aborted", "Lauf abgebrochen"},
    {"message-recovery-pending", "Wiederanlauf offen"},
    {"message-safety-fault", "Sicherheitsfehler"},
    {"message-class-information", "Information"},
    {"message-class-process-warning", "Prozesswarnung"},
    {"message-class-recovery", "Wiederanlauf"},
    {"message-class-decision-required", "Entscheidung noetig"},
    {"message-class-safety-fault", "Sicherheitsfehler"},
    {"message-acknowledged", "Quittiert"},
    {"fault-acknowledge", "Quittieren"},
    {"fault-active", "Aktiv"},
    {"fault-safety-sensor", "Sicherheitssensor fehlt"},
    {"fault-request-watchdog", "Aktor-Watchdog"},
    {"message-muted", "Stumm"},
    {"language-de", "Deutsch"},
    {"language-en", "English"},
    {"language-es", "Espanol"},
    {"language-change-failed", "Sprache nicht geaendert"},
    {"recovery-time-correction-unavailable",
     "Zeitkorrektur: nicht verfuegbar (R1)"},
    {"messages-empty", "Keine Meldungen"},
    {"label-target", "Ziel: "},
    {"label-duration", "Dauer: "},
    {"label-remaining", "Rest: "},
    {"label-preheat", "Vorheizen: "},
    {"label-sensor", "Sensor: "},
    {"label-completion", "Abschluss: "},
    {"label-fault-code", "Fehlercode: "},
    {"value-on", "Ein"},
    {"value-off", "Aus"},
    {"sensor-air", "Luft"},
    {"sensor-product", "Produkt"},
    {"sensor-pref-product-else-air", "Produkt, sonst Luft"},
    {"sensor-pref-air-product-optional", "Luft, Produkt optional"},
    {"sensor-pref-product-required", "Produkt erforderlich"},
    {"sensor-pref-air-only", "Nur Luft"},
    {"completion-finish", "Beenden"},
    {"completion-cool-finish", "Kuehlen, beenden"},
    {"completion-cool-hold-duration", "Kuehlen, Zeit halten"},
    {"completion-cool-hold-manual", "Kuehlen, bis Stop"},
    {"process-state-boot", "Startet"},
    {"process-state-safe-boot", "Sicherer Start"},
    {"process-state-standby", "Bereit"},
    {"process-state-preheating", "Vorheizen"},
    {"process-state-waiting-for-product", "Warten auf Produkt"},
    {"process-state-reaching-target", "Ziel wird erreicht"},
    {"process-state-qualifying-target", "Ziel wird abgesichert"},
    {"process-state-fermenting", "Gaerung"},
    {"process-state-cooling", "Kuehlen"},
    {"process-state-cool-holding", "Kuehl halten"},
    {"process-state-manual-holding", "Manuelles Halten"},
    {"process-state-completed", "Abgeschlossen"},
    {"process-state-recovery-evaluation", "Wiederanlauf-Pruefung"},
    {"process-state-fault", "Stoerung"},
    {"process-state-service-mode", "Servicemodus"},
    {"temperature-cabinet-air", "Schrankluft"},
    {"temperature-product", "Produkt"},
    {"temperature-cooling", "Kuehlung"},
    {"home-role-cabinet", "Schrank"},
    {"home-heatsink", "Kuehlkoerper"},
    {"quality-valid", "gueltig"},
    {"quality-stale", "veraltet"},
    {"quality-failed", "Fehler"},
    {"quality-unqualified", "roh"},
    {"label-cooling", "Kuehlziel: "},
    {"label-hold", "Halten: "},
    {"field-target", "Zieltemp."},
    {"field-duration", "Dauer"},
    {"field-cooling", "Kuehlziel"},
    {"field-hold", "Haltedauer"},
    {"backspace", "Entf"},
    {"clear", "Leeren"},
    {"start-values-invalid", "Startwerte ungueltig"},
    {"manual-parameters-not-released", "Laufparameter nicht freigegeben"},
    {"settings", "Einstell."},
    {"settings-page", "Einstellungen"},
    {"settings-time-zone", "Zeit / Zeitzone"},
    {"device-name", "Geraetename"},
    {"device-name-locked-run", "gesperrt im Lauf"},
    {"device-name-change-failed", "Name nicht geaendert"},
    {"service-protected", "Service (PIN)"},
    {"program-name", "Name"},
    {"program-notes", "Notiz"},
    {"space", "Leer"},
    {"kbd-lower", "abc"},
    {"kbd-upper", "ABC"},
    {"kbd-digits", "123"},
    {"kbd-symbols", "#+="},
    {"pf-name", "Name: "},
    {"pf-notes", "Notiz: "},
    {"pf-wait", "Produktwarten: "},
    {"pf-failure", "Fuehlerausfall: "},
    {"pf-delay", "Fallback nach: "},
    {"pf-return", "Rueckkehr: "},
    {"pf-reach", "Zielzeit: "},
    {"pt-wait", "Produktwarten"},
    {"pt-delay", "Fallback-Zeit"},
    {"pt-reach", "Zielzeit"},
    {"policy-fallback", "Luft nach Zeit"},
    {"policy-wait", "Auf Nutzer warten"},
    {"policy-stop", "Sicher stoppen"},
    {"return-air", "Bei Luft bleiben"},
    {"return-manual", "Manuell zurueck"},
    {"return-auto", "Automatisch zurueck"},
    {"discard", "Verwerfen"},
    {"status-ready", "Anwendung bereit"},
    {"status-not-ready", "Anwendung nicht bereit"},
    {"recovery-mode-normal", "Kein Wiederanlauf offen"},
    {"recovery-mode-waiting-for-trusted-time",
     "Warten auf vertrauenswuerdige Zeit"},
    {"recovery-mode-current-run-recovered", "Aktueller Lauf wiederhergestellt"},
    {"recovery-mode-fallback-selection-required", "Fallback-Auswahl noetig"},
    {"recovery-mode-rejected-or-fail-closed",
     "Wiederanlauf abgelehnt (fail-closed)"},
    {"recovery-mode-completed", "Lauf abgeschlossen"},
    {"recovery-mode-cooling", "Kuehlen nach Wiederanlauf"},
    {"factory-reset", "Werksreset"},
    {"forgot-pin", "PIN vergessen?"},
    {"pin-enter", "4-stellige PIN eingeben"},
    {"pin-wrong", "Falsche PIN"},
    {"pin-locked", "Zu viele Versuche, warten"},
    {"pin-not-provisioned", "PIN ueber Webzugang einrichten"},
    {"pin-unavailable", "PIN-Pruefung nicht verfuegbar"},
    {"service-locked-state", "Service nur im Standby"},
    {"sign-out", "Abmelden"},
    {"factory-reset-hold", "Halten"},
    {"factory-reset-unavailable", "Reset nicht verfuegbar"},
    {"factory-reset-warning", "Alle Daten gehen verloren!"},
    {"factory-reset-warning-2", "Programme, Einstellungen, WLAN, PIN."},
    {"factory-reset-confirm", "Wirklich alles loeschen?"},
    {"factory-reset-hold-prompt", "Zum Bestaetigen Taste halten"},
    {"factory-reset-running", "Setze zurueck..."},
    {"factory-reset-done", "Werksreset durchgefuehrt."},
    {"factory-reset-network-failed", "Netzwerk nicht sicher beendet."},
    {"factory-reset-power-cycle", "Geraet aus- und wieder einschalten."},
    {"factory-reset-handoff", "Reset fertig, Laufspeicher fehlt."},
    {"factory-reset-failed", "Reset fehlgeschlagen, nichts geaendert."},
    {"factory-reset-rejected", "Jetzt nicht erlaubt."},
    {"label-reset-cause", "Resetursache: "},
    {"label-state", "Zustand: "},
    {"value-none", "keiner"},
    {"role-short-cabinet-air", "Luft"},
    {"role-short-product", "Prod"},
    {"role-short-cooling", "Kuehl"},
    {"reset-cause-unknown", "unbekannt"},
    {"reset-cause-power-on", "Einschalten"},
    {"reset-cause-external", "Extern"},
    {"reset-cause-software", "Software"},
    {"reset-cause-panic", "Panic"},
    {"reset-cause-int-wdt", "Int.-Watchdog"},
    {"reset-cause-task-wdt", "Task-Watchdog"},
    {"reset-cause-wdt", "Watchdog"},
    {"reset-cause-deep-sleep", "Tiefschlaf"},
    {"reset-cause-brownout", "Unterspannung"},
    {"reset-cause-power-glitch", "Spannungsstoerung"},
    {"reset-cause-cpu-lockup", "CPU-Blockade"},
    {"reset-cause-other", "Andere"},
    {"value-raw", "R"},
    {"value-corrected", "K"},
    {"value-filtered", "F"},
    {"sensors", "Sensoren"},
    {"sensor-edit", "Sensor bearbeiten"},
    {"sensor-preview", "Vorschau"},
    {"preview", "Vorschau"},
    {"sensor-offset", "Offset"},
    {"sensor-add-product", "+ Produktfuehler zufuegen"},
    {"sensor-state-unreadable", "Konfiguration nicht lesbar"},
    {"sensor-state-invalid", "Datensatz ungueltig"},
    {"sensor-state-not-configured", "nicht zugeordnet"},
    {"sensor-state-enum-unavailable", "Bus noch nicht erfasst"},
    {"sensor-state-bus-unreachable", "Bus nicht erreichbar"},
    {"sensor-state-not-connected", "nicht angeschlossen"},
    {"sensor-state-conflict", "Buskonflikt / zu viele ROMs"},
    {"sensor-state-not-detected", "ROM nicht am Bus erkannt"},
    {"sensor-state-detected", "ROM am Bus erkannt"},
    {"sensor-stored", "Gespeichert: "},
    {"sensor-used", "Verwendet: "},
    {"sensor-used-none", "noch keine Probe"},
    {"sensor-used-differs", "weicht ab - wirkt nach Neustart"},
    {"sensor-rom-none", "kein ROM"},
    {"sensor-hint", "Offset: Wirkung nicht belegt; unqualifiziert"},
    {"sensor-hint-restart", "ROM-Aenderung wirkt nach Neustart"},
    {"sensor-unassigned", "erkannt, nicht zugeordnet: "},
    {"sensor-add-hint", "Bearbeiten: erkanntes ROM waehlen"},
    {"sensor-blocked-unreadable", "Sensordaten nicht lesbar"},
    {"sensor-blocked-record", "Datensatz hier nicht bearbeitbar"},
    {"sensor-blocked-write", "Sensorschreiben nicht freigegeben"},
    {"sensor-blocked-run", "Gesperrt: Lauf aktiv"},
    {"sensor-result-applied", "Gespeichert. Wirkt nach Neustart"},
    {"sensor-result-nochange", "Keine Aenderung"},
    {"sensor-result-invalid", "Abgelehnt: ungueltige Werte"},
    {"sensor-result-changed", "Abgelehnt: Konfiguration geaendert"},
    {"sensor-result-run", "Abgelehnt: Lauf aktiv"},
    {"sensor-result-locked", "Abgelehnt: Service gesperrt"},
    {"sensor-result-session", "Abgelehnt: Sitzung gewechselt"},
    {"sensor-result-write", "Abgelehnt: Schreiben nicht freigegeben"},
    {"sensor-result-failed", "Nicht gespeichert: Speicherfehler"},
    {"sensor-result-discarded", "Bearbeitung verworfen (Sitzung/Zustand)"},
    {"sensor-edit-rom", "ROM: "},
    {"sensor-edit-remove", "Produktfuehler entfernen"},
    {"sensor-edit-no-choice", "kein erkanntes ROM waehlbar"},
    {"sensor-offset-reset", "neues ROM: Offset startet bei 0"},
    {"sensor-change-rom", "ROM geaendert"},
    {"sensor-change-offset", "Offset geaendert"},
    {"sensor-change-added", "Fuehler hinzugefuegt"},
    {"sensor-change-removed", "Fuehler entfernt"},
    {"sensor-assigned", "zugeordnet"},
    {"sensor-bus", "Bus: "},
    {"sensor-bus-observed", "beobachtet, keine Zuordnung zum Vergleich"},
    {"sensor-product-bus", "Produktfuehler (Bus)"},
    {"sensor-detected-unassigned", "Erkannt, nicht zugeordnet"},
    {"sensor-bus-fixed", "Bus der festen ROMs"},
    {"sensor-bus-single", "Einzelbus"},
    {"sensor-detected-hint", "beim Bearbeiten einer Rolle waehlbar"},
    {"sensor-result-observed", "Abgelehnt: ROM am Bus nicht beobachtet"},
    {"sensor-result-delta", "Abgelehnt: Aenderung nicht zulaessig"},
}};

constexpr std::array<TextTranslation, kTextCount> kSpanishTexts{{
    {"standby", "Listo"},
    {"running", "Proceso en curso"},
    {"waiting", "Espera"},
    {"completed", "Completado"},
    {"restricted", "Restringido"},
    {"recovery", "Recuperacion"},
    {"slot-recovery", "Recupe-racion"},
    {"unavailable", "No disponible"},
    {"start", "Iniciar"},
    {"preheat", "Precalentar"},
    {"programs", "Recetas"},
    {"status", "Estado"},
    {"service", "Servicio"},
    {"stop", "Detener"},
    {"details", "Detalles"},
    {"continue", "Continuar"},
    {"ok", "OK"},
    {"cool-now", "Enfriar ahora"},
    {"back", "Atras"},
    {"home", "Inicio"},
    {"up", "Arriba"},
    {"down", "Abajo"},
    {"confirm", "Confirmar"},
    {"cancel", "Cancelar"},
    {"service-locked", "Servicio bloqueado"},
    {"service-home-locked", "Servicio off"},
    {"resume-fallback", "Reanudar respaldo"},
    {"manual", "Manual"},
    {"manual-holding", "Mantener manual"},
    {"manual-timed", "Tiempo manual"},
    {"technical", "Tecnico"},
    {"messages", "Mensajes"},
    {"message-detail", "Detalle del mensaje"},
    {"diagnostics", "Diagnostico"},
    {"pin", "PIN"},
    {"language", "Idioma"},
    {"network", "WLAN"},
    {"clock", "Hora"},
    {"program-actions", "Acciones de recetas"},
    {"program-edit", "Editar receta"},
    {"edit", "Editar"},
    {"copy", "Copiar"},
    {"new", "Nuevo"},
    {"reset", "Restablecer"},
    {"delete", "Eliminar"},
    {"uninstall", "Desinstalar"},
    {"save", "Guardar"},
    {"stop-turn-off", "Detener y apagar"},
    {"stop-and-cool", "Detener y enfriar"},
    {"acknowledge", "Enterado"},
    {"mute", "Silenciar"},
    {"fault-reset", "Restablecer fallo"},
    {"program-not-installed", "Programa no instalado"},
    {"program-disabled", "Programa desactivado"},
    {"program-invalid", "Programa no valido"},
    {"factory-reset-required",
     "Restaurar solo mediante restablecimiento de fabrica"},
    {"network-ap-only", "Solo AP"},
    {"network-home-wifi", "WiFi casa"},
    {"network-reconfigure", "Ajustes"},
    {"network-current", "Modo actual"},
    {"network-mode-required", "Elegir modo"},
    {"network-browser-setup", "Credenciales: configuracion local en navegador"},
    {"network-ssid", "SSID: "},
    {"network-password", "Clave: "},
    {"network-access-unavailable", "Datos de acceso no disponibles"},
    {"network-ip-unavailable", "no disponible"},
    {"clock-trusted", "Hora fiable"},
    {"clock-not-trusted", "Hora no fiable"},
    {"web-access", "Acceso web"},
    {"web-access-open", "Config. web"},
    {"web-access-window-open", "Config. web permitida (10 min)"},
    {"web-access-closed", "Config. web no permitida"},
    {"web-access-unavailable", "Config. web no disponible"},
    {"message-product-insertion-requested", "Insertar producto"},
    {"message-target-reach-time-exceeded", "Tiempo objetivo excedido"},
    {"message-user-decision-required", "Decision necesaria"},
    {"message-run-completed", "Proceso completado"},
    {"message-run-aborted", "Proceso cancelado"},
    {"message-recovery-pending", "Recuperacion pendiente"},
    {"message-safety-fault", "Fallo de seguridad"},
    {"message-class-information", "Informacion"},
    {"message-class-process-warning", "Aviso de proceso"},
    {"message-class-recovery", "Recuperacion"},
    {"message-class-decision-required", "Decision necesaria"},
    {"message-class-safety-fault", "Fallo de seguridad"},
    {"message-acknowledged", "Confirmado"},
    {"fault-acknowledge", "Confirmar"},
    {"fault-active", "Activo"},
    {"fault-safety-sensor", "Sensor no disponible"},
    {"fault-request-watchdog", "Watchdog de control"},
    {"message-muted", "Silenciado"},
    {"language-de", "Deutsch"},
    {"language-en", "English"},
    {"language-es", "Espanol"},
    {"language-change-failed", "Idioma no cambiado"},
    {"recovery-time-correction-unavailable",
     "Correccion de hora: no disponible (R1)"},
    {"messages-empty", "Sin mensajes"},
    {"label-target", "Objetivo: "},
    {"label-duration", "Duracion: "},
    {"label-remaining", "Restante: "},
    {"label-preheat", "Precalentar: "},
    {"label-sensor", "Sensor: "},
    {"label-completion", "Final: "},
    {"label-fault-code", "Codigo de fallo: "},
    {"value-on", "Si"},
    {"value-off", "No"},
    {"sensor-air", "Aire"},
    {"sensor-product", "Producto"},
    {"sensor-pref-product-else-air", "Producto, si no aire"},
    {"sensor-pref-air-product-optional", "Aire, producto opcional"},
    {"sensor-pref-product-required", "Producto obligatorio"},
    {"sensor-pref-air-only", "Solo aire"},
    {"completion-finish", "Terminar"},
    {"completion-cool-finish", "Enfriar, terminar"},
    {"completion-cool-hold-duration", "Enfriar, mantener"},
    {"completion-cool-hold-manual", "Enfriar, hasta parar"},
    {"process-state-boot", "Iniciando"},
    {"process-state-safe-boot", "Inicio seguro"},
    {"process-state-standby", "Listo"},
    {"process-state-preheating", "Precalentando"},
    {"process-state-waiting-for-product", "Esperando producto"},
    {"process-state-reaching-target", "Alcanzando objetivo"},
    {"process-state-qualifying-target", "Validando objetivo"},
    {"process-state-fermenting", "Fermentando"},
    {"process-state-cooling", "Enfriando"},
    {"process-state-cool-holding", "Manteniendo frio"},
    {"process-state-manual-holding", "Mantenimiento manual"},
    {"process-state-completed", "Completado"},
    {"process-state-recovery-evaluation", "Evaluando recuperacion"},
    {"process-state-fault", "Fallo"},
    {"process-state-service-mode", "Modo de servicio"},
    {"temperature-cabinet-air", "Aire del armario"},
    {"temperature-product", "Producto"},
    {"temperature-cooling", "Enfriamiento"},
    {"home-role-cabinet", "Armario"},
    {"home-heatsink", "Disipador"},
    {"quality-valid", "valido"},
    {"quality-stale", "obsoleto"},
    {"quality-failed", "fallo"},
    {"quality-unqualified", "crudo"},
    {"label-cooling", "Frio: "},
    {"label-hold", "Mantener: "},
    {"field-target", "Temp. objetivo"},
    {"field-duration", "Duracion"},
    {"field-cooling", "Objetivo frio"},
    {"field-hold", "Tiempo mant."},
    {"backspace", "Borrar"},
    {"clear", "Limpiar"},
    {"start-values-invalid", "Valores no validos"},
    {"status-ready", "Aplicacion lista"},
    {"status-not-ready", "Aplicacion no lista"},
    {"recovery-mode-normal", "Sin recuperacion pendiente"},
    {"recovery-mode-waiting-for-trusted-time", "Esperando hora fiable"},
    {"recovery-mode-current-run-recovered", "Proceso actual recuperado"},
    {"recovery-mode-fallback-selection-required",
     "Seleccion de respaldo necesaria"},
    {"recovery-mode-rejected-or-fail-closed",
     "Recuperacion rechazada (fail-closed)"},
    {"recovery-mode-completed", "Proceso completado"},
    {"recovery-mode-cooling", "Enfriando tras recuperacion"},
    {"manual-parameters-not-released", "Parametros no liberados"},
    {"settings", "Ajustes"},
    {"settings-page", "Ajustes"},
    {"settings-time-zone", "Hora / zona"},
    {"device-name", "Nombre equipo"},
    {"device-name-locked-run", "bloqueado en curso"},
    {"device-name-change-failed", "Nombre no cambiado"},
    {"service-protected", "Servicio (PIN)"},
    {"program-name", "Nombre"},
    {"program-notes", "Nota"},
    {"space", "Espacio"},
    {"kbd-lower", "abc"},
    {"kbd-upper", "ABC"},
    {"kbd-digits", "123"},
    {"kbd-symbols", "#+="},
    {"pf-name", "Nombre: "},
    {"pf-notes", "Nota: "},
    {"pf-wait", "Espera prod.: "},
    {"pf-failure", "Fallo sonda: "},
    {"pf-delay", "Respaldo en: "},
    {"pf-return", "Retorno: "},
    {"pf-reach", "T. objetivo: "},
    {"pt-wait", "Espera prod."},
    {"pt-delay", "Retardo resp."},
    {"pt-reach", "Tiempo obj."},
    {"policy-fallback", "Aire tras tiempo"},
    {"policy-wait", "Esperar usuario"},
    {"policy-stop", "Parar seguro"},
    {"return-air", "Seguir en aire"},
    {"return-manual", "Retorno manual"},
    {"return-auto", "Retorno auto"},
    {"discard", "Descartar"},
    {"factory-reset", "Reset fabrica"},
    {"forgot-pin", "PIN olvidado?"},
    {"pin-enter", "Introducir PIN de 4 cifras"},
    {"pin-wrong", "PIN incorrecto"},
    {"pin-locked", "Demasiados intentos, esperar"},
    {"pin-not-provisioned", "Configurar PIN por acceso web"},
    {"pin-unavailable", "Comprobacion de PIN no disponible"},
    {"service-locked-state", "Servicio solo en espera"},
    {"sign-out", "Cerrar sesion"},
    {"factory-reset-hold", "Mantener"},
    {"factory-reset-unavailable", "Reset no disponible"},
    {"factory-reset-warning", "Se borraran todos los datos"},
    {"factory-reset-warning-2", "Programas, ajustes, WLAN, PIN."},
    {"factory-reset-confirm", "Borrar todo?"},
    {"factory-reset-hold-prompt", "Mantenga el boton pulsado"},
    {"factory-reset-running", "Restableciendo..."},
    {"factory-reset-done", "Restablecido."},
    {"factory-reset-network-failed", "Red no cerrada de forma segura."},
    {"factory-reset-power-cycle", "Apague y encienda el equipo."},
    {"factory-reset-handoff", "Hecho, sin memoria de proceso."},
    {"factory-reset-failed", "Fallo, sin cambios."},
    {"factory-reset-rejected", "No permitido ahora."},
    {"label-reset-cause", "Causa reinicio: "},
    {"label-state", "Estado: "},
    {"value-none", "ninguno"},
    {"role-short-cabinet-air", "Aire"},
    {"role-short-product", "Prod"},
    {"role-short-cooling", "Frio"},
    {"reset-cause-unknown", "desconocido"},
    {"reset-cause-power-on", "Encendido"},
    {"reset-cause-external", "Externo"},
    {"reset-cause-software", "Software"},
    {"reset-cause-panic", "Panic"},
    {"reset-cause-int-wdt", "Watchdog int."},
    {"reset-cause-task-wdt", "Watchdog tarea"},
    {"reset-cause-wdt", "Watchdog"},
    {"reset-cause-deep-sleep", "Sueno profundo"},
    {"reset-cause-brownout", "Subtension"},
    {"reset-cause-power-glitch", "Fallo tension"},
    {"reset-cause-cpu-lockup", "Bloqueo CPU"},
    {"reset-cause-other", "Otra"},
    {"value-raw", "B"},
    {"value-corrected", "C"},
    {"value-filtered", "F"},
    {"sensors", "Sensores"},
    {"sensor-edit", "Editar sensor"},
    {"sensor-preview", "Vista previa"},
    {"preview", "Vista"},
    {"sensor-offset", "Offset"},
    {"sensor-add-product", "+ Anadir sonda producto"},
    {"sensor-state-unreadable", "configuracion ilegible"},
    {"sensor-state-invalid", "registro invalido"},
    {"sensor-state-not-configured", "sin asignar"},
    {"sensor-state-enum-unavailable", "bus aun sin enumerar"},
    {"sensor-state-bus-unreachable", "bus inaccesible"},
    {"sensor-state-not-connected", "no conectado"},
    {"sensor-state-conflict", "conflicto de bus"},
    {"sensor-state-not-detected", "ROM no detectado en bus"},
    {"sensor-state-detected", "ROM detectado en bus"},
    {"sensor-stored", "Guardado: "},
    {"sensor-used", "Usado: "},
    {"sensor-used-none", "sin muestra"},
    {"sensor-used-differs", "difiere - efecto tras reinicio"},
    {"sensor-rom-none", "sin ROM"},
    {"sensor-hint", "offset: efecto no probado; sin calificar"},
    {"sensor-hint-restart", "cambio de ROM tras reinicio"},
    {"sensor-unassigned", "detectados sin asignar: "},
    {"sensor-add-hint", "editar: elegir ROM detectado"},
    {"sensor-blocked-unreadable", "Datos de sensor ilegibles"},
    {"sensor-blocked-record", "Registro no editable aqui"},
    {"sensor-blocked-write", "Escritura de sensor no habilitada"},
    {"sensor-blocked-run", "Bloqueado: ciclo activo"},
    {"sensor-result-applied", "Guardado. Efecto tras reinicio"},
    {"sensor-result-nochange", "Sin cambios"},
    {"sensor-result-invalid", "Rechazado: valores invalidos"},
    {"sensor-result-changed", "Rechazado: configuracion cambiada"},
    {"sensor-result-run", "Rechazado: ciclo activo"},
    {"sensor-result-locked", "Rechazado: servicio bloqueado"},
    {"sensor-result-session", "Rechazado: sesion cambiada"},
    {"sensor-result-write", "Rechazado: escritura no habilitada"},
    {"sensor-result-failed", "No guardado: error de memoria"},
    {"sensor-result-discarded", "Edicion descartada (sesion/estado)"},
    {"sensor-edit-rom", "ROM: "},
    {"sensor-edit-remove", "Quitar sonda de producto"},
    {"sensor-edit-no-choice", "ningun ROM detectado"},
    {"sensor-offset-reset", "ROM nuevo: offset inicia en 0"},
    {"sensor-change-rom", "ROM cambiado"},
    {"sensor-change-offset", "Offset cambiado"},
    {"sensor-change-added", "Sonda anadida"},
    {"sensor-change-removed", "Sonda quitada"},
    {"sensor-assigned", "asignado"},
    {"sensor-bus", "Bus: "},
    {"sensor-bus-observed", "observado, sin asignacion que comparar"},
    {"sensor-product-bus", "Sondas de producto (bus)"},
    {"sensor-detected-unassigned", "Detectado, sin asignar"},
    {"sensor-bus-fixed", "bus de ROM fijos"},
    {"sensor-bus-single", "bus unico"},
    {"sensor-detected-hint", "elegible al editar un rol"},
    {"sensor-result-observed", "Rechazado: ROM no observado en bus"},
    {"sensor-result-delta", "Rechazado: cambio no permitido"},
}};

}  // namespace

std::vector<device_platform::TextPackManifest> makeFermentationUiTextPacks() {
    using device_platform::LocaleId;
    using device_platform::TextNamespace;
    using device_platform::TextPackCapabilities;
    using device_platform::TextPackManifest;
    const TextNamespace nameSpace{"fermentation"};
    const auto capabilities = TextPackCapabilities{"latin-de-en-es", 48U, true};
    std::vector<TextPackManifest> packs;
    packs.reserve(3U);
    packs.push_back(TextPackManifest{nameSpace, LocaleId{"de"}, capabilities,
                                     kGermanTexts});
    packs.push_back(TextPackManifest{nameSpace, LocaleId{"en"}, capabilities,
                                     kEnglishTexts});
    packs.push_back(TextPackManifest{nameSpace, LocaleId{"es"}, capabilities,
                                     kSpanishTexts});
    return packs;
}

}  // namespace fermentation
