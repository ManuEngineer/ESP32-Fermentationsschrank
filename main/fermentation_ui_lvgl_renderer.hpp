#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "device_ui_text.hpp"
#include "esp_idf_display_touch_adapter.hpp"
#include "fermentation_ui_models.hpp"
#include "fermentation_ui_renderer.hpp"
#include "time_source.hpp"
#include "touch_calibration.hpp"

namespace fermentation::main_ui {

[[nodiscard]] std::unique_ptr<class ProductiveLvglRenderer>
makeProductiveUiRenderer(
    device_platform_esp_idf::EspIdfDisplayTouchConfig config,
    const device_platform::ITimeSource& timeSource);

// The only concrete renderer lifecycle in R1. It owns the LVGL projection and
// the selected ESP-IDF display/touch adapter, while the application continues
// to own snapshots, workspace state and typed command contracts.
class ProductiveLvglRenderer final {
   public:
    explicit ProductiveLvglRenderer(
        device_platform_esp_idf::EspIdfDisplayTouchConfig config,
        const device_platform::ITimeSource& timeSource);
    ~ProductiveLvglRenderer();

    ProductiveLvglRenderer(const ProductiveLvglRenderer&) = delete;
    ProductiveLvglRenderer& operator=(const ProductiveLvglRenderer&) = delete;
    ProductiveLvglRenderer(ProductiveLvglRenderer&&) = delete;
    ProductiveLvglRenderer& operator=(ProductiveLvglRenderer&&) = delete;

    [[nodiscard]] bool initialize();
    // Sets or clears the active calibration model the touch input callback
    // uses. Passing std::nullopt (the default until this is called) keeps
    // the touch path fail-closed. The caller is responsible for the load/
    // classify decision (device_platform::TouchCalibrationStore) and for
    // only ever passing a model from a TouchCalibrationLoadStatus::Available
    // result; this renderer never loads, classifies or invents one itself.
    //
    // Serialized against the LVGL touch input callback (which runs on the
    // separate LVGL task esp_lvgl_port owns) via the existing
    // lvgl_port_lock()/unlock(); this method never introduces a second,
    // renderer-owned threading primitive. Before the LVGL task exists
    // (initialize() not yet called), the update applies directly.
    void setTouchCalibration(
        std::optional<device_platform::TouchCalibrationModel> activeModel);

    struct TouchPoint {
        std::uint16_t x{0U};
        std::uint16_t y{0U};
    };

    // The renderer-owned raw-touch-to-display-coordinate state a caller
    // needs to drive the existing #26 target/interaction path itself; see
    // fermentation_ui_renderer.hpp's targetAt()/routePress(). This renderer
    // never calls those itself - it only reports calibrated touch state, so
    // FermentationTouchWorkspace is read/mutated exclusively from the
    // caller's own task, never from the LVGL task.
    struct TouchPollResult {
        // The current held state, for deriving render()'s pressedTarget
        // (so visible press feedback clears again on release).
        bool contactHeld{false};
        // Set iff contactHeld; the calibrated, display-bounds-clamped
        // coordinate of the current contact.
        std::optional<TouchPoint> point;
        // True exactly once per new press (a release-to-held transition);
        // consumed by this call. A caller uses this to call routePress()
        // exactly once per press, not on every tick a contact is held.
        bool freshPressEdge{false};
        // Only real raw samples under an available calibration publish
        // evidence. Default/lock-timeout/error results carry no release
        // evidence.
        bool physicalRelease{false};
        std::optional<std::uint64_t> sampledAtMillis;
    };

    // Reads and consumes the touch state the LVGL callback observed since
    // the last call. Serialized against that callback the same way as
    // setTouchCalibration(); on a lock timeout, returns a default
    // (no-event) result rather than fabricating a release, so a real held
    // press is never silently dropped by a transient lock contention.
    [[nodiscard]] TouchPollResult pollTouch();

    [[nodiscard]] bool render(
        const FermentationUiSnapshot& snapshot,
        FermentationTouchWorkspace& workspace,
        const std::vector<device_platform::TextPackManifest>& textPacks,
        const device_platform::LocaleId& locale,
        std::optional<device_platform::DeviceUiTarget> pressedTarget =
            std::nullopt,
        const ProgramCatalog* catalog = nullptr,
        device_platform::DeviceUiNetworkStatus networkStatus =
            device_platform::DeviceUiNetworkStatus::Unavailable,
        device_platform::ClockViewInput clock = {},
        const std::optional<device_platform::NetworkAccessPointInfo>&
            networkAccessPointInfo = std::nullopt);
    [[nodiscard]] bool initialized() const noexcept;
#ifdef APP_R1_CONTROL_TRIAL
    void logRenderMeasurements(const char* point) const;
#endif

    // Reine Diagnose (R1-RAM-Baseline, Plan S2): Belegung des eingebauten
    // LVGL-Speicherpools. nullopt, wenn LVGL nicht initialisiert ist, der
    // eingebaute LVGL-Allocator nicht aktiv ist oder der LVGL-Lock nicht
    // innerhalb einer kurzen Frist erhalten wird. Aendert keinen Zustand.
    struct LvglPoolStats {
        std::uint32_t totalBytes{0U};
        std::uint32_t freeBytes{0U};
        std::uint32_t largestFreeBytes{0U};
        std::uint32_t maxUsedBytes{0U};
        std::uint8_t usedPercent{0U};
        std::uint8_t fragmentationPercent{0U};
    };
    [[nodiscard]] std::optional<LvglPoolStats> lvglPoolStats() const;

   private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace fermentation::main_ui
