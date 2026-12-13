#include "run_commands.hpp"

#include <type_traits>

#include <cmath>
#include <limits>
#include <utility>

#include "program_limits.hpp"
#include "run_progress_weighting.hpp"
#include "run_limits.hpp"
#include "control_context.hpp"
#include "sensor_selection.hpp"

namespace fermentation {

bool foldObservedRunSeconds(RunCommandState& candidate,
                            std::uint64_t deltaSeconds) {
    if (deltaSeconds > std::numeric_limits<std::uint32_t>::max() -
                           candidate.runProgress.observedRunSeconds) {
        return false;
    }
    candidate.runProgress.observedRunSeconds +=
        static_cast<std::uint32_t>(deltaSeconds);
    return true;
}

std::optional<std::uint32_t> deriveFermentingSecondsDelta(
    const RunCommandState& before, std::uint64_t atMillis) {
    if (before.processState.state != ProcessState::Fermenting ||
        atMillis < before.processState.stateEnteredAtMillis) {
        return std::nullopt;
    }
    const auto seconds =
        (atMillis - before.processState.stateEnteredAtMillis) / 1000U;
    if (seconds > std::numeric_limits<std::uint32_t>::max()) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(seconds);
}

std::optional<PriorBootPhaseElapsed> effectivePriorElapsedForFermenting(
    const RunCommandState& current) {
    if (current.processState.state != ProcessState::Fermenting) {
        return std::nullopt;
    }

    PriorBootPhaseElapsed effective;
    if (current.priorBootPhaseElapsed.has_value()) {
        if (current.priorBootPhaseElapsed->taggedState !=
            ProcessState::Fermenting) {
            return std::nullopt;
        }
        effective = current.priorBootPhaseElapsed->elapsed;
    }

    // R1 uses priorBootPhaseElapsed as the sole phase-timer offset. The
    // schema-3 nominal correction remains codec-compatible for historical
    // commands, but it is not folded into the neutral FSM prior value.
    return effective;
}

namespace {

bool validCommandSource(CommandSource source) {
    switch (source) {
        case CommandSource::LocalDisplay:
        case CommandSource::WebInterface:
            return true;
    }
    return false;
}

bool validSensorMode(RunSensorMode mode) {
    switch (mode) {
        case RunSensorMode::Product:
        case RunSensorMode::Air:
            return true;
    }
    return false;
}

std::optional<CommittedControlContextTransition> targetContextTransition(
    bool targetChanged) {
    if (!targetChanged) {
        return std::nullopt;
    }
    return CommittedControlContextTransition::TargetContextChange;
}

bool activeProcessState(ProcessState state) {
    switch (state) {
        case ProcessState::Preheating:
        case ProcessState::WaitingForProduct:
        case ProcessState::ReachingTarget:
        case ProcessState::QualifyingTarget:
        case ProcessState::Fermenting:
        case ProcessState::Cooling:
        case ProcessState::CoolHolding:
        case ProcessState::ManualHolding:
            return true;
        case ProcessState::Boot:
        case ProcessState::SafeBoot:
        case ProcessState::Standby:
        case ProcessState::Completed:
        case ProcessState::RecoveryEvaluation:
        case ProcessState::Fault:
        case ProcessState::ServiceMode:
            return false;
    }
    return false;
}

bool isRunComfortCommand(CommandKind kind) {
    switch (kind) {
        case CommandKind::StartProgram:
        case CommandKind::StartManualHolding:
        case CommandKind::AbortAndTurnOff:
        case CommandKind::AbortAndCool:
        case CommandKind::AcknowledgeCompletion:
        case CommandKind::CoolAfterCompletion:
        case CommandKind::AdjustRun:
        case CommandKind::ApplyRecoveryTimeCorrection:
            return true;
        case CommandKind::AcknowledgeMessage:
        case CommandKind::MuteMessage:
        // #21, 6.14.1: false, damit der generische criticalSafetyEventPending-
        // Gate in beginDecision() die Aktion nicht pauschal vor der
        // aktionsspezifischen Pruefung verwirft. Kein Safety-Bypass -
        // decideApplySensorSelectionAction prueft denselben Zustand intern
        // selbst (siehe dort).
        case CommandKind::ApplySensorSelectionAction:
            return false;
    }
    return true;
}

bool adjustmentAllowedIn(ProcessState state) {
    return state == ProcessState::Preheating ||
           state == ProcessState::ReachingTarget ||
           state == ProcessState::QualifyingTarget ||
           state == ProcessState::Fermenting;
}

// `ActiveRun` kennt `ProcessState` bewusst nicht (siehe run_snapshot.hpp);
// die Kommandoschicht bildet den aktuellen Zustand auf den schmalen
// Phasenkontext ab. Nur innerhalb von `adjustmentAllowedIn()` aufgerufen,
// daher ist `Fermenting` die einzige verbleibende Alternative zu den drei
// Vor-Fermentationszustaenden.
RunAdjustmentPhaseContext phaseContextFor(ProcessState state) {
    return state == ProcessState::Fermenting
               ? RunAdjustmentPhaseContext::Fermenting
               : RunAdjustmentPhaseContext::BeforeFermentation;
}

bool containsProcessedCommand(const RunCommandState& state, CommandId id) {
    for (std::size_t index = 0U; index < state.processedCommandCount; ++index) {
        if (state.processedCommandIds[index] == id) {
            return true;
        }
    }
    return false;
}

void rememberProcessedCommand(RunCommandState& state, CommandId id) {
    if (state.processedCommandCount < state.processedCommandIds.size()) {
        state.processedCommandIds[state.processedCommandCount] = id;
        ++state.processedCommandCount;
        return;
    }
    for (std::size_t index = 1U; index < state.processedCommandIds.size();
         ++index) {
        state.processedCommandIds[index - 1U] =
            state.processedCommandIds[index];
    }
    state.processedCommandIds.back() = id;
}

template <typename Decision>
void resultIntoLocal(const RunCommandState& current,
                     const CommandEnvelope& envelope, CommandKind kind,
                     CommandStatus status, Decision& destination) {
    destination.startSummary.reset();
    destination.adjustmentPreview.reset();
    destination.effectCount = 0U;
    destination.sensorSelectionApplyStatus.reset();
    destination.sensorSelectionEvent.reset();
    destination.sensorSelectionNotice.reset();
    destination.startSensorSelectionNotice.reset();
    destination.committedControlContextTransition.reset();
    destination.status = status;
    destination.kind = kind;
    destination.envelope = envelope;
    if constexpr (std::is_same_v<Decision, CommandDecision>) {
        destination.before = current;
    }
    if constexpr (std::is_same_v<Decision, CommandDecisionView>) {
        // Reject a foreign/aliased destination before touching any run state.
        if (&current != &destination.before || &current == &destination.after) {
            destination.status = CommandStatus::InvalidInput;
            return;
        }
    }
    destination.after = current;
}

template <typename Decision>
void beginDecisionIntoLocal(const RunCommandState& current,
                            const CommandEnvelope& envelope, CommandKind kind,
                            Decision& destination) {
    resultIntoLocal(current, envelope, kind, CommandStatus::Proposed,
                    destination);
    auto& decision = destination;
    if (envelope.id == 0U || !validCommandSource(envelope.source)) {
        decision.status = CommandStatus::InvalidInput;
    } else if (containsProcessedCommand(current, envelope.id)) {
        decision.status = CommandStatus::AlreadyProcessed;
    } else if (current.commandSequence ==
               std::numeric_limits<std::uint32_t>::max()) {
        decision.status = CommandStatus::CapacityReached;
    } else if (envelope.expectedStateSequence !=
                   current.processState.transitionSequence ||
               (current.processedCommandCount > 0U &&
                envelope.monotonicMillis <
                    current.lastCommandMonotonicMillis)) {
        decision.status = CommandStatus::StaleState;
    } else if (current.criticalSafetyEventPending &&
               isRunComfortCommand(kind)) {
        decision.status = CommandStatus::SafetyRejected;
    }
}

// Die Kommandosequenz gehoert zur tatsaechlich vorgeschlagenen Gesamtmutation.
// Sie wird deshalb erst nach allen nicht mutierenden Fachpruefungen unmittelbar
// an der Commit-Grenze erhoeht. Abgelehnte Entscheidungen behalten damit einen
// zu `before` identischen `after`-Zustand.
template <typename Decision>
void beginMutation(Decision& decision) {
    decision.after.commandSequence = decision.before.commandSequence + 1U;
    rememberProcessedCommand(decision.after, decision.envelope.id);
    decision.after.lastCommandMonotonicMillis =
        decision.envelope.monotonicMillis;
}

template <typename Decision>
bool requireRunRevision(Decision& decision) {
    if (!decision.proposed()) {
        return false;
    }
    if (!decision.envelope.expectedRunRevision.has_value()) {
        decision.status = CommandStatus::ContextMissing;
        return false;
    }
    if (*decision.envelope.expectedRunRevision != decision.before.runRevision) {
        decision.status = CommandStatus::StaleState;
        return false;
    }
    return true;
}

template <typename Decision>
bool requireRecoveryEpisodeRevision(Decision& decision) {
    if (!decision.proposed()) {
        return false;
    }
    if (!decision.envelope.expectedRecoveryEpisodeRevision.has_value()) {
        decision.status = CommandStatus::ContextMissing;
        return false;
    }
    if (*decision.envelope.expectedRecoveryEpisodeRevision !=
        decision.before.recoveryEpisodeRevision) {
        decision.status = CommandStatus::StaleState;
        return false;
    }
    return true;
}

template <typename Decision>
bool requireMessageRevision(Decision& decision) {
    if (!decision.proposed()) {
        return false;
    }
    if (!decision.envelope.expectedMessageRevision.has_value()) {
        decision.status = CommandStatus::ContextMissing;
        return false;
    }
    if (*decision.envelope.expectedMessageRevision !=
        decision.before.messageRevision) {
        decision.status = CommandStatus::StaleState;
        return false;
    }
    return true;
}

// Zentrale Ueberlaufpruefung fuer jeden Konflikt- oder Fachrevisionszaehler
// (runRevision, messageRevision, RuntimeMessage::revision, faultRevision).
// Muss vor jeder Erhoehung und vor jeder anderen Mutation von `decision.after`
// aufgerufen werden, damit ein bereits an `UINT32_MAX` stehender Zaehler
// `CapacityReached` liefert, ohne eine teilweise erzeugte Entscheidung, einen
// veraenderten `after`-Zustand oder einen Effect-Eintrag zu hinterlassen.
template <typename Decision>
bool requireRevisionCapacity(Decision& decision, std::uint32_t revision) {
    if (!decision.proposed()) {
        return false;
    }
    if (revision == std::numeric_limits<std::uint32_t>::max()) {
        decision.status = CommandStatus::CapacityReached;
        return false;
    }
    return true;
}

template <typename Decision>
bool addEffect(Decision& decision, CommandEffect effect) {
    if (decision.effectCount >= decision.effects.size()) {
        decision.status = CommandStatus::CapacityReached;
        return false;
    }
    decision.effects[decision.effectCount] = effect;
    ++decision.effectCount;
    return true;
}

bool applyTransition(RunCommandState& state, ProcessEvent event,
                     std::uint64_t monotonicMillis,
                     const ProcessRunSnapshot* snapshot) {
    const auto transition =
        decideProcessTransition(state.processState, snapshot, {},
                                {event, std::nullopt}, monotonicMillis);
    return transition.proposed() &&
           applyProcessTransition(state.processState, transition, snapshot);
}

RunChangeSource changeSource(CommandSource source) {
    return source == CommandSource::WebInterface
               ? RunChangeSource::WebInterface
               : RunChangeSource::LocalDisplay;
}

std::optional<ManualRunPlan> makeManualPlan(const ManualRunPlanRequest& request,
                                            const CommandEnvelope& envelope) {
    ManualRunPlan plan{request, envelope.source, envelope.monotonicMillis,
                       ProcessKind::ManualHolding};
    return validateManualRunPlan(plan)
               ? std::optional<ManualRunPlan>{std::move(plan)}
               : std::nullopt;
}

bool installManualRun(RunCommandState& state, const CommandEnvelope& envelope,
                      ManualRunPlan plan) {
    const auto snapshot = makeProcessRunSnapshot(plan);
    if (!snapshot.has_value() ||
        !applyTransition(state, ProcessEvent::StartRun,
                         envelope.monotonicMillis, &*snapshot)) {
        return false;
    }
    state.activeProgramRun.reset();
    state.activeRunId = plan.values.runId;
    state.activeRunSensorMode = plan.values.sensorMode;
    state.activeManualRun = std::move(plan);
    state.processRunSnapshot = *snapshot;
    return true;
}

RuntimeMessage* findMessage(RunCommandState& state, std::uint32_t id) {
    for (std::size_t index = 0U; index < state.messageCount; ++index) {
        if (state.messages[index].id == id) {
            return &state.messages[index];
        }
    }
    return nullptr;
}

CommandStatus mapAdjustmentStatus(RunAdjustmentStatus status) {
    switch (status) {
        case RunAdjustmentStatus::Proposed:
            return CommandStatus::Proposed;
        case RunAdjustmentStatus::NotConfirmed:
            return CommandStatus::NotConfirmed;
        case RunAdjustmentStatus::NoChange:
            return CommandStatus::NoChange;
        case RunAdjustmentStatus::RunInactive:
        case RunAdjustmentStatus::InvalidStage:
        case RunAdjustmentStatus::CompletedStage:
            return CommandStatus::NotAllowedInState;
        case RunAdjustmentStatus::SafetyRejected:
            return CommandStatus::SafetyRejected;
        case RunAdjustmentStatus::InvalidValue:
        case RunAdjustmentStatus::InvalidMetadata:
        case RunAdjustmentStatus::TimestampWentBackwards:
            return CommandStatus::InvalidInput;
        case RunAdjustmentStatus::RevisionCapacityReached:
            return CommandStatus::CapacityReached;
        case RunAdjustmentStatus::Applied:
            return CommandStatus::InvalidInput;
    }
    return CommandStatus::InvalidInput;
}

// #21, 6.14.3: schmale Projektion auf SensorSelectionStateView - kein
// vollstaendiger RunCommandState wird an sensor_selection.hpp weitergereicht.
SensorSelectionStateView sensorSelectionViewFrom(const RunCommandState& state) {
    SensorSelectionStateView view;
    view.activeRunId = state.activeRunId;
    view.runtime = state.sensorSelectionRuntime;
    view.activeMode = state.activeRunSensorMode;
    view.persisted = state.sensorSelection;
    view.runRevision = state.runRevision;
    return view;
}

// #21, 6.8: fuer einen Programmlauf direkt aus dem vertrauenswuerdigen
// Startvertrag (ProgramDocument) abgeleitet. Ein produktgefuehrter manueller
// Lauf hat keine eigene Policy-/Ruecklaufkonfiguration und folgt deshalb
// demselben WaitForUser-Ablauf wie ein entsprechend konfigurierter
// Programmlauf (6.8) - ManualReturnToProduct, da es keine automatisch
// validierte Rueckkehr ohne Programmkonfiguration gibt.
SensorSelectionProgramContext sensorSelectionProgramContextFor(
    const RunCommandState& state) {
    if (state.activeProgramRun.has_value()) {
        const auto& source = state.activeProgramRun->snapshot().source;
        if (const auto* program = storedProgram(source)) {
            SensorSelectionProgramContext context;
            context.sensorPreference = program->program.sensorPreference;
            context.policy = program->program.productSensorFailure.policy;
            context.returnStrategy =
                program->program.productSensorFailure.returnStrategy;
            context.fallbackDelaySeconds =
                program->program.productSensorFailure.fallbackDelaySeconds;
            return context;
        }
    }
    SensorSelectionProgramContext context;
    context.sensorPreference = SensorPreference::ProductIfAvailableElseAir;
    context.policy = ProductSensorFailurePolicy::WaitForUser;
    context.returnStrategy = ReturnStrategy::ManualReturnToProduct;
    context.fallbackDelaySeconds = std::nullopt;
    return context;
}

// #21, 6.14.3: Der manuelle Transport liest ausschliesslich
// CommandDecision::sensorSelectionApplyStatus fuer die Detailursache; dieser
// generische CommandStatus dient nur der bestehenden dispatcherweiten
// proposed()-Konvention (persistCommand/applyRunCommand). Wiederverwendung
// bestehender Werte statt neuer CommandStatus-Auspraegungen: StaleDecision
// und CapacityReached haben bereits ein exaktes Gegenstueck; InvalidDecision/
// InvalidContext/TimeWentBackwards teilen sich InvalidInput als bestehenden
// generischen Ablehnungswert (analog zum Muster in mapAdjustmentStatus).
// AppliedPersistentCandidate/AppliedRamOnly/NoChange sind hier nur wegen
// Exhaustivitaet gelistet - der Aufrufer (siehe Switch bei
// applySensorSelectionDecision-Auswertung) behandelt diese drei Erfolgsfaelle
// bereits vor dem Aufruf dieser Funktion und ruft sie fuer sie nie auf.
CommandStatus mapSensorSelectionRejection(SensorSelectionApplyStatus status) {
    switch (status) {
        case SensorSelectionApplyStatus::StaleDecision:
            return CommandStatus::StaleState;
        case SensorSelectionApplyStatus::CapacityReached:
            return CommandStatus::CapacityReached;
        case SensorSelectionApplyStatus::InvalidDecision:
        case SensorSelectionApplyStatus::InvalidContext:
        case SensorSelectionApplyStatus::TimeWentBackwards:
        case SensorSelectionApplyStatus::AppliedPersistentCandidate:
        case SensorSelectionApplyStatus::AppliedRamOnly:
        case SensorSelectionApplyStatus::NoChange:
            return CommandStatus::InvalidInput;
    }
    return CommandStatus::InvalidInput;
}

// #21, 6.5: vollstaendige Startmatrix. `valid=false` bedeutet Ablehnung
// (InvalidInput); `substituted=true` markiert genau Zeile 2 (angefordertes
// Produkt bei ProductIfAvailableElseAir, aber zum Startzeitpunkt nicht
// gueltig - automatischer Ersatz auf Luft). Die Luft-/Kuehlkoerper-
// Vorbedingung (Zeile-uebergreifend) wird vom Aufrufer separat geprueft.
template <typename Decision>
struct RestoreRejectedAfter {
    Decision& decision;
    const RunCommandState& input;
    RestoreRejectedAfter(Decision& target, const RunCommandState& before)
        : decision(target), input(before) {}
    RestoreRejectedAfter(const RestoreRejectedAfter&) = delete;
    RestoreRejectedAfter& operator=(const RestoreRejectedAfter&) = delete;
    RestoreRejectedAfter(RestoreRejectedAfter&&) = delete;
    RestoreRejectedAfter& operator=(RestoreRejectedAfter&&) = delete;
    ~RestoreRejectedAfter() {
        if constexpr (std::is_same_v<Decision, CommandDecisionView>) {
            if (&input != &decision.before || &input == &decision.after) {
                return;
            }
        }
        if (!decision.proposed()) {
            decision.after = decision.before;
        }
    }
};
}  // namespace

std::optional<RunSensorMode> defaultProgramStartSensorMode(
    SensorPreference preference) noexcept {
    switch (preference) {
        case SensorPreference::ProductIfAvailableElseAir:
        case SensorPreference::ProductRequired:
            return RunSensorMode::Product;
        case SensorPreference::AirProductOptional:
        case SensorPreference::AirOnly:
            return RunSensorMode::Air;
    }
    return std::nullopt;
}

bool programStartSensorModeAllowed(SensorPreference preference,
                                   RunSensorMode requestedMode) noexcept {
    if (requestedMode != RunSensorMode::Air &&
        requestedMode != RunSensorMode::Product) {
        return false;
    }
    switch (preference) {
        case SensorPreference::ProductIfAvailableElseAir:
        case SensorPreference::AirProductOptional:
            return true;
        case SensorPreference::ProductRequired:
            return requestedMode == RunSensorMode::Product;
        case SensorPreference::AirOnly:
            return requestedMode == RunSensorMode::Air;
    }
    return false;
}

namespace {

struct ProgramStartSensorResolution {
    bool valid{false};
    RunSensorMode effectiveMode{RunSensorMode::Air};
    bool substituted{false};
};

ProgramStartSensorResolution resolveProgramStartSensorMode(
    SensorPreference preference, RunSensorMode requestedMode,
    bool productSensorValid) {
    if (!programStartSensorModeAllowed(preference, requestedMode)) {
        return {false, requestedMode, false};
    }
    switch (preference) {
        case SensorPreference::ProductIfAvailableElseAir:
            if (requestedMode == RunSensorMode::Air) {
                return {true, RunSensorMode::Air, false};
            }
            return productSensorValid
                       ? ProgramStartSensorResolution{true,
                                                      RunSensorMode::Product,
                                                      false}
                       : ProgramStartSensorResolution{true, RunSensorMode::Air,
                                                      true};
        case SensorPreference::AirProductOptional:
            if (requestedMode == RunSensorMode::Air) {
                return {true, RunSensorMode::Air, false};
            }
            return {productSensorValid, RunSensorMode::Product, false};
        case SensorPreference::ProductRequired:
            if (requestedMode == RunSensorMode::Air) {
                return {false, RunSensorMode::Air, false};
            }
            return {productSensorValid, RunSensorMode::Product, false};
        case SensorPreference::AirOnly:
            if (requestedMode == RunSensorMode::Product) {
                return {false, RunSensorMode::Product, false};
            }
            return {true, RunSensorMode::Air, false};
    }
    return {false, RunSensorMode::Air, false};
}

struct StartSensorSelectionOutcome {
    SensorSelectionRuntimeState runtime;
    PersistedSensorSelectionState persisted;
};

// #21, 6.5/6.8: gemeinsame Erstbefuellung fuer Programm-, manuelle und
// Kuehl-Ersatzlauf-Starts. `substitutedFromProduct` ist nur fuer Zeile 2 der
// Startmatrix true (Programmstart); manuelle Starts uebergeben immer false,
// da 6.8 keinen automatischen Ersatz bei Start kennt. Ein produktgefuehrter
// manueller Start mit zum Startzeitpunkt ungueltigem Produkt startet - anders
// als ein abgelehnter Programmstart derselben Konstellation - direkt in
// UserDecisionRequired (6.8: fest wie ProductSensorFailurePolicy::WaitForUser,
// kein Wartetimer). Korrekturauftrag Befund 2: `airSensorValid`/
// `coolingSensorValid` sind jetzt echte Parameter statt einer stillschweigend
// angenommenen Konvention - decideProgramStart/decideManualStart haben dies
// bereits als Vorbedingung erzwungen (hier also immer true), der Kuehl-
// Ersatzlauf (decideStop/decideCompletion) uebergibt jetzt echte Evidenz und
// bleibt ohne sie fail-closed Blocked.
StartSensorSelectionOutcome startSensorSelectionOutcome(
    RunSensorMode effectiveMode, bool substitutedFromProduct,
    bool productSensorValid, bool airSensorValid, bool coolingSensorValid,
    std::uint32_t startRunRevision) {
    StartSensorSelectionOutcome outcome;
    const bool fixedSensorsValid = airSensorValid && coolingSensorValid;
    if (effectiveMode == RunSensorMode::Air) {
        outcome.runtime.permission = fixedSensorsValid
                                         ? SensorPeltierPermission::Allowed
                                         : SensorPeltierPermission::Blocked;
        if (substitutedFromProduct) {
            outcome.runtime.phase = SensorSelectionPhase::AirFallbackActive;
            outcome.persisted.provenance =
                SensorSelectionProvenance::FallbackActive;
        } else {
            outcome.runtime.phase = SensorSelectionPhase::NormalAir;
            outcome.persisted.provenance =
                SensorSelectionProvenance::InitialSelection;
        }
    } else {
        outcome.persisted.provenance =
            SensorSelectionProvenance::InitialSelection;
        if (productSensorValid) {
            outcome.runtime.phase = SensorSelectionPhase::NormalProduct;
            outcome.runtime.permission = fixedSensorsValid
                                             ? SensorPeltierPermission::Allowed
                                             : SensorPeltierPermission::Blocked;
        } else {
            outcome.runtime.phase = SensorSelectionPhase::UserDecisionRequired;
            outcome.runtime.permission = SensorPeltierPermission::Blocked;
        }
    }
    outcome.persisted.lastDecisionCause =
        SensorSelectionDecisionCause::StartSelection;
    outcome.persisted.lastDecisionRunRevision = startRunRevision;
    return outcome;
}

bool validStopOption(StopOption option) {
    switch (option) {
        case StopOption::Back:
        case StopOption::AbortAndTurnOff:
        case StopOption::AbortAndCool:
            return true;
    }
    return false;
}

}  // namespace

namespace {
template <typename Decision>
void resultIntoCore(const RunCommandState& current,
                    const CommandEnvelope& envelope, CommandKind kind,
                    CommandStatus status, Decision& destination) {
    resultIntoLocal(current, envelope, kind, status, destination);
}
}  // namespace
void resultInto(const RunCommandState& current, const CommandEnvelope& envelope,
                CommandKind kind, CommandStatus status,
                CommandDecision& destination) {
    resultIntoCore(current, envelope, kind, status, destination);
}
void resultInto(const RunCommandState& current, const CommandEnvelope& envelope,
                CommandKind kind, CommandStatus status,
                CommandDecisionView& destination) {
    resultIntoCore(current, envelope, kind, status, destination);
}

namespace {
template <typename Decision>
void beginDecisionIntoCore(const RunCommandState& current,
                           const CommandEnvelope& envelope, CommandKind kind,
                           Decision& destination) {
    beginDecisionIntoLocal(current, envelope, kind, destination);
}
}  // namespace
void beginDecisionInto(const RunCommandState& current,
                       const CommandEnvelope& envelope, CommandKind kind,
                       CommandDecision& destination) {
    beginDecisionIntoCore(current, envelope, kind, destination);
}
void beginDecisionInto(const RunCommandState& current,
                       const CommandEnvelope& envelope, CommandKind kind,
                       CommandDecisionView& destination) {
    beginDecisionIntoCore(current, envelope, kind, destination);
}

// #21, 6.14.6: einzige Implementierung; ersetzt das vormalige
// run_commands.cpp::clearActiveRun (nur intern sichtbar) und
// run_persistence_coordinator.cpp::clearCandidateRun (zweite, getrennte
// Implementierung). Der Default von SensorSelectionRuntimeState ist bereits
// der einzige NoActiveRun-/Blocked-Inaktivzustand (sensor_selection_types.hpp),
// daher genuegt die Zuweisung eines frischen Default-Werts.
void clearActiveRunState(RunCommandState& state) {
    state.activeProgramRun.reset();
    state.activeManualRun.reset();
    state.processRunSnapshot.reset();
    state.actuatorPlannerParametersSnapshot.reset();
    state.innerFanModeSnapshot.reset();
    state.activeRunId.clear();
    state.activeRunSensorMode.reset();
    state.sensorSelection.reset();
    state.sensorSelectionRuntime = SensorSelectionRuntimeState{};
    // Schema 3 (#18, 5.11/5.14 Punkt 6): dieselben sechs Recovery-/
    // Progressfelder, die ein NoActiveRun-Snapshot zwingend nullopt traegt.
    // recoveryTemperatureEvidence bleibt bewusst unberuehrt (5.20: laufend
    // fortgeschrieben, kein laufgebundenes Diagnosefeld);
    // recoveryEpisodeRevision bleibt aus demselben Grund wie runRevision
    // unberuehrt (monotoner Zaehler ueber Laufgrenzen hinweg).
    state.pendingRecoveryAnchor.reset();
    state.recoveryBootAnchorMonotonicMillis.reset();
    state.lastRecoveryEpisodeEvidence.reset();
    state.priorBootPhaseElapsed.reset();
    state.nominalRecoveryAdjustment.reset();
    state.runProgress = RunProgressState{};
}

// Korrekturauftrag Befund 1: siehe Kommentar in run_commands.hpp. Beide
// Aufrufer (decideApplySensorSelectionAction unten, RunPersistenceCoordinator::
// persistSensorSelection) rufen ausschliesslich diese Funktion fuer die
// mechanische Anwendung einer bereits von applySensorSelectionDecision
// getroffenen Entscheidung auf.
void applySensorSelectionMutation(
    RunCommandState& state, const SensorSelectionStateMutation& mutation) {
    state.sensorSelectionRuntime = mutation.runtime;
    state.activeRunSensorMode = mutation.activeMode;
    state.sensorSelection = mutation.persisted;
    state.runRevision = mutation.resultingRunRevision;
    if (state.activeManualRun.has_value() && mutation.activeMode.has_value()) {
        state.activeManualRun->values.sensorMode = *mutation.activeMode;
    }
}

bool applySensorRoleChangeQualificationReset(RunCommandState& state,
                                             std::uint64_t monotonicMillis) {
    if (state.processState.state != ProcessState::QualifyingTarget) {
        return true;
    }
    if (!state.processRunSnapshot.has_value()) {
        return false;
    }

    const auto reset = decideProcessTransition(
        state.processState, &*state.processRunSnapshot, ProcessSignals{},
        TransitionRequest{}, monotonicMillis);
    if (!reset.proposed() ||
        reset.reason != TransitionReason::QualificationReset) {
        return false;
    }
    return applyProcessTransition(state.processState, reset,
                                  &*state.processRunSnapshot);
}

bool validateManualRunPlan(const ManualRunPlan& plan) {
    const auto& values = plan.values;
    const bool waitMatchesPreheat =
        values.preheatEnabled == values.maximumProductWaitMinutes.has_value();
    const bool waitValid = !values.maximumProductWaitMinutes.has_value() ||
                           (*values.maximumProductWaitMinutes >=
                                program_limits::kMinimumProductWaitMinutes &&
                            *values.maximumProductWaitMinutes <=
                                program_limits::kMaximumProductWaitMinutes);
    return run_limits::validRunId(values.runId) &&
           validCommandSource(plan.source) &&
           validSensorMode(values.sensorMode) &&
           plan.kind == ProcessKind::ManualHolding &&
           std::isfinite(values.targetTemperatureCelsius) &&
           values.targetTemperatureCelsius >=
               program_limits::kMinimumFermentationTemperatureCelsius &&
           values.targetTemperatureCelsius <=
               program_limits::kMaximumFermentationTemperatureCelsius &&
           std::isfinite(values.qualificationBandCelsius) &&
           values.qualificationBandCelsius >=
               program_limits::kMinimumQualificationBandCelsius &&
           values.qualificationBandCelsius <=
               program_limits::kMaximumQualificationBandCelsius &&
           values.qualificationDurationMinutes >=
               program_limits::kMinimumQualificationDurationMinutes &&
           values.qualificationDurationMinutes <=
               program_limits::kMaximumQualificationDurationMinutes &&
           values.maximumTargetReachMinutes >=
               program_limits::kMinimumTargetReachMinutes &&
           values.maximumTargetReachMinutes <=
               program_limits::kMaximumTargetReachMinutes &&
           waitMatchesPreheat && waitValid;
}

std::optional<ProcessRunSnapshot> makeProcessRunSnapshot(
    const ManualRunPlan& plan) {
    if (!validateManualRunPlan(plan)) {
        return std::nullopt;
    }
    ProcessRunSnapshot snapshot;
    snapshot.kind = ProcessKind::ManualHolding;
    snapshot.preheatEnabled = plan.values.preheatEnabled;
    snapshot.completionMode = CompletionMode::FinishWithoutCooling;
    snapshot.qualificationDurationMinutes =
        plan.values.qualificationDurationMinutes;
    snapshot.maximumTargetReachMinutes = plan.values.maximumTargetReachMinutes;
    snapshot.maximumProductWaitMinutes = plan.values.maximumProductWaitMinutes;
    return validateProcessRunSnapshot(snapshot)
               ? std::optional<ProcessRunSnapshot>{snapshot}
               : std::nullopt;
}

namespace {
template <typename Decision>
void decideProgramStartIntoCore(const RunCommandState& current,
                                const ProgramStartRequest& request,
                                Decision& destination) {
    beginDecisionInto(current, request.envelope, CommandKind::StartProgram,
                      destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireRunRevision(decision)) {
        return;
    }
    if (!request.safetyAllowsStart) {
        decision.status = CommandStatus::SafetyRejected;
        return;
    }
    if (current.processState.state != ProcessState::Standby ||
        current.activeProgramRun.has_value() ||
        current.activeManualRun.has_value()) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }
    if (!run_limits::validRunId(request.runId) ||
        !validSensorMode(request.sensorMode)) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    // #21, 6.5: Vorbedingung fuer jede Zeile der Startmatrix - gilt
    // unabhaengig von SensorPreference und angefordertem Modus, kein
    // Sonderfall pro Zeile.
    if (!request.airSensorValid || !request.coolingSensorValid) {
        decision.status = CommandStatus::SafetyRejected;
        return;
    }
    ProgramStartSensorResolution resolution;
    if (const auto* program = storedProgram(request.program)) {
        resolution = resolveProgramStartSensorMode(
            program->program.sensorPreference, request.sensorMode,
            request.productSensorValid);
    } else if (manualTimedSource(request.program) != nullptr) {
        // ManualTimed deliberately bypasses the stored-program preference
        // matrix: a requested Product remains Product so the common manual
        // start-selection outcome can produce UserDecisionRequired/Blocked.
        resolution = {true, request.sensorMode, false};
    }
    if (!resolution.valid) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    auto& run = decision.after.activeProgramRun;
    if (!ActiveRun::startInto(request.program, request.sourceProgramRevision,
                              run) ||
        !run.has_value()) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    const auto snapshot = makeProcessRunSnapshot(*run);
    if (!snapshot.has_value()) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    // Die Startzusammenfassung entsteht aus vollstaendig validierten Daten und
    // steht deshalb auch fuer eine noch unbestaetigte, aber gueltige Anfrage
    // zur Verfuegung (siehe docs/RUN_COMMANDS.md, "Zusammenfassung vor
    // Bestaetigung"). `before`/`after` bleiben bis hierher identisch mit
    // `current`. `sensorMode` ist ab hier der effektive, bereits gegen die
    // Programmpraeferenz validierte Modus (6.5), nicht mehr der angeforderte.
    const auto sourceKind = programSourceKind(request.program);
    const auto* program = storedProgram(request.program);
    const auto* manual = manualTimedSource(request.program);
    const bool preheat =
        program != nullptr ? program->program.preheat : manual->preheatEnabled;
    const auto completion = program != nullptr
                                ? program->program.completion.mode
                                : manual->completion.mode;
    decision.startSummary = StartSummary{
        request.runId,
        sourceKind,
        program == nullptr ? std::nullopt
                           : std::optional<std::string>{program->program.name},
        run->effectiveValues().targetTemperatureCelsius,
        run->effectiveValues().remainingDurationMinutes,
        resolution.effectiveMode,
        preheat,
        completion,
        ProcessKind::Timed,
    };
    if (resolution.substituted) {
        // #21, 6.5 Zeile 2/6.11: Vorschau vor Bestaetigung - die Laufrevision
        // ist die ohnehin beim Start erzeugte erste Revision, hier noch
        // prospektiv (keine zweite Revision, kein zusaetzlicher Mutations-
        // schritt). Bei bereits erschoepfter Kapazitaet bleibt der Wert
        // unveraendert; requireRevisionCapacity lehnt die Anfrage unten
        // ohnehin ab, bevor irgendetwas commitfaehig wird.
        const auto max = std::numeric_limits<std::uint32_t>::max();
        const auto previewRevision = decision.before.runRevision == max
                                         ? max
                                         : decision.before.runRevision + 1U;
        decision.startSensorSelectionNotice = StartSensorSelectionNotice{
            request.sensorMode, resolution.effectiveMode, previewRevision};
    }

