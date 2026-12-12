#pragma once

#include <optional>
#include <string>
#include <variant>

#include "application_run_identity.hpp"
#include "configuration_service.hpp"
#include "fermentation_ui_editing.hpp"
#include "fermentation_ui_models.hpp"
#include "network_configuration_service.hpp"
#include "sensor_selection.hpp"

namespace fermentation {

class FermentationApplication;
class FermentationApplicationTestAccess;
struct CommandDecision;

enum class FermentationUiAction : std::uint8_t {
    StartProgram,
    StartManualHolding,
    StartManualTimed,
    ProductInsertedConfirmed,
    StopRun,
    CompleteRun,
    AdjustRun,
    ApplyRecoveryTimeCorrection,
    AcknowledgeMessage,
    MuteMessage,
    ResetFault,
    ApplySensorSelection,
    CommitConfiguration,
    ResumeFallback,
};

struct FermentationUiCommandContext {
    device_platform::UiSurface surface{
        device_platform::UiSurface::LocalDisplay};
    std::uint64_t monotonicMillis{0U};
    FermentationUiExpectedRevisions expected;
    bool confirmed{false};
};

struct FermentationUiConfirmationRequest {
    FermentationUiAction action{FermentationUiAction::StartProgram};
    device_platform::TextKey title;
    device_platform::TextKey summary;
    FermentationUiExpectedRevisions expected;
};

// App-owned command payload.  The variant is deliberately closed: each
// mutation enters its existing owning contract, while pure shell/web
// navigation is not represented here at all.
struct FermentationUiConfigurationCommitCommand {
    std::uint64_t previewHandle{0U};
    UserConfigurationRevision expectedUserConfigurationRevision;
    bool confirmed{false};
};

struct FermentationUiResumeFallbackCommand {
    FermentationUiExpectedRevisions expected;
    bool confirmed{false};
};

// These commands are typed UI intents only. Their execution enters the
// existing application-owned configuration paths; no UI layer reimplements
// persistence, preview/commit, credential handling, or startup policy.
struct FermentationUiApplyNetworkModeCommand {
    device_platform::NetworkMode selectedMode{
        device_platform::NetworkMode::UNSELECTED};
};

struct FermentationUiBeginHomeWifiReconfigurationCommand {};

// Selects the persistent display language. Intent only: the Application owns
// the catalog check and the ConfigurationService preview/commit path. The
// expected revision is the one the UI snapshot carried; an undecidable
// (absent) revision is rejected fail-closed.
struct FermentationUiSetDisplayLanguageCommand {
    std::string languageId;
    std::optional<UserConfigurationRevision> expectedUserConfigurationRevision;
};

// Local intent to change the visible device name (Issue #172 S10). The
// Application decides (text rules, no active run, revision) and persists; the
// expected revision is the one the UI snapshot carried, an undecidable
// (absent) revision is rejected fail-closed.
struct FermentationUiSetDeviceNameCommand {
    std::string deviceName;
    std::optional<UserConfigurationRevision> expectedUserConfigurationRevision;
};

// Opens the volatile local release window for the web first-time setup. The
// Application owner decides whether it may open; the UI carries intent only.
struct FermentationUiOpenWebProvisioningWindowCommand {};

// Local touch Service-PIN check (Issue #188 A). Only Authorized grants the
// local service lease; every other status leaves the service area locked.
enum class LocalServicePinStatus : std::uint8_t {
    Authorized,
    Invalid,
    LockedOut,
    // No Service-PIN exists yet (web access not provisioned).
    NotProvisioned,
    // Not in a validated STANDBY (run, fault, recovery, service required).
    NotAllowedInState,
    // Authentication not usable, or it changed during the check.
    Unavailable,
};

struct LocalServicePinResult {
    LocalServicePinStatus status{LocalServicePinStatus::Unavailable};
    std::uint64_t retryAfterMs{0U};
};

// Local Service-PIN entry (Issue #188 A). The candidate is transient: the
// Application verifies it through the authentication owner; it is never
// stored or logged. Local only, like the factory reset command.
struct FermentationUiVerifyServicePinCommand {
    std::string pin;
};

// Local sensor commissioning (#28). The candidate is the fixed-capacity form of
// the one existing SensorCommissioningRecord; the Application owns the
// validation, the lease/state/session checks and the commit. Local only, like
// the factory reset: deliberately NOT part of
// `FermentationUiCommand::operation` (never reachable from a web or other
// non-local surface).
struct FermentationUiApplySensorCommissioningCommand {
    FermentationUiSensorCandidate candidate;
    // Identifier of the local service session the candidate was opened in.
    std::uint64_t sessionId{0U};
    // Service revision the candidate was built on.
    std::optional<ServiceConfigurationRevision> expectedServiceRevision;
};

// Gate decided by the Application at execution time, before any configuration
// access. Passed means the configuration path decided (see
// LocalSensorCommissioningResult::preview/commit).
enum class LocalSensorCommissioningGate : std::uint8_t {
    Passed,
    // No active local service lease or not in a validated STANDBY.
    ServiceLocked,
    // The candidate belongs to another (ended or replaced) service session.
    SessionChanged,
    // The composition does not release sensor writing (device path).
    WriteNotAuthorized,
    // A newly assigned identity is not reliably observed on the bus of its
    // role (never seen, wrong bus, or the observation changed since the
    // preview).
    IdentityNotObserved,
    // The change exceeds the permitted delta against the stored record.
    DeltaNotAllowed,
};

struct LocalSensorCommissioningResult {
    LocalSensorCommissioningGate gate{
        LocalSensorCommissioningGate::ServiceLocked};
    // Owning configuration statuses; meaningful only for gate == Passed.
    ConfigurationPreviewStatus preview{
        ConfigurationPreviewStatus::ConfigurationRuntimeUnavailable};
    ConfigurationCommitStatus commit{
        ConfigurationCommitStatus::ConfigurationRuntimeFailure};
};

// One deliberate local step of the factory reset flow (Issue #19). The
// Application owns the flow and every precondition; the UI carries the intent
// only. Deliberately NOT part of `FermentationUiCommand::operation`: the reset
// is never reachable from a web or other non-local surface.
struct FermentationUiFactoryResetCommand {
    enum class Step : std::uint8_t {
        // Variant B (PIN independent) and variant A (bound to the active local
        // service lease).
        Begin,
        BeginPinProtected,
        Acknowledge,
        Cancel,
        Dismiss,
    };
    Step step{Step::Cancel};
};

// The renderer-independent UI contract carries intent only.  In particular,
// these payloads never carry a ProgramDocument, safety/sensor/planner
// evidence, or an owning decision object.  The later application boundary
// resolves the IDs and supplies its own current evidence before entering the
// existing canonical command path.
struct FermentationUiStartCandidate {
    std::string programId;
    std::optional<double> targetTemperatureCelsius;
    std::optional<std::uint32_t> fermentationDurationMinutes;
    std::optional<bool> preheatEnabled;
    std::optional<RunSensorMode> sensorMode;
    std::optional<CompletionMode> completionMode;
    std::optional<double> coolingTargetCelsius;
    std::optional<std::uint32_t> holdDurationMinutes;
};

// The single definition of how next-run overrides change a copy of a stored
// program; the Application start path and the local summary share it.
[[nodiscard]] bool hasStartCandidateOverride(
    const FermentationUiStartCandidate& candidate) noexcept;
void applyStartCandidateOverrides(
    ProgramDocument& program, const FermentationUiStartCandidate& candidate);

struct FermentationUiStartProgramIntent {
    // The candidate is the single canonical user payload. Keeping the
    // program identity and all next-run-only overrides in one object prevents
    // a stale top-level value from disagreeing with a nested candidate.
    FermentationUiStartCandidate candidate;
};

struct FermentationUiStartManualTimedIntent {
    ManualTimedRunValues values;
};

struct FermentationUiProductInsertedConfirmedIntent {};

// Identity-free UI values. The application adds the owning run identity once
// at the existing request boundary; adapters cannot inject a run or command
// identifier through this candidate.
struct FermentationUiManualRunPlanValues {
    double targetTemperatureCelsius{0.0};
    RunSensorMode sensorMode{RunSensorMode::Air};
    bool preheatEnabled{false};
    std::optional<std::uint32_t> maximumProductWaitMinutes;
    double qualificationBandCelsius{0.0};
    std::uint32_t qualificationDurationMinutes{0U};
    std::uint32_t maximumTargetReachMinutes{0U};
};

struct FermentationUiStartManualHoldingIntent {
    FermentationUiManualRunPlanValues plan;
};

struct FermentationUiStopRunIntent {
    StopOption option{StopOption::Back};
    std::optional<FermentationUiManualRunPlanValues> coolingPlan;
};

struct FermentationUiCompleteRunIntent {
    bool startCooling{false};
    std::optional<FermentationUiManualRunPlanValues> coolingPlan;
};

enum class FermentationApplicationRequestStatus : std::uint8_t {
    Prepared,
    NotInitialized,
    Unavailable,
    Overflow,
    StaleProgramCatalog,
    ProgramUnavailable,
    InvalidInput,
};

// A prepared request is an opaque, application-bound command.  The raw
// request variant is intentionally private: a transport may replay this
// object, but cannot replace its envelope, owning evidence, or action tag.
class FermentationApplicationPreparedRequest {
   public:
    FermentationApplicationPreparedRequest(
        const FermentationApplicationPreparedRequest&) = default;
    FermentationApplicationPreparedRequest& operator=(
        const FermentationApplicationPreparedRequest&) = default;
    FermentationApplicationPreparedRequest(
        FermentationApplicationPreparedRequest&&) noexcept = default;
    FermentationApplicationPreparedRequest& operator=(
        FermentationApplicationPreparedRequest&&) noexcept = default;
    struct ConstructionTag {
       private:
        ConstructionTag() = default;
        friend class FermentationApplication;
    };
    template <typename Request>
    FermentationApplicationPreparedRequest(
        ConstructionTag /*unused*/, Request&& request,
        std::optional<CrossRolePlausibilityContext> evidence)
        : storage_(std::forward<Request>(request)),
          owningPlausibility_(evidence) {}
    ~FermentationApplicationPreparedRequest() = default;

