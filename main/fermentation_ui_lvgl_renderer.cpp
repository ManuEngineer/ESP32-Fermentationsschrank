#include "fermentation_ui_lvgl_renderer.hpp"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

#include "esp_idf_display_touch_adapter_private.hpp"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "generated/manuengineer_logo_168x24.h"
#include "lvgl.h"
#include "psa/crypto.h"
#include "touch_calibration.hpp"

#if !LV_FONT_MONTSERRAT_12
#error "Bottom slot labels need CONFIG_LV_FONT_MONTSERRAT_12 (#222)"
#endif

#ifdef APP_R1_CONTROL_TRIAL
#include "esp_timer.h"
#include "fermentation_ui_press_dispatcher.hpp"
#endif

namespace fermentation::main_ui {
namespace {

lv_color_t color565ToLv(std::uint16_t color) {
    const auto red = static_cast<std::uint8_t>((color >> 11U) & 0x1FU);
    const auto green = static_cast<std::uint8_t>((color >> 5U) & 0x3FU);
    const auto blue = static_cast<std::uint8_t>(color & 0x1FU);
    return lv_color_make(static_cast<std::uint8_t>((red * 255U) / 31U),
                         static_cast<std::uint8_t>((green * 255U) / 63U),
                         static_cast<std::uint8_t>((blue * 255U) / 31U));
}

using device_platform::DisplayRect;
using device_platform::ThemeToken;

// The trial reports cumulative operation counts and a bounded sample of
// recent render durations through the existing periodic resource log.
class RenderMeasurements {
   public:
    enum Event {
        Rebuild,
        Created,
        Deleted,
        Text,
        Color,
        Qr,
        Feedback,
        RootInvalidation,
        EventCount
    };

    void count([[maybe_unused]] Event event,
               [[maybe_unused]] std::uint32_t amount = 1U) noexcept {
#ifdef APP_R1_CONTROL_TRIAL
        counts_[event] += amount;
        mutations_ += amount;
#endif
    }

#ifdef APP_R1_CONTROL_TRIAL
    void beginProjection() noexcept {
        ++projections_;
        startedUs_ = esp_timer_get_time();
        before_ = mutations_;
    }

    void endProjection() noexcept {
        const auto elapsed = esp_timer_get_time() - startedUs_;
        durations_[samples_ % durations_.size()] =
            static_cast<std::uint32_t>(elapsed);
        ++samples_;
        if (before_ == mutations_) ++withoutMutation_;
    }

    void log(const char* point) {
        auto sorted = durations_;
        const auto size = std::min<std::size_t>(samples_, sorted.size());
        std::sort(sorted.begin(), sorted.begin() + size);
        const auto percentile = [&](std::size_t percent) -> std::uint32_t {
            return size == 0U ? 0U : sorted[(size * percent + 99U) / 100U - 1U];
        };
        ESP_LOGI("issue31_ui",
                 "ui_render: point=%s projections=%" PRIu32
                 " widget_rebuilds=%" PRIu32 " root_invalidations=%" PRIu32
                 " created=%" PRIu32 " deleted=%" PRIu32 " text=%" PRIu32
                 " color=%" PRIu32 " qr=%" PRIu32 " feedback=%" PRIu32
                 " without_mutation=%" PRIu32 " samples=%zu median_us=%" PRIu32
                 " p95_us=%" PRIu32,
                 point, projections_, counts_[Rebuild],
                 counts_[RootInvalidation], counts_[Created], counts_[Deleted],
                 counts_[Text], counts_[Color], counts_[Qr], counts_[Feedback],
                 withoutMutation_, size, percentile(50), percentile(95));
        samples_ = 0;
    }

   private:
    std::array<std::uint32_t, EventCount> counts_{};
    std::array<std::uint32_t, 64> durations_{};
    std::uint32_t projections_{0};
    std::uint32_t samples_{0};
    std::uint32_t mutations_{0};
    std::uint32_t before_{0};
    std::uint32_t withoutMutation_{0};
    std::int64_t startedUs_{0};
#endif
};

static_assert(std::string_view{LV_SYMBOL_WARNING} == kWarningSymbol,
              "Home warning symbol differs from LVGL's");

struct WidgetShape {
    DisplayRect rect;
    ScreenDrawKind kind;
    bool wrap;