    if (!requireRevisionCapacity(decision, decision.before.runRevision)) {
        return;
    }

    auto& candidate = decision.after;
    if (!applyTransition(candidate, ProcessEvent::StartRun,
                         request.envelope.monotonicMillis, &*snapshot)) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    if (!request.envelope.confirmed) {
        decision.status = CommandStatus::NotConfirmed;
        return;
    }

    candidate.activeRunId = request.runId;
    candidate.activeRunSensorMode = resolution.effectiveMode;
    candidate.activeManualRun.reset();
    candidate.processRunSnapshot = *snapshot;
    beginMutation(decision);
    ++decision.after.runRevision;
    const auto outcome = startSensorSelectionOutcome(
        resolution.effectiveMode, resolution.substituted,
        request.productSensorValid, request.airSensorValid,
        request.coolingSensorValid, decision.after.runRevision);
    decision.after.sensorSelectionRuntime = outcome.runtime;
    decision.after.sensorSelection = outcome.persisted;
    static_cast<void>(addEffect(decision, CommandEffect::RunStarted));
}
}  // namespace
void decideProgramStartInto(const RunCommandState& current,
                            const ProgramStartRequest& request,
                            CommandDecision& destination) {
    decideProgramStartIntoCore(current, request, destination);
}
void decideProgramStartInto(const RunCommandState& current,
                            const ProgramStartRequest& request,
                            CommandDecisionView& destination) {
    decideProgramStartIntoCore(current, request, destination);
}

