#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include "run_commands.hpp"
#include "run_recovery_types.hpp"

namespace fermentation {

class RuntimeConfigurationReadLease;

enum class FreshStartSnapshotProvenanceStatus : std::uint8_t {
    Absent,
    Present,
    InvalidSource,
};

// Narrow #106 provenance type. It carries only whether a valid snapshot was
// obtained from the existing runtime configuration lease; it is not a Safety
// capability and never authorizes an actuator.
class FreshStartSnapshotProvenance {
   public:
    [[nodiscard]] static FreshStartSnapshotProvenance absent();
    [[nodiscard]] static FreshStartSnapshotProvenance fromRuntimeLease(
        const RuntimeConfigurationReadLease& lease);
    [[nodiscard]] FreshStartSnapshotProvenanceStatus status() const noexcept {
        return status_;
    }
    [[nodiscard]] bool present() const noexcept {
        return status_ == FreshStartSnapshotProvenanceStatus::Present;
    }
    [[nodiscard]] bool invalidSource() const noexcept {
        return status_ == FreshStartSnapshotProvenanceStatus::InvalidSource;
    }
    [[nodiscard]] std::optional<InnerFanDraftMode> innerFanMode()
        const noexcept {
        return innerFanMode_;
    }
    [[nodiscard]] const ActuatorPlannerParameters& snapshot() const noexcept {
        return snapshot_;
    }

   private:
    FreshStartSnapshotProvenance(
        FreshStartSnapshotProvenanceStatus status,
        std::optional<ActuatorPlannerParameters> snapshot,
        std::optional<InnerFanDraftMode> innerFanMode = std::nullopt)
        : status_(status),
          snapshot_(snapshot.value_or(ActuatorPlannerParameters{})),
          innerFanMode_(innerFanMode) {}

    FreshStartSnapshotProvenanceStatus status_{
        FreshStartSnapshotProvenanceStatus::Absent};
    ActuatorPlannerParameters snapshot_{};
    std::optional<InnerFanDraftMode> innerFanMode_;
};

inline constexpr std::size_t kMaximumPersistedRunCommandIds = 32U;
inline constexpr std::size_t kMaximumRunPersistencePayloadBytes = 8192U;
inline constexpr std::uint16_t kDefaultRunCheckpointIntervalMinutes = 5U;
inline constexpr std::uint16_t kMinimumRunCheckpointIntervalMinutes = 1U;
inline constexpr std::uint16_t kMaximumRunCheckpointIntervalMinutes = 60U;

// Single source of truth for both head- and checkpoint-record schema
// versioning (#21, 6.12/6.14.1). New writes always stamp
// kCurrentRunPersistenceSchema; every read path (head, checkpoint reference,
// checkpoint payload) must accept every version knownRunPersistenceSchema
// reports, not just the current one, so a not-yet-migrated schema-1 slot
// written before this PR stays decodable across the upgrade boundary.
// Schema 3 (#18): PendingRecoveryAnchor, recoveryBootAnchorMonotonicMillis,
// RunProgressState, RecoveryEpisodeEvidence, RecoveryTemperatureEvidence,
// TaggedPriorBootPhaseElapsed, NominalRecoveryAdjustmentState,
// recoveryEpisodeRevision (5.28). RunCheckpointTrigger moved to
// run_recovery_types.hpp, transitively still visible here.
// Schema 4 (#144): lossless 64-bit neutral run-source provenance and the
// committed command-id high-water field in RunPersistenceHead.
// Schema 5 (#152): explicit ProgramRun source discrimination and the
// truthful, catalog-independent ManualTimed source payload.
// Schema 6 (#157/#106): immutable per-run actuator planner snapshot.
// Schema 7: optional configuration-only inner fan mode.
inline constexpr std::uint32_t kCurrentRunPersistenceSchema = 7U;
[[nodiscard]] bool knownRunPersistenceSchema(std::uint32_t schemaVersion);

enum class RunCheckpointVariant : std::uint8_t {
    ProgramRun = 1U,
    ManualRun = 2U,
    NoActiveRun = 3U,
};

struct RunCheckpointTime {
    std::uint64_t monotonicMillis{0U};
    std::optional<std::int64_t> utcUnixSeconds;
};

// Technical records shared by the persistence codec and store protocol. They
// deliberately contain no application/coordinator lifetime state.
struct RunCheckpointReference {
    std::uint8_t slot{0U};
    std::uint32_t schemaVersion{0U};
    std::uint64_t storageEpoch{0U};
    std::uint64_t checkpointRevision{0U};
    std::uint32_t payloadLength{0U};
    std::uint32_t payloadCrc{0U};
    RunCheckpointVariant variant{RunCheckpointVariant::NoActiveRun};
};

enum class RunPersistenceHeadState : std::uint8_t {
    Prepared = 1U,
    Committed = 2U,
};

enum class RunPersistenceMutationKind : std::uint8_t {
    Command = 1U,
    Transition = 2U,
    SensorSelection = 3U,
    Recovery = 4U,
};

struct RunPersistenceHead {
    RunPersistenceHeadState state{RunPersistenceHeadState::Prepared};
    std::uint64_t revision{0U};
    RunCheckpointReference current;
    std::optional<RunCheckpointReference> fallback;
    std::optional<RunCheckpointReference> preparedCurrent;
    std::optional<RunCheckpointReference> preparedFallback;
    RunCheckpointReference target;
    RunPersistenceMutationKind mutationKind{
        RunPersistenceMutationKind::Command};
    std::optional<CommandId> commandId;
    // Present for established schema-4 identity spaces. It is absent for
    // legacy heads and remains absent when such a head is passively rewritten;
    // the coordinator, not the isolated codec, owns historical monotonicity.
    std::optional<CommandId> commandIdHighWater;
    std::uint32_t oldRunRevision{0U};
    std::uint32_t newRunRevision{0U};
    std::uint32_t oldTransitionSequence{0U};
    std::uint32_t newTransitionSequence{0U};
    std::string bytes;
};

enum class AuthorizedRunEpochHandoffPhase : std::uint8_t {
    Pending,
    Committed,
    Consumed,
};

// Application-owned proof that the configuration recovery owner completed
// the immediately preceding StorageEpoch reset. It deliberately carries no
// reset token, run data, command identity, or caller-selected foreign epoch.
// Construction is private: only ConfigurationRecoveryService can mint this
// capability from canonical configuration-reset evidence. The phase is
// advanced only by that owner after the corresponding coordinator evidence has
// been received. The coordinator still validates the epoch relation and the
// complete run-store graph.
class AuthorizedRunEpochHandoffProof {
   public:
    [[nodiscard]] device_platform::StorageEpoch previousEpoch() const noexcept {
        return previousEpoch_;
    }
    [[nodiscard]] device_platform::StorageEpoch currentEpoch() const noexcept {
        return currentEpoch_;
    }
    [[nodiscard]] AuthorizedRunEpochHandoffPhase phase() const noexcept {
        return phase_;
    }