    bool matches(const ScreenDrawCommand& command) const noexcept {
        return kind == command.kind && wrap == command.wrapText &&
               rect.left == command.rect.left && rect.top == command.rect.top &&
               rect.width == command.rect.width &&
               rect.height == command.rect.height;
    }
};
static_assert(sizeof(WidgetShape) == 10U,
              "one widget shape per draw command stays 10 bytes");

const lv_obj_class_t* widgetClass(ScreenDrawKind kind) noexcept {
    switch (kind) {
        case ScreenDrawKind::Fill:
        case ScreenDrawKind::PressFeedback:
            return &lv_obj_class;
        case ScreenDrawKind::Text:
        case ScreenDrawKind::NetworkStatusIcon:
        case ScreenDrawKind::SlotLabel:
        case ScreenDrawKind::FittedText:
            return &lv_label_class;
        case ScreenDrawKind::Logo:
            return &lv_image_class;
        case ScreenDrawKind::QrCode:
            return &lv_qrcode_class;
    }
    return nullptr;
}

bool updateColor(lv_obj_t* object, lv_style_prop_t property, ThemeToken token,
                 RenderMeasurements* measurements = nullptr) {
    lv_style_value_t desired{};
    desired.color = color565ToLv(themeColor565(token));
    lv_style_value_t current{};
    const auto matches = [&] {
        return lv_obj_get_local_style_prop(object, property, &current, 0U) ==
                   LV_STYLE_RES_FOUND &&
               lv_color_eq(current.color, desired.color);
    };
    if (matches()) return true;
    if (measurements != nullptr) measurements->count(RenderMeasurements::Color);
    lv_obj_set_local_style_prop(object, property, desired, 0U);
    return matches();
}

bool updateText(lv_obj_t* label, const char* desired,
                RenderMeasurements& measurements) {
    const auto matches = [&] {
        const auto* current = lv_label_get_text(label);
        return current != nullptr && std::strcmp(current, desired) == 0;
    };
    if (matches()) return true;
    measurements.count(RenderMeasurements::Text);
    lv_label_set_text(label, desired);
    return matches();
}

// Verify-after-set for the two fitted label styles, like updateColor().
bool updateFont(lv_obj_t* label, const lv_font_t* font) {
    lv_style_value_t current{};
    const auto matches = [&] {
        return lv_obj_get_local_style_prop(label, LV_STYLE_TEXT_FONT, &current,
                                           0U) == LV_STYLE_RES_FOUND &&
               current.ptr == font;
    };
    if (matches()) return true;
    lv_style_value_t desired{};
    desired.ptr = font;
    lv_obj_set_local_style_prop(label, LV_STYLE_TEXT_FONT, desired, 0U);
    return matches();
}

bool updatePadTop(lv_obj_t* label, std::int32_t padTop) {
    lv_style_value_t current{};
    const auto matches = [&] {
        return lv_obj_get_local_style_prop(label, LV_STYLE_PAD_TOP, &current,
                                           0U) == LV_STYLE_RES_FOUND &&
               current.num == padTop;
    };
    if (matches()) return true;
    lv_style_value_t desired{};
    desired.num = padTop;
    lv_obj_set_local_style_prop(label, LV_STYLE_PAD_TOP, desired, 0U);
    return matches();
}

// LVGL splits a word that alone exceeds the width, so every word between the
// break characters has to fit before a font is accepted.
bool wordsFit(const char* text, const lv_font_t* font, std::int32_t width) {
    for (const char* word = text; *word != '\0';) {
        const auto length = std::strcspn(word, LV_TXT_BREAK_CHARS);
        char buffer[32];
        if (length >= sizeof(buffer)) return false;
        std::memcpy(buffer, word, length);
        buffer[length] = '\0';
        lv_point_t size{};
        lv_text_get_size(&size, buffer, font, 0, 0, LV_COORD_MAX,
                         LV_TEXT_FLAG_NONE);
        if (size.x > width) return false;
        word += length;
        if (*word != '\0') ++word;
    }
    return true;
}

std::int32_t wrappedHeight(const char* text, const lv_font_t* font,
                           std::int32_t width) {
    lv_point_t size{};
    lv_text_get_size(&size, text, font, 0, 0, width, LV_TEXT_FLAG_NONE);
    return size.y;
}

struct LabelFit {
    const lv_font_t* font;
    std::int32_t padTop;
};

// Fitted label rule (#222): the default Montserrat 14 if every word fits the
// width and the text fits `lines` lines of the default font, otherwise
// Montserrat 12. A bottom slot label (two lines) is centred vertically by the
// inset; fitted text keeps the top of its rectangle. That every reachable text
// fits is proven on the host, not decided here.
LabelFit fitLabel(const char* text, std::int32_t width, std::int32_t lines,
                  bool centre) {
    const lv_font_t* font = LV_FONT_DEFAULT;
    const auto area = lines * lv_font_get_line_height(font);
    auto height = wrappedHeight(text, font, width);
    if (!wordsFit(text, font, width) || height > area) {
        font = &lv_font_montserrat_12;
        height = wrappedHeight(text, font, width);
    }
    return {font, centre ? std::max<std::int32_t>(0, (area - height) / 2) : 0};
}

// The text is set last: a label that already shows the desired text has had its
// font and inset verified, and a failed update discards the whole widget tree
// (ActiveWidgets), so the next render rebuilds and fits it again. Unchanged
// labels are not measured.
bool updateFittedLabel(lv_obj_t* label, const char* desired,
                       const DisplayRect& rect, bool centre,
                       RenderMeasurements& measurements) {
    const auto* current = lv_label_get_text(label);
    if (current != nullptr && std::strcmp(current, desired) == 0) return true;
    const auto lineHeight = lv_font_get_line_height(LV_FONT_DEFAULT);
    const auto lines = std::max<std::int32_t>(1, rect.height / lineHeight);
    const auto fit = fitLabel(desired, rect.width, lines, centre);
    return updateFont(label, fit.font) && updatePadTop(label, fit.padTop) &&
           updateText(label, desired, measurements);
}

void initializeBackground(lv_obj_t* object) {
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0U);
    lv_obj_set_style_border_width(object, 0U, 0U);
    lv_obj_set_style_radius(object, 0U, 0U);
}

void initializeLabel(lv_obj_t* label, const DisplayRect& rect, bool wrap) {
    lv_obj_set_pos(label, rect.left, rect.top);
    lv_obj_set_style_text_font(label, LV_FONT_DEFAULT, 0U);
    lv_obj_set_size(label, rect.width,
                    std::max<lv_coord_t>(
                        rect.height, lv_font_get_line_height(LV_FONT_DEFAULT)));
    lv_label_set_long_mode(label,
                           wrap ? LV_LABEL_LONG_WRAP : LV_LABEL_LONG_CLIP);
    initializeBackground(label);
}

lv_obj_t* createWidget(lv_obj_t* root, const ScreenDrawCommand& command) {
    switch (command.kind) {
        case ScreenDrawKind::Text:
        case ScreenDrawKind::NetworkStatusIcon: {
            auto* label = lv_label_create(root);
            if (label != nullptr) {
                initializeLabel(label, command.rect, command.wrapText);
            }
            return label;
        }
        case ScreenDrawKind::SlotLabel:
        case ScreenDrawKind::FittedText: {
            auto* label = lv_label_create(root);
            if (label != nullptr) {
                initializeLabel(label, command.rect, true);
                // Create both fitted style entries now, so later changes only
                // replace values; the empty text makes the first update fit.
                lv_obj_set_style_pad_top(label, 0, 0U);
                lv_label_set_text(label, "");
            }
            return label;
        }
        case ScreenDrawKind::Fill:
        case ScreenDrawKind::PressFeedback: {
            auto* fill = lv_obj_create(root);
            if (fill != nullptr) {
                lv_obj_set_pos(fill, command.rect.left, command.rect.top);
                lv_obj_set_size(fill, command.rect.width, command.rect.height);
                initializeBackground(fill);
            }
            return fill;
        }
        case ScreenDrawKind::Logo: {
            auto* logo = lv_image_create(root);
            if (logo != nullptr) {
                lv_image_set_src(logo, &manuengineer_logo_168x24);
                lv_obj_set_pos(logo, command.rect.left, command.rect.top);
            }
            return logo;
        }
        case ScreenDrawKind::QrCode: {
            auto* qr = lv_qrcode_create(root);
            if (qr != nullptr) {
                lv_qrcode_set_size(qr, command.rect.width);
                lv_qrcode_set_quiet_zone(qr, true);
                lv_qrcode_set_dark_color(qr, lv_color_black());
                lv_qrcode_set_light_color(qr, lv_color_white());
                lv_obj_set_pos(qr, command.rect.left, command.rect.top);
            }
            return qr;
        }
    }
    return nullptr;
}

bool updateWidget(lv_obj_t* object, const ScreenDrawCommand& command,
                  RenderMeasurements& measurements) {
    if (object == nullptr) return false;
    switch (command.kind) {
        case ScreenDrawKind::Text:
        case ScreenDrawKind::NetworkStatusIcon:
            return updateText(object,
                              command.kind == ScreenDrawKind::Text
                                  ? command.text.c_str()
                                  : LV_SYMBOL_WIFI,
                              measurements) &&
                   updateColor(object, LV_STYLE_TEXT_COLOR, command.token,
                               &measurements) &&
                   updateColor(object, LV_STYLE_BG_COLOR,
                               command.backgroundToken, &measurements);
        case ScreenDrawKind::SlotLabel:
        case ScreenDrawKind::FittedText:
            return updateFittedLabel(object, command.text.c_str(), command.rect,
                                     command.kind == ScreenDrawKind::SlotLabel,
                                     measurements) &&
                   updateColor(object, LV_STYLE_TEXT_COLOR, command.token,
                               &measurements) &&
                   updateColor(object, LV_STYLE_BG_COLOR,
                               command.backgroundToken, &measurements);
        case ScreenDrawKind::Fill:
        case ScreenDrawKind::PressFeedback:
            return updateColor(object, LV_STYLE_BG_COLOR, command.token,
                               &measurements);
        case ScreenDrawKind::Logo:
            return lv_image_get_src(object) == &manuengineer_logo_168x24;
        case ScreenDrawKind::QrCode:
            return false;
    }
    return false;
}

enum class QrUpdate { Drawn, Fallback, Failed };

class ActiveWidgets {
   public:
    RenderMeasurements measurements;