namespace {
template <typename Decision>
void decideManualStartIntoCore(const RunCommandState& current,
                               const ManualStartRequest& request,
                               Decision& destination) {
    beginDecisionInto(current, request.envelope,
                      CommandKind::StartManualHolding, destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireRunRevision(decision)) {
        return;
    }
    if (!request.safetyAllowsStart) {
        decision.status = CommandStatus::SafetyRejected;
        return;
    }
    if (current.processState.state != ProcessState::Standby ||
        current.activeProgramRun.has_value() ||
        current.activeManualRun.has_value()) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }
    auto plan = makeManualPlan(request.plan, request.envelope);
    if (!plan.has_value()) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    // #21, 6.5/6.8: dieselbe Vorbedingung wie fuer Programmstarts - gilt fuer
    // jeden Start, nicht nur programmgefuehrte.
    if (!request.airSensorValid || !request.coolingSensorValid) {
        decision.status = CommandStatus::SafetyRejected;
        return;
    }

    // Wie bei decideProgramStart: die Zusammenfassung entsteht aus dem
    // vollstaendig validierten Plan und steht deshalb auch fuer eine noch
    // unbestaetigte, aber gueltige Anfrage zur Verfuegung. `installManualRun`
    // wird erst nach der Bestaetigungspruefung aufgerufen, damit `before`/
    // `after` bis dahin identisch mit `current` bleiben.
    decision.startSummary = StartSummary{
        request.plan.runId,
        std::nullopt,
        std::nullopt,
        request.plan.targetTemperatureCelsius,
        std::nullopt,
        request.plan.sensorMode,
        request.plan.preheatEnabled,
        CompletionMode::FinishWithoutCooling,
        ProcessKind::ManualHolding,
    };

