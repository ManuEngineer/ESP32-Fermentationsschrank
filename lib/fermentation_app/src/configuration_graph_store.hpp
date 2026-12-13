#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "configuration_bootstrap.hpp"
#include "configuration_bootstrap_store.hpp"
#include "configuration_graph.hpp"
#include "configuration_mutation_coordinator.hpp"
#include "state_store.hpp"
#include "time_zone_resolver.hpp"

namespace fermentation {

enum class ConfigurationGraphLoadStatus : std::uint8_t {
    ConfigurationGraphAvailable,
    ConfigurationGraphUnavailable,
    ConfigurationGraphUnavailableOtherEpoch,
    ConfigurationGraphIntegrityFailure,
    UnsupportedNewerConfigurationSchema,
    RootReadError,
    RootCapacityError,
    RecordReadError,
    RecordCapacityError,
};

struct ConfigurationGraphDiagnostics {
    std::uint32_t notFoundSlots{0U};
    std::uint32_t invalidCandidates{0U};
    std::uint32_t exactDuplicateRecords{0U};
    std::uint32_t skippedHigherRoots{0U};
    std::uint32_t otherEpochSlots{0U};
    std::uint32_t corruptRootSlots{0U};
    std::uint32_t unsupportedNewerSchemaSlots{0U};
    bool fallbackUsed{false};
    bool unusableFallback{false};
    bool identicalRootTie{false};
    bool persistentIdentityCollision{false};
    bool globalScanBlocker{false};
};

struct ConfigurationGraphLoadResult {
    ConfigurationGraphLoadStatus status{
        ConfigurationGraphLoadStatus::ConfigurationGraphUnavailable};
    std::optional<LoadedConfigurationGraph> graph;
    ConfigurationGraphDiagnostics diagnostics;
};

enum class ConfigurationScanStatus : std::uint8_t {
    Success,
    ReadError,
    CapacityError,
    UnsupportedNewerConfigurationSchema,
    PersistentConfigurationIdentityCollision,
    ConfigurationGraphEnvelopeOrCrcFailure,
    ConfigurationGraphReferenceFailure,
    ConfigurationGraphSemanticFailure,
    ConfigurationGraphIntegrityFailure,
    HighWaterOverflow,
    ActiveBasisMismatch,
};

struct ConfigurationHighWaterMarks {
    UserConfigurationRevision userConfiguration;
    ServiceConfigurationRevision serviceConfiguration;
    ProgramCatalogRevision programCatalog;
    ConfigurationManifestGeneration manifest;
    ConfigurationRootSequence root;
};

struct ConfigurationValidationScanResult {
    ConfigurationScanStatus status{ConfigurationScanStatus::ReadError};
    ConfigurationHighWaterMarks highWater;
    ConfigurationGraphDiagnostics diagnostics;
};

struct ConfigurationChangeMask {
    bool userConfiguration{false};
    bool serviceConfiguration{false};
    bool programCatalog{false};
};

enum class ConfigurationSlotPlanStatus : std::uint8_t {
    Success,
    NoUnreferencedSlotAvailable,
    HighWaterOverflow,
    InvalidCanonicalGraph,
};

struct ConfigurationSlotPlan {
    std::optional<device_platform::SlotId> userConfigurationSlot;
    std::optional<device_platform::SlotId> serviceConfigurationSlot;
    std::optional<device_platform::SlotId> programCatalogSlot;
    device_platform::SlotId manifestSlot;
    device_platform::SlotId rootSlot;
    std::optional<UserConfigurationRevision> userConfigurationRevision;
    std::optional<ServiceConfigurationRevision> serviceConfigurationRevision;
    std::optional<ProgramCatalogRevision> programCatalogRevision;
    ConfigurationManifestGeneration manifestGeneration;
    ConfigurationRootSequence rootSequence;
};

struct ConfigurationSlotPlanResult {
    ConfigurationSlotPlanStatus status{
        ConfigurationSlotPlanStatus::InvalidCanonicalGraph};
    std::optional<ConfigurationSlotPlan> plan;
};

struct ConfigurationCommitCandidate {
    std::shared_ptr<const UserConfiguration> userConfiguration;
    std::shared_ptr<const ServiceConfiguration> serviceConfiguration;
    std::shared_ptr<const ProgramCatalog> programCatalog;
};

enum class ConfigurationCommitPrepareStatus : std::uint8_t {
    Success,
    Conflict,
    InvalidCandidate,
    PersistenceFailure,
    CapacityFailure,
    IntegrityFailure,
    IdentityCollision,
    UnsupportedNewerSchema,
    HighWaterOverflow,
    NoUnreferencedSlotAvailable,
};

struct PreparedConfigurationCommit {
    LoadedConfigurationGraph oldGraph;
    LoadedConfigurationGraph newGraph;
    ConfigurationChangeMask changes;
    ConfigurationSlotPlan slotPlan;
    std::string manifestRecordBytes;
    std::string rootRecordBytes;
    std::optional<std::string> previousTargetRootRecordBytes;
};

struct ConfigurationCommitPrepareResult {
    ConfigurationCommitPrepareStatus status{
        ConfigurationCommitPrepareStatus::PersistenceFailure};
    std::optional<PreparedConfigurationCommit> prepared;
};

enum class ConfigurationCommitExecutionStatus : std::uint8_t {
    Activated,
    WriteFailure,
    CapacityFailure,
    RecordOutcomeIndeterminate,
    CommitIndeterminate,
    RuntimeFailure,
};

enum class ConfigurationCommitFailurePhase : std::uint8_t {
    UserDocument,
    ServiceDocument,
    ProgramDocument,
    Manifest,
    TargetGraphVerification,
    Root,
    RootVerification,
};

enum class ConfigurationCommitResolutionCause : std::uint8_t {
    None,
    RootReadError,
    RootCapacityError,
    GraphReadError,
    GraphCapacityError,
    GraphEnvelopeOrCrcFailure,
    GraphReferenceFailure,
    GraphSemanticFailure,
    GraphIntegrityFailure,
    IdentityCollision,
    UnsupportedNewerSchema,
    AmbiguousRootOutcome,
};

struct ConfigurationCommitExecutionResult {
    ConfigurationCommitExecutionStatus status{
        ConfigurationCommitExecutionStatus::WriteFailure};
    ConfigurationCommitFailurePhase phase{
        ConfigurationCommitFailurePhase::Root};
    ConfigurationCommitResolutionCause resolutionCause{
        ConfigurationCommitResolutionCause::None};
};

enum class ConfigurationCommitResolutionStatus : std::uint8_t {
    ResolutionRecoveredOld,
    ResolutionRecoveredNew,
    ResolutionStillIndeterminate,
    ResolutionRuntimeFailure,
};

struct ConfigurationCommitResolutionResult {
    ConfigurationCommitResolutionStatus status{
        ConfigurationCommitResolutionStatus::ResolutionStillIndeterminate};
    ConfigurationCommitResolutionCause cause{
        ConfigurationCommitResolutionCause::AmbiguousRootOutcome};
};

enum class InitialConfigurationPrepareStatus : std::uint8_t {
    Success,
    InvalidCandidate,
    PersistenceFailure,
    CapacityFailure,
    IntegrityFailure,
    UnsupportedNewerSchema,
    NoSafeSlotAvailable,
};

struct PreparedInitialConfigurationGraph {
    LoadedConfigurationGraph graph;
    ConfigurationSlotPlan slotPlan;
    std::string manifestRecordBytes;
    std::string rootRecordBytes;
    std::optional<std::string> previousTargetRootRecordBytes;
    struct PreviousRecordDescriptor {
        bool wasNotFound{true};
        device_platform::RecordTypeId recordType;
        std::uint32_t schemaVersion{0U};
        device_platform::StorageEpoch storageEpoch;
        std::uint64_t versionValue{0U};
        std::size_t recordLength{0U};
        std::uint32_t payloadLength{0U};
    };
    PreviousRecordDescriptor previousTargetUserRecord;
    PreviousRecordDescriptor previousTargetServiceRecord;
    PreviousRecordDescriptor previousTargetProgramRecord;
    std::optional<std::string> previousTargetManifestRecordBytes;
    bool userWriteRequired{true};
    bool serviceWriteRequired{true};
    bool programWriteRequired{true};
    bool manifestWriteRequired{true};
    bool rootWriteRequired{true};
    std::uint32_t planIdentity{0U};
    std::size_t peakProgramPayloadCapacity{0U};
    std::size_t peakDocumentEnvelopeCapacity{0U};
    std::size_t peakStoreReadbackCapacity{0U};
    std::size_t smallCanonicalRecordCapacity{0U};
    // Largest transient buffer read while scanning candidate slots (user,
    // service, program, manifest, root) for a safe or exact target, distinct
    // from peakStoreReadbackCapacity, which only covers the write-back
    // confirmation reads of the new records actually written.
    std::size_t peakSlotScanReadCapacity{0U};
};

struct InitialConfigurationPrepareResult {
    InitialConfigurationPrepareStatus status{
        InitialConfigurationPrepareStatus::PersistenceFailure};
    std::optional<PreparedInitialConfigurationGraph> prepared;
};

class ConfigurationEpochGraphWriteCapability {
   public:
    ConfigurationEpochGraphWriteCapability(
        const ConfigurationEpochGraphWriteCapability&) = delete;
    ConfigurationEpochGraphWriteCapability& operator=(
        const ConfigurationEpochGraphWriteCapability&) = delete;
    ConfigurationEpochGraphWriteCapability(
        ConfigurationEpochGraphWriteCapability&&) noexcept = default;
    ConfigurationEpochGraphWriteCapability& operator=(
        ConfigurationEpochGraphWriteCapability&&) noexcept = default;
    ~ConfigurationEpochGraphWriteCapability() = default;