    [[nodiscard]] CommandId commandId() const noexcept;
    [[nodiscard]] const CommandEnvelope& commandEnvelope() const noexcept;
    [[nodiscard]] std::optional<std::string> runId() const;

   private:
    struct PreparedAcknowledgeMessage {
        MessageCommandRequest request;
    };
    struct PreparedMuteMessage {
        MessageCommandRequest request;
    };
    using Storage =
        std::variant<ProgramStartRequest, ManualStartRequest, StopRequest,
                     CompletionRequest, RunAdjustmentCommandRequest,
                     ApplyRecoveryTimeCorrectionRequest,
                     PreparedAcknowledgeMessage, PreparedMuteMessage,
                     SensorSelectionCommandRequest>;

    FermentationApplicationPreparedRequest(
        Storage storage,
        std::optional<CrossRolePlausibilityContext> owningPlausibility);
    void confirm() noexcept;
    [[nodiscard]] const Storage& storage() const noexcept { return storage_; }
    [[nodiscard]] const std::optional<CrossRolePlausibilityContext>&
    owningPlausibility() const noexcept {
        return owningPlausibility_;
    }

    friend class FermentationApplication;
    friend class FermentationUiCommandBridge;
    friend class FermentationApplicationTestAccess;

    Storage storage_;
    std::optional<CrossRolePlausibilityContext> owningPlausibility_;
};

// The application returns an already identity-bound request. Confirmation
// reuses this value; a renderer never supplies a replacement ID or run ID.
struct FermentationApplicationRequestResult {
    FermentationApplicationRequestStatus status{
        FermentationApplicationRequestStatus::Unavailable};
    std::optional<FermentationApplicationPreparedRequest> request;
    // Scalar correlation is an application output, never a capability that
    // can be supplied back to bind a different request.
    std::optional<device_platform::UiRequestId> uiRequestId;
};

struct FermentationUiAdjustRunIntent {
    std::optional<double> targetTemperatureCelsius;
    std::optional<std::uint32_t> remainingDurationMinutes;
};

struct FermentationUiRecoveryTimeCorrectionIntent {
    std::uint32_t secondsDelta{0U};
};

struct FermentationUiAcknowledgeMessageIntent {
    std::uint32_t messageId{0U};
};

struct FermentationUiMuteMessageIntent {
    std::uint32_t messageId{0U};
};

struct FermentationUiResetFaultIntent {};

struct FermentationUiSensorSelectionIntent {
    SensorSelectionUserAction action{SensorSelectionUserAction::RecheckProduct};
};

// CommandEnvelope-owned operations are tagged by their payload type. There is
// deliberately no second free-standing action tag that could disagree with
// the payload. Configuration and fallback operations remain outside the
// envelope because their owning contracts have no CommandEnvelope/idempotency
// semantics.
using FermentationUiEnvelopePayload = std::variant<
    FermentationUiStartProgramIntent, FermentationUiStartManualHoldingIntent,
    FermentationUiStartManualTimedIntent, FermentationUiStopRunIntent,
    FermentationUiCompleteRunIntent, FermentationUiAdjustRunIntent,
    FermentationUiRecoveryTimeCorrectionIntent,
    FermentationUiAcknowledgeMessageIntent, FermentationUiMuteMessageIntent,
    FermentationUiResetFaultIntent, FermentationUiSensorSelectionIntent>;

struct FermentationUiEnvelopeCommand {
    FermentationUiExpectedRevisions expected;
    bool confirmed{false};
    FermentationUiEnvelopePayload payload;
};

struct FermentationUiCommand {
    device_platform::UiSurface surface{
        device_platform::UiSurface::LocalDisplay};
    std::uint64_t monotonicMillis{0U};
    std::variant<FermentationUiEnvelopeCommand,
                 FermentationUiConfigurationCommitCommand,
                 FermentationUiResumeFallbackCommand,
                 FermentationUiApplyNetworkModeCommand,
                 FermentationUiBeginHomeWifiReconfigurationCommand,
                 FermentationUiOpenWebProvisioningWindowCommand,
                 FermentationUiSetDisplayLanguageCommand,
                 FermentationUiSetDeviceNameCommand>
        operation;
};

enum class FermentationUiDetailStatus : std::uint8_t {
    UnsupportedAppDetail,
    // Owning outcomes of OpenWebProvisioningWindow.
    WebProvisioningWindowOpened,
    WebProvisioningWindowNotOpened,
    // Owning outcomes of the local factory reset flow steps.
    FactoryResetStepAccepted,
    FactoryResetStepRejected,
    // Gates of the local sensor commissioning (#28), decided by the
    // Application before any configuration access.
    SensorServiceLocked,
    SensorSessionChanged,
    SensorWriteNotAuthorized,
    SensorIdentityNotObserved,
    SensorDeltaNotAllowed,
};

// A canonical Proposed decision is not an owning apply/persist outcome.  The
// phase makes that distinction explicit to every renderer without introducing
// another execution engine.
enum class FermentationUiCommandPhase : std::uint8_t {
    OwningOutcome,
    DecisionOnly,
};

using FermentationUiCommandDetail =
    std::variant<CommandStatus, DecisionStatus, RunPersistenceResultStatus,
                 ConfigurationPreviewStatus, ConfigurationCommitStatus,
                 NetworkConfigurationStatus, FermentationUiDetailStatus>;

struct FermentationUiCommandResult {
    device_platform::DeviceUiCommandOutcomeCategory category{
        device_platform::DeviceUiCommandOutcomeCategory::Unavailable};
    FermentationUiCommandDetail detail{
        FermentationUiDetailStatus::UnsupportedAppDetail};
    FermentationUiCommandPhase phase{FermentationUiCommandPhase::DecisionOnly};
    std::optional<FermentationUiConfirmationRequest> confirmation;
    std::optional<device_platform::UiRefreshRevision> refreshRevision;
};

class FermentationUiCommandBridge {
   public:
    [[nodiscard]] static FermentationUiConfirmationRequest confirmationRequest(
        const FermentationUiCommandContext& context,
        FermentationUiAction action, device_platform::TextKey title,
        device_platform::TextKey summary);

