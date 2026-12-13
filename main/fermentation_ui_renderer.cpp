#include "fermentation_ui_renderer.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "local_time.hpp"

namespace fermentation::main_ui {
namespace {

constexpr std::uint16_t kHeaderHeight = 32U;
// Home: two tiles of 148 px at x=8 and x=164.
constexpr std::uint16_t kHomeTilePitch = 156U;
constexpr std::uint16_t kHeaderLocaleLeft = 188U;
constexpr std::uint16_t kHeaderLocaleWidth = 32U;
constexpr device_platform::DisplayRect kHeaderNetworkRect{
    220U, 4U, 44U, RepresentativeScreen::kTextLineHeight};
// Touch zone around the visible language code (x=188..220). It ends at
// x=219 so it never overlaps kHeaderNetworkRect and starts right of the logo
// (x=4..172).
constexpr device_platform::DisplayRect kHeaderLanguageHitRect{176U, 0U, 44U,
                                                              kHeaderHeight};
// Header clock touch zone (S4): x=264..320 over the full header height. It
// starts exactly where kHeaderNetworkRect ends (x=264), so the zones never
// overlap.
constexpr device_platform::DisplayRect kHeaderClockHitRect{264U, 0U, 56U,
                                                           kHeaderHeight};
constexpr std::uint16_t kControlTop = 200U;
constexpr std::uint16_t kControlHeight = 40U;
// Touch rows of a content list (same height as the bottom controls) and the
// first row top; three rows fit between the title row and the reason line.
constexpr std::uint16_t kContentRowTop = 64U;
constexpr std::uint16_t kContentRowHeight = kControlHeight;
constexpr std::uint16_t kContentRowLeft = 8U;
constexpr std::uint16_t kContentRowWidth = 304U;
// The drawn rows end at y=182 (2 px gap); the 18 px reason line then ends
// exactly at the bottom controls (y=200).
constexpr std::uint16_t kListReasonTop = 182U;

constexpr std::uint16_t kStatusFaultTop = 136U;
constexpr std::uint16_t kStatusFaultHeight = 32U;
static_assert(kStatusFaultTop +
                  kPresentedControlFaults.size() * kStatusFaultHeight <=
              kControlTop);

constexpr device_platform::DisplayRect faultAckRect(std::size_t row) noexcept {
    return {
        216U,
        static_cast<std::uint16_t>(kStatusFaultTop + row * kStatusFaultHeight),
        96U, kStatusFaultHeight};
}

// Pages whose content is a row list over the workspace pager. The pager item
// count is the number of listed entries (programs, messages or languages).
bool isContentListPage(FermentationUiPage page) noexcept {
    return page == FermentationUiPage::ProgramList ||
           page == FermentationUiPage::Messages ||
           page == FermentationUiPage::HeaderLanguage ||
           page == FermentationUiPage::Settings ||
           // Service: one row opening the sensor administration (#28).
           page == FermentationUiPage::Service ||
           // Sensor edit: its rows (ROM, offset, remove) are the targets.
           page == FermentationUiPage::SensorEdit;
}
// ProgramSummary start-field rows share the list geometry but leave the right
// strip (x=256..312) to the two pager buttons (up: y=64..124, down:
// y=124..184); both are ContentCells (rows in column 0, buttons in column 1).
constexpr std::uint16_t kSummaryRowWidth = 244U;
constexpr std::uint16_t kSummaryButtonLeft = 256U;
constexpr std::uint16_t kSummaryButtonWidth = 56U;
constexpr std::uint16_t kSummaryButtonHeight =
    kFermentationUiListVisibleRows * kContentRowHeight / 2U;
// Numeric keypad of the ValueEdit page (D8): 4 x 3 cells of 98 x 32 px on a
// 102 x 34 px pitch from (8, 62).
constexpr std::uint16_t kKeypadLeft = 8U;
constexpr std::uint16_t kKeypadTop = 62U;
constexpr std::uint16_t kKeypadPitchX = 102U;
constexpr std::uint16_t kKeypadPitchY = 34U;
constexpr std::uint16_t kKeypadCellWidth = 98U;
// Drawn key face (leaves a 2 px visual gap); the active touch height of every
// row is the full 34 px pitch (D8 hardware acceptance criterion).
constexpr std::uint16_t kKeypadCellHeight = 32U;
constexpr std::uint16_t kKeypadTouchHeight = kKeypadPitchY;
constexpr std::uint16_t kSummaryNameLeft = 68U;
constexpr std::uint16_t kSummaryNameWidth = 176U;
// On-screen keyboard (S10, O3): 4 rows x 10 columns from (8, 62); every key
// row is active over its full 34 px pitch, each column over 30 px (hardware
// acceptance: 30 px wide keys); the drawn face leaves a 2 px gap.
constexpr std::uint16_t kKeyboardLeft = 8U;
constexpr std::uint16_t kKeyboardTop = 62U;
constexpr std::uint16_t kKeyboardPitchX = 30U;
constexpr std::uint16_t kKeyboardPitchY = 34U;
constexpr std::uint16_t kKeyboardFaceWidth = 28U;
constexpr std::uint16_t kKeyboardFaceHeight = 32U;
// Text edit page: the title column is wide enough for "Nombre equipo" in the
// small font; the value field starts right after it (#222, E7).
constexpr std::uint16_t kTextEditTitleWidth = 100U;
constexpr std::uint16_t kTextEditValueLeft = 112U;
constexpr std::uint16_t kTextEditValueWidth = 200U;
// Confirmation overlay: the warning alone, up to two lines (#222, O4).
constexpr device_platform::DisplayRect kConfirmationBoxRect{32U, 146U, 256U,
                                                            46U};
constexpr device_platform::DisplayRect kConfirmationWarningRect{40U, 152U, 240U,
                                                                34U};
constexpr device_platform::DisplayRect kNetworkPageTitleRect{
    8U, 34U, 140U, RepresentativeScreen::kTextLineHeight};
constexpr device_platform::DisplayRect kNetworkCurrentModeRect{
    8U, 52U, 140U, RepresentativeScreen::kTextLineHeight};
constexpr device_platform::DisplayRect kNetworkSsidRect{8U, 72U, 140U, 36U};
constexpr device_platform::DisplayRect kNetworkPasswordRect{8U, 110U, 140U,
                                                            54U};
constexpr device_platform::DisplayRect kNetworkIpRect{
    8U, 166U, 140U, RepresentativeScreen::kTextLineHeight};
constexpr device_platform::DisplayRect kNetworkQrRect{156U, 34U, 164U, 164U};

std::uint16_t rgb565(std::uint32_t rgb) noexcept {
    const auto red = static_cast<std::uint16_t>((rgb >> 16U) & 0xFFU);
    const auto green = static_cast<std::uint16_t>((rgb >> 8U) & 0xFFU);
    const auto blue = static_cast<std::uint16_t>(rgb & 0xFFU);
    return static_cast<std::uint16_t>(((red * 31U / 255U) << 11U) |
                                      ((green * 63U / 255U) << 5U) |
                                      (blue * 31U / 255U));
}

std::uint16_t tokenColor(device_platform::ThemeToken token) noexcept {
    using device_platform::ThemeToken;
    switch (token) {
        case ThemeToken::Canvas:
            return rgb565(0x1C1712U);
        case ThemeToken::Surface:
            return rgb565(0x2A231BU);
        case ThemeToken::PrimaryAction:
            return rgb565(0xD89A3BU);
        case ThemeToken::SecondaryAction:
            return rgb565(0x9A7C4EU);
        case ThemeToken::TextPrimary:
            return rgb565(0xFBF7EFU);
        case ThemeToken::TextSecondary:
            return rgb565(0xD9D2C7U);
        case ThemeToken::StatusInformation:
            return rgb565(0x72B9E8U);
        case ThemeToken::StatusWarning:
            return rgb565(0xE7AE57U);
        case ThemeToken::StatusError:
            return rgb565(0xE36B6BU);
        case ThemeToken::Overlay:
            return rgb565(0x080705U);
        case ThemeToken::OnCanvas:
        case ThemeToken::OnSurface:
        case ThemeToken::OnPrimaryAction:
        case ThemeToken::OnSecondaryAction:
        case ThemeToken::OnStatusInformation:
        case ThemeToken::OnStatusWarning:
        case ThemeToken::OnStatusError:
        case ThemeToken::OnOverlay:
            return rgb565(0x1C1712U);
    }
    return rgb565(0x1C1712U);
}

device_platform::TextLookupResult resolve(
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    const device_platform::TextKey& key) {
    return device_platform::resolveText(packs, locale, key);
}

void addFill(std::vector<ScreenDrawCommand>& commands,
             device_platform::DisplayRect rect,
             device_platform::ThemeToken token) {
    commands.push_back(
        {ScreenDrawKind::Fill, rect, token, token, std::string{}, {}});
}

void addText(std::vector<ScreenDrawCommand>& commands,
             const std::vector<device_platform::TextPackManifest>& packs,
             const device_platform::LocaleId& locale,
             const device_platform::TextKey& key,
             device_platform::DisplayRect rect,
             device_platform::ThemeToken token,
             device_platform::ThemeToken background =
                 device_platform::ThemeToken::Canvas) {
    commands.push_back({ScreenDrawKind::Text,
                        rect,
                        token,
                        background,
                        resolve(packs, locale, key).value,
                        {}});
}

// Fixed localized text with the fit rule of ScreenDrawKind::FittedText.
void addFittedText(std::vector<ScreenDrawCommand>& commands,
                   const std::vector<device_platform::TextPackManifest>& packs,
                   const device_platform::LocaleId& locale,
                   const device_platform::TextKey& key,
                   device_platform::DisplayRect rect,
                   device_platform::ThemeToken token,
                   device_platform::ThemeToken background =
                       device_platform::ThemeToken::Canvas) {
    commands.push_back({ScreenDrawKind::FittedText,
                        rect,
                        token,
                        background,
                        resolve(packs, locale, key).value,
                        {},
                        true});
}

// Composed fixed text (labels and texts of the packs) with the fit rule of
// ScreenDrawKind::FittedText.
void addFittedRawText(std::vector<ScreenDrawCommand>& commands,
                      device_platform::DisplayRect rect, std::string text,
                      device_platform::ThemeToken token,
                      device_platform::ThemeToken background) {
    commands.push_back({ScreenDrawKind::FittedText,
                        rect,
                        token,
                        background,
                        std::move(text),
                        {},
                        true});
}

void addRawText(std::vector<ScreenDrawCommand>& commands,
                device_platform::DisplayRect rect, std::string text,
                device_platform::ThemeToken token,
                device_platform::ThemeToken background, bool wrapText = false) {
    commands.push_back({ScreenDrawKind::Text,
                        rect,
                        token,
                        background,
                        std::move(text),
                        {},
                        wrapText});
}

// "<label><value>" in one line; both parts come from the text packs or from
// an already formatted existing value.
void addLabeledRawText(
    std::vector<ScreenDrawCommand>& commands,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale, const char* labelKey,
    const std::string& value, device_platform::DisplayRect rect,
    device_platform::ThemeToken token,
    device_platform::ThemeToken background =
        device_platform::ThemeToken::Canvas) {
    addRawText(
        commands, rect,
        resolve(packs, locale, fermentationTextKey(labelKey)).value + value,
        token, background);
}

constexpr std::uint16_t kPageLineLeft = 8U;
constexpr std::uint16_t kPageLineWidth = 304U;
// Content lines of the read-only pages sit in the free area below the title
// row (y=40..58) and above the reason line (y=182).
constexpr std::uint16_t pageLineTop(std::uint16_t index,
                                    std::uint16_t step) noexcept {
    return static_cast<std::uint16_t>(62U + index * step);
}

void addNetworkStatusIcon(std::vector<ScreenDrawCommand>& commands,
                          device_platform::DisplayRect rect,
                          device_platform::ThemeToken token,
                          device_platform::ThemeToken background) {
    commands.push_back(
        {ScreenDrawKind::NetworkStatusIcon, rect, token, background, {}, {}});
}

void addLogo(std::vector<ScreenDrawCommand>& commands,
             device_platform::DisplayRect rect) {
    commands.push_back(
        {ScreenDrawKind::Logo, rect, device_platform::ThemeToken::TextPrimary,
         device_platform::ThemeToken::Surface, "ManuEngineer", kLogoAssetPath});
}

device_platform::TextKey appKey(std::string_view value) {
    return fermentationTextKey(value.data());
}

device_platform::TextKey homeModeKey(FermentationHomeMode mode) {
    switch (mode) {
        case FermentationHomeMode::Standby:
            return appKey("standby");
        case FermentationHomeMode::ActiveRun:
            return appKey("running");
        case FermentationHomeMode::Waiting:
            return appKey("waiting");
        case FermentationHomeMode::Completed:
            return appKey("completed");
        case FermentationHomeMode::Restricted:
            return appKey("restricted");
        case FermentationHomeMode::Recovery:
            return appKey("recovery");
        case FermentationHomeMode::Unavailable:
            return appKey("unavailable");
    }
    return appKey("unavailable");
}

// One scratch field fits the longest possible diagnostic age (uint64
// milliseconds in whole seconds) as well as a signed temperature.
using TemperatureText = std::array<char, 24U>;
using DiagnosticValueText = std::array<char, 8U>;

char* writeTenths(char* out, char* end, std::int64_t tenths) noexcept {
    if (tenths < 0) {
        *out++ = '-';
        tenths = -tenths;
    }
    out = std::to_chars(out, end, tenths / 10).ptr;
    *out++ = '.';
    *out++ = static_cast<char>('0' + tenths % 10);
    return out;
}

TemperatureText formatCelsius(const std::optional<double>& value) noexcept {
    static_assert(sizeof(int) <= sizeof(std::int32_t));
    const auto scaled = value.value_or(0.0) * 10.0;
    TemperatureText result{};
    if (!value.has_value() || !std::isfinite(scaled) ||
        scaled < std::numeric_limits<int>::min() ||
        scaled > std::numeric_limits<int>::max()) {
        std::copy_n("--.- C", 6, result.data());
        return result;
    }
    // Preserve the temperature tile's truncation towards zero.
    auto* out = writeTenths(result.data(), result.data() + result.size(),
                            static_cast<int>(scaled));
    *out++ = ' ';
    *out = 'C';
    return result;
}

std::string celsiusText(const std::optional<double>& value) {
    return formatCelsius(value).data();
}

std::string temperatureText(const TemperatureView& temperature) {
    return celsiusText(temperature.valueCelsius);
}

DiagnosticValueText diagnosticValueText(
    const std::optional<double>& value) noexcept {
    if (!value.has_value() || !std::isfinite(*value)) return {"--.-"};
    if (*value >= 999.5) return {"+OVF"};
    if (*value <= -999.5) return {"-OVF"};

    DiagnosticValueText result{};
    auto* end = result.data() + result.size();
    if (std::abs(*value) >= 99.95) {
        // The former "%.0f" uses nearest-even ties in the default rounding
        // mode. Avoid float printf and its C-library allocations.
        std::to_chars(result.data(), end,
                      static_cast<int>(std::nearbyint(*value)));
    } else {
        // Converting rounded tenths to an integer also suppresses "-0.0".
        writeTenths(result.data(), end,
                    static_cast<int>(std::round(*value * 10.0)));
    }
    return result;
}

TemperatureText diagnosticAgeText(
    const std::optional<std::uint64_t>& ageMs) noexcept {
    if (!ageMs.has_value()) return {"--"};
    TemperatureText result{};
    auto* out = std::to_chars(result.data(), result.data() + result.size(),
                              *ageMs / 1000U)
                    .ptr;
    *out++ = ' ';
    *out = 's';
    return result;
}

std::size_t visibleRowCount(std::size_t count, std::size_t first) noexcept {
    return std::min(count - std::min(count, first),
                    kFermentationUiListVisibleRows);
}

constexpr FermentationTemperatureRole kDiagnosticRoles[] = {
    FermentationTemperatureRole::CabinetAir,
    FermentationTemperatureRole::Product,
    FermentationTemperatureRole::Cooling,
};
static_assert(
    kFermentationUiDiagnosticsRowCount == 3U + 2U * std::size(kDiagnosticRoles),
    "diagnostics rows: three fixed rows and two per temperature role");

struct DiagnosticSensorRow {
    FermentationTemperatureRole role;
    const TemperatureView* view;
    bool showsAge;

