#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "device_ui_hardware_ports.hpp"
#include "device_ui_interaction.hpp"
#include "device_ui_shell.hpp"
#include "device_ui_theme.hpp"
#include "device_ui_text.hpp"
#include "network_lifecycle.hpp"
#include "fermentation_touch_workspace.hpp"
#include "fermentation_ui_presentation_cache.hpp"
#include "fermentation_ui_text.hpp"

namespace fermentation::main_ui {

inline constexpr char kLogoAssetPath[] =
    "assets/branding/manuengineer/ManuEngineer.svg";

// UTF-8 form of LVGL's LV_SYMBOL_WARNING, prefixed to every Home warning line.
// Kept here because this model renderer is LVGL-free; the LVGL renderer
// asserts that it matches the macro.
inline constexpr char kWarningSymbol[] = "\xEF\x81\xB1";

enum class ScreenDrawKind : std::uint8_t {
    Fill,
    Text,
    NetworkStatusIcon,
    QrCode,
    Logo,
    PressFeedback,
    // Label of a bottom slot. The LVGL renderer fits its font and vertical
    // inset to the text; kind, rectangle and wrapping stay the widget shape.
    SlotLabel,
    // Fixed text whose rectangle is too narrow for the default font in some
    // locale (#222, E7). The LVGL renderer applies the slot label rule to the
    // command rectangle: the default font if every word fits and the text
    // fits the rectangle height, else Montserrat 12; top aligned.
    FittedText,
};

struct ScreenDrawCommand {
    ScreenDrawKind kind{ScreenDrawKind::Fill};
    device_platform::DisplayRect rect;
    device_platform::ThemeToken token{device_platform::ThemeToken::Canvas};
    device_platform::ThemeToken backgroundToken{
        device_platform::ThemeToken::Canvas};
    std::string text;
    std::string assetPath;
    bool wrapText{false};
};

// The command layout (and with it the RAM gate threshold below) has no room
// for further fields: kind, rectangle, two tokens, two strings and one flag.
static_assert(sizeof(ScreenDrawCommand) ==
                  (12U + alignof(std::string) - 1U) / alignof(std::string) *
                          alignof(std::string) +
                      2U * sizeof(std::string) + alignof(std::string),
              "ScreenDrawCommand grew; review the UI RAM gate");

// Text area of a bottom slot label inside its 80 x 40 px slot.
inline constexpr std::uint16_t kSlotLabelInset = 2U;
inline constexpr std::uint16_t kSlotLabelTop = 203U;
inline constexpr std::uint16_t kSlotLabelWidth = 76U;
inline constexpr std::uint16_t kSlotLabelHeight = 34U;

// Conservative structural bound: header/title (8), page extras (3),
// largest grid (40 fill/label pairs), dialog (4), bottom slots (8), feedback
// (1). Bounds only this vector, never the strings, LVGL or the entire UI step.
inline constexpr std::size_t kMaximumDrawCommands =
    8U + 3U +
    2U * kFermentationUiKeyboardRows * kFermentationUiKeyboardColumns + 4U +
    8U + 1U;
inline constexpr std::size_t kMaximumDrawCommandBlockBytes =
    kMaximumDrawCommands * sizeof(ScreenDrawCommand);

// PROVISIONAL_PENDING_G1: Owner-approved software threshold derived only from
// the vector bound. G1 must measure render/touch demand, including paths this
// gate skips under load, then determine max(vector bound, measured demand) * 2.
// Neither this bound nor the margin guarantees subsequent allocations.
inline constexpr std::size_t kUiMinimumLargestBlockBytes =
    2U * kMaximumDrawCommandBlockBytes;
inline constexpr std::size_t kUiLargestBlockResumeMarginBytes =
    kMaximumDrawCommandBlockBytes / 2U;

struct RepresentativeScreen {
    static constexpr std::uint16_t kWidth = 320U;
    static constexpr std::uint16_t kHeight = 240U;
    // R1 uses LVGL's Montserrat 14 default font (16 px line height). The
    // extra two pixels keep glyphs clear of the label clip boundary.
    static constexpr std::uint16_t kTextLineHeight = 18U;

