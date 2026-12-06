#include <unity.h>

#include <algorithm>
#include <cstddef>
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

namespace fermentation {

class FermentationApplicationTestAccess {
   public:
    static RunCommandState& runtimeState(FermentationApplication& application) {
        return *application.runtimeRunState_;
    }
};

}  // namespace fermentation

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
    // The cabinet and cooling readings of the following periods.
    std::optional<double> airCelsius{39.0};
    std::optional<double> coolingCelsius{21.1};
    void drive(ScriptedSource& source, std::optional<double> celsius) {
        if (celsius.has_value()) {
            source.set(*celsius);
        } else {
            source.fail(
                device_platform::TemperatureSampleStatus::MissingSample);
        }
    }
    void period(std::optional<double> productCelsius, int times) {
        for (int i = 0; i < times; ++i) {
            time.advanceMonotonicMillis(2'000U);
            drive(air, airCelsius);
            drive(cooling, coolingCelsius);
            drive(product, productCelsius);
            publish();
        }
    }
    void ok(double celsius, int times = 1) { period(celsius, times); }
    void missing(int times = 1) { period(std::nullopt, times); }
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

const main_ui::ScreenDrawCommand& commandAt(
    const main_ui::RepresentativeScreen& screen, unsigned left, unsigned top) {
    const main_ui::ScreenDrawCommand* found = nullptr;
    for (const auto& command : screen.commands) {
        if (command.kind == main_ui::ScreenDrawKind::Text &&
            command.rect.left == left && command.rect.top == top) {
            TEST_ASSERT_NULL_MESSAGE(found, "ambiguous Home position");
            found = &command;
        }
    }
    TEST_ASSERT_NOT_NULL_MESSAGE(found, "Home command missing");
    return *found;
}

// Home: cabinet and product tiles are found by their role position, the
// cooling body only has its warning line (no value).
Shown homeShown(const main_ui::RepresentativeScreen& home,
                FermentationTemperatureRole role) {
    if (role == FermentationTemperatureRole::Cooling) {
        const auto& line = commandAt(home, 8U, 152U);
        TEST_ASSERT_EQUAL_UINT16(304U, line.rect.width);
        return {{}, line.text, line.token};
    }
    const unsigned left =
        role == FermentationTemperatureRole::CabinetAir ? 8U : 164U;
    const auto& quality = commandAt(home, left + 1U, 102U);
    TEST_ASSERT_EQUAL_UINT16(146U, quality.rect.width);
    return {commandAt(home, left + 4U, 84U).text, quality.text, quality.token};
}

std::string warned(const char* text) {
    return *text == '\0' ? std::string{}
                         : std::string{main_ui::kWarningSymbol} + " " + text;
}

main_ui::RepresentativeScreen homeScreen(const FermentationUiSnapshot& snapshot,
                                         const char* locale = "de") {
    FermentationTouchWorkspace workspace;
    return main_ui::makeRepresentativeScreen(snapshot, workspace,
                                             makeFermentationUiTextPacks(),
                                             device_platform::LocaleId{locale});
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
    for (const auto& command : home.commands) {
        result.allTexts.push_back(command.text);
    }
    result.home = homeShown(home, role);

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
                 const char* homeQuality, const char* technicalLabel) {
    TEST_ASSERT_EQUAL_STRING(value, seen.home.value.c_str());
    TEST_ASSERT_EQUAL_STRING(value, seen.technical.value.c_str());
    TEST_ASSERT_EQUAL_STRING(warned(homeQuality).c_str(),
                             seen.home.label.c_str());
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
        TEST_ASSERT_EQUAL_STRING("", seen.home.label.c_str());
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
    expectShown(seen, "21.3 C", "", "gueltig");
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

struct LocaleTexts {
    const char* locale;
    const char* cabinet;
    const char* product;
    const char* heatsink;
    const char* stale;
    const char* failed;
    const char* raw;
    const char* unavailable;
};

constexpr LocaleTexts kLocales[] = {
    {"de", "Schrank", "Produkt", "Kuehlkoerper", "veraltet", "Fehler", "roh",
     "Nicht verfuegbar"},
    {"en", "Cabinet", "Product", "Heatsink", "stale", "failed", "raw",
     "Unavailable"},
    {"es", "Armario", "Producto", "Disipador", "obsoleto", "fallo", "crudo",
     "No disponible"}};

std::string heatsinkLine(const LocaleTexts& texts, const char* quality) {
    return warned((std::string{texts.heatsink} + ": " + quality).c_str());
}

// T222-03: role names, quality lines and the cooling line in every locale; no
// "status" heading and nowhere a cooling value on Home.
void test_home_labels_in_every_locale() {
    for (const auto& c : kLocales) {
        const auto check = [&c](Rig& rig, const char* quality,
                                const std::string& cooling) {
            const auto home =
                homeScreen(rig.application.uiSnapshot(), c.locale);
            TEST_ASSERT_EQUAL_STRING(c.cabinet,
                                     commandAt(home, 12U, 66U).text.c_str());
            TEST_ASSERT_EQUAL_STRING(c.product,
                                     commandAt(home, 168U, 66U).text.c_str());
            TEST_ASSERT_EQUAL_STRING(
                warned(quality).c_str(),
                homeShown(home, FermentationTemperatureRole::Product)
                    .label.c_str());
            TEST_ASSERT_EQUAL_STRING(
                cooling.c_str(),
                homeShown(home, FermentationTemperatureRole::Cooling)
                    .label.c_str());
            for (const auto& command : home.commands) {
                // The "status" word stays a bottom slot, never a tile heading.
                TEST_ASSERT_TRUE(
                    command.rect.top >= 200U ||
                    (command.text != "Status" && command.text != "Estado"));
                TEST_ASSERT_TRUE(command.text.find("31.7") ==
                                 std::string::npos);
            }
        };
        Rig rig(trialConfigs());
        rig.coolingCelsius = 31.7;
        rig.ok(21.3, 10);
        check(rig, "", "");
        rig.coolingCelsius.reset();
        rig.missing();
        check(rig, c.stale, heatsinkLine(c, c.stale));
        rig.missing(10);
        check(rig, c.failed, heatsinkLine(c, c.failed));
        Rig raw(ControlSensorQualityConfigs{});
        raw.coolingCelsius = 31.7;
        raw.ok(21.3);
        check(raw, c.raw, "");
        const auto withoutRoles =
            homeScreen(FermentationUiSnapshot{}, c.locale);
        TEST_ASSERT_EQUAL_STRING(
            warned(c.unavailable).c_str(),
            homeShown(withoutRoles, FermentationTemperatureRole::CabinetAir)
                .label.c_str());
        TEST_ASSERT_EQUAL_STRING(
            heatsinkLine(c, c.unavailable).c_str(),
            homeShown(withoutRoles, FermentationTemperatureRole::Cooling)
                .label.c_str());
    }
}

bool sameCommand(const main_ui::ScreenDrawCommand& a,
                 const main_ui::ScreenDrawCommand& b) {
    return a.kind == b.kind && a.rect.left == b.rect.left &&
           a.rect.top == b.rect.top && a.rect.width == b.rect.width &&
           a.rect.height == b.rect.height && a.wrapText == b.wrapText &&
           a.token == b.token && a.backgroundToken == b.backgroundToken &&
           a.text == b.text;
}

// T222-01: exactly two tiles, bound to the role and never to the position.
void test_home_tiles_follow_the_role_not_the_position() {
    Rig rig(trialConfigs());
    rig.ok(21.3, 10);
    const auto snapshot = rig.application.uiSnapshot();
    const auto reference = homeScreen(snapshot);
    unsigned tiles = 0U;
    for (const auto& command : reference.commands) {
        tiles += command.kind == main_ui::ScreenDrawKind::Fill &&
                         command.rect.top == 62U && command.rect.width == 148U
                     ? 1U
                     : 0U;
    }
    TEST_ASSERT_EQUAL_UINT32(2U, tiles);
    TEST_ASSERT_EQUAL_STRING("39.0 C",
                             commandAt(reference, 12U, 84U).text.c_str());
    TEST_ASSERT_EQUAL_STRING("21.3 C",
                             commandAt(reference, 168U, 84U).text.c_str());

    auto reordered = snapshot;
    std::reverse(reordered.temperatures.begin(), reordered.temperatures.end());
    const auto shuffled = homeScreen(reordered);
    TEST_ASSERT_EQUAL_UINT32(reference.commands.size(),
                             shuffled.commands.size());
    for (std::size_t i = 0U; i < reference.commands.size(); ++i) {
        TEST_ASSERT_TRUE(
            sameCommand(reference.commands[i], shuffled.commands[i]));
    }

    for (const auto role : {FermentationTemperatureRole::CabinetAir,
                            FermentationTemperatureRole::Product,
                            FermentationTemperatureRole::Cooling}) {
        auto reduced = snapshot;
        reduced.temperatures.erase(
            reduced.temperatures.begin() +
            static_cast<std::ptrdiff_t>(indexOf(snapshot, role)));
        const auto home = homeScreen(reduced);
        const auto seen = homeShown(home, role);
        if (role == FermentationTemperatureRole::Cooling) {
            TEST_ASSERT_EQUAL_STRING(
                heatsinkLine(kLocales[0], "Nicht verfuegbar").c_str(),
                seen.label.c_str());
        } else {
            TEST_ASSERT_EQUAL_STRING("--.- C", seen.value.c_str());
            TEST_ASSERT_EQUAL_STRING(warned("Nicht verfuegbar").c_str(),
                                     seen.label.c_str());
        }
        TEST_ASSERT_TRUE(seen.labelToken ==
                         device_platform::ThemeToken::StatusWarning);
        // The other tiles keep their content and their name.
        TEST_ASSERT_EQUAL_STRING("Schrank",
                                 commandAt(home, 12U, 66U).text.c_str());
        TEST_ASSERT_EQUAL_STRING("Produkt",
                                 commandAt(home, 168U, 66U).text.c_str());
        TEST_ASSERT_EQUAL_UINT32(reference.commands.size(),
                                 home.commands.size());
    }
}

// T222-02: the tile state table for both tile roles, through the real path.
void test_home_tile_states_for_both_roles() {
    for (const auto role : {FermentationTemperatureRole::CabinetAir,
                            FermentationTemperatureRole::Product}) {
        const bool cabinet = role == FermentationTemperatureRole::CabinetAir;
        const auto sample = [cabinet](Rig& rig, std::optional<double> value,
                                      int times) {
            if (cabinet) {
                rig.airCelsius = value;
                rig.ok(30.0, times);
            } else {
                rig.period(value, times);
            }
        };
        const auto expect = [role](Rig& rig, const char* value,
                                   const char* quality) {
            const auto home = homeScreen(rig.application.uiSnapshot());
            const auto seen = homeShown(home, role);
            TEST_ASSERT_EQUAL_STRING(value, seen.value.c_str());
            TEST_ASSERT_EQUAL_STRING(warned(quality).c_str(),
                                     seen.label.c_str());
            TEST_ASSERT_TRUE(
                seen.labelToken ==
                (*quality == '\0'
                     ? device_platform::ThemeToken::TextSecondary
                     : device_platform::ThemeToken::StatusWarning));
        };
        Rig rig(trialConfigs());
        sample(rig, 22.5, 10);
        expect(rig, "22.5 C", "");
        sample(rig, std::nullopt, 1);
        expect(rig, "22.5 C", "veraltet");
        sample(rig, std::nullopt, 10);
        expect(rig, "--.- C", "Fehler");

        Rig withheld(trialConfigs());
        sample(withheld, 112.125, 1);
        expect(withheld, "--.- C", "veraltet");

        Rig raw(ControlSensorQualityConfigs{});
        sample(raw, 22.5, 1);
        expect(raw, "22.5 C", "roh");
        raw.time.advanceMonotonicMillis(kRawDisplayMaxAgeMs + 1U);
        expect(raw, "--.- C", "veraltet");

        // States the real path does not produce stay fail-closed.
        auto snapshot = rig.application.uiSnapshot();
        auto& view = snapshot.temperatures[indexOf(snapshot, role)];
        view.basis = TemperatureValueBasis::Qualified;
        view.quality.quality = device_platform::SensorQuality::Valid;
        view.valueCelsius.reset();
        auto shown = homeShown(homeScreen(snapshot), role);
        TEST_ASSERT_EQUAL_STRING("--.- C", shown.value.c_str());
        TEST_ASSERT_EQUAL_STRING(warned("Nicht verfuegbar").c_str(),
                                 shown.label.c_str());
        view.quality.quality = device_platform::SensorQuality::Failed;
        view.valueCelsius = 99.0;
        shown = homeShown(homeScreen(snapshot), role);
        TEST_ASSERT_EQUAL_STRING("--.- C", shown.value.c_str());
        TEST_ASSERT_EQUAL_STRING(warned("Fehler").c_str(), shown.label.c_str());
    }
}

// T222-04: the cooling warning line without and with an active run.
void test_cooling_warning_line_with_and_without_a_run() {
    for (const bool activeRun : {false, true}) {
        const auto prepare = [activeRun](Rig& rig) {
            if (!activeRun) return;
            auto& state = FermentationApplicationTestAccess::runtimeState(
                rig.application);
            state.activeRunId = "run-222";
            state.processState.state = ProcessState::Fermenting;
        };
        const auto line = [activeRun](Rig& rig) {
            const auto snapshot = rig.application.uiSnapshot();
            TEST_ASSERT_TRUE((snapshot.home.mode ==
                              FermentationHomeMode::ActiveRun) == activeRun);
            TEST_ASSERT_TRUE(snapshot.messages.empty());
            return homeShown(homeScreen(snapshot),
                             FermentationTemperatureRole::Cooling)
                .label;
        };
        const auto warning = [](const char* quality) {
            return heatsinkLine(kLocales[0], quality);
        };
        Rig rig(trialConfigs());
        prepare(rig);
        rig.ok(21.3, 10);
        TEST_ASSERT_EQUAL_STRING("", line(rig).c_str());
        rig.coolingCelsius = 33.4;  // a new value alone changes nothing
        rig.ok(21.3);
        TEST_ASSERT_EQUAL_STRING("", line(rig).c_str());
        rig.coolingCelsius.reset();
        rig.ok(21.3);
        TEST_ASSERT_EQUAL_STRING(warning("veraltet").c_str(),
                                 line(rig).c_str());
        rig.ok(21.3, 10);
        TEST_ASSERT_EQUAL_STRING(warning("Fehler").c_str(), line(rig).c_str());
        rig.coolingCelsius = 21.1;  // back: the line disappears again
        rig.ok(21.3, 40);
        TEST_ASSERT_EQUAL_STRING("", line(rig).c_str());

        Rig raw(ControlSensorQualityConfigs{});
        prepare(raw);
        raw.ok(21.3);
        TEST_ASSERT_EQUAL_STRING("", line(raw).c_str());
        raw.coolingCelsius = 44.4;
        raw.ok(21.3);
        TEST_ASSERT_EQUAL_STRING("", line(raw).c_str());
        raw.time.advanceMonotonicMillis(kRawDisplayMaxAgeMs + 1U);
        TEST_ASSERT_EQUAL_STRING(warning("veraltet").c_str(),
                                 line(raw).c_str());
        raw.ok(21.3);
        TEST_ASSERT_EQUAL_STRING("", line(raw).c_str());

        auto missing = raw.application.uiSnapshot();
        missing.temperatures.erase(
            missing.temperatures.begin() +
            static_cast<std::ptrdiff_t>(
                indexOf(missing, FermentationTemperatureRole::Cooling)));
        TEST_ASSERT_EQUAL_STRING(
            warning("Nicht verfuegbar").c_str(),
            homeShown(homeScreen(missing), FermentationTemperatureRole::Cooling)
                .label.c_str());
    }
}

// T222-05: one command structure for every state and locale, so a quality
// change never rebuilds the Home widgets.
void test_home_command_structure_is_stable() {
    std::vector<FermentationUiSnapshot> states;
    Rig rig(trialConfigs());
    rig.ok(21.3, 10);
    states.push_back(rig.application.uiSnapshot());
    rig.coolingCelsius.reset();
    rig.airCelsius.reset();
    rig.missing();
    states.push_back(rig.application.uiSnapshot());
    rig.missing(10);
    states.push_back(rig.application.uiSnapshot());
    Rig raw(ControlSensorQualityConfigs{});
    raw.ok(21.3);
    states.push_back(raw.application.uiSnapshot());
    auto empty = states.front();
    empty.temperatures.clear();
    states.push_back(empty);

    const auto reference = homeScreen(states.front());
    for (const auto& snapshot : states) {
        for (const auto& c : kLocales) {
            const auto home = homeScreen(snapshot, c.locale);
            TEST_ASSERT_EQUAL_UINT32(reference.commands.size(),
                                     home.commands.size());
            for (std::size_t i = 0U; i < home.commands.size(); ++i) {
                const auto& a = reference.commands[i];
                const auto& b = home.commands[i];
                TEST_ASSERT_TRUE(a.kind == b.kind && a.wrapText == b.wrapText &&
                                 a.rect.left == b.rect.left &&
                                 a.rect.top == b.rect.top &&
                                 a.rect.width == b.rect.width &&
                                 a.rect.height == b.rect.height);
            }
        }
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
    RUN_TEST(test_home_tiles_follow_the_role_not_the_position);
    RUN_TEST(test_home_tile_states_for_both_roles);
    RUN_TEST(test_cooling_warning_line_with_and_without_a_run);
    RUN_TEST(test_home_command_structure_is_stable);
    return UNITY_END();
}

#include "../../main/fermentation_ui_renderer.cpp"