    [[nodiscard]] const char* qualityTextId() const noexcept {
        return view != nullptr ? temperatureQualityTextId(*view)
                               : "unavailable";
    }

    [[nodiscard]] device_platform::ThemeToken tone() const noexcept {
        return view != nullptr && view->quality.quality ==
                                      device_platform::SensorQuality::Valid
                   ? device_platform::ThemeToken::TextPrimary
                   : device_platform::ThemeToken::StatusWarning;
    }

    [[nodiscard]] TemperatureText age() const noexcept {
        return diagnosticAgeText(view != nullptr
                                     ? view->quality.lastValidSampleAgeMs
                                     : std::nullopt);
    }

    [[nodiscard]] std::array<DiagnosticValueText, 3> values() const noexcept {
        if (view == nullptr) {
            const auto missing = diagnosticValueText(std::nullopt);
            return {missing, missing, missing};
        }
        return {diagnosticValueText(view->quality.rawCelsius),
                diagnosticValueText(view->quality.correctedCelsius),
                diagnosticValueText(view->quality.filteredCelsius)};
    }
};

constexpr std::size_t kFirstDiagnosticSensorRow = 3U;

DiagnosticSensorRow diagnosticSensorRow(const FermentationUiSnapshot& snapshot,
                                        std::size_t row) noexcept {
    const auto sensorRow = row - kFirstDiagnosticSensorRow;
    const auto role = kDiagnosticRoles[sensorRow / 2U];
    const TemperatureView* view = nullptr;
    for (const auto& candidate : snapshot.temperatures) {
        if (candidate.role == role) view = &candidate;
    }
    return {role, view, sensorRow % 2U == 0U};
}

device_platform::ThemeToken temperatureStatusTone(
    const TemperatureView& view) noexcept {
    return view.quality.quality == device_platform::SensorQuality::Valid
               ? device_platform::ThemeToken::TextSecondary
               : device_platform::ThemeToken::StatusWarning;
}

// What Home shows for one sensor role. Shared by the drawn tiles, the cooling
// warning line and the Home render key, so the key changes exactly when the
// visible content changes. Forming it never allocates.
struct HomeSensorProjection {
    TemperatureText value{};         // empty for the cooling warning line
    std::string_view qualityTextId;  // empty: no warning, never from nullptr
    device_platform::ThemeToken tone{
        device_platform::ThemeToken::TextSecondary};
};

[[nodiscard]] const TemperatureView* findTemperature(
    const FermentationUiSnapshot& snapshot,
    FermentationTemperatureRole role) noexcept {
    for (const auto& candidate : snapshot.temperatures) {
        if (candidate.role == role) return &candidate;
    }
    return nullptr;
}

[[nodiscard]] bool hasDisplayValue(const TemperatureView& view) noexcept {
    return view.valueCelsius.has_value() && std::isfinite(*view.valueCelsius);
}

// Empty only for a qualified Valid role with a value. A missing role or a
// state without the value it promises is reported as unavailable.
[[nodiscard]] std::string_view homeQualityTextId(
    const TemperatureView* view) noexcept {
    if (view == nullptr) return "unavailable";
    const bool raw = view->basis == TemperatureValueBasis::RawUnqualified;
    if (raw || view->quality.quality == device_platform::SensorQuality::Valid) {
        if (!hasDisplayValue(*view)) return "unavailable";
        return raw ? temperatureQualityTextId(*view) : std::string_view{};
    }
    return temperatureQualityTextId(*view);
}

[[nodiscard]] HomeSensorProjection homeTileProjection(
    const FermentationUiSnapshot& snapshot,
    FermentationTemperatureRole role) noexcept {
    const auto* view = findTemperature(snapshot, role);
    // A failed qualified role never shows a value.
    const bool withheld =
        view == nullptr ||
        (view->basis == TemperatureValueBasis::Qualified &&
         view->quality.quality == device_platform::SensorQuality::Failed);
    HomeSensorProjection result;
    result.value =
        formatCelsius(withheld ? std::optional<double>{} : view->valueCelsius);
    result.qualityTextId = homeQualityTextId(view);
    if (!result.qualityTextId.empty()) {
        result.tone = device_platform::ThemeToken::StatusWarning;
    }
    return result;
}

// The cooling-body sensor has no tile on Home. Its line names a disturbance
// without a value; a fresh unqualified raw reading is no disturbance.
[[nodiscard]] HomeSensorProjection homeCoolingWarningProjection(
    const FermentationUiSnapshot& snapshot) noexcept {
    const auto* view =
        findTemperature(snapshot, FermentationTemperatureRole::Cooling);
    HomeSensorProjection result;
    result.tone = device_platform::ThemeToken::StatusWarning;
    if (view == nullptr ||
        view->basis != TemperatureValueBasis::RawUnqualified ||
        !hasDisplayValue(*view)) {
        result.qualityTextId = homeQualityTextId(view);
    }
    return result;
}

void addControlFaultRow(
    std::vector<ScreenDrawCommand>& commands,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale, const PresentationState& state,
    std::size_t row, std::uint16_t top, bool actionable) {
    using device_platform::ThemeToken;
    const auto code = kPresentedControlFaults[row];
    constexpr auto kLine = RepresentativeScreen::kTextLineHeight;
    const auto textTop =
        static_cast<std::uint16_t>(top + (kStatusFaultHeight - kLine) / 2U);
    constexpr auto background = ThemeToken::Surface;
    addFill(commands, {8U, top, 304U, kStatusFaultHeight}, background);
    char hex[7];
    std::snprintf(hex, sizeof(hex), "0x%04X", static_cast<unsigned>(code));
    addRawText(commands, {12U, textTop, 59U, kLine}, hex,
               ThemeToken::StatusError, background);
    addFittedText(commands, packs, locale,
                  fermentationTextKey(code == FaultCode::SafetySensorUnavailable
                                          ? "fault-safety-sensor"
                                          : "fault-request-watchdog"),
                  {72U, textTop, 140U, kLine}, ThemeToken::TextPrimary,
                  background);
    if (actionable) {
        addFill(commands, faultAckRect(row), ThemeToken::PrimaryAction);
        addFittedText(commands, packs, locale,
                      fermentationTextKey("fault-acknowledge"),
                      {219U, textTop, 90U, kLine}, ThemeToken::OnPrimaryAction,
                      ThemeToken::PrimaryAction);
    } else {
        addFittedText(commands, packs, locale,
                      fermentationTextKey(state.controlFaultAcknowledged(code)
                                              ? "message-acknowledged"
                                              : "fault-active"),
                      {219U, textTop, 90U, kLine}, ThemeToken::TextSecondary,
                      background);
    }
}

// One visible diagnostics row (absolute row index in [0, row count)). Rows 0-2
// are label/value rows; every sensor value row (second row per role) carries
// its short role and its quality text itself, because the pager moves by one
// row and the role row above it may not be visible.
void addDiagnosticsRow(
    std::vector<ScreenDrawCommand>& commands,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    const FermentationUiSnapshot& snapshot, std::size_t row,
    std::uint16_t top) {
    if (row >= kFermentationUiDiagnosticsRowCount) {
        const auto& presentation = snapshot.status.presentation;
        auto remaining = row - kFermentationUiDiagnosticsRowCount;
        for (std::size_t index = 0; index < kPresentedControlFaults.size();
             ++index) {
            if (!presentation.controlFaultActive(
                    kPresentedControlFaults[index])) {
                continue;
            }
            if (remaining == 0U) {
                addControlFaultRow(commands, packs, locale, presentation, index,
                                   top, false);
                return;
            }
            --remaining;
        }
        return;
    }
    using device_platform::ThemeToken;
    constexpr auto kLine = RepresentativeScreen::kTextLineHeight;
    const auto textTop =
        static_cast<std::uint16_t>(top + (kContentRowHeight - kLine) / 2U);
    addFill(commands,
            {kContentRowLeft, top, kContentRowWidth,
             static_cast<std::uint16_t>(kContentRowHeight - 2U)},
            ThemeToken::Surface);
    if (row < kFirstDiagnosticSensorRow) {
        const char* label = row == 0U   ? "label-reset-cause"
                            : row == 1U ? "label-fault-code"
                                        : "label-state";
        addText(commands, packs, locale, fermentationTextKey(label),
                {12U, textTop, 132U, kLine}, ThemeToken::TextSecondary,
                ThemeToken::Surface);
        const device_platform::DisplayRect value{148U, textTop, 160U, kLine};
        if (row == 0U) {
            const auto& cause = snapshot.status.presentation.resetCause;
            addText(commands, packs, locale,
                    cause.has_value() ? resetCauseTextKey(*cause)
                                      : fermentationTextKey("unavailable"),
                    value,
                    cause.has_value() ? ThemeToken::TextPrimary
                                      : ThemeToken::TextSecondary,
                    ThemeToken::Surface);
        } else if (row == 1U) {
            const auto code = snapshot.status.presentation.faultCode;
            if (code == FaultCode::None) {
                addText(commands, packs, locale,
                        fermentationTextKey("value-none"), value,
                        ThemeToken::TextPrimary, ThemeToken::Surface);
            } else {
                char text[8];
                std::snprintf(text, sizeof(text), "0x%04X",
                              static_cast<unsigned>(code));
                addRawText(commands, value, text, ThemeToken::StatusError,
                           ThemeToken::Surface);
            }
        } else {
            // Established process state only: SAFE_BOOT is always shown as
            // such; without an established state (home unavailable) the honest
            // "not ready"/"unavailable" text stays, the default Boot is never
            // presented as a proven state.
            const auto state = snapshot.home.processState;
            device_platform::TextKey key = fermentationTextKey("unavailable");
            auto tone = ThemeToken::TextSecondary;
            if (state == ProcessState::SafeBoot) {
                key = processStateTextKey(state);
                tone = ThemeToken::StatusWarning;
            } else if (snapshot.home.mode ==
                       FermentationHomeMode::Unavailable) {
                if (!snapshot.status.ready) {
                    key = fermentationTextKey("status-not-ready");
                    tone = ThemeToken::StatusWarning;
                }
            } else if (state == ProcessState::Boot && !snapshot.status.ready) {
                // E.g. ServiceRequired without a runtime lease: the projector
                // leaves the default Boot, which is not a proven state.
                key = fermentationTextKey("status-not-ready");
                tone = ThemeToken::StatusWarning;
            } else {
                key = processStateTextKey(state);
                tone = state == ProcessState::Fault ? ThemeToken::StatusWarning
                                                    : ThemeToken::TextPrimary;
            }
            addFittedText(commands, packs, locale, key, value, tone,
                          ThemeToken::Surface);
        }
        return;
    }
    const auto sensor = diagnosticSensorRow(snapshot, row);
    const auto role = sensor.role;
    const auto tone = sensor.tone();
    const auto qualityKey = fermentationTextKey(sensor.qualityTextId());
    if (sensor.showsAge) {
        addFittedText(commands, packs, locale, temperatureRoleTextKey(role),
                      {12U, textTop, 112U, kLine}, ThemeToken::TextPrimary,
                      ThemeToken::Surface);
        addText(commands, packs, locale, qualityKey,
                {128U, textTop, 84U, kLine}, tone, ThemeToken::Surface);
        addRawText(commands, {216U, textTop, 92U, kLine}, sensor.age().data(),
                   ThemeToken::TextSecondary, ThemeToken::Surface);
        return;
    }
    addText(commands, packs, locale, diagnosticRoleShortTextKey(role),
            {12U, textTop, 44U, kLine}, ThemeToken::TextPrimary,
            ThemeToken::Surface);
    addText(commands, packs, locale, qualityKey, {58U, textTop, 76U, kLine},
            tone, ThemeToken::Surface);
    const char* const labels[3] = {"value-raw", "value-corrected",
                                   "value-filtered"};
    const auto values = sensor.values();
    constexpr std::uint16_t kValueLeft[3] = {136U, 194U, 252U};
    constexpr std::uint16_t kValueWidth[3] = {56U, 56U, 60U};
    for (std::size_t index = 0U; index < 3U; ++index) {
        addLabeledRawText(
            commands, packs, locale, labels[index], values[index].data(),
            {kValueLeft[index], textTop, kValueWidth[index], kLine}, tone,
            ThemeToken::Surface);
    }
}

// ---- Sensor administration pages (#28) --------------------------------------
std::string sensorRomText(device_platform::OneWireRom rom) {
    if (rom == 0U) return "--";
    char text[17];
    std::snprintf(text, sizeof(text), "%016llX",
                  static_cast<unsigned long long>(rom));
    return text;
}

std::string sensorOffsetText(double celsius) {
    char text[24];
    std::snprintf(text, sizeof(text), "%+.3f", celsius);
    std::string value = text;
    while (!value.empty() && value.back() == '0') value.pop_back();
    if (!value.empty() && value.back() == '.') value.pop_back();
    if (value == "+0" || value == "-0") value = "0";
    return value + " C";
}

FermentationTemperatureRole sensorTemperatureRole(
    FermentationUiSensorEntryKind kind) noexcept {
    switch (kind) {
        case FermentationUiSensorEntryKind::ChamberAir:
            return FermentationTemperatureRole::CabinetAir;
        case FermentationUiSensorEntryKind::Heatsink:
            return FermentationTemperatureRole::Cooling;
        case FermentationUiSensorEntryKind::Product:
        case FermentationUiSensorEntryKind::AddProduct:
        case FermentationUiSensorEntryKind::Detected:
            return FermentationTemperatureRole::Product;
    }
    return FermentationTemperatureRole::Product;
}

// The identity the pipeline of the role works with (never another role's).
std::optional<device_platform::OneWireRom> sensorUsedRom(
    const FermentationUiSnapshot& snapshot,
    FermentationUiSensorEntryKind kind) noexcept {
    const auto* view = findTemperature(snapshot, sensorTemperatureRole(kind));
    if (view == nullptr || !view->quality.identity.has_value()) {
        return std::nullopt;
    }
    return view->quality.identity->value();
}

device_platform::TextKey sensorConfigTextKey(
    FermentationUiSensorConfig config) {
    switch (config) {
        case FermentationUiSensorConfig::Unreadable:
            return fermentationTextKey("sensor-state-unreadable");
        case FermentationUiSensorConfig::RecordInvalid:
            return fermentationTextKey("sensor-state-invalid");
        case FermentationUiSensorConfig::NotConfigured:
            return fermentationTextKey("sensor-state-not-configured");
        case FermentationUiSensorConfig::Assigned:
            return fermentationTextKey("sensor-assigned");
    }
    return fermentationTextKey("unavailable");
}

device_platform::TextKey sensorStateTextKey(FermentationUiSensorState state) {
    switch (state) {
        case FermentationUiSensorState::EnumerationUnavailable:
            return fermentationTextKey("sensor-state-enum-unavailable");
        case FermentationUiSensorState::BusUnreachable:
            return fermentationTextKey("sensor-state-bus-unreachable");
        case FermentationUiSensorState::NotConnected:
            return fermentationTextKey("sensor-state-not-connected");
        case FermentationUiSensorState::ConflictOrOverflow:
            return fermentationTextKey("sensor-state-conflict");
        case FermentationUiSensorState::RomNotDetected:
            return fermentationTextKey("sensor-state-not-detected");
        case FermentationUiSensorState::Detected:
            return fermentationTextKey("sensor-state-detected");
        case FermentationUiSensorState::Observed:
            return fermentationTextKey("sensor-bus-observed");
    }
    return fermentationTextKey("unavailable");
}

device_platform::ThemeToken sensorStateTone(
    FermentationUiSensorState state) noexcept {
    return state == FermentationUiSensorState::Detected ||
                   state == FermentationUiSensorState::NotConnected ||
                   state == FermentationUiSensorState::Observed
               ? device_platform::ThemeToken::TextPrimary
               : device_platform::ThemeToken::StatusWarning;
}

device_platform::TextKey sensorRoleLabelKey(
    const FermentationUiSensorEntryRef& ref) {
    if (ref.kind == FermentationUiSensorEntryKind::Detected) {
        return fermentationTextKey("sensor-detected-unassigned");
    }
    return ref.kind == FermentationUiSensorEntryKind::AddProduct
               ? fermentationTextKey("sensor-add-product")
               : temperatureRoleTextKey(sensorTemperatureRole(ref.kind));
}

std::string sensorRoleTitle(
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    const FermentationUiSensorEntryRef& ref) {
    auto text = resolve(packs, locale, sensorRoleLabelKey(ref)).value;
    if (ref.kind == FermentationUiSensorEntryKind::Product) {
        text += " " + std::to_string(ref.productIndex + 1U);
    }
    return text;
}

std::string sensorText(
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale, const char* key) {
    return resolve(packs, locale, fermentationTextKey(key)).value;
}

// One line of the sensor list: absolute line index = entry * lines + line.
// Stored assignment, bus observation and used identity are shown on their own
// lines, each independent of the others (also without a record).
void addSensorListLine(
    std::vector<ScreenDrawCommand>& commands,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    const FermentationUiSnapshot& snapshot, std::size_t line,
    std::uint16_t top) {
    using device_platform::ThemeToken;
    constexpr auto kLine = RepresentativeScreen::kTextLineHeight;
    const auto textTop =
        static_cast<std::uint16_t>(top + (kContentRowHeight - kLine) / 2U);
    addFill(commands,
            {kContentRowLeft, top, kContentRowWidth,
             static_cast<std::uint16_t>(kContentRowHeight - 2U)},
            ThemeToken::Surface);
    const auto& source = snapshot.sensors;
    const auto entryIndex = line / kFermentationUiSensorLinesPerEntry;
    const auto lineInEntry = line % kFermentationUiSensorLinesPerEntry;
    const auto ref = sensorEntryAt(source, entryIndex);
    const auto entry =
        classifySensorEntry(source, ref, sensorUsedRom(snapshot, ref.kind));
    const bool overview = ref.kind == FermentationUiSensorEntryKind::AddProduct;
    const bool detected = ref.kind == FermentationUiSensorEntryKind::Detected;
    const device_platform::DisplayRect rect{12U, textTop, 296U, kLine};
    const auto bus = [&] {
        return sensorText(packs, locale, "sensor-bus") +
               resolve(packs, locale, sensorStateTextKey(entry.state)).value;
    };
    std::string text;
    auto tone = ThemeToken::TextPrimary;
    switch (lineInEntry) {
        case 0U:
            if (detected) {
                text = sensorRoleTitle(packs, locale, ref) + ": " +
                       sensorText(packs, locale,
                                  entry.unassigned.productBus
                                      ? "sensor-bus-single"
                                      : "sensor-bus-fixed");
            } else if (overview) {
                text = sensorText(packs, locale,
                                  sensorCanAddProduct(source)
                                      ? "sensor-add-product"
                                      : "sensor-product-bus");
                if (entry.config != FermentationUiSensorConfig::Assigned) {
                    text += ": " + resolve(packs, locale,
                                           sensorConfigTextKey(entry.config))
                                       .value;
                    tone = ThemeToken::StatusWarning;
                }
            } else {
                text = sensorRoleTitle(packs, locale, ref) + ": " +
                       resolve(packs, locale, sensorConfigTextKey(entry.config))
                           .value;
                tone = entry.config == FermentationUiSensorConfig::Assigned
                           ? ThemeToken::TextPrimary
                           : ThemeToken::StatusWarning;
            }
            break;
        case 1U:
            tone = ThemeToken::TextSecondary;
            if (detected) {
                text = sensorText(packs, locale, "sensor-edit-rom") +
                       sensorRomText(entry.unassigned.rom);
            } else if (overview) {
                text = sensorText(packs, locale, "sensor-unassigned") +
                       std::to_string(entry.unassignedDetected);
            } else if (entry.storedPresent) {
                text = sensorText(packs, locale, "sensor-stored") +
                       sensorRomText(entry.stored.rom) + "  " +
                       sensorOffsetText(entry.stored.offsetCelsius);
            } else {
                text = sensorText(packs, locale, "sensor-stored") + "--";
            }
            break;
        case 2U:
            text = bus();
            tone = sensorStateTone(entry.state);
            break;
        case 3U:
            tone = ThemeToken::TextSecondary;
            if (detected) {
                text = sensorText(packs, locale, "sensor-detected-hint");
            } else if (!entry.usedRom.has_value()) {
                text = sensorText(packs, locale, "sensor-used") +
                       sensorText(packs, locale, "sensor-used-none");
            } else {
                text = sensorText(packs, locale, "sensor-used") +
                       sensorRomText(*entry.usedRom);
                if (entry.used == FermentationUiSensorUsed::Matches) {
                    // Quality only of the identity actually in use.
                    const auto* view = findTemperature(
                        snapshot, sensorTemperatureRole(ref.kind));
                    if (view != nullptr) {
                        text += " " + resolve(packs, locale,
                                              temperatureQualityTextKey(*view))
                                          .value;
                        tone = temperatureStatusTone(*view);
                    }
                } else if (entry.used == FermentationUiSensorUsed::Differs) {
                    tone = ThemeToken::StatusWarning;
                }
            }
            break;
        default:
            tone = ThemeToken::TextSecondary;
            if (detected) {
                text = sensorText(packs, locale, "sensor-hint-restart");
            } else if (overview) {
                text = sensorText(packs, locale,
                                  sensorCanAddProduct(source)
                                      ? "sensor-add-hint"
                                      : "sensor-hint-restart");
            } else if (entry.used == FermentationUiSensorUsed::Differs) {
                text = sensorText(packs, locale, "sensor-used-differs");
                tone = ThemeToken::StatusWarning;
            } else {
                text = sensorText(packs, locale, "sensor-hint");
            }
            break;
    }
    addFittedRawText(commands, rect, std::move(text), tone,
                     ThemeToken::Surface);
}

// One row of the sensor edit page (rows are touch targets).
void addSensorEditRow(
    std::vector<ScreenDrawCommand>& commands,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    const FermentationUiSnapshot& snapshot,
    const FermentationUiSensorPageView& page, std::size_t row) {
    using device_platform::ThemeToken;
    constexpr auto kLine = RepresentativeScreen::kTextLineHeight;
    const auto top =
        static_cast<std::uint16_t>(kContentRowTop + row * kContentRowHeight);
    const auto textTop =
        static_cast<std::uint16_t>(top + (kContentRowHeight - kLine) / 2U);
    addFill(commands,
            {kContentRowLeft, top, kContentRowWidth,
             static_cast<std::uint16_t>(kContentRowHeight - 2U)},
            ThemeToken::Surface);
    std::string text;
    auto tone = ThemeToken::TextPrimary;
    if (row >= sensorEditRowCount(page.ref)) {
        // Info row: which entry is edited.
        text = sensorRoleTitle(packs, locale, page.ref);
        tone = ThemeToken::TextSecondary;
    } else {
        const auto target = sensorEditRowTarget(page.ref, row);
        const auto* entry = sensorCandidateEntry(page.candidate, target);
        switch (sensorEditRowAt(page.ref, row)) {
            case FermentationUiSensorEditRow::Rom: {
                // First assignment: the role is named in front of the ROM.
                text = (page.ref.bind
                            ? sensorRoleTitle(packs, locale, target) + " "
                            : std::string{}) +
                       sensorText(packs, locale, "sensor-edit-rom") +
                       (entry != nullptr && entry->rom != 0U
                            ? sensorRomText(entry->rom)
                            : sensorText(packs, locale, "sensor-rom-none"));
                if (sensorRomChoices(snapshot.sensors, page.candidate, target)
                        .count == 0U) {
                    tone = ThemeToken::TextSecondary;
                }
                break;
            }
            case FermentationUiSensorEditRow::Offset:
                text =
                    sensorText(packs, locale, "sensor-offset") + ": " +
                    (entry != nullptr ? sensorOffsetText(entry->offsetCelsius)
                                      : std::string{"--"});
                if (entry == nullptr || entry->rom == 0U)
                    tone = ThemeToken::TextSecondary;
                break;
            case FermentationUiSensorEditRow::Remove:
                text = sensorText(packs, locale, "sensor-edit-remove");
                tone = ThemeToken::StatusWarning;
                break;
        }
    }
    addFittedRawText(commands, {12U, textTop, 296U, kLine}, std::move(text),
                     tone, ThemeToken::Surface);
}

// Old -> new of the preview: UI-side comparison only, no second preview
// mechanism (the Application validates and commits).
void addSensorPreview(
    std::vector<ScreenDrawCommand>& commands,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    const FermentationUiSnapshot& snapshot,
    const FermentationUiSensorPageView& page) {
    using device_platform::ThemeToken;
    constexpr auto kLine = RepresentativeScreen::kTextLineHeight;
    const auto changes =
        diffSensorCandidate(snapshot.sensors.stored, page.candidate);
    std::string lines[3];
    ThemeToken tones[3] = {ThemeToken::TextPrimary, ThemeToken::TextPrimary,
                           ThemeToken::TextSecondary};
    if (changes.count == 0U) {
        lines[0] = sensorText(packs, locale, "sensor-result-nochange");
    } else if (changes.count > 1U) {
        // Several entries change together (first assignment of both fixed
        // roles): one line each, with the ROM that will be stored.
        for (std::size_t index = 0U; index < 3U && index < changes.count;
             ++index) {
            const auto& change = changes.changes[index];
            lines[index] = sensorRoleTitle(packs, locale, change.ref) + ": ";
            if (change.kind == FermentationUiSensorChangeKind::ProductRemoved) {
                lines[index] +=
                    sensorText(packs, locale, "sensor-change-removed");
            } else if (change.kind ==
                       FermentationUiSensorChangeKind::OffsetChanged) {
                lines[index] += sensorOffsetText(change.after.offsetCelsius);
            } else {
                lines[index] += sensorRomText(change.after.rom);
            }
            tones[index] = ThemeToken::TextPrimary;
        }
    } else {
        const auto& change = changes.changes[0];
        lines[0] = sensorRoleTitle(packs, locale, change.ref);
        const char* kind = "sensor-change-offset";
        switch (change.kind) {
            case FermentationUiSensorChangeKind::RomChanged:
                kind = "sensor-change-rom";
                break;
            case FermentationUiSensorChangeKind::OffsetChanged:
                kind = "sensor-change-offset";
                break;
            case FermentationUiSensorChangeKind::ProductAdded:
                kind = "sensor-change-added";
                break;
            case FermentationUiSensorChangeKind::ProductRemoved:
                kind = "sensor-change-removed";
                break;
        }
        lines[0] += ": " + sensorText(packs, locale, kind);
        // Old -> new. A new ROM starts at offset 0 (no transfer of an offset to
        // another identity); a removed probe loses its offset.
        if (change.kind == FermentationUiSensorChangeKind::OffsetChanged) {
            lines[1] = sensorRomText(change.after.rom) + "  " +
                       sensorOffsetText(change.before.offsetCelsius) + " -> " +
                       sensorOffsetText(change.after.offsetCelsius);
        } else {
            lines[1] = sensorRomText(change.before.rom) + " -> " +
                       sensorRomText(change.after.rom);
            lines[2] = sensorText(packs, locale, "sensor-offset") + ": " +
                       sensorOffsetText(change.before.offsetCelsius) + " -> " +
                       sensorOffsetText(change.after.offsetCelsius);
        }
    }
    if (lines[2].empty()) {
        lines[2] = sensorText(packs, locale, "sensor-hint-restart");
    }
    for (std::size_t row = 0U; row < 3U; ++row) {
        const auto top = static_cast<std::uint16_t>(kContentRowTop +
                                                    row * kContentRowHeight);
        addFill(commands,
                {kContentRowLeft, top, kContentRowWidth,
                 static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                ThemeToken::Surface);
        addFittedRawText(
            commands,
            {12U,
             static_cast<std::uint16_t>(top + (kContentRowHeight - kLine) / 2U),
             296U, kLine},
            std::move(lines[row]), tones[row], ThemeToken::Surface);
    }
}

const char* sensorOutcomeTextId(FermentationUiSensorOutcome outcome) noexcept {
    switch (outcome) {
        case FermentationUiSensorOutcome::Applied:
            return "sensor-result-applied";
        case FermentationUiSensorOutcome::NoChange:
            return "sensor-result-nochange";
        case FermentationUiSensorOutcome::InvalidCandidate:
            return "sensor-result-invalid";
        case FermentationUiSensorOutcome::ConfigurationChanged:
            return "sensor-result-changed";
        case FermentationUiSensorOutcome::RunActive:
            return "sensor-result-run";
        case FermentationUiSensorOutcome::ServiceLocked:
            return "sensor-result-locked";
        case FermentationUiSensorOutcome::SessionChanged:
            return "sensor-result-session";
        case FermentationUiSensorOutcome::WriteNotAuthorized:
            return "sensor-result-write";
        case FermentationUiSensorOutcome::IdentityNotObserved:
            return "sensor-result-observed";
        case FermentationUiSensorOutcome::DeltaNotAllowed:
            return "sensor-result-delta";
        case FermentationUiSensorOutcome::Failed:
            return "sensor-result-failed";
        case FermentationUiSensorOutcome::Discarded:
            return "sensor-result-discarded";
        case FermentationUiSensorOutcome::None:
            break;
    }
    return nullptr;
}

std::string minutesText(const std::optional<std::uint32_t>& minutes) {
    if (!minutes.has_value()) return "--";
    return std::to_string(*minutes) + " min";
}

// Local wall-clock text from the single local-time owner (Issue #178). No
// trusted UTC or no result of toLocalTime() (for example an unavailable zone
// rule) yields "--:--"; the UTC value is never shown as a local time.
std::string formatClockText(
    const device_platform::ClockViewInput& clock) noexcept {
    const auto local =
        device_platform::toLocalTime(clock.trustedUtc, clock.timeZoneRule);
    if (!local.has_value()) return "--:--";
    char buffer[6];
    const auto written = std::snprintf(buffer, sizeof(buffer), "%02u:%02u",
                                       static_cast<unsigned>(local->hour),
                                       static_cast<unsigned>(local->minute));
    if (written != 5) return "--:--";
    return std::string(buffer, 5U);
}

device_platform::ThemeToken networkStatusToken(
    device_platform::DeviceUiNetworkStatus status) noexcept {
    switch (status) {
        case device_platform::DeviceUiNetworkStatus::Connected:
            return device_platform::ThemeToken::StatusInformation;
        case device_platform::DeviceUiNetworkStatus::Disconnected:
            return device_platform::ThemeToken::StatusWarning;
        case device_platform::DeviceUiNetworkStatus::Unavailable:
            return device_platform::ThemeToken::TextSecondary;
    }
    return device_platform::ThemeToken::TextSecondary;
}

device_platform::TextKey networkModeTextKey(device_platform::NetworkMode mode) {
    switch (mode) {
        case device_platform::NetworkMode::AP_ONLY:
            return fermentationTextKey("network-ap-only");
        case device_platform::NetworkMode::HOME_WIFI:
            return fermentationTextKey("network-home-wifi");
        case device_platform::NetworkMode::UNSELECTED:
            return fermentationTextKey("network-mode-required");
    }
    return fermentationTextKey("network-mode-required");
}

std::string ipv4Text(std::uint32_t address) {
    return std::to_string(address & 0xFFU) + "." +
           std::to_string((address >> 8U) & 0xFFU) + "." +
           std::to_string((address >> 16U) & 0xFFU) + "." +
           std::to_string((address >> 24U) & 0xFFU);
}

std::uint64_t networkInfoFingerprint(
    const device_platform::NetworkAccessPointInfo& info) noexcept {
    constexpr std::uint64_t kOffset = 14695981039346656037ULL;
    constexpr std::uint64_t kPrime = 1099511628211ULL;
    auto hash = kOffset;
    const auto append = [&hash](const std::string& value) {
        for (const auto character : value) {
            hash ^= static_cast<unsigned char>(character);
            hash *= kPrime;
        }
        hash ^= 0xFFU;
        hash *= kPrime;
    };
    append(info.ssid);
    append(info.password);
    if (info.ipv4Address.has_value()) {
        const auto address = *info.ipv4Address;
        for (unsigned int shift = 0U; shift < 32U; shift += 8U) {
            hash ^= static_cast<std::uint8_t>(address >> shift);
            hash *= kPrime;
        }
    } else {
        hash ^= 0U;
        hash *= kPrime;
    }
    return hash;
}

}  // namespace

std::uint16_t themeColor565(device_platform::ThemeToken token) noexcept {
    return tokenColor(token);
}

std::optional<std::string> makeSoftApWifiQrPayload(
    const device_platform::NetworkAccessPointInfo& accessPoint) {
    if (accessPoint.ssid.empty() || accessPoint.password.empty()) {
        return std::nullopt;
    }
    const auto escape = [](std::string_view value) {
        std::string escaped;
        escaped.reserve(value.size());
        for (const auto character : value) {
            if (character == '\\' || character == ';' || character == ',' ||
                character == ':' || character == '"') {
                escaped.push_back('\\');
            }
            escaped.push_back(character);
        }
        return escaped;
    };

    std::string payload{"WIFI:T:WPA;S:"};
    payload += escape(accessPoint.ssid);
    payload += ";P:";
    payload += escape(accessPoint.password);
    payload += ";;";
    return payload;
}

RepresentativeScreen makeRepresentativeScreen(
    const FermentationUiSnapshot& snapshot,
    FermentationTouchWorkspace& workspace,
    const std::vector<device_platform::TextPackManifest>& textPacks,
    const device_platform::LocaleId& locale,
    std::optional<device_platform::DeviceUiTarget> pressedTarget,
    const ProgramCatalog* catalog,
    device_platform::DeviceUiNetworkStatus networkStatus,
    device_platform::ClockViewInput clock,
    const std::optional<device_platform::NetworkAccessPointInfo>&
        networkAccessPointInfo) {
    RepresentativeScreen screen;
    screen.locale = locale;
    screen.header.locale = locale;
    screen.header.branding = device_platform::BrandingId{"manuengineer"};
    screen.header.networkStatus = networkStatus;
    screen.header.clock = clock;
    // The single canonical R1 theme/fallback contract: R1 ships exactly one
    // theme, so this reads it from the same catalog the platform build uses
    // instead of duplicating its id and token list as a second literal.
    const auto buildCatalog = makeFermentationR1DeviceUiBuildCatalog();
    const auto themeDescriptors = makeFermentationR1ThemeDescriptors();
    const auto themeIt = std::find_if(
        themeDescriptors.begin(), themeDescriptors.end(),
        [&buildCatalog](const device_platform::ThemeDescriptor& descriptor) {
            return descriptor.id == buildCatalog.defaultTheme;
        });
    screen.theme =
        themeIt != themeDescriptors.end()
            ? *themeIt
            : device_platform::ThemeDescriptor{buildCatalog.defaultTheme, {}};
    screen.logoAssetPath = kLogoAssetPath;
    screen.clockText = formatClockText(clock);
    screen.refreshRevision = snapshot.refreshRevision;
    screen.pressedTarget = pressedTarget;
    workspace.viewInto(snapshot, catalog, screen.workspace);
    if (screen.workspace.page == FermentationUiPage::HeaderNetwork &&
        networkAccessPointInfo.has_value()) {
        screen.localNetworkInfoFingerprint =
            networkInfoFingerprint(*networkAccessPointInfo);
    }
    auto& commands = screen.commands;
    commands.reserve(kMaximumDrawCommands);
    addFill(commands, {0U, 0U, screen.kWidth, screen.kHeight},
            device_platform::ThemeToken::Canvas);
    addFill(commands, {0U, 0U, screen.kWidth, kHeaderHeight},
            device_platform::ThemeToken::Surface);
    addLogo(commands, {4U, 4U, 168U, 24U});
    auto localeText = locale.value();
    std::transform(localeText.begin(), localeText.end(), localeText.begin(),
                   [](unsigned char value) {
                       return static_cast<char>(std::toupper(value));
                   });
    addRawText(commands,
               {kHeaderLocaleLeft, 4U, kHeaderLocaleWidth,
                RepresentativeScreen::kTextLineHeight},
               std::move(localeText), device_platform::ThemeToken::TextPrimary,
               device_platform::ThemeToken::Surface);
    addNetworkStatusIcon(commands, kHeaderNetworkRect,
                         networkStatusToken(networkStatus),
                         device_platform::ThemeToken::Surface);
    addRawText(commands, {264U, 4U, 52U, RepresentativeScreen::kTextLineHeight},
               screen.clockText, device_platform::ThemeToken::TextSecondary,
               device_platform::ThemeToken::Surface);
    addFittedText(commands, textPacks, locale, screen.workspace.title,
                  screen.workspace.page == FermentationUiPage::HeaderNetwork
                      ? kNetworkPageTitleRect
                  : screen.workspace.page == FermentationUiPage::ProgramSummary
                      ? device_platform::
                            DisplayRect{8U, 40U, 56U,
                                        RepresentativeScreen::kTextLineHeight}
                  : screen.workspace.page == FermentationUiPage::ValueEdit
                      ? device_platform::
                            DisplayRect{8U, 40U, 104U,
                                        RepresentativeScreen::kTextLineHeight}
                  : screen.workspace.page == FermentationUiPage::TextEdit
                      ? device_platform::
                            DisplayRect{8U, 40U, kTextEditTitleWidth,
                                        RepresentativeScreen::kTextLineHeight}
                  : screen.workspace.page == FermentationUiPage::Pin
                      ? device_platform::
                            DisplayRect{8U, 40U, 84U,
                                        RepresentativeScreen::kTextLineHeight}
                      : device_platform::
                            DisplayRect{8U, 40U, 144U,
                                        RepresentativeScreen::kTextLineHeight},
                  device_platform::ThemeToken::TextPrimary,
                  device_platform::ThemeToken::Canvas);
    if (screen.workspace.page == FermentationUiPage::HeaderNetwork) {
        addText(commands, textPacks, locale,
                networkModeTextKey(snapshot.network.currentMode),
                kNetworkCurrentModeRect,
                device_platform::ThemeToken::StatusInformation,
                device_platform::ThemeToken::Canvas);
    }

    // The two pager buttons (ContentCell column 1, rows 0 and 1) beside a row
    // list with more entries than visible rows.
    const auto drawPagerButtons = [&](bool shown) {
        for (std::uint16_t button = 0U; button < (shown ? 2U : 0U); ++button) {
            const bool enabled = button == 0U
                                     ? screen.workspace.pager.canMoveUp()
                                     : screen.workspace.pager.canMoveDown();
            const auto top = static_cast<std::uint16_t>(
                kContentRowTop + button * kSummaryButtonHeight);
            const auto fill =
                enabled ? device_platform::ThemeToken::PrimaryAction
                        : device_platform::ThemeToken::SecondaryAction;
            addFill(commands,
                    {kSummaryButtonLeft, top, kSummaryButtonWidth,
                     static_cast<std::uint16_t>(kSummaryButtonHeight - 2U)},
                    fill);
            addText(commands, textPacks, locale,
                    fermentationTextKey(button == 0U ? "up" : "down"),
                    {static_cast<std::uint16_t>(kSummaryButtonLeft + 4U),
                     static_cast<std::uint16_t>(
                         top + (kSummaryButtonHeight -
                                RepresentativeScreen::kTextLineHeight) /
                                   2U),
                     static_cast<std::uint16_t>(kSummaryButtonWidth - 8U),
                     RepresentativeScreen::kTextLineHeight},
                    enabled ? device_platform::ThemeToken::OnPrimaryAction
                            : device_platform::ThemeToken::TextSecondary,
                    fill);
        }
    };

    // Rows of a field list (program summary start values or manual run
    // values) with the pager buttons; shared by every page that has one.
    const auto drawFieldRows = [&]() {
        // Display projection only: the binding StartSummary stays the
        // result of the command owner. Absent values show "--"; a value
        // that differs from the stored program is marked with " *".
        const auto& summary = *screen.workspace.programSummary;
        if (!summary.name.empty()) {
            addRawText(commands,
                       {kSummaryNameLeft, 40U, kSummaryNameWidth,
                        RepresentativeScreen::kTextLineHeight},
                       summary.name, device_platform::ThemeToken::TextPrimary,
                       device_platform::ThemeToken::Canvas);
        }
        const auto first = screen.workspace.pager.currentIndex;
        const auto rowCount = std::min<std::size_t>(
            summary.fieldCount > first ? summary.fieldCount - first : 0U,
            kFermentationUiListVisibleRows - summary.rowOffset);
        for (std::size_t index = 0U; index < rowCount; ++index) {
            const auto field = summary.fields[first + index];
            const auto top = static_cast<std::uint16_t>(
                kContentRowTop +
                (index + summary.rowOffset) * kContentRowHeight);
            addFill(commands,
                    {kContentRowLeft, top, kSummaryRowWidth,
                     static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                    device_platform::ThemeToken::Surface);
            const device_platform::DisplayRect rect{
                12U,
                static_cast<std::uint16_t>(
                    top + (kContentRowHeight -
                           RepresentativeScreen::kTextLineHeight) /
                              2U),
                236U, RepresentativeScreen::kTextLineHeight};
            const bool changed =
                summary.changed[static_cast<std::size_t>(field)];
            const auto token =
                changed ? device_platform::ThemeToken::PrimaryAction
                        : (summary.editable
                               ? device_platform::ThemeToken::TextPrimary
                               : device_platform::ThemeToken::TextSecondary);
            const auto surface = device_platform::ThemeToken::Surface;
            const char* mark = changed ? " *" : "";
            switch (field) {
                case FermentationUiStartField::TargetTemperature:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-target",
                        celsiusText(summary.targetTemperatureCelsius) + mark,
                        rect, token, surface);
                    break;
                case FermentationUiStartField::Duration:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-duration",
                        minutesText(summary.durationMinutes) + mark, rect,
                        token, surface);
                    break;
                case FermentationUiStartField::CoolingTarget:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-cooling",
                        celsiusText(summary.coolingTargetCelsius) + mark, rect,
                        token, surface);
                    break;
                case FermentationUiStartField::HoldDuration:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-hold",
                        minutesText(summary.holdDurationMinutes) + mark, rect,
                        token, surface);
                    break;
                case FermentationUiStartField::Preheat:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-preheat",
                        resolve(textPacks, locale,
                                fermentationTextKey(
                                    summary.preheat ? "value-on" : "value-off"))
                                .value +
                            mark,
                        rect, token, surface);
                    break;
                case FermentationUiStartField::SensorMode:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-sensor",
                        resolve(textPacks, locale,
                                summary.manual
                                    ? runSensorModeTextKey(summary.sensorMode)
                                : summary.sensorModeOverride.has_value()
                                    ? runSensorModeTextKey(
                                          *summary.sensorModeOverride)
                                    : sensorPreferenceTextKey(
                                          summary.sensorPreference))
                                .value +
                            mark,
                        rect, token, surface);
                    break;
                case FermentationUiStartField::CompletionMode:
                    addLabeledRawText(
                        commands, textPacks, locale, "label-completion",
                        resolve(textPacks, locale,
                                completionModeTextKey(summary.completionMode))
                                .value +
                            mark,
                        rect, token, surface);
                    break;
            }
        }
        drawPagerButtons(summary.pagerButtons);
    };

    // The content area below the title/home-mode row is page-specific: the
    // #26 workspace already carries the page-specific payload (home status,
    // program list, confirmation target, blocked reason, unavailable
    // recovery capabilities); only Home draws the home summary.
    if (screen.workspace.page == FermentationUiPage::Home) {
        addText(commands, textPacks, locale, homeModeKey(snapshot.home.mode),
                {168U, 40U, 144U, RepresentativeScreen::kTextLineHeight},
                device_platform::ThemeToken::StatusInformation,
                device_platform::ThemeToken::Canvas);

        // Two role-bound tiles. Every state and locale produces the same
        // command sequence, so a quality change is a partial update.
        const auto warningText = [&](std::string_view qualityTextId) {
            if (qualityTextId.empty()) return std::string{};
            return std::string{kWarningSymbol} + " " +
                   resolve(textPacks, locale, appKey(qualityTextId)).value;
        };
        constexpr std::pair<FermentationTemperatureRole, const char*> kTiles[] =
            {{FermentationTemperatureRole::CabinetAir, "home-role-cabinet"},
             {FermentationTemperatureRole::Product, "temperature-product"}};
        for (std::size_t index = 0U; index < std::size(kTiles); ++index) {
            const auto left =
                static_cast<std::uint16_t>(8U + index * kHomeTilePitch);
            const auto projection =
                homeTileProjection(snapshot, kTiles[index].first);
            addFill(commands, {left, 62U, 148U, 62U},
                    device_platform::ThemeToken::Surface);
            addText(commands, textPacks, locale, appKey(kTiles[index].second),
                    {static_cast<std::uint16_t>(left + 4U), 66U, 140U,
                     RepresentativeScreen::kTextLineHeight},
                    device_platform::ThemeToken::TextSecondary,
                    device_platform::ThemeToken::Surface);
            addRawText(commands,
                       {static_cast<std::uint16_t>(left + 4U), 84U, 140U,
                        RepresentativeScreen::kTextLineHeight},
                       projection.value.data(),
                       device_platform::ThemeToken::StatusInformation,
                       device_platform::ThemeToken::Surface);
            addRawText(commands,
                       {static_cast<std::uint16_t>(left + 1U), 102U, 146U,
                        RepresentativeScreen::kTextLineHeight},
                       warningText(projection.qualityTextId), projection.tone,
                       device_platform::ThemeToken::Surface);
        }
        addText(commands, textPacks, locale, appKey("messages"),
                {8U, 128U, 88U, RepresentativeScreen::kTextLineHeight},
                device_platform::ThemeToken::StatusWarning,
                device_platform::ThemeToken::Canvas);
        addText(commands, textPacks, locale,
                snapshot.service.available ? appKey("service")
                                           : appKey("service-home-locked"),
                {112U, 128U, 96U, RepresentativeScreen::kTextLineHeight},
                snapshot.service.available
                    ? device_platform::ThemeToken::PrimaryAction
                    : device_platform::ThemeToken::StatusWarning,
                device_platform::ThemeToken::Canvas);
        addText(commands, textPacks, locale, appKey("network"),
                {224U, 128U, 88U, RepresentativeScreen::kTextLineHeight},
                device_platform::ThemeToken::StatusInformation,
                device_platform::ThemeToken::Canvas);
        const auto cooling = homeCoolingWarningProjection(snapshot);
        auto coolingLine = warningText(cooling.qualityTextId);
        if (!coolingLine.empty()) {
            coolingLine.insert(
                std::strlen(kWarningSymbol) + 1U,
                resolve(textPacks, locale, appKey("home-heatsink")).value +
                    ": ");
        }
        addRawText(commands,
                   {8U, 152U, 304U, RepresentativeScreen::kTextLineHeight},
                   std::move(coolingLine), cooling.tone,
                   device_platform::ThemeToken::Canvas);
    } else if (screen.workspace.page == FermentationUiPage::HeaderClock) {
        // The single shared time screen: trust state, canonical zone id and
        // the local time of the owner. It only shows existing values.
        const bool trusted = clock.trustedUtc.has_value();
        addText(commands, textPacks, locale,
                fermentationTextKey(trusted ? "clock-trusted"
                                            : "clock-not-trusted"),
                {8U, 68U, 304U, RepresentativeScreen::kTextLineHeight},
                trusted ? device_platform::ThemeToken::StatusInformation
                        : device_platform::ThemeToken::StatusWarning,
                device_platform::ThemeToken::Canvas);
        addRawText(commands,
                   {8U, 90U, 304U, RepresentativeScreen::kTextLineHeight},
                   clock.canonicalTimeZoneId.empty()
                       ? std::string{"--"}
                       : clock.canonicalTimeZoneId.value(),
                   device_platform::ThemeToken::TextSecondary,
                   device_platform::ThemeToken::Canvas);
        addRawText(commands,
                   {8U, 112U, 304U, RepresentativeScreen::kTextLineHeight},
                   screen.clockText, device_platform::ThemeToken::TextPrimary,
                   device_platform::ThemeToken::Canvas);
    } else if (screen.workspace.page == FermentationUiPage::HeaderWebAccess) {
        // The Application owns the release state; the page only shows it.
        const char* statusKey = "web-access-unavailable";
        auto statusToken = device_platform::ThemeToken::TextSecondary;
        if (snapshot.webAccess == FermentationWebAccessState::WindowOpen) {
            statusKey = "web-access-window-open";
            statusToken = device_platform::ThemeToken::StatusInformation;
        } else if (snapshot.webAccess == FermentationWebAccessState::Closed) {
            statusKey = "web-access-closed";
            statusToken = device_platform::ThemeToken::StatusWarning;
        }
        addText(commands, textPacks, locale, fermentationTextKey(statusKey),
                {8U, 68U, 304U, RepresentativeScreen::kTextLineHeight},
                statusToken, device_platform::ThemeToken::Canvas);
    } else if (screen.workspace.page == FermentationUiPage::HeaderNetwork) {
        if (networkAccessPointInfo.has_value() &&
            !networkAccessPointInfo->ssid.empty() &&
            !networkAccessPointInfo->password.empty()) {
            const auto ssidPrefix =
                resolve(textPacks, locale, fermentationTextKey("network-ssid"));
            const auto passwordPrefix = resolve(
                textPacks, locale, fermentationTextKey("network-password"));
            addRawText(commands, kNetworkSsidRect,
                       ssidPrefix.value + networkAccessPointInfo->ssid,
                       device_platform::ThemeToken::TextPrimary,
                       device_platform::ThemeToken::Canvas, true);
            addRawText(commands, kNetworkPasswordRect,
                       passwordPrefix.value + networkAccessPointInfo->password,
                       device_platform::ThemeToken::TextPrimary,
                       device_platform::ThemeToken::Canvas, true);
            addRawText(commands, kNetworkIpRect,
                       std::string{"IP: "} +
                           (networkAccessPointInfo->ipv4Address.has_value()
                                ? ipv4Text(*networkAccessPointInfo->ipv4Address)
                                : resolve(textPacks, locale,
                                          fermentationTextKey(
                                              "network-ip-unavailable"))
                                      .value),
                       device_platform::ThemeToken::TextPrimary,
                       device_platform::ThemeToken::Canvas);
            if (auto payload = makeSoftApWifiQrPayload(*networkAccessPointInfo);
                payload.has_value()) {
                commands.push_back({ScreenDrawKind::QrCode,
                                    kNetworkQrRect,
                                    device_platform::ThemeToken::TextPrimary,
                                    device_platform::ThemeToken::Canvas,
                                    std::move(*payload),
                                    {},
                                    false});
            }
        } else {
            addFittedText(commands, textPacks, locale,
                          fermentationTextKey("network-access-unavailable"),
                          {8U, 68U, 184U, 34U},
                          device_platform::ThemeToken::StatusWarning,
                          device_platform::ThemeToken::Canvas);
        }
    } else {
        if (!screen.workspace.programList.empty()) {
            // Window over the list: row r shows entry currentIndex + r.
            // Defence in depth: the workspace clamps the pager; a stale index
            // must still never read behind the end of the list.
            const auto first =
                std::min<std::size_t>(screen.workspace.pager.currentIndex,
                                      screen.workspace.programList.size() - 1U);
            const auto rowCount = std::min<std::size_t>(
                screen.workspace.programList.size() - first,
                kFermentationUiListVisibleRows);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                const auto& entry = screen.workspace.programList[first + index];
                const auto top = static_cast<std::uint16_t>(
                    kContentRowTop + index * kContentRowHeight);
                // The drawn row leaves a 2 px gap; the touch row is the full
                // kContentRowHeight (see targetAt()).
                addFill(commands,
                        {kContentRowLeft, top, kContentRowWidth,
                         static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                        device_platform::ThemeToken::Surface);
                addRawText(commands,
                           {12U,
                            static_cast<std::uint16_t>(
                                top + (kContentRowHeight -
                                       RepresentativeScreen::kTextLineHeight) /
                                          2U),
                            296U, RepresentativeScreen::kTextLineHeight},
                           entry.program.program.name,
                           entry.startable
                               ? device_platform::ThemeToken::TextPrimary
                               : device_platform::ThemeToken::TextSecondary,
                           device_platform::ThemeToken::Surface);
            }
        } else if (screen.workspace.page ==
                   FermentationUiPage::HeaderLanguage) {
            // One row per language included in this build; the active
            // display language is drawn as the selected row.
            const auto catalog = makeFermentationR1DeviceUiBuildCatalog();
            const auto rowCount = std::min<std::size_t>(
                catalog.includedLocales.size(), kFermentationUiListVisibleRows);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                const auto& language = catalog.includedLocales[index];
                const bool active = language.value() == locale.value();
                const auto top = static_cast<std::uint16_t>(
                    kContentRowTop + index * kContentRowHeight);
                const auto fill =
                    active ? device_platform::ThemeToken::PrimaryAction
                           : device_platform::ThemeToken::Surface;
                addFill(commands,
                        {kContentRowLeft, top, kContentRowWidth,
                         static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                        fill);
                addText(commands, textPacks, locale,
                        fermentationTextKey(
                            ("language-" + language.value()).c_str()),
                        {12U,
                         static_cast<std::uint16_t>(
                             top + (kContentRowHeight -
                                    RepresentativeScreen::kTextLineHeight) /
                                       2U),
                         296U, RepresentativeScreen::kTextLineHeight},
                        active ? device_platform::ThemeToken::OnPrimaryAction
                               : device_platform::ThemeToken::TextPrimary,
                        fill);
            }
        } else if (screen.workspace.page == FermentationUiPage::Messages) {
            if (snapshot.messages.empty()) {
                addText(commands, textPacks, locale,
                        fermentationTextKey("messages-empty"),
                        {kPageLineLeft, 68U, kPageLineWidth,
                         RepresentativeScreen::kTextLineHeight},
                        device_platform::ThemeToken::TextSecondary,
                        device_platform::ThemeToken::Canvas);
            }
            // Window over snapshot.messages: row r shows message
            // currentIndex + r (same geometry as the program list).
            const auto first = screen.workspace.pager.currentIndex;
            const auto rowCount =
                std::min<std::size_t>(snapshot.messages.size() > first
                                          ? snapshot.messages.size() - first
                                          : 0U,
                                      kFermentationUiListVisibleRows);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                const auto& message = snapshot.messages[first + index].message;
                const auto top = static_cast<std::uint16_t>(
                    kContentRowTop + index * kContentRowHeight);
                const auto textTop = static_cast<std::uint16_t>(
                    top + (kContentRowHeight -
                           RepresentativeScreen::kTextLineHeight) /
                              2U);
                addFill(commands,
                        {kContentRowLeft, top, kContentRowWidth,
                         static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                        device_platform::ThemeToken::Surface);
                addText(
                    commands, textPacks, locale,
                    messageCodeTextKey(message.code),
                    {12U, textTop, 196U, RepresentativeScreen::kTextLineHeight},
                    message.acknowledged
                        ? device_platform::ThemeToken::TextSecondary
                        : device_platform::ThemeToken::TextPrimary,
                    device_platform::ThemeToken::Surface);
                if (message.acousticMuted || message.acknowledged) {
                    addFittedText(
                        commands, textPacks, locale,
                        fermentationTextKey(message.acousticMuted
                                                ? "message-muted"
                                                : "message-acknowledged"),
                        {212U, textTop, 96U,
                         RepresentativeScreen::kTextLineHeight},
                        device_platform::ThemeToken::TextSecondary,
                        device_platform::ThemeToken::Surface);
                }
            }
        } else if (screen.workspace.page == FermentationUiPage::MessageDetail &&
                   screen.workspace.selectedMessageId.has_value()) {
            const auto selected =
                std::find_if(snapshot.messages.begin(), snapshot.messages.end(),
                             [&screen](const MessageView& view) {
                                 return view.message.id ==
                                        *screen.workspace.selectedMessageId;
                             });
            if (selected != snapshot.messages.end()) {
                const auto& message = selected->message;
                addText(commands, textPacks, locale,
                        messageCodeTextKey(message.code),
                        {8U, 68U, 304U, RepresentativeScreen::kTextLineHeight},
                        device_platform::ThemeToken::TextPrimary,
                        device_platform::ThemeToken::Canvas);
                addText(commands, textPacks, locale,
                        messageClassTextKey(message.messageClass),
                        {8U, 92U, 304U, RepresentativeScreen::kTextLineHeight},
                        device_platform::ThemeToken::TextSecondary,
                        device_platform::ThemeToken::Canvas);
                std::uint16_t stateTop = 116U;
                if (message.acknowledged) {
                    addText(commands, textPacks, locale,
                            fermentationTextKey("message-acknowledged"),
                            {8U, stateTop, 304U,
                             RepresentativeScreen::kTextLineHeight},
                            device_platform::ThemeToken::StatusInformation,
                            device_platform::ThemeToken::Canvas);
                    stateTop = static_cast<std::uint16_t>(stateTop + 24U);
                }
                if (message.acousticMuted) {
                    addText(commands, textPacks, locale,
                            fermentationTextKey("message-muted"),
                            {8U, stateTop, 304U,
                             RepresentativeScreen::kTextLineHeight},
                            device_platform::ThemeToken::StatusInformation,
                            device_platform::ThemeToken::Canvas);
                }
            }
        } else if (screen.workspace.page != FermentationUiPage::Completion &&
                   screen.workspace.programSummary.has_value()) {
            drawFieldRows();
        } else if (screen.workspace.valueEdit.has_value()) {
            // Shared numeric edit page: the candidate text and the 4 x 3
            // keypad (`1 2 3 / 4 5 6 / 7 8 9 / . 0 +/-`); the actions
            // (cancel, delete, clear, ok) are the bottom slots.
            const auto& edit = *screen.workspace.valueEdit;
            const bool whole = edit.wholeNumber;
            const char* unit =
                edit.unit == FermentationUiValueUnit::Celsius   ? " C"
                : edit.unit == FermentationUiValueUnit::Seconds ? " s"
                                                                : " min";
            addRawText(commands,
                       {120U, 40U, 192U, RepresentativeScreen::kTextLineHeight},
                       edit.candidate.empty() ? std::string{"--"}
                                              : edit.candidate + unit,
                       device_platform::ThemeToken::StatusInformation,
                       device_platform::ThemeToken::Canvas);
            static constexpr const char* kKeyLabels[4][3] = {{"1", "2", "3"},
                                                             {"4", "5", "6"},
                                                             {"7", "8", "9"},
                                                             {".", "0", "+/-"}};
            for (std::uint16_t row = 0U; row < kFermentationUiKeypadRows;
                 ++row) {
                for (std::uint16_t column = 0U;
                     column < kFermentationUiKeypadColumns; ++column) {
                    const auto left = static_cast<std::uint16_t>(
                        kKeypadLeft + column * kKeypadPitchX);
                    const auto top = static_cast<std::uint16_t>(
                        kKeypadTop + row * kKeypadPitchY);
                    addFill(commands,
                            {left, top, kKeypadCellWidth, kKeypadCellHeight},
                            device_platform::ThemeToken::Surface);
                    const bool dim = whole && row == 3U && column != 1U;
                    addRawText(commands,
                               {static_cast<std::uint16_t>(left + 36U),
                                static_cast<std::uint16_t>(top + 7U), 56U,
                                RepresentativeScreen::kTextLineHeight},
                               kKeyLabels[row][column],
                               dim ? device_platform::ThemeToken::TextSecondary
                                   : device_platform::ThemeToken::TextPrimary,
                               device_platform::ThemeToken::Surface);
                }
            }
        } else if (screen.workspace.settings.has_value()) {
            // Normal settings (O1): one row per setting in the decided order;
            // the device name is a read-only copy of the owner's value and a
            // disabled row names its reason.
            const auto& settings = *screen.workspace.settings;
            const auto first = screen.workspace.pager.currentIndex;
            const auto rowCount = std::min<std::size_t>(
                kFermentationUiSettingsRowCount > first
                    ? kFermentationUiSettingsRowCount - first
                    : 0U,
                kFermentationUiListVisibleRows);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                const auto row =
                    static_cast<FermentationUiSettingsRow>(first + index);
                const auto top = static_cast<std::uint16_t>(
                    kContentRowTop + index * kContentRowHeight);
                const auto textTop = static_cast<std::uint16_t>(
                    top + (kContentRowHeight -
                           RepresentativeScreen::kTextLineHeight) /
                              2U);
                const char* label = "language";
                std::string value;
                std::optional<device_platform::TextKey> valueKey;
                bool enabled = true;
                switch (row) {
                    case FermentationUiSettingsRow::Language:
                        label = "language";
                        valueKey = fermentationTextKey(
                            ("language-" + locale.value()).c_str());
                        break;
                    case FermentationUiSettingsRow::TimeZone:
                        label = "settings-time-zone";
                        break;
                    case FermentationUiSettingsRow::DeviceName:
                        label = "device-name";
                        enabled = settings.deviceNameEditable;
                        if (enabled) {
                            value = settings.deviceName;
                        } else {
                            valueKey =
                                fermentationTextKey("device-name-locked-run");
                        }
                        break;
                    case FermentationUiSettingsRow::Network:
                        label = "network";
                        break;
                    case FermentationUiSettingsRow::WebAccess:
                        label = "web-access";
                        break;
                    case FermentationUiSettingsRow::Service:
                        // Always a target, never a lock reason (G3).
                        label = "service-protected";
                        break;
                }
                addFill(commands,
                        {kContentRowLeft, top, kContentRowWidth,
                         static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                        device_platform::ThemeToken::Surface);
                const auto token =
                    enabled ? device_platform::ThemeToken::TextPrimary
                            : device_platform::ThemeToken::TextSecondary;
                addText(
                    commands, textPacks, locale, fermentationTextKey(label),
                    {12U, textTop, 128U, RepresentativeScreen::kTextLineHeight},
                    token, device_platform::ThemeToken::Surface);
                if (valueKey.has_value()) {
                    addText(commands, textPacks, locale, *valueKey,
                            {144U, textTop, 164U,
                             RepresentativeScreen::kTextLineHeight},
                            device_platform::ThemeToken::TextSecondary,
                            device_platform::ThemeToken::Surface);
                } else if (!value.empty()) {
                    addRawText(commands,
                               {144U, textTop, 164U,
                                RepresentativeScreen::kTextLineHeight},
                               value,
                               device_platform::ThemeToken::StatusInformation,
                               device_platform::ThemeToken::Surface);
                }
            }
        } else if (screen.workspace.programEdit.has_value()) {
            // Program editor rows (label and value in one line, changed
            // values marked) with the pager buttons.
            const auto& edit = *screen.workspace.programEdit;
            const auto first = screen.workspace.pager.currentIndex;
            const auto rowCount = std::min<std::size_t>(
                edit.rowCount > first ? edit.rowCount - first : 0U,
                kFermentationUiListVisibleRows);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                const auto& row = edit.rows[first + index];
                const auto top = static_cast<std::uint16_t>(
                    kContentRowTop + index * kContentRowHeight);
                addFill(commands,
                        {kContentRowLeft, top, kSummaryRowWidth,
                         static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                        device_platform::ThemeToken::Surface);
                std::string text =
                    resolve(textPacks, locale, row.label).value +
                    (row.valueKey.has_value()
                         ? resolve(textPacks, locale, *row.valueKey).value
                         : row.text) +
                    (row.changed ? " *" : "");
                const device_platform::DisplayRect textRect{
                    12U,
                    static_cast<std::uint16_t>(
                        top + (kContentRowHeight -
                               RepresentativeScreen::kTextLineHeight) /
                                  2U),
                    236U, RepresentativeScreen::kTextLineHeight};
                const auto token =
                    row.changed ? device_platform::ThemeToken::PrimaryAction
                                : device_platform::ThemeToken::TextPrimary;
                // Rows whose value is a text of the packs are fixed texts and
                // fit their rectangle; names, notes and numbers are data.
                if (row.valueKey.has_value()) {
                    addFittedRawText(commands, textRect, std::move(text), token,
                                     device_platform::ThemeToken::Surface);
                } else {
                    addRawText(commands, textRect, std::move(text), token,
                               device_platform::ThemeToken::Surface);
                }
            }
            drawPagerButtons(edit.rowCount > kFermentationUiListVisibleRows);
        } else if (screen.workspace.pinEntry.has_value()) {
            // Service-PIN pad (Issue #188 A) on the keyboard grid: masked
            // entry, digits 1-0, Backspace and Clear, then the owner message.
            const auto& entry = *screen.workspace.pinEntry;
            std::string masked(entry.digitCount, '*');
            if (entry.digitCount < device_platform::PinEntryModel::kDigitCount)
                masked.push_back('_');
            addRawText(commands,
                       {96U, 40U, 216U, RepresentativeScreen::kTextLineHeight},
                       std::move(masked),
                       device_platform::ThemeToken::StatusInformation,
                       device_platform::ThemeToken::Canvas);
            for (std::uint8_t row = 0U; row < kFermentationUiPinPadRows;
                 ++row) {
                std::uint8_t column = 0U;
                while (column < kFermentationUiKeyboardColumns) {
                    const auto key = fermentationUiPinPadKeyAt(row, column);
                    // Backspace (columns 0-4) and Clear (5-9) span five cells.
                    const std::uint8_t span = row == 0U ? 1U : 5U;
                    const auto left = static_cast<std::uint16_t>(
                        kKeyboardLeft + column * kKeyboardPitchX);
                    const auto top = static_cast<std::uint16_t>(
                        kKeyboardTop + row * kKeyboardPitchY);
                    const auto width =
                        static_cast<std::uint16_t>(span * kKeyboardPitchX - 2U);
                    addFill(commands, {left, top, width, kKeyboardFaceHeight},
                            device_platform::ThemeToken::Surface);
                    const device_platform::DisplayRect labelRect{
                        static_cast<std::uint16_t>(left +
                                                   (span == 1U ? 9U : 4U)),
                        static_cast<std::uint16_t>(top + 7U),
                        static_cast<std::uint16_t>(span == 1U ? 16U
                                                              : width - 8U),
                        RepresentativeScreen::kTextLineHeight};
                    if (key.kind == FermentationUiPinPadKeyKind::Digit) {
                        addRawText(
                            commands, labelRect,
                            std::string(1U, static_cast<char>('0' + key.digit)),
                            device_platform::ThemeToken::TextPrimary,
                            device_platform::ThemeToken::Surface);
                    } else {
                        addText(
                            commands, textPacks, locale,
                            fermentationTextKey(
                                key.kind ==
                                        FermentationUiPinPadKeyKind::Backspace
                                    ? "backspace"
                                    : "clear"),
                            labelRect, device_platform::ThemeToken::TextPrimary,
                            device_platform::ThemeToken::Surface);
                    }
                    column = static_cast<std::uint8_t>(column + span);
                }
            }
            addText(commands, textPacks, locale,
                    entry.message.value_or(fermentationTextKey("pin-enter")),
                    {kPageLineLeft,
                     static_cast<std::uint16_t>(
                         kKeyboardTop +
                         kFermentationUiPinPadRows * kKeyboardPitchY + 6U),
                     kPageLineWidth, RepresentativeScreen::kTextLineHeight},
                    entry.message.has_value()
                        ? device_platform::ThemeToken::StatusWarning
                        : device_platform::ThemeToken::TextSecondary,
                    device_platform::ThemeToken::Canvas);
        } else if (screen.workspace.textEdit.has_value()) {
            // On-screen keyboard (O3): the candidate's tail and the 4 x 10 key
            // grid of the current mode; cancel, mode, backspace and ok are the
            // bottom slots.
            const auto& edit = *screen.workspace.textEdit;
            constexpr std::size_t kTailBytes = 28U;
            std::string shown = edit.candidate;
            if (shown.size() > kTailBytes) {
                auto cut = shown.size() - kTailBytes;
                // Never cut inside a multi-byte character.
                while (cut < shown.size() &&
                       (static_cast<unsigned char>(shown[cut]) & 0xC0U) ==
                           0x80U) {
                    ++cut;
                }
                shown = ".." + shown.substr(cut);
            }
            addRawText(commands,
                       {kTextEditValueLeft, 40U, kTextEditValueWidth,
                        RepresentativeScreen::kTextLineHeight},
                       shown.empty() ? std::string{"_"} : shown + "_",
                       device_platform::ThemeToken::StatusInformation,
                       device_platform::ThemeToken::Canvas);
            for (std::uint8_t row = 0U; row < kFermentationUiKeyboardRows;
                 ++row) {
                std::uint8_t column = 0U;
                while (column < kFermentationUiKeyboardColumns) {
                    const auto key =
                        fermentationUiKeyboardKeyAt(edit.mode, row, column);
                    // Clear (columns 0-1) and Space (2-7) span several cells.
                    std::uint8_t span = 1U;
                    if (row == 3U) {
                        span = column == 0U ? 2U : (column == 2U ? 6U : 1U);
                    }
                    const auto left = static_cast<std::uint16_t>(
                        kKeyboardLeft + column * kKeyboardPitchX);
                    const auto top = static_cast<std::uint16_t>(
                        kKeyboardTop + row * kKeyboardPitchY);
                    const auto width =
                        static_cast<std::uint16_t>(span * kKeyboardPitchX - 2U);
                    if (key.kind != FermentationUiKeyboardKeyKind::None) {
                        addFill(commands,
                                {left, top, width, kKeyboardFaceHeight},
                                device_platform::ThemeToken::Surface);
                        const device_platform::DisplayRect labelRect{
                            static_cast<std::uint16_t>(left +
                                                       (span == 1U ? 9U : 4U)),
                            static_cast<std::uint16_t>(top + 7U),
                            static_cast<std::uint16_t>(span == 1U ? 16U
                                                                  : width - 8U),
                            RepresentativeScreen::kTextLineHeight};
                        if (key.kind == FermentationUiKeyboardKeyKind::Clear) {
                            addFittedText(
                                commands, textPacks, locale,
                                fermentationTextKey("clear"), labelRect,
                                device_platform::ThemeToken::TextPrimary,
                                device_platform::ThemeToken::Surface);
                        } else if (key.character == ' ') {
                            addText(commands, textPacks, locale,
                                    fermentationTextKey("space"), labelRect,
                                    device_platform::ThemeToken::TextPrimary,
                                    device_platform::ThemeToken::Surface);
                        } else {
                            addRawText(commands, labelRect,
                                       std::string(1U, key.character),
                                       device_platform::ThemeToken::TextPrimary,
                                       device_platform::ThemeToken::Surface);
                        }
                    }
                    column = static_cast<std::uint8_t>(column + span);
                }
            }
        } else if (screen.workspace.page == FermentationUiPage::Process ||
                   screen.workspace.page == FermentationUiPage::Completion) {
            // Existing snapshot values only: process state and the effective
            // run values. The remaining time is the owner's value, never
            // derived from the clock.
            const auto line = [](std::uint16_t index) {
                return device_platform::DisplayRect{
                    kPageLineLeft, pageLineTop(index, 22U), kPageLineWidth,
                    RepresentativeScreen::kTextLineHeight};
            };
            const auto& values = snapshot.home.effectiveValues;
            addText(commands, textPacks, locale,
                    processStateTextKey(snapshot.home.processState), line(0U),
                    device_platform::ThemeToken::StatusInformation,
                    device_platform::ThemeToken::Canvas);
            addLabeledRawText(
                commands, textPacks, locale, "label-target",
                celsiusText(
                    values.has_value()
                        ? std::optional<double>{values
                                                    ->targetTemperatureCelsius}
                        : std::nullopt),
                line(1U), device_platform::ThemeToken::TextPrimary);
            if (screen.workspace.page == FermentationUiPage::Process) {
                addLabeledRawText(
                    commands, textPacks, locale, "label-remaining",
                    minutesText(
                        values.has_value()
                            ? std::optional<
                                  std::uint32_t>{values
                                                     ->remainingDurationMinutes}
                            : std::nullopt),
                    line(2U), device_platform::ThemeToken::TextPrimary);
            }
            // The completion page also lists its cooling-plan field.
            if (screen.workspace.programSummary.has_value()) drawFieldRows();
        } else if (screen.workspace.page == FermentationUiPage::Technical) {
            // Window over snapshot.temperatures: row r shows temperature
            // currentIndex + r (same geometry as the other lists, no touch
            // target). The value stays "--.- C" without a sensor producer.
            const auto first = screen.workspace.pager.currentIndex;
            const auto count =
                visibleRowCount(snapshot.temperatures.size(), first);
            for (std::size_t index = 0U; index < count; ++index) {
                const auto& temperature = snapshot.temperatures[first + index];
                const auto top = static_cast<std::uint16_t>(
                    kContentRowTop + index * kContentRowHeight);
                const auto textTop = static_cast<std::uint16_t>(
                    top + (kContentRowHeight -
                           RepresentativeScreen::kTextLineHeight) /
                              2U);
                addFill(commands,
                        {kContentRowLeft, top, kContentRowWidth,
                         static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                        device_platform::ThemeToken::Surface);
                addFittedText(
                    commands, textPacks, locale,
                    temperatureRoleTextKey(temperature.role),
                    {12U, textTop, 112U, RepresentativeScreen::kTextLineHeight},
                    device_platform::ThemeToken::TextPrimary,
                    device_platform::ThemeToken::Surface);
                commands.push_back(
                    {ScreenDrawKind::Text,
                     {128U, textTop, 72U,
                      RepresentativeScreen::kTextLineHeight},
                     device_platform::ThemeToken::StatusInformation,
                     device_platform::ThemeToken::Surface,
                     temperatureText(temperature),
                     {}});
                addText(commands, textPacks, locale,
                        temperatureQualityTextKey(temperature),
                        {204U, textTop, 104U,
                         RepresentativeScreen::kTextLineHeight},
                        temperatureStatusTone(temperature),
                        device_platform::ThemeToken::Surface);
            }
        } else if (screen.workspace.page == FermentationUiPage::Status) {
            addText(commands, textPacks, locale,
                    homeModeKey(snapshot.home.mode),
                    {kPageLineLeft, 68U, kPageLineWidth,
                     RepresentativeScreen::kTextLineHeight},
                    device_platform::ThemeToken::StatusInformation,
                    device_platform::ThemeToken::Canvas);
            addText(
                commands, textPacks, locale,
                fermentationTextKey(snapshot.status.ready ? "status-ready"
                                                          : "status-not-ready"),
                {kPageLineLeft, 90U, kPageLineWidth,
                 RepresentativeScreen::kTextLineHeight},
                snapshot.status.ready
                    ? device_platform::ThemeToken::TextPrimary
                    : device_platform::ThemeToken::StatusWarning,
                device_platform::ThemeToken::Canvas);
            if (snapshot.status.presentation.faultCode != FaultCode::None) {
                char code[8];
                std::snprintf(code, sizeof(code), "0x%04X",
                              static_cast<unsigned>(
                                  snapshot.status.presentation.faultCode));
                addLabeledRawText(commands, textPacks, locale,
                                  "label-fault-code", code,
                                  {kPageLineLeft, 112U, kPageLineWidth,
                                   RepresentativeScreen::kTextLineHeight},
                                  device_platform::ThemeToken::StatusError);
            }
            const auto& presentation = snapshot.status.presentation;
            for (std::size_t row = 0; row < kPresentedControlFaults.size();
                 ++row) {
                if (presentation.controlFaultActive(
                        kPresentedControlFaults[row])) {
                    addControlFaultRow(
                        commands, textPacks, locale, presentation, row,
                        faultAckRect(row).top,
                        screen.workspace.controlFaultAckTargets[row] != 0U);
                }
            }
        } else if (screen.workspace.factoryReset.has_value()) {
            // Local factory reset flow (Issue #19): up to three static lines
            // per stage and, while holding, a progress bar. Stage and outcome
            // come from the Application-owned flow, never from the UI.
            const auto& page = *screen.workspace.factoryReset;
            const char* lines[3] = {nullptr, nullptr, nullptr};
            auto token = device_platform::ThemeToken::StatusWarning;
            switch (page.stage) {
                case FactoryResetStage::Idle:
                    lines[0] = "factory-reset-unavailable";
                    break;
                case FactoryResetStage::PinRequired:
                case FactoryResetStage::Warning:
                    lines[0] = "factory-reset-warning";
                    lines[1] = "factory-reset-warning-2";
                    break;
                case FactoryResetStage::Confirm:
                    lines[0] = "factory-reset-confirm";
                    break;
                case FactoryResetStage::Hold:
                    lines[0] = "factory-reset-hold-prompt";
                    break;
                case FactoryResetStage::Executing:
                    lines[0] = "factory-reset-running";
                    token = device_platform::ThemeToken::StatusInformation;
                    break;
                case FactoryResetStage::Finished:
                    switch (page.outcome) {
                        case FactoryResetOutcome::Completed:
                            lines[0] = "factory-reset-done";
                            token =
                                device_platform::ThemeToken::StatusInformation;
                            break;
                        case FactoryResetOutcome::CompletedRestartRequired:
                            lines[0] = "factory-reset-done";
                            lines[1] = "factory-reset-power-cycle";
                            token =
                                device_platform::ThemeToken::StatusInformation;
                            break;
                        case FactoryResetOutcome::CompletedNetworkNotConfirmed:
                            lines[0] = "factory-reset-done";
                            lines[1] = "factory-reset-network-failed";
                            lines[2] = "factory-reset-power-cycle";
                            break;
                        case FactoryResetOutcome::HandoffUnavailable:
                            lines[0] = "factory-reset-handoff";
                            break;
                        case FactoryResetOutcome::
                            HandoffUnavailableNetworkNotConfirmed:
                            lines[0] = "factory-reset-handoff";
                            lines[1] = "factory-reset-network-failed";
                            lines[2] = "factory-reset-power-cycle";
                            break;
                        case FactoryResetOutcome::Rejected:
                            lines[0] = "factory-reset-rejected";
                            break;
                        case FactoryResetOutcome::None:
                        case FactoryResetOutcome::Unavailable:
                        case FactoryResetOutcome::Failed:
                            lines[0] = "factory-reset-failed";
                            break;
                    }
                    break;
            }
            for (std::uint16_t line = 0U; line < 3U; ++line) {
                if (lines[line] == nullptr) continue;
                addText(commands, textPacks, locale,
                        fermentationTextKey(lines[line]),
                        {kPageLineLeft,
                         static_cast<std::uint16_t>(68U + line * 22U),
                         kPageLineWidth, RepresentativeScreen::kTextLineHeight},
                        token, device_platform::ThemeToken::Canvas);
            }
            if (page.stage == FactoryResetStage::Hold) {
                constexpr std::uint16_t kBarLeft = 8U;
                constexpr std::uint16_t kBarWidth = 304U;
                addFill(commands, {kBarLeft, 118U, kBarWidth, 10U},
                        device_platform::ThemeToken::Surface);
                const auto filled = static_cast<std::uint16_t>(
                    kBarWidth * page.holdProgressTenths / 10U);
                if (filled > 0U) {
                    addFill(commands, {kBarLeft, 118U, filled, 10U},
                            device_platform::ThemeToken::PrimaryAction);
                }
            }
        } else if (screen.workspace.page == FermentationUiPage::Recovery) {
            addText(commands, textPacks, locale,
                    recoveryModeTextKey(snapshot.recovery.mode),
                    {kPageLineLeft, 68U, kPageLineWidth,
                     RepresentativeScreen::kTextLineHeight},
                    device_platform::ThemeToken::StatusInformation,
                    device_platform::ThemeToken::Canvas);
            // The time correction has no R1 user path (plan 4.1): the reason
            // is shown as a static line, no slot is enabled for it.
            addText(commands, textPacks, locale,
                    fermentationTextKey("recovery-time-correction-unavailable"),
                    {kPageLineLeft, 90U, kPageLineWidth,
                     RepresentativeScreen::kTextLineHeight},
                    device_platform::ThemeToken::TextSecondary,
                    device_platform::ThemeToken::Canvas);
        } else if (screen.workspace.page == FermentationUiPage::Diagnostics) {
            // #28 D1: read-only window over the fixed diagnostics rows, same
            // geometry as the Technical page (no touch target per row).
            const auto first = screen.workspace.pager.currentIndex;
            const auto rowCount =
                visibleRowCount(screen.workspace.pager.itemCount, first);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                addDiagnosticsRow(
                    commands, textPacks, locale, snapshot, first + index,
                    static_cast<std::uint16_t>(kContentRowTop +
                                               index * kContentRowHeight));
            }
        } else if (screen.workspace.page == FermentationUiPage::Service) {
            // One row opens the local sensor administration (#28). The read
            // view needs no PIN; only its edit flow does.
            addFill(commands,
                    {kContentRowLeft, kContentRowTop, kContentRowWidth,
                     static_cast<std::uint16_t>(kContentRowHeight - 2U)},
                    device_platform::ThemeToken::Surface);
            addText(
                commands, textPacks, locale, fermentationTextKey("sensors"),
                {12U,
                 static_cast<std::uint16_t>(
                     kContentRowTop + (kContentRowHeight -
                                       RepresentativeScreen::kTextLineHeight) /
                                          2U),
                 292U, RepresentativeScreen::kTextLineHeight},
                device_platform::ThemeToken::TextPrimary,
                device_platform::ThemeToken::Surface);
        } else if (screen.workspace.page == FermentationUiPage::SensorList &&
                   screen.workspace.sensors.has_value()) {
            // Read-only window over the lines of all entries; the pager moves
            // one line at a time (like the diagnostics page).
            const auto first = screen.workspace.pager.currentIndex;
            const auto rowCount =
                visibleRowCount(screen.workspace.pager.itemCount, first);
            for (std::size_t index = 0U; index < rowCount; ++index) {
                addSensorListLine(
                    commands, textPacks, locale, snapshot, first + index,
                    static_cast<std::uint16_t>(kContentRowTop +
                                               index * kContentRowHeight));
            }
        } else if (screen.workspace.page == FermentationUiPage::SensorEdit &&
                   screen.workspace.sensors.has_value()) {
            for (std::size_t row = 0U; row < kFermentationUiListVisibleRows;
                 ++row) {
                addSensorEditRow(commands, textPacks, locale, snapshot,
                                 *screen.workspace.sensors, row);
            }
        } else if (screen.workspace.page == FermentationUiPage::SensorPreview &&
                   screen.workspace.sensors.has_value()) {
            addSensorPreview(commands, textPacks, locale, snapshot,
                             *screen.workspace.sensors);
        } else if (screen.workspace.confirmationProgramName.has_value()) {
            addRawText(commands,
                       {8U, 68U, 304U, RepresentativeScreen::kTextLineHeight},
                       *screen.workspace.confirmationProgramName,
                       device_platform::ThemeToken::TextPrimary,
                       device_platform::ThemeToken::Canvas);
        }
        if (screen.workspace.page == FermentationUiPage::SensorList &&
            screen.workspace.sensors.has_value() &&
            sensorOutcomeTextId(screen.workspace.sensors->outcome) != nullptr) {
            // Result of the last edit step (transient, ended by the next
            // press); it comes before the standing blocking reason.
            const auto outcome = screen.workspace.sensors->outcome;
            addFittedText(
                commands, textPacks, locale,
                fermentationTextKey(sensorOutcomeTextId(outcome)),
                {8U, kListReasonTop, 304U,
                 RepresentativeScreen::kTextLineHeight},
                outcome == FermentationUiSensorOutcome::Applied ||
                        outcome == FermentationUiSensorOutcome::NoChange
                    ? device_platform::ThemeToken::StatusInformation
                    : device_platform::ThemeToken::StatusWarning,
                device_platform::ThemeToken::Canvas);
        } else if (screen.workspace.blockedReason.has_value()) {
            addText(commands, textPacks, locale,
                    *screen.workspace.blockedReason,
                    {8U,
                     screen.workspace.programList.empty() &&
                             screen.workspace.page !=
                                 FermentationUiPage::HeaderLanguage &&
                             !screen.workspace.programSummary.has_value() &&
                             !screen.workspace.settings.has_value() &&
                             !screen.workspace.sensors.has_value()
                         ? std::uint16_t{128U}
                         : kListReasonTop,
                     304U, RepresentativeScreen::kTextLineHeight},
                    device_platform::ThemeToken::StatusWarning,
                    device_platform::ThemeToken::Canvas);
        } else if (!screen.workspace.unavailableCapabilities.empty()) {
            addRawText(commands,
                       {8U, 128U, 304U, RepresentativeScreen::kTextLineHeight},
                       resolve(textPacks, locale, appKey("unavailable")).value +
                           " " +
                           std::to_string(
                               screen.workspace.unavailableCapabilities.size()),
                       device_platform::ThemeToken::StatusWarning,
                       device_platform::ThemeToken::Canvas);
        }
    }

    if (screen.workspace.pager.itemCount > 0U &&
        screen.workspace.pager.valid() &&
        screen.workspace.page != FermentationUiPage::HeaderLanguage &&
        screen.workspace.page != FermentationUiPage::Service &&
        screen.workspace.page != FermentationUiPage::SensorEdit) {
        // The n/N counter sits right in the title row so it never overlaps
        // content rows.
        addRawText(commands,
                   {248U, 40U, 64U, RepresentativeScreen::kTextLineHeight},
                   std::to_string(screen.workspace.pager.currentIndex + 1U) +
                       "/" + std::to_string(screen.workspace.pager.itemCount),
                   device_platform::ThemeToken::TextSecondary,
                   device_platform::ThemeToken::Canvas);
    }
    if (screen.workspace.confirmationWarning.has_value()) {
        // The warning alone (O4): two lines of the default font fit the box
        // in every locale; the redundant "cancel  confirm" line is gone.
        addFill(commands, kConfirmationBoxRect,
                device_platform::ThemeToken::Overlay);
        addFittedText(
            commands, textPacks, locale, *screen.workspace.confirmationWarning,
            kConfirmationWarningRect, device_platform::ThemeToken::TextPrimary,
            device_platform::ThemeToken::Overlay);
    }

    for (std::size_t index = 0U; index < screen.workspace.bottomSlots.size();
         ++index) {
        const auto left = static_cast<std::uint16_t>(index * 80U);
        const auto& slot = screen.workspace.bottomSlots[index];
        const auto background =
            slot.enabled ? device_platform::ThemeToken::PrimaryAction
                         : device_platform::ThemeToken::SecondaryAction;
        addFill(commands, {left, kControlTop, 80U, kControlHeight}, background);
        commands.push_back({ScreenDrawKind::SlotLabel,
                            {static_cast<std::uint16_t>(left + kSlotLabelInset),
                             kSlotLabelTop, kSlotLabelWidth, kSlotLabelHeight},
                            slot.enabled
                                ? device_platform::ThemeToken::OnPrimaryAction
                                : device_platform::ThemeToken::TextSecondary,
                            background,
                            resolve(textPacks, locale, slot.label).value,
                            {},
                            true});
    }
    if (pressedTarget.has_value() &&
        pressedTarget->kind ==
            device_platform::DeviceUiTargetKind::ContentCell) {
        std::optional<device_platform::DisplayRect> pressedRect;
        if (screen.workspace.page == FermentationUiPage::Status &&
            pressedTarget->column == 0U &&
            pressedTarget->row <
                screen.workspace.controlFaultAckTargets.size() &&
            screen.workspace.controlFaultAckTargets[pressedTarget->row] != 0U) {
            pressedRect = faultAckRect(pressedTarget->row);
        } else if (isContentListPage(screen.workspace.page) &&
                   pressedTarget->column == 0U &&
                   pressedTarget->row < kFermentationUiListVisibleRows) {
            pressedRect = device_platform::DisplayRect{
                kContentRowLeft,
                static_cast<std::uint16_t>(
                    kContentRowTop + pressedTarget->row * kContentRowHeight),
                kContentRowWidth, kContentRowHeight};
        } else if (screen.workspace.page != FermentationUiPage::ValueEdit &&
                   screen.workspace.programSummary.has_value()) {
            if (pressedTarget->column == 0U &&
                pressedTarget->row < kFermentationUiListVisibleRows) {
                pressedRect = device_platform::DisplayRect{
                    kContentRowLeft,
                    static_cast<std::uint16_t>(kContentRowTop +
                                               pressedTarget->row *
                                                   kContentRowHeight),
                    kSummaryRowWidth, kContentRowHeight};
            } else if (pressedTarget->column == 1U && pressedTarget->row < 2U) {
                pressedRect = device_platform::DisplayRect{
                    kSummaryButtonLeft,
                    static_cast<std::uint16_t>(kContentRowTop +
                                               pressedTarget->row *
                                                   kSummaryButtonHeight),
                    kSummaryButtonWidth, kSummaryButtonHeight};
            }
        } else if (screen.workspace.page == FermentationUiPage::ProgramEdit) {
            if (pressedTarget->column == 0U &&
                pressedTarget->row < kFermentationUiListVisibleRows) {
                pressedRect = device_platform::DisplayRect{
                    kContentRowLeft,
                    static_cast<std::uint16_t>(kContentRowTop +
                                               pressedTarget->row *
                                                   kContentRowHeight),
                    kSummaryRowWidth, kContentRowHeight};
            } else if (pressedTarget->column == 1U && pressedTarget->row < 2U) {
                pressedRect = device_platform::DisplayRect{
                    kSummaryButtonLeft,
                    static_cast<std::uint16_t>(kContentRowTop +
                                               pressedTarget->row *
                                                   kSummaryButtonHeight),
                    kSummaryButtonWidth, kSummaryButtonHeight};
            }
        } else if (((screen.workspace.page == FermentationUiPage::TextEdit &&
                     pressedTarget->row < kFermentationUiKeyboardRows) ||
                    (screen.workspace.page == FermentationUiPage::Pin &&
                     pressedTarget->row < kFermentationUiPinPadRows)) &&
                   pressedTarget->column < kFermentationUiKeyboardColumns) {
            pressedRect = device_platform::DisplayRect{
                static_cast<std::uint16_t>(
                    kKeyboardLeft + pressedTarget->column * kKeyboardPitchX),
                static_cast<std::uint16_t>(kKeyboardTop + pressedTarget->row *
                                                              kKeyboardPitchY),
                kKeyboardPitchX, kKeyboardPitchY};
        } else if (screen.workspace.page == FermentationUiPage::ValueEdit &&
                   pressedTarget->row < kFermentationUiKeypadRows &&
                   pressedTarget->column < kFermentationUiKeypadColumns) {
            pressedRect = device_platform::DisplayRect{
                static_cast<std::uint16_t>(kKeypadLeft + pressedTarget->column *
                                                             kKeypadPitchX),
                static_cast<std::uint16_t>(kKeypadTop +
                                           pressedTarget->row * kKeypadPitchY),
                kKeypadCellWidth, kKeypadTouchHeight};
        }
        if (pressedRect.has_value()) {
            commands.push_back({ScreenDrawKind::PressFeedback,
                                *pressedRect,
                                device_platform::ThemeToken::SecondaryAction,
                                device_platform::ThemeToken::PrimaryAction,
                                {},
                                {}});
        }
    }
    if (pressedTarget.has_value() &&
        pressedTarget->kind ==
            device_platform::DeviceUiTargetKind::BottomSlot &&
        pressedTarget->slotIndex < screen.workspace.bottomSlots.size()) {
        const auto left =
            static_cast<std::uint16_t>(pressedTarget->slotIndex * 80U);
        commands.push_back({ScreenDrawKind::PressFeedback,
                            {left, kControlTop, 80U, kControlHeight},
                            device_platform::ThemeToken::SecondaryAction,
                            device_platform::ThemeToken::PrimaryAction,
                            {},
                            {}});
    }
    return screen;
}

