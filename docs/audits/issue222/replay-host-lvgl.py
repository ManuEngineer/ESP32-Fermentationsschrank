"""Issue #222 T222-10: Darstellungsnachweis mit gebautem LVGL.

Kompiliert den produktiven LVGL-Renderer-Abschnitt
(main/fermentation_ui_lvgl_renderer.cpp, vom Namespace bis clampToDisplay)
zusammen mit dem produktiven Modellrenderer und den Anwendungsbibliotheken am
Host, ohne ESP-LVGL-Port, Panel und Touch. Fuer jeden Tastenschluessel aus
test/test_renderer_boundary/bottom_slot_labels.inc werden DE/EN/ES mit den
echten Fonts gesetzt, vermessen und in einen Bildspeicher gerendert. Zusaetzlich
laufen die sieben unveraenderten S8a-Pruefungen gegen denselben Abschnitt.

Aufruf aus dem Repository-Root (Voraussetzungen wie beim S8a-Rezept: LVGL 9.6.0
in managed_components, .pio/libdeps/native/cJSON, g++, cmake, OpenSSL):

    python3 -I docs/audits/issue222/replay-host-lvgl.py --work <Verzeichnis> \
        [--cmake <cmake>]

Ergebnis auf stdout; die Bildboegen entstehen im Arbeitsverzeichnis.
"""
import argparse
import concurrent.futures
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--work', required=True)
parser.add_argument('--cmake', default='cmake')
arguments = parser.parse_args()

repo = Path.cwd()
work = Path(arguments.work).resolve()
work.mkdir(parents=True, exist_ok=True)
lvgl = repo / 'managed_components/lvgl__lvgl'
cjson = repo / '.pio/libdeps/native/cJSON'
renderer = (repo / 'main/fermentation_ui_lvgl_renderer.cpp').read_text()
body = renderer[renderer.index('namespace fermentation::main_ui {'):
                renderer.index('std::uint16_t clampToDisplay')]

# --- LVGL mit beiden Tastenschriften ----------------------------------------
flags = ['-DLV_USE_QRCODE=1', '-DLV_FONT_MONTSERRAT_12=1']
subprocess.run([arguments.cmake, '-S', str(lvgl), '-B', str(work / 'build'),
                '-DLV_CONF_SKIP=ON', '-DCONFIG_LV_BUILD_DEMOS=OFF',
                '-DCONFIG_LV_BUILD_EXAMPLES=OFF', '-DCONFIG_LV_USE_THORVG=OFF',
                '-DCMAKE_C_FLAGS=' + ' '.join(flags),
                '-DCMAKE_CXX_FLAGS=' + ' '.join(flags)],
               check=True, stdout=subprocess.DEVNULL)
subprocess.run([arguments.cmake, '--build', str(work / 'build'), '-j', '8'],
               check=True, stdout=subprocess.DEVNULL)

# --- Die sieben S8a-Pruefungen, Datei unveraendert ---------------------------
s8a = (repo / 'docs/audits/pr221-s8a/replay-host-lvgl.py').read_text()
for old, new in (
        ("target = Path('/tmp/pr221-lvgl-headless')", 'target = Path(%r)' % str(work)),
        ("'-DLV_USE_QRCODE=1',\n", "'-DLV_USE_QRCODE=1','-DLV_FONT_MONTSERRAT_12=1',\n")):
    assert s8a.count(old) == 1, old
    s8a = s8a.replace(old, new)
print('== S8a-Pruefungen am aktuellen Renderer-Abschnitt', flush=True)
(work / 's8a.py').write_text(s8a)
subprocess.run([sys.executable, '-I', str(work / 's8a.py')], check=True)

# --- Programm fuer #222 ------------------------------------------------------
PREFIX = r'''
#include "fermentation_ui_renderer.hpp"
#include "fermentation_ui_text.hpp"
#include "generated/manuengineer_logo_168x24.h"
#include "lvgl.h"
#include "src/misc/lv_text_private.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cinttypes>
#include <cstdio>
#include <cctype>
#include <cstring>
#include <set>
#include <string>
#include <vector>
#include <openssl/sha.h>

#define CHECK(condition, ...)                         \
    do {                                              \
        if (!(condition)) {                           \
            std::fprintf(stderr, "FAIL line %d: ", __LINE__); \
            std::fprintf(stderr, __VA_ARGS__);        \
            std::fprintf(stderr, "\n");               \
            std::exit(1);                             \
        }                                             \
    } while (0)

constexpr int PSA_SUCCESS = 0;
constexpr int PSA_ALG_SHA_256 = 1;
static int psa_crypto_init() { return PSA_SUCCESS; }
static int psa_hash_compute(int, const unsigned char* data, std::size_t size,
                            unsigned char* digest, std::size_t, std::size_t* written) {
    SHA256(data, size, digest);
    *written = 32;
    return PSA_SUCCESS;
}

static unsigned textSets, cleanCalls, styleSets;
static int dropStyleProp = -1;
static const char* corruptText = nullptr;
extern "C" void __real_lv_label_set_text(lv_obj_t*, const char*);
extern "C" void __wrap_lv_label_set_text(lv_obj_t* label, const char* text) {
    ++textSets;
    __real_lv_label_set_text(label, text);
    if (corruptText != nullptr && std::strcmp(text, corruptText) == 0)
        __real_lv_label_set_text(label, "injected");
}
extern "C" void __real_lv_obj_clean(lv_obj_t*);
extern "C" void __wrap_lv_obj_clean(lv_obj_t* root) {
    ++cleanCalls;
    __real_lv_obj_clean(root);
}
extern "C" void __real_lv_obj_set_local_style_prop(lv_obj_t*, lv_style_prop_t, lv_style_value_t, lv_style_selector_t);
extern "C" void __wrap_lv_obj_set_local_style_prop(lv_obj_t* object, lv_style_prop_t property,
                                                   lv_style_value_t value, lv_style_selector_t selector) {
    ++styleSets;
    if (static_cast<int>(property) == dropStyleProp) return;
    __real_lv_obj_set_local_style_prop(object, property, value, selector);
}
'''