   private:
    friend class ConfigurationRecoveryService;
    friend class RunPersistenceCoordinator;
    friend class RunPersistenceCoordinatorTestAccess;

    AuthorizedRunEpochHandoffProof(device_platform::StorageEpoch previousEpoch,
                                   device_platform::StorageEpoch currentEpoch,
                                   AuthorizedRunEpochHandoffPhase phase)
        : previousEpoch_(previousEpoch),
          currentEpoch_(currentEpoch),
          phase_(phase) {}

    void promoteToCommitted() noexcept {
        phase_ = AuthorizedRunEpochHandoffPhase::Committed;
    }
    void markConsumed() noexcept {
        phase_ = AuthorizedRunEpochHandoffPhase::Consumed;
    }

    device_platform::StorageEpoch previousEpoch_;
    device_platform::StorageEpoch currentEpoch_;
    AuthorizedRunEpochHandoffPhase phase_{
        AuthorizedRunEpochHandoffPhase::Pending};
};

// These evidence values are private capabilities of the existing
// coordinator/configuration handoff. They cannot be fabricated by an adapter
// and carry only the epoch binding needed by the next owner phase.
class AuthorizedRunEpochHandoffSlotsPrepared {
   public:
    [[nodiscard]] device_platform::StorageEpoch previousEpoch() const noexcept {
        return previousEpoch_;
    }
    [[nodiscard]] device_platform::StorageEpoch currentEpoch() const noexcept {
        return currentEpoch_;
    }

   private:
    friend class RunPersistenceCoordinator;
    friend class ConfigurationRecoveryService;
    friend class RunPersistenceCoordinatorTestAccess;

    AuthorizedRunEpochHandoffSlotsPrepared(
        device_platform::StorageEpoch previousEpoch,
        device_platform::StorageEpoch currentEpoch)
        : previousEpoch_(previousEpoch), currentEpoch_(currentEpoch) {}

    device_platform::StorageEpoch previousEpoch_;
    device_platform::StorageEpoch currentEpoch_;
};

class AuthorizedRunEpochHandoffHeadFinalized {
   public:
    [[nodiscard]] device_platform::StorageEpoch previousEpoch() const noexcept {
        return previousEpoch_;
    }
    [[nodiscard]] device_platform::StorageEpoch currentEpoch() const noexcept {
        return currentEpoch_;
    }

   private:
    friend class RunPersistenceCoordinator;
    friend class ConfigurationRecoveryService;
    friend class RunPersistenceCoordinatorTestAccess;

    AuthorizedRunEpochHandoffHeadFinalized(
        device_platform::StorageEpoch previousEpoch,
        device_platform::StorageEpoch currentEpoch)
        : previousEpoch_(previousEpoch), currentEpoch_(currentEpoch) {}