std::uint64_t localeFingerprint(
    const device_platform::LocaleId& locale) noexcept {
    constexpr std::uint64_t kOffset = 14695981039346656037ULL;
    constexpr std::uint64_t kPrime = 1099511628211ULL;
    auto hash = kOffset;
    for (const auto character : locale.value()) {
        hash ^= static_cast<unsigned char>(character);
        hash *= kPrime;
    }
    return hash;
}

namespace {

void fillTemperatureRenderKey(ScreenRenderKey& key,
                              const FermentationUiSnapshot& snapshot,
                              std::size_t first) noexcept {
    if (key.page == FermentationUiPage::Diagnostics) {
        const auto diagnosticRows =
            kFermentationUiDiagnosticsRowCount +
            snapshot.status.presentation.presentedControlFaultCount();
        first = std::min(first, diagnosticRows - 1U);
        const auto count =
            visibleRowCount(kFermentationUiDiagnosticsRowCount, first);
        for (std::size_t index = 0U; index < count; ++index) {
            if (first + index < kFirstDiagnosticSensorRow) continue;
            const auto sensor = diagnosticSensorRow(snapshot, first + index);
            auto& row = key.temperatureRows[index];
            row.role = sensor.role;
            row.qualityTextId = sensor.qualityTextId();
            row.qualityTone = sensor.tone();
            if (sensor.showsAge) {
                row.values = sensor.age();
            } else {
                const auto values = sensor.values();
                static_assert(sizeof(values) == sizeof(row.values));
                auto out = row.values.begin();
                for (const auto& value : values) {
                    out = std::copy(value.begin(), value.end(), out);
                }
            }
        }
        return;
    }
    if (key.page == FermentationUiPage::Home) {
        // Fixed layout (no pager): cabinet tile, product tile and the cooling
        // warning line. A cooling value alone is not visible on Home.
        static_assert(kFermentationUiListVisibleRows >= 3U,
                      "Home needs three render key rows");
        const HomeSensorProjection projections[] = {
            homeTileProjection(snapshot,
                               FermentationTemperatureRole::CabinetAir),
            homeTileProjection(snapshot, FermentationTemperatureRole::Product),
            homeCoolingWarningProjection(snapshot)};
        for (std::size_t index = 0U; index < std::size(projections); ++index) {
            auto& row = key.temperatureRows[index];
            row.values = projections[index].value;
            row.qualityTextId = projections[index].qualityTextId;
            row.qualityTone = projections[index].tone;
        }
        return;
    }
    if (key.page != FermentationUiPage::Technical) return;

    const auto count = visibleRowCount(snapshot.temperatures.size(), first);
    // Technical displays the full item count and derives its slot enablement
    // from that count.
    key.temperatureCount = snapshot.temperatures.size();
    for (std::size_t index = 0U; index < count; ++index) {
        const auto& view = snapshot.temperatures[first + index];
        auto& row = key.temperatureRows[index];
        row.values = formatCelsius(view.valueCelsius);
        row.role = view.role;
        row.qualityTextId = temperatureQualityTextId(view);
        row.qualityTone = temperatureStatusTone(view);
    }
}

}  // namespace