    if (!requireRevisionCapacity(decision, decision.before.runRevision)) {
        return;
    }

    auto& candidate = decision.after;
    if (!installManualRun(candidate, decision.envelope, std::move(*plan))) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    if (!request.envelope.confirmed) {
        decision.status = CommandStatus::NotConfirmed;
        return;
    }
    beginMutation(decision);
    ++decision.after.runRevision;
    // #21, 6.8: kein automatischer Ersatz bei manuellem Start - substituted
    // ist immer false. Ein produktgefuehrter Start mit ungueltigem Produkt
    // startet direkt in UserDecisionRequired (siehe
    // startSensorSelectionOutcome), kein Wartetimer, keine
    // StartSensorSelectionNotice.
    const auto outcome = startSensorSelectionOutcome(
        request.plan.sensorMode, false, request.productSensorValid,
        request.airSensorValid, request.coolingSensorValid,
        decision.after.runRevision);
    decision.after.sensorSelectionRuntime = outcome.runtime;
    decision.after.sensorSelection = outcome.persisted;
    static_cast<void>(addEffect(decision, CommandEffect::ManualRunStarted));
    static_cast<void>(addEffect(decision, CommandEffect::RunStarted));
}
}  // namespace
void decideManualStartInto(const RunCommandState& current,
                           const ManualStartRequest& request,
                           CommandDecision& destination) {
    decideManualStartIntoCore(current, request, destination);
}
void decideManualStartInto(const RunCommandState& current,
                           const ManualStartRequest& request,
                           CommandDecisionView& destination) {
    decideManualStartIntoCore(current, request, destination);
}

