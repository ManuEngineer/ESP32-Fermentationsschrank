#include <unity.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "configuration_document_codec.hpp"
#include "configuration_document_codec_internal.hpp"
#include "configuration_limits.hpp"
#include "configuration_migration.hpp"
#include "program_document_codec.hpp"
#include "configuration_storage_contract.hpp"
#include "big_endian_codec.hpp"
#include "byte_buffer.hpp"
#include "mock_time_zone_resolver.hpp"
#include "standard_program_catalog.hpp"
#include "storage_envelope.hpp"

namespace {
std::size_t gLiveAllocBytes = 0U;
std::size_t gPeakAllocBytes = 0U;
std::size_t gLargestAllocRequest = 0U;
constexpr std::size_t kAllocHeader = alignof(std::max_align_t);
}  // namespace

void* operator new(std::size_t size) {
    void* raw = std::malloc(size + kAllocHeader);
    if (raw == nullptr) {
        throw std::bad_alloc();
    }
    *static_cast<std::size_t*>(raw) = size;
    gLiveAllocBytes += size;
    if (size > gLargestAllocRequest) {
        gLargestAllocRequest = size;
    }
    if (gLiveAllocBytes > gPeakAllocBytes) {
        gPeakAllocBytes = gLiveAllocBytes;
    }
    return static_cast<char*>(raw) + kAllocHeader;
}

void operator delete(void* ptr) noexcept {
    if (ptr == nullptr) {
        return;
    }
    void* raw = static_cast<char*>(ptr) - kAllocHeader;
    gLiveAllocBytes -= *static_cast<std::size_t*>(raw);
    std::free(raw);
}

void operator delete(void* ptr, std::size_t) noexcept { operator delete(ptr); }