    bool synchronize(lv_obj_t* root, const RepresentativeScreen& screen) {
        const auto& commands = screen.commands;
        if (!validCommands(commands, screen.workspace.page)) return false;

        const bool feedback =
            !commands.empty() &&
            commands.back().kind == ScreenDrawKind::PressFeedback;
        const auto baseCount =
            commands.size() - static_cast<unsigned>(feedback);
        const bool reuse =
            compatible(root, screen.workspace.page, commands, baseCount);
        if (!reuse) {
            measurements.count(RenderMeasurements::Rebuild);
            clear(root);
        }

        bool complete = true;
        for (std::size_t i = 0; i < baseCount; ++i) {
            const auto& command = commands[i];
            auto* object = reuse ? child(root, i) : nullptr;
            if (command.kind == ScreenDrawKind::QrCode) {
                const auto result = updateQr(root, i, object, command);
                if (result == QrUpdate::Failed) return discard(root);
                complete = result == QrUpdate::Drawn;
            } else {
                if (!reuse) object = create(root, command);
                if (!updateWidget(object, command, measurements))
                    return discard(root);
            }
            if (!reuse)
                shapes_[i] = {command.rect, command.kind, command.wrapText};
        }
        if (!updateFeedback(root, baseCount,
                            feedback ? &commands.back() : nullptr)) {
            return discard(root);
        }
        page_ = screen.workspace.page;
        baseCount_ = baseCount;
        return complete;
    }