CommandDecision decideProgramStart(const RunCommandState& current,
                                   const ProgramStartRequest& request) {
    CommandDecision decision;
    decideProgramStartInto(current, request, decision);
    return decision;
}

CommandDecision decideManualStart(const RunCommandState& current,
                                  const ManualStartRequest& request) {
    CommandDecision decision;
    decideManualStartInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideStopIntoCore(const RunCommandState& current,
                        const StopRequest& request, Decision& destination) {
    beginDecisionInto(current, request.envelope, CommandKind::AbortAndTurnOff,
                      destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!decision.proposed()) {
        return;
    }
    if (!validStopOption(request.option)) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    if (request.option == StopOption::Back) {
        decision.status = CommandStatus::NoChange;
        return;
    }
    if (request.option == StopOption::AbortAndCool) {
        decision.kind = CommandKind::AbortAndCool;
    }
    if (!requireRunRevision(decision)) {
        return;
    }
    if (!activeProcessState(current.processState.state) ||
        !current.processRunSnapshot.has_value()) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }

    std::optional<ManualRunPlan> coolingPlan;
    if (request.option == StopOption::AbortAndCool) {
        if (!request.safetyAllowsCooling) {
            decision.status = CommandStatus::SafetyRejected;
            return;
        }
        if (!request.coolingPlan.has_value()) {
            decision.status = CommandStatus::ContextMissing;
            return;
        }
        coolingPlan = makeManualPlan(*request.coolingPlan, request.envelope);
        if (!coolingPlan.has_value()) {
            decision.status = CommandStatus::InvalidInput;
            return;
        }
    }

    if (!requireRevisionCapacity(decision, decision.before.runRevision)) {
        return;
    }

    auto& candidate = decision.after;
    if (!applyTransition(candidate, ProcessEvent::Abort,
                         request.envelope.monotonicMillis,
                         &*current.processRunSnapshot)) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }
    clearActiveRunState(candidate);

    if (coolingPlan.has_value() &&
        !installManualRun(candidate, decision.envelope,
                          std::move(*coolingPlan))) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    if (!request.envelope.confirmed) {
        decision.status = CommandStatus::NotConfirmed;
        return;
    }

    beginMutation(decision);
    ++decision.after.runRevision;
    // #21, 6.5/6.14.6: der Kuehl-Ersatzlauf ist ebenfalls ein aktiver Lauf
    // und braucht deshalb dieselbe Erstbefuellung wie jeder andere Start
    // (clearActiveRunState hat sie oben geleert). Kein neues externes
    // Produktsensorsignal fuer diesen Pfad (kein productSensorValid);
    // Kuehlplaene sind konventionell Luft-gefuehrt, und
    // startSensorSelectionOutcome faellt fuer einen (strukturell weiterhin
    // moeglichen) Produktmodus fail-closed auf UserDecisionRequired/Blocked
    // zurueck. Korrekturauftrag Befund 2: Air-/Cooling-Permission wird nicht
    // mehr per Konvention Allowed gesetzt, sondern verlangt jetzt dieselbe
    // explizite Evidenz wie jeder andere Start (request.airSensorValid/
    // request.coolingSensorValid) - ohne sie bleibt der Ersatzlauf
    // fail-closed Blocked.
    if (decision.after.activeManualRun.has_value()) {
        const auto outcome = startSensorSelectionOutcome(
            decision.after.activeManualRun->values.sensorMode, false, false,
            request.airSensorValid, request.coolingSensorValid,
            decision.after.runRevision);
        decision.after.sensorSelectionRuntime = outcome.runtime;
        decision.after.sensorSelection = outcome.persisted;
    }
    static_cast<void>(addEffect(decision, CommandEffect::RunAborted));
    static_cast<void>(
        addEffect(decision, CommandEffect::SafePeltierStopRequested));
    static_cast<void>(addEffect(decision, CommandEffect::FanRunOnRequired));
    if (request.option == StopOption::AbortAndCool) {
        static_cast<void>(addEffect(decision, CommandEffect::ManualRunStarted));
        static_cast<void>(addEffect(decision, CommandEffect::RunStarted));
    }
}
}  // namespace
void decideStopInto(const RunCommandState& current, const StopRequest& request,
                    CommandDecision& destination) {
    decideStopIntoCore(current, request, destination);
}
void decideStopInto(const RunCommandState& current, const StopRequest& request,
                    CommandDecisionView& destination) {
    decideStopIntoCore(current, request, destination);
}