namespace {

using device_platform::EnvelopeEncodeStatus;
using device_platform::StorageEnvelope;
using device_platform::StorageEpoch;
using device_platform_test_support::MockTimeZoneResolver;
using fermentation::ConfigurationCodecStatus;
using fermentation::ProgramCatalog;
using fermentation::ServiceConfiguration;
using fermentation::UserConfiguration;

UserConfiguration validUserConfiguration() {
    return {"de", "Europe/Zurich", "Fermentationsschrank"};
}

fermentation::ProgramDocument userProgram(std::size_t index,
                                          std::size_t noteBytes = 0U) {
    auto copy = fermentation::FactoryProgramCatalog::makeUserCopy(
        "water-kefir", "user-" + std::to_string(index), "Benutzerprogramm");
    TEST_ASSERT_TRUE(copy.has_value());
    copy->program.notes.clear();
    for (std::size_t byte = 0U; byte + 1U < noteBytes; byte += 2U) {
        copy->program.notes += "\xC3\xA4";
    }
    if ((noteBytes % 2U) != 0U) {
        copy->program.notes.push_back(static_cast<char>('a' + index % 26U));
    }
    return std::move(*copy);
}

ProgramCatalog largeCatalog() {
    auto catalog = fermentation::makeFactoryProgramCatalog();
    for (std::size_t index = 0U; index < 12U; ++index) {
        catalog.programs.push_back(userProgram(index, 1024U));
    }
    return catalog;
}

std::string repeatedUmlaut(std::size_t scalarCount) {
    std::string value;
    value.reserve(scalarCount * 2U);
    for (std::size_t index = 0U; index < scalarCount; ++index) {
        value += "\xC3\xA4";
    }
    return value;
}

void maximizeProgramPayload(fermentation::ProgramDocument& document) {
    auto& program = document.program;
    program.name = repeatedUmlaut(48U);
    program.notes = repeatedUmlaut(512U);
    program.preheat = true;
    // AirOnly ist nach der 6.13-Cross-Field-Regel nur mit einer festen,
    // schlankeren Kombination gueltig (kein fallback_delay_s). Fuer die
    // maximale Katalog-Payload wird stattdessen eine Praeferenz gewaehlt,
    // die fallback_delay_s UND jede ReturnStrategy zulaesst.
    program.sensorPreference =
        fermentation::SensorPreference::ProductIfAvailableElseAir;
    program.productSensorFailure.policy =
        fermentation::ProductSensorFailurePolicy::FallbackToAirAfterTimeout;
    program.productSensorFailure.fallbackDelaySeconds = 0U;
    program.productSensorFailure.returnStrategy =
        fermentation::ReturnStrategy::AutomaticValidatedReturnToProduct;
    program.fermentationStages.front().targetTemperatureCelsius = 20.0;
    program.fermentationStages.front().durationMinutes = 60U;
    program.targetQualification.bandCelsius = 0.5;
    program.targetQualification.durationMinutes = 10U;
    program.maximumTargetReachMinutes = 60U;
    program.maximumProductWaitMinutes = 60U;
    program.completion.mode =
        fermentation::CompletionMode::CoolAndHoldForDuration;
    program.completion.coolingTargetCelsius = 4.0;
    program.completion.holdDurationMinutes = 60U;
}

ProgramCatalog maximumValidCatalog() {
    auto catalog = fermentation::makeFactoryProgramCatalog();
    for (auto& document : catalog.programs) {
        maximizeProgramPayload(document);
    }
    for (std::size_t index = 0U; index < 12U; ++index) {
        const auto suffix = std::to_string(index);
        const std::size_t padding = 48U - 5U - suffix.size();
        auto document = userProgram(index);
        document.program.id = "user-" + std::string(padding, 'a') + suffix;
        maximizeProgramPayload(document);
        catalog.programs.push_back(std::move(document));
    }
    return catalog;
}

std::string bytesFromHex(const std::string& hex) {
    std::string bytes;
    bytes.reserve(hex.size() / 2U);
    for (std::size_t index = 0U; index < hex.size(); index += 2U) {
        bytes.push_back(
            static_cast<char>(std::stoul(hex.substr(index, 2U), nullptr, 16)));
    }
    return bytes;
}

bool skipOptional(device_platform::ByteReader& reader, std::size_t valueBytes) {
    bool present = false;
    if (!device_platform::big_endian::readOptionalTag(reader, present)) {
        return false;
    }
    if (!present) {
        return true;
    }
    std::string ignored(valueBytes, '\0');
    return reader.readBytes(ignored.data(), ignored.size());
}

std::string schemaFourCatalogFixture(const std::string& current) {
    device_platform::ByteReader reader(current);
    std::uint8_t count = 0U;
    TEST_ASSERT_TRUE(device_platform::big_endian::readUint8(reader, count));
    std::vector<std::size_t> schemas;
    std::vector<std::size_t> masks;
    // Beide Listen werden am Ende gemeinsam absteigend entfernt, weil ihre
    // Positionen je Programm ineinander verschachtelt sind (returnStrategy
    // liegt vor maximumProductWaitMinutes) - getrennte Schleifen wuerden bei
    // mehreren Programmen bereits entfernte Bytes vorzeitig verschieben.
    std::vector<std::size_t> singleByteRemovals;
    for (std::uint8_t program = 0U; program < count; ++program) {
        schemas.push_back(reader.position());
        std::uint32_t schema = 0U;
        TEST_ASSERT_TRUE(
            device_platform::big_endian::readUint32(reader, schema));
        masks.push_back(reader.position());
        std::uint64_t mask = 0U;
        TEST_ASSERT_TRUE(device_platform::big_endian::readUint64(reader, mask));
        for (std::size_t stringIndex = 0U; stringIndex < 3U; ++stringIndex) {
            std::uint16_t length = 0U;
            TEST_ASSERT_TRUE(
                device_platform::big_endian::readUint16(reader, length));
            std::string ignored(length, '\0');
            TEST_ASSERT_TRUE(reader.readBytes(ignored.data(), ignored.size()));
        }
        std::uint8_t ignoredByte = 0U;
        for (std::size_t byte = 0U; byte < 9U; ++byte) {
            TEST_ASSERT_TRUE(
                device_platform::big_endian::readUint8(reader, ignoredByte));
        }
        TEST_ASSERT_TRUE(skipOptional(reader, 4U));
        // returnStrategy: seit Schema 6 ein unbedingtes Einzelbyte (kein
        // optional-Tag), in Schema 4 nicht vorhanden.
        singleByteRemovals.push_back(reader.position());
        TEST_ASSERT_TRUE(
            device_platform::big_endian::readUint8(reader, ignoredByte));
        std::uint8_t stages = 0U;
        TEST_ASSERT_TRUE(
            device_platform::big_endian::readUint8(reader, stages));
        for (std::uint8_t stage = 0U; stage < stages; ++stage) {
            TEST_ASSERT_TRUE(skipOptional(reader, 8U));
            TEST_ASSERT_TRUE(skipOptional(reader, 4U));
        }
        TEST_ASSERT_TRUE(skipOptional(reader, 8U));
        TEST_ASSERT_TRUE(skipOptional(reader, 4U));
        TEST_ASSERT_TRUE(skipOptional(reader, 4U));
        const auto productWaitTag = reader.position();
        TEST_ASSERT_TRUE(skipOptional(reader, 4U));
        TEST_ASSERT_EQUAL_UINT8(
            0U, static_cast<std::uint8_t>(current[productWaitTag]));
        singleByteRemovals.push_back(productWaitTag);
        TEST_ASSERT_TRUE(
            device_platform::big_endian::readUint8(reader, ignoredByte));
        TEST_ASSERT_TRUE(skipOptional(reader, 8U));
        TEST_ASSERT_TRUE(skipOptional(reader, 4U));
    }
    TEST_ASSERT_EQUAL_UINT32(0U, reader.remaining());

    std::string legacy = current;
    for (const auto offset : schemas) {
        legacy[offset + 3U] = static_cast<char>(
            fermentation::kMinimumMigratableProgramSchemaVersion);
    }
    for (const auto offset : masks) {
        const auto mask = fermentation::kSchema4RequiredProgramFields;
        for (std::size_t byte = 0U; byte < 8U; ++byte) {
            legacy[offset + byte] = static_cast<char>(
                mask >> static_cast<unsigned>((7U - byte) * 8U));
        }
    }
    std::sort(singleByteRemovals.begin(), singleByteRemovals.end());
    for (auto iterator = singleByteRemovals.rbegin();
         iterator != singleByteRemovals.rend(); ++iterator) {
        legacy.erase(*iterator, 1U);
    }
    return legacy;
}

void test_sensor_preference_wire_ids_are_explicit_in_both_directions() {
    using fermentation::SensorPreference;
    using namespace fermentation::configuration_codec_internal;
    const std::pair<SensorPreference, std::uint8_t> cases[] = {
        {SensorPreference::ProductIfAvailableElseAir, 1U},
        {SensorPreference::AirProductOptional, 2U},
        {SensorPreference::ProductRequired, 3U},
        {SensorPreference::AirOnly, 4U},
    };
    for (const auto& [value, expectedWireId] : cases) {
        std::uint8_t wireId = 0U;
        TEST_ASSERT_TRUE(sensorPreferenceToWireId(value, wireId));
        TEST_ASSERT_EQUAL_UINT8(expectedWireId, wireId);
        SensorPreference decoded = SensorPreference::AirOnly;
        TEST_ASSERT_TRUE(sensorPreferenceFromWireId(expectedWireId, decoded));
        TEST_ASSERT_TRUE(decoded == value);
    }
    SensorPreference unchanged = SensorPreference::ProductRequired;
    TEST_ASSERT_FALSE(sensorPreferenceFromWireId(0U, unchanged));
    TEST_ASSERT_TRUE(unchanged == SensorPreference::ProductRequired);
    TEST_ASSERT_FALSE(sensorPreferenceFromWireId(5U, unchanged));
    TEST_ASSERT_TRUE(unchanged == SensorPreference::ProductRequired);
}

void test_failure_policy_wire_ids_are_explicit_in_both_directions() {
    using fermentation::ProductSensorFailurePolicy;
    using namespace fermentation::configuration_codec_internal;
    const std::pair<ProductSensorFailurePolicy, std::uint8_t> cases[] = {
        {ProductSensorFailurePolicy::FallbackToAirAfterTimeout, 1U},
        {ProductSensorFailurePolicy::WaitForUser, 2U},
        {ProductSensorFailurePolicy::StopToSafeState, 3U},
    };
    for (const auto& [value, expectedWireId] : cases) {
        std::uint8_t wireId = 0U;
        TEST_ASSERT_TRUE(productSensorFailurePolicyToWireId(value, wireId));
        TEST_ASSERT_EQUAL_UINT8(expectedWireId, wireId);
        ProductSensorFailurePolicy decoded =
            ProductSensorFailurePolicy::StopToSafeState;
        TEST_ASSERT_TRUE(
            productSensorFailurePolicyFromWireId(expectedWireId, decoded));
        TEST_ASSERT_TRUE(decoded == value);
    }
    ProductSensorFailurePolicy unchanged =
        ProductSensorFailurePolicy::WaitForUser;
    TEST_ASSERT_FALSE(productSensorFailurePolicyFromWireId(0U, unchanged));
    TEST_ASSERT_TRUE(unchanged == ProductSensorFailurePolicy::WaitForUser);
    TEST_ASSERT_FALSE(productSensorFailurePolicyFromWireId(4U, unchanged));
    TEST_ASSERT_TRUE(unchanged == ProductSensorFailurePolicy::WaitForUser);
}

void test_completion_mode_wire_ids_are_explicit_in_both_directions() {
    using fermentation::CompletionMode;
    using namespace fermentation::configuration_codec_internal;
    const std::pair<CompletionMode, std::uint8_t> cases[] = {
        {CompletionMode::FinishWithoutCooling, 1U},
        {CompletionMode::CoolThenFinish, 2U},
        {CompletionMode::CoolAndHoldForDuration, 3U},
        {CompletionMode::CoolAndHoldUntilManualStop, 4U},
    };
    for (const auto& [value, expectedWireId] : cases) {
        std::uint8_t wireId = 0U;
        TEST_ASSERT_TRUE(completionModeToWireId(value, wireId));
        TEST_ASSERT_EQUAL_UINT8(expectedWireId, wireId);
        CompletionMode decoded = CompletionMode::FinishWithoutCooling;
        TEST_ASSERT_TRUE(completionModeFromWireId(expectedWireId, decoded));
        TEST_ASSERT_TRUE(decoded == value);
    }
    CompletionMode unchanged = CompletionMode::CoolThenFinish;
    TEST_ASSERT_FALSE(completionModeFromWireId(0U, unchanged));
    TEST_ASSERT_TRUE(unchanged == CompletionMode::CoolThenFinish);
    TEST_ASSERT_FALSE(completionModeFromWireId(5U, unchanged));
    TEST_ASSERT_TRUE(unchanged == CompletionMode::CoolThenFinish);
}

void test_user_configuration_payload_golden_bytes_and_round_trip() {
    MockTimeZoneResolver resolver;
    std::string encoded;
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         validUserConfiguration(), resolver, encoded) ==
                     ConfigurationCodecStatus::Success);
    const auto expected = bytesFromHex(
        "00026465000d4575726f70652f5a757269636800144665726d656e746174696f6e7373"
        "636872616e6b");
    TEST_ASSERT_EQUAL_UINT32(expected.size(), encoded.size());
    TEST_ASSERT_EQUAL_MEMORY(expected.data(), encoded.data(), expected.size());

    const auto decoded =
        fermentation::decodeUserConfigurationPayload(1U, expected, resolver);
    TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_TRUE(decoded.document.has_value());
    std::string reencoded;
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         *decoded.document, resolver, reencoded) ==
                     ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_MEMORY(expected.data(), reencoded.data(),
                             expected.size());
}