   private:
    using QrDigest = std::array<unsigned char, 32U>;

    static lv_obj_t* child(lv_obj_t* root, std::size_t index) {
        return lv_obj_get_child(root, static_cast<std::int32_t>(index));
    }

    static bool validCommands(const std::vector<ScreenDrawCommand>& commands,
                              FermentationUiPage page) {
        if (commands.size() > kMaximumDrawCommands) return false;
        bool hasQr = false;
        for (const auto& command : commands) {
            if (widgetClass(command.kind) == nullptr) return false;
            if (command.kind == ScreenDrawKind::PressFeedback &&
                &command != &commands.back())
                return false;
            if (command.kind == ScreenDrawKind::Logo &&
                command.assetPath != kLogoAssetPath)
                return false;
            if (command.kind == ScreenDrawKind::QrCode) {
                if (hasQr || page != FermentationUiPage::HeaderNetwork)
                    return false;
                hasQr = true;
            }
        }
        return true;
    }

    bool compatible(lv_obj_t* root, FermentationUiPage page,
                    const std::vector<ScreenDrawCommand>& commands,
                    std::size_t baseCount) const {
        if (page_ != page || baseCount_ != baseCount ||
            lv_obj_get_child_count(root) !=
                baseCount_ + static_cast<unsigned>(feedback_)) {
            return false;
        }
        for (std::size_t i = 0; i < baseCount; ++i) {
            const auto& command = commands[i];
            auto* object = child(root, i);
            const auto* expected =
                command.kind == ScreenDrawKind::QrCode && qrFallback_
                    ? &lv_label_class
                    : widgetClass(command.kind);
            if (!shapes_[i].matches(command) || object == nullptr ||
                !lv_obj_check_type(object, expected))
                return false;
            if (command.kind == ScreenDrawKind::Logo &&
                lv_image_get_src(object) != &manuengineer_logo_168x24)
                return false;
        }
        if (!feedback_) return true;
        auto* object = child(root, baseCount_);
        return object != nullptr && lv_obj_check_type(object, &lv_obj_class);
    }

