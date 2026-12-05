from pathlib import Path
import subprocess

repo = Path.cwd()
target = Path('/tmp/pr221-lvgl-headless')
source = (repo / 'main/fermentation_ui_lvgl_renderer.cpp').read_text()
body = source[source.index('namespace fermentation::main_ui {'):source.index('std::uint16_t clampToDisplay')]
prefix = r'''
#include "fermentation_ui_renderer.hpp"
#include "lvgl.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <openssl/sha.h>

constexpr int PSA_SUCCESS = 0;
constexpr int PSA_ALG_SHA_256 = 1;
static int psa_crypto_init() { return PSA_SUCCESS; }
static int psa_hash_compute(int, const unsigned char* data, std::size_t size,
                            unsigned char* digest, std::size_t cap, std::size_t* written) {
    assert(cap == 32);
    SHA256(data, size, digest);
    *written = 32;
    return PSA_SUCCESS;
}

const lv_image_dsc_t manuengineer_logo_168x24{};
static unsigned textSets, cleanCalls, qrSets;
static bool injectLabelFailure, injectQrFailure;
extern "C" void __real_lv_label_set_text(lv_obj_t*, const char*);
extern "C" void __wrap_lv_label_set_text(lv_obj_t* label, const char* text) {
    ++textSets;
    __real_lv_label_set_text(label, text);
    if (injectLabelFailure && std::strcmp(text, "22.0 C") == 0)
        __real_lv_label_set_text(label, "injected");
}
extern "C" void __real_lv_obj_clean(lv_obj_t*);
extern "C" void __wrap_lv_obj_clean(lv_obj_t* root) {
    ++cleanCalls;
    __real_lv_obj_clean(root);
}
extern "C" lv_result_t __real_lv_qrcode_update(lv_obj_t*, const void*, std::uint32_t);
extern "C" lv_result_t __wrap_lv_qrcode_update(lv_obj_t* object, const void* data, std::uint32_t size) {
    ++qrSets;
    if (injectQrFailure) return LV_RESULT_INVALID;
    return __real_lv_qrcode_update(object, data, size);
}
'''
suffix = r'''
}  // namespace

std::uint16_t themeColor565(ThemeToken token) noexcept {
    return token == ThemeToken::StatusWarning ? 0xf800U : 0x07e0U;
}

void printPass(const char* name) { std::printf("PASS: %s\n", name); }

void testWidgets() {
    lv_init();
    auto* display = lv_display_create(320, 240);
    assert(display != nullptr);
    auto* root = lv_display_get_screen_active(display);
    ActiveWidgets widgets;
    RepresentativeScreen frame;
    frame.workspace.page = FermentationUiPage::Technical;
    frame.commands = {
        {ScreenDrawKind::Fill, {0, 0, 320, 80}, ThemeToken::Canvas},
        {ScreenDrawKind::Text, {1, 4, 70, 18}, ThemeToken::TextPrimary,
         ThemeToken::Canvas, "21.4 C"},
        {ScreenDrawKind::Text, {5, 4, 160, 18}, ThemeToken::TextSecondary,
         ThemeToken::Canvas, "role"}
    };
    assert(widgets.synchronize(root, frame));
    auto* a = lv_obj_get_child(root, 1);
    auto* b = lv_obj_get_child(root, 2);
    const auto firstBuild = cleanCalls;
    const auto textBefore = textSets;
    for (int i = 0; i < 100; ++i) assert(widgets.synchronize(root, frame));
    assert(cleanCalls == firstBuild && textSets == textBefore);
    assert(lv_obj_get_child(root, 1) == a && lv_obj_get_child(root, 2) == b);
    printPass("100 repeated frames preserve widget identity and skip setters and rebuilds");

    frame.commands[1].text = "22.0 C";
    frame.commands[1].token = ThemeToken::StatusWarning;
    assert(widgets.synchronize(root, frame));
    assert(lv_obj_get_child(root, 1) == a && lv_obj_get_child(root, 2) == b);
    assert(textSets == textBefore + 1 && cleanCalls == firstBuild);
    assert(std::strcmp(lv_label_get_text(a), "22.0 C") == 0);
    assert(std::strcmp(lv_label_get_text(b), "role") == 0);
    assert(lv_color_eq(lv_obj_get_style_text_color(a, LV_PART_MAIN), color565ToLv(0xf800U)));
    printPass("value and tone update only the affected widget");

    frame.commands.push_back({ScreenDrawKind::PressFeedback, {0, 200, 80, 40}});
    assert(widgets.synchronize(root, frame));
    assert(lv_obj_get_child_count(root) == 4 && lv_obj_get_child(root, 1) == a);
    frame.commands.back().rect.left = 80;
    assert(widgets.synchronize(root, frame));
    frame.commands.pop_back();
    assert(widgets.synchronize(root, frame));
    assert(lv_obj_get_child_count(root) == 3 && cleanCalls == firstBuild);
    printPass("press, moved overlay and release preserve underlying widgets and z-order");

    frame.commands[1].wrapText = true;
    assert(widgets.synchronize(root, frame));
    assert(cleanCalls == firstBuild + 1);
    frame.workspace.page = FermentationUiPage::Diagnostics;
    assert(widgets.synchronize(root, frame));
    assert(cleanCalls == firstBuild + 2);
    printPass("wrap change and page switch rebuild incompatible structures");

    frame.commands[1].text = "21.4 C";
    assert(widgets.synchronize(root, frame));
    frame.commands[1].text = "22.0 C";
    injectLabelFailure = true;
    assert(!widgets.synchronize(root, frame));
    assert(lv_obj_get_child_count(root) == 0);
    injectLabelFailure = false;
    frame.commands[1].text = "21.4 C";
    assert(widgets.synchronize(root, frame));
    assert(std::strcmp(lv_label_get_text(lv_obj_get_child(root, 1)), "21.4 C") == 0);
    printPass("real setter followed by injected mismatch cleans partial frame and retry restores A");

    auto network = frame;
    network.workspace.page = FermentationUiPage::HeaderNetwork;
    network.commands.insert(network.commands.begin() + 2,
        {ScreenDrawKind::QrCode, {154, 32, 164, 164}, ThemeToken::TextPrimary,
         ThemeToken::Canvas, "WIFI:T:WPA;S:test;P:fixture-only;;"});
    assert(widgets.synchronize(root, network));
    auto* qr = lv_obj_get_child(root, 2);
    auto* afterQr = lv_obj_get_child(root, 3);
    const auto encodes = qrSets;
    network.commands[1].text = "IP: 192.0.2.1";
    assert(widgets.synchronize(root, network));
    assert(lv_obj_get_child(root, 2) == qr && qrSets == encodes);
    network.commands[2].text = "WIFI:T:WPA;S:test-2;P:fixture-only;;";
    assert(widgets.synchronize(root, network));
    assert(lv_obj_get_child(root, 2) == qr && qrSets == encodes + 1);
    injectQrFailure = true;
    network.commands[2].text = "WIFI:T:WPA;S:test-3;P:fixture-only;;";
    assert(!widgets.synchronize(root, network));
    auto* fallback = lv_obj_get_child(root, 2);
    assert(lv_obj_check_type(fallback, &lv_label_class));
    assert(std::strcmp(lv_label_get_text(fallback), "QR unavailable") == 0);
    assert(lv_obj_get_child(root, 3) == afterQr);
    assert(!widgets.synchronize(root, network));
    assert(lv_obj_get_child(root, 2) == fallback);
    assert(lv_obj_get_child(root, 3) == afterQr);
    injectQrFailure = false;
    assert(widgets.synchronize(root, network));
    assert(lv_obj_check_type(lv_obj_get_child(root, 2), &lv_qrcode_class));
    assert(lv_obj_get_child(root, 3) == afterQr);
    printPass("QR identity, IP-only no-op, local fallback, repeated failure and recovery");
    network.commands.erase(network.commands.begin() + 2);
    assert(widgets.synchronize(root, network));
    assert(lv_obj_get_child_count(root) == 3);
    printPass("disappearing QR removes its slot");

    lv_display_delete(display);
    lv_deinit();
}

}  // namespace fermentation::main_ui

int main() { fermentation::main_ui::testWidgets(); }
'''
test = target / 'widgets.cpp'
test.write_text(prefix + body + suffix)
lvgl = repo / 'managed_components/lvgl__lvgl'
includes = [repo / 'main', lvgl, lvgl / 'include']
includes += [repo / 'lib/device_platform/src', repo / 'lib/fermentation_app/src']
subprocess.run(['g++','-std=c++17','-DLV_CONF_SKIP','-DLV_USE_QRCODE=1',
                *[f'-I{directory}' for directory in includes],
                str(test), str(target / 'build/liblvgl.a'),
                '-Wl,--wrap=lv_label_set_text,--wrap=lv_obj_clean,--wrap=lv_qrcode_update',
                '-lcrypto','-lm','-pthread','-o',str(target / 'test')],check=True)
subprocess.run([str(target / 'test')], check=True, timeout=10)