void test_user_configuration_full_envelope_golden_bytes_has_no_old_fields() {
    MockTimeZoneResolver resolver;
    std::string payload;
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         validUserConfiguration(), resolver, payload) ==
                     ConfigurationCodecStatus::Success);
    StorageEnvelope envelope;
    envelope.recordTypeId = fermentation::configuration_storage_contract::
        kUserConfigurationRecordType;
    envelope.schemaVersion = 1U;
    envelope.storageEpoch = StorageEpoch(1U);
    envelope.versionValue = 1U;
    envelope.payload = payload;
    std::string encoded;
    TEST_ASSERT_TRUE(device_platform::encodeEnvelope(envelope, encoded, 512U) ==
                     EnvelopeEncodeStatus::Success);
    const auto expected = bytesFromHex(
        "445052460001000100000001000000000000000100000000000000010000002900383b"
        "bfb100026465000d4575726f70652f5a757269636800144665726d656e746174696f6e"
        "7373636872616e6b");
    TEST_ASSERT_EQUAL_UINT32(78U, encoded.size());
    TEST_ASSERT_EQUAL_MEMORY(expected.data(), encoded.data(), expected.size());
    TEST_ASSERT_EQUAL_UINT32(37U, encoded.size() - payload.size());
}

void test_user_configuration_v1_v2_schema_contract() {
    MockTimeZoneResolver resolver;
    auto configuration = validUserConfiguration();
    configuration.activeThemeId = "manuengineer-dark";
    std::string v1;
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         configuration, 1U, resolver, v1) ==
                     ConfigurationCodecStatus::Success);
    const auto decodedV1 =
        fermentation::decodeUserConfigurationPayload(1U, v1, resolver);
    TEST_ASSERT_TRUE(decodedV1.document.has_value());
    TEST_ASSERT_EQUAL_STRING("manuengineer-dark",
                             decodedV1.document->activeThemeId.c_str());

    std::string v2;
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         configuration, 2U, resolver, v2) ==
                     ConfigurationCodecStatus::Success);
    const auto decodedV2 =
        fermentation::decodeUserConfigurationPayload(2U, v2, resolver);
    TEST_ASSERT_TRUE(decodedV2.document.has_value());
    TEST_ASSERT_EQUAL_STRING(configuration.displayLanguageId.c_str(),
                             decodedV2.document->displayLanguageId.c_str());
    TEST_ASSERT_EQUAL_STRING(configuration.timeZoneId.c_str(),
                             decodedV2.document->timeZoneId.c_str());
    TEST_ASSERT_EQUAL_STRING(configuration.deviceName.c_str(),
                             decodedV2.document->deviceName.c_str());
    TEST_ASSERT_EQUAL_STRING(configuration.activeThemeId.c_str(),
                             decodedV2.document->activeThemeId.c_str());
    TEST_ASSERT_TRUE(
        fermentation::decodeUserConfigurationPayload(4U, v2, resolver).status ==
        ConfigurationCodecStatus::UnsupportedSchema);
}

void test_user_codec_rejects_missing_extra_and_oversized_payloads() {
    MockTimeZoneResolver resolver;
    std::string encoded;
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         validUserConfiguration(), resolver, encoded) ==
                     ConfigurationCodecStatus::Success);
    auto truncated = encoded.substr(0U, encoded.size() - 1U);
    TEST_ASSERT_TRUE(
        fermentation::decodeUserConfigurationPayload(1U, truncated, resolver)
            .status == ConfigurationCodecStatus::Truncated);
    auto extended = encoded + "x";
    TEST_ASSERT_TRUE(
        fermentation::decodeUserConfigurationPayload(1U, extended, resolver)
            .status == ConfigurationCodecStatus::TrailingBytes);
    TEST_ASSERT_TRUE(fermentation::decodeUserConfigurationPayload(
                         1U, std::string(257U, 'x'), resolver)
                         .status == ConfigurationCodecStatus::CapacityExceeded);
    TEST_ASSERT_TRUE(
        fermentation::decodeUserConfigurationPayload(4U, encoded, resolver)
            .status == ConfigurationCodecStatus::UnsupportedSchema);
}

void test_payload_capacity_boundaries_are_independent_from_field_validation() {
    MockTimeZoneResolver resolver;
    for (const std::size_t size : {255U, 256U}) {
        TEST_ASSERT_FALSE(fermentation::decodeUserConfigurationPayload(
                              1U, std::string(size, 'x'), resolver)
                              .status ==
                          ConfigurationCodecStatus::CapacityExceeded);
    }
    TEST_ASSERT_TRUE(fermentation::decodeUserConfigurationPayload(
                         1U, std::string(257U, 'x'), resolver)
                         .status == ConfigurationCodecStatus::CapacityExceeded);
    for (const std::size_t size : {32767U, 32768U}) {
        TEST_ASSERT_FALSE(fermentation::decodeProgramCatalogPayload(
                              1U, std::string(size, 'x'))
                              .status ==
                          ConfigurationCodecStatus::CapacityExceeded);
    }
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, std::string(32769U, 'x'))
            .status == ConfigurationCodecStatus::CapacityExceeded);
}

void test_invalid_user_encode_leaves_output_unchanged() {
    MockTimeZoneResolver resolver;
    auto invalid = validUserConfiguration();
    invalid.deviceName = " bad";
    std::string output = "old";
    TEST_ASSERT_TRUE(fermentation::encodeUserConfigurationPayload(
                         invalid, resolver, output) ==
                     ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_STRING("old", output.c_str());
}

fermentation::ActuatorPlannerParameters validPlannerParameters() {
    fermentation::ActuatorPlannerParameters p;
    p.switchingWindowMillis = 10'000U;
    p.minimumOnMillis = 2'000U;
    p.minimumOffMillis = 1'000U;
    p.polarityDeadTimeMillis = 3'000U;
    p.pulseAccumulatorCapMillis = 10'000U;
    p.counterDirectionConfirmationQuoteThreshold = 0.5;
    p.counterDirectionConfirmationDurationMillis = 2'000U;
    p.requestWatchdogMillis = 60'000U;
    p.outerFanPostRunMillis = 5'000U;
    p.innerFanPostRunMillis = 1'000U;
    return p;
}

void test_service_configuration_schema_one_two_and_strict_payloads() {
    std::string output = "old";
    TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayload(
                         ServiceConfiguration{}, output) ==
                     ConfigurationCodecStatus::Success);
    // Schema 4: planner, sensor and legacy-mode tags.
    TEST_ASSERT_EQUAL_UINT32(3U, output.size());
    TEST_ASSERT_EQUAL_UINT8(0U, static_cast<std::uint8_t>(output[0]));
    TEST_ASSERT_EQUAL_UINT8(0U, static_cast<std::uint8_t>(output[1]));
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(1U, "").status ==
        ConfigurationCodecStatus::Success);
    TEST_ASSERT_FALSE(fermentation::decodeServiceConfigurationPayload(1U, "")
                          .document->actuatorPlannerParameters.has_value());
    const auto emptyV2 = fermentation::decodeServiceConfigurationPayload(
        fermentation::kCurrentServiceConfigurationSchemaVersion, output);
    TEST_ASSERT_TRUE(emptyV2.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_TRUE(emptyV2.document.has_value());
    TEST_ASSERT_FALSE(emptyV2.document->actuatorPlannerParameters.has_value());
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(1U, "x").status ==
        ConfigurationCodecStatus::TrailingBytes);
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(0U, "").status ==
        ConfigurationCodecStatus::UnsupportedSchema);
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion + 1U,
            output)
            .status == ConfigurationCodecStatus::UnsupportedSchema);

    ServiceConfiguration configured;
    configured.actuatorPlannerParameters = validPlannerParameters();
    TEST_ASSERT_TRUE(
        fermentation::encodeServiceConfigurationPayload(configured, output) ==
        ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(
        fermentation::configuration_limits::
                kServiceConfigurationSchema2MaximumPayloadBytes +
            2U,
        output.size());
    const auto decoded = fermentation::decodeServiceConfigurationPayload(
        fermentation::kCurrentServiceConfigurationSchemaVersion, output);
    TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_TRUE(decoded.document.has_value());
    TEST_ASSERT_TRUE(decoded.document->actuatorPlannerParameters.has_value());
    TEST_ASSERT_TRUE(*decoded.document->actuatorPlannerParameters ==
                     *configured.actuatorPlannerParameters);

    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion,
            std::string(1U, '\x02'))
            .status == ConfigurationCodecStatus::InvalidWireValue);
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion,
            std::string(1U, '\x01'))
            .status == ConfigurationCodecStatus::InvalidWireValue);
    auto nonFinite = output;
    for (std::size_t index = 41U; index < 49U; ++index)
        nonFinite[index] = static_cast<char>(0x7fU);
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion, nonFinite)
            .status == ConfigurationCodecStatus::InvalidWireValue);
    // Schema 3: ungueltiger Sensor-Optionaltag bzw. Trailing Bytes.
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion,
            std::string("\0x", 2U))
            .status == ConfigurationCodecStatus::InvalidWireValue);
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion,
            std::string("\0\0\0x", 4U))
            .status == ConfigurationCodecStatus::TrailingBytes);

    configured.actuatorPlannerParameters->minimumOnMillis = 0U;
    const std::string unchanged = output;
    TEST_ASSERT_TRUE(
        fermentation::encodeServiceConfigurationPayload(configured, output) ==
        ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_STRING(unchanged.c_str(), output.c_str());
}