    [[nodiscard]] static FermentationUiCommandResult fromCommandStatus(
        CommandStatus status,
        const std::optional<FermentationUiConfirmationRequest>& confirmation =
            std::nullopt);
    // Only call this after the Application owner has actually executed the
    // canonical RAM command apply. Decision/proposal statuses must continue
    // to use fromCommandStatus() and remain DecisionOnly.
    [[nodiscard]] static FermentationUiCommandResult
    fromOwningCommandApplyStatus(CommandStatus status);
    [[nodiscard]] static FermentationUiCommandResult fromTransitionDecision(
        DecisionStatus status);
    [[nodiscard]] static FermentationUiCommandResult fromRunPersistenceResult(
        RunPersistenceResultStatus status);
    [[nodiscard]] static FermentationUiCommandResult fromConfigurationPreview(
        ConfigurationPreviewStatus status);
    [[nodiscard]] static FermentationUiCommandResult fromConfigurationCommit(
        ConfigurationCommitStatus status,
        FermentationUiCommandPhase phase =
            FermentationUiCommandPhase::DecisionOnly);
    [[nodiscard]] static FermentationUiCommandResult
    fromNetworkConfigurationResult(NetworkConfigurationStatus status);
    [[nodiscard]] static FermentationUiCommandResult unsupportedAppDetail();
    [[nodiscard]] static FermentationUiCommandResult
    decideProductInsertedConfirmed(const RunCommandState& current,
                                   const ProcessRunSnapshot* runSnapshot,
                                   const FermentationUiCommandContext& context,
                                   const ProcessSignals& signals,
                                   std::uint64_t monotonicMillis,
                                   TransitionDecision* decisionOut = nullptr);