CommandDecision decideStop(const RunCommandState& current,
                           const StopRequest& request) {
    CommandDecision decision;
    decideStopInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideCompletionIntoCore(const RunCommandState& current,
                              const CompletionRequest& request,
                              Decision& destination) {
    const auto kind = request.startCooling ? CommandKind::CoolAfterCompletion
                                           : CommandKind::AcknowledgeCompletion;
    beginDecisionInto(current, request.envelope, kind, destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireRunRevision(decision)) {
        return;
    }
    if (current.processState.state != ProcessState::Completed) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }

    std::optional<ManualRunPlan> coolingPlan;
    if (request.startCooling) {
        if (!request.safetyAllowsCooling) {
            decision.status = CommandStatus::SafetyRejected;
            return;
        }
        if (!request.coolingPlan.has_value()) {
            decision.status = CommandStatus::ContextMissing;
            return;
        }
        coolingPlan = makeManualPlan(*request.coolingPlan, request.envelope);
        if (!coolingPlan.has_value()) {
            decision.status = CommandStatus::InvalidInput;
            return;
        }
    }

    if (!requireRevisionCapacity(decision, decision.before.runRevision)) {
        return;
    }

    auto& candidate = decision.after;
    if (!applyTransition(candidate, ProcessEvent::AcknowledgeCompletion,
                         request.envelope.monotonicMillis, nullptr)) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }
    clearActiveRunState(candidate);
    if (coolingPlan.has_value() &&
        !installManualRun(candidate, decision.envelope,
                          std::move(*coolingPlan))) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    if (!request.envelope.confirmed) {
        decision.status = CommandStatus::NotConfirmed;
        return;
    }

    beginMutation(decision);
    ++decision.after.runRevision;
    // #21, 6.5/6.14.6: siehe decideStop - derselbe Kuehl-Ersatzlauf-Fall
    // nach regulaerem Abschluss.
    if (decision.after.activeManualRun.has_value()) {
        const auto outcome = startSensorSelectionOutcome(
            decision.after.activeManualRun->values.sensorMode, false, false,
            request.airSensorValid, request.coolingSensorValid,
            decision.after.runRevision);
        decision.after.sensorSelectionRuntime = outcome.runtime;
        decision.after.sensorSelection = outcome.persisted;
    }
    static_cast<void>(
        addEffect(decision, CommandEffect::CompletionAcknowledged));
    if (request.startCooling) {
        static_cast<void>(addEffect(decision, CommandEffect::ManualRunStarted));
        static_cast<void>(addEffect(decision, CommandEffect::RunStarted));
    }
}
}  // namespace
void decideCompletionInto(const RunCommandState& current,
                          const CompletionRequest& request,
                          CommandDecision& destination) {
    decideCompletionIntoCore(current, request, destination);
}
void decideCompletionInto(const RunCommandState& current,
                          const CompletionRequest& request,
                          CommandDecisionView& destination) {
    decideCompletionIntoCore(current, request, destination);
}

CommandDecision decideCompletion(const RunCommandState& current,
                                 const CompletionRequest& request) {
    CommandDecision decision;
    decideCompletionInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideRunAdjustmentIntoCore(const RunCommandState& current,
                                 const RunAdjustmentCommandRequest& request,
                                 Decision& destination) {
    beginDecisionInto(current, request.envelope, CommandKind::AdjustRun,
                      destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireRunRevision(decision)) {
        return;
    }
    if (!adjustmentAllowedIn(current.processState.state) ||
        !current.activeProgramRun.has_value() ||
        !current.processRunSnapshot.has_value()) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }

    RunAdjustmentRequest adjustment;
    adjustment.targetTemperatureCelsius = request.targetTemperatureCelsius;
    adjustment.remainingDurationMinutes = request.remainingDurationMinutes;
    adjustment.confirmed = true;
    adjustment.source = changeSource(request.envelope.source);
    adjustment.reason = RunChangeReason::UserAdjustment;
    adjustment.timestamp.monotonicMillis = request.envelope.monotonicMillis;
    RunAdjustmentContext context;
    context.runActive = true;
    context.phaseContext = phaseContextFor(current.processState.state);
    const auto runDecision =
        current.activeProgramRun->decideAdjustment(adjustment, context);
    if (!runDecision.proposed()) {
        decision.status = mapAdjustmentStatus(runDecision.status);
        return;
    }

    if (!requireRevisionCapacity(decision, decision.before.runRevision)) {
        return;
    }

    const auto beforeValues = current.activeProgramRun->effectiveValues();
    const bool durationChanged = runDecision.revision.has_value() &&
                                 runDecision.revision->remainingDurationChanged;
    std::optional<std::uint32_t> observedDelta;
    if (durationChanged &&
        current.processState.state == ProcessState::Fermenting) {
        observedDelta = deriveFermentingSecondsDelta(
            current, request.envelope.monotonicMillis);
        if (!observedDelta.has_value()) {
            decision.status = CommandStatus::InvalidInput;
            return;
        }
    }
    auto& candidate = decision.after;
    if (durationChanged &&
        current.processState.state == ProcessState::Fermenting) {
        if (!observedDelta.has_value() ||
            !foldObservedRunSeconds(candidate, *observedDelta)) {
            decision.status = CommandStatus::InvalidInput;
            return;
        }
    }
    if (!candidate.activeProgramRun.has_value()) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    auto& adjustedRun = candidate.activeProgramRun.value();
    const auto applied = adjustedRun.applyAdjustment(runDecision);
    if (!applied.applied()) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    const auto afterValues = adjustedRun.effectiveValues();
    const bool targetChanged = beforeValues.targetTemperatureCelsius !=
                               afterValues.targetTemperatureCelsius;
    candidate.processRunSnapshot = makeProcessRunSnapshot(adjustedRun);
    if (!candidate.processRunSnapshot.has_value()) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    if (targetChanged &&
        current.processState.state != ProcessState::Fermenting &&
        !applyTransition(candidate, ProcessEvent::TargetChanged,
                         request.envelope.monotonicMillis,
                         &*candidate.processRunSnapshot)) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    decision.committedControlContextTransition =
        targetContextTransition(targetChanged);
    if (durationChanged &&
        current.processState.state == ProcessState::Fermenting) {
        candidate.processState.stateEnteredAtMillis =
            request.envelope.monotonicMillis;
        candidate.priorBootPhaseElapsed = TaggedPriorBootPhaseElapsed{
            ProcessState::Fermenting, PriorBootPhaseElapsed{0U, 0U}};
        candidate.nominalRecoveryAdjustment.reset();
        candidate.pendingRecoveryAnchor.reset();
        candidate.recoveryBootAnchorMonotonicMillis.reset();
        if (candidate.lastRecoveryEpisodeEvidence.has_value()) {
            supersedeUnbookedWeightedSegment(
                candidate.runProgress, candidate.lastRecoveryEpisodeEvidence
                                           ->weightedProgressSegmentId);
            candidate.lastRecoveryEpisodeEvidence->weightedProgressSegmentId
                .reset();
        }
    }

    if (!request.envelope.confirmed) {
        decision.status = CommandStatus::NotConfirmed;
        return;
    }

    beginMutation(decision);
    ++decision.after.runRevision;
    decision.adjustmentPreview = RunAdjustmentPreview{
        beforeValues,
        afterValues,
        current.processState.state,
        applied.effect == RunAdjustmentEffect::RestartTargetQualification,
        applied.effect ==
            RunAdjustmentEffect::ContinueFermentationWithoutRequalification,
    };
    static_cast<void>(addEffect(decision, CommandEffect::RunAdjusted));
}
}  // namespace
void decideRunAdjustmentInto(const RunCommandState& current,
                             const RunAdjustmentCommandRequest& request,
                             CommandDecision& destination) {
    decideRunAdjustmentIntoCore(current, request, destination);
}
void decideRunAdjustmentInto(const RunCommandState& current,
                             const RunAdjustmentCommandRequest& request,
                             CommandDecisionView& destination) {
    decideRunAdjustmentIntoCore(current, request, destination);
}