fermentation::SensorCommissioningRecord validSensorRecord(
    std::size_t productProbes) {
    using fermentation::SensorRomOffset;
    const auto offset = [](double celsius) {
        return device_platform::SensorOffset::create(celsius).offset.value();
    };
    fermentation::SensorCommissioningRecord record;
    record.chamberAir = SensorRomOffset{0x160100000000FF28ULL, offset(0.5)};
    record.heatsink = SensorRomOffset{0xF40200000000FF28ULL, offset(-0.25)};
    constexpr uint64_t kProbeRoms[] = {
        0xD51000000000FF28ULL, 0x8B1100000000FF28ULL, 0x691200000000FF28ULL,
        0x371300000000FF28ULL};
    for (std::size_t i = 0U; i < productProbes; ++i) {
        record.productProbes.push_back(SensorRomOffset{
            kProbeRoms[i], offset(0.0625 * static_cast<double>(i))});
    }
    return record;
}

void setBigEndian64(std::string& payload, std::size_t index,
                    std::uint64_t value) {
    for (std::size_t i = 0U; i < 8U; ++i) {
        payload[index + i] =
            static_cast<char>((value >> (56U - 8U * i)) & 0xFFU);
    }
}

void test_service_configuration_schema_three_sensor_section_round_trips() {
    for (std::size_t probes = 0U; probes <= 4U; ++probes) {
        ServiceConfiguration configured;
        configured.sensorCommissioning = validSensorRecord(probes);
        std::string encoded;
        TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayload(
                             configured, encoded) ==
                         ConfigurationCodecStatus::Success);
        // Planer leer (1 Byte) + Sensorabschnitt 1 + 32 + 1 + 16 n.
        TEST_ASSERT_EQUAL_UINT32(1U + 34U + 16U * probes + 1U, encoded.size());
        const auto decoded = fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion, encoded);
        TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
        TEST_ASSERT_TRUE(decoded.document->sensorCommissioning ==
                         configured.sensorCommissioning);
        TEST_ASSERT_TRUE(fermentation::configurationContentEquals(
            *decoded.document, configured));
        // Kanonisch: erneutes Encodieren ist byte-identisch.
        std::string again;
        TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayload(
                             *decoded.document, again) ==
                         ConfigurationCodecStatus::Success);
        TEST_ASSERT_EQUAL_STRING(encoded.c_str(), again.c_str());
    }
    // Maximum: Planer vorhanden + vier Produktfuehler = 179 Byte.
    ServiceConfiguration full;
    full.actuatorPlannerParameters = validPlannerParameters();
    full.sensorCommissioning = validSensorRecord(4U);
    std::string encoded;
    TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayload(
                         full, encoded) == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(fermentation::configuration_limits::
                                 kMaximumServiceConfigurationPayloadBytes,
                             encoded.size());
    TEST_ASSERT_EQUAL_UINT32(180U, encoded.size());
    TEST_ASSERT_TRUE(
        fermentation::decodeServiceConfigurationPayload(
            fermentation::kCurrentServiceConfigurationSchemaVersion, encoded)
            .status == ConfigurationCodecStatus::Success);
}