    device_platform::LocaleId locale{"en"};
    device_platform::DeviceShellHeader header{
        device_platform::BrandingId{"manuengineer"},
        device_platform::LocaleId{"en"},
        device_platform::DeviceUiNetworkStatus::Unavailable,
        {}};
    device_platform::ThemeDescriptor theme{
        device_platform::ThemeId{"manuengineer-dark"}, {}};
    std::string clockText{"--:--"};
    std::string logoAssetPath{"assets/branding/manuengineer/ManuEngineer.svg"};
    std::uint64_t localNetworkInfoFingerprint{0U};
    FermentationUiWorkspaceView workspace;
    std::optional<device_platform::UiRefreshRevision> refreshRevision;
    std::optional<device_platform::DeviceUiTarget> pressedTarget;
    std::vector<ScreenDrawCommand> commands;
};

[[nodiscard]] std::uint16_t themeColor565(
    device_platform::ThemeToken token) noexcept;

// Standard WLAN QR payload for locally joining the active protected SoftAP.
// This renderer-only projection has no URL/IP input and is never added to the
// general application UI snapshot.
[[nodiscard]] std::optional<std::string> makeSoftApWifiQrPayload(
    const device_platform::NetworkAccessPointInfo& accessPoint);

// pressedTarget reflects only the existing #26 interaction result
// (DeviceUiInteractionResult::visiblePressFeedback) for the currently held
// touch contact, supplied by the caller. It is not a second renderer-owned
// press state: with no touch held (the default and, until persisted touch
// calibration is available, the only reachable production value), no
// PressFeedback command is drawn.
[[nodiscard]] RepresentativeScreen makeRepresentativeScreen(
    const FermentationUiSnapshot& snapshot,
    FermentationTouchWorkspace& workspace,
    const std::vector<device_platform::TextPackManifest>& textPacks,
    const device_platform::LocaleId& locale,
    std::optional<device_platform::DeviceUiTarget> pressedTarget = std::nullopt,
    const ProgramCatalog* catalog = nullptr,
    device_platform::DeviceUiNetworkStatus networkStatus =
        device_platform::DeviceUiNetworkStatus::Unavailable,
    device_platform::ClockViewInput clock = {},
    const std::optional<device_platform::NetworkAccessPointInfo>&
        networkAccessPointInfo = std::nullopt);

// Allocation-free identity of every visible input of render(), formed
// BEFORE any screen model is built: if it equals the key of the last
// successful render nothing visible changed and no model is built. Forming,
// storing and comparing it never allocates. It must be a superset of the
// visible inputs:
//  - application state: snapshot.refreshRevision (published by the tracker
//    from the non-temperature snapshot fields);
//  - visible sensor fields at the same resolution as the rendered text;
//  - local workspace state (page, pager, dialog, selections, bottom slots):
//    FermentationTouchWorkspace::renderRevision(), bumped by every mutator,
//    plus the current page;
//  - program catalog: the revision adopted by the presentation cache, absent
//    while no valid copy exists (HeaderNetwork, unavailable fill);
//  - locale: hash of the locale actually used for drawing;
//  - pressed target (kind, slot, row and column), network status, trusted UTC
//  at display
//    resolution (the clock text is the local HH:MM, minute granularity; the
//    prepared zone rule that derives it is part of the key) and the
//    network lifecycle's access-point change revision (only on HeaderNetwork;
//    it changes exactly when SSID, password or IPv4 address change or the
//    data is set or cleared, and is read without copying the secrets).
struct TemperatureRowRenderKey {
    // One normal/age value or three diagnostic value fields of eight bytes.
    std::array<char, 24> values{};
    std::string_view qualityTextId;
    FermentationTemperatureRole role{};
    device_platform::ThemeToken qualityTone{};