CommandDecision decideRunAdjustment(
    const RunCommandState& current,
    const RunAdjustmentCommandRequest& request) {
    CommandDecision decision;
    decideRunAdjustmentInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideApplyRecoveryTimeCorrectionIntoCore(
    const RunCommandState& current,
    const ApplyRecoveryTimeCorrectionRequest& request, Decision& decision) {
    beginDecisionInto(current, request.envelope,
                      CommandKind::ApplyRecoveryTimeCorrection, decision);
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireRunRevision(decision) ||
        !requireRecoveryEpisodeRevision(decision)) {
        return;
    }
    if (current.processState.state != ProcessState::Fermenting ||
        !current.priorBootPhaseElapsed.has_value() ||
        current.priorBootPhaseElapsed->taggedState !=
            ProcessState::Fermenting ||
        !current.priorBootPhaseElapsed->elapsed.upperBoundSeconds.has_value()) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }

    const auto currentAdjustment = current.nominalRecoveryAdjustment.has_value()
                                       ? *current.nominalRecoveryAdjustment
                                       : NominalRecoveryAdjustmentState{};
    if (current.nominalRecoveryAdjustment.has_value() &&
        currentAdjustment.lastAppliedEpisodeRevision ==
            current.recoveryEpisodeRevision) {
        decision.status =
            currentAdjustment.lastAppliedEpisodeDelta == request.secondsDelta
                ? CommandStatus::AlreadyProcessed
                : CommandStatus::NotAllowedInState;
        return;
    }

    if (request.secondsDelta > std::numeric_limits<std::uint32_t>::max() -
                                   currentAdjustment.cumulativeAppliedSeconds) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }
    const auto newCumulative =
        currentAdjustment.cumulativeAppliedSeconds + request.secondsDelta;
    const auto lower =
        static_cast<std::uint64_t>(
            current.priorBootPhaseElapsed->elapsed.lowerBoundSeconds) +
        newCumulative;
    if (lower > *current.priorBootPhaseElapsed->elapsed.upperBoundSeconds) {
        decision.status = CommandStatus::InvalidInput;
        return;
    }

    if (!request.envelope.confirmed) {
        decision.status = CommandStatus::NotConfirmed;
        return;
    }

    beginMutation(decision);
    decision.after.nominalRecoveryAdjustment = NominalRecoveryAdjustmentState{
        newCumulative, current.recoveryEpisodeRevision, request.secondsDelta};
}
}  // namespace

void decideApplyRecoveryTimeCorrectionInto(
    const RunCommandState& current,
    const ApplyRecoveryTimeCorrectionRequest& request,
    CommandDecision& destination) {
    decideApplyRecoveryTimeCorrectionIntoCore(current, request, destination);
}
void decideApplyRecoveryTimeCorrectionInto(
    const RunCommandState& current,
    const ApplyRecoveryTimeCorrectionRequest& request,
    CommandDecisionView& destination) {
    decideApplyRecoveryTimeCorrectionIntoCore(current, request, destination);
}

CommandDecision decideApplyRecoveryTimeCorrection(
    const RunCommandState& current,
    const ApplyRecoveryTimeCorrectionRequest& request) {
    CommandDecision decision;
    decideApplyRecoveryTimeCorrectionInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideAcknowledgeMessageIntoCore(const RunCommandState& current,
                                      const MessageCommandRequest& request,
                                      Decision& destination) {
    beginDecisionInto(current, request.envelope,
                      CommandKind::AcknowledgeMessage, destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireMessageRevision(decision)) {
        return;
    }
    auto* message = findMessage(decision.after, request.messageId);
    if (message == nullptr) {
        decision.status = CommandStatus::ContextMissing;
        return;
    }
    if (message->acknowledged) {
        decision.status = CommandStatus::NoChange;
        return;
    }
    if (!requireRevisionCapacity(decision, message->revision) ||
        !requireRevisionCapacity(decision, decision.after.messageRevision)) {
        return;
    }
    beginMutation(decision);
    message->acknowledged = true;
    ++message->revision;
    ++decision.after.messageRevision;
    static_cast<void>(addEffect(decision, CommandEffect::MessageAcknowledged));
}
}  // namespace
void decideAcknowledgeMessageInto(const RunCommandState& current,
                                  const MessageCommandRequest& request,
                                  CommandDecision& destination) {
    decideAcknowledgeMessageIntoCore(current, request, destination);
}
void decideAcknowledgeMessageInto(const RunCommandState& current,
                                  const MessageCommandRequest& request,
                                  CommandDecisionView& destination) {
    decideAcknowledgeMessageIntoCore(current, request, destination);
}

CommandDecision decideAcknowledgeMessage(const RunCommandState& current,
                                         const MessageCommandRequest& request) {
    CommandDecision decision;
    decideAcknowledgeMessageInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideMuteMessageIntoCore(const RunCommandState& current,
                               const MessageCommandRequest& request,
                               Decision& destination) {
    beginDecisionInto(current, request.envelope, CommandKind::MuteMessage,
                      destination);
    auto& decision = destination;
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireMessageRevision(decision)) {
        return;
    }
    auto* message = findMessage(decision.after, request.messageId);
    if (message == nullptr) {
        decision.status = CommandStatus::ContextMissing;
        return;
    }
    if (message->acousticMuted) {
        decision.status = CommandStatus::NoChange;
        return;
    }
    if (!requireRevisionCapacity(decision, message->revision) ||
        !requireRevisionCapacity(decision, decision.after.messageRevision)) {
        return;
    }
    beginMutation(decision);
    message->acousticMuted = true;
    ++message->revision;
    ++decision.after.messageRevision;
    static_cast<void>(addEffect(decision, CommandEffect::AcousticMuted));
}
}  // namespace
void decideMuteMessageInto(const RunCommandState& current,
                           const MessageCommandRequest& request,
                           CommandDecision& destination) {
    decideMuteMessageIntoCore(current, request, destination);
}
void decideMuteMessageInto(const RunCommandState& current,
                           const MessageCommandRequest& request,
                           CommandDecisionView& destination) {
    decideMuteMessageIntoCore(current, request, destination);
}

CommandDecision decideMuteMessage(const RunCommandState& current,
                                  const MessageCommandRequest& request) {
    CommandDecision decision;
    decideMuteMessageInto(current, request, decision);
    return decision;
}