void test_service_configuration_schema_three_sensor_section_is_strict() {
    ServiceConfiguration configured;
    configured.sensorCommissioning = validSensorRecord(1U);
    std::string valid;
    TEST_ASSERT_TRUE(
        fermentation::encodeServiceConfigurationPayload(configured, valid) ==
        ConfigurationCodecStatus::Success);
    const auto decodeStatus = [](const std::string& payload) {
        return fermentation::decodeServiceConfigurationPayload(
                   fermentation::kCurrentServiceConfigurationSchemaVersion,
                   payload)
            .status;
    };
    // Layout: [0] Planertag, [1] Sensortag, [2..9] ROM Luft, [10..17] Offset,
    // [18..25] ROM Kuehlkoerper, [26..33] Offset, [34] Anzahl, [35..] Produkt.
    auto zeroRom = valid;
    setBigEndian64(zeroRom, 2U, 0U);
    TEST_ASSERT_TRUE(decodeStatus(zeroRom) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto badAirCrc = valid;
    setBigEndian64(badAirCrc, 2U, 0x170100000000FF28ULL);
    TEST_ASSERT_TRUE(decodeStatus(badAirCrc) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto badHeatsinkCrc = valid;
    setBigEndian64(badHeatsinkCrc, 18U, 0xF50200000000FF28ULL);
    TEST_ASSERT_TRUE(decodeStatus(badHeatsinkCrc) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto badProductCrc = valid;
    setBigEndian64(badProductCrc, 35U, 0x8C1100000000FF28ULL);
    TEST_ASSERT_TRUE(decodeStatus(badProductCrc) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto duplicate = valid;
    setBigEndian64(duplicate, 18U, 0x160100000000FF28ULL);
    TEST_ASSERT_TRUE(decodeStatus(duplicate) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto duplicateProduct = valid;
    setBigEndian64(duplicateProduct, 35U, 0xF40200000000FF28ULL);
    TEST_ASSERT_TRUE(decodeStatus(duplicateProduct) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto tooMany = valid;
    tooMany[34] = static_cast<char>(5);
    TEST_ASSERT_TRUE(decodeStatus(tooMany) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto outOfRange = valid;
    setBigEndian64(outOfRange, 10U, 0x4026000000000000ULL);  // 11,0 Grad
    TEST_ASSERT_TRUE(decodeStatus(outOfRange) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto nonFinite = valid;
    setBigEndian64(nonFinite, 26U, 0x7FF8000000000000ULL);
    TEST_ASSERT_TRUE(decodeStatus(nonFinite) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    auto badTag = valid;
    badTag[1] = static_cast<char>(2);
    TEST_ASSERT_TRUE(decodeStatus(badTag) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    // Abgeschnitten und Trailing Byte.
    TEST_ASSERT_TRUE(decodeStatus(valid.substr(0U, valid.size() - 1U)) ==
                     ConfigurationCodecStatus::InvalidWireValue);
    TEST_ASSERT_TRUE(decodeStatus(valid + std::string(1U, 'x')) ==
                     ConfigurationCodecStatus::TrailingBytes);
    TEST_ASSERT_TRUE(decodeStatus(std::string(181U, '\0')) ==
                     ConfigurationCodecStatus::CapacityExceeded);

    // Ungueltige Modelle werden nicht encodiert und lassen die Ausgabe
    // unveraendert.
    std::string output = "old";
    ServiceConfiguration partial;
    partial.sensorCommissioning = validSensorRecord(0U);
    partial.sensorCommissioning->heatsink.reset();
    TEST_ASSERT_TRUE(
        fermentation::encodeServiceConfigurationPayload(partial, output) ==
        ConfigurationCodecStatus::InvalidDocument);
    ServiceConfiguration five;
    five.sensorCommissioning = validSensorRecord(4U);
    five.sensorCommissioning->productProbes.push_back(
        five.sensorCommissioning->productProbes.front());
    TEST_ASSERT_TRUE(
        fermentation::encodeServiceConfigurationPayload(five, output) ==
        ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_STRING("old", output.c_str());
}

void test_service_fan_modes_legacy_and_invalid_wire() {
    using namespace fermentation;
    ServiceConfiguration config;
    config.actuatorPlannerParameters = validPlannerParameters();
    config.actuatorPlannerParameters->innerFanPostRunMillis = 1234U;
    std::string legacy;
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayloadSchema3(config, legacy) ==
                     ConfigurationCodecStatus::Success);
    const auto old = decodeServiceConfigurationPayload(3U, legacy);
    TEST_ASSERT_TRUE(old.document.has_value());
    TEST_ASSERT_FALSE(old.document->innerFanMode.has_value());
    TEST_ASSERT_EQUAL_UINT64(
        1234U, old.document->actuatorPlannerParameters->innerFanPostRunMillis);
    for (const auto mode :
         {InnerFanDraftMode::AlwaysOn, InnerFanDraftMode::AlwaysOff,
          InnerFanDraftMode::Automatic}) {
        config.innerFanMode = mode;
        std::string encoded;
        TEST_ASSERT_TRUE(encodeServiceConfigurationPayload(config, encoded) ==
                         ConfigurationCodecStatus::Success);
        const auto decoded = decodeServiceConfigurationPayload(4U, encoded);
        TEST_ASSERT_TRUE(decoded.document.has_value());
        TEST_ASSERT_TRUE(decoded.document->innerFanMode == mode);
        TEST_ASSERT_EQUAL_UINT64(
            1234U,
            decoded.document->actuatorPlannerParameters->innerFanPostRunMillis);
        TEST_ASSERT_TRUE(
            decodeServiceConfigurationPayload(3U, encoded).status ==
            ConfigurationCodecStatus::TrailingBytes);
        encoded.back() = static_cast<char>(255);
        TEST_ASSERT_TRUE(
            decodeServiceConfigurationPayload(4U, encoded).status ==
            ConfigurationCodecStatus::InvalidWireValue);
    }
    config.innerFanMode = static_cast<InnerFanDraftMode>(99);
    std::string output = "unchanged";
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayload(config, output) ==
                     ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_STRING("unchanged", output.c_str());
    config.actuatorPlannerParameters.reset();
    config.innerFanMode = InnerFanDraftMode::Automatic;
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayload(config, output) ==
                     ConfigurationCodecStatus::InvalidDocument);
}

void test_service_configuration_schema_two_decodes_and_keeps_its_canonical_form() {
    ServiceConfiguration configured;
    configured.actuatorPlannerParameters = validPlannerParameters();
    std::string v2;
    TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayloadSchema2(
                         configured, v2) == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(81U, v2.size());
    const auto decoded = fermentation::decodeServiceConfigurationPayload(
        static_cast<std::uint32_t>(
            fermentation::ServiceConfigurationSchema::Version2),
        v2);
    TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_FALSE(decoded.document->sensorCommissioning.has_value());
    TEST_ASSERT_TRUE(*decoded.document->actuatorPlannerParameters ==
                     *configured.actuatorPlannerParameters);
    // V3-Kanonikform = V2-Payload + leerer Sensor-Optionaltag.
    std::string v3;
    TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayload(
                         configured, v3) == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_STRING((v2 + std::string(1U, '\0')).c_str(), v3.c_str());
    // Schema 2 kennt keinen Sensorabschnitt.
    configured.sensorCommissioning = validSensorRecord(0U);
    std::string rejected = "old";
    TEST_ASSERT_TRUE(fermentation::encodeServiceConfigurationPayloadSchema2(
                         configured, rejected) ==
                     ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_STRING("old", rejected.c_str());
    const auto tooLong = fermentation::decodeServiceConfigurationPayload(
        static_cast<std::uint32_t>(
            fermentation::ServiceConfigurationSchema::Version2),
        std::string(82U, '\0'));
    TEST_ASSERT_TRUE(tooLong.status ==
                     ConfigurationCodecStatus::CapacityExceeded);
    const auto emptyV2WithSensorTag =
        fermentation::decodeServiceConfigurationPayload(
            static_cast<std::uint32_t>(
                fermentation::ServiceConfigurationSchema::Version2),
            std::string(2U, '\0'));
    TEST_ASSERT_TRUE(emptyV2WithSensorTag.status ==
                     ConfigurationCodecStatus::TrailingBytes);
}

void test_program_catalog_round_trip_is_deterministic_and_preserves_notes() {
    auto catalog = fermentation::makeFactoryProgramCatalog();
    auto user = userProgram(1U);
    user.program.notes = "Zeile 1\nZeile 2";
    user.program.installed = false;
    user.program.enabled = false;
    catalog.programs.push_back(user);
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    const auto decoded = fermentation::decodeProgramCatalogPayload(1U, encoded);
    TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_STRING(
        "Zeile 1\nZeile 2",
        decoded.document->programs[4].program.notes.c_str());
    TEST_ASSERT_FALSE(decoded.document->programs[4].program.installed);
    TEST_ASSERT_FALSE(decoded.document->programs[4].program.enabled);
    std::string reencoded;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(
                         *decoded.document, reencoded) ==
                     ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(encoded.size(), reencoded.size());
    TEST_ASSERT_EQUAL_MEMORY(encoded.data(), reencoded.data(), encoded.size());
}

void test_program_catalog_factory_payload_has_fixed_golden_bytes() {
    const auto catalog = fermentation::makeFactoryProgramCatalog();
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    const auto expected = bytesFromHex(
        "0400000006000000000001ffff000b796f677572742d6d696c64000c4a6f6768757274"
        "206d"
        "696c640000010101010101010101000301000000000000040000000000060000000000"
        "01ff"
        "ff000b796f677572742d6669726d00114a6f6768757274207374696368666573740000"
        "0101"
        "0101010101010100030100000000000004000000000006000000000001ffff000a6d69"
        "6c6b"
        "2d6b65666972000a4d696c63686b656669720000010101010101000201000301000000"
        "0000"
        "0004000000000006000000000001ffff000b77617465722d6b65666972000b57617373"
        "6572"
        "6b656669720000010101010101000201000301000000000000010000");
    TEST_ASSERT_EQUAL_UINT32(expected.size(), encoded.size());
    TEST_ASSERT_EQUAL_MEMORY(expected.data(), encoded.data(), expected.size());
}

void test_program_catalog_rejects_truncated_trailing_and_capacity_payloads() {
    auto catalog = fermentation::makeFactoryProgramCatalog();
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    TEST_ASSERT_TRUE(fermentation::decodeProgramCatalogPayload(
                         1U, encoded.substr(0U, encoded.size() - 1U))
                         .status == ConfigurationCodecStatus::Truncated);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, encoded + "x").status ==
        ConfigurationCodecStatus::TrailingBytes);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, std::string(32769U, 'x'))
            .status == ConfigurationCodecStatus::CapacityExceeded);
}

void test_program_catalog_rejects_unknown_schema_mask_and_enum() {
    auto catalog = fermentation::makeFactoryProgramCatalog();
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    auto futureSchema = encoded;
    futureSchema[1] = 0;
    futureSchema[2] = 0;
    futureSchema[3] = 0;
    futureSchema[4] = 7;
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, futureSchema).status ==
        ConfigurationCodecStatus::UnsupportedSchema);

    auto unknownMask = encoded;
    unknownMask[5] = static_cast<char>(0x80U);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, unknownMask).status ==
        ConfigurationCodecStatus::InvalidWireValue);

    auto missingRequiredBit = encoded;
    missingRequiredBit[12] = static_cast<char>(
        static_cast<unsigned char>(missingRequiredBit[12]) & 0xFEU);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, missingRequiredBit)
            .status == ConfigurationCodecStatus::InvalidWireValue);

    auto invalidEnum = encoded;
    invalidEnum[49] = static_cast<char>(0xFFU);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, invalidEnum).status ==
        ConfigurationCodecStatus::InvalidWireValue);

    auto invalidBool = encoded;
    invalidBool[42] = static_cast<char>(0x02U);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, invalidBool).status ==
        ConfigurationCodecStatus::InvalidWireValue);

    auto invalidOptional = encoded;
    invalidOptional[51] = static_cast<char>(0x02U);
    TEST_ASSERT_TRUE(
        fermentation::decodeProgramCatalogPayload(1U, invalidOptional).status ==
        ConfigurationCodecStatus::InvalidWireValue);
}