SUFFIX = r'''
}  // namespace

constexpr int kWidth = 320;
constexpr int kHeight = 240;
static std::uint16_t frameBuffer[kWidth * kHeight];
static std::uint16_t drawBuffer[kWidth * kHeight];
static void flush(lv_display_t* display, const lv_area_t* area, std::uint8_t* pixels) {
    const auto* source = reinterpret_cast<const std::uint16_t*>(pixels);
    for (int y = area->y1; y <= area->y2; ++y)
        for (int x = area->x1; x <= area->x2; ++x)
            frameBuffer[y * kWidth + x] = source[(y - area->y1) * (area->x2 - area->x1 + 1) + (x - area->x1)];
    lv_display_flush_ready(display);
}

static const char* const kKeys[] = {
#include "bottom_slot_labels.inc"
};
static const char* const kSafetyKeys[] = {
    "stop", "stop-turn-off", "stop-and-cool", "delete", "confirm", "cancel",
    "factory-reset", "factory-reset-hold", "continue", "slot-recovery",
    "resume-fallback", "pin", "forgot-pin", "fault-reset", "reset", "acknowledge"};
static const char* const kLocales[] = {"de", "en", "es"};

static lv_display_t* display;
static lv_obj_t* root;

static void render() {
    lv_obj_invalidate(root);
    lv_refr_now(display);
}

static RepresentativeScreen slotFrame(unsigned slot, const std::string& text) {
    RepresentativeScreen frame;
    frame.workspace.page = FermentationUiPage::StopDialog;
    const auto left = static_cast<std::uint16_t>(slot * 80U);
    frame.commands = {
        {ScreenDrawKind::Fill, {left, 200U, 80U, 40U}, ThemeToken::PrimaryAction},
        {ScreenDrawKind::SlotLabel,
         {static_cast<std::uint16_t>(left + kSlotLabelInset), kSlotLabelTop, kSlotLabelWidth, kSlotLabelHeight},
         ThemeToken::OnPrimaryAction, ThemeToken::PrimaryAction, text, {}, true}};
    return frame;
}

// Rightmost and leftmost ink of one line, and that every glyph exists.
static void inkExtent(const std::string& line, const lv_font_t* font, int& left, int& right) {
    std::uint32_t index = 0U;
    int x = 0;
    left = 0;
    right = 0;
    while (index < line.size()) {
        std::uint32_t letter = 0U, next = 0U;
        lv_text_encoded_letter_next_2(line.c_str(), &letter, &next, &index);
        lv_font_glyph_dsc_t glyph{};
        const bool found = lv_font_get_glyph_dsc(font, &glyph, letter, next);
        CHECK(found && !glyph.is_placeholder, "glyph U+%04" PRIX32 " missing in \"%s\"", letter, line.c_str());
        if (glyph.box_w > 0) {
            left = std::min(left, x + glyph.ofs_x);
            right = std::max(right, x + glyph.ofs_x + static_cast<int>(glyph.box_w));
        }
        x += lv_font_get_glyph_width(font, letter, next);
    }
}

static std::vector<std::string> wrappedLines(const std::string& text, const lv_font_t* font, int width) {
    lv_text_attributes_t attributes;
    lv_text_attributes_init(&attributes);
    attributes.max_width = width;
    std::vector<std::string> lines;
    std::size_t start = 0U;
    while (start < text.size()) {
        const auto length = lv_text_get_next_line(text.c_str() + start, LV_TEXT_LEN_MAX, font, nullptr, &attributes);
        const auto end = start + length;
        if (end < text.size()) {
            const bool split = std::strchr(LV_TXT_BREAK_CHARS, text[end - 1U]) == nullptr &&
                               std::strchr(LV_TXT_BREAK_CHARS, text[end]) == nullptr;
            CHECK(!split, "word split in \"%s\"", text.c_str());
        }
        auto line = text.substr(start, length);
        while (!line.empty() && line.back() == ' ') line.pop_back();
        lines.push_back(line);
        start = end;
    }
    return lines;
}

static unsigned litPixels(int x0, int y0, int x1, int y1, std::uint16_t background) {
    unsigned count = 0U;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            if (frameBuffer[y * kWidth + x] != background) ++count;
    return count;
}

static std::uint16_t panel565(ThemeToken token) {
    // The colour the display receives for a theme token.
    return lv_color_to_u16(color565ToLv(themeColor565(token)));
}

// Pixels of one line drawn alone in a wide label with the same font and colours.
static unsigned referencePixels(ActiveWidgets& widgets, const std::string& line, const lv_font_t* font) {
    lv_obj_clean(root);
    auto* fill = lv_obj_create(root);
    lv_obj_set_pos(fill, 0, 0);
    lv_obj_set_size(fill, kWidth, 40);
    initializeBackground(fill);
    lv_obj_set_style_bg_color(fill, color565ToLv(themeColor565(ThemeToken::PrimaryAction)), 0U);
    auto* label = lv_label_create(root);
    lv_obj_set_pos(label, 20, 4);
    lv_obj_set_size(label, 200, lv_font_get_line_height(font));
    initializeBackground(label);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_font(label, font, 0U);
    lv_obj_set_style_text_color(label, color565ToLv(themeColor565(ThemeToken::OnPrimaryAction)), 0U);
    lv_obj_set_style_bg_color(label, color565ToLv(themeColor565(ThemeToken::PrimaryAction)), 0U);
    lv_label_set_text(label, line.c_str());
    render();
    const auto lit = litPixels(0, 0, kWidth, 40, panel565(ThemeToken::PrimaryAction));
    lv_obj_clean(root);
    widgets = ActiveWidgets{};
    return lit;
}

static void writeSheet(const std::string& path, int width, int height, const std::vector<std::uint16_t>& pixels) {
    auto* file = std::fopen(path.c_str(), "wb");
    CHECK(file != nullptr, "cannot write %s", path.c_str());
    std::fprintf(file, "P6\n%d %d\n255\n", width, height);
    for (const auto value : pixels) {
        const unsigned char rgb[3] = {static_cast<unsigned char>(((value >> 11) & 31) * 255 / 31),
                                      static_cast<unsigned char>(((value >> 5) & 63) * 255 / 63),
                                      static_cast<unsigned char>((value & 31) * 255 / 31)};
        std::fwrite(rgb, 1, 3, file);
    }
    std::fclose(file);
}

static std::size_t poolUsed() {
    lv_mem_monitor_t monitor{};
    lv_mem_monitor(&monitor);
    return monitor.total_size - monitor.free_size;
}

static void checkSlotLabels(const std::string& out) {
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto keys = std::size(kKeys);
    unsigned small = 0U, twoLines = 0U, checked = 0U;
    for (const char* locale : kLocales) {
        constexpr int columns = 5;
        const int rows = static_cast<int>((keys + columns - 1) / columns);
        std::vector<std::uint16_t> sheet(static_cast<std::size_t>(columns * 84) * rows * 44, 0U);
        for (std::size_t index = 0U; index < keys; ++index) {
            const auto resolved = device_platform::resolveText(packs, device_platform::LocaleId{locale},
                                                               fermentation::fermentationTextKey(kKeys[index]));
            CHECK(resolved.source == device_platform::TextLookupSource::ActiveLocale, "%s missing in %s", kKeys[index], locale);
            const auto& text = resolved.value;
            const unsigned slot = static_cast<unsigned>(index % 4U);
            ActiveWidgets widgets;
            lv_obj_clean(root);
            CHECK(widgets.synchronize(root, slotFrame(slot, text)), "sync %s", kKeys[index]);
            auto* label = lv_obj_get_child(root, 1);
            const auto* font = lv_obj_get_style_text_font(label, LV_PART_MAIN);
            const auto pad = lv_obj_get_style_pad_top(label, LV_PART_MAIN);
            const bool isSmall = font == &lv_font_montserrat_12;
            CHECK(isSmall || font == LV_FONT_DEFAULT, "unexpected font for %s", kKeys[index]);
            CHECK(std::strcmp(lv_label_get_text(label), text.c_str()) == 0, "text %s", kKeys[index]);
            lv_point_t size{};
            lv_text_get_size(&size, text.c_str(), font, 0, 0, kSlotLabelWidth, LV_TEXT_FLAG_NONE);
            const auto lineHeight = lv_font_get_line_height(font);
            CHECK(size.y <= 2 * lineHeight, "%s %s needs %d px", kKeys[index], locale, static_cast<int>(size.y));
            CHECK(pad >= 0 && pad + size.y <= kSlotLabelHeight, "%s %s leaves the label", kKeys[index], locale);
            const auto lines = wrappedLines(text, font, kSlotLabelWidth);
            CHECK(lines.size() * lineHeight == static_cast<std::size_t>(size.y), "%s %s line count", kKeys[index], locale);
            std::string widths, shown;
            for (const auto& line : lines) {
                int left = 0, right = 0;
                inkExtent(line, font, left, right);
                CHECK(left >= -static_cast<int>(kSlotLabelInset) && right <= kSlotLabelWidth,
                      "%s %s ink %d..%d in \"%s\"", kKeys[index], locale, left, right, line.c_str());
                widths += (widths.empty() ? "" : "/") + std::to_string(right);
                shown += (shown.empty() ? "" : " | ") + line;
            }
            render();
            const auto background = panel565(ThemeToken::PrimaryAction);
            const int x0 = static_cast<int>(slot) * 80;
            const auto inSlot = litPixels(x0, 200, x0 + 80, 240, background);
            const auto inLabel = litPixels(x0 + kSlotLabelInset, kSlotLabelTop, x0 + kSlotLabelInset + kSlotLabelWidth,
                                           kSlotLabelTop + kSlotLabelHeight, background);
            CHECK(inSlot == inLabel, "%s %s pixels outside the label", kKeys[index], locale);
            for (std::size_t line = 0U; line < lines.size(); ++line) {
                const int top = kSlotLabelTop + pad + static_cast<int>(line) * lineHeight;
                CHECK(litPixels(x0, top, x0 + 80, top + lineHeight, background) > 0U, "%s %s empty line", kKeys[index], locale);
            }
            // Contact sheet cell; safety relevant actions get a cyan frame.
            const bool safety = std::any_of(std::begin(kSafetyKeys), std::end(kSafetyKeys),
                                            [&](const char* key) { return std::strcmp(key, kKeys[index]) == 0; });
            const int cellX = static_cast<int>(index % columns) * 84, cellY = static_cast<int>(index / columns) * 44;
            for (int y = 0; y < 44; ++y)
                for (int x = 0; x < 84; ++x) {
                    std::uint16_t value = safety ? 0x07FFU : 0x0000U;  // cyan frame
                    if (x >= 2 && x < 82 && y >= 2 && y < 42) value = frameBuffer[(200 + y - 2) * kWidth + x0 + x - 2];
                    sheet[static_cast<std::size_t>(cellY + y) * columns * 84 + cellX + x] = value;
                }
            // No visible pixel is lost: the slot shows exactly the pixels of
            // its lines drawn alone without any width limit.
            unsigned reference = 0U;
            for (const auto& line : lines) reference += referencePixels(widgets, line, font);
            CHECK(reference == inSlot, "%s %s clipped: %u of %u pixels", kKeys[index], locale, inSlot, reference);
            std::printf("slot %-20s %s M%d %zu Zeile(n) pad %2d Tinte %-6s \"%s\"\n", kKeys[index], locale,
                        isSmall ? 12 : 14, lines.size(), static_cast<int>(pad), widths.c_str(), shown.c_str());
            small += isSmall;
            twoLines += lines.size() == 2U;
            ++checked;
        }
        writeSheet(out + "/slot-labels-" + locale + ".ppm", columns * 84, rows * 44, sheet);
    }
    std::printf("PASS: %u Tastenbeschriftungen (%zu Schluessel x 3 Sprachen), %u in Montserrat 12, %u zweizeilig\n",
                checked, keys, small, twoLines);
}

static fermentation::FermentationUiSnapshot homeSnapshot(device_platform::SensorQuality quality, bool raw,
                                                         bool roles = true, double value = -127.9) {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    if (!roles) return snapshot;
    for (const auto role : {fermentation::FermentationTemperatureRole::CabinetAir,
                            fermentation::FermentationTemperatureRole::Product,
                            fermentation::FermentationTemperatureRole::Cooling}) {
        fermentation::TemperatureView view;
        view.role = role;
        view.quality.quality = quality;
        if (quality != device_platform::SensorQuality::Failed) view.valueCelsius = value;
        if (raw) view.basis = fermentation::TemperatureValueBasis::RawUnqualified;
        snapshot.temperatures.push_back(view);
    }
    return snapshot;
}

static void checkHome(const std::string& out) {
    using device_platform::SensorQuality;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const std::vector<fermentation::FermentationUiSnapshot> states = {
        homeSnapshot(SensorQuality::Valid, false, true, 37.4), homeSnapshot(SensorQuality::Stale, false),
        homeSnapshot(SensorQuality::Failed, false), homeSnapshot(SensorQuality::Valid, true, true, 125.0),
        homeSnapshot(SensorQuality::Valid, false, false)};
    std::vector<std::uint16_t> sheet(static_cast<std::size_t>(kWidth * 3) * kHeight * states.size(), 0U);
    unsigned texts = 0U;
    for (std::size_t column = 0U; column < 3U; ++column) {
        ActiveWidgets widgets;
        lv_obj_clean(root);
        const auto cleansBefore = cleanCalls;
        for (std::size_t row = 0U; row < states.size(); ++row) {
            fermentation::FermentationTouchWorkspace workspace;
            const auto screen = makeRepresentativeScreen(states[row], workspace, packs,
                                                         device_platform::LocaleId{kLocales[column]});
            CHECK(widgets.synchronize(root, screen), "home sync");
            if (row == 0U) CHECK(cleanCalls == cleansBefore + 1U, "first build");
            CHECK(cleanCalls == cleansBefore + 1U, "home state change rebuilt the widgets");
            for (const auto& command : screen.commands) {
                const auto top = command.rect.top;
                if (command.kind != ScreenDrawKind::Text || command.text.empty() ||
                    (top != 66U && top != 84U && top != 102U && top != 152U)) continue;
                int left = 0, right = 0;
                inkExtent(command.text, LV_FONT_DEFAULT, left, right);
                CHECK(left >= -1 && right <= command.rect.width, "home %s ink %d..%d of %u: %s",
                      kLocales[column], left, right, command.rect.width, command.text.c_str());
                ++texts;
                if (column == 0U || row == 4U)
                    std::printf("home %s y=%3u Tinte %3d von %3u \"%s\"\n", kLocales[column], top, right,
                                command.rect.width, command.text.c_str() + (command.text[0] == '\xEF' ? 4 : 0));
            }
            render();
            for (int y = 0; y < kHeight; ++y)
                for (int x = 0; x < kWidth; ++x)
                    sheet[(row * kHeight + y) * kWidth * 3 + column * kWidth + x] = frameBuffer[y * kWidth + x];
        }
    }
    writeSheet(out + "/home-states.ppm", kWidth * 3, static_cast<int>(kHeight * states.size()), sheet);
    std::printf("PASS: Home DE/EN/ES in %zu Zustaenden, %u Texte innerhalb ihrer Rechtecke, kein Neuaufbau bei Zustandswechsel\n",
                states.size(), texts);
}

static void checkUpdatesAndRetry() {
    const auto* fontDefault = LV_FONT_DEFAULT;
    const std::string oneLine = "Start", twoLines14 = "Stop und kuehlen", twoLines12 = "Stop und ausschalten";
    ActiveWidgets widgets;
    lv_obj_clean(root);
    CHECK(widgets.synchronize(root, slotFrame(0U, oneLine)), "initial");
    auto* label = lv_obj_get_child(root, 1);
    CHECK(lv_obj_get_style_pad_top(label, LV_PART_MAIN) == 8, "one line inset");
    CHECK(kSlotLabelTop + 8 == 211, "one default line keeps its height");

    const auto cleans = cleanCalls;
    const auto texts = textSets;
    const auto styles = styleSets;
    const auto pool = poolUsed();
    for (int i = 0; i < 100; ++i) CHECK(widgets.synchronize(root, slotFrame(0U, oneLine)), "steady");
    CHECK(cleanCalls == cleans && textSets == texts && styleSets == styles, "steady frames touched widgets");
    CHECK(poolUsed() == pool, "steady frames changed the pool");
    std::printf("PASS: 100 unveraenderte Frames ohne Setter, ohne Neuaufbau, Pool unveraendert\n");

    CHECK(widgets.synchronize(root, slotFrame(0U, twoLines12)), "to two small lines");
    CHECK(widgets.synchronize(root, slotFrame(0U, oneLine)), "back");
    const auto warm = poolUsed();
    for (const auto* next : {&twoLines14, &twoLines12, &oneLine}) {
        CHECK(widgets.synchronize(root, slotFrame(0U, *next)), "line count change");
        CHECK(cleanCalls == cleans && lv_obj_get_child(root, 1) == label, "line count change rebuilt");
    }
    std::printf("PASS: Textwechsel mit anderer Zeilenzahl und Schrift ohne Neuaufbau; Pool nach dem Zyklus %zu -> %zu B (Host)\n",
                warm, poolUsed());

    struct Injection { const char* name; int property; const char* text; const std::string* from; const std::string* to; const lv_font_t* font; int pad; };
    const Injection injections[] = {
        {"Schrift", LV_STYLE_TEXT_FONT, nullptr, &oneLine, &twoLines12, &lv_font_montserrat_12, 1},
        {"Einzug", LV_STYLE_PAD_TOP, nullptr, &oneLine, &twoLines14, fontDefault, 0},
        {"Text", -1, twoLines12.c_str(), &oneLine, &twoLines12, &lv_font_montserrat_12, 1}};
    for (const auto& injection : injections) {
        ActiveWidgets active;
        lv_obj_clean(root);
        CHECK(active.synchronize(root, slotFrame(0U, *injection.from)), "arrange");
        dropStyleProp = injection.property;
        corruptText = injection.text;
        CHECK(!active.synchronize(root, slotFrame(0U, *injection.to)), "%s: failure accepted", injection.name);
        CHECK(lv_obj_get_child_count(root) == 0U, "%s: partial tree kept", injection.name);
        CHECK(!active.synchronize(root, slotFrame(0U, *injection.to)), "%s: repeated failure accepted", injection.name);
        CHECK(lv_obj_get_child_count(root) == 0U, "%s: partial tree kept", injection.name);
        dropStyleProp = -1;
        corruptText = nullptr;
        CHECK(active.synchronize(root, slotFrame(0U, *injection.to)), "%s: retry", injection.name);
        auto* retried = lv_obj_get_child(root, 1);
        CHECK(std::strcmp(lv_label_get_text(retried), injection.to->c_str()) == 0 &&
              lv_obj_get_style_text_font(retried, LV_PART_MAIN) == injection.font &&
              lv_obj_get_style_pad_top(retried, LV_PART_MAIN) == injection.pad,
              "%s: retry state", injection.name);
        std::printf("PASS: fehlgeschlagene %s-Uebernahme wird abgelehnt, Baum verworfen, Wiederholung stellt Text, Schrift und Einzug her\n",
                    injection.name);
    }

    // The old bottom bar (plain one-line labels) against the fitted one.
    std::size_t bar[2] = {0U, 0U};
    for (int variant = 0; variant < 2; ++variant) {
        ActiveWidgets active;
        lv_obj_clean(root);
        const auto before = poolUsed();
        RepresentativeScreen frame;
        frame.workspace.page = FermentationUiPage::Status;
        for (unsigned slot = 0U; slot < 4U; ++slot) {
            auto one = slotFrame(slot, twoLines12);
            if (variant == 0) {
                one.commands[1].kind = ScreenDrawKind::Text;
                one.commands[1].rect = {static_cast<std::uint16_t>(slot * 80U + 4U), 211U, 68U, 18U};
                one.commands[1].wrapText = false;
            }
            frame.commands.insert(frame.commands.end(), one.commands.begin(), one.commands.end());
        }
        CHECK(active.synchronize(root, frame), "bar");
        bar[variant] = poolUsed() - before;
    }
    std::printf("Pool der Tastenzeile am Host (64 Bit, nur Anhaltspunkt): bisherige Labels %zu B, SlotLabel %zu B, Differenz %td B\n",
                bar[0], bar[1], static_cast<std::ptrdiff_t>(bar[1]) - static_cast<std::ptrdiff_t>(bar[0]));
}

// ---- T222-13: every text command of every page and state -----------------------
// fixed_text_inventory.inc: the finite fixed texts ("page|locale|kind|x|y|w|h|wrap|text").
// dynamic_field_worst_cases.inc: dynamic fields at the worst case of their format, produced by the
// real renderer from extreme inputs ("K|x|w|h|wrap|" and the line above, K = V value or U user data).
// dynamic_text_fields.inc: every dynamic rectangle with its kind and source.
static const char* const kInventory[] = {
#include "fixed_text_inventory.inc"
};
static const char* const kWorstCases[] = {
#include "dynamic_field_worst_cases.inc"
};
struct DynamicField {
    const char* shape;
    char kind;
    const char* source;
};
static const DynamicField kDynamicFields[] = {
#include "dynamic_text_fields.inc"
};

struct InventoryEntry {
    std::string page, locale, kind, text;
    int x = 0, y = 0, w = 0, h = 0;
    bool wrap = false;
    char cls = 'F';  // F fixed, V value at the worst case, U user data
    std::string shape;
};

static std::vector<std::string> splitFields(const std::string& line, int fields, std::size_t& rest) {
    std::vector<std::string> part;
    std::size_t start = 0U;
    for (int field = 0; field < fields; ++field) {
        const auto bar = line.find('|', start);
        CHECK(bar != std::string::npos, "inventory line \"%s\"", line.c_str());
        part.push_back(line.substr(start, bar - start));
        start = bar + 1U;
    }
    rest = start;
    return part;
}

static InventoryEntry parseEntry(const std::string& line, bool worst) {
    InventoryEntry entry;
    std::string body = line;
    if (worst) {
        std::size_t rest = 0U;
        const auto head = splitFields(line, 5, rest);
        entry.cls = head[0][0];
        entry.shape = head[1] + "|" + head[2] + "|" + head[3] + "|" + head[4];
        body = line.substr(rest);
    }
    std::size_t rest = 0U;
    const auto part = splitFields(body, 8, rest);
    entry.page = part[0];
    entry.locale = part[1];
    entry.kind = part[2];
    entry.x = std::stoi(part[3]);
    entry.y = std::stoi(part[4]);
    entry.w = std::stoi(part[5]);
    entry.h = std::stoi(part[6]);
    entry.wrap = part[7] == "1";
    entry.text = body.substr(rest);
    return entry;
}

// The criteria of a dynamic line: its kind from the field table. A shape that is
// only declared as user data (the SSID) is measured as user data in every pass.
static char declaredKind(const InventoryEntry& entry) {
    bool value = false, user = false;
    for (const auto& field : kDynamicFields) {
        if (entry.shape != field.shape) continue;
        (field.kind == 'V' ? value : user) = true;
    }
    CHECK(value || user, "undeclared dynamic field %s", entry.shape.c_str());
    if (value && user) return entry.cls;
    return value ? 'V' : 'U';
}

static unsigned lastFixedLines, lastFixedSize;

// Renders one text command alone and proves: the font follows the rule, every
// line is inside the rectangle and the rectangle height, and no visible pixel
// is lost (the frame holds exactly the pixels of the lines drawn alone). For user
// data the fixed label (the text up to the first ": ") has to be visible in full,
// nothing may be drawn outside the rectangle, and the value may end at the field end.
static void checkEntry(const InventoryEntry& entry, bool user) {
    const std::string& text = entry.text;
    RepresentativeScreen frame;
    frame.workspace.page = FermentationUiPage::StopDialog;
    const bool fitted = entry.kind == "T";
    frame.commands = {{ScreenDrawKind::Fill, {0U, 0U, kWidth, kHeight}, ThemeToken::Canvas},
                      {fitted ? ScreenDrawKind::FittedText : ScreenDrawKind::Text,
                       {static_cast<std::uint16_t>(entry.x), static_cast<std::uint16_t>(entry.y),
                        static_cast<std::uint16_t>(entry.w), static_cast<std::uint16_t>(entry.h)},
                       ThemeToken::TextPrimary, ThemeToken::Canvas, text, {}, entry.wrap}};
    ActiveWidgets widgets;
    lv_obj_clean(root);
    CHECK(widgets.synchronize(root, frame), "sync %s", entry.page.c_str());
    auto* label = lv_obj_get_child(root, 1);
    const auto* font = lv_obj_get_style_text_font(label, LV_PART_MAIN);
    const bool small = font == &lv_font_montserrat_12;
    CHECK(small || font == LV_FONT_DEFAULT, "font of %s", entry.page.c_str());
    CHECK(fitted || !small, "plain text %s in the small font", entry.page.c_str());
    CHECK(lv_obj_get_style_pad_top(label, LV_PART_MAIN) == 0, "inset %s", entry.page.c_str());
    lv_point_t size{};
    lv_text_get_size(&size, text.c_str(), font, 0, 0, entry.w, LV_TEXT_FLAG_NONE);
    const auto lineHeight = lv_font_get_line_height(font);
    const int fieldLines = std::max<int>(1, entry.h / lv_font_get_line_height(LV_FONT_DEFAULT));
    const int lines = std::min(static_cast<int>(size.y / lineHeight), user ? fieldLines : 1000);
    CHECK(lines >= 1 && lines * lineHeight <= std::max<int>(entry.h, lv_font_get_line_height(LV_FONT_DEFAULT)),
          "%s %s: %d lines of %d px in %d px (%dx%d \"%s\")", entry.page.c_str(), entry.locale.c_str(), lines,
          lineHeight, entry.h, entry.x, entry.y, text.c_str());
    if (!entry.wrap && !user)
        CHECK(static_cast<int>(size.y / lineHeight) == 1, "%s %s wraps without wrap flag: \"%s\"", entry.page.c_str(),
              entry.locale.c_str(), text.c_str());
    std::vector<std::string> shown;
    {
        lv_text_attributes_t attributes;
        lv_text_attributes_init(&attributes);
        attributes.max_width = entry.w;
        std::size_t start = 0U;
        while (start < text.size() && static_cast<int>(shown.size()) < (user ? fieldLines : 1000)) {
            const auto length = lv_text_get_next_line(text.c_str() + start, LV_TEXT_LEN_MAX, font, nullptr, &attributes);
            auto line = text.substr(start, length);
            while (!line.empty() && line.back() == ' ') line.pop_back();
            shown.push_back(line);
            start += length;
        }
    }
    for (const auto& line : shown) {
        int left = 0, right = 0;
        inkExtent(line, font, left, right);
        // A glyph box may start 1 px left of its origin without a lit pixel; the pixel
        // comparison below is the authority on the left edge.
        CHECK(left >= -2 && (user || right <= entry.w), "%s %s ink %d..%d of %d px in \"%s\"", entry.page.c_str(),
              entry.locale.c_str(), left, right, entry.w, line.c_str());
    }
    if (user) {
        // The fixed label in full: the text up to and including the first ": ".
        const auto colon = text.find(": ");
        if (colon != std::string::npos) {
            int left = 0, right = 0;
            inkExtent(text.substr(0U, colon + 1U), font, left, right);
            CHECK(right <= entry.w, "%s %s label \"%s\" ink %d of %d px", entry.page.c_str(), entry.locale.c_str(),
                  text.substr(0U, colon + 1U).c_str(), right, entry.w);
        }
    }
    render();
    const auto background = panel565(ThemeToken::Canvas);
    const auto total = litPixels(0, 0, kWidth, kHeight, background);
    const auto inRect = litPixels(entry.x, entry.y, entry.x + entry.w, entry.y + entry.h, background);
    CHECK(total == inRect, "%s %s: pixels outside the rectangle", entry.page.c_str(), entry.locale.c_str());
    unsigned reference = 0U;
    for (const auto& line : shown) {
        lv_obj_clean(root);
        auto* one = lv_label_create(root);
        lv_obj_set_pos(one, 0, 0);
        lv_obj_set_size(one, kWidth, lv_font_get_line_height(font));
        initializeBackground(one);
        lv_label_set_long_mode(one, LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_font(one, font, 0U);
        lv_obj_set_style_text_color(one, color565ToLv(themeColor565(ThemeToken::TextPrimary)), 0U);
        lv_obj_set_style_bg_color(one, color565ToLv(themeColor565(ThemeToken::Canvas)), 0U);
        lv_label_set_text(one, line.c_str());
        render();
        reference += litPixels(0, 0, kWidth, kHeight, background);
    }
    CHECK(user ? total >= reference : reference == total, "%s %s clipped: %u of %u pixels in \"%s\"", entry.page.c_str(),
          entry.locale.c_str(), total, reference, text.c_str());
    lastFixedLines = static_cast<unsigned>(lines);
    lastFixedSize = small ? 12U : 14U;
    lv_obj_clean(root);
}

static void checkFixedTexts() {
    unsigned fixedEntries = 0U, small = 0U, multi = 0U, fitted = 0U, values = 0U, users = 0U;
    std::set<std::string> printed, reachedFields;
    for (const char* raw : kInventory) {
        const auto entry = parseEntry(raw, false);
        checkEntry(entry, false);
        ++fixedEntries;
        fitted += entry.kind == "T";
        small += lastFixedSize == 12U;
        multi += lastFixedLines > 1U;
        if (lastFixedSize == 12U || lastFixedLines > 1U) {
            const auto key = entry.page + entry.locale + entry.text;
            if (printed.insert(key).second)
                std::printf("fest %-7s %s %s M%u %u Zeile(n) %dx%d \"%s\"\n", entry.page.c_str(), entry.locale.c_str(),
                            entry.kind.c_str(), lastFixedSize, lastFixedLines, entry.w, entry.h, entry.text.c_str());
        }
    }
    for (const char* raw : kWorstCases) {
        const auto entry = parseEntry(raw, true);
        const char kind = declaredKind(entry);
        checkEntry(entry, kind == 'U');
        (kind == 'U' ? users : values) += 1U;
        reachedFields.insert(std::string(1U, kind) + "|" + entry.shape);
    }
    // The value edit candidate has at most kMaxValueEditCharacters (8) keypad characters before the
    // unit; the widest digit and the unit are measured in its rectangle.
    {
        InventoryEntry candidate;
        candidate.page = "Seite25";
        candidate.locale = "de";
        candidate.kind = "N";
        candidate.x = 120;
        candidate.y = 40;
        candidate.w = 192;
        candidate.h = 18;
        candidate.shape = "120|192|18|0";
        candidate.text = std::string(8U, '8') + " min";
        checkEntry(candidate, false);
    }
    for (const auto& field : kDynamicFields)
        CHECK(reachedFields.count(std::string(1U, field.kind) + "|" + field.shape) == 1U,
              "dynamic field %s not measured", field.shape);
    std::printf(
        "PASS: %u feste Texte, %zu dynamische Felder (%u Werte im ungünstigsten Fall, %u Nutzerdaten mit sichtbarer Beschriftung), "
        "%u als FittedText, %u in Montserrat 12, %u mehrzeilig\n",
        fixedEntries, std::size(kDynamicFields), values, users, fitted, small, multi);
}

// ---- T222-13 / Plan §7: LVGL pool of the largest pages before and after C4 ----------
// The same frame is built twice with the production widget code: as the model produces it, and
// with every FittedText drawn as the plain Text it was before C4 (no font and inset styles).
static std::size_t poolOfFrame(const RepresentativeScreen& screen) {
    lv_obj_clean(root);
    ActiveWidgets widgets;
    const auto base = poolUsed();
    CHECK(widgets.synchronize(root, screen), "pool frame sync");
    const auto used = poolUsed() - base;
    lv_obj_clean(root);
    return used;
}

static void checkPoolComparison() {
    const auto packs = fermentation::makeFermentationUiTextPacks();
    struct Scenario {
        const char* name;
        fermentation::FermentationUiPage page;
        bool accessPoint;
    };
    const Scenario scenarios[] = {{"Texteingabe (groesste Seite)", FermentationUiPage::TextEdit, false},
                                  {"Diagnose", FermentationUiPage::Diagnostics, false},
                                  {"WLAN mit Zugangsdaten", FermentationUiPage::HeaderNetwork, true},
                                  {"Technik", FermentationUiPage::Technical, false},
                                  {"Home", FermentationUiPage::Home, false}};
    std::size_t largest = 0U;
    for (const auto& scenario : scenarios) {
        for (const char* locale : kLocales) {
            auto snapshot = homeSnapshot(device_platform::SensorQuality::Valid, false, true, 21.5);
            fermentation::FermentationTouchWorkspace workspace;
            workspace.setPage(scenario.page);
            device_platform::NetworkAccessPointInfo accessPoint;
            accessPoint.ssid = "Fermentationsschrank";
            accessPoint.password = std::string(16U, 'A');
            accessPoint.ipv4Address = 0x0104A8C0U;
            auto screen = makeRepresentativeScreen(
                snapshot, workspace, packs, device_platform::LocaleId{locale}, std::nullopt, nullptr,
                device_platform::DeviceUiNetworkStatus::Connected, {},
                scenario.accessPoint ? std::optional<device_platform::NetworkAccessPointInfo>{accessPoint}
                                     : std::nullopt);
            const auto after = poolOfFrame(screen);
            unsigned fitted = 0U;
            for (auto& command : screen.commands) {
                if (command.kind == ScreenDrawKind::FittedText) {
                    command.kind = ScreenDrawKind::Text;
                    command.wrapText = false;
                    ++fitted;
                }
            }
            const auto before = poolOfFrame(screen);
            largest = std::max(largest, after);
            if (std::strcmp(locale, "de") == 0)
                std::printf("pool %-30s %zu Befehle, %u FittedText: vor C4 %zu B, nach C4 %zu B, Differenz %zd B (Host)\n",
                            scenario.name, screen.commands.size(), fitted, before, after,
                            static_cast<std::ptrdiff_t>(after) - static_cast<std::ptrdiff_t>(before));
        }
    }
    std::printf("PASS: LVGL-Pool-Vergleich vor und nach C4 am Host, groesster Frame %zu B\n", largest);
}

static void run(const std::string& out) {
    CHECK(std::strcmp(kWarningSymbol, LV_SYMBOL_WARNING) == 0, "warning symbol");
    lv_init();
    display = lv_display_create(kWidth, kHeight);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, drawBuffer, nullptr, sizeof(drawBuffer), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush);
    root = lv_display_get_screen_active(display);
    lv_obj_set_style_bg_color(root, color565ToLv(themeColor565(ThemeToken::Canvas)), 0U);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0U);
    checkSlotLabels(out);
    checkFixedTexts();
    checkPoolComparison();
    checkHome(out);
    checkUpdatesAndRetry();
}

}  // namespace fermentation::main_ui

int main(int, char** argv) { fermentation::main_ui::run(argv[1]); }
'''