    [[nodiscard]] static FermentationUiCommandResult decidePrepared(
        const RunCommandState& current,
        const FermentationApplicationPreparedRequest& request,
        const std::optional<FermentationUiConfirmationRequest>& confirmation =
            std::nullopt,
        CommandDecision* decisionOut = nullptr);
    [[nodiscard]] static FermentationUiCommandResult decidePreparedInto(
        const RunCommandState& current,
        const FermentationApplicationPreparedRequest& request,
        const std::optional<FermentationUiConfirmationRequest>& confirmation,
        CommandDecision& decisionOut);
    [[nodiscard]] static FermentationUiCommandResult decidePreparedInto(
        const RunCommandState& current,
        const FermentationApplicationPreparedRequest& request,
        const std::optional<FermentationUiConfirmationRequest>& confirmation,
        CommandDecisionView& decisionOut);
    [[nodiscard]] static FermentationUiCommandResult fromFallbackResult(
        RunPersistenceResultStatus status);

    // Owning configuration path: expected user revision is checked before
    // confirmation is surfaced, and the existing service performs the
    // authoritative preview/commit validation.
    [[nodiscard]] static FermentationUiCommandResult commitConfiguration(
        ConfigurationService& service,
        const FermentationUiConfigurationCommitCommand& command,
        const std::optional<FermentationUiConfirmationRequest>& confirmation =
            std::nullopt);
    [[nodiscard]] static FermentationUiCommandResult resumeFallback(
        FermentationApplication& application,
        const FermentationUiResumeFallbackCommand& command,
        const std::optional<FermentationUiConfirmationRequest>& confirmation =
            std::nullopt);
    [[nodiscard]] static FermentationUiCommandResult applyNetworkMode(
        FermentationApplication& application,
        const FermentationUiApplyNetworkModeCommand& command);
    [[nodiscard]] static FermentationUiCommandResult
    beginHomeWifiReconfiguration(
        FermentationApplication& application,
        const FermentationUiBeginHomeWifiReconfigurationCommand& command);
    [[nodiscard]] static FermentationUiCommandResult openWebProvisioningWindow(
        FermentationApplication& application,
        const FermentationUiOpenWebProvisioningWindowCommand& command);
    [[nodiscard]] static FermentationUiCommandResult factoryResetStep(
        FermentationApplication& application,
        const FermentationUiFactoryResetCommand& command);
    [[nodiscard]] static FermentationUiCommandResult applySensorCommissioning(
        FermentationApplication& application,
        const FermentationUiApplySensorCommissioningCommand& command);
    [[nodiscard]] static FermentationUiCommandResult setDeviceName(
        FermentationApplication& application,
        const FermentationUiSetDeviceNameCommand& command);
    [[nodiscard]] static FermentationUiCommandResult setDisplayLanguage(
        FermentationApplication& application,
        const FermentationUiSetDisplayLanguageCommand& command);
    [[nodiscard]] static FermentationUiCommandResult applyProgramEdit(
        FermentationApplication& application,
        const FermentationUiProgramEditRequest& request,
        const std::optional<ProgramCatalogRevision>&
            expectedProgramCatalogRevision,
        const std::optional<UserConfigurationRevision>&
            expectedUserConfigurationRevision);

   private:
    template <typename Decision>
    static FermentationUiCommandResult decidePreparedIntoCore(
        const RunCommandState&, const FermentationApplicationPreparedRequest&,
        const std::optional<FermentationUiConfirmationRequest>&, Decision&);

    friend class FermentationApplication;
    [[nodiscard]] static CommandEnvelope makeEnvelope(
        const FermentationUiCommandContext& context,
        const ApplicationCommandIdentity& identity) noexcept;
};

}  // namespace fermentation