    bool updateFeedback(lv_obj_t* root, std::size_t index,
                        const ScreenDrawCommand* command) {
        auto* object = feedback_ ? child(root, index) : nullptr;
        if (object != nullptr &&
            (command == nullptr || !shapes_[index].matches(*command))) {
            remove(object);
            measurements.count(RenderMeasurements::Feedback);
            object = nullptr;
        }
        feedback_ = command != nullptr;
        if (!feedback_) return true;
        if (object == nullptr) {
            object = create(root, *command);
            if (object != nullptr)
                measurements.count(RenderMeasurements::Feedback);
        }
        shapes_[index] = {command->rect, command->kind, command->wrapText};
        return updateWidget(object, *command, measurements);
    }

    lv_obj_t* create(lv_obj_t* root, const ScreenDrawCommand& command) {
        auto* object = createWidget(root, command);
        if (object != nullptr) measurements.count(RenderMeasurements::Created);
        return object;
    }

    void remove(lv_obj_t* object) {
        measurements.count(RenderMeasurements::Deleted);
        lv_obj_delete(object);
    }

    QrUpdate updateQr(lv_obj_t* root, std::size_t index, lv_obj_t* existing,
                      const ScreenDrawCommand& command) {
        QrDigest digest{};
        std::size_t digestSize = 0;
        const bool hashed =
            psa_crypto_init() == PSA_SUCCESS &&
            psa_hash_compute(
                PSA_ALG_SHA_256,
                reinterpret_cast<const unsigned char*>(command.text.data()),
                command.text.size(), digest.data(), digest.size(),
                &digestSize) == PSA_SUCCESS &&
            digestSize == digest.size();
        if (hashed && qrDigest_ == digest && existing != nullptr &&
            lv_qrcode_is_render_valid(existing)) {
            return QrUpdate::Drawn;
        }

        auto* qr = qrFallback_ || existing == nullptr ? create(root, command)
                                                      : existing;
        if (hashed && qr != nullptr) measurements.count(RenderMeasurements::Qr);
        if (hashed && qr != nullptr &&
            lv_qrcode_update(qr, command.text.data(),
                             static_cast<std::uint32_t>(command.text.size())) ==
                LV_RESULT_OK) {
            if (qrFallback_) {
                remove(existing);
                lv_obj_move_to_index(qr, static_cast<std::int32_t>(index));
            }
            qrDigest_ = digest;
            qrFallback_ = false;
            return QrUpdate::Drawn;
        }

        if (qr != nullptr) remove(qr);
        qrDigest_.reset();
        if (qrFallback_) return QrUpdate::Fallback;

        auto* fallback = lv_label_create(root);
        if (fallback == nullptr) return QrUpdate::Failed;
        measurements.count(RenderMeasurements::Created);
        initializeLabel(fallback, command.rect, true);
        if (!updateText(fallback, "QR unavailable", measurements) ||
            !updateColor(fallback, LV_STYLE_TEXT_COLOR,
                         ThemeToken::StatusWarning, &measurements) ||
            !updateColor(fallback, LV_STYLE_BG_COLOR, ThemeToken::Canvas,
                         &measurements)) {
            return QrUpdate::Failed;
        }
        lv_obj_move_to_index(fallback, static_cast<std::int32_t>(index));
        qrFallback_ = true;
        return QrUpdate::Fallback;
    }

    void clear(lv_obj_t* root) {
        measurements.count(RenderMeasurements::Deleted,
                           lv_obj_get_child_count(root));
        lv_obj_clean(root);
        page_.reset();
        baseCount_ = 0;
        feedback_ = false;
        qrDigest_.reset();
        qrFallback_ = false;
    }

    bool discard(lv_obj_t* root) {
        clear(root);
        return false;
    }

    std::array<WidgetShape, kMaximumDrawCommands> shapes_{};
    std::optional<FermentationUiPage> page_;
    std::size_t baseCount_{0};
    bool feedback_{false};
    std::optional<QrDigest> qrDigest_;
    bool qrFallback_{false};
};

std::uint16_t clampToDisplay(double value, std::uint16_t maxInclusive) {
    if (value < 0.0) return 0U;
    const auto upper = static_cast<double>(maxInclusive);
    if (value > upper) return maxInclusive;
    return static_cast<std::uint16_t>(value);
}

}  // namespace

struct ProductiveLvglRenderer::Impl final {
    Impl(device_platform_esp_idf::EspIdfDisplayTouchConfig value,
         const device_platform::ITimeSource& clock)
        : config(std::move(value)), timeSource(clock) {}