    device_platform::StorageEpoch previousEpoch_;
    device_platform::StorageEpoch currentEpoch_;
};

// Deliberately only the run-domain projection. Messages, fault/safety state,
// command-session state and journal history are outside Issue #17.
struct RunPersistenceSnapshot {
    RunCheckpointVariant variant{RunCheckpointVariant::NoActiveRun};
    RunCheckpointTrigger trigger{RunCheckpointTrigger::Command};
    std::uint64_t checkpointMonotonicMillis{0U};
    std::uint16_t intervalMinutes{kDefaultRunCheckpointIntervalMinutes};
    std::string activeRunId;
    std::optional<RunSensorMode> activeRunSensorMode;
    // Persisted sensor-selection provenance (#21, 6.12). Present iff variant
    // != NoActiveRun. Schema-1 decode maps the absent wire field to the
    // LegacyUnknown/None/0 sentinel so the common active-snapshot contract
    // requires this field for legacy restores as well.
    std::optional<PersistedSensorSelectionState> sensorSelection;
    std::optional<RunProgramSnapshot> program;
    std::array<RunRevision, kMaximumRunRevisions> revisions{};
    std::size_t revisionCount{0U};
    std::optional<ManualRunPlan> manual;
    std::optional<ProcessRunSnapshot> processRunSnapshot;
    std::optional<ActuatorPlannerParameters> actuatorPlannerParametersSnapshot;
    std::optional<InnerFanDraftMode> innerFanModeSnapshot;
    ProcessRuntimeState processState;
    std::uint32_t runRevision{0U};
    std::array<CommandId, kMaximumPersistedRunCommandIds>
        persistedRunCommandIds{};
    std::size_t persistedRunCommandCount{0U};
    // Schema 3 (#18). Nur gueltig gemaess validateRunPersistenceSnapshot()
    // (5.14): pendingRecoveryAnchor/recoveryBootAnchorMonotonicMillis nur bei
    // RecoveryEvaluation eines aktiven Runs (Punkt 2) oder bei einem bereits
    // resumten Lauf mit noch offener Zeitbewertung (Punkt 3); alle sechs
    // Recovery-/Progressfelder (inkl. runProgress.weightedProgress) sind bei
    // NoActiveRun zwingend nullopt (Punkt 6). recoveryTemperatureEvidence ist
    // davon bewusst ausgenommen (5.20: laufend fortgeschrieben, kein
    // laufgebundenes Diagnosefeld).
    std::optional<PendingRecoveryAnchor> pendingRecoveryAnchor;
    std::optional<std::uint64_t> recoveryBootAnchorMonotonicMillis;
    RecoveryTemperatureEvidence recoveryTemperatureEvidence;
    std::optional<RecoveryEpisodeEvidence> lastRecoveryEpisodeEvidence;
    std::optional<TaggedPriorBootPhaseElapsed> priorBootPhaseElapsed;
    std::optional<NominalRecoveryAdjustmentState> nominalRecoveryAdjustment;
    std::uint32_t recoveryEpisodeRevision{0U};
    RunProgressState runProgress;
};

struct RunPersistenceRawRecord {
    std::string bytes;
    RunPersistenceSnapshot snapshot;
    std::uint64_t checkpointRevision{0U};
    std::optional<std::int64_t> utcUnixSeconds;
};

[[nodiscard]] bool isPersistedRunCommand(CommandKind kind);
[[nodiscard]] bool validateRunPersistenceSnapshot(
    const RunPersistenceSnapshot& snapshot);
[[nodiscard]] bool validateRunPersistenceSnapshotForSchema(
    const RunPersistenceSnapshot& snapshot, std::uint32_t schemaVersion);

// A projection is constructed only from the canonical candidate state. The
// separate durable ID window is supplied by the coordinator and never copied
// from RunCommandState's mixed in-memory window.
[[nodiscard]] std::optional<RunPersistenceSnapshot> makeRunPersistenceSnapshot(
    const RunCommandState& state,
    const std::array<CommandId, kMaximumPersistedRunCommandIds>& ids,
    std::size_t idCount, RunCheckpointTrigger trigger,
    const RunCheckpointTime& time, std::uint16_t intervalMinutes);

[[nodiscard]] bool makeRunPersistenceSnapshotInto(
    const RunCommandState& state,
    const std::array<CommandId, kMaximumPersistedRunCommandIds>& ids,
    std::size_t idCount, RunCheckpointTrigger trigger,
    const RunCheckpointTime& time, std::uint16_t intervalMinutes,
    RunPersistenceSnapshot& destination);

// Technical restoration only: reconstructs exactly the run projection. It
// does not make recovery, boot, fault or safety decisions.
[[nodiscard]] std::optional<RunCommandState> restoreRunPersistenceSnapshot(
    const RunPersistenceSnapshot& snapshot);

[[nodiscard]] bool restoreRunPersistenceSnapshotInto(
    const RunPersistenceSnapshot& snapshot, RunCommandState& destination);

}  // namespace fermentation