namespace {
template <typename Decision>
void decideApplySensorSelectionActionIntoCore(
    const RunCommandState& current,
    const SensorSelectionCommandRequest& request,
    const CrossRolePlausibilityContext& plausibility, Decision& decision) {
    beginDecisionInto(current, request.envelope,
                      CommandKind::ApplySensorSelectionAction, decision);
    RestoreRejectedAfter<Decision> const rollback{decision, current};
    if (!requireRunRevision(decision)) {
        return;
    }
    if (!current.activeProgramRun.has_value() &&
        !current.activeManualRun.has_value()) {
        decision.status = CommandStatus::NotAllowedInState;
        return;
    }
    if (current.activeRunId.empty() ||
        !current.activeRunSensorMode.has_value()) {
        decision.status = CommandStatus::ContextMissing;
        return;
    }
    // 6.14.1 Aktionsspezifische Matrix bei criticalSafetyEventPending:
    // ContinueWithAir/ReturnToProduct enden hier fail-closed, bevor der
    // Automat ueberhaupt aufgerufen wird - kein Ausweg aus einer offenen
    // Sicherheitslage ueber eine Komfortaktion. RecheckProduct darf die reine
    // Pruefung ausfuehren (unten); eine daraus entstehende Mutation wird dort
    // verworfen.
    if (current.criticalSafetyEventPending &&
        (request.action == SensorSelectionUserAction::ContinueWithAir ||
         request.action == SensorSelectionUserAction::ReturnToProduct)) {
        decision.status = CommandStatus::SafetyRejected;
        decision.sensorSelectionApplyStatus =
            SensorSelectionApplyStatus::InvalidDecision;
        return;
    }

    const auto view = sensorSelectionViewFrom(current);
    SensorSelectionDecision selectionDecision;
    selectionDecision.expected = view;
    selectionDecision.program = sensorSelectionProgramContextFor(current);
    selectionDecision.plausibility = plausibility;
    selectionDecision.userAction = request.action;

    const auto mutation = applySensorSelectionDecision(
        view, selectionDecision, request.envelope.monotonicMillis);
    decision.sensorSelectionApplyStatus = mutation.status;

    if (current.criticalSafetyEventPending &&
        request.action == SensorSelectionUserAction::RecheckProduct &&
        mutation.status != SensorSelectionApplyStatus::NoChange) {
        // Pruefung durfte laufen (6.14.1); jede daraus entstehende Modus-
        // oder Permissionmutation bleibt bei offenem kritischem Safety-
        // Ereignis verworfen - kein Write, kein RAM-Apply.
        decision.status = CommandStatus::SafetyRejected;
        return;
    }

    switch (mutation.status) {
        case SensorSelectionApplyStatus::NoChange:
            decision.status = CommandStatus::NoChange;
            return;
        case SensorSelectionApplyStatus::AppliedPersistentCandidate:
        case SensorSelectionApplyStatus::AppliedRamOnly: {
            // Korrekturauftrag Befund 1: gemeinsamer mechanischer
            // Mutationshelfer mit dem automatischen Pfad (siehe
            // run_persistence_coordinator.cpp::persistSensorSelection).
            applySensorSelectionMutation(decision.after, mutation);
            if (mutation.event.has_value() &&
                resolveControlSensorRoleTransition(
                    decision.before.processState.state,
                    decision.before.activeRunSensorMode,
                    decision.after.processState.state,
                    decision.after.activeRunSensorMode)
                    .has_value() &&
                !applySensorRoleChangeQualificationReset(
                    decision.after, request.envelope.monotonicMillis)) {
                decision.status = CommandStatus::InvalidInput;
                return;
            }
            if (!request.envelope.confirmed) {
                decision.status = CommandStatus::NotConfirmed;
                return;
            }
            beginMutation(decision);
            if (mutation.event.has_value()) {
                decision.sensorSelectionEvent = mutation.event;
                decision.committedControlContextTransition =
                    resolveControlSensorRoleTransition(
                        decision.before.processState.state,
                        decision.before.activeRunSensorMode,
                        decision.after.processState.state,
                        decision.after.activeRunSensorMode);
            } else if (mutation.notice.has_value()) {
                decision.sensorSelectionNotice = mutation.notice;
            }
            // Permission-Uebergang statt Ursachenliste: anders als im
            // automatischen Pfad (persistSensorSelection, genau sechs
            // bekannte Ursachen) kann der manuelle Pfad ueber
            // ManualUserFallback/ManualUserReturn ebenfalls Blocked<->Allowed
            // aendern - eine Ursachenliste wuerde diese Uebergaenge verfehlen.
            // #21, 6.14.4: der Effekt transportiert ausschliesslich, dass
            // peltierPermission sich geaendert hat, keine direkte
            // Aktorfreigabe.
            if (decision.before.sensorSelectionRuntime.permission !=
                mutation.runtime.permission) {
                const auto effect =
                    mutation.runtime.permission ==
                            SensorPeltierPermission::Blocked
                        ? CommandEffect::SensorSelectionPermissionBlocked
                        : CommandEffect::SensorSelectionPermissionRestored;
                static_cast<void>(addEffect(decision, effect));
            }
            return;
        }
        case SensorSelectionApplyStatus::StaleDecision:
        case SensorSelectionApplyStatus::InvalidDecision:
        case SensorSelectionApplyStatus::InvalidContext:
        case SensorSelectionApplyStatus::TimeWentBackwards:
        case SensorSelectionApplyStatus::CapacityReached:
            decision.status = mapSensorSelectionRejection(mutation.status);
            return;
    }
    decision.status = CommandStatus::InvalidInput;
}
}  // namespace

void decideApplySensorSelectionActionInto(
    const RunCommandState& current,
    const SensorSelectionCommandRequest& request,
    const CrossRolePlausibilityContext& plausibility,
    CommandDecision& destination) {
    decideApplySensorSelectionActionIntoCore(current, request, plausibility,
                                             destination);
}
void decideApplySensorSelectionActionInto(
    const RunCommandState& current,
    const SensorSelectionCommandRequest& request,
    const CrossRolePlausibilityContext& plausibility,
    CommandDecisionView& destination) {
    decideApplySensorSelectionActionIntoCore(current, request, plausibility,
                                             destination);
}

CommandDecision decideApplySensorSelectionAction(
    const RunCommandState& current,
    const SensorSelectionCommandRequest& request,
    const CrossRolePlausibilityContext& plausibility) {
    CommandDecision decision;
    decideApplySensorSelectionActionInto(current, request, plausibility,
                                         decision);
    return decision;
}

namespace {
template <typename Decision, typename Before>
CommandStatus validateRunCommandCore(const RunCommandState& current,
                                     const Decision& decision,
                                     const Before& before) {
    if (containsProcessedCommand(current, decision.envelope.id)) {
        return CommandStatus::AlreadyProcessed;
    }
    if (current.criticalSafetyEventPending &&
        isRunComfortCommand(decision.kind)) {
        return CommandStatus::SafetyRejected;
    }
    if (!decision.proposed() ||
        current.commandSequence != before.commandSequence ||
        !equalProcessRuntimeState(current.processState, before.processState) ||
        current.runRevision != before.runRevision ||
        current.messageRevision != before.messageRevision ||
        current.faultRevision != before.faultRevision ||
        current.criticalSafetyEventPending !=
            before.criticalSafetyEventPending ||
        current.activeRunId != before.activeRunId ||
        current.activeRunSensorMode != before.activeRunSensorMode ||
        // #21, 6.14.2 (Review-Blocking 1): ohne diese zwei Felder wuerde ein
        // zwischen Entscheidung und Anwendung durch eine parallele
        // automatische Bewertung veraenderter Auswahlzustand (z. B. ein
        // inzwischen eingetretener SafeLocked-Zustand) von einer noch auf
        // dem alten Zustand basierenden Kommandoentscheidung stillschweigend
        // ueberschrieben - ein Sicherheits-Lock koennte verloren gehen. Gilt
        // fuer jeden CommandKind, nicht nur ApplySensorSelectionAction.
        current.sensorSelectionRuntime != before.sensorSelectionRuntime ||
        current.sensorSelection != before.sensorSelection ||
        current.recoveryEpisodeRevision != before.recoveryEpisodeRevision ||
        decision.after.commandSequence != current.commandSequence + 1U) {
        return CommandStatus::StaleState;
    }

    return CommandStatus::Applied;
}
}  // namespace
CommandApplyGuard::CommandApplyGuard(const RunCommandState& s)
    : processState(s.processState),
      commandSequence(s.commandSequence),
      runRevision(s.runRevision),
      messageRevision(s.messageRevision),
      faultRevision(s.faultRevision),
      criticalSafetyEventPending(s.criticalSafetyEventPending),
      activeRunSensorMode(s.activeRunSensorMode),
      sensorSelectionRuntime(s.sensorSelectionRuntime),
      sensorSelection(s.sensorSelection),
      recoveryEpisodeRevision(s.recoveryEpisodeRevision) {
    activeRunId.size = s.activeRunId.size();
    activeRunId.valid = activeRunId.size <= activeRunId.bytes.size();
    if (activeRunId.valid) {
        std::copy(s.activeRunId.begin(), s.activeRunId.end(),
                  activeRunId.bytes.begin());
    }
}
CommandStatus validateRunCommand(const RunCommandState& current,
                                 const CommandDecision& d) {
    return validateRunCommandCore(current, d, d.before);
}
CommandStatus validateRunCommand(const RunCommandState& current,
                                 const CommandDecisionView& d) {
    return validateRunCommandCore(current, d, d.guard);
}
CommandStatus applyRunCommand(RunCommandState& current,
                              const CommandDecision& d) {
    auto status = validateRunCommand(current, d);
    if (status == CommandStatus::Applied) {
        current = d.after;
    }
    return status;
}
CommandStatus applyRunCommand(RunCommandState& current,
                              const CommandDecisionView& d) {
    auto status = validateRunCommand(current, d);
    if (status == CommandStatus::Applied) {
        current = std::move(d.after);
    }
    return status;
}

const RuntimeMessage* highestPriorityActiveMessage(
    const RunCommandState& state) {
    const RuntimeMessage* highest = nullptr;
    for (std::size_t index = 0U; index < state.messageCount; ++index) {
        const auto& candidate = state.messages[index];
        if (!candidate.active || candidate.resolved) {
            continue;
        }
        if (highest == nullptr ||
            static_cast<std::uint8_t>(candidate.messageClass) >
                static_cast<std::uint8_t>(highest->messageClass) ||
            (candidate.messageClass == highest->messageClass &&
             candidate.priority > highest->priority)) {
            highest = &candidate;
        }
    }
    return highest;
}

}  // namespace fermentation