    ~Impl() {
        // lvgl_port_deinit() only clears a flag the LVGL task observes on
        // its next loop iteration - it does not synchronously stop the
        // task. The lock is therefore what actually prevents deleting
        // touchInput/display while the LVGL task could still be mid-tick
        // using them; lv_indev_delete() also fully unregisters the indev
        // from LVGL's own list, so the task never revisits it afterward
        // regardless of exact task-exit timing.
        //
        // lvgl_port_lock(0) blocks indefinitely (esp_lvgl_port maps a 0 ms
        // timeout to portMAX_DELAY, confirmed against esp_lvgl_port.c) -
        // this is the documented, intended teardown contract, not merely a
        // best-effort attempt. There is deliberately no unprotected
        // fallback delete on a lock failure: a partially initialized
        // handle (initialize() failed after creating some, but not all,
        // objects) is torn down the same way, under the same lock.
        if (portStarted) {
            if (lvgl_port_lock(0U)) {
                if (touchInput != nullptr) {
                    lv_indev_delete(touchInput);
                    touchInput = nullptr;
                }
                if (display != nullptr) {
                    (void)lvgl_port_remove_disp(display);
                    display = nullptr;
                }
                lvgl_port_unlock();
            }
            // If the lock could not be taken (should never happen with an
            // indefinite wait, but this is the exact case the Auftrag
            // names), touchInput/display are deliberately left non-null
            // rather than deleted unprotected: a leak, not a possible
            // use-after-free.
            (void)lvgl_port_deinit();
            portStarted = false;
        }
    }

    device_platform_esp_idf::EspIdfDisplayTouchConfig config;
    const device_platform::ITimeSource& timeSource;
    std::unique_ptr<device_platform_esp_idf::EspIdfDisplayTouchAdapter> adapter;
    lv_display_t* display{nullptr};
    lv_obj_t* root{nullptr};
    ActiveWidgets widgets;
    lv_indev_t* touchInput{nullptr};
    bool portStarted{false};
    bool initialized{false};
    // Set only from a real TouchCalibrationLoadStatus::Available
    // classification (see ProductiveLvglRenderer::setTouchCalibration()).
    // No default/placeholder model is ever substituted here. Written from
    // the caller's task under lvgl_port_lock(); read from the LVGL task,
    // which already holds the same (recursive) lock for the whole duration
    // of the indev read callback (see esp_lvgl_port's task loop, which
    // wraps lv_indev_read() in lvgl_port_lock()) - no additional lock is
    // taken on that read side.
    std::optional<device_platform::TouchCalibrationModel> touchCalibrationModel;
    bool touchCalibrationWarningLogged{false};

    // Touch poll state the LVGL task's read callback publishes and
    // ProductiveLvglRenderer::pollTouch() (caller's task) consumes, both
    // under lvgl_port_lock() on the consuming side. This is the only touch
    // sampling point; pollTouch() never re-samples the adapter itself, so
    // the LVGL pointer and the #26 target/press path always agree on the
    // same observed contact.
    bool touchPressActive{false};
    std::uint16_t touchPressX{0U};
    std::uint16_t touchPressY{0U};
    bool touchPressEdgePending{false};
    bool physicalRelease{false};
    std::optional<std::uint64_t> sampledAtMillis;

    static void readTouchFailClosed(lv_indev_t* indev, lv_indev_data_t* data) {
        auto* state = static_cast<Impl*>(lv_indev_get_user_data(indev));
        data->state = LV_INDEV_STATE_RELEASED;
        if (state == nullptr || state->adapter == nullptr) return;

        // The XPT2046 adapter intentionally exposes controller-native raw
        // values. Without an available, well-formed persisted calibration,
        // raw values are never turned into a coordinate or an action.
        const auto sample = state->adapter->sampleTouch();
        state->physicalRelease = false;
        state->sampledAtMillis.reset();
        if (!state->touchCalibrationModel.has_value()) {
            if (!state->touchCalibrationWarningLogged) {
                state->touchCalibrationWarningLogged = true;
                ESP_LOGW(
                    "issue31_ui",
                    "touch input held released until calibration is available");
            }
            state->touchPressActive = false;
            return;
        }
        if (sample.status == device_platform::RawTouchSampleStatus::NoContact) {
            state->physicalRelease = true;
            state->sampledAtMillis = state->timeSource.monotonicMillis();
        }
        if (sample.status != device_platform::RawTouchSampleStatus::Contact ||
            !sample.contact) {
            state->touchPressActive = false;
            return;
        }
        state->sampledAtMillis = state->timeSource.monotonicMillis();
        auto calibrated = device_platform::applyTouchCalibration(
            *state->touchCalibrationModel, sample.rawX, sample.rawY);
        // Clamp to the fixed 320x240 display surface: a calibration record
        // is trusted for its coefficients, never for guaranteeing every
        // transformed point stays on-screen.
        const auto clampedX =
            clampToDisplay(calibrated.x, RepresentativeScreen::kWidth - 1U);
        const auto clampedY =
            clampToDisplay(calibrated.y, RepresentativeScreen::kHeight - 1U);
        data->point.x = static_cast<lv_coord_t>(clampedX);
        data->point.y = static_cast<lv_coord_t>(clampedY);
        data->state = LV_INDEV_STATE_PRESSED;

        if (!state->touchPressActive) {
            state->touchPressEdgePending = true;
        }
        state->touchPressActive = true;
        state->touchPressX = clampedX;
        state->touchPressY = clampedY;
    }
};