   private:
    friend class ConfigurationRecoveryService;
    friend class ConfigurationGraphStore;
    explicit ConfigurationEpochGraphWriteCapability(
        const LoadedConfigurationBootstrap& bootstrap,
        std::uint64_t serviceStateRevision, std::uint64_t recoveryGeneration,
        std::uint32_t planIdentity,
        const PreparedInitialConfigurationGraph& prepared,
        const ConfigurationMutationLease& mutationLease) noexcept
        : epoch_(bootstrap.record.storageEpoch),
          bootstrapSlot_(bootstrap.slot),
          bootstrapSequence_(bootstrap.record.sequence),
          bootstrapState_(bootstrap.record.state),
          canonicalBootstrapRecordBytes_(bootstrap.canonicalRecordBytes),
          serviceStateRevision_(serviceStateRevision),
          recoveryGeneration_(recoveryGeneration),
          planIdentity_(planIdentity),
          prepared_(&prepared),
          mutationLease_(&mutationLease) {}
    device_platform::StorageEpoch epoch_;
    device_platform::SlotId bootstrapSlot_;
    ConfigurationBootstrapSequence bootstrapSequence_;
    ConfigurationBootstrapState bootstrapState_;
    std::string canonicalBootstrapRecordBytes_;
    std::uint64_t serviceStateRevision_{0U};
    std::uint64_t recoveryGeneration_{0U};
    std::uint32_t planIdentity_{0U};
    const PreparedInitialConfigurationGraph* prepared_{nullptr};
    const ConfigurationMutationLease* mutationLease_{nullptr};
    bool consumed_{false};
};

class ConfigurationGraphStore {
   public:
    ConfigurationGraphStore(
        device_platform::IStateStore& store,
        const device_platform::ITimeZoneResolver& timeZoneResolver)
        : store_(store), timeZoneResolver_(timeZoneResolver) {}