void test_program_count_boundaries_are_checked_before_allocation() {
    TEST_ASSERT_TRUE(fermentation::decodeProgramCatalogPayload(
                         1U, std::string(1U, static_cast<char>(3U)))
                         .status == ConfigurationCodecStatus::InvalidWireValue);
    TEST_ASSERT_TRUE(fermentation::decodeProgramCatalogPayload(
                         1U, std::string(1U, static_cast<char>(17U)))
                         .status == ConfigurationCodecStatus::InvalidWireValue);
}

void test_schema_four_programs_migrate_to_schema_five_deterministically() {
    const auto catalog = fermentation::makeFactoryProgramCatalog();
    std::string current;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, current) ==
        ConfigurationCodecStatus::Success);
    const auto legacy = schemaFourCatalogFixture(current);
    // Zwei entfernte Einzelbytes je Programm: returnStrategy (seit Schema 6)
    // und der optional-Tag von maximumProductWaitMinutes (seit Schema 5).
    TEST_ASSERT_TRUE(
        legacy.size() +
            2U * fermentation::configuration_limits::kFactoryProgramCount ==
        current.size());
    const auto decoded = fermentation::decodeProgramCatalogPayload(1U, legacy);
    TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
    for (const auto& document : decoded.document->programs) {
        TEST_ASSERT_EQUAL_UINT32(fermentation::kCurrentProgramSchemaVersion,
                                 document.schema.version);
    }
    std::string reencoded;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(
                         *decoded.document, reencoded) ==
                     ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(current.size(), reencoded.size());
    TEST_ASSERT_EQUAL_MEMORY(current.data(), reencoded.data(), current.size());
}

void test_schema_four_late_decode_failure_publishes_no_partially_migrated_catalog() {
    const auto source = fermentation::makeFactoryProgramCatalog();
    std::string current;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(
                         source, current) == ConfigurationCodecStatus::Success);
    const auto legacy = schemaFourCatalogFixture(current);
    // First documents have already passed 4 -> 5 -> 6 when the last one fails.
    for (std::size_t missing = 1U; missing <= 16U; ++missing) {
        const auto partial = legacy.substr(0U, legacy.size() - missing);
        const auto result =
            fermentation::decodeProgramCatalogPayload(1U, partial);
        TEST_ASSERT_TRUE(result.status != ConfigurationCodecStatus::Success);
        TEST_ASSERT_FALSE(result.document.has_value());
        TEST_ASSERT_TRUE(
            fermentation::validateProgramCatalogPayload(1U, partial, &source) !=
            ConfigurationCodecStatus::Success);
    }
    std::string after;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(source, after) ==
                     ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_STRING(current.c_str(), after.c_str());
}

void test_invalid_catalog_encode_leaves_output_unchanged() {
    auto invalid = fermentation::makeFactoryProgramCatalog();
    invalid.programs.pop_back();
    std::string output = "old";
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(invalid, output) ==
        ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_STRING("old", output.c_str());
}

void test_factory_catalog_writer_allocation_follows_exact_payload_size() {
    // Native Regression fuer relative Host-Allokationen. Sie ist keine reale
    // ESP32-Heapgarantie und zaehlt das bereits vorhandene Katalogmodell nicht
    // als neuen Encode-Puffer.
    const auto catalog = fermentation::makeFactoryProgramCatalog();
    const auto calculated = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(catalog);
    TEST_ASSERT_TRUE(calculated.status == ConfigurationCodecStatus::Success);
    const std::size_t baseline = gLiveAllocBytes;
    gPeakAllocBytes = baseline;
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(calculated.payloadSize, encoded.size());
    const std::size_t peakDelta = gPeakAllocBytes - baseline;
    TEST_ASSERT_TRUE(peakDelta < 8192U);
    TEST_ASSERT_TRUE(
        peakDelta <
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes /
            4U);
}

void test_large_catalog_writer_allocation_follows_exact_payload_size() {
    const auto catalog = largeCatalog();
    const auto calculated = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(catalog);
    TEST_ASSERT_TRUE(calculated.status == ConfigurationCodecStatus::Success);
    const std::size_t baseline = gLiveAllocBytes;
    gPeakAllocBytes = baseline;
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    const std::size_t peakDelta = gPeakAllocBytes - baseline;
    TEST_ASSERT_TRUE(encoded.size() > 12000U);
    TEST_ASSERT_EQUAL_UINT32(calculated.payloadSize, encoded.size());
    TEST_ASSERT_TRUE(peakDelta < encoded.size() + 8192U);
}

void test_maximum_valid_catalog_has_exact_canonical_payload_size() {
    const auto catalog = maximumValidCatalog();
    TEST_ASSERT_TRUE(fermentation::validateProgramCatalog(catalog) ==
                     fermentation::ProgramCatalogStatus::Success);
    const auto calculated = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(catalog);
    TEST_ASSERT_TRUE(calculated.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(19932U, calculated.payloadSize);
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(19932U, encoded.size());
}

void test_global_payload_boundary_uses_production_size_calculation() {
    auto exact = maximumValidCatalog();
    const auto validSize = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(exact);
    TEST_ASSERT_EQUAL_UINT32(19932U, validSize.payloadSize);
    exact.programs.back().program.notes.append(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes -
            validSize.payloadSize,
        'x');
    const auto exactSize = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(exact);
    TEST_ASSERT_TRUE(exactSize.status == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes,
        exactSize.payloadSize);
    const std::string oldOutput("old\0payload", 11U);
    std::string output = oldOutput;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(exact, output) ==
                     ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_UINT32(oldOutput.size(), output.size());
    TEST_ASSERT_EQUAL_MEMORY(oldOutput.data(), output.data(), oldOutput.size());

    exact.programs.back().program.notes.push_back('x');
    const auto overSize = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(exact);
    TEST_ASSERT_TRUE(overSize.status ==
                     ConfigurationCodecStatus::CapacityExceeded);
    const std::size_t baseline = gLiveAllocBytes;
    gPeakAllocBytes = baseline;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(exact, output) ==
                     ConfigurationCodecStatus::CapacityExceeded);
    TEST_ASSERT_EQUAL_UINT32(baseline, gPeakAllocBytes);
    TEST_ASSERT_EQUAL_UINT32(oldOutput.size(), output.size());
    TEST_ASSERT_EQUAL_MEMORY(oldOutput.data(), output.data(), oldOutput.size());
}

void test_successful_encode_can_hold_catalog_old_output_and_new_payload() {
    const auto catalog = fermentation::makeFactoryProgramCatalog();
    const auto calculated = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(catalog);
    std::string output(4096U, 'o');
    const std::size_t baseline = gLiveAllocBytes;
    gPeakAllocBytes = baseline;
    TEST_ASSERT_TRUE(fermentation::encodeProgramCatalogPayload(
                         catalog, output) == ConfigurationCodecStatus::Success);
    TEST_ASSERT_EQUAL_UINT32(calculated.payloadSize, output.size());
    const std::size_t peakDelta = gPeakAllocBytes - baseline;
    TEST_ASSERT_TRUE(peakDelta >= calculated.payloadSize);
    TEST_ASSERT_TRUE(peakDelta < calculated.payloadSize + 8192U);
}