ScreenRenderKey makeScreenRenderKey(
    const FermentationUiSnapshot& snapshot,
    const FermentationTouchWorkspace& workspace,
    const device_platform::LocaleId& locale,
    std::optional<device_platform::DeviceUiTarget> pressedTarget,
    const FermentationUiPresentationCache& presentation,
    device_platform::DeviceUiNetworkStatus networkStatus,
    std::optional<std::int64_t> trustedUtc,
    std::uint64_t accessPointRevision) noexcept {
    ScreenRenderKey key;
    key.refreshRevision = snapshot.refreshRevision;
    key.workspaceRevision = workspace.renderRevision();
    key.page = workspace.page();
    if (key.page == FermentationUiPage::Status) {
        key.controlFaultAckTargets =
            snapshot.status.presentation.controlFaultAckTargets();
    }
    key.catalogRevision = presentation.adoptedProgramCatalogRevision();
    key.localeFingerprint = localeFingerprint(locale);
    if (pressedTarget.has_value()) {
        key.hasPressedTarget = true;
        key.pressedKind = pressedTarget->kind;
        key.pressedSlotIndex = pressedTarget->slotIndex;
        key.pressedRow = pressedTarget->row;
        key.pressedColumn = pressedTarget->column;
    }
    key.networkStatus = networkStatus;
    if (trustedUtc.has_value()) {
        key.utcMinute = *trustedUtc / 60;
    }
    // The visible clock is the local time derived from UTC and the prepared
    // zone rule, so the rule is part of the visible inputs.
    key.timeZoneDst =
        static_cast<std::uint8_t>(presentation.timeZoneRule().dst);
    key.timeZoneOffsetMinutes =
        presentation.timeZoneRule().standardOffsetMinutes;
    key.accessPointRevision = accessPointRevision;
    if (key.page == FermentationUiPage::SensorList ||
        key.page == FermentationUiPage::SensorEdit ||
        key.page == FermentationUiPage::SensorPreview) {
        // FNV-1a over what the sensor pages show of the live measurement path:
        // per role the quality state, the basis and the used identity.
        std::uint64_t hash = 14695981039346656037ULL;
        const auto mix = [&hash](std::uint64_t value) noexcept {
            hash ^= value;
            hash *= 1099511628211ULL;
        };
        for (const auto& view : snapshot.temperatures) {
            mix(static_cast<std::uint64_t>(view.role));
            mix(static_cast<std::uint64_t>(view.quality.quality));
            mix(static_cast<std::uint64_t>(view.basis));
            mix(view.quality.identity.has_value()
                    ? view.quality.identity->value()
                    : 0U);
        }
        key.sensorFingerprint = hash;
    }
    fillTemperatureRenderKey(key, snapshot, workspace.pagerIndex());
    return key;
}