source = work / 'issue222.cpp'
source.write_text(PREFIX + body + SUFFIX)

includes = [repo / 'main', repo / 'test/test_renderer_boundary', lvgl, lvgl / 'include',
            repo / 'lib/device_platform/src', repo / 'lib/fermentation_app/src', cjson]
defines = ['-DLV_CONF_SKIP', '-DAPP_PROFILE_NATIVE=1', '-DCJSON_NESTING_LIMIT=4',
           '-DAPP_TARGET_FLASH_MB=4', '-DAPP_REQUIRE_PSRAM=0', '-DAPP_WEB_OTA_ENABLED=0',
           '-DAPP_REAL_ACTUATORS_ENABLED=0', *flags]
sources = sorted((repo / 'lib/device_platform/src').glob('*.cpp'))
sources += sorted((repo / 'lib/fermentation_app/src').glob('*.cpp'))
sources += [repo / 'main/fermentation_ui_renderer.cpp', repo / 'main/generated/manuengineer_logo_168x24.cpp',
            source, cjson / 'cJSON.c']
objects_dir = work / 'objects'
objects_dir.mkdir(exist_ok=True)


def compile_one(path):
    target = objects_dir / (path.name + '.o')
    compiler = ['gcc', '-std=c11'] if path.suffix == '.c' else ['g++', '-std=gnu++17']
    subprocess.run([*compiler, '-O1', *defines, *[f'-I{d}' for d in includes],
                    '-c', str(path), '-o', str(target)], check=True)
    return str(target)


