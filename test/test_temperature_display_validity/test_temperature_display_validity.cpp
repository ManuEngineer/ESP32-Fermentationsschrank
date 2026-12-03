#include <unity.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../main/fermentation_ui_renderer.hpp"
#include "../../main/r1_control_trial_profile.hpp"
#include "control_sensor_evidence.hpp"
#include "device_platform.hpp"
#include "fermentation_application.hpp"
#include "fermentation_ui_text.hpp"
#include "mock_time_zone_resolver.hpp"
#include "simulated_persistent_state_store.hpp"
#include "temperature_source.hpp"
#include "virtual_time_source.hpp"

// R1 trial plan S10: a role judged by a quality pipeline never shows a raw
// (possibly implausible) value, and Home names every non-Valid state. All cases
// run the real path producer -> application -> uiSnapshot() -> screen model,
// publishing raw samples and evidence exactly like app_main, so the technical
// sample is always fresh. TEST fixtures only.

namespace {

using namespace fermentation;

class ScriptedSource final : public device_platform::ITemperatureSource {
   public:
    explicit ScriptedSource(const device_platform::VirtualTimeSource& time)
        : time_(time) {}
    void set(double celsius) {
        celsius_ = celsius;
        status_ = device_platform::TemperatureSampleStatus::Ok;
        stamp_ = time_.monotonicMillis();
    }
    void fail(device_platform::TemperatureSampleStatus status) {
        status_ = status;
        stamp_ = time_.monotonicMillis();
    }
    [[nodiscard]] device_platform::TemperatureReading read() const override {
        const bool ok = status_ == device_platform::TemperatureSampleStatus::Ok;
        return device_platform::TemperatureReading::create(
                   device_platform::SensorIdentity::create(rom_).identity,
                   stamp_, status_,
                   ok ? std::optional<double>{celsius_} : std::nullopt)
            .reading.value();
    }
    std::uint64_t rom_{0x28A60000006C7248ULL};

   private:
    const device_platform::VirtualTimeSource& time_;
    double celsius_{20.0};
    device_platform::TemperatureSampleStatus status_{
        device_platform::TemperatureSampleStatus::MissingSample};
    std::uint64_t stamp_{0U};
};

ControlSensorQualityConfigs trialConfigs() {
    return r1_trial::trialSensorQualityConfigs();
}

ControlSensorQualityConfigs withoutProduct() {
    auto configs = r1_trial::trialSensorQualityConfigs();
    configs.product.reset();
    return configs;
}

struct Rig {
    device_platform::DevicePlatform platform;
    device_platform_test_support::SimulatedPersistentStateStore store;
    device_platform_test_support::MockTimeZoneResolver timeZoneResolver;
    device_platform::VirtualTimeSource time;
    ScriptedSource air{time};
    ScriptedSource cooling{time};
    ScriptedSource product{time};
    ControlSensorEvidenceProducer producer;
    FermentationApplication application;

