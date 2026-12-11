#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>

#include <unity.h>

#include "configuration_document_codec.hpp"
#include "configuration_documents.hpp"
#include "configuration_parameter_draft.hpp"

namespace {
using namespace fermentation;

static_assert(!std::is_convertible<InnerFanConfigurationDraft,
                                   ServiceConfiguration>::value,
              "detached fan draft must not be a service configuration");
static_assert(
    !std::is_convertible<CapDeltaDraftResult, ActuatorPlannerParameters>::value,
    "preview must not be an apply-ready parameter set");

// Test-only values. The legacy numeric fan field is a synthetic zero, not
// an approved automatic-mode default.
ActuatorPlannerParameters fixture() {
    ActuatorPlannerParameters p;
    p.switchingWindowMillis = 10'000U;
    p.minimumOnMillis = 2'000U;
    p.minimumOffMillis = 2'000U;
    p.polarityDeadTimeMillis = 500U;
    p.pulseAccumulatorCapMillis = 3'000U;
    p.counterDirectionConfirmationQuoteThreshold = 0.5;
    p.counterDirectionConfirmationDurationMillis = 10'000U;
    p.requestWatchdogMillis = 20'000U;
    p.outerFanPostRunMillis = 15'000U;
    return p;
}

// Host-only representation of the incomplete Owner wish. It has no path to
// ServiceConfiguration and the independent auto-mode duration stays absent.
struct HostFactoryWish {
    ActuatorPlannerParameters syntheticProjection{fixture()};
    std::optional<std::uint64_t> automaticRunOn;
};
static_assert(
    !std::is_convertible<HostFactoryWish, ServiceConfiguration>::value,
    "test wish cannot be installed as service configuration");

void test_owner_factory_wish_remains_incomplete() {
    const HostFactoryWish wish;
    TEST_ASSERT_FALSE(wish.automaticRunOn.has_value());
    TEST_ASSERT_TRUE(
        classifyActuatorPlannerParameters(wish.syntheticProjection) ==
        ActuatorPlannerParametersValidation::Valid);
    InnerFanConfigurationDraft fan;
    TEST_ASSERT_FALSE(fan.autoRunOnMillis().has_value());
    TEST_ASSERT_TRUE(fan.mode() == InnerFanDraftMode::AlwaysOn);
    ServiceConfiguration service;
    TEST_ASSERT_FALSE(service.actuatorPlannerParameters.has_value());
}

void test_existing_absolute_cap_roundtrips_without_mutating_input() {
    const auto source = fixture();
    TEST_ASSERT_TRUE(displayCapDeltaMillis(source).has_value());
    TEST_ASSERT_EQUAL_UINT64(1'000U, *displayCapDeltaMillis(source));
    const auto preview = previewCapDelta(source, source.minimumOnMillis,
                                         displayCapDeltaMillis(source));
    TEST_ASSERT_TRUE(preview.status == CapDeltaDraftStatus::StructurallyValid);
    TEST_ASSERT_TRUE(preview.absoluteCapMillis.has_value());
    TEST_ASSERT_EQUAL_UINT64(source.pulseAccumulatorCapMillis,
                             *preview.absoluteCapMillis);
    TEST_ASSERT_FALSE(preview.widensExistingCap);
    TEST_ASSERT_TRUE(source == fixture());
}

void test_partial_invalid_and_overflow_never_produce_a_cap() {
    ActuatorPlannerParameters unconfigured;
    TEST_ASSERT_TRUE(previewCapDelta(unconfigured, 1U, 1U).status ==
                     CapDeltaDraftStatus::UnconfiguredSource);
    auto partial = fixture();
    partial.requestWatchdogMillis = 0U;
    TEST_ASSERT_TRUE(previewCapDelta(partial, 1U, 1U).status ==
                     CapDeltaDraftStatus::InvalidSource);
    TEST_ASSERT_FALSE(displayCapDeltaMillis(partial).has_value());
    const auto source = fixture();
    TEST_ASSERT_TRUE(previewCapDelta(source, std::nullopt, 1U).status ==
                     CapDeltaDraftStatus::Incomplete);
    TEST_ASSERT_TRUE(previewCapDelta(source, 1U, std::nullopt).status ==
                     CapDeltaDraftStatus::Incomplete);
    TEST_ASSERT_TRUE(previewCapDelta(source, 0U, 1U).status ==
                     CapDeltaDraftStatus::InvalidCandidate);
    TEST_ASSERT_TRUE(previewCapDelta(source, 10'001U, 0U).status ==
                     CapDeltaDraftStatus::InvalidCandidate);
    const auto overflow = previewCapDelta(
        source, 2'000U, std::numeric_limits<std::uint64_t>::max());
    TEST_ASSERT_TRUE(overflow.status == CapDeltaDraftStatus::Overflow);
    TEST_ASSERT_FALSE(overflow.absoluteCapMillis.has_value());
    TEST_ASSERT_FALSE(overflow.widensExistingCap);
    auto invalidCap = fixture();
    invalidCap.pulseAccumulatorCapMillis = 1U;
    TEST_ASSERT_FALSE(displayCapDeltaMillis(invalidCap).has_value());
}

void test_cap_boundary_and_widening_are_explicit() {
    const auto source = fixture();
    const auto zero = previewCapDelta(source, 2'000U, 0U);
    TEST_ASSERT_TRUE(zero.status == CapDeltaDraftStatus::StructurallyValid);
    TEST_ASSERT_EQUAL_UINT64(2'000U, *zero.absoluteCapMillis);
    TEST_ASSERT_FALSE(zero.widensExistingCap);
    const auto widened = previewCapDelta(source, 2'500U, 1'000U);
    TEST_ASSERT_TRUE(widened.status == CapDeltaDraftStatus::StructurallyValid);
    TEST_ASSERT_EQUAL_UINT64(3'500U, *widened.absoluteCapMillis);
    TEST_ASSERT_TRUE(widened.widensExistingCap);
    const auto maxDelta = std::numeric_limits<std::uint64_t>::max() - 2'000U;
    const auto max = previewCapDelta(source, 2'000U, maxDelta);
    TEST_ASSERT_TRUE(max.status == CapDeltaDraftStatus::StructurallyValid);
    TEST_ASSERT_EQUAL_UINT64(std::numeric_limits<std::uint64_t>::max(),
                             *max.absoluteCapMillis);
    auto legacy = source;
    legacy.pulseAccumulatorCapMillis = *max.absoluteCapMillis;
    TEST_ASSERT_EQUAL_UINT64(maxDelta, *displayCapDeltaMillis(legacy));
}

void test_detached_preview_does_not_change_service_wire() {
    ServiceConfiguration config;
    TEST_ASSERT_FALSE(config.actuatorPlannerParameters.has_value());
    std::string absentBefore;
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayload(config, absentBefore) ==
                     ConfigurationCodecStatus::Success);
    const auto p = fixture();
    static_cast<void>(previewCapDelta(p, p.minimumOnMillis, 1'000U));
    InnerFanConfigurationDraft fan;
    TEST_ASSERT_TRUE(fan.setMode(InnerFanDraftMode::AlwaysOff));
    TEST_ASSERT_TRUE(fan.setAutoRunOnMillis("400"));
    std::string absentAfter;
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayload(config, absentAfter) ==
                     ConfigurationCodecStatus::Success);
    TEST_ASSERT_TRUE(absentAfter == absentBefore);
    TEST_ASSERT_FALSE(config.actuatorPlannerParameters.has_value());

    config.actuatorPlannerParameters = p;
    std::string encoded;
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayload(config, encoded) ==
                     ConfigurationCodecStatus::Success);
    const auto decoded = decodeServiceConfigurationPayload(
        kCurrentServiceConfigurationSchemaVersion, encoded);
    TEST_ASSERT_TRUE(decoded.document.has_value());
    TEST_ASSERT_TRUE(decoded.document->actuatorPlannerParameters.has_value());
    TEST_ASSERT_TRUE(*decoded.document->actuatorPlannerParameters == p);
    TEST_ASSERT_EQUAL_UINT64(
        1'000U,
        *displayCapDeltaMillis(*decoded.document->actuatorPlannerParameters));
    std::string schema2;
    TEST_ASSERT_TRUE(encodeServiceConfigurationPayloadSchema2(
                         config, schema2) == ConfigurationCodecStatus::Success);
    const auto legacy = decodeServiceConfigurationPayload(
        static_cast<std::uint32_t>(ServiceConfigurationSchema::Version2),
        schema2);
    TEST_ASSERT_TRUE(legacy.document.has_value());
    TEST_ASSERT_TRUE(legacy.document->actuatorPlannerParameters.has_value());
    TEST_ASSERT_TRUE(*legacy.document->actuatorPlannerParameters == p);
    TEST_ASSERT_EQUAL_UINT64(
        1'000U,
        *displayCapDeltaMillis(*legacy.document->actuatorPlannerParameters));
}

void test_fan_mode_and_missing_duration_are_independent() {
    InnerFanConfigurationDraft draft;
    TEST_ASSERT_TRUE(draft.mode() == InnerFanDraftMode::AlwaysOn);
    TEST_ASSERT_FALSE(draft.autoRunOnMillis().has_value());
    TEST_ASSERT_FALSE(draft.displayAutoRunOnMillis().has_value());
    TEST_ASSERT_TRUE(draft.setAutoRunOnMillis("0"));
    TEST_ASSERT_EQUAL_STRING("0", draft.displayAutoRunOnMillis()->c_str());
    TEST_ASSERT_TRUE(draft.setAutoRunOnMillis("1234"));
    TEST_ASSERT_TRUE(draft.setMode(InnerFanDraftMode::AlwaysOff));
    TEST_ASSERT_TRUE(draft.setMode(InnerFanDraftMode::Automatic));
    TEST_ASSERT_EQUAL_UINT64(1'234U, *draft.autoRunOnMillis());
    TEST_ASSERT_FALSE(draft.setMode(static_cast<InnerFanDraftMode>(99)));
    TEST_ASSERT_TRUE(draft.mode() == InnerFanDraftMode::Automatic);
    TEST_ASSERT_FALSE(draft.setModeCode(256U));
    TEST_ASSERT_FALSE(
        draft.setModeCode(std::numeric_limits<std::uint64_t>::max()));
    TEST_ASSERT_TRUE(draft.mode() == InnerFanDraftMode::Automatic);
    TEST_ASSERT_TRUE(draft.setModeCode(1U));
    TEST_ASSERT_TRUE(draft.mode() == InnerFanDraftMode::AlwaysOff);
    TEST_ASSERT_EQUAL_STRING("1234", draft.displayAutoRunOnMillis()->c_str());
}

void test_fan_duration_rejects_invalid_and_unrepresentable_input() {
    InnerFanConfigurationDraft draft;
    TEST_ASSERT_TRUE(draft.setAutoRunOnMillis("7"));
    for (const auto invalid :
         {"", "-1", "+1", " 1", "1ms", "1.0", "18446744073709551616"}) {
        TEST_ASSERT_FALSE(draft.setAutoRunOnMillis(invalid));
        TEST_ASSERT_EQUAL_UINT64(7U, *draft.autoRunOnMillis());
    }
    TEST_ASSERT_TRUE(draft.setAutoRunOnMillis("18446744073709551615"));
    TEST_ASSERT_EQUAL_UINT64(std::numeric_limits<std::uint64_t>::max(),
                             *draft.autoRunOnMillis());
    TEST_ASSERT_EQUAL_STRING("18446744073709551615",
                             draft.displayAutoRunOnMillis()->c_str());
}
}  // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_owner_factory_wish_remains_incomplete);
    RUN_TEST(test_existing_absolute_cap_roundtrips_without_mutating_input);
    RUN_TEST(test_partial_invalid_and_overflow_never_produce_a_cap);
    RUN_TEST(test_cap_boundary_and_widening_are_explicit);
    RUN_TEST(test_detached_preview_does_not_change_service_wire);
    RUN_TEST(test_fan_mode_and_missing_duration_are_independent);
    RUN_TEST(test_fan_duration_rejects_invalid_and_unrepresentable_input);
    return UNITY_END();
}