void test_large_catalog_decode_does_not_materialize_a_second_full_catalog() {
    const auto catalog = largeCatalog();
    std::string encoded;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encoded) ==
        ConfigurationCodecStatus::Success);
    const std::size_t baseline = gLiveAllocBytes;
    gPeakAllocBytes = baseline;
    const auto decoded = fermentation::decodeProgramCatalogPayload(1U, encoded);
    TEST_ASSERT_TRUE(decoded.status == ConfigurationCodecStatus::Success);
    const std::size_t peakDelta = gPeakAllocBytes - baseline;
    TEST_ASSERT_TRUE(peakDelta < encoded.size() * 2U);
}

void test_large_catalog_copy_migration_keeps_only_source_and_candidate() {
    auto source = largeCatalog();
    for (auto& document : source.programs) {
        document.schema.version =
            fermentation::kMinimumMigratableProgramSchemaVersion;
        document.schema.presentFields =
            fermentation::kSchema4RequiredProgramFields;
        document.program.maximumProductWaitMinutes.reset();
    }
    const auto sourceBefore = source;
    const std::size_t baseline = gLiveAllocBytes;
    gPeakAllocBytes = baseline;
    const auto migrated =
        fermentation::migrateProgramCatalogDocumentsToCurrentSchema(source);
    TEST_ASSERT_TRUE(migrated.status ==
                     fermentation::CopyMigrationStatus::Migrated);
    TEST_ASSERT_TRUE(migrated.document.has_value());
    const std::size_t peakDelta = gPeakAllocBytes - baseline;
    TEST_ASSERT_TRUE(peakDelta < 30000U);
    for (const auto& document : migrated.document->programs) {
        TEST_ASSERT_EQUAL_UINT32(fermentation::kCurrentProgramSchemaVersion,
                                 document.schema.version);
    }
    TEST_ASSERT_TRUE(
        fermentation::configurationContentEquals(sourceBefore, source));
}

}  // namespace

// ---- M-H1: single-program payload sized from its exact length -------------
struct SingleProgramCase {
    std::string name;
    fermentation::ProgramDocument document;
};

std::uint64_t fnv1a64(const std::string& bytes) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char byte : bytes) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return hash;
}

std::vector<SingleProgramCase> singleProgramCases() {
    std::vector<SingleProgramCase> cases;
    const auto factory = fermentation::makeFactoryProgramCatalog();
    for (std::size_t index = 0U; index < factory.programs.size(); ++index) {
        cases.push_back(
            {"factory" + std::to_string(index), factory.programs[index]});
        auto maximized = factory.programs[index];
        maximizeProgramPayload(maximized);
        cases.push_back(
            {"factory" + std::to_string(index) + "_max", std::move(maximized)});
    }
    cases.push_back({"user_min", userProgram(1U)});
    const auto maximum = maximumValidCatalog();
    for (std::size_t index = 0U; index < maximum.programs.size(); ++index) {
        cases.push_back(
            {"maxvalid" + std::to_string(index), maximum.programs[index]});
    }
    auto smallest = maximum.programs.front();
    smallest.program.id = "a";
    smallest.program.name = "n";
    smallest.program.notes.clear();
    cases.push_back({"min_runnable", std::move(smallest)});
    std::size_t variant = 0U;
    for (const auto preference :
         {fermentation::SensorPreference::AirOnly,
          fermentation::SensorPreference::ProductRequired}) {
        for (const auto policy :
             {fermentation::ProductSensorFailurePolicy::WaitForUser,
              fermentation::ProductSensorFailurePolicy::StopToSafeState}) {
            for (const auto mode :
                 {fermentation::CompletionMode::FinishWithoutCooling,
                  fermentation::CompletionMode::CoolThenFinish}) {
                auto bare = maximum.programs.front();
                bare.program.sensorPreference = preference;
                bare.program.productSensorFailure.policy = policy;
                bare.program.productSensorFailure.fallbackDelaySeconds.reset();
                bare.program.completion.mode = mode;
                bare.program.completion.coolingTargetCelsius.reset();
                bare.program.completion.holdDurationMinutes.reset();
                bare.program.maximumProductWaitMinutes.reset();
                bare.program.preheat = false;
                cases.push_back(
                    {"bare" + std::to_string(variant++), std::move(bare)});
            }
        }
    }
    return cases;
}

// Reference values captured from encodeProgramDocumentPayload at 76cb4ce
// (before M-H1): status 1 = InvalidDocument, 0 = Success. Raw factory
// programs are not runnable and must keep reporting InvalidDocument.
struct SingleProgramGolden {
    const char* name;
    int status;
    std::size_t size;
    std::uint64_t fnv;
};

constexpr SingleProgramGolden kSingleProgramGolden[] = {
    {"factory0", 1, 0U, 0ULL},
    {"factory0_max", 0, 1218U, 1035242935278900912ULL},
    {"factory1", 1, 0U, 0ULL},
    {"factory1_max", 0, 1218U, 12535976576220135718ULL},
    {"factory2", 1, 0U, 0ULL},
    {"factory2_max", 0, 1217U, 17279747287355055547ULL},
    {"factory3", 1, 0U, 0ULL},
    {"factory3_max", 0, 1218U, 17704284975757737540ULL},
    {"user_min", 1, 0U, 0ULL},
    {"maxvalid0", 0, 1218U, 1035242935278900912ULL},
    {"maxvalid1", 0, 1218U, 12535976576220135718ULL},
    {"maxvalid2", 0, 1217U, 17279747287355055547ULL},
    {"maxvalid3", 0, 1218U, 17704284975757737540ULL},
    {"maxvalid4", 0, 1255U, 13840307364542956325ULL},
    {"maxvalid5", 0, 1255U, 15891398851159200728ULL},
    {"maxvalid6", 0, 1255U, 15124028291048771283ULL},
    {"maxvalid7", 0, 1255U, 3414023962981808870ULL},
    {"maxvalid8", 0, 1255U, 8649763367216654913ULL},
    {"maxvalid9", 0, 1255U, 1944929813609423044ULL},
    {"maxvalid10", 0, 1255U, 5027189069098456639ULL},
    {"maxvalid11", 0, 1255U, 2358814652219601858ULL},
    {"maxvalid12", 0, 1255U, 1167037135635565805ULL},
    {"maxvalid13", 0, 1255U, 3350140590563894208ULL},
    {"maxvalid14", 0, 1255U, 4534533930825892501ULL},
    {"maxvalid15", 0, 1255U, 4086458090020656264ULL},
    {"min_runnable", 0, 89U, 5975182521821498679ULL},
    {"bare0", 1, 0U, 0ULL},
    {"bare1", 1, 0U, 0ULL},
    {"bare2", 1, 0U, 0ULL},
    {"bare3", 1, 0U, 0ULL},
    {"bare4", 0, 1198U, 91159984341863428ULL},
    {"bare5", 1, 0U, 0ULL},
    {"bare6", 0, 1198U, 5757747247549920871ULL},
    {"bare7", 1, 0U, 0ULL},
};