    explicit Rig(const ControlSensorQualityConfigs& configs)
        : producer(air, cooling, product, time, configs) {
        time.setUnixTimeSeconds(1'700'000'000LL);
        time.advanceMonotonicMillis(10'000U);
        TEST_ASSERT_TRUE(platform.begin({true}));
        TEST_ASSERT_TRUE(
            application.begin(platform, store, timeZoneResolver, time));
    }

    // One sampler period: new readings, then the publication order of
    // publishControlSensorEvidence() in app_main.
    void publish() {
        application.publishRawTemperatureSamples(producer.readRawSamples());
        if (const auto evidence = producer.sample(ProcessState::Standby)) {
            application.publishOwningRuntimeEvidence(*evidence);
        }
    }
    void ok(double celsius, int times = 1) {
        for (int i = 0; i < times; ++i) {
            time.advanceMonotonicMillis(2'000U);
            air.set(39.0);
            cooling.set(21.1);
            product.set(celsius);
            publish();
        }
    }
    void missing(int times = 1) {
        for (int i = 0; i < times; ++i) {
            time.advanceMonotonicMillis(2'000U);
            air.set(39.0);
            cooling.set(21.1);
            product.fail(
                device_platform::TemperatureSampleStatus::MissingSample);
            publish();
        }
    }
};

struct Shown {
    std::string value;
    std::string label;
    device_platform::ThemeToken labelToken{};
};

struct Observation {
    TemperatureView view;
    Shown home;
    Shown technical;
    std::vector<std::string> allTexts;
};

std::size_t indexOf(const FermentationUiSnapshot& snapshot,
                    FermentationTemperatureRole role) {
    for (std::size_t i = 0U; i < snapshot.temperatures.size(); ++i) {
        if (snapshot.temperatures[i].role == role) return i;
    }
    TEST_FAIL_MESSAGE("role missing");
    return 0U;
}

Observation observe(
    Rig& rig,
    FermentationTemperatureRole role = FermentationTemperatureRole::Product,
    const char* locale = "de") {
    const auto snapshot = rig.application.uiSnapshot();
    const auto index = indexOf(snapshot, role);
    Observation result{snapshot.temperatures[index], {}, {}, {}};
    const auto packs = makeFermentationUiTextPacks();

    FermentationTouchWorkspace workspace;
    const auto home = main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{locale});
    const auto tileLeft = static_cast<unsigned>(8U + index * 104U + 4U);
    for (const auto& command : home.commands) {
        result.allTexts.push_back(command.text);
        if (command.rect.left != tileLeft) continue;
        if (command.rect.top == 72U) {
            result.home.label = command.text;
            result.home.labelToken = command.token;
            TEST_ASSERT_EQUAL_UINT16(88U, command.rect.width);
        }
        if (command.rect.top == 90U) result.home.value = command.text;
    }

    workspace.setPage(FermentationUiPage::Technical);
    const auto technical = main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{locale});
    std::vector<const main_ui::ScreenDrawCommand*> values;
    std::vector<const main_ui::ScreenDrawCommand*> labels;
    for (const auto& command : technical.commands) {
        result.allTexts.push_back(command.text);
        if (command.kind != main_ui::ScreenDrawKind::Text) continue;
        if (command.rect.left == 128U && command.rect.width == 72U) {
            values.push_back(&command);
        }
        if (command.rect.left == 204U && command.rect.width == 104U) {
            labels.push_back(&command);
        }
    }
    TEST_ASSERT_EQUAL_UINT32(snapshot.temperatures.size(), values.size());
    TEST_ASSERT_EQUAL_UINT32(snapshot.temperatures.size(), labels.size());
    result.technical.value = values[index]->text;
    result.technical.label = labels[index]->text;
    result.technical.labelToken = labels[index]->token;
    return result;
}

void expectShown(const Observation& seen, const char* value,
                 const char* homeLabel, const char* technicalLabel) {
    TEST_ASSERT_EQUAL_STRING(value, seen.home.value.c_str());
    TEST_ASSERT_EQUAL_STRING(value, seen.technical.value.c_str());
    TEST_ASSERT_EQUAL_STRING(homeLabel, seen.home.label.c_str());
    TEST_ASSERT_EQUAL_STRING(technicalLabel, seen.technical.label.c_str());
}

void expectWithheld(const Observation& seen, const char* label) {
    TEST_ASSERT_TRUE(seen.view.basis == TemperatureValueBasis::Qualified);
    TEST_ASSERT_FALSE(seen.view.valueCelsius.has_value());
    expectShown(seen, "--.- C", label, label);
    TEST_ASSERT_TRUE(seen.home.labelToken ==
                     device_platform::ThemeToken::StatusWarning);
}

void expectNoText(const Observation& seen, const char* fragment) {
    for (const auto& text : seen.allTexts) {
        TEST_ASSERT_TRUE(text.find(fragment) == std::string::npos);
    }
}

// T1
void test_failed_after_valid_values_shows_no_value() {
    Rig rig(trialConfigs());
    rig.ok(21.3, 10);
    rig.missing(11);
    const auto seen = observe(rig);
    TEST_ASSERT_TRUE(seen.view.quality.quality ==
                     device_platform::SensorQuality::Failed);
    TEST_ASSERT_TRUE(seen.view.quality.rawCelsius.has_value());
    expectWithheld(seen, "Fehler");
}

// T2
void test_implausible_ok_sample_then_loss_never_appears() {
    Rig rig(trialConfigs());
    rig.ok(21.3, 10);
    rig.ok(112.125);
    rig.missing(11);
    const auto seen = observe(rig);
    TEST_ASSERT_EQUAL_DOUBLE(112.125, *seen.view.quality.rawCelsius);
    expectWithheld(seen, "Fehler");
    expectNoText(seen, "112");
}

// T3
void test_implausible_first_sample_stays_qualified_and_withheld() {
    Rig rig(trialConfigs());
    rig.ok(112.125);
    const auto seen = observe(rig);
    TEST_ASSERT_TRUE(seen.view.quality.quality ==
                     device_platform::SensorQuality::Stale);
    expectWithheld(seen, "veraltet");
    expectNoText(seen, "112");
}

// T4
void test_failed_during_recovery_with_fresh_sample_is_not_raw() {
    Rig rig(trialConfigs());
    rig.ok(21.3, 10);
    rig.missing(11);
    rig.ok(21.3);
    const auto seen = observe(rig);
    TEST_ASSERT_TRUE(seen.view.quality.quality ==
                     device_platform::SensorQuality::Failed);
    expectWithheld(seen, "Fehler");
}

// T5
void test_unconfigured_optional_product_role_keeps_the_raw_display() {
    Rig rig(withoutProduct());
    rig.ok(21.5, 10);
    const auto product = observe(rig);
    TEST_ASSERT_TRUE(product.view.basis ==
                     TemperatureValueBasis::RawUnqualified);
    expectShown(product, "21.5 C", "roh", "roh");
    for (const auto role : {FermentationTemperatureRole::CabinetAir,
                            FermentationTemperatureRole::Cooling}) {
        const auto seen = observe(rig, role);
        TEST_ASSERT_TRUE(seen.view.basis == TemperatureValueBasis::Qualified);
        TEST_ASSERT_EQUAL_STRING("Status", seen.home.label.c_str());
    }
}

// T6
void test_product_profile_shows_fresh_raw_values_and_expires_them() {
    Rig rig(ControlSensorQualityConfigs{});
    rig.ok(21.5);
    expectShown(observe(rig), "21.5 C", "roh", "roh");
    rig.time.advanceMonotonicMillis(kRawDisplayMaxAgeMs + 1U);
    expectShown(observe(rig), "--.- C", "veraltet", "veraltet");
}

// T7
void test_later_valid_values_return_to_the_normal_display() {
    Rig rig(trialConfigs());
    rig.ok(112.125);
    rig.missing(11);
    rig.ok(21.3, 10);
    const auto seen = observe(rig);
    TEST_ASSERT_TRUE(seen.view.quality.quality ==
                     device_platform::SensorQuality::Valid);
    expectShown(seen, "21.3 C", "Status", "gueltig");
    TEST_ASSERT_TRUE(seen.home.labelToken ==
                     device_platform::ThemeToken::TextSecondary);
}

// T8
void test_single_missed_sample_keeps_the_last_valid_value_with_warning() {
    Rig rig(trialConfigs());
    rig.ok(21.3, 10);
    rig.missing();
    const auto seen = observe(rig);
    TEST_ASSERT_TRUE(seen.view.quality.quality ==
                     device_platform::SensorQuality::Stale);
    expectShown(seen, "21.3 C", "veraltet", "veraltet");
    TEST_ASSERT_TRUE(seen.home.labelToken ==
                     device_platform::ThemeToken::StatusWarning);
}

void test_home_labels_in_every_locale() {
    struct Case {
        const char* locale;
        const char* status;
        const char* stale;
        const char* failed;
        const char* raw;
    };
    for (const auto& c : {Case{"de", "Status", "veraltet", "Fehler", "roh"},
                          Case{"en", "Status", "stale", "failed", "raw"},
                          Case{"es", "Estado", "obsoleto", "fallo", "crudo"}}) {
        const auto role = FermentationTemperatureRole::Product;
        Rig rig(trialConfigs());
        rig.ok(21.3, 10);
        TEST_ASSERT_EQUAL_STRING(
            c.status, observe(rig, role, c.locale).home.label.c_str());
        rig.missing();
        TEST_ASSERT_EQUAL_STRING(
            c.stale, observe(rig, role, c.locale).home.label.c_str());
        rig.missing(10);
        TEST_ASSERT_EQUAL_STRING(
            c.failed, observe(rig, role, c.locale).home.label.c_str());
        Rig raw(ControlSensorQualityConfigs{});
        raw.ok(21.3);
        TEST_ASSERT_EQUAL_STRING(
            c.raw, observe(raw, role, c.locale).home.label.c_str());
    }
}

}  // namespace

void setUp() {}
void tearDown() {}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_failed_after_valid_values_shows_no_value);
    RUN_TEST(test_implausible_ok_sample_then_loss_never_appears);
    RUN_TEST(test_implausible_first_sample_stays_qualified_and_withheld);
    RUN_TEST(test_failed_during_recovery_with_fresh_sample_is_not_raw);
    RUN_TEST(test_unconfigured_optional_product_role_keeps_the_raw_display);
    RUN_TEST(test_product_profile_shows_fresh_raw_values_and_expires_them);
    RUN_TEST(test_later_valid_values_return_to_the_normal_display);
    RUN_TEST(test_single_missed_sample_keeps_the_last_valid_value_with_warning);
    RUN_TEST(test_home_labels_in_every_locale);
    return UNITY_END();
}

#include "../../main/fermentation_ui_renderer.cpp"