    [[nodiscard]] ConfigurationGraphLoadResult loadCanonicalGraph(
        device_platform::StorageEpoch storageEpoch) const;

    [[nodiscard]] ConfigurationValidationScanResult validationScan(
        const LoadedConfigurationGraph& expectedActive) const;

    [[nodiscard]] static ConfigurationSlotPlanResult planSlots(
        const LoadedConfigurationGraph& current,
        const ConfigurationHighWaterMarks& highWater,
        ConfigurationChangeMask changes);

    [[nodiscard]] ConfigurationCommitPrepareResult prepareCommit(
        const LoadedConfigurationGraph& current,
        const ConfigurationCommitCandidate& candidate, ChangeOrigin origin,
        ChangeOperation operation) const;

    // Reuses the result storage; no PreparedConfigurationCommit return
    // temporary.
    void prepareCommitInto(const LoadedConfigurationGraph& current,
                           const ConfigurationCommitCandidate& candidate,
                           ChangeOrigin origin, ChangeOperation operation,
                           ConfigurationCommitPrepareResult& result) const;

    [[nodiscard]] ConfigurationCommitExecutionResult executePreparedCommit(
        PreparedConfigurationCommit& prepared);

    [[nodiscard]] ConfigurationCommitResolutionStatus resolveCommit(
        const PreparedConfigurationCommit& prepared) const;

    [[nodiscard]] ConfigurationCommitResolutionResult resolveCommitDetailed(
        const PreparedConfigurationCommit& prepared) const;

    // factoryNoveltyProof, when non-null, is only honored for the exact
    // first-ever factory initialization (epoch 1, FactoryInitialization) and
    // only after it independently validates that mutationLease,
    // serviceStateRevision and recoveryGeneration match exactly what it was
    // constructed for and consumeForGraphPreparation() succeeds: it then
    // lets the already-proven-empty target slots skip their otherwise
    // redundant re-scan. Any other epoch or operation, a missing lease, or a
    // binding mismatch always scans in full instead.
    [[nodiscard]] InitialConfigurationPrepareResult prepareInitialGraph(
        device_platform::StorageEpoch epoch, ChangeOperation operation,
        const FactoryNoveltyProof* factoryNoveltyProof = nullptr,
        const ConfigurationMutationLease* mutationLease = nullptr,
        std::uint64_t serviceStateRevision = 0U,
        std::uint64_t recoveryGeneration = 0U) const;
    [[nodiscard]] ConfigurationCommitExecutionResult executeInitialGraph(
        PreparedInitialConfigurationGraph& prepared,
        ConfigurationEpochGraphWriteCapability& capability);
    [[nodiscard]] ConfigurationCommitResolutionResult resolveInitialGraph(
        const PreparedInitialConfigurationGraph& prepared) const;

   private:
    friend class ConfigurationRecoveryService;
#if defined(APP_PROFILE_NATIVE)
    friend class ConfigurationGraphStoreTestAccess;
    std::optional<ServiceConfiguration> initialServiceFixture_;
#endif
    [[nodiscard]] const device_platform::IStateStore* storeIdentity() const {
        return &store_;
    }
    [[nodiscard]] const device_platform::ITimeZoneResolver*
    timeZoneResolverIdentity() const {
        return &timeZoneResolver_;
    }
    device_platform::IStateStore& store_;
    const device_platform::ITimeZoneResolver& timeZoneResolver_;
};

}  // namespace fermentation