void test_single_program_payload_matches_reference_golden() {
    const auto cases = singleProgramCases();
    TEST_ASSERT_EQUAL_UINT32(
        sizeof(kSingleProgramGolden) / sizeof(kSingleProgramGolden[0]),
        cases.size());
    for (std::size_t index = 0U; index < cases.size(); ++index) {
        const auto& golden = kSingleProgramGolden[index];
        TEST_ASSERT_EQUAL_STRING(golden.name, cases[index].name.c_str());
        const std::string oldOutput("old\0payload", 11U);
        std::string out = oldOutput;
        const auto status = fermentation::encodeProgramDocumentPayload(
            cases[index].document, out);
        TEST_ASSERT_EQUAL_INT(golden.status, static_cast<int>(status));
        if (golden.status == 0) {
            TEST_ASSERT_EQUAL_UINT32(golden.size, out.size());
            TEST_ASSERT_TRUE(golden.fnv == fnv1a64(out));
        } else {
            TEST_ASSERT_EQUAL_UINT32(oldOutput.size(), out.size());
            TEST_ASSERT_EQUAL_MEMORY(oldOutput.data(), out.data(),
                                     oldOutput.size());
        }
    }
}

void test_single_program_payload_concatenates_into_catalog_payload() {
    // Independent of the single-program writer: the catalog payload is the
    // count byte followed by the program documents.
    const auto catalog = maximumValidCatalog();
    std::string encodedCatalog;
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramCatalogPayload(catalog, encodedCatalog) ==
        ConfigurationCodecStatus::Success);
    std::string expected(1U, static_cast<char>(catalog.programs.size()));
    for (const auto& document : catalog.programs) {
        std::string single;
        TEST_ASSERT_TRUE(
            fermentation::encodeProgramDocumentPayload(document, single) ==
            ConfigurationCodecStatus::Success);
        expected += single;
    }
    TEST_ASSERT_EQUAL_UINT32(expected.size(), encodedCatalog.size());
    TEST_ASSERT_TRUE(expected == encodedCatalog);
}

void test_single_program_invalid_inputs_keep_status_and_output() {
    auto invalid = maximumValidCatalog().programs.front();
    invalid.program.sensorPreference =
        static_cast<fermentation::SensorPreference>(99U);
    const std::string oldOutput("old\0payload", 11U);
    std::string out = oldOutput;
    TEST_ASSERT_TRUE(fermentation::encodeProgramDocumentPayload(invalid, out) ==
                     ConfigurationCodecStatus::InvalidDocument);
    TEST_ASSERT_EQUAL_UINT32(oldOutput.size(), out.size());
    TEST_ASSERT_EQUAL_MEMORY(oldOutput.data(), out.data(), oldOutput.size());

    auto oversized = maximumValidCatalog().programs.front();
    oversized.program.notes.assign(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes,
        'x');
    out = oldOutput;
    // Reference (76cb4ce) and M-H1 both report CapacityExceeded here.
    TEST_ASSERT_TRUE(
        fermentation::encodeProgramDocumentPayload(oversized, out) ==
        ConfigurationCodecStatus::CapacityExceeded);
    TEST_ASSERT_EQUAL_UINT32(oldOutput.size(), out.size());
    TEST_ASSERT_EQUAL_MEMORY(oldOutput.data(), out.data(), oldOutput.size());
}

void test_single_program_maximum_is_derived_from_model_limits() {
    // Upper bound = payload of a maximal program with empty strings (all
    // optionals present, production size function) + the string limits.
    auto base = maximumValidCatalog().programs.back();
    base.program.id.clear();
    base.program.name.clear();
    base.program.notes.clear();
    fermentation::ProgramCatalog one;
    one.programs.push_back(base);
    const auto empty = fermentation::configuration_codec_internal::
        calculateProgramCatalogPayloadSize(one);
    TEST_ASSERT_TRUE(empty.status == ConfigurationCodecStatus::Success);
    const std::size_t bound =
        (empty.payloadSize - 1U) +
        fermentation::configuration_limits::kMaximumProgramIdBytes +
        fermentation::configuration_limits::kMaximumVisibleNameBytes +
        fermentation::configuration_limits::kMaximumNotesBytes;
    std::size_t largest = 0U;
    for (const auto& c : singleProgramCases()) {
        std::string out;
        if (fermentation::encodeProgramDocumentPayload(c.document, out) ==
            ConfigurationCodecStatus::Success) {
            TEST_ASSERT_TRUE(out.size() <= bound);
            largest = std::max(largest, out.size());
        }
    }
    TEST_ASSERT_EQUAL_UINT32(bound, largest);
    TEST_ASSERT_EQUAL_UINT32(1255U, bound);
    TEST_ASSERT_TRUE(
        bound <
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes);
}

void test_single_program_largest_allocation_follows_exact_size() {
    // Native relative regression; not an ESP32 heap guarantee. Reference
    // (76cb4ce) largest request for every valid case: 32769 B.
    for (const auto& c : singleProgramCases()) {
        std::string out;
        gLargestAllocRequest = 0U;
        const auto status =
            fermentation::encodeProgramDocumentPayload(c.document, out);
        if (status != ConfigurationCodecStatus::Success) {
            continue;
        }
        TEST_ASSERT_TRUE(gLargestAllocRequest <= out.size() + 1U);
        TEST_ASSERT_TRUE(gLargestAllocRequest < 4096U);
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_single_program_payload_matches_reference_golden);
    RUN_TEST(test_single_program_payload_concatenates_into_catalog_payload);
    RUN_TEST(test_single_program_invalid_inputs_keep_status_and_output);
    RUN_TEST(test_single_program_maximum_is_derived_from_model_limits);
    RUN_TEST(test_single_program_largest_allocation_follows_exact_size);
    RUN_TEST(
        test_schema_four_late_decode_failure_publishes_no_partially_migrated_catalog);
    RUN_TEST(test_sensor_preference_wire_ids_are_explicit_in_both_directions);
    RUN_TEST(test_failure_policy_wire_ids_are_explicit_in_both_directions);
    RUN_TEST(test_completion_mode_wire_ids_are_explicit_in_both_directions);
    RUN_TEST(test_user_configuration_payload_golden_bytes_and_round_trip);
    RUN_TEST(
        test_user_configuration_full_envelope_golden_bytes_has_no_old_fields);
    RUN_TEST(test_user_configuration_v1_v2_schema_contract);
    RUN_TEST(test_user_codec_rejects_missing_extra_and_oversized_payloads);
    RUN_TEST(
        test_payload_capacity_boundaries_are_independent_from_field_validation);
    RUN_TEST(test_invalid_user_encode_leaves_output_unchanged);
    RUN_TEST(test_service_configuration_schema_one_two_and_strict_payloads);
    RUN_TEST(test_service_fan_modes_legacy_and_invalid_wire);
    RUN_TEST(
        test_service_configuration_schema_three_sensor_section_round_trips);
    RUN_TEST(test_service_configuration_schema_three_sensor_section_is_strict);
    RUN_TEST(
        test_service_configuration_schema_two_decodes_and_keeps_its_canonical_form);
    RUN_TEST(
        test_program_catalog_round_trip_is_deterministic_and_preserves_notes);
    RUN_TEST(test_program_catalog_factory_payload_has_fixed_golden_bytes);
    RUN_TEST(
        test_program_catalog_rejects_truncated_trailing_and_capacity_payloads);
    RUN_TEST(test_program_catalog_rejects_unknown_schema_mask_and_enum);
    RUN_TEST(
        test_schema_four_programs_migrate_to_schema_five_deterministically);
    RUN_TEST(test_program_count_boundaries_are_checked_before_allocation);
    RUN_TEST(test_invalid_catalog_encode_leaves_output_unchanged);
    RUN_TEST(test_factory_catalog_writer_allocation_follows_exact_payload_size);
    RUN_TEST(test_large_catalog_writer_allocation_follows_exact_payload_size);
    RUN_TEST(test_maximum_valid_catalog_has_exact_canonical_payload_size);
    RUN_TEST(test_global_payload_boundary_uses_production_size_calculation);
    RUN_TEST(
        test_successful_encode_can_hold_catalog_old_output_and_new_payload);
    RUN_TEST(
        test_large_catalog_decode_does_not_materialize_a_second_full_catalog);
    RUN_TEST(test_large_catalog_copy_migration_keeps_only_source_and_candidate);
    return UNITY_END();
}