std::optional<device_platform::DeviceUiTarget> targetAt(
    const RepresentativeScreen& screen, std::uint16_t x,
    std::uint16_t y) noexcept {
    if (x >= screen.kWidth) return std::nullopt;
    if (x >= kHeaderLanguageHitRect.left &&
        x < kHeaderLanguageHitRect.left + kHeaderLanguageHitRect.width &&
        y >= kHeaderLanguageHitRect.top &&
        y < kHeaderLanguageHitRect.top + kHeaderLanguageHitRect.height) {
        return device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::HeaderLanguage, 0U};
    }
    if (x >= kHeaderNetworkRect.left &&
        x < kHeaderNetworkRect.left + kHeaderNetworkRect.width &&
        y >= kHeaderNetworkRect.top &&
        y < kHeaderNetworkRect.top + kHeaderNetworkRect.height) {
        return device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::HeaderNetwork, 0U};
    }
    if (x >= kHeaderClockHitRect.left &&
        x < kHeaderClockHitRect.left + kHeaderClockHitRect.width &&
        y >= kHeaderClockHitRect.top &&
        y < kHeaderClockHitRect.top + kHeaderClockHitRect.height) {
        return device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::HeaderClock, 0U};
    }
    if (screen.workspace.page != FermentationUiPage::ValueEdit &&
        screen.workspace.programSummary.has_value() && x >= kContentRowLeft &&
        y >= kContentRowTop &&
        y < kContentRowTop +
                kFermentationUiListVisibleRows * kContentRowHeight) {
        const auto& summary = *screen.workspace.programSummary;
        if (x < kContentRowLeft + kSummaryRowWidth) {
            const auto row = static_cast<std::uint8_t>((y - kContentRowTop) /
                                                       kContentRowHeight);
            if (row >= summary.rowOffset &&
                screen.workspace.pager.currentIndex +
                        static_cast<std::size_t>(row - summary.rowOffset) <
                    summary.fieldCount) {
                return device_platform::DeviceUiTarget{
                    device_platform::DeviceUiTargetKind::ContentCell, 0U, row,
                    0U};
            }
            return std::nullopt;
        }
        if (summary.pagerButtons && x >= kSummaryButtonLeft &&
            x < kSummaryButtonLeft + kSummaryButtonWidth) {
            return device_platform::DeviceUiTarget{
                device_platform::DeviceUiTargetKind::ContentCell, 0U,
                static_cast<std::uint8_t>((y - kContentRowTop) /
                                          kSummaryButtonHeight),
                1U};
        }
        return std::nullopt;
    }
    if (screen.workspace.page == FermentationUiPage::ProgramEdit &&
        screen.workspace.programEdit.has_value() && x >= kContentRowLeft &&
        y >= kContentRowTop &&
        y < kContentRowTop +
                kFermentationUiListVisibleRows * kContentRowHeight) {
        const auto& edit = *screen.workspace.programEdit;
        if (x < kContentRowLeft + kSummaryRowWidth) {
            const auto row = static_cast<std::uint8_t>((y - kContentRowTop) /
                                                       kContentRowHeight);
            if (screen.workspace.pager.currentIndex + row < edit.rowCount) {
                return device_platform::DeviceUiTarget{
                    device_platform::DeviceUiTargetKind::ContentCell, 0U, row,
                    0U};
            }
            return std::nullopt;
        }
        if (edit.rowCount > kFermentationUiListVisibleRows &&
            x >= kSummaryButtonLeft &&
            x < kSummaryButtonLeft + kSummaryButtonWidth) {
            return device_platform::DeviceUiTarget{
                device_platform::DeviceUiTargetKind::ContentCell, 0U,
                static_cast<std::uint8_t>((y - kContentRowTop) /
                                          kSummaryButtonHeight),
                1U};
        }
        return std::nullopt;
    }
    if (screen.workspace.page == FermentationUiPage::Pin &&
        x >= kKeyboardLeft &&
        x < kKeyboardLeft + kFermentationUiKeyboardColumns * kKeyboardPitchX &&
        y >= kKeyboardTop &&
        y < kKeyboardTop + kFermentationUiPinPadRows * kKeyboardPitchY) {
        // Same pitch as the keyboard: whole 34 px rows, 30 px columns.
        return device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::ContentCell, 0U,
            static_cast<std::uint8_t>((y - kKeyboardTop) / kKeyboardPitchY),
            static_cast<std::uint8_t>((x - kKeyboardLeft) / kKeyboardPitchX)};
    }
    if (screen.workspace.page == FermentationUiPage::TextEdit &&
        x >= kKeyboardLeft &&
        x < kKeyboardLeft + kFermentationUiKeyboardColumns * kKeyboardPitchX &&
        y >= kKeyboardTop &&
        y < kKeyboardTop + kFermentationUiKeyboardRows * kKeyboardPitchY) {
        // Every key row is active over its whole 34 px height, every column
        // over its 30 px pitch.
        return device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::ContentCell, 0U,
            static_cast<std::uint8_t>((y - kKeyboardTop) / kKeyboardPitchY),
            static_cast<std::uint8_t>((x - kKeyboardLeft) / kKeyboardPitchX)};
    }
    if (screen.workspace.page == FermentationUiPage::ValueEdit &&
        x >= kKeypadLeft && y >= kKeypadTop &&
        y < kKeypadTop + kFermentationUiKeypadRows * kKeypadPitchY) {
        const auto column =
            static_cast<std::uint8_t>((x - kKeypadLeft) / kKeypadPitchX);
        const auto row =
            static_cast<std::uint8_t>((y - kKeypadTop) / kKeypadPitchY);
        // Every row is 34 px high and active over its whole height; the
        // 4 px gap between columns is no target.
        if (column < kFermentationUiKeypadColumns &&
            (x - kKeypadLeft) % kKeypadPitchX < kKeypadCellWidth) {
            return device_platform::DeviceUiTarget{
                device_platform::DeviceUiTargetKind::ContentCell, 0U, row,
                column};
        }
        return std::nullopt;
    }
    // Visible program rows only: row r is entry currentIndex + r, so the hit
    // zone follows exactly what the renderer draws.
    if (isContentListPage(screen.workspace.page) &&
        screen.workspace.pager.itemCount > 0U &&
        screen.workspace.pager.currentIndex <
            screen.workspace.pager.itemCount &&
        x >= kContentRowLeft && x < kContentRowLeft + kContentRowWidth &&
        y >= kContentRowTop &&
        y < kContentRowTop +
                kFermentationUiListVisibleRows * kContentRowHeight) {
        const auto row =
            static_cast<std::uint8_t>((y - kContentRowTop) / kContentRowHeight);
        const auto visible =
            std::min<std::size_t>(screen.workspace.pager.itemCount -
                                      screen.workspace.pager.currentIndex,
                                  kFermentationUiListVisibleRows);
        if (row < visible) {
            return device_platform::DeviceUiTarget{
                device_platform::DeviceUiTargetKind::ContentCell, 0U, row, 0U};
        }
        return std::nullopt;
    }
    if (screen.workspace.page == FermentationUiPage::Status) {
        for (std::uint8_t row = 0; row < kPresentedControlFaults.size();
             ++row) {
            const auto rect = faultAckRect(row);
            if (screen.workspace.controlFaultAckTargets[row] != 0U &&
                x >= rect.left && x < rect.left + rect.width && y >= rect.top &&
                y < rect.top + rect.height) {
                return device_platform::DeviceUiTarget{
                    device_platform::DeviceUiTargetKind::ContentCell, 0U, row,
                    0U};
            }
        }
    }
    if (y < kControlTop || y >= kControlTop + kControlHeight) {
        return std::nullopt;
    }
    const auto index = static_cast<std::uint8_t>(x / 80U);
    if (index >= 4U || !screen.workspace.bottomSlots[index].visible()) {
        return std::nullopt;
    }
    return device_platform::DeviceUiTarget{
        device_platform::DeviceUiTargetKind::BottomSlot, index};
}

FermentationUiWorkspacePress routePress(FermentationTouchWorkspace& workspace,
                                        const FermentationUiSnapshot& snapshot,
                                        const RepresentativeScreen& screen,
                                        std::uint16_t x, std::uint16_t y,
                                        const ProgramCatalog* catalog) {
    const auto target = targetAt(screen, x, y);
    if (!target.has_value()) return {};
    return workspace.press(snapshot, target.value(), catalog);
}

}  // namespace fermentation::main_ui
