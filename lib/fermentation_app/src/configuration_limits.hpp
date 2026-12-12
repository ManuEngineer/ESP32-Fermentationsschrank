#pragma once

#include <cstddef>
#include <cstdint>

namespace fermentation::configuration_limits {

inline constexpr std::size_t kMinimumLanguageIdBytes = 2U;
inline constexpr std::size_t kMaximumLanguageIdBytes = 16U;
inline constexpr std::size_t kMinimumThemeIdBytes = 1U;
inline constexpr std::size_t kMaximumThemeIdBytes = 48U;
inline constexpr std::size_t kMinimumTimeZoneIdBytes = 1U;
inline constexpr std::size_t kMaximumTimeZoneIdBytes = 64U;
inline constexpr std::size_t kMinimumProgramIdBytes = 1U;
inline constexpr std::size_t kMaximumProgramIdBytes = 48U;
inline constexpr std::size_t kMinimumVisibleNameScalars = 1U;
inline constexpr std::size_t kMaximumVisibleNameScalars = 48U;
inline constexpr std::size_t kMaximumVisibleNameBytes = 96U;
inline constexpr std::size_t kMaximumHomeWifiSsidBytes = 32U;
inline constexpr std::size_t kMinimumHomeWifiPasswordBytes = 8U;
inline constexpr std::size_t kMaximumHomeWifiPasswordBytes = 63U;
inline constexpr std::size_t kSoftApPasswordBytes = 16U;
inline constexpr std::size_t kMaximumConnectivityCredentialV1PayloadBytes =
    1U + 2U + kMaximumHomeWifiSsidBytes + 2U + kMaximumHomeWifiPasswordBytes;
inline constexpr std::size_t kMaximumConnectivityCredentialV1EnvelopeBytes =
    kMaximumConnectivityCredentialV1PayloadBytes + 45U;
inline constexpr std::size_t kMaximumConnectivityCredentialPayloadBytes =
    1U + 2U + kMaximumHomeWifiSsidBytes + 2U + kMaximumHomeWifiPasswordBytes +
    2U + kSoftApPasswordBytes;
inline constexpr std::size_t kMaximumConnectivityCredentialEnvelopeBytes =
    kMaximumConnectivityCredentialPayloadBytes + 45U;
inline constexpr std::size_t kMaximumNotesScalars = 512U;
inline constexpr std::size_t kMaximumNotesBytes = 1024U;
inline constexpr std::size_t kFactoryProgramCount = 4U;
inline constexpr std::size_t kMaximumUserProgramCount = 12U;
inline constexpr std::size_t kMaximumProgramCount = 16U;
inline constexpr std::size_t kMaximumUserConfigurationPayloadBytes = 256U;
// Schema 2: Optionaltag + Aktorplanerparameter (1 + 80 Byte).
inline constexpr std::size_t kServiceConfigurationSchema2MaximumPayloadBytes =
    81U;
// Schema 3 haengt den Sensorabschnitt an: Optionaltag (1) + 2 feste Rollen
// (je ROM 8 + binary64 8 = 16) + Anzahl (1) + hoechstens 4 Produktfuehler
// (je 16): 1 + 16 + 16 + 1 + 64 = 98 Byte.
inline constexpr std::size_t kServiceConfigurationSensorSectionMaximumBytes =
    1U + 2U * 16U + 1U + 4U * 16U;
inline constexpr std::size_t kMaximumServiceConfigurationPayloadBytes =
    kServiceConfigurationSchema2MaximumPayloadBytes +
    kServiceConfigurationSensorSectionMaximumBytes + 1U;
inline constexpr std::size_t kMaximumProgramCatalogPayloadBytes = 32768U;
inline constexpr std::size_t kConfigurationReferenceBytes = 34U;
inline constexpr std::size_t kConfigurationManifestPayloadBytes = 104U;
inline constexpr std::size_t kConfigurationRootPayloadWithoutFallbackBytes =
    35U;
inline constexpr std::size_t kConfigurationRootPayloadWithFallbackBytes = 69U;
inline constexpr std::size_t kMaximumConfigurationManifestEnvelopeBytes = 149U;
inline constexpr std::size_t kMaximumConfigurationRootEnvelopeBytes = 114U;
inline constexpr std::size_t kConfigurationDocumentSlotCount = 4U;
inline constexpr std::size_t kConfigurationManifestSlotCount = 3U;
inline constexpr std::size_t kConfigurationRootSlotCount = 2U;
inline constexpr std::size_t kMaxDistinctConfigurationModelGenerations = 2U;
inline constexpr std::size_t kMaxRuntimeConfigurationReadLeases = 8U;
inline constexpr std::size_t kMaxConcurrentFullPreviewBuilds = 1U;
inline constexpr std::size_t kConfigurationBootstrapSchema1PayloadBytes = 5U;
inline constexpr std::size_t kConfigurationBootstrapPayloadBytes = 6U;
inline constexpr std::size_t kConfigurationBootstrapBoundPayloadBytes = 22U;
inline constexpr std::size_t kConfigurationBootstrapSchema3PayloadBytes = 15U;
inline constexpr std::size_t kConfigurationBootstrapSchema3BoundPayloadBytes =
    31U;
inline constexpr std::size_t
    kMaximumConfigurationBootstrapSchema1EnvelopeBytes = 42U;
inline constexpr std::size_t kMaximumConfigurationBootstrapEnvelopeBytes = 59U;
inline constexpr std::size_t
    kMaximumConfigurationBootstrapSchema3EnvelopeBytes = 68U;
inline constexpr std::size_t kConfigurationBootstrapSlotCount = 2U;
inline constexpr std::size_t kConfigurationFactoryScanKeyCount = 19U;
// Worst-case mode transitions in one bounded call, including entry/exit of a
// root-indeterminate state and the bootstrap-finalization gate.
inline constexpr std::uint64_t kInitializationRecoveryRevisionHeadroom = 6U;
inline constexpr std::uint64_t kResetRecoveryRevisionHeadroom = 7U;
inline constexpr std::uint64_t kNormalBootRevisionHeadroom = 3U;

}  // namespace fermentation::configuration_limits