std::unique_ptr<ProductiveLvglRenderer> makeProductiveUiRenderer(
    device_platform_esp_idf::EspIdfDisplayTouchConfig config,
    const device_platform::ITimeSource& timeSource) {
    return std::make_unique<ProductiveLvglRenderer>(std::move(config),
                                                    timeSource);
}

ProductiveLvglRenderer::ProductiveLvglRenderer(
    device_platform_esp_idf::EspIdfDisplayTouchConfig config,
    const device_platform::ITimeSource& timeSource)
    : impl_(std::make_unique<Impl>(std::move(config), timeSource)) {}

ProductiveLvglRenderer::~ProductiveLvglRenderer() = default;

void ProductiveLvglRenderer::setTouchCalibration(
    std::optional<device_platform::TouchCalibrationModel> activeModel) {
    auto& state = *impl_;
    if (!state.portStarted) {
        // The LVGL task does not exist yet; there is nothing to serialize
        // against, and no touch state has been published yet either.
        state.touchCalibrationModel = std::move(activeModel);
        return;
    }
    if (!lvgl_port_lock(1000U)) {
        ESP_LOGW("issue31_ui",
                 "touch calibration update dropped: lvgl port lock timeout, "
                 "previous calibration state unchanged");
        return;
    }
    state.touchCalibrationModel = std::move(activeModel);
    // A calibration change/clear invalidates any already-published touch
    // state: a contact or fresh-press edge observed under the previous
    // model must never be consumed under the new one. Only a genuinely new
    // raw contact sampled after this point may produce a fresh press
    // again. This is the same published state pollTouch() reads, reset
    // under the same lock - no second event state is introduced.
    state.touchPressActive = false;
    state.touchPressEdgePending = false;
    state.physicalRelease = false;
    state.sampledAtMillis.reset();
    state.touchPressX = 0U;
    state.touchPressY = 0U;
    lvgl_port_unlock();
}

ProductiveLvglRenderer::TouchPollResult ProductiveLvglRenderer::pollTouch() {
    TouchPollResult result;
    auto& state = *impl_;
    if (!state.initialized || !state.portStarted) {
        // No event, rather than fabricating a release.
        return result;
    }
    if (!lvgl_port_lock(1000U)) {
        return result;
    }
    result.physicalRelease = state.physicalRelease;
    result.sampledAtMillis = state.sampledAtMillis;
    result.contactHeld = state.touchPressActive;
    if (state.touchPressActive) {
        result.point = TouchPoint{state.touchPressX, state.touchPressY};
    }
    if (state.touchPressEdgePending) {
        result.freshPressEdge = true;
        state.touchPressEdgePending = false;
    }
    lvgl_port_unlock();
    return result;
}