with concurrent.futures.ThreadPoolExecutor(8) as pool:
    objects = list(pool.map(compile_one, sources))
subprocess.run(['g++', *objects, str(work / 'build/liblvgl.a'),
                '-Wl,--wrap=lv_label_set_text,--wrap=lv_obj_clean,--wrap=lv_obj_set_local_style_prop',
                '-lcrypto', '-lm', '-pthread', '-o', str(work / 'issue222')], check=True)
print('== Issue #222', flush=True)
subprocess.run([str(work / 'issue222'), str(work)], check=True, timeout=120)


def png(ppm):
    data = ppm.read_bytes()
    match = re.match(rb'P6\n(\d+) (\d+)\n255\n', data)
    width, height = int(match[1]), int(match[2])
    raw = data[match.end():]
    rows = b''.join(b'\x00' + raw[y * width * 3:(y + 1) * width * 3] for y in range(height))

    def chunk(kind, payload):
        return struct.pack('>I', len(payload)) + kind + payload + struct.pack('>I', zlib.crc32(kind + payload))

    ppm.with_suffix('.png').write_bytes(
        b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
        + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))


for name in ('slot-labels-de', 'slot-labels-en', 'slot-labels-es', 'home-states'):
    png(work / (name + '.ppm'))
print('Bildboegen: slot-labels-{de,en,es}.png, home-states.png im Arbeitsverzeichnis')