    bool operator==(const TemperatureRowRenderKey& other) const noexcept {
        return values == other.values && qualityTextId == other.qualityTextId &&
               role == other.role && qualityTone == other.qualityTone;
    }
};

struct ScreenRenderKey {
    std::optional<device_platform::UiRefreshRevision> refreshRevision;
    std::uint32_t workspaceRevision{0U};
    FermentationUiPage page{FermentationUiPage::Home};
    std::optional<ProgramCatalogRevision> catalogRevision;
    std::uint64_t localeFingerprint{0U};
    bool hasPressedTarget{false};
    device_platform::DeviceUiTargetKind pressedKind{
        device_platform::DeviceUiTargetKind::None};
    std::uint8_t pressedSlotIndex{0U};
    std::uint8_t pressedRow{0U};
    std::uint8_t pressedColumn{0U};
    device_platform::DeviceUiNetworkStatus networkStatus{
        device_platform::DeviceUiNetworkStatus::Unavailable};
    std::optional<std::int64_t> utcMinute;
    std::uint8_t timeZoneDst{0U};
    std::int16_t timeZoneOffsetMinutes{0};
    std::uint64_t accessPointRevision{0U};
    std::size_t temperatureCount{0U};
    // Sensor pages (#28): the visible per-role identity and quality, which the
    // refresh revision (non-temperature fields) does not cover.
    std::uint64_t sensorFingerprint{0U};
    ControlFaultEpisodes controlFaultAckTargets{};
    std::array<TemperatureRowRenderKey, kFermentationUiListVisibleRows>
        temperatureRows{};

    friend bool operator==(const ScreenRenderKey& left,
                           const ScreenRenderKey& right) noexcept {
        return left.refreshRevision == right.refreshRevision &&
               left.workspaceRevision == right.workspaceRevision &&
               left.page == right.page &&
               left.catalogRevision == right.catalogRevision &&
               left.localeFingerprint == right.localeFingerprint &&
               left.hasPressedTarget == right.hasPressedTarget &&
               left.pressedKind == right.pressedKind &&
               left.pressedSlotIndex == right.pressedSlotIndex &&
               left.pressedRow == right.pressedRow &&
               left.pressedColumn == right.pressedColumn &&
               left.networkStatus == right.networkStatus &&
               left.utcMinute == right.utcMinute &&
               left.timeZoneDst == right.timeZoneDst &&
               left.timeZoneOffsetMinutes == right.timeZoneOffsetMinutes &&
               left.accessPointRevision == right.accessPointRevision &&
               left.controlFaultAckTargets == right.controlFaultAckTargets &&
               left.temperatureCount == right.temperatureCount &&
               left.sensorFingerprint == right.sensorFingerprint &&
               left.temperatureRows == right.temperatureRows;
    }
    friend bool operator!=(const ScreenRenderKey& left,
                           const ScreenRenderKey& right) noexcept {
        return !(left == right);
    }
};

[[nodiscard]] std::uint64_t localeFingerprint(
    const device_platform::LocaleId& locale) noexcept;

[[nodiscard]] ScreenRenderKey makeScreenRenderKey(
    const FermentationUiSnapshot& snapshot,
    const FermentationTouchWorkspace& workspace,
    const device_platform::LocaleId& locale,
    std::optional<device_platform::DeviceUiTarget> pressedTarget,
    const FermentationUiPresentationCache& presentation,
    device_platform::DeviceUiNetworkStatus networkStatus,
    std::optional<std::int64_t> trustedUtc,
    std::uint64_t accessPointRevision) noexcept;

[[nodiscard]] std::optional<device_platform::DeviceUiTarget> targetAt(
    const RepresentativeScreen& screen, std::uint16_t x,
    std::uint16_t y) noexcept;

[[nodiscard]] FermentationUiWorkspacePress routePress(
    FermentationTouchWorkspace& workspace,
    const FermentationUiSnapshot& snapshot, const RepresentativeScreen& screen,
    std::uint16_t x, std::uint16_t y, const ProgramCatalog* catalog = nullptr);

}  // namespace fermentation::main_ui