bool ProductiveLvglRenderer::initialize() {
    auto& state = *impl_;
    if (state.initialized) return true;

    state.adapter =
        std::make_unique<device_platform_esp_idf::EspIdfDisplayTouchAdapter>(
            state.config);
    if (state.adapter == nullptr || !state.adapter->initialize() ||
        !state.adapter->setBacklight(true)) {
        return false;
    }

    device_platform_esp_idf::detail::EspIdfDisplayTouchHandles handles;
    if (!device_platform_esp_idf::detail::bindEspIdfDisplayTouchHandles(
            *state.adapter, handles)) {
        return false;
    }

    lvgl_port_cfg_t portConfig = ESP_LVGL_PORT_INIT_CONFIG();
    if (lvgl_port_init(&portConfig) != ESP_OK) return false;
    state.portStarted = true;

    lvgl_port_display_cfg_t displayConfig{};
    displayConfig.io_handle = handles.displayIo;
    displayConfig.panel_handle = handles.panel;
    displayConfig.control_handle = handles.panel;
    displayConfig.buffer_size = RepresentativeScreen::kWidth * 20U;
    displayConfig.trans_size = RepresentativeScreen::kWidth * 20U;
    displayConfig.hres = RepresentativeScreen::kWidth;
    displayConfig.vres = RepresentativeScreen::kHeight;
    // Keep LVGL's initial hardware rotation aligned with the same R1
    // rotation already applied by the adapter. The LVGL port otherwise
    // restores its zero-initialized rotation and undoes the landscape setup.
    const auto rotation = device_platform_esp_idf::displayRotationTransform(
        state.config.rotation);
    displayConfig.rotation.swap_xy = rotation.swap_xy;
    displayConfig.rotation.mirror_x = rotation.mirror_x;
    displayConfig.rotation.mirror_y = rotation.mirror_y;
    displayConfig.color_format = LV_COLOR_FORMAT_RGB565;
    displayConfig.flags.buff_dma = 1U;
    displayConfig.flags.buff_spiram = 0U;
    displayConfig.flags.swap_bytes = 1U;
    state.display = lvgl_port_add_disp(&displayConfig);
    if (state.display == nullptr) return false;

    // The neutral adapter remains the sole raw-touch owner. LVGL gets a
    // bounded input device whose read callback stays fail-closed until the
    // persisted board calibration contract is available.
    if (!lvgl_port_lock(1000U)) return false;
    state.root = lv_display_get_screen_active(state.display);
    if (state.root == nullptr ||
        !updateColor(state.root, LV_STYLE_BG_COLOR, ThemeToken::Canvas)) {
        lvgl_port_unlock();
        return false;
    }
    lv_obj_set_style_bg_opa(state.root, LV_OPA_COVER, 0U);
    state.touchInput = lv_indev_create();
    if (state.touchInput == nullptr) {
        lvgl_port_unlock();
        return false;
    }
    lv_indev_set_type(state.touchInput, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(state.touchInput, &Impl::readTouchFailClosed);
    lv_indev_set_user_data(state.touchInput, &state);
    lvgl_port_unlock();

    state.initialized = true;
    return true;
}

bool ProductiveLvglRenderer::render(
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
    auto& state = *impl_;
    if (!state.initialized || state.display == nullptr || state.root == nullptr)
        return false;

    // The caller gates the screen projection. LVGL reads, updates and
    // recovery are serialized against its display and touch task.
#ifdef APP_R1_CONTROL_TRIAL
    state.widgets.measurements.beginProjection();
#endif
    const auto screen = makeRepresentativeScreen(
        snapshot, workspace, textPacks, locale, pressedTarget, catalog,
        networkStatus, clock, networkAccessPointInfo);
    bool rendered = false;
    if (lvgl_port_lock(1000U)) {
        rendered = state.widgets.synchronize(state.root, screen);
        lvgl_port_unlock();
    }
#ifdef APP_R1_CONTROL_TRIAL
    state.widgets.measurements.endProjection();
#endif
    return rendered;
}

#ifdef APP_R1_CONTROL_TRIAL
void ProductiveLvglRenderer::logRenderMeasurements(const char* point) const {
    if (!initialized()) return;
    impl_->widgets.measurements.log(point);
    if (std::strcmp(point, "after_ui_init") == 0) {
        ESP_LOGI("issue31_ui",
                 "ui_render_memory: active_widgets_bytes=%zu shape_bytes=%zu "
                 "render_key_bytes=%zu gate_bytes=%zu measurements_bytes=%zu",
                 sizeof(ActiveWidgets), sizeof(WidgetShape),
                 sizeof(ScreenRenderKey), sizeof(UiRenderGate),
                 sizeof(RenderMeasurements));
    }
}
#endif

bool ProductiveLvglRenderer::initialized() const noexcept {
    return impl_ != nullptr && impl_->initialized;
}

std::optional<ProductiveLvglRenderer::LvglPoolStats>
ProductiveLvglRenderer::lvglPoolStats() const {
#if defined(LV_USE_STDLIB_MALLOC) && defined(LV_STDLIB_BUILTIN) && \
    (LV_USE_STDLIB_MALLOC == LV_STDLIB_BUILTIN)
    if (!initialized() || !lvgl_port_lock(100U)) {
        return std::nullopt;
    }
    lv_mem_monitor_t monitor{};
    lv_mem_monitor(&monitor);
    lvgl_port_unlock();
    return LvglPoolStats{static_cast<std::uint32_t>(monitor.total_size),
                         static_cast<std::uint32_t>(monitor.free_size),
                         static_cast<std::uint32_t>(monitor.free_biggest_size),
                         static_cast<std::uint32_t>(monitor.max_used),
                         static_cast<std::uint8_t>(monitor.used_pct),
                         static_cast<std::uint8_t>(monitor.frag_pct)};
#else
    return std::nullopt;
#endif
}

}  // namespace fermentation::main_ui
