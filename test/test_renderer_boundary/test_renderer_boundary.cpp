#include <unity.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "../../main/fermentation_ui_renderer.hpp"

namespace {

// Draw commands that put text on screen; the bottom slot labels and the fitted
// fixed texts have their own kinds (#222) and belong to every overlap and
// bounds check.
bool isTextual(fermentation::main_ui::ScreenDrawKind kind) {
    return kind == fermentation::main_ui::ScreenDrawKind::Text ||
           kind == fermentation::main_ui::ScreenDrawKind::SlotLabel ||
           kind == fermentation::main_ui::ScreenDrawKind::FittedText;
}

bool hasText(const fermentation::main_ui::RepresentativeScreen& screen,
             std::string_view text) {
    return std::any_of(
        screen.commands.begin(), screen.commands.end(),
        [text](const auto& command) { return command.text == text; });
}

bool overlaps(const device_platform::DisplayRect& left,
              const device_platform::DisplayRect& right) {
    return left.left < right.left + right.width &&
           right.left < left.left + left.width &&
           left.top < right.top + right.height &&
           right.top < left.top + left.height;
}

void assertWithinDisplay(const device_platform::DisplayRect& rect) {
    TEST_ASSERT_LESS_OR_EQUAL_UINT16(320U, rect.left + rect.width);
    TEST_ASSERT_LESS_OR_EQUAL_UINT16(240U, rect.top + rect.height);
}

void test_representative_screen_uses_existing_workspace_and_three_locales() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.service.available = false;
    fermentation::FermentationTouchWorkspace workspace;
    const auto packs = fermentation::makeFermentationUiTextPacks();

    const auto de = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"de"});
    const auto en = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});
    const auto es = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"es"});

    TEST_ASSERT_EQUAL(de.commands.size(), en.commands.size());
    TEST_ASSERT_EQUAL(de.commands.size(), es.commands.size());
    TEST_ASSERT_EQUAL_STRING("DE", de.commands[3].text.c_str());
    TEST_ASSERT_EQUAL_STRING("EN", en.commands[3].text.c_str());
    TEST_ASSERT_EQUAL_STRING("ES", es.commands[3].text.c_str());
    TEST_ASSERT_EQUAL_UINT16(168U, de.commands[2].rect.width);
    TEST_ASSERT_EQUAL_UINT16(24U, de.commands[2].rect.height);
    // The last bottom slot's fill is the second-to-last command; its label
    // is the actual last command since no touch is held (BLOCKER 4: no
    // PressFeedback command without an actual held touch).
    const auto& lastSlotFill = de.commands[de.commands.size() - 2U];
    TEST_ASSERT_EQUAL_UINT16(80U, lastSlotFill.rect.width);
    TEST_ASSERT_EQUAL_UINT16(200U, lastSlotFill.rect.top);
    TEST_ASSERT_EQUAL_STRING("assets/branding/manuengineer/ManuEngineer.svg",
                             de.commands[2].assetPath.c_str());
    TEST_ASSERT_TRUE(de.workspace.bottomSlots[0].enabled);
    TEST_ASSERT_TRUE(de.workspace.bottomSlots[0].label.valid());
}

void test_bottom_press_returns_existing_target() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    const auto target = fermentation::main_ui::targetAt(screen, 20U, 220U);
    TEST_ASSERT_TRUE(target.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::BottomSlot),
        static_cast<int>(target->kind));
    TEST_ASSERT_EQUAL_UINT8(0U, target->slotIndex);

    const auto press = fermentation::main_ui::routePress(workspace, snapshot,
                                                         screen, 20U, 220U);
    TEST_ASSERT_NOT_EQUAL(
        static_cast<int>(device_platform::DeviceUiInteractionOutcome::Ignored),
        static_cast<int>(press.interaction.outcome));
}

void test_network_header_target_matches_rendered_status_icon_rect() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    const auto icon = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::NetworkStatusIcon;
        });
    TEST_ASSERT_TRUE(icon != screen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(220U, icon->rect.left);
    TEST_ASSERT_EQUAL_UINT16(4U, icon->rect.top);
    TEST_ASSERT_EQUAL_UINT16(44U, icon->rect.width);
    TEST_ASSERT_EQUAL_UINT16(18U, icon->rect.height);

    const auto assertNetworkTarget = [&screen](std::uint16_t x,
                                               std::uint16_t y) {
        const auto target = fermentation::main_ui::targetAt(screen, x, y);
        TEST_ASSERT_TRUE(target.has_value());
        TEST_ASSERT_EQUAL(
            static_cast<int>(
                device_platform::DeviceUiTargetKind::HeaderNetwork),
            static_cast<int>(target->kind));
    };
    assertNetworkTarget(220U, 4U);
    assertNetworkTarget(263U, 21U);
    assertNetworkTarget(240U, 12U);

    const auto assertNoTarget = [&screen](std::uint16_t x, std::uint16_t y) {
        TEST_ASSERT_FALSE(
            fermentation::main_ui::targetAt(screen, x, y).has_value());
    };
    assertNoTarget(240U, 3U);
    assertNoTarget(240U, 22U);

    // The language zone (x=176..219, y=0..31) ends right before the unchanged
    // network zone and never reaches the logo (x=4..172).
    const auto assertLanguageTarget = [&screen](std::uint16_t x,
                                                std::uint16_t y) {
        const auto target = fermentation::main_ui::targetAt(screen, x, y);
        TEST_ASSERT_TRUE(target.has_value());
        TEST_ASSERT_EQUAL(
            static_cast<int>(
                device_platform::DeviceUiTargetKind::HeaderLanguage),
            static_cast<int>(target->kind));
    };
    assertLanguageTarget(176U, 0U);
    assertLanguageTarget(200U, 12U);
    assertLanguageTarget(219U, 12U);
    assertLanguageTarget(219U, 31U);
    assertNoTarget(175U, 12U);
    assertNoTarget(100U, 12U);
    assertNoTarget(200U, 32U);
    assertNoTarget(240U, 31U);

    const auto bottom = fermentation::main_ui::targetAt(screen, 20U, 220U);
    TEST_ASSERT_TRUE(bottom.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::BottomSlot),
        static_cast<int>(bottom->kind));
    TEST_ASSERT_EQUAL_UINT8(0U, bottom->slotIndex);
}

void test_empty_home_omits_empty_pager_and_messages_pager_is_rendered() {
    fermentation::FermentationUiSnapshot homeSnapshot;
    homeSnapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace homeWorkspace;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto home = fermentation::main_ui::makeRepresentativeScreen(
        homeSnapshot, homeWorkspace, packs, device_platform::LocaleId{"en"});
    TEST_ASSERT_FALSE(hasText(home, "1/0"));

    auto messagesSnapshot = homeSnapshot;
    fermentation::RuntimeMessage message;
    message.id = 1U;
    message.active = true;
    messagesSnapshot.messages.push_back({message});
    fermentation::FermentationTouchWorkspace messagesWorkspace;
    messagesWorkspace.setPage(fermentation::FermentationUiPage::Messages);
    const auto messages = fermentation::main_ui::makeRepresentativeScreen(
        messagesSnapshot, messagesWorkspace, packs,
        device_platform::LocaleId{"en"});
    TEST_ASSERT_EQUAL_UINT32(1U, messages.workspace.pager.itemCount);
    TEST_ASSERT_TRUE(hasText(messages, "1/1"));

    const auto target = fermentation::main_ui::targetAt(messages, 20U, 220U);
    TEST_ASSERT_TRUE(target.has_value());
}

using fermentation::main_ui::ScreenRenderKey;

// Builds the allocation-free pre-render key for the given visible inputs
// (S4). The catalog identity comes from a default presentation cache, i.e.
// "no copy", unless a test passes its own.
ScreenRenderKey keyFor(
    const fermentation::FermentationUiSnapshot& snapshot,
    const fermentation::FermentationTouchWorkspace& workspace,
    const char* locale = "en",
    std::optional<device_platform::DeviceUiTarget> pressed = std::nullopt,
    device_platform::DeviceUiNetworkStatus network =
        device_platform::DeviceUiNetworkStatus::Unavailable,
    std::optional<std::int64_t> utc = std::nullopt,
    std::uint64_t apFingerprint = 0U,
    const fermentation::FermentationUiPresentationCache& presentation =
        fermentation::FermentationUiPresentationCache{}) {
    return fermentation::main_ui::makeScreenRenderKey(
        snapshot, workspace, device_platform::LocaleId{locale}, pressed,
        presentation, network, utc, apFingerprint);
}

void test_render_key_stable_for_same_snapshot_and_workspace() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;

    TEST_ASSERT_TRUE(keyFor(snapshot, workspace) ==
                     keyFor(snapshot, workspace));
}

void test_render_key_changes_on_workspace_navigation() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;

    const auto home = keyFor(snapshot, workspace);
    workspace.setPage(fermentation::FermentationUiPage::Messages);
    const auto messages = keyFor(snapshot, workspace);

    TEST_ASSERT_FALSE(home == messages);
}

void test_render_key_changes_on_pager_move() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::RuntimeMessage first;
    first.id = 1U;
    first.active = true;
    fermentation::RuntimeMessage second;
    second.id = 2U;
    second.active = true;
    snapshot.messages.push_back({first});
    snapshot.messages.push_back({second});
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Messages);
    const auto packs = fermentation::makeFermentationUiTextPacks();

    const auto beforeMove = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});
    const auto keyBefore = keyFor(snapshot, workspace);
    // Real navigation goes through the existing typed press path (the "down"
    // bottom slot), which is what synchronizes the workspace-local pager with
    // the current item count; calling movePagerDown() directly without a
    // prior press leaves it at its default zero item count.
    const auto press = fermentation::main_ui::routePress(
        workspace, snapshot, beforeMove, 180U, 220U);
    TEST_ASSERT_TRUE(press.navigated);

    TEST_ASSERT_FALSE(keyBefore == keyFor(snapshot, workspace));
}

void test_render_key_changes_on_locale_change() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;

    TEST_ASSERT_FALSE(keyFor(snapshot, workspace, "de") ==
                      keyFor(snapshot, workspace, "en"));
}

void test_no_touch_means_no_press_feedback_command() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    TEST_ASSERT_FALSE(std::any_of(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::PressFeedback;
        }));
}

void test_held_bottom_slot_renders_press_feedback_for_that_slot_only() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    const device_platform::DeviceUiTarget held{
        device_platform::DeviceUiTargetKind::BottomSlot, 2U};
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"}, held);

    const auto feedback = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::PressFeedback;
        });
    TEST_ASSERT_TRUE(feedback != screen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(160U, feedback->rect.left);
}

void test_program_list_page_shows_catalog_program_names() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::ProgramCatalog catalog;
    fermentation::ProgramDocument document;
    document.program.id = "p1";
    document.program.name = "Sauerkraut";
    catalog.programs.push_back(document);
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ProgramList);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"}, std::nullopt, &catalog);

    TEST_ASSERT_TRUE(hasText(screen, "Sauerkraut"));
}

fermentation::ProgramCatalog makeRunnableCatalogForTest() {
    // Mirrors the runnable catalog fixture used by the workspace tests:
    // the factory catalog needs its stage/qualification numbers filled in
    // to pass ValidationPurpose::Runnable, which selectProgram() requires.
    auto catalog = fermentation::makeFactoryProgramCatalog();
    auto& program = catalog.programs.back().program;
    program.name = "Miso";
    program.fermentationStages.front().targetTemperatureCelsius = 25.0;
    program.fermentationStages.front().durationMinutes = 60U;
    program.targetQualification.bandCelsius = 0.5;
    program.targetQualification.durationMinutes = 10U;
    program.maximumTargetReachMinutes = 180U;
    program.productSensorFailure.fallbackDelaySeconds = 60U;
    return catalog;
}

void test_delete_confirmation_page_shows_selected_program_name() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeRunnableCatalogForTest();
    const auto selectedId = catalog.programs.back().program.id;
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram(selectedId, catalog));
    workspace.setPage(
        fermentation::FermentationUiPage::ProgramDeleteConfirmation);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"}, std::nullopt, &catalog);

    TEST_ASSERT_TRUE(hasText(screen, "Miso"));
}

// S1: program list rows. Entries come from the factory catalog plus copies of
// the runnable last program so the three-row window must scroll.
fermentation::ProgramCatalog makeScrollableCatalogForTest() {
    auto catalog = makeRunnableCatalogForTest();
    const auto templateDocument = catalog.programs.back();
    for (std::size_t index = 0U; index < 3U; ++index) {
        auto document = templateDocument;
        document.program.id = "scroll-" + std::to_string(index);
        document.program.name = "Scroll " + std::to_string(index);
        catalog.programs.push_back(std::move(document));
    }
    return catalog;
}

fermentation::main_ui::RepresentativeScreen listScreen(
    const fermentation::FermentationUiSnapshot& snapshot,
    fermentation::FermentationTouchWorkspace& workspace,
    const fermentation::ProgramCatalog& catalog,
    std::optional<device_platform::DeviceUiTarget> pressed = std::nullopt) {
    return fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"}, pressed, &catalog);
}

void test_program_list_rows_are_40px_touch_rows_with_exact_hit_zones() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ProgramList);
    const auto screen = listScreen(snapshot, workspace, catalog);
    const auto& names = screen.workspace.programList;
    TEST_ASSERT_TRUE(names.size() >= 5U);

    // Drawn rows: 304 px wide, 40 px pitch starting at y=64, three visible.
    for (std::size_t row = 0U; row < 3U; ++row) {
        const auto& name = names[row].program.program.name;
        const auto text = std::find_if(
            screen.commands.begin(), screen.commands.end(),
            [&name](const auto& command) { return command.text == name; });
        TEST_ASSERT_TRUE(text != screen.commands.end());
        // Text is vertically centred inside its 40 px row.
        TEST_ASSERT_EQUAL_UINT16(64U + row * 40U + 11U, text->rect.top);
        assertWithinDisplay(text->rect);
    }
    TEST_ASSERT_FALSE(hasText(screen, names[3].program.program.name));

    const auto assertCell = [&screen](std::uint16_t x, std::uint16_t y,
                                      std::uint8_t row) {
        const auto target = fermentation::main_ui::targetAt(screen, x, y);
        TEST_ASSERT_TRUE(target.has_value());
        TEST_ASSERT_EQUAL(
            static_cast<int>(device_platform::DeviceUiTargetKind::ContentCell),
            static_cast<int>(target->kind));
        TEST_ASSERT_EQUAL_UINT8(row, target->row);
        TEST_ASSERT_EQUAL_UINT8(0U, target->column);
    };
    assertCell(8U, 64U, 0U);
    assertCell(311U, 103U, 0U);
    assertCell(8U, 104U, 1U);
    assertCell(160U, 143U, 1U);
    assertCell(8U, 144U, 2U);
    assertCell(311U, 183U, 2U);

    const auto assertNoTarget = [&screen](std::uint16_t x, std::uint16_t y) {
        TEST_ASSERT_FALSE(
            fermentation::main_ui::targetAt(screen, x, y).has_value());
    };
    assertNoTarget(7U, 80U);
    assertNoTarget(312U, 80U);
    assertNoTarget(160U, 63U);
    assertNoTarget(160U, 184U);
    assertNoTarget(160U, 199U);
    // Header and bottom-slot targets are untouched by the rows.
    assertCell(100U, 70U, 0U);
    const auto bottomSlot = fermentation::main_ui::targetAt(screen, 100U, 210U);
    TEST_ASSERT_TRUE(bottomSlot.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::BottomSlot),
        static_cast<int>(bottomSlot->kind));
}

void test_program_list_window_follows_the_pager_and_hits_follow_the_window() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ProgramList);
    auto screen = listScreen(snapshot, workspace, catalog);
    const auto entries = screen.workspace.programList;
    const auto total = entries.size();

    // "down" bottom slot, twice: window becomes entries 2..4.
    for (int step = 0; step < 2; ++step) {
        const auto press = fermentation::main_ui::routePress(
            workspace, snapshot, screen, 180U, 220U, &catalog);
        TEST_ASSERT_TRUE(press.navigated);
        screen = listScreen(snapshot, workspace, catalog);
    }
    TEST_ASSERT_FALSE(hasText(screen, entries[0].program.program.name));
    TEST_ASSERT_FALSE(hasText(screen, entries[1].program.program.name));
    for (std::size_t row = 0U; row < 3U && 2U + row < total; ++row)
        TEST_ASSERT_TRUE(
            hasText(screen, entries[2U + row].program.program.name));

    // Row 2 now selects entry 4 through the real hit-test and press route.
    const auto selected = fermentation::main_ui::routePress(
        workspace, snapshot, screen, 100U, 170U, &catalog);
    TEST_ASSERT_TRUE(selected.navigated);
    TEST_ASSERT_FALSE(selected.action.has_value());
    TEST_ASSERT_EQUAL_STRING(entries[4].program.program.id.c_str(),
                             workspace.selectedProgramId()->c_str());

    // Scrolled to the very end only row 0 is backed by an entry.
    fermentation::FermentationTouchWorkspace tail;
    tail.setPage(fermentation::FermentationUiPage::ProgramList);
    auto tailScreen = listScreen(snapshot, tail, catalog);
    for (std::size_t step = 0U; step + 1U < total; ++step) {
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(
                             tail, snapshot, tailScreen, 180U, 220U, &catalog)
                             .navigated);
        tailScreen = listScreen(snapshot, tail, catalog);
    }
    TEST_ASSERT_TRUE(
        fermentation::main_ui::targetAt(tailScreen, 100U, 70U).has_value());
    TEST_ASSERT_FALSE(
        fermentation::main_ui::targetAt(tailScreen, 100U, 110U).has_value());
}

void test_program_list_hit_rows_exist_only_on_the_program_list_page() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    const auto home = listScreen(snapshot, workspace, catalog);
    TEST_ASSERT_FALSE(
        fermentation::main_ui::targetAt(home, 100U, 80U).has_value());
}

void test_held_program_row_renders_press_feedback_for_that_row_only() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ProgramList);
    const device_platform::DeviceUiTarget held{
        device_platform::DeviceUiTargetKind::ContentCell, 0U, 1U, 0U};
    const auto screen = listScreen(snapshot, workspace, catalog, held);

    std::size_t feedbackCount = 0U;
    for (const auto& command : screen.commands) {
        if (command.kind !=
            fermentation::main_ui::ScreenDrawKind::PressFeedback)
            continue;
        ++feedbackCount;
        TEST_ASSERT_EQUAL_UINT16(8U, command.rect.left);
        TEST_ASSERT_EQUAL_UINT16(104U, command.rect.top);
        TEST_ASSERT_EQUAL_UINT16(304U, command.rect.width);
        TEST_ASSERT_EQUAL_UINT16(40U, command.rect.height);
    }
    TEST_ASSERT_EQUAL_UINT32(1U, static_cast<std::uint32_t>(feedbackCount));

    // The render key distinguishes the held row so the feedback is redrawn.
    const auto otherRow = device_platform::DeviceUiTarget{
        device_platform::DeviceUiTargetKind::ContentCell, 0U, 0U, 0U};
    TEST_ASSERT_FALSE(keyFor(snapshot, workspace, "en", held) ==
                      keyFor(snapshot, workspace, "en", otherRow));
    TEST_ASSERT_FALSE(keyFor(snapshot, workspace, "en", held) ==
                      keyFor(snapshot, workspace, "en"));
}

void test_pager_counter_sits_in_the_title_row_clear_of_the_rows() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ProgramList);
    const auto screen = listScreen(snapshot, workspace, catalog);
    const auto counter = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) { return command.text.rfind("1/", 0U) == 0U; });
    TEST_ASSERT_TRUE(counter != screen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(40U, counter->rect.top);
    TEST_ASSERT_EQUAL_UINT16(248U, counter->rect.left);
    TEST_ASSERT_LESS_OR_EQUAL_UINT16(64U,
                                     counter->rect.top + counter->rect.height);
    assertWithinDisplay(counter->rect);
}

void test_not_startable_program_row_is_dimmed_and_stays_hittable() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    // Factory programs are listed first, so the disabled one is row 0.
    catalog.programs.front().program.enabled = false;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ProgramList);
    const auto screen = listScreen(snapshot, workspace, catalog);
    const auto& first = screen.workspace.programList.front();
    TEST_ASSERT_FALSE(first.startable);
    const auto text =
        std::find_if(screen.commands.begin(), screen.commands.end(),
                     [&first](const auto& command) {
                         return command.text == first.program.program.name;
                     });
    TEST_ASSERT_TRUE(text != screen.commands.end());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::ThemeToken::TextSecondary),
        static_cast<int>(text->token));
    // Administration must still reach it: the row is hittable.
    const auto target = fermentation::main_ui::targetAt(screen, 100U, 80U);
    TEST_ASSERT_TRUE(target.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::ContentCell),
        static_cast<int>(target->kind));
}

void test_program_summary_names_the_reason_of_a_not_startable_program() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    catalog.programs.back().program.enabled = false;
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(
        workspace.selectProgram(catalog.programs.back().program.id, catalog));
    const auto screen = listScreen(snapshot, workspace, catalog);
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto expected = device_platform::resolveText(
        packs, device_platform::LocaleId{"en"},
        fermentation::fermentationTextKey("program-disabled"));
    TEST_ASSERT_TRUE(hasText(screen, expected.value));
}

// S2: message rows and detail.
fermentation::FermentationUiSnapshot snapshotWithMessagesForRender(
    std::size_t count) {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const std::array<fermentation::MessageCode, 5U> codes{
        fermentation::MessageCode::ProductInsertionRequested,
        fermentation::MessageCode::RunAborted,
        fermentation::MessageCode::SafetyFault,
        fermentation::MessageCode::RecoveryPending,
        fermentation::MessageCode::RunCompleted};
    for (std::size_t index = 0U; index < count; ++index) {
        fermentation::RuntimeMessage message;
        message.id = static_cast<std::uint32_t>(21U + index);
        message.code = codes[index % codes.size()];
        message.active = true;
        snapshot.messages.push_back({message});
    }
    return snapshot;
}

std::string textFor(const char* key, const char* locale) {
    return device_platform::resolveText(
               fermentation::makeFermentationUiTextPacks(),
               device_platform::LocaleId{locale},
               fermentation::fermentationTextKey(key))
        .value;
}

void test_message_list_rows_are_hittable_and_follow_the_pager_window() {
    auto snapshot = snapshotWithMessagesForRender(5U);
    snapshot.messages[0].message.acknowledged = true;
    snapshot.messages[1].message.acousticMuted = true;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Messages);
    auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    TEST_ASSERT_TRUE(hasText(screen, "Insert product"));
    TEST_ASSERT_TRUE(hasText(screen, "Run aborted"));
    TEST_ASSERT_TRUE(hasText(screen, "Safety fault"));
    TEST_ASSERT_FALSE(hasText(screen, "Recovery pending"));
    // Row state: acknowledged / muted entries show their state at the right.
    TEST_ASSERT_TRUE(hasText(screen, "Acknowledged"));
    TEST_ASSERT_TRUE(hasText(screen, "Muted"));
    const auto state = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) { return command.text == "Acknowledged"; });
    TEST_ASSERT_EQUAL_UINT16(212U, state->rect.left);
    TEST_ASSERT_EQUAL_UINT16(75U, state->rect.top);

    const auto row2 = fermentation::main_ui::targetAt(screen, 100U, 150U);
    TEST_ASSERT_TRUE(row2.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::ContentCell),
        static_cast<int>(row2->kind));
    TEST_ASSERT_EQUAL_UINT8(2U, row2->row);
    TEST_ASSERT_FALSE(
        fermentation::main_ui::targetAt(screen, 100U, 184U).has_value());

    // Scroll by two via the real bottom slot; the window becomes 2..4 and row
    // 2 selects the fifth message (canonical id 25).
    for (int step = 0; step < 2; ++step) {
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(workspace, snapshot,
                                                           screen, 180U, 220U)
                             .navigated);
        screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
            device_platform::LocaleId{"en"});
    }
    TEST_ASSERT_FALSE(hasText(screen, "Insert product"));
    TEST_ASSERT_TRUE(hasText(screen, "Run completed"));
    const auto selected = fermentation::main_ui::routePress(workspace, snapshot,
                                                            screen, 100U, 170U);
    TEST_ASSERT_TRUE(selected.navigated);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::FermentationUiPage::MessageDetail),
        static_cast<int>(workspace.page()));
    TEST_ASSERT_EQUAL_UINT32(25U, *workspace.view(snapshot).selectedMessageId);

    // The held row is drawn as press feedback for that row only.
    fermentation::FermentationTouchWorkspace other;
    other.setPage(fermentation::FermentationUiPage::Messages);
    const device_platform::DeviceUiTarget held{
        device_platform::DeviceUiTargetKind::ContentCell, 0U, 1U, 0U};
    const auto feedbackScreen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, other, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"}, held);
    const auto feedback = std::find_if(
        feedbackScreen.commands.begin(), feedbackScreen.commands.end(),
        [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::PressFeedback;
        });
    TEST_ASSERT_TRUE(feedback != feedbackScreen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(104U, feedback->rect.top);
}

void test_empty_message_list_has_no_hittable_rows() {
    const auto snapshot = snapshotWithMessagesForRender(0U);
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Messages);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    TEST_ASSERT_FALSE(
        fermentation::main_ui::targetAt(screen, 100U, 80U).has_value());
}

void test_message_detail_shows_code_class_and_state_in_all_locales() {
    auto snapshot = snapshotWithMessagesForRender(1U);
    snapshot.messages[0].message.code =
        fermentation::MessageCode::TargetReachTimeExceeded;
    snapshot.messages[0].message.messageClass =
        fermentation::MessageClass::ProcessWarning;
    snapshot.messages[0].message.acknowledged = true;
    snapshot.messages[0].message.acousticMuted = true;
    for (const char* locale : {"en", "de", "es"}) {
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(fermentation::FermentationUiPage::Messages);
        TEST_ASSERT_TRUE(
            workspace
                .press(snapshot,
                       {device_platform::DeviceUiTargetKind::ContentCell, 0U,
                        0U, 0U})
                .navigated);
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
            device_platform::LocaleId{locale});
        for (const char* key : {"message-target-reach-time-exceeded",
                                "message-class-process-warning",
                                "message-acknowledged", "message-muted"}) {
            const auto text = textFor(key, locale);
            TEST_ASSERT_TRUE(!text.empty());
            TEST_ASSERT_TRUE(text.find("fermentation") == std::string::npos);
            TEST_ASSERT_TRUE(hasText(screen, text));
        }
    }

    // A selection that is not in the snapshot draws no detail text.
    fermentation::FermentationTouchWorkspace stale;
    stale.setPage(fermentation::FermentationUiPage::MessageDetail);
    stale.setSelectedMessage(999U);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, stale, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    TEST_ASSERT_FALSE(hasText(screen, textFor("message-acknowledged", "en")));
}

void test_every_message_code_and_class_has_localized_text() {
    using fermentation::MessageClass;
    using fermentation::MessageCode;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    for (const char* locale : {"en", "de", "es"}) {
        for (const auto code :
             {MessageCode::ProductInsertionRequested,
              MessageCode::TargetReachTimeExceeded,
              MessageCode::UserDecisionRequired, MessageCode::RunCompleted,
              MessageCode::RunAborted, MessageCode::RecoveryPending,
              MessageCode::SafetyFault}) {
            const auto key = fermentation::messageCodeTextKey(code);
            const auto result = device_platform::resolveText(
                packs, device_platform::LocaleId{locale}, key);
            TEST_ASSERT_TRUE(result.value != key.visibleTechnicalKey());
        }
        for (const auto messageClass :
             {MessageClass::Information, MessageClass::ProcessWarning,
              MessageClass::Recovery, MessageClass::DecisionRequired,
              MessageClass::SafetyFault}) {
            const auto key = fermentation::messageClassTextKey(messageClass);
            const auto result = device_platform::resolveText(
                packs, device_platform::LocaleId{locale}, key);
            TEST_ASSERT_TRUE(result.value != key.visibleTechnicalKey());
        }
    }
}

// S3: language page rows.
void test_language_page_rows_show_endonyms_mark_the_active_language_and_hit() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.revisions.expectedUserConfigurationRevision =
        fermentation::UserConfigurationRevision{3U};
    for (const char* locale : {"en", "de", "es"}) {
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(fermentation::FermentationUiPage::HeaderLanguage);
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
            device_platform::LocaleId{locale});
        TEST_ASSERT_TRUE(hasText(screen, "Deutsch"));
        TEST_ASSERT_TRUE(hasText(screen, "English"));
        TEST_ASSERT_TRUE(hasText(screen, "Espanol"));
        // No pager counter on a page without scrolling.
        TEST_ASSERT_FALSE(hasText(screen, "1/3"));

        // Exactly the active language row is drawn as the selected row.
        const std::array<const char*, 3U> order{"de", "en", "es"};
        for (std::size_t row = 0U; row < order.size(); ++row) {
            const auto fill = std::find_if(
                screen.commands.begin(), screen.commands.end(),
                [row](const auto& command) {
                    return command.kind ==
                               fermentation::main_ui::ScreenDrawKind::Fill &&
                           command.rect.left == 8U &&
                           command.rect.top == 64U + row * 40U &&
                           command.rect.width == 304U;
                });
            TEST_ASSERT_TRUE(fill != screen.commands.end());
            const bool active = std::string{locale} == order[row];
            TEST_ASSERT_EQUAL(
                static_cast<int>(
                    active ? device_platform::ThemeToken::PrimaryAction
                           : device_platform::ThemeToken::Surface),
                static_cast<int>(fill->token));
        }
    }
}

void test_language_page_row_hit_issues_the_language_intent() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderLanguage);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    const std::array<const char*, 3U> order{"de", "en", "es"};
    for (std::size_t row = 0U; row < order.size(); ++row) {
        const auto target = fermentation::main_ui::targetAt(
            screen, 100U, static_cast<std::uint16_t>(70U + row * 40U));
        TEST_ASSERT_TRUE(target.has_value());
        TEST_ASSERT_EQUAL(
            static_cast<int>(device_platform::DeviceUiTargetKind::ContentCell),
            static_cast<int>(target->kind));
        TEST_ASSERT_EQUAL_UINT8(static_cast<std::uint8_t>(row), target->row);
    }
    // Below the third row there is no fourth language row.
    TEST_ASSERT_FALSE(
        fermentation::main_ui::targetAt(screen, 100U, 190U).has_value());
    const auto press = fermentation::main_ui::routePress(workspace, snapshot,
                                                         screen, 100U, 150U);
    TEST_ASSERT_TRUE(press.setDisplayLanguage.has_value());
    TEST_ASSERT_EQUAL_STRING("es",
                             press.setDisplayLanguage->languageId.c_str());
    // The existing header zones still resolve as before (regression).
    const auto language = fermentation::main_ui::targetAt(screen, 176U, 0U);
    TEST_ASSERT_TRUE(language.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::HeaderLanguage),
        static_cast<int>(language->kind));
    const auto network = fermentation::main_ui::targetAt(screen, 220U, 4U);
    TEST_ASSERT_TRUE(network.has_value());
    TEST_ASSERT_EQUAL(
        static_cast<int>(device_platform::DeviceUiTargetKind::HeaderNetwork),
        static_cast<int>(network->kind));
}

void test_language_texts_exist_in_every_pack() {
    for (const char* locale : {"en", "de", "es"}) {
        TEST_ASSERT_EQUAL_STRING("Deutsch",
                                 textFor("language-de", locale).c_str());
        TEST_ASSERT_EQUAL_STRING("English",
                                 textFor("language-en", locale).c_str());
        TEST_ASSERT_EQUAL_STRING("Espanol",
                                 textFor("language-es", locale).c_str());
    }
}

void test_language_failure_message_is_drawn_below_the_rows() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderLanguage);
    workspace.noteDisplayLanguageOutcome(false);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    const auto text = textFor("language-change-failed", "en");
    const auto message = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [&text](const auto& command) { return command.text == text; });
    TEST_ASSERT_TRUE(message != screen.commands.end());
    // Below the three drawn rows (end y=182) and not into the bottom slots.
    TEST_ASSERT_EQUAL_UINT16(182U, message->rect.top);
    TEST_ASSERT_LESS_OR_EQUAL_UINT16(200U,
                                     message->rect.top + message->rect.height);
    assertWithinDisplay(message->rect);
}

void test_service_page_shows_blocked_reason() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.service.available = false;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Service);
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});

    const auto expected = device_platform::resolveText(
        packs, device_platform::LocaleId{"en"},
        fermentation::fermentationTextKey("service-locked"));
    TEST_ASSERT_TRUE(hasText(screen, expected.value));
}

void test_home_service_status_uses_compact_locale_projection() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.service.available = false;
    fermentation::FermentationTouchWorkspace workspace;
    const auto packs = fermentation::makeFermentationUiTextPacks();

    for (const auto locale : {"de", "en", "es"}) {
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs, device_platform::LocaleId{locale});
        const auto expected = device_platform::resolveText(
            packs, device_platform::LocaleId{locale},
            fermentation::fermentationTextKey("service-home-locked"));
        const auto expectedValue =
            std::string_view{locale} == "de"
                ? "Service aus"
                : (std::string_view{locale} == "en" ? "Service off"
                                                    : "Servicio off");
        TEST_ASSERT_EQUAL_STRING(expectedValue, expected.value.c_str());
        TEST_ASSERT_TRUE(hasText(screen, expected.value));
        TEST_ASSERT_FALSE(hasText(
            screen, device_platform::resolveText(
                        packs, device_platform::LocaleId{locale},
                        fermentation::fermentationTextKey("service-locked"))
                        .value));
    }
}

void test_recovery_page_shows_unavailable_capability_count() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Recovery;
    snapshot.home.processState = fermentation::ProcessState::SafeBoot;
    snapshot.recovery.mode =
        fermentation::RecoveryViewMode::FallbackSelectionRequired;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Recovery);
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});

    const auto expected = device_platform::resolveText(
        packs, device_platform::LocaleId{"en"},
        fermentation::fermentationTextKey("unavailable"));
    TEST_ASSERT_TRUE(hasText(screen, expected.value + " 4"));
}

void test_clock_text_dash_when_untrusted() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    TEST_ASSERT_EQUAL_STRING("--:--", screen.clockText.c_str());
}

device_platform::TimeZoneRule zurichRule() {
    return device_platform::findTimeZoneRule("Europe/Zurich").value();
}

std::string clockTextFor(std::optional<std::int64_t> utc,
                         const device_platform::TimeZoneRule& rule) {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const device_platform::ClockViewInput clock{
        utc, device_platform::TimeZoneId{"Europe/Zurich"}, rule};
    return fermentation::main_ui::makeRepresentativeScreen(
               snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
               device_platform::LocaleId{"en"}, std::nullopt, nullptr,
               device_platform::DeviceUiNetworkStatus::Unavailable, clock)
        .clockText;
}

void test_clock_text_shows_zurich_local_time_not_utc() {
    // 2026-01-01 00:00:00Z is 01:00 in Europe/Zurich (CET), not 00:00.
    TEST_ASSERT_EQUAL_STRING("01:00",
                             clockTextFor(1767225600, zurichRule()).c_str());
    // Summer: 2026-07-01 00:00:00Z is 02:00 (CEST).
    TEST_ASSERT_EQUAL_STRING("02:00",
                             clockTextFor(1782864000, zurichRule()).c_str());
}

void test_clock_text_follows_the_dst_boundary() {
    // 2026-03-29 01:00:00Z is the spring transition.
    TEST_ASSERT_EQUAL_STRING("01:59",
                             clockTextFor(1774745999, zurichRule()).c_str());
    TEST_ASSERT_EQUAL_STRING("03:00",
                             clockTextFor(1774746000, zurichRule()).c_str());
    // 2026-10-25 01:00:00Z is the autumn transition.
    TEST_ASSERT_EQUAL_STRING("02:59",
                             clockTextFor(1792889999, zurichRule()).c_str());
    TEST_ASSERT_EQUAL_STRING("02:00",
                             clockTextFor(1792890000, zurichRule()).c_str());
}

void test_clock_text_dash_without_trusted_utc_even_with_a_zone_rule() {
    TEST_ASSERT_EQUAL_STRING("--:--",
                             clockTextFor(std::nullopt, zurichRule()).c_str());
}

void test_clock_text_dash_when_local_time_owner_yields_no_result() {
    // Trusted UTC is present but the zone rule is unavailable (default): the
    // owner returns no local time, and UTC is never shown as a fallback.
    TEST_ASSERT_EQUAL_STRING(
        "--:--", clockTextFor(3661, device_platform::TimeZoneRule{}).c_str());
    // Negative UTC is not representable by the owner either.
    TEST_ASSERT_EQUAL_STRING("--:--", clockTextFor(-1, zurichRule()).c_str());
}

void test_header_clock_hit_zone_edges_do_not_overlap_network_or_language() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    const auto kindAt = [&screen](std::uint16_t x, std::uint16_t y) {
        const auto target = fermentation::main_ui::targetAt(screen, x, y);
        return target.has_value() ? static_cast<int>(target->kind) : -1;
    };
    const auto clock =
        static_cast<int>(device_platform::DeviceUiTargetKind::HeaderClock);
    const auto network =
        static_cast<int>(device_platform::DeviceUiTargetKind::HeaderNetwork);

    // x=263 is still the (unchanged) network zone, x=264 starts the clock.
    TEST_ASSERT_EQUAL_INT(network, kindAt(263U, 12U));
    TEST_ASSERT_EQUAL_INT(clock, kindAt(264U, 12U));
    TEST_ASSERT_EQUAL_INT(clock, kindAt(319U, 12U));
    TEST_ASSERT_EQUAL_INT(-1, kindAt(320U, 12U));
    // Full header height y=0..31; y=32 is below the header.
    TEST_ASSERT_EQUAL_INT(clock, kindAt(264U, 0U));
    TEST_ASSERT_EQUAL_INT(clock, kindAt(319U, 31U));
    TEST_ASSERT_EQUAL_INT(-1, kindAt(264U, 32U));
    // The language zone ends at x=219 and is unchanged.
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(device_platform::DeviceUiTargetKind::HeaderLanguage),
        kindAt(219U, 12U));
}

void test_tapping_the_header_clock_opens_the_clock_screen() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto home = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});

    const auto press =
        fermentation::main_ui::routePress(workspace, snapshot, home, 300U, 12U);
    TEST_ASSERT_TRUE(press.navigated);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::FermentationUiPage::HeaderClock),
        static_cast<int>(workspace.page()));
}

void test_header_clock_page_shows_trust_zone_and_local_time() {
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const struct {
        const char* locale;
        const char* trusted;
        const char* notTrusted;
    } expectations[] = {
        {"en", "Time trusted", "Time not trusted"},
        {"de", "Zeit vertrauenswuerdig", "Zeit nicht vertrauenswuerdig"},
        {"es", "Hora fiable", "Hora no fiable"},
    };
    for (const auto& expected : expectations) {
        fermentation::FermentationUiSnapshot snapshot;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(fermentation::FermentationUiPage::HeaderClock);
        const device_platform::ClockViewInput trusted{
            1782864000, device_platform::TimeZoneId{"Europe/Zurich"},
            zurichRule()};
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs,
            device_platform::LocaleId{expected.locale}, std::nullopt, nullptr,
            device_platform::DeviceUiNetworkStatus::Unavailable, trusted);
        TEST_ASSERT_TRUE(hasText(screen, expected.trusted));
        TEST_ASSERT_FALSE(hasText(screen, expected.notTrusted));
        TEST_ASSERT_TRUE(hasText(screen, "Europe/Zurich"));
        // Header and screen both show the same local time (02:00, not UTC).
        std::size_t clockTexts = 0U;
        for (const auto& command : screen.commands) {
            if (command.text == "02:00") ++clockTexts;
            TEST_ASSERT_TRUE(command.text != "00:00");
        }
        TEST_ASSERT_EQUAL_UINT32(2U, static_cast<std::uint32_t>(clockTexts));

        // Without trusted UTC the page says so and shows no clock value.
        const device_platform::ClockViewInput untrusted{
            std::nullopt, device_platform::TimeZoneId{"Europe/Zurich"},
            zurichRule()};
        const auto dash = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs,
            device_platform::LocaleId{expected.locale}, std::nullopt, nullptr,
            device_platform::DeviceUiNetworkStatus::Unavailable, untrusted);
        TEST_ASSERT_TRUE(hasText(dash, expected.notTrusted));
        TEST_ASSERT_FALSE(hasText(dash, expected.trusted));
        TEST_ASSERT_TRUE(hasText(dash, "--:--"));
    }
}

void test_render_key_includes_the_prepared_zone_rule() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    fermentation::FermentationUiPresentationCache withoutRule;
    fermentation::FermentationUiPresentationCache withRule;
    withRule.update(false, {}, [] {
        fermentation::FermentationUiPresentationSource source;
        source.timeZoneRule = zurichRule();
        return std::optional<fermentation::FermentationUiPresentationSource>{
            source};
    });

    TEST_ASSERT_FALSE(
        keyFor(snapshot, workspace, "en", std::nullopt,
               device_platform::DeviceUiNetworkStatus::Unavailable, 1782864000,
               0U, withoutRule) ==
        keyFor(snapshot, workspace, "en", std::nullopt,
               device_platform::DeviceUiNetworkStatus::Unavailable, 1782864000,
               0U, withRule));
}

void test_network_status_icon_changes_token_and_has_r1_line_height() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto connected = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        std::nullopt, nullptr,
        device_platform::DeviceUiNetworkStatus::Connected);
    const auto unavailable = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        std::nullopt, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable);

    const auto findIcon = [](const auto& screen) {
        return std::find_if(
            screen.commands.begin(), screen.commands.end(),
            [](const auto& command) {
                return command.kind ==
                       fermentation::main_ui::ScreenDrawKind::NetworkStatusIcon;
            });
    };
    const auto connectedIcon = findIcon(connected);
    const auto unavailableIcon = findIcon(unavailable);
    TEST_ASSERT_TRUE(connectedIcon != connected.commands.end());
    TEST_ASSERT_TRUE(unavailableIcon != unavailable.commands.end());
    TEST_ASSERT_EQUAL_UINT16(
        fermentation::main_ui::RepresentativeScreen::kTextLineHeight,
        connectedIcon->rect.height);
    TEST_ASSERT_FALSE(connectedIcon->token == unavailableIcon->token);
}

void test_all_single_line_commands_have_r1_text_line_height() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    for (const auto& command : screen.commands) {
        if (isTextual(command.kind) ||
            command.kind ==
                fermentation::main_ui::ScreenDrawKind::NetworkStatusIcon) {
            TEST_ASSERT_TRUE(
                command.rect.height >=
                fermentation::main_ui::RepresentativeScreen::kTextLineHeight);
        }
    }
}

void test_theme_is_sourced_from_canonical_r1_catalog() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    const auto buildCatalog =
        fermentation::makeFermentationR1DeviceUiBuildCatalog();
    TEST_ASSERT_TRUE(screen.theme.id == buildCatalog.defaultTheme);
    TEST_ASSERT_FALSE(screen.theme.declaredTokens.empty());
}

void test_render_key_changes_on_network_status_and_clock() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto unavailable = keyFor(snapshot, workspace);
    const auto connected =
        keyFor(snapshot, workspace, "en", std::nullopt,
               device_platform::DeviceUiNetworkStatus::Connected);
    const auto clocked =
        keyFor(snapshot, workspace, "en", std::nullopt,
               device_platform::DeviceUiNetworkStatus::Unavailable, 3661);

    TEST_ASSERT_FALSE(unavailable == connected);
    TEST_ASSERT_FALSE(unavailable == clocked);
    // The visible clock is HH:MM, so seconds within one minute must not
    // redraw, while the next minute must.
    TEST_ASSERT_TRUE(clocked ==
                     keyFor(snapshot, workspace, "en", std::nullopt,
                            device_platform::DeviceUiNetworkStatus::Unavailable,
                            3661 + 30));
    TEST_ASSERT_FALSE(
        clocked == keyFor(snapshot, workspace, "en", std::nullopt,
                          device_platform::DeviceUiNetworkStatus::Unavailable,
                          3661 + 60));
}

void test_render_key_unchanged_workspace_remains_equal() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;

    TEST_ASSERT_TRUE(keyFor(snapshot, workspace) ==
                     keyFor(snapshot, workspace));
}

void test_render_key_changes_when_manual_holding_values_are_staged() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ManualHolding);
    const auto packs = fermentation::makeFermentationUiTextPacks();

    const auto beforeValues = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});
    TEST_ASSERT_FALSE(beforeValues.workspace.bottomSlots[2].enabled);
    const auto keyBefore = keyFor(snapshot, workspace);

    workspace.setManualHoldingValues(
        fermentation::FermentationUiManualRunPlanValues{});
    // Staged values alone do not enable the start: the technical limits have
    // no owner (O5). The render key still reflects the staged change.
    const auto afterValues = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});
    TEST_ASSERT_FALSE(afterValues.workspace.bottomSlots[2].enabled);

    TEST_ASSERT_FALSE(keyBefore == keyFor(snapshot, workspace));
}

void test_render_key_changes_when_program_edit_candidate_enables_save() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    auto catalog = makeRunnableCatalogForTest();
    TEST_ASSERT_TRUE(
        workspace.selectProgram(catalog.programs.back().program.id, catalog));
    workspace.setPage(fermentation::FermentationUiPage::ProgramEdit);
    const auto packs = fermentation::makeFermentationUiTextPacks();

    const auto beforeCandidate =
        fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs, device_platform::LocaleId{"en"},
            std::nullopt, &catalog);
    TEST_ASSERT_FALSE(beforeCandidate.workspace.bottomSlots[3].enabled);
    const auto keyBefore = keyFor(snapshot, workspace);

    workspace.setProgramEditCandidate(catalog.programs.back());
    const auto afterCandidate = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        std::nullopt, &catalog);
    TEST_ASSERT_TRUE(afterCandidate.workspace.bottomSlots[3].enabled);

    TEST_ASSERT_FALSE(keyBefore == keyFor(snapshot, workspace));
}

// Branding FOLLOW-UP layout proof: the Logo command's rect must be exactly
// the generated asset's native 168x24 size (no stretch/crop - see
// scripts/generate_branding_asset.py) and must not overlap the DE/EN/ES,
// WLAN or clock header boxes. This is a pure command-rect check; it needs
// no LVGL/LVGL image asset to run natively.
void test_logo_command_is_native_size_and_does_not_overlap_header_boxes() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});

    const auto logo = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) {
            return command.kind == fermentation::main_ui::ScreenDrawKind::Logo;
        });
    TEST_ASSERT_TRUE(logo != screen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(168U, logo->rect.width);
    TEST_ASSERT_EQUAL_UINT16(24U, logo->rect.height);

    const auto overlapsLogo =
        [&logo](const device_platform::DisplayRect& other) {
            const auto logoRight = logo->rect.left + logo->rect.width;
            const auto logoBottom = logo->rect.top + logo->rect.height;
            const auto otherRight = other.left + other.width;
            const auto otherBottom = other.top + other.height;
            return logo->rect.left < otherRight && other.left < logoRight &&
                   logo->rect.top < otherBottom && other.top < logoBottom;
        };
    std::size_t headerBoxesChecked = 0U;
    for (const auto& command : screen.commands) {
        if (command.rect.top != logo->rect.top || &command == &*logo) continue;
        // Every other command sharing the logo's header row must not
        // overlap it (the DE/EN/ES, WLAN and clock boxes all sit at the
        // same top=4U row per fermentation_ui_renderer.cpp).
        TEST_ASSERT_FALSE(overlapsLogo(command.rect));
        ++headerBoxesChecked;
    }
    TEST_ASSERT_TRUE(headerBoxesChecked >= 3U);
}

void test_network_page_projects_softap_data_only_in_local_display_model() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.network.currentMode = device_platform::NetworkMode::HOME_WIFI;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderNetwork);
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const device_platform::NetworkAccessPointInfo accessPoint{
        "Fermentationsschrank", "ACDEFHJKMNPQRTU3", 0x0104A8C0U};
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        std::nullopt, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, accessPoint);

    TEST_ASSERT_TRUE(hasText(screen, "Home WiFi"));
    TEST_ASSERT_TRUE(hasText(screen, "SSID: Fermentationsschrank"));
    TEST_ASSERT_TRUE(hasText(screen, "Password: ACDEFHJKMNPQRTU3"));
    TEST_ASSERT_TRUE(hasText(screen, "IP: 192.168.4.1"));
    const auto qr =
        std::find_if(screen.commands.begin(), screen.commands.end(),
                     [](const auto& command) {
                         return command.kind ==
                                fermentation::main_ui::ScreenDrawKind::QrCode;
                     });
    TEST_ASSERT_TRUE(qr != screen.commands.end());
    TEST_ASSERT_EQUAL_STRING(
        "WIFI:T:WPA;S:Fermentationsschrank;P:ACDEFHJKMNPQRTU3;;",
        qr->text.c_str());
    TEST_ASSERT_EQUAL_UINT16(156U, qr->rect.left);
    TEST_ASSERT_EQUAL_UINT16(34U, qr->rect.top);
    TEST_ASSERT_EQUAL_UINT16(164U, qr->rect.width);
    TEST_ASSERT_EQUAL_UINT16(164U, qr->rect.height);
    TEST_ASSERT_TRUE(qr->text.find("http") == std::string::npos);
    TEST_ASSERT_TRUE(qr->text.find("192.168.4.1") == std::string::npos);
    TEST_ASSERT_NOT_EQUAL(0U, screen.localNetworkInfoFingerprint);
    const auto ssid =
        std::find_if(screen.commands.begin(), screen.commands.end(),
                     [](const auto& command) {
                         return command.text == "SSID: Fermentationsschrank";
                     });
    const auto password =
        std::find_if(screen.commands.begin(), screen.commands.end(),
                     [](const auto& command) {
                         return command.text == "Password: ACDEFHJKMNPQRTU3";
                     });
    TEST_ASSERT_TRUE(ssid != screen.commands.end());
    TEST_ASSERT_TRUE(password != screen.commands.end());
    TEST_ASSERT_TRUE(ssid->wrapText);
    TEST_ASSERT_TRUE(password->wrapText);
    TEST_ASSERT_EQUAL_UINT16(8U, ssid->rect.left);
    TEST_ASSERT_EQUAL_UINT16(72U, ssid->rect.top);
    TEST_ASSERT_EQUAL_UINT16(140U, ssid->rect.width);
    TEST_ASSERT_EQUAL_UINT16(36U, ssid->rect.height);
    TEST_ASSERT_EQUAL_UINT16(8U, password->rect.left);
    TEST_ASSERT_EQUAL_UINT16(110U, password->rect.top);
    TEST_ASSERT_EQUAL_UINT16(140U, password->rect.width);
    TEST_ASSERT_EQUAL_UINT16(54U, password->rect.height);

    const auto ip = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) { return command.text == "IP: 192.168.4.1"; });
    TEST_ASSERT_TRUE(ip != screen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(8U, ip->rect.left);
    TEST_ASSERT_EQUAL_UINT16(166U, ip->rect.top);
    TEST_ASSERT_EQUAL_UINT16(140U, ip->rect.width);
    TEST_ASSERT_EQUAL_UINT16(18U, ip->rect.height);

    const auto title = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) { return command.text == "WLAN"; });
    const auto mode = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) { return command.text == "Home WiFi"; });
    const auto header = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::NetworkStatusIcon;
        });
    TEST_ASSERT_TRUE(title != screen.commands.end());
    TEST_ASSERT_TRUE(mode != screen.commands.end());
    TEST_ASSERT_TRUE(header != screen.commands.end());
    TEST_ASSERT_EQUAL_UINT16(8U, title->rect.left);
    TEST_ASSERT_EQUAL_UINT16(34U, title->rect.top);
    TEST_ASSERT_EQUAL_UINT16(140U, title->rect.width);
    TEST_ASSERT_EQUAL_UINT16(18U, title->rect.height);
    TEST_ASSERT_EQUAL_UINT16(8U, mode->rect.left);
    TEST_ASSERT_EQUAL_UINT16(52U, mode->rect.top);
    TEST_ASSERT_EQUAL_UINT16(140U, mode->rect.width);
    TEST_ASSERT_EQUAL_UINT16(18U, mode->rect.height);

    const std::array<device_platform::DisplayRect, 5U> manualRects{
        title->rect, mode->rect, ssid->rect, password->rect, ip->rect};
    for (const auto& rect : manualRects) {
        assertWithinDisplay(rect);
        TEST_ASSERT_FALSE(overlaps(qr->rect, rect));
    }
    for (std::size_t index = 0U; index < manualRects.size(); ++index) {
        for (std::size_t other = index + 1U; other < manualRects.size();
             ++other) {
            TEST_ASSERT_FALSE(overlaps(manualRects[index], manualRects[other]));
        }
    }
    assertWithinDisplay(qr->rect);
    assertWithinDisplay(header->rect);
    TEST_ASSERT_FALSE(overlaps(qr->rect, header->rect));
    for (const auto& command : screen.commands) {
        assertWithinDisplay(command.rect);
        if (command.rect.top >= 200U &&
            command.kind != fermentation::main_ui::ScreenDrawKind::Fill) {
            TEST_ASSERT_FALSE(overlaps(qr->rect, command.rect));
        }
    }

    auto changedAccessPoint = accessPoint;
    changedAccessPoint.password += "-rotated";
    const auto changedScreen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        std::nullopt, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {},
        changedAccessPoint);
    {
        // The key carries the lifecycle's access-point change revision, never
        // the credentials themselves.
        fermentation::FermentationUiSnapshot keySnapshot;
        fermentation::FermentationTouchWorkspace keyWorkspace;
        keyWorkspace.setPage(fermentation::FermentationUiPage::HeaderNetwork);
        const auto network =
            device_platform::DeviceUiNetworkStatus::Unavailable;
        TEST_ASSERT_FALSE(keyFor(keySnapshot, keyWorkspace, "en", std::nullopt,
                                 network, std::nullopt, 1U) ==
                          keyFor(keySnapshot, keyWorkspace, "en", std::nullopt,
                                 network, std::nullopt, 2U));
    }
    const auto changedQr =
        std::find_if(changedScreen.commands.begin(),
                     changedScreen.commands.end(), [](const auto& command) {
                         return command.kind ==
                                fermentation::main_ui::ScreenDrawKind::QrCode;
                     });
    TEST_ASSERT_TRUE(changedQr != changedScreen.commands.end());
    TEST_ASSERT_TRUE(changedQr->text != qr->text);

    const device_platform::DeviceUiTarget heldBottomSlot{
        device_platform::DeviceUiTargetKind::BottomSlot, 2U};
    const auto pressedScreen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        heldBottomSlot, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, accessPoint);
    TEST_ASSERT_EQUAL_UINT(21U, pressedScreen.commands.size());
    TEST_ASSERT_EQUAL_UINT(fermentation::main_ui::kMaximumDrawCommands,
                           pressedScreen.commands.capacity());

    workspace.setPage(fermentation::FermentationUiPage::Home);
    const auto ordinaryScreen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"},
        std::nullopt, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, accessPoint);
    TEST_ASSERT_FALSE(hasText(ordinaryScreen, "Fermentation"));
    TEST_ASSERT_FALSE(hasText(ordinaryScreen, "ACDEFHJKMNPQRTU3"));
    TEST_ASSERT_EQUAL_UINT64(0U, ordinaryScreen.localNetworkInfoFingerprint);

    for (const auto& command : screen.commands) {
        TEST_ASSERT_LESS_OR_EQUAL_UINT16(
            320U, command.rect.left + command.rect.width);
        TEST_ASSERT_LESS_OR_EQUAL_UINT16(
            240U, command.rect.top + command.rect.height);
    }
}

void test_unselected_network_mode_renders_localized_selection_prompt() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.network.currentMode = device_platform::NetworkMode::UNSELECTED;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderNetwork);
    const auto packs = fermentation::makeFermentationUiTextPacks();

    const auto de = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"de"});
    const auto en = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});
    const auto es = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"es"});

    TEST_ASSERT_TRUE(hasText(de, "Modus waehlen"));
    TEST_ASSERT_TRUE(hasText(en, "Select mode"));
    TEST_ASSERT_TRUE(hasText(es, "Elegir modo"));
    TEST_ASSERT_FALSE(hasText(de, "Nicht ausgewaehlt"));
    TEST_ASSERT_FALSE(hasText(en, "Not selected"));
    TEST_ASSERT_FALSE(hasText(es, "Sin seleccionar"));
    TEST_ASSERT_FALSE(hasText(de, "network-unselected"));
    TEST_ASSERT_FALSE(hasText(en, "network-unselected"));
    TEST_ASSERT_FALSE(hasText(es, "network-unselected"));

    const auto prompt = std::find_if(
        de.commands.begin(), de.commands.end(),
        [](const auto& command) { return command.text == "Modus waehlen"; });
    TEST_ASSERT_TRUE(prompt != de.commands.end());
    TEST_ASSERT_EQUAL_UINT16(8U, prompt->rect.left);
    TEST_ASSERT_EQUAL_UINT16(52U, prompt->rect.top);
    TEST_ASSERT_EQUAL_UINT16(140U, prompt->rect.width);
    TEST_ASSERT_EQUAL_UINT16(
        fermentation::main_ui::RepresentativeScreen::kTextLineHeight,
        prompt->rect.height);
}

void assertNetworkBottomLabelsFit(
    const fermentation::main_ui::RepresentativeScreen& screen) {
    std::size_t labelCount = 0U;
    for (const auto& command : screen.commands) {
        if (command.kind != fermentation::main_ui::ScreenDrawKind::SlotLabel) {
            continue;
        }
        TEST_ASSERT_EQUAL_UINT16(76U, command.rect.width);
        TEST_ASSERT_LESS_OR_EQUAL_UINT16(
            320U, command.rect.left + command.rect.width);
        TEST_ASSERT_LESS_OR_EQUAL_UINT16(
            240U, command.rect.top + command.rect.height);
        ++labelCount;
    }
    TEST_ASSERT_EQUAL_UINT(4U, labelCount);

    constexpr std::array<std::uint16_t, 4U> slotCenters{40U, 120U, 200U, 280U};
    for (const auto x : slotCenters) {
        const auto target = fermentation::main_ui::targetAt(
            screen, static_cast<std::uint16_t>(x), 220U);
        TEST_ASSERT_TRUE(target.has_value());
        TEST_ASSERT_EQUAL(
            static_cast<int>(device_platform::DeviceUiTargetKind::BottomSlot),
            static_cast<int>(target->kind));
        TEST_ASSERT_EQUAL_UINT8(static_cast<std::uint8_t>(x / 80U),
                                target->slotIndex);
    }
}

void test_network_action_labels_fit_without_changing_bottom_hit_targets() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderNetwork);
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const auto de = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"de"});
    const auto en = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"en"});
    const auto es = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, packs, device_platform::LocaleId{"es"});

    TEST_ASSERT_TRUE(hasText(de, "Nur AP"));
    TEST_ASSERT_TRUE(hasText(de, "Heimnetz"));
    TEST_ASSERT_TRUE(hasText(de, "Setup"));
    TEST_ASSERT_TRUE(hasText(en, "AP only"));
    TEST_ASSERT_TRUE(hasText(en, "Home WiFi"));
    TEST_ASSERT_TRUE(hasText(en, "WiFi setup"));
    TEST_ASSERT_TRUE(hasText(es, "Solo AP"));
    TEST_ASSERT_TRUE(hasText(es, "WiFi casa"));
    TEST_ASSERT_TRUE(hasText(es, "Ajustes"));

    assertNetworkBottomLabelsFit(de);
    assertNetworkBottomLabelsFit(en);
    assertNetworkBottomLabelsFit(es);
}

void test_softap_wifi_qr_escapes_reserved_characters_deterministically() {
    const device_platform::NetworkAccessPointInfo accessPoint{
        R"(semi;comma,colon:quote"slash\end)", R"(pass;word,:"\x)",
        0x0104A8C0U};
    const auto first =
        fermentation::main_ui::makeSoftApWifiQrPayload(accessPoint);
    const auto second =
        fermentation::main_ui::makeSoftApWifiQrPayload(accessPoint);
    TEST_ASSERT_TRUE(first.has_value());
    TEST_ASSERT_TRUE(second.has_value());
    TEST_ASSERT_EQUAL_STRING(
        R"(WIFI:T:WPA;S:semi\;comma\,colon\:quote\"slash\\end;P:pass\;word\,\:\"\\x;;)",
        first->c_str());
    TEST_ASSERT_EQUAL_STRING(first->c_str(), second->c_str());
    TEST_ASSERT_TRUE(first->find("http") == std::string::npos);
    TEST_ASSERT_TRUE(first->find("192.168.4.1") == std::string::npos);

    auto changed = accessPoint;
    changed.ssid += "-other";
    const auto changedPayload =
        fermentation::main_ui::makeSoftApWifiQrPayload(changed);
    TEST_ASSERT_TRUE(changedPayload.has_value());
    TEST_ASSERT_TRUE(*changedPayload != *first);

    changed = accessPoint;
    changed.password += "-other";
    const auto changedPasswordPayload =
        fermentation::main_ui::makeSoftApWifiQrPayload(changed);
    TEST_ASSERT_TRUE(changedPasswordPayload.has_value());
    TEST_ASSERT_TRUE(*changedPasswordPayload != *first);

    device_platform::NetworkAccessPointInfo incomplete;
    incomplete.ssid = "no-password";
    TEST_ASSERT_FALSE(
        fermentation::main_ui::makeSoftApWifiQrPayload(incomplete).has_value());
}

void test_wifi_qr_max_payload_keeps_pinned_lvgl_geometry_contract() {
    constexpr std::uint16_t kQrCanvas = 164U;
    constexpr std::uint16_t kQrEffectiveVersion = 5U;
    constexpr std::uint16_t kQrModuleCount = 37U;
    constexpr std::uint16_t kQrModuleScale = 4U;
    constexpr std::uint16_t kQrMarginPerSide = 8U;
    TEST_ASSERT_EQUAL_UINT16(
        kQrCanvas, kQrModuleCount * kQrModuleScale + 2U * kQrMarginPerSide);
    TEST_ASSERT_EQUAL_UINT16(148U, kQrModuleCount * kQrModuleScale);
    TEST_ASSERT_EQUAL_UINT16(8U, kQrCanvas - 148U - kQrMarginPerSide);
    TEST_ASSERT_EQUAL_UINT16(5U, kQrEffectiveVersion);

    fermentation::FermentationUiSnapshot snapshot;
    snapshot.network.currentMode = device_platform::NetworkMode::AP_ONLY;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderNetwork);
    const auto accessPoint = device_platform::NetworkAccessPointInfo{
        std::string(14U, '\\'), std::string(16U, 'A'), 0x0104A8C0U};
    const auto payload =
        fermentation::main_ui::makeSoftApWifiQrPayload(accessPoint);
    TEST_ASSERT_TRUE(payload.has_value());
    TEST_ASSERT_EQUAL_UINT(62U, payload->size());

    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"}, std::nullopt, nullptr,
        device_platform::DeviceUiNetworkStatus::Unavailable, {}, accessPoint);
    const auto qr =
        std::find_if(screen.commands.begin(), screen.commands.end(),
                     [](const auto& command) {
                         return command.kind ==
                                fermentation::main_ui::ScreenDrawKind::QrCode;
                     });
    TEST_ASSERT_TRUE(qr != screen.commands.end());
    TEST_ASSERT_EQUAL_STRING(payload->c_str(), qr->text.c_str());
    TEST_ASSERT_EQUAL_UINT16(156U, qr->rect.left);
    TEST_ASSERT_EQUAL_UINT16(34U, qr->rect.top);
    TEST_ASSERT_EQUAL_UINT16(164U, qr->rect.width);
    TEST_ASSERT_EQUAL_UINT16(164U, qr->rect.height);
    assertWithinDisplay(qr->rect);
}

void test_web_access_page_shows_the_application_state_in_all_locales() {
    const auto packs = fermentation::makeFermentationUiTextPacks();
    struct Expectation {
        const char* locale;
        fermentation::FermentationWebAccessState state;
        const char* title;
        const char* status;
    };
    const Expectation expectations[] = {
        {"en", fermentation::FermentationWebAccessState::Closed, "Web access",
         "Web setup not allowed yet"},
        {"en", fermentation::FermentationWebAccessState::WindowOpen,
         "Web access", "Web setup allowed (10 min)"},
        {"en", fermentation::FermentationWebAccessState::NotApplicable,
         "Web access", "Web setup not available"},
        {"de", fermentation::FermentationWebAccessState::NotApplicable,
         "Webzugang", "Web-Setup nicht verfuegbar"},
        {"es", fermentation::FermentationWebAccessState::NotApplicable,
         "Acceso web", "Config. web no disponible"},
        {"de", fermentation::FermentationWebAccessState::Closed, "Webzugang",
         "Web-Setup nicht freigegeben"},
        {"de", fermentation::FermentationWebAccessState::WindowOpen,
         "Webzugang", "Web-Setup frei (10 Min)"},
        {"es", fermentation::FermentationWebAccessState::Closed, "Acceso web",
         "Config. web no permitida"},
        {"es", fermentation::FermentationWebAccessState::WindowOpen,
         "Acceso web", "Config. web permitida (10 min)"},
    };
    for (const auto& expected : expectations) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.webAccess = expected.state;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(fermentation::FermentationUiPage::HeaderWebAccess);
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs,
            device_platform::LocaleId{expected.locale}, std::nullopt, nullptr,
            device_platform::DeviceUiNetworkStatus::Connected, {},
            std::nullopt);
        TEST_ASSERT_TRUE(hasText(screen, expected.title));
        TEST_ASSERT_TRUE(hasText(screen, expected.status));
        // No stale network page content is drawn on this page.
        TEST_ASSERT_FALSE(hasText(screen, "SSID: "));
        // No state may claim a successful setup.
        TEST_ASSERT_FALSE(hasText(screen, "Web access is set up"));
        TEST_ASSERT_FALSE(hasText(screen, "Webzugang ist eingerichtet"));
        TEST_ASSERT_FALSE(hasText(screen, "Acceso web configurado"));
        for (const auto& command : screen.commands) {
            TEST_ASSERT_TRUE(command.rect.left + command.rect.width <=
                             screen.kWidth);
            TEST_ASSERT_TRUE(command.rect.top + command.rect.height <=
                             screen.kHeight);
        }
    }
}

void test_language_page_no_longer_offers_the_web_access_slot() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderLanguage);
    const auto view = workspace.view(snapshot);
    // The provisional #170 entry moved to the settings page (D13).
    TEST_ASSERT_TRUE(
        view.slotActions[3] !=
        fermentation::FermentationUiWorkspaceSlotAction::NavigateWebAccess);
    TEST_ASSERT_TRUE(view.bottomSlots[3].label !=
                     fermentation::fermentationTextKey("web-access"));
}

void test_network_page_missing_softap_info_is_explicit() {
    fermentation::FermentationUiSnapshot snapshot;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::HeaderNetwork);
    const auto screen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"});
    TEST_ASSERT_TRUE(hasText(screen, "Access data unavailable"));
    TEST_ASSERT_EQUAL_UINT64(0U, screen.localNetworkInfoFingerprint);
}

// #222 T222-07: Home in every sensor state and locale. Texts never overlap,
// stay above the bottom slots, the tiles stay above the label row, and Home
// content offers no touch target.
void test_issue222_home_geometry_in_every_state_and_locale() {
    using device_platform::SensorQuality;
    using fermentation::FermentationTemperatureRole;
    std::vector<fermentation::FermentationUiSnapshot> states;
    for (const auto quality :
         {SensorQuality::Valid, SensorQuality::Stale, SensorQuality::Failed}) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
        for (const auto role : {FermentationTemperatureRole::CabinetAir,
                                FermentationTemperatureRole::Product,
                                FermentationTemperatureRole::Cooling}) {
            fermentation::TemperatureView view;
            view.role = role;
            view.valueCelsius = -127.9;
            view.quality.quality = quality;
            snapshot.temperatures.push_back(view);
        }
        states.push_back(snapshot);
        for (auto& view : snapshot.temperatures) {
            view.basis = fermentation::TemperatureValueBasis::RawUnqualified;
        }
        states.push_back(snapshot);
    }
    states.push_back({});
    states.back().home.mode = fermentation::FermentationHomeMode::Standby;

    const auto packs = fermentation::makeFermentationUiTextPacks();
    for (const auto& snapshot : states) {
        for (const char* locale : {"de", "en", "es"}) {
            fermentation::FermentationTouchWorkspace workspace;
            const auto screen = fermentation::main_ui::makeRepresentativeScreen(
                snapshot, workspace, packs, device_platform::LocaleId{locale});
            std::vector<device_platform::DisplayRect> texts;
            for (const auto& command : screen.commands) {
                assertWithinDisplay(command.rect);
                if (command.rect.top == 62U) {
                    TEST_ASSERT_LESS_THAN_UINT16(
                        128U, command.rect.top + command.rect.height);
                }
                if (!isTextual(command.kind) || command.rect.top < 34U ||
                    command.rect.top >= 200U || command.text.empty()) {
                    continue;
                }
                TEST_ASSERT_LESS_OR_EQUAL_UINT16(
                    200U, command.rect.top + command.rect.height);
                for (const auto& other : texts) {
                    TEST_ASSERT_FALSE(overlaps(other, command.rect));
                }
                texts.push_back(command.rect);
            }
            for (std::uint16_t y = 40U; y < 200U; y += 4U) {
                for (std::uint16_t x = 4U; x < 320U; x += 12U) {
                    TEST_ASSERT_FALSE(
                        fermentation::main_ui::targetAt(screen, x, y)
                            .has_value());
                }
            }
        }
    }
}

// ---- #222: bottom slot labels of every page and state -----------------------

using SlotKeys = std::set<std::string>;

// Draws the current page and checks what every bottom slot of every page must
// satisfy: a SlotLabel command in its fixed rectangle with the translated
// label, an unchanged touch target, and a translation in every locale.
void collectBottomSlots(const fermentation::FermentationUiSnapshot& snapshot,
                        fermentation::FermentationTouchWorkspace& workspace,
                        const fermentation::ProgramCatalog* catalog,
                        SlotKeys& seen) {
    static const auto packs = fermentation::makeFermentationUiTextPacks();
    for (const char* locale : {"de", "en", "es"}) {
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs, device_platform::LocaleId{locale},
            std::nullopt, catalog);
        std::vector<fermentation::main_ui::ScreenDrawCommand> labels;
        for (const auto& command : screen.commands) {
            if (command.kind ==
                fermentation::main_ui::ScreenDrawKind::SlotLabel) {
                labels.push_back(command);
            }
        }
        TEST_ASSERT_EQUAL_UINT32(4U, labels.size());
        for (std::uint16_t slot = 0U; slot < 4U; ++slot) {
            const auto& label = labels[slot];
            TEST_ASSERT_EQUAL_UINT16(slot * 80U + 2U, label.rect.left);
            TEST_ASSERT_EQUAL_UINT16(203U, label.rect.top);
            TEST_ASSERT_EQUAL_UINT16(76U, label.rect.width);
            TEST_ASSERT_EQUAL_UINT16(34U, label.rect.height);
            TEST_ASSERT_TRUE(label.wrapText);
            const auto& key = screen.workspace.bottomSlots[slot].label;
            const auto text = device_platform::resolveText(
                packs, device_platform::LocaleId{locale}, key);
            TEST_ASSERT_TRUE(text.source ==
                             device_platform::TextLookupSource::ActiveLocale);
            TEST_ASSERT_EQUAL_STRING(text.value.c_str(), label.text.c_str());
            const auto target = fermentation::main_ui::targetAt(
                screen, static_cast<std::uint16_t>(slot * 80U + 40U), 220U);
            TEST_ASSERT_TRUE(target.has_value());
            TEST_ASSERT_EQUAL_UINT8(slot, target->slotIndex);
            seen.insert(std::string{key.value});
        }
    }
}

// T222-12: every page and state of the bottom slots reaches exactly the
// versioned label list that the host LVGL check measures (T222-07 rectangles).
void test_issue222_bottom_slot_labels_cover_the_versioned_list() {
    using fermentation::FermentationHomeMode;
    using fermentation::FermentationUiPage;
    using fermentation::ProcessState;
    SlotKeys seen;
    auto catalog = makeRunnableCatalogForTest();
    const auto selectedId = catalog.programs.back().program.id;

    // Home in every mode and in the states that select other slots.
    for (const auto mode :
         {FermentationHomeMode::Standby, FermentationHomeMode::ActiveRun,
          FermentationHomeMode::Waiting, FermentationHomeMode::Completed,
          FermentationHomeMode::Recovery, FermentationHomeMode::Restricted,
          FermentationHomeMode::Unavailable}) {
        for (const auto state : {ProcessState::Standby, ProcessState::SafeBoot,
                                 ProcessState::WaitingForProduct}) {
            for (const auto recovery :
                 {fermentation::RecoveryViewMode::Normal,
                  fermentation::RecoveryViewMode::FallbackSelectionRequired}) {
                fermentation::FermentationUiSnapshot snapshot;
                snapshot.home.mode = mode;
                snapshot.home.processState = state;
                snapshot.recovery.mode = recovery;
                fermentation::FermentationTouchWorkspace workspace;
                collectBottomSlots(snapshot, workspace, &catalog, seen);
            }
        }
    }

    // Every other page with service locked/released, every factory reset stage
    // and a program selected or not.
    for (int page = static_cast<int>(FermentationUiPage::ProgramList);
         page <= static_cast<int>(FermentationUiPage::SensorPreview); ++page) {
        for (const bool service : {false, true}) {
            for (int stage = 0;
                 stage <=
                 static_cast<int>(fermentation::FactoryResetStage::Finished);
                 ++stage) {
                for (const bool selected : {false, true}) {
                    fermentation::FermentationUiSnapshot snapshot;
                    snapshot.home.mode = FermentationHomeMode::Standby;
                    snapshot.home.processState =
                        service ? ProcessState::Fault : ProcessState::Standby;
                    snapshot.service.available = service;
                    snapshot.factoryReset.stage =
                        static_cast<fermentation::FactoryResetStage>(stage);
                    fermentation::RuntimeMessage message;
                    message.id = 1U;
                    message.active = true;
                    snapshot.messages.push_back({message});
                    fermentation::FermentationTouchWorkspace workspace;
                    if (selected) {
                        TEST_ASSERT_TRUE(
                            workspace.selectProgram(selectedId, catalog));
                        workspace.setSelectedMessage(1U);
                    }
                    workspace.setPage(static_cast<FermentationUiPage>(page));
                    collectBottomSlots(snapshot, workspace, &catalog, seen);
                }
            }
        }
    }

    // States that only the workspace itself reaches.
    fermentation::FermentationUiSnapshot standby;
    standby.home.mode = FermentationHomeMode::Standby;
    const auto pressSlot = [&](fermentation::FermentationTouchWorkspace& w,
                               std::uint8_t slot,
                               const fermentation::ProgramCatalog* programs) {
        static_cast<void>(w.press(
            standby, {device_platform::DeviceUiTargetKind::BottomSlot, slot},
            programs));
    };
    {  // program management over an empty catalog offers "new"
        fermentation::ProgramCatalog empty;
        fermentation::FermentationTouchWorkspace workspace;
        pressSlot(workspace, 1U, &empty);
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::ProgramList);
        collectBottomSlots(standby, workspace, &empty, seen);
    }
    {  // program list on the start path offers manual operation
        fermentation::FermentationTouchWorkspace workspace;
        pressSlot(workspace, 0U, &catalog);
        collectBottomSlots(standby, workspace, &catalog, seen);
    }
    {  // changed start values offer their reset
        fermentation::FermentationTouchWorkspace workspace;
        TEST_ASSERT_TRUE(workspace.selectProgram(selectedId, catalog));
        workspace.setPage(FermentationUiPage::ProgramSummary);
        fermentation::FermentationUiStartCandidate candidate;
        candidate.programId = selectedId;
        candidate.targetTemperatureCelsius = 31.0;
        workspace.setStartCandidate(candidate);
        collectBottomSlots(standby, workspace, &catalog, seen);
    }
    {  // an unsaved program edit must be discarded explicitly
        fermentation::FermentationTouchWorkspace workspace;
        TEST_ASSERT_TRUE(workspace.selectProgram(selectedId, catalog));
        workspace.setPage(FermentationUiPage::ProgramEdit);
        workspace.setProgramEditDirty(true);
        collectBottomSlots(standby, workspace, &catalog, seen);
    }
    {  // a pending sensor selection replaces the fault reset
        auto snapshot = standby;
        fermentation::RuntimeMessage message;
        message.id = 1U;
        message.active = true;
        snapshot.messages.push_back({message});
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setSelectedMessage(1U);
        workspace.setPage(FermentationUiPage::MessageDetail);
        workspace.setSensorSelectionAction(
            fermentation::SensorSelectionUserAction::ContinueWithAir);
        collectBottomSlots(snapshot, workspace, &catalog, seen);
    }
    {  // the four keyboard modes
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::TextEdit);
        for (int mode = 0; mode < 4; ++mode) {
            collectBottomSlots(standby, workspace, &catalog, seen);
            pressSlot(workspace, 1U, &catalog);
        }
    }

    const SlotKeys expected{
#include "bottom_slot_labels.inc"
    };
    for (const auto& key : seen) {
        TEST_ASSERT_TRUE_MESSAGE(expected.count(key) == 1U, key.c_str());
    }
    for (const auto& key : expected) {
        TEST_ASSERT_TRUE_MESSAGE(seen.count(key) == 1U, key.c_str());
    }
}

// T222-08: the actions behind the safety-relevant slots are what they were;
// only their drawing changed.
void test_issue222_safety_relevant_slot_actions_are_unchanged() {
    using Action = fermentation::FermentationUiWorkspaceSlotAction;
    using fermentation::FermentationUiPage;
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.service.available = true;
    snapshot.factoryReset.available = true;
    auto catalog = makeRunnableCatalogForTest();
    const auto selectedId = catalog.programs.back().program.id;

    const auto expectSlots =
        [&](fermentation::FermentationTouchWorkspace& workspace,
            const std::array<Action, 4U>& actions,
            const std::array<bool, 4U>& enabled) {
            const auto view = workspace.view(snapshot, &catalog);
            for (std::size_t slot = 0U; slot < 4U; ++slot) {
                TEST_ASSERT_TRUE(view.slotActions[slot] == actions[slot]);
                TEST_ASSERT_TRUE(view.bottomSlots[slot].enabled ==
                                 enabled[slot]);
            }
        };
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram(selectedId, catalog));
    workspace.setPage(FermentationUiPage::StopDialog);
    expectSlots(workspace,
                {Action::NavigateBack, Action::StopTurnOff, Action::StopAndCool,
                 Action::NavigateStatus},
                {true, true, false, true});
    workspace.setPage(FermentationUiPage::ProgramDeleteConfirmation);
    expectSlots(
        workspace,
        {Action::NavigateBack, Action::NavigateProgramDeleteFinalConfirmation,
         Action::NavigateBack, Action::NavigateStatus},
        {true, true, true, true});
    workspace.setPage(FermentationUiPage::Recovery);
    expectSlots(workspace,
                {Action::NavigateBack, Action::ResumeFallback,
                 Action::NavigateStatus, Action::NavigateDiagnostics},
                {true, false, true, true});
    snapshot.home.processState = fermentation::ProcessState::Fault;
    workspace.setPage(FermentationUiPage::MessageDetail);
    {
        const auto view = workspace.view(snapshot, &catalog);
        TEST_ASSERT_TRUE(view.slotActions[3] == Action::ResetFault);
        TEST_ASSERT_TRUE(view.bottomSlots[3].enabled);
    }
    snapshot.factoryReset.stage = fermentation::FactoryResetStage::Hold;
    workspace.setPage(FermentationUiPage::FactoryReset);
    {
        const auto view = workspace.view(snapshot, &catalog);
        TEST_ASSERT_TRUE(view.slotActions[0] == Action::FactoryResetCancel);
        TEST_ASSERT_TRUE(view.slotActions[1] == Action::FactoryResetHold);
    }
    snapshot.factoryReset.stage = fermentation::FactoryResetStage::Confirm;
    {
        const auto view = workspace.view(snapshot, &catalog);
        TEST_ASSERT_TRUE(view.slotActions[0] == Action::FactoryResetCancel);
        TEST_ASSERT_TRUE(view.slotActions[2] ==
                         Action::FactoryResetAcknowledge);
    }
    snapshot.home.processState = fermentation::ProcessState::SafeBoot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Restricted;
    workspace.setPage(FermentationUiPage::Home);
    {
        const auto view = workspace.view(snapshot, &catalog);
        TEST_ASSERT_TRUE(view.slotActions[0] == Action::FactoryResetBegin);
        TEST_ASSERT_EQUAL_STRING(
            "factory-reset",
            std::string{view.bottomSlots[0].label.value}.c_str());
    }
}

}  // namespace

// The native test target does not compile the ESP-IDF main component.  Include
// this small app-owned helper and its existing UI-contract implementations
// here so the renderer-independent contract is covered without making
// production code depend on test support.
#include "../../lib/device_platform/src/device_ui_interaction.cpp"
#include "../../lib/device_platform/src/device_ui_text.cpp"
#include "../../lib/fermentation_app/src/fermentation_touch_workspace.cpp"
#include "../../lib/fermentation_app/src/fermentation_ui_text.cpp"
#include "../../lib/fermentation_app/src/fermentation_ui_models.cpp"
// Apply the bound assertion to every existing rich renderer regression too,
// including keyboard modes, long values, dialogs, lists and QR variants.
#define makeRepresentativeScreen makeRepresentativeScreenUnchecked
#include "../../main/fermentation_ui_renderer.cpp"
#undef makeRepresentativeScreen

namespace fermentation::main_ui {
RepresentativeScreen makeRepresentativeScreen(
    const FermentationUiSnapshot& snapshot,
    FermentationTouchWorkspace& workspace,
    const std::vector<device_platform::TextPackManifest>& packs,
    const device_platform::LocaleId& locale,
    std::optional<device_platform::DeviceUiTarget> pressed,
    const ProgramCatalog* catalog,
    device_platform::DeviceUiNetworkStatus network,
    device_platform::ClockViewInput clock,
    const std::optional<device_platform::NetworkAccessPointInfo>& accessPoint) {
    auto screen = makeRepresentativeScreenUnchecked(
        snapshot, workspace, packs, locale, pressed, catalog, network, clock,
        accessPoint);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaximumDrawCommands,
                                     screen.commands.size());
    TEST_ASSERT_EQUAL_UINT32(kMaximumDrawCommands, screen.commands.capacity());
    return screen;
}
}  // namespace fermentation::main_ui

// S7: read-only page content from the existing snapshot/catalog.
fermentation::main_ui::RepresentativeScreen pageScreen(
    const fermentation::FermentationUiSnapshot& snapshot,
    fermentation::FermentationTouchWorkspace& workspace,
    const char* locale = "en",
    const fermentation::ProgramCatalog* catalog = nullptr) {
    return fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{locale}, std::nullopt, catalog);
}

std::string localized(const char* locale, const char* key) {
    return device_platform::resolveText(
               fermentation::makeFermentationUiTextPacks(),
               device_platform::LocaleId{locale},
               fermentation::fermentationTextKey(key))
        .value;
}

// Scrolls the summary field window by pressing the drawn "down" button.
void scrollSummaryDown(const fermentation::FermentationUiSnapshot& snapshot,
                       fermentation::FermentationTouchWorkspace& workspace,
                       const fermentation::ProgramCatalog& catalog,
                       std::size_t presses) {
    for (std::size_t press = 0U; press < presses; ++press) {
        const auto screen = pageScreen(snapshot, workspace, "en", &catalog);
        const auto result = fermentation::main_ui::routePress(
            workspace, snapshot, screen, 280U, 150U, &catalog);
        TEST_ASSERT_TRUE(result.navigated);
    }
}

void test_program_summary_shows_program_values_and_marks_absent_ones() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeRunnableCatalogForTest();
    auto& program = catalog.programs.back().program;
    program.preheat = true;
    program.sensorPreference = fermentation::SensorPreference::ProductRequired;
    program.completion.mode = fermentation::CompletionMode::CoolThenFinish;
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram(program.id, catalog));
    auto screen = pageScreen(snapshot, workspace, "en", &catalog);
    TEST_ASSERT_TRUE(screen.workspace.page ==
                     fermentation::FermentationUiPage::ProgramSummary);
    TEST_ASSERT_TRUE(hasText(screen, "Miso"));
    // Three rows are visible: target, duration, preheat.
    TEST_ASSERT_TRUE(hasText(screen, "Target: 25.0 C"));
    TEST_ASSERT_TRUE(hasText(screen, "Duration: 60 min"));
    TEST_ASSERT_TRUE(hasText(screen, "Preheat: On"));
    TEST_ASSERT_FALSE(hasText(screen, "Sensor: Product required"));
    scrollSummaryDown(snapshot, workspace, catalog, 2U);
    screen = pageScreen(snapshot, workspace, "en", &catalog);
    TEST_ASSERT_TRUE(hasText(screen, "Sensor: Product required"));
    TEST_ASSERT_TRUE(hasText(screen, "End: Cool, finish"));
    // The cooling target row exists because the completion mode cools.
    scrollSummaryDown(snapshot, workspace, catalog, 1U);
    screen = pageScreen(snapshot, workspace, "en", &catalog);
    TEST_ASSERT_TRUE(hasText(screen, "Cooling: --.- C"));
    TEST_ASSERT_FALSE(hasText(screen, "Hold: --"));

    // A missing stage value is shown as "--", never as 0.
    program.fermentationStages.front().targetTemperatureCelsius.reset();
    program.fermentationStages.front().durationMinutes.reset();
    fermentation::FermentationTouchWorkspace fresh;
    TEST_ASSERT_TRUE(fresh.selectProgram(program.id, catalog));
    screen = pageScreen(snapshot, fresh, "en", &catalog);
    TEST_ASSERT_TRUE(hasText(screen, "Target: --.- C"));
    TEST_ASSERT_TRUE(hasText(screen, "Duration: --"));
    TEST_ASSERT_FALSE(hasText(screen, "Duration: 0 min"));
}

void test_program_summary_applies_candidate_overrides_and_redraws() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeRunnableCatalogForTest();
    // Default Air: a Product override is a real change.
    catalog.programs.back().program.sensorPreference =
        fermentation::SensorPreference::AirProductOptional;
    const auto id = catalog.programs.back().program.id;
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram(id, catalog));
    const auto before = workspace.renderRevision();

    fermentation::FermentationUiStartCandidate candidate;
    candidate.programId = id;
    candidate.targetTemperatureCelsius = 27.5;
    candidate.fermentationDurationMinutes = 90U;
    candidate.preheatEnabled = true;
    candidate.sensorMode = fermentation::RunSensorMode::Product;
    candidate.completionMode =
        fermentation::CompletionMode::CoolAndHoldUntilManualStop;
    workspace.setStartCandidate(candidate);
    TEST_ASSERT_TRUE(workspace.renderRevision() != before);
    auto screen = pageScreen(snapshot, workspace, "en", &catalog);
    // Overridden values are marked.
    TEST_ASSERT_TRUE(hasText(screen, "Target: 27.5 C *"));
    TEST_ASSERT_TRUE(hasText(screen, "Duration: 90 min *"));
    TEST_ASSERT_TRUE(hasText(screen, "Preheat: On *"));
    scrollSummaryDown(snapshot, workspace, catalog, 2U);
    screen = pageScreen(snapshot, workspace, "en", &catalog);
    TEST_ASSERT_TRUE(hasText(screen, "Sensor: Product *"));
    TEST_ASSERT_TRUE(hasText(screen, "End: Cool, hold to stop *"));

    // A candidate of another program never leaks into the summary.
    candidate.programId = "other";
    workspace.setStartCandidate(candidate);
    const auto other = pageScreen(snapshot, workspace, "en", &catalog);
    TEST_ASSERT_FALSE(hasText(other, "Sensor: Product *"));
    TEST_ASSERT_FALSE(hasText(other, "End: Cool, hold to stop *"));
}

void test_program_summary_reason_line_does_not_overlap_the_content() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    catalog.programs.back().program.enabled = false;
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(
        workspace.selectProgram(catalog.programs.back().program.id, catalog));
    const auto screen = pageScreen(snapshot, workspace, "en", &catalog);
    const auto reason = localized("en", "program-disabled");
    const fermentation::main_ui::ScreenDrawCommand* reasonCommand = nullptr;
    for (const auto& command : screen.commands) {
        if (command.text == reason) reasonCommand = &command;
    }
    TEST_ASSERT_NOT_NULL(reasonCommand);
    TEST_ASSERT_EQUAL_UINT16(182U, reasonCommand->rect.top);
    TEST_ASSERT_TRUE(hasText(screen, "Target: 25.0 C"));
}

void test_process_page_shows_state_and_effective_values() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::ActiveRun;
    snapshot.home.processState = fermentation::ProcessState::Fermenting;
    snapshot.home.effectiveValues =
        fermentation::EffectiveRunValues{26.5, 125U};
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Process);
    auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Fermenting"));
    TEST_ASSERT_TRUE(hasText(screen, "Target: 26.5 C"));
    TEST_ASSERT_TRUE(hasText(screen, "Remaining: 125 min"));

    snapshot.home.effectiveValues.reset();
    screen = pageScreen(snapshot, workspace, "de");
    TEST_ASSERT_TRUE(hasText(screen, "Ziel: --.- C"));
    TEST_ASSERT_TRUE(hasText(screen, "Rest: --"));
    TEST_ASSERT_TRUE(hasText(screen, "Gaerung"));
}

void test_completion_page_shows_state_and_target_without_remaining_time() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Completed;
    snapshot.home.processState = fermentation::ProcessState::Completed;
    snapshot.home.effectiveValues = fermentation::EffectiveRunValues{25.0, 0U};
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Completion);
    const auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Target: 25.0 C"));
    TEST_ASSERT_FALSE(hasText(screen, "Remaining: 0 min"));
}

void test_technical_page_shows_temperatures_with_quality_and_pages() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    for (const auto role :
         {fermentation::FermentationTemperatureRole::CabinetAir,
          fermentation::FermentationTemperatureRole::Product,
          fermentation::FermentationTemperatureRole::Cooling}) {
        fermentation::TemperatureView view;
        view.role = role;
        snapshot.temperatures.push_back(view);
    }
    snapshot.temperatures[0].valueCelsius = 23.4;
    snapshot.temperatures[0].quality.quality =
        device_platform::SensorQuality::Valid;
    snapshot.temperatures[1].quality.quality =
        device_platform::SensorQuality::Stale;
    snapshot.temperatures[2].quality.quality =
        device_platform::SensorQuality::Failed;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Technical);
    auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_EQUAL_UINT32(3U, screen.workspace.pager.itemCount);
    TEST_ASSERT_TRUE(hasText(screen, "Cabinet air"));
    TEST_ASSERT_TRUE(hasText(screen, "23.4 C"));
    TEST_ASSERT_TRUE(hasText(screen, "valid"));
    TEST_ASSERT_TRUE(hasText(screen, "stale"));
    TEST_ASSERT_TRUE(hasText(screen, "failed"));
    // Without a value the sensor shows the placeholder, not 0.
    TEST_ASSERT_TRUE(hasText(screen, "--.- C"));
    TEST_ASSERT_FALSE(hasText(screen, "0.0 C"));
    TEST_ASSERT_TRUE(hasText(screen, "1/3"));
    // The page is no touch list: a content press yields no ContentCell.
    TEST_ASSERT_FALSE(
        fermentation::main_ui::targetAt(screen, 100U, 80U).has_value());

    // Down moves the window: row 0 shows the second temperature.
    const auto press = fermentation::main_ui::routePress(workspace, snapshot,
                                                         screen, 180U, 220U);
    TEST_ASSERT_TRUE(press.navigated);
    screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_FALSE(hasText(screen, "Cabinet air"));
    TEST_ASSERT_TRUE(hasText(screen, "2/3"));
}

void test_status_page_shows_mode_readiness_and_fault_code() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Restricted;
    snapshot.status.ready = false;
    snapshot.status.presentation.faultCode =
        fermentation::FaultCode::SafetySensorUnavailable;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Status);
    auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Application not ready"));
    TEST_ASSERT_TRUE(hasText(screen, "Fault code: 0x0301"));

    snapshot.status.ready = true;
    snapshot.status.presentation.faultCode = fermentation::FaultCode::None;
    screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Application ready"));
    TEST_ASSERT_FALSE(hasText(screen, "Fault code: 0x0000"));
}

void test_recovery_page_names_mode_and_unavailable_time_correction() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Recovery;
    snapshot.recovery.mode =
        fermentation::RecoveryViewMode::WaitingForTrustedTime;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Recovery);
    const auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Waiting for trusted time"));
    TEST_ASSERT_TRUE(hasText(screen, "Time correction: not available (R1)"));
    // No slot offers the time correction.
    for (const auto action : screen.workspace.slotActions) {
        TEST_ASSERT_TRUE(action !=
                         fermentation::FermentationUiWorkspaceSlotAction::
                             ApplyRecoveryTimeCorrection);
    }

    // The safe-boot capability line stays beside the static reason.
    snapshot.recovery.mode =
        fermentation::RecoveryViewMode::FallbackSelectionRequired;
    snapshot.home.processState = fermentation::ProcessState::SafeBoot;
    const auto safeBoot = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(safeBoot, "Unavailable 4"));
    TEST_ASSERT_TRUE(hasText(safeBoot, "Time correction: not available (R1)"));
}

void test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason() {
    for (const auto* locale : {"en", "de", "es"}) {
        // #28: Diagnostics has real content and the Service page now offers
        // the sensor administration instead of the "deferred" hint (the hint
        // text no longer exists in the packs).
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(fermentation::FermentationUiPage::Service);
        const auto screen = pageScreen(snapshot, workspace, locale);
        TEST_ASSERT_TRUE(hasText(screen, localized(locale, "sensors")));
    }
    // The Service page keeps the owner's unavailable reason as a second line.
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Service);
    const auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Sensors"));
    TEST_ASSERT_TRUE(hasText(screen, "Service unavailable"));
    // The PIN page is the real PIN entry now (Issue #188 A).
    workspace.setPage(fermentation::FermentationUiPage::Pin);
    const auto pin = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(pin, "Enter 4-digit PIN"));
}

void test_messages_page_shows_an_empty_state_only_without_messages() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Messages);
    TEST_ASSERT_TRUE(hasText(pageScreen(snapshot, workspace), "No messages"));
    const auto withMessage = snapshotWithMessagesForRender(1U);
    TEST_ASSERT_FALSE(
        hasText(pageScreen(withMessage, workspace), "No messages"));
}

// All content pages: bounded command count, deterministic output and no
// overlapping text below the header, in every locale.
// ---- #28 D1: read-only diagnostics page ------------------------------------
constexpr std::uint16_t kDiagnosticsRowTextTop = 75U;  // 64 + (40 - 18) / 2
constexpr std::uint16_t kDiagnosticsRowPitch = 40U;

fermentation::main_ui::RepresentativeScreen diagnosticsScreenAt(
    const fermentation::FermentationUiSnapshot& snapshot, std::size_t index,
    const char* locale) {
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Diagnostics);
    for (std::size_t press = 0U; press < index; ++press) {
        const auto result = workspace.press(
            snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 2U});
        TEST_ASSERT_TRUE(result.navigated);
    }
    return pageScreen(snapshot, workspace, locale);
}

void test_control_fault_rows_are_visible_and_have_distinct_touch_targets() {
    using namespace fermentation;
    using namespace fermentation::main_ui;
    FermentationUiSnapshot snapshot;
    auto& state = snapshot.status.presentation;
    state.faultCode = FaultCode::TemperatureSafetyLimit;
    state.resetCause = device_platform::ResetCause::PowerGlitch;
    const auto sensor =
        ActuationInterlock::faultBit(FaultCode::SafetySensorUnavailable);
    const auto watchdog =
        ActuationInterlock::faultBit(FaultCode::ActuatorRequestWatchdog);
    state.observedControlFaults = sensor | watchdog;
    state.controlFaultEpisodes = {11U, 12U};

    for (const auto* locale : {"de", "en", "es"}) {
        FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::Status);
        state.acknowledgedControlFaults = 0U;
        const auto screen = pageScreen(snapshot, workspace, locale);
        TEST_ASSERT_TRUE(
            hasText(screen, localized(locale, "label-fault-code") + "0x0601"));
        TEST_ASSERT_TRUE(hasText(screen, "0x0301"));
        TEST_ASSERT_TRUE(hasText(screen, "0x0401"));
        TEST_ASSERT_TRUE(
            hasText(screen, localized(locale, "fault-acknowledge")));
        for (std::uint8_t row = 0U; row < kPresentedControlFaults.size();
             ++row) {
            const auto y = static_cast<std::uint16_t>(150U + 32U * row);
            TEST_ASSERT_FALSE(targetAt(screen, 215U, y).has_value());
            const auto press = routePress(workspace, snapshot, screen, 216U, y);
            TEST_ASSERT_TRUE(press.controlFaultAckRow.has_value());
            TEST_ASSERT_EQUAL_UINT8(row, *press.controlFaultAckRow);
        }

        state.acknowledgedControlFaults = sensor;
        const auto acked = pageScreen(snapshot, workspace, locale);
        TEST_ASSERT_TRUE(
            hasText(acked, localized(locale, "message-acknowledged")));
        TEST_ASSERT_FALSE(targetAt(acked, 216U, 150U).has_value());
        TEST_ASSERT_TRUE(targetAt(acked, 216U, 182U).has_value());
        const auto diagnosis = diagnosticsScreenAt(
            snapshot, kFermentationUiDiagnosticsRowCount, locale);
        TEST_ASSERT_TRUE(hasText(diagnosis, "0x0301"));
        TEST_ASSERT_TRUE(hasText(diagnosis, "0x0401"));
        TEST_ASSERT_TRUE(
            hasText(diagnosis, localized(locale, "message-acknowledged")));
        TEST_ASSERT_TRUE(hasText(diagnosis, localized(locale, "fault-active")));
    }
}

// Texts of the n-th visible diagnostics row (all draw commands on its line).
std::vector<fermentation::main_ui::ScreenDrawCommand> diagnosticsRow(
    const fermentation::main_ui::RepresentativeScreen& screen,
    std::size_t visibleRow) {
    std::vector<fermentation::main_ui::ScreenDrawCommand> result;
    const auto top = static_cast<std::uint16_t>(
        kDiagnosticsRowTextTop + visibleRow * kDiagnosticsRowPitch);
    for (const auto& command : screen.commands) {
        if (isTextual(command.kind) && command.rect.top == top) {
            result.push_back(command);
        }
    }
    return result;
}

bool rowHasText(
    const std::vector<fermentation::main_ui::ScreenDrawCommand>& row,
    const std::string& text) {
    return std::any_of(row.begin(), row.end(), [&](const auto& command) {
        return command.text == text;
    });
}

fermentation::FermentationUiSnapshot diagnosticsSnapshot(
    fermentation::FermentationTemperatureRole role,
    device_platform::SensorQuality quality, std::optional<double> raw,
    std::optional<double> corrected, std::optional<double> filtered,
    std::optional<std::uint64_t> ageMs) {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    for (const auto other :
         {fermentation::FermentationTemperatureRole::CabinetAir,
          fermentation::FermentationTemperatureRole::Product,
          fermentation::FermentationTemperatureRole::Cooling}) {
        fermentation::TemperatureView view;
        view.role = other;
        view.quality.quality = device_platform::SensorQuality::Stale;
        if (other == role) {
            view.quality.quality = quality;
            view.quality.rawCelsius = raw;
            view.quality.correctedCelsius = corrected;
            view.quality.filteredCelsius = filtered;
            view.quality.lastValidSampleAgeMs = ageMs;
        }
        snapshot.temperatures.push_back(view);
    }
    return snapshot;
}

// R1 trial plan S1: a raw, unqualified temperature gets its own quality label
// ("raw"/"roh"/"crudo"), never "stale"/"valid", and its raw value is shown.
void test_raw_unqualified_temperature_has_its_own_quality_label() {
    using fermentation::FermentationTemperatureRole;
    for (const auto* locale : {"en", "de", "es"}) {
        auto snapshot =
            diagnosticsSnapshot(FermentationTemperatureRole::CabinetAir,
                                device_platform::SensorQuality::Stale, 21.34,
                                std::nullopt, std::nullopt, 1200U);
        snapshot.temperatures.front().basis =
            fermentation::TemperatureValueBasis::RawUnqualified;
        const auto screen = diagnosticsScreenAt(snapshot, 4U, locale);
        const auto row = diagnosticsRow(screen, 0U);
        TEST_ASSERT_TRUE(
            rowHasText(row, localized(locale, "quality-unqualified")));
        TEST_ASSERT_FALSE(rowHasText(row, localized(locale, "quality-stale")));
        TEST_ASSERT_FALSE(rowHasText(row, localized(locale, "quality-valid")));
        TEST_ASSERT_TRUE(
            rowHasText(row, localized(locale, "value-raw") + "21.3"));
    }
}

void test_diagnostics_fixed_rows_show_reset_cause_fault_and_state() {
    struct Mapping {
        device_platform::ResetCause cause;
        const char* key;
    };
    const Mapping mappings[] = {
        {device_platform::ResetCause::Unknown, "reset-cause-unknown"},
        {device_platform::ResetCause::PowerOn, "reset-cause-power-on"},
        {device_platform::ResetCause::External, "reset-cause-external"},
        {device_platform::ResetCause::Software, "reset-cause-software"},
        {device_platform::ResetCause::Panic, "reset-cause-panic"},
        {device_platform::ResetCause::InterruptWatchdog, "reset-cause-int-wdt"},
        {device_platform::ResetCause::TaskWatchdog, "reset-cause-task-wdt"},
        {device_platform::ResetCause::Watchdog, "reset-cause-wdt"},
        {device_platform::ResetCause::DeepSleep, "reset-cause-deep-sleep"},
        {device_platform::ResetCause::Brownout, "reset-cause-brownout"},
        {device_platform::ResetCause::Sdio, "reset-cause-other"},
        {device_platform::ResetCause::Usb, "reset-cause-other"},
        {device_platform::ResetCause::Jtag, "reset-cause-other"},
        {device_platform::ResetCause::Efuse, "reset-cause-other"},
        {device_platform::ResetCause::PowerGlitch, "reset-cause-power-glitch"},
        {device_platform::ResetCause::CpuLockup, "reset-cause-cpu-lockup"},
        {device_platform::ResetCause::Other, "reset-cause-other"},
    };
    TEST_ASSERT_EQUAL_UINT32(17U, sizeof(mappings) / sizeof(mappings[0]));
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto& mapping : mappings) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
            snapshot.status.ready = true;
            snapshot.status.presentation.resetCause = mapping.cause;
            const auto screen = diagnosticsScreenAt(snapshot, 0U, locale);
            const auto row = diagnosticsRow(screen, 0U);
            TEST_ASSERT_TRUE(
                rowHasText(row, localized(locale, "label-reset-cause")));
            TEST_ASSERT_TRUE(rowHasText(row, localized(locale, mapping.key)));
        }
        // No reset cause available: "unavailable", never a cause or "0".
        fermentation::FermentationUiSnapshot unknown;
        unknown.home.mode = fermentation::FermentationHomeMode::Standby;
        const auto screen = diagnosticsScreenAt(unknown, 0U, locale);
        TEST_ASSERT_TRUE(rowHasText(diagnosticsRow(screen, 0U),
                                    localized(locale, "unavailable")));
        // Fault row: "none" without a fault, the existing hex code with one.
        TEST_ASSERT_TRUE(rowHasText(diagnosticsRow(screen, 1U),
                                    localized(locale, "label-fault-code")));
        TEST_ASSERT_TRUE(rowHasText(diagnosticsRow(screen, 1U),
                                    localized(locale, "value-none")));
        unknown.status.presentation.faultCode =
            fermentation::FaultCode::SafetySensorUnavailable;
        const auto faulted = diagnosticsScreenAt(unknown, 0U, locale);
        TEST_ASSERT_TRUE(rowHasText(diagnosticsRow(faulted, 1U), "0x0301"));
        TEST_ASSERT_FALSE(rowHasText(diagnosticsRow(faulted, 1U),
                                     localized(locale, "value-none")));
    }
}

void test_diagnostics_state_row_shows_the_established_process_state() {
    using fermentation::FermentationHomeMode;
    using fermentation::ProcessState;
    struct Case {
        ProcessState state;
        FermentationHomeMode mode;
        bool ready;
        const char* key;
        device_platform::ThemeToken tone;
    };
    using device_platform::ThemeToken;
    const Case cases[] = {
        // SAFE_BOOT is never hidden behind "restricted" or "not ready".
        {ProcessState::SafeBoot, FermentationHomeMode::Restricted, true,
         "process-state-safe-boot", ThemeToken::StatusWarning},
        {ProcessState::SafeBoot, FermentationHomeMode::Restricted, false,
         "process-state-safe-boot", ThemeToken::StatusWarning},
        {ProcessState::SafeBoot, FermentationHomeMode::Unavailable, false,
         "process-state-safe-boot", ThemeToken::StatusWarning},
        // Concrete running states.
        {ProcessState::Fermenting, FermentationHomeMode::ActiveRun, true,
         "process-state-fermenting", ThemeToken::TextPrimary},
        {ProcessState::Standby, FermentationHomeMode::Standby, true,
         "process-state-standby", ThemeToken::TextPrimary},
        {ProcessState::Fault, FermentationHomeMode::Restricted, true,
         "process-state-fault", ThemeToken::StatusWarning},
        // No established state: the default Boot is NOT presented as a state.
        // ServiceRequired without a runtime lease: Restricted home, default
        // Boot, not ready -> "not ready", never Boot as a proven state.
        {ProcessState::Boot, FermentationHomeMode::Restricted, false,
         "status-not-ready", ThemeToken::StatusWarning},
        {ProcessState::Boot, FermentationHomeMode::Unavailable, false,
         "status-not-ready", ThemeToken::StatusWarning},
        {ProcessState::Boot, FermentationHomeMode::Unavailable, true,
         "unavailable", ThemeToken::TextSecondary},
    };
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto& item : cases) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = item.mode;
            snapshot.home.processState = item.state;
            snapshot.status.ready = item.ready;
            const auto row =
                diagnosticsRow(diagnosticsScreenAt(snapshot, 0U, locale), 2U);
            TEST_ASSERT_TRUE(rowHasText(row, localized(locale, "label-state")));
            TEST_ASSERT_TRUE(rowHasText(row, localized(locale, item.key)));
            if (item.state == ProcessState::Boot) {
                TEST_ASSERT_FALSE(
                    rowHasText(row, localized(locale, "process-state-boot")));
            }
            for (const auto& command : row) {
                if (command.text == localized(locale, item.key)) {
                    TEST_ASSERT_TRUE(command.token == item.tone);
                }
            }
        }
    }
}

void test_diagnostics_numbers_are_never_truncated_and_fit_the_field() {
    struct Case {
        double value;
        const char* text;
    };
    const Case cases[] = {
        {21.34, "21.3"}, {-21.36, "-21.4"}, {99.94, "99.9"},  {-99.94, "-99.9"},
        {99.95, "100"},  {99.96, "100"},    {-99.96, "-100"}, {-127.0, "-127"},
        {999.4, "999"},  {-999.4, "-999"},  {999.5, "+OVF"},  {-999.5, "-OVF"},
        {1e16, "+OVF"},  {-1e16, "-OVF"},   {1e100, "+OVF"},  {-1e100, "-OVF"},
        {-0.04, "0.0"},  {0.0, "0.0"},      {85.0, "85.0"},
    };
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto& item : cases) {
            const auto snapshot = diagnosticsSnapshot(
                fermentation::FermentationTemperatureRole::Cooling,
                device_platform::SensorQuality::Failed, item.value, item.value,
                item.value, 1000U);
            const auto row =
                diagnosticsRow(diagnosticsScreenAt(snapshot, 8U, locale), 0U);
            for (const char* label :
                 {"value-raw", "value-corrected", "value-filtered"}) {
                const auto text = localized(locale, label) + item.text;
                TEST_ASSERT_TRUE_MESSAGE(rowHasText(row, text), text.c_str());
                // The value (label + at most 5 glyphs, e.g. "R-99.9") stays
                // inside its fixed rectangle (7 px per glyph bound).
                for (const auto& command : row) {
                    if (command.text == text) {
                        TEST_ASSERT_TRUE(text.size() <= 6U);
                        TEST_ASSERT_TRUE(text.size() * 7U <=
                                         command.rect.width);
                    }
                }
            }
        }
        // Missing and non-finite values stay "--.-" (never 0, never a prefix).
        for (const double bad : {std::numeric_limits<double>::quiet_NaN(),
                                 std::numeric_limits<double>::infinity(),
                                 -std::numeric_limits<double>::infinity()}) {
            const auto snapshot = diagnosticsSnapshot(
                fermentation::FermentationTemperatureRole::Cooling,
                device_platform::SensorQuality::Failed, bad, std::nullopt, bad,
                std::nullopt);
            const auto row =
                diagnosticsRow(diagnosticsScreenAt(snapshot, 8U, locale), 0U);
            TEST_ASSERT_TRUE(
                rowHasText(row, localized(locale, "value-raw") + "--.-"));
            TEST_ASSERT_TRUE(
                rowHasText(row, localized(locale, "value-corrected") + "--.-"));
            TEST_ASSERT_TRUE(
                rowHasText(row, localized(locale, "value-filtered") + "--.-"));
        }
    }
}

void test_diagnostics_value_rows_are_self_contained_when_isolated() {
    using device_platform::SensorQuality;
    using fermentation::FermentationTemperatureRole;
    struct RoleCase {
        FermentationTemperatureRole role;
        const char* longKey;
        const char* shortKey;
        std::size_t valueRow;
    };
    const RoleCase roles[] = {
        {FermentationTemperatureRole::CabinetAir, "temperature-cabinet-air",
         "role-short-cabinet-air", 4U},
        {FermentationTemperatureRole::Product, "temperature-product",
         "role-short-product", 6U},
        {FermentationTemperatureRole::Cooling, "temperature-cooling",
         "role-short-cooling", 8U},
    };
    struct QualityCase {
        SensorQuality quality;
        const char* key;
    };
    const QualityCase qualities[] = {{SensorQuality::Valid, "quality-valid"},
                                     {SensorQuality::Stale, "quality-stale"},
                                     {SensorQuality::Failed, "quality-failed"}};
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto& role : roles) {
            for (const auto& quality : qualities) {
                struct ValueCase {
                    std::optional<double> raw, corrected, filtered;
                    const char *rawText, *correctedText, *filteredText;
                };
                const ValueCase valueCases[] = {
                    {21.34, 21.3, 21.26, "21.3", "21.3", "21.3"},
                    {-127.0, std::nullopt, std::nullopt, "-127", "--.-",
                     "--.-"},
                    {85.0, 85.0, 84.9, "85.0", "85.0", "84.9"},
                    {std::nullopt, std::nullopt, std::nullopt, "--.-", "--.-",
                     "--.-"},
                };
                for (const auto& value : valueCases) {
                    const auto snapshot = diagnosticsSnapshot(
                        role.role, quality.quality, value.raw, value.corrected,
                        value.filtered, 12345U);
                    // Window starts at the value row: the role row above is NOT
                    // visible.
                    const auto screen =
                        diagnosticsScreenAt(snapshot, role.valueRow, locale);
                    const auto row = diagnosticsRow(screen, 0U);
                    TEST_ASSERT_TRUE(
                        rowHasText(row, localized(locale, role.shortKey)));
                    TEST_ASSERT_TRUE(
                        rowHasText(row, localized(locale, quality.key)));
                    TEST_ASSERT_TRUE(rowHasText(
                        row, localized(locale, "value-raw") + value.rawText));
                    TEST_ASSERT_TRUE(
                        rowHasText(row, localized(locale, "value-corrected") +
                                            value.correctedText));
                    TEST_ASSERT_TRUE(
                        rowHasText(row, localized(locale, "value-filtered") +
                                            value.filteredText));
                    // The long role of the row above must not be needed.
                    TEST_ASSERT_FALSE(
                        rowHasText(row, localized(locale, role.longKey)));
                    const auto expected =
                        quality.quality == SensorQuality::Valid
                            ? device_platform::ThemeToken::TextPrimary
                            : device_platform::ThemeToken::StatusWarning;
                    for (const auto& command : row) {
                        if (command.text == localized(locale, role.shortKey))
                            continue;
                        TEST_ASSERT_TRUE(command.token == expected);
                    }
                }
                // Role row (a): long role, quality and age in seconds.
                const auto snapshot = diagnosticsSnapshot(
                    role.role, quality.quality, 21.3, 21.3, 21.3, 12345U);
                const auto rowA = diagnosticsRow(
                    diagnosticsScreenAt(snapshot, role.valueRow - 1U, locale),
                    0U);
                TEST_ASSERT_TRUE(
                    rowHasText(rowA, localized(locale, role.longKey)));
                TEST_ASSERT_TRUE(
                    rowHasText(rowA, localized(locale, quality.key)));
                TEST_ASSERT_TRUE(rowHasText(rowA, "12 s"));
            }
        }
        // Role without any TemperatureView: unavailable, never a measurement.
        fermentation::FermentationUiSnapshot none;
        none.home.mode = fermentation::FermentationHomeMode::Standby;
        const auto missing =
            diagnosticsRow(diagnosticsScreenAt(none, 4U, locale), 0U);
        TEST_ASSERT_TRUE(rowHasText(missing, localized(locale, "unavailable")));
        TEST_ASSERT_TRUE(
            rowHasText(missing, localized(locale, "value-raw") + "--.-"));
        const auto unknownAge =
            diagnosticsRow(diagnosticsScreenAt(none, 3U, locale), 0U);
        TEST_ASSERT_TRUE(rowHasText(unknownAge, "--"));
    }
}

void test_diagnostics_rows_stay_within_the_304px_budget_in_every_window() {
    // Conservative bound taken from the existing Technical layout (16 glyphs in
    // a 112 px field): at most 7 px per glyph; verified again on the board.
    constexpr std::size_t kPixelsPerGlyph = 7U;
    using device_platform::SensorQuality;
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto quality : {SensorQuality::Valid, SensorQuality::Stale,
                                   SensorQuality::Failed}) {
            auto snapshot = diagnosticsSnapshot(
                fermentation::FermentationTemperatureRole::Cooling, quality,
                -127.0, -127.0, -127.0, 99999000U);
            snapshot.status.presentation.resetCause =
                device_platform::ResetCause::PowerGlitch;
            snapshot.status.presentation.faultCode =
                fermentation::FaultCode::SafetySensorUnavailable;
            for (std::size_t index = 0U;
                 index < fermentation::kFermentationUiDiagnosticsRowCount;
                 ++index) {
                const auto screen =
                    diagnosticsScreenAt(snapshot, index, locale);
                std::vector<fermentation::main_ui::ScreenDrawCommand> texts;
                for (std::size_t row = 0U; row < 3U; ++row) {
                    const auto commands = diagnosticsRow(screen, row);
                    for (std::size_t a = 0U; a < commands.size(); ++a) {
                        const auto& rect = commands[a].rect;
                        TEST_ASSERT_TRUE(rect.left >= 8U);
                        TEST_ASSERT_TRUE(rect.left + rect.width <= 8U + 304U);
                        TEST_ASSERT_TRUE(commands[a].text.size() *
                                             kPixelsPerGlyph <=
                                         rect.width);
                        for (std::size_t b = a + 1U; b < commands.size(); ++b) {
                            TEST_ASSERT_FALSE(overlaps(rect, commands[b].rect));
                        }
                    }
                }
            }
        }
    }
}

void test_diagnostics_text_keys_exist_in_all_locales() {
    const char* keys[] = {"label-reset-cause",
                          "label-state",
                          "value-none",
                          "role-short-cabinet-air",
                          "role-short-product",
                          "role-short-cooling",
                          "reset-cause-unknown",
                          "reset-cause-power-on",
                          "reset-cause-external",
                          "reset-cause-software",
                          "reset-cause-panic",
                          "reset-cause-int-wdt",
                          "reset-cause-task-wdt",
                          "reset-cause-wdt",
                          "reset-cause-deep-sleep",
                          "reset-cause-brownout",
                          "reset-cause-power-glitch",
                          "reset-cause-cpu-lockup",
                          "reset-cause-other",
                          "value-raw",
                          "value-corrected",
                          "value-filtered"};
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto* key : keys) {
            const auto text = localized(locale, key);
            TEST_ASSERT_FALSE(text.empty());
            TEST_ASSERT_TRUE(text != key);
        }
    }
}

void test_content_pages_are_bounded_deterministic_and_do_not_overlap() {
    auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationUiSnapshot snapshot =
        snapshotWithMessagesForRender(4U);
    snapshot.home.mode = fermentation::FermentationHomeMode::ActiveRun;
    snapshot.home.processState = fermentation::ProcessState::Fermenting;
    snapshot.home.effectiveValues =
        fermentation::EffectiveRunValues{26.5, 125U};
    snapshot.status.presentation.faultCode =
        fermentation::FaultCode::SafetySensorUnavailable;
    snapshot.recovery.mode =
        fermentation::RecoveryViewMode::RecoveryRejectedOrFailClosed;
    for (const auto role :
         {fermentation::FermentationTemperatureRole::CabinetAir,
          fermentation::FermentationTemperatureRole::Product,
          fermentation::FermentationTemperatureRole::Cooling}) {
        fermentation::TemperatureView view;
        view.role = role;
        view.valueCelsius = 21.0;
        snapshot.temperatures.push_back(view);
    }
    constexpr std::size_t kContentPageCommandCapacity = 40U;
    const fermentation::FermentationUiPage pages[] = {
        fermentation::FermentationUiPage::ProgramSummary,
        fermentation::FermentationUiPage::Process,
        fermentation::FermentationUiPage::Technical,
        fermentation::FermentationUiPage::Messages,
        fermentation::FermentationUiPage::Completion,
        fermentation::FermentationUiPage::Status,
        fermentation::FermentationUiPage::Diagnostics,
        fermentation::FermentationUiPage::Service,
        fermentation::FermentationUiPage::Recovery,
        fermentation::FermentationUiPage::ManualHolding,
        fermentation::FermentationUiPage::ManualTimed,
        fermentation::FermentationUiPage::StopDialog,
    };
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto page : pages) {
            fermentation::FermentationTouchWorkspace workspace;
            if (page == fermentation::FermentationUiPage::ProgramSummary) {
                TEST_ASSERT_TRUE(workspace.selectProgram(
                    catalog.programs.back().program.id, catalog));
            } else {
                workspace.setPage(page);
            }
            const auto first =
                pageScreen(snapshot, workspace, locale, &catalog);
            const auto second =
                pageScreen(snapshot, workspace, locale, &catalog);
            TEST_ASSERT_TRUE(first.workspace.page == page);
            TEST_ASSERT_TRUE(first.commands.size() <=
                             kContentPageCommandCapacity);
            TEST_ASSERT_EQUAL_UINT32(first.commands.size(),
                                     second.commands.size());
            for (std::size_t index = 0U; index < first.commands.size();
                 ++index) {
                TEST_ASSERT_EQUAL_STRING(first.commands[index].text.c_str(),
                                         second.commands[index].text.c_str());
                TEST_ASSERT_EQUAL_UINT16(first.commands[index].rect.top,
                                         second.commands[index].rect.top);
            }
            for (std::size_t left = 0U; left < first.commands.size(); ++left) {
                const auto& a = first.commands[left];
                if (!isTextual(a.kind) || a.rect.top < 34U) {
                    continue;
                }
                assertWithinDisplay(a.rect);
                for (std::size_t right = left + 1U;
                     right < first.commands.size(); ++right) {
                    const auto& b = first.commands[right];
                    if (!isTextual(b.kind) || b.rect.top < 34U) {
                        continue;
                    }
                    TEST_ASSERT_FALSE(overlaps(a.rect, b.rect));
                }
            }
        }
    }
}

void test_s7_values_outside_sensor_rows_change_the_refresh_revision() {
    fermentation::FermentationUiSnapshot base;
    base.home.mode = fermentation::FermentationHomeMode::ActiveRun;
    base.home.effectiveValues = fermentation::EffectiveRunValues{25.0, 60U};
    const auto changes =
        std::array<void (*)(fermentation::FermentationUiSnapshot&), 6U>{
            [](fermentation::FermentationUiSnapshot& value) {
                value.home.processState =
                    fermentation::ProcessState::Fermenting;
            },
            [](fermentation::FermentationUiSnapshot& value) {
                value.home.effectiveValues->targetTemperatureCelsius = 26.0;
            },
            [](fermentation::FermentationUiSnapshot& value) {
                value.home.effectiveValues->remainingDurationMinutes = 59U;
            },
            [](fermentation::FermentationUiSnapshot& value) {
                value.status.ready = true;
            },
            [](fermentation::FermentationUiSnapshot& value) {
                value.status.presentation.faultCode =
                    fermentation::FaultCode::SafetySensorUnavailable;
            },
            [](fermentation::FermentationUiSnapshot& value) {
                value.recovery.mode =
                    fermentation::RecoveryViewMode::CurrentRunRecovered;
            },
        };
    for (const auto change : changes) {
        fermentation::FermentationUiRefreshRevisionTracker tracker;
        const auto before = tracker.publish(base);
        auto changed = base;
        change(changed);
        TEST_ASSERT_TRUE(tracker.publish(changed).value != before.value);
    }
}

void test_technical_sensor_values_change_the_key_without_a_refresh_revision() {
    using namespace fermentation;
    FermentationUiSnapshot snapshot;
    snapshot.temperatures.emplace_back();
    auto& air = snapshot.temperatures.front();
    air.valueCelsius = 21.412;
    air.quality.quality = device_platform::SensorQuality::Valid;
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::Technical);
    FermentationUiRefreshRevisionTracker tracker;
    const auto revision = tracker.publish(snapshot);
    snapshot.refreshRevision = revision;
    const auto first = keyFor(snapshot, workspace);

    air.valueCelsius = 21.437;
    TEST_ASSERT_TRUE(first == keyFor(snapshot, workspace));
    air.valueCelsius = 21.512;
    TEST_ASSERT_TRUE(first != keyFor(snapshot, workspace));
    air.valueCelsius = 21.412;
    air.quality.quality = device_platform::SensorQuality::Failed;
    TEST_ASSERT_TRUE(first != keyFor(snapshot, workspace));
    TEST_ASSERT_TRUE(revision == tracker.publish(snapshot));
}

void test_s7_text_packs_define_every_new_key_in_all_locales() {
    const auto packs = fermentation::makeFermentationUiTextPacks();
    const std::array<device_platform::TextKey, 6U> keys{
        fermentation::processStateTextKey(
            fermentation::ProcessState::ServiceMode),
        fermentation::recoveryModeTextKey(
            fermentation::RecoveryViewMode::Cooling),
        fermentation::sensorPreferenceTextKey(
            fermentation::SensorPreference::AirOnly),
        fermentation::runSensorModeTextKey(fermentation::RunSensorMode::Air),
        fermentation::completionModeTextKey(
            fermentation::CompletionMode::CoolAndHoldForDuration),
        fermentation::temperatureRoleTextKey(
            fermentation::FermentationTemperatureRole::Cooling)};
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto& key : keys) {
            const auto result = device_platform::resolveText(
                packs, device_platform::LocaleId{locale}, key);
            TEST_ASSERT_FALSE(result.value.empty());
            TEST_ASSERT_TRUE(result.value != key.value);
        }
    }
}

// S8: start-field rows, pager buttons, value edit page and keypad.
bool isCell(const std::optional<device_platform::DeviceUiTarget>& target,
            std::uint8_t row, std::uint8_t column) {
    return target.has_value() &&
           target->kind == device_platform::DeviceUiTargetKind::ContentCell &&
           target->row == row && target->column == column;
}

void test_program_summary_rows_and_pager_buttons_have_exact_hit_zones() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram("scroll-0", catalog));
    const auto screen = pageScreen(snapshot, workspace, "en", &catalog);
    const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
        return fermentation::main_ui::targetAt(screen, x, y);
    };
    // Three 40 px rows (y=64..184) left of the button strip.
    TEST_ASSERT_TRUE(isCell(at(8U, 64U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(251U, 103U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(8U, 104U), 1U, 0U));
    TEST_ASSERT_TRUE(isCell(at(100U, 183U), 2U, 0U));
    TEST_ASSERT_FALSE(at(100U, 184U).has_value());
    TEST_ASSERT_FALSE(at(100U, 63U).has_value());
    TEST_ASSERT_FALSE(at(7U, 80U).has_value());
    // The 4 px gap before the buttons is no target.
    TEST_ASSERT_FALSE(at(252U, 80U).has_value());
    TEST_ASSERT_FALSE(at(255U, 80U).has_value());
    // Pager buttons: up y=64..123, down y=124..183 (column 1).
    TEST_ASSERT_TRUE(isCell(at(256U, 64U), 0U, 1U));
    TEST_ASSERT_TRUE(isCell(at(311U, 123U), 0U, 1U));
    TEST_ASSERT_TRUE(isCell(at(256U, 124U), 1U, 1U));
    TEST_ASSERT_TRUE(isCell(at(311U, 183U), 1U, 1U));
    TEST_ASSERT_FALSE(at(312U, 80U).has_value());
}

void test_value_edit_page_shows_the_candidate_and_a_keypad_with_exact_zones() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram("scroll-0", catalog));
    auto screen = pageScreen(snapshot, workspace, "en", &catalog);
    // A tap on the target row opens the shared edit page.
    const auto opened = fermentation::main_ui::routePress(
        workspace, snapshot, screen, 40U, 80U, &catalog);
    TEST_ASSERT_TRUE(opened.navigated);
    screen = pageScreen(snapshot, workspace, "en", &catalog);
    TEST_ASSERT_TRUE(screen.workspace.page ==
                     fermentation::FermentationUiPage::ValueEdit);
    TEST_ASSERT_TRUE(hasText(screen, "Target temp."));
    TEST_ASSERT_TRUE(hasText(screen, "25.0 C"));
    for (const auto* label :
         {"1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "0", "+/-"}) {
        TEST_ASSERT_TRUE(hasText(screen, label));
    }
    // Bottom slots: Cancel | Backspace | Clear | Commit.
    TEST_ASSERT_TRUE(hasText(screen, "Cancel"));
    TEST_ASSERT_TRUE(hasText(screen, "Del"));
    TEST_ASSERT_TRUE(hasText(screen, "Clear"));
    TEST_ASSERT_TRUE(hasText(screen, "OK"));

    const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
        return fermentation::main_ui::targetAt(screen, x, y);
    };
    // 4 x 3 keys of 98 x 32 px on a 102 x 34 px pitch from (8, 62).
    TEST_ASSERT_TRUE(isCell(at(8U, 62U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(105U, 93U), 0U, 0U));
    TEST_ASSERT_FALSE(at(106U, 70U).has_value());  // gap between columns
    TEST_ASSERT_FALSE(at(109U, 70U).has_value());
    TEST_ASSERT_TRUE(isCell(at(110U, 62U), 0U, 1U));
    TEST_ASSERT_TRUE(isCell(at(309U, 62U), 0U, 2U));
    TEST_ASSERT_FALSE(at(310U, 70U).has_value());
    // Every key row is active over its whole 34 px height (no row gap).
    TEST_ASSERT_TRUE(isCell(at(50U, 94U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(50U, 95U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(50U, 96U), 1U, 0U));
    TEST_ASSERT_TRUE(isCell(at(50U, 129U), 1U, 0U));
    TEST_ASSERT_TRUE(isCell(at(50U, 130U), 2U, 0U));
    TEST_ASSERT_TRUE(isCell(at(8U, 164U), 3U, 0U));
    TEST_ASSERT_TRUE(isCell(at(309U, 195U), 3U, 2U));
    TEST_ASSERT_TRUE(isCell(at(50U, 197U), 3U, 0U));
    TEST_ASSERT_FALSE(at(50U, 198U).has_value());
    TEST_ASSERT_FALSE(at(50U, 61U).has_value());
    // The 34 px touch height of every row is the D8 acceptance criterion: all
    // 34 pixel lines of a row resolve to that row's key.
    for (std::uint8_t row = 0U; row < 4U; ++row) {
        for (std::uint16_t line = 0U; line < 34U; ++line) {
            TEST_ASSERT_TRUE(isCell(
                at(50U, static_cast<std::uint16_t>(62U + row * 34U + line)),
                row, 0U));
        }
    }

    // The held key draws press feedback exactly on its face.
    const auto held = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"},
        device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::ContentCell, 0U, 3U, 1U},
        &catalog);
    const auto feedback = std::find_if(
        held.commands.begin(), held.commands.end(), [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::PressFeedback;
        });
    TEST_ASSERT_TRUE(feedback != held.commands.end());
    TEST_ASSERT_EQUAL_UINT16(110U, feedback->rect.left);
    TEST_ASSERT_EQUAL_UINT16(164U, feedback->rect.top);
    TEST_ASSERT_EQUAL_UINT16(98U, feedback->rect.width);
    TEST_ASSERT_EQUAL_UINT16(34U, feedback->rect.height);
}

void test_value_edit_page_has_no_overlap_and_a_bounded_command_count() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    for (const auto* locale : {"en", "de", "es"}) {
        fermentation::FermentationTouchWorkspace workspace;
        TEST_ASSERT_TRUE(workspace.selectProgram("scroll-0", catalog));
        auto screen = pageScreen(snapshot, workspace, locale, &catalog);
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(
                             workspace, snapshot, screen, 40U, 80U, &catalog)
                             .navigated);
        screen = pageScreen(snapshot, workspace, locale, &catalog);
        TEST_ASSERT_TRUE(screen.commands.size() <= 60U);
        for (std::size_t left = 0U; left < screen.commands.size(); ++left) {
            const auto& a = screen.commands[left];
            if (!isTextual(a.kind) || a.rect.top < 34U) {
                continue;
            }
            assertWithinDisplay(a.rect);
            for (std::size_t right = left + 1U; right < screen.commands.size();
                 ++right) {
                const auto& b = screen.commands[right];
                if (!isTextual(b.kind) || b.rect.top < 34U) {
                    continue;
                }
                TEST_ASSERT_FALSE(overlaps(a.rect, b.rect));
            }
        }
    }
}

void test_summary_press_feedback_follows_row_and_button_geometry() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeScrollableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(workspace.selectProgram("scroll-0", catalog));
    const auto feedbackFor = [&](std::uint8_t row, std::uint8_t column) {
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
            device_platform::LocaleId{"en"},
            device_platform::DeviceUiTarget{
                device_platform::DeviceUiTargetKind::ContentCell, 0U, row,
                column},
            &catalog);
        const auto found = std::find_if(
            screen.commands.begin(), screen.commands.end(),
            [](const auto& command) {
                return command.kind ==
                       fermentation::main_ui::ScreenDrawKind::PressFeedback;
            });
        TEST_ASSERT_TRUE(found != screen.commands.end());
        return found->rect;
    };
    const auto row = feedbackFor(1U, 0U);
    TEST_ASSERT_EQUAL_UINT16(8U, row.left);
    TEST_ASSERT_EQUAL_UINT16(104U, row.top);
    TEST_ASSERT_EQUAL_UINT16(244U, row.width);
    TEST_ASSERT_EQUAL_UINT16(40U, row.height);
    const auto down = feedbackFor(1U, 1U);
    TEST_ASSERT_EQUAL_UINT16(256U, down.left);
    TEST_ASSERT_EQUAL_UINT16(124U, down.top);
    TEST_ASSERT_EQUAL_UINT16(56U, down.width);
}

void test_start_value_labels_exist_in_all_locales() {
    for (const auto* key :
         {"label-cooling", "label-hold", "field-target", "field-duration",
          "field-cooling", "field-hold", "backspace", "clear",
          "start-values-invalid", "manual-parameters-not-released"}) {
        for (const auto* locale : {"en", "de", "es"}) {
            const auto result = device_platform::resolveText(
                fermentation::makeFermentationUiTextPacks(),
                device_platform::LocaleId{locale},
                fermentation::fermentationTextKey(key));
            TEST_ASSERT_FALSE(result.value.empty());
            TEST_ASSERT_TRUE(result.value != key);
        }
    }
}

// S9: manual pages show real run values, the not-released reason and keep the
// page's own content clear of the field rows.
void test_manual_pages_show_real_values_and_the_not_released_reason() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::ManualHolding);
    auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Target: --.- C"));
    TEST_ASSERT_TRUE(hasText(screen, "Preheat: Off"));
    TEST_ASSERT_TRUE(hasText(screen, "Sensor: Air"));
    // No technical limit is offered as a value.
    TEST_ASSERT_FALSE(hasText(screen, "Duration: --"));
    const auto reason = localized("en", "manual-parameters-not-released");
    const fermentation::main_ui::ScreenDrawCommand* reasonCommand = nullptr;
    for (const auto& command : screen.commands) {
        if (command.text == reason) reasonCommand = &command;
    }
    TEST_ASSERT_NOT_NULL(reasonCommand);
    TEST_ASSERT_EQUAL_UINT16(182U, reasonCommand->rect.top);
    // The confirm slot (2) is drawn disabled.
    TEST_ASSERT_FALSE(screen.workspace.bottomSlots[2].enabled);

    for (const auto* locale : {"de", "es"}) {
        const auto localizedScreen = pageScreen(snapshot, workspace, locale);
        TEST_ASSERT_TRUE(
            hasText(localizedScreen,
                    localized(locale, "manual-parameters-not-released")));
    }
}

void test_cooling_plan_row_has_its_own_hit_zone_below_the_page_content() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Completed;
    snapshot.home.processState = fermentation::ProcessState::Completed;
    snapshot.home.effectiveValues = fermentation::EffectiveRunValues{25.0, 0U};
    for (const auto page : {fermentation::FermentationUiPage::StopDialog,
                            fermentation::FermentationUiPage::Completion}) {
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(page);
        const auto screen = pageScreen(snapshot, workspace);
        const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
            return fermentation::main_ui::targetAt(screen, x, y);
        };
        // Row 0 (y=64..103) is page content; the single field is row 1.
        TEST_ASSERT_FALSE(at(50U, 70U).has_value());
        TEST_ASSERT_TRUE(isCell(at(50U, 104U), 1U, 0U));
        TEST_ASSERT_TRUE(isCell(at(50U, 143U), 1U, 0U));
        TEST_ASSERT_FALSE(at(50U, 144U).has_value());
        // One field: no pager buttons.
        TEST_ASSERT_FALSE(at(280U, 80U).has_value());
        TEST_ASSERT_FALSE(at(280U, 130U).has_value());
        TEST_ASSERT_TRUE(hasText(screen, "Cooling: --.- C"));
    }
    // The completion page keeps its own state and target lines.
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Completion);
    const auto screen = pageScreen(snapshot, workspace);
    TEST_ASSERT_TRUE(hasText(screen, "Target: 25.0 C"));
    TEST_ASSERT_TRUE(hasText(screen, "Completed"));
}

// ---- S10: settings, keyboard and program editor rendering
// --------------------

fermentation::main_ui::RepresentativeScreen settingsScreen(
    fermentation::FermentationTouchWorkspace& workspace,
    const fermentation::FermentationUiSnapshot& snapshot, const char* locale,
    const fermentation::ProgramCatalog* catalog = nullptr) {
    return pageScreen(snapshot, workspace, locale, catalog);
}

void test_settings_page_draws_the_rows_in_the_decided_order() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.service.available = true;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.adoptDeviceName("Keller");
    workspace.setPage(fermentation::FermentationUiPage::Settings);
    auto screen = settingsScreen(workspace, snapshot, "en");
    TEST_ASSERT_TRUE(hasText(screen, "Settings"));
    TEST_ASSERT_TRUE(hasText(screen, "1/6"));
    // Window 0: Language (with the active endonym), Time / zone, Device name.
    TEST_ASSERT_TRUE(hasText(screen, "Language"));
    TEST_ASSERT_TRUE(hasText(screen, "English"));
    TEST_ASSERT_TRUE(hasText(screen, "Time / zone"));
    TEST_ASSERT_TRUE(hasText(screen, "Device name"));
    TEST_ASSERT_TRUE(hasText(screen, "Keller"));
    TEST_ASSERT_FALSE(hasText(screen, "Service (PIN)"));
    const auto top = [&screen](const char* text) {
        for (const auto& command : screen.commands)
            if (command.text == text) return command.rect.top;
        TEST_ASSERT_TRUE(false);
        return std::uint16_t{0U};
    };
    TEST_ASSERT_TRUE(top("Language") < top("Time / zone"));
    TEST_ASSERT_TRUE(top("Time / zone") < top("Device name"));

    // Scroll to the end: WLAN, Web access, Service (PIN).
    // The bottom slot 2 (x=160..239) is "down".
    workspace.setPage(fermentation::FermentationUiPage::Settings);
    for (int step = 0; step < 3; ++step) {
        screen = settingsScreen(workspace, snapshot, "en");
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(workspace, snapshot,
                                                           screen, 200U, 220U)
                             .navigated);
    }
    screen = settingsScreen(workspace, snapshot, "en");
    TEST_ASSERT_TRUE(hasText(screen, "WLAN"));
    TEST_ASSERT_TRUE(hasText(screen, "Web access"));
    TEST_ASSERT_TRUE(hasText(screen, "Service (PIN)"));
    TEST_ASSERT_TRUE(hasText(screen, "4/6"));
    TEST_ASSERT_FALSE(hasText(screen, "Language"));

    // German and Spanish: the slot label stays short (68 px), the title long.
    fermentation::FermentationTouchWorkspace german;
    german.adoptDeviceName("Keller");
    german.setPage(fermentation::FermentationUiPage::Settings);
    screen = settingsScreen(german, snapshot, "de");
    TEST_ASSERT_TRUE(hasText(screen, "Einstellungen"));
    TEST_ASSERT_TRUE(hasText(screen, "Sprache"));
    TEST_ASSERT_TRUE(hasText(screen, "Zeit / Zeitzone"));
    TEST_ASSERT_TRUE(hasText(screen, "Geraetename"));
    fermentation::FermentationTouchWorkspace home;
    const auto homeScreen = settingsScreen(home, snapshot, "de");
    TEST_ASSERT_TRUE(hasText(homeScreen, "Einstell."));
}

void test_settings_disabled_rows_show_their_reason() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::ActiveRun;
    snapshot.home.activeRunId = "e1-c1";
    snapshot.service.available = false;
    snapshot.service.unavailableReason =
        fermentation::fermentationTextKey("service-locked");
    fermentation::FermentationTouchWorkspace workspace;
    workspace.adoptDeviceName("Keller");
    workspace.setPage(fermentation::FermentationUiPage::Settings);
    auto screen = settingsScreen(workspace, snapshot, "en");
    // The device name is replaced by the reason while a run is active.
    TEST_ASSERT_TRUE(hasText(screen, "locked during run"));
    TEST_ASSERT_FALSE(hasText(screen, "Keller"));
    for (int step = 0; step < 3; ++step) {
        screen = settingsScreen(workspace, snapshot, "en");
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(workspace, snapshot,
                                                           screen, 200U, 220U)
                             .navigated);
    }
    screen = settingsScreen(workspace, snapshot, "en");
    TEST_ASSERT_TRUE(hasText(screen, "Service (PIN)"));
    // Issue #188 A (G3): the Service row is always a target without a lock
    // reason; the reason stays on the Service page.
    TEST_ASSERT_FALSE(hasText(screen, "Service unavailable"));
}

void test_settings_rows_are_list_cells_with_exact_hit_zones() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Settings);
    const auto screen = settingsScreen(workspace, snapshot, "en");
    const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
        return fermentation::main_ui::targetAt(screen, x, y);
    };
    TEST_ASSERT_TRUE(isCell(at(8U, 64U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(311U, 103U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(8U, 104U), 1U, 0U));
    TEST_ASSERT_TRUE(isCell(at(100U, 183U), 2U, 0U));
    TEST_ASSERT_FALSE(at(100U, 184U).has_value());
    // The held row draws press feedback over the full row.
    const auto held = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"},
        device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::ContentCell, 0U, 1U, 0U});
    const auto feedback = std::find_if(
        held.commands.begin(), held.commands.end(), [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::PressFeedback;
        });
    TEST_ASSERT_TRUE(feedback != held.commands.end());
    TEST_ASSERT_EQUAL_UINT16(104U, feedback->rect.top);
    TEST_ASSERT_EQUAL_UINT16(40U, feedback->rect.height);
}

void test_keyboard_page_draws_the_mode_keys_and_has_exact_34px_hit_rows() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.adoptDeviceName("Keller");
    workspace.setPage(fermentation::FermentationUiPage::Settings);
    auto screen = settingsScreen(workspace, snapshot, "en");
    // Device name row is row 2: scroll the window to it and open the editor.
    for (int step = 0; step < 2; ++step) {
        screen = settingsScreen(workspace, snapshot, "en");
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(workspace, snapshot,
                                                           screen, 200U, 220U)
                             .navigated);
    }
    screen = settingsScreen(workspace, snapshot, "en");
    TEST_ASSERT_TRUE(
        fermentation::main_ui::routePress(workspace, snapshot, screen, 40U, 80U)
            .navigated);
    screen = settingsScreen(workspace, snapshot, "en");
    TEST_ASSERT_TRUE(screen.workspace.page ==
                     fermentation::FermentationUiPage::TextEdit);
    TEST_ASSERT_TRUE(hasText(screen, "Device name"));
    TEST_ASSERT_TRUE(hasText(screen, "Keller_"));
    // Lower case letters, the common bottom row and the slot labels.
    for (const auto* key :
         {"a", "j", "k", "t", "u", "z", "Clear", "Space", "-", "."}) {
        TEST_ASSERT_TRUE(hasText(screen, key));
    }
    TEST_ASSERT_FALSE(hasText(screen, "A"));
    TEST_ASSERT_TRUE(hasText(screen, "abc"));
    TEST_ASSERT_TRUE(hasText(screen, "Cancel"));
    TEST_ASSERT_TRUE(hasText(screen, "Del"));
    TEST_ASSERT_TRUE(hasText(screen, "OK"));

    const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
        return fermentation::main_ui::targetAt(screen, x, y);
    };
    // 10 columns of 30 px from x=8, 4 rows of 34 px from y=62; every pixel of a
    // key cell resolves to it (no dead gaps), nothing outside the grid does.
    for (std::uint8_t row = 0U; row < 4U; ++row) {
        for (std::uint16_t line = 0U; line < 34U; ++line) {
            TEST_ASSERT_TRUE(isCell(
                at(20U, static_cast<std::uint16_t>(62U + row * 34U + line)),
                row, 0U));
        }
    }
    for (std::uint8_t column = 0U; column < 10U; ++column) {
        for (std::uint16_t offset = 0U; offset < 30U; ++offset) {
            TEST_ASSERT_TRUE(isCell(
                at(static_cast<std::uint16_t>(8U + column * 30U + offset), 70U),
                0U, column));
        }
    }
    TEST_ASSERT_FALSE(at(7U, 70U).has_value());
    TEST_ASSERT_FALSE(at(308U, 70U).has_value());
    TEST_ASSERT_FALSE(at(20U, 61U).has_value());
    TEST_ASSERT_FALSE(at(20U, 198U).has_value());
    // Press feedback covers the touch cell.
    const auto held = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, workspace, fermentation::makeFermentationUiTextPacks(),
        device_platform::LocaleId{"en"},
        device_platform::DeviceUiTarget{
            device_platform::DeviceUiTargetKind::ContentCell, 0U, 2U, 7U});
    const auto feedback = std::find_if(
        held.commands.begin(), held.commands.end(), [](const auto& command) {
            return command.kind ==
                   fermentation::main_ui::ScreenDrawKind::PressFeedback;
        });
    TEST_ASSERT_TRUE(feedback != held.commands.end());
    TEST_ASSERT_EQUAL_UINT16(218U, feedback->rect.left);
    TEST_ASSERT_EQUAL_UINT16(130U, feedback->rect.top);
    TEST_ASSERT_EQUAL_UINT16(30U, feedback->rect.width);
    TEST_ASSERT_EQUAL_UINT16(34U, feedback->rect.height);
}

void test_keyboard_page_shows_the_tail_of_a_long_multibyte_candidate() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    std::string longName;
    for (int index = 0; index < 20; ++index)
        longName +=
            "\xC3\xBC"
            "x";
    workspace.adoptDeviceName(longName);
    workspace.setPage(fermentation::FermentationUiPage::Settings);
    auto screen = settingsScreen(workspace, snapshot, "en");
    for (int step = 0; step < 2; ++step) {
        screen = settingsScreen(workspace, snapshot, "en");
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(workspace, snapshot,
                                                           screen, 200U, 220U)
                             .navigated);
    }
    screen = settingsScreen(workspace, snapshot, "en");
    TEST_ASSERT_TRUE(
        fermentation::main_ui::routePress(workspace, snapshot, screen, 40U, 80U)
            .navigated);
    screen = settingsScreen(workspace, snapshot, "en");
    const fermentation::main_ui::ScreenDrawCommand* shown = nullptr;
    for (const auto& command : screen.commands) {
        if (command.rect.top == 40U && command.rect.left == 112U)
            shown = &command;
    }
    TEST_ASSERT_NOT_NULL(shown);
    // Prefixed, ends with the cursor, and never cut inside a character.
    TEST_ASSERT_TRUE(shown->text.rfind("..", 0U) == 0U);
    TEST_ASSERT_TRUE(shown->text.back() == '_');
    const auto body = shown->text.substr(2U, shown->text.size() - 3U);
    TEST_ASSERT_TRUE(body.size() <= 28U);
    TEST_ASSERT_TRUE((static_cast<unsigned char>(body.front()) & 0xC0U) !=
                     0x80U);
}

void test_program_editor_draws_rows_marks_changes_and_has_pager_buttons() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeRunnableCatalogForTest();
    fermentation::FermentationTouchWorkspace workspace;
    TEST_ASSERT_TRUE(
        workspace.selectProgram(catalog.programs.back().program.id, catalog));
    workspace.setPage(fermentation::FermentationUiPage::ProgramEdit);
    auto edited = catalog.programs.back();
    edited.program.name = "Roggen";
    edited.program.fermentationStages.front().durationMinutes = 75U;
    workspace.setProgramEditCandidate(edited);
    auto screen = settingsScreen(workspace, snapshot, "en", &catalog);
    // Name changed -> marked; the notes row follows; target row is third.
    TEST_ASSERT_TRUE(hasText(screen, "Name: Roggen *"));
    TEST_ASSERT_TRUE(hasText(screen, "Note: -"));
    TEST_ASSERT_TRUE(hasText(screen, "Target: 25.0 C"));
    const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
        return fermentation::main_ui::targetAt(screen, x, y);
    };
    TEST_ASSERT_TRUE(isCell(at(8U, 64U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(251U, 183U), 2U, 0U));
    TEST_ASSERT_FALSE(at(252U, 80U).has_value());
    TEST_ASSERT_TRUE(isCell(at(256U, 64U), 0U, 1U));
    TEST_ASSERT_TRUE(isCell(at(311U, 183U), 1U, 1U));

    // Scrolling three rows shows the duration row marked as changed.
    for (int step = 0; step < 3; ++step) {
        screen = settingsScreen(workspace, snapshot, "en", &catalog);
        TEST_ASSERT_TRUE(fermentation::main_ui::routePress(
                             workspace, snapshot, screen, 280U, 150U, &catalog)
                             .navigated);
    }
    screen = settingsScreen(workspace, snapshot, "en", &catalog);
    TEST_ASSERT_TRUE(hasText(screen, "Duration: 75 min *"));
}

void test_s10_pages_are_bounded_deterministic_and_do_not_overlap() {
    auto catalog = makeRunnableCatalogForTest();
    for (const auto* locale : {"en", "de", "es"}) {
        for (const auto page :
             {fermentation::FermentationUiPage::Settings,
              fermentation::FermentationUiPage::TextEdit,
              fermentation::FermentationUiPage::ProgramEdit,
              // The Service-PIN entry is an input page (Issue #188 A).
              fermentation::FermentationUiPage::Pin}) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
            snapshot.service.available = false;
            snapshot.service.unavailableReason =
                fermentation::fermentationTextKey("service-locked");
            fermentation::FermentationTouchWorkspace workspace;
            workspace.adoptDeviceName("Gaerschrank");
            TEST_ASSERT_TRUE(workspace.selectProgram(
                catalog.programs.back().program.id, catalog));
            workspace.setPage(page);
            const auto first =
                pageScreen(snapshot, workspace, locale, &catalog);
            const auto second =
                pageScreen(snapshot, workspace, locale, &catalog);
            TEST_ASSERT_TRUE(first.commands.size() <= 90U);
            TEST_ASSERT_EQUAL_UINT32(first.commands.size(),
                                     second.commands.size());
            for (std::size_t index = 0U; index < first.commands.size();
                 ++index) {
                TEST_ASSERT_EQUAL_STRING(first.commands[index].text.c_str(),
                                         second.commands[index].text.c_str());
            }
            for (std::size_t left = 0U; left < first.commands.size(); ++left) {
                const auto& a = first.commands[left];
                if (!isTextual(a.kind) || a.rect.top < 34U) {
                    continue;
                }
                assertWithinDisplay(a.rect);
                for (std::size_t right = left + 1U;
                     right < first.commands.size(); ++right) {
                    const auto& b = first.commands[right];
                    if (!isTextual(b.kind) || b.rect.top < 34U) {
                        continue;
                    }
                    TEST_ASSERT_FALSE(overlaps(a.rect, b.rect));
                }
            }
        }
    }
}

void test_s10_text_keys_exist_in_all_locales() {
    for (const auto* key : {"settings",
                            "settings-page",
                            "settings-time-zone",
                            "device-name",
                            "device-name-locked-run",
                            "device-name-change-failed",
                            "service-protected",
                            "pin-enter",
                            "pin-wrong",
                            "pin-locked",
                            "pin-not-provisioned",
                            "pin-unavailable",
                            "service-locked-state",
                            "sign-out",
                            "program-name",
                            "program-notes",
                            "space",
                            "kbd-lower",
                            "kbd-upper",
                            "kbd-digits",
                            "kbd-symbols",
                            "pf-name",
                            "pf-notes",
                            "pf-wait",
                            "pf-failure",
                            "pf-delay",
                            "pf-return",
                            "pf-reach",
                            "pt-wait",
                            "pt-delay",
                            "pt-reach",
                            "policy-fallback",
                            "policy-wait",
                            "discard",
                            "policy-stop",
                            "return-air",
                            "return-manual",
                            "return-auto"}) {
        for (const auto* locale : {"en", "de", "es"}) {
            const auto result = device_platform::resolveText(
                fermentation::makeFermentationUiTextPacks(),
                device_platform::LocaleId{locale},
                fermentation::fermentationTextKey(key));
            TEST_ASSERT_FALSE(result.value.empty());
            TEST_ASSERT_TRUE(result.value != key);
        }
    }
}

// Issue #188 A: the Service-PIN page on the keyboard grid geometry.
void test_pin_page_has_exact_pad_hit_zones_and_shows_only_a_mask() {
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::Pin);
    auto screen = pageScreen(snapshot, workspace);
    const auto at = [&screen](std::uint16_t x, std::uint16_t y) {
        return fermentation::main_ui::targetAt(screen, x, y);
    };
    // Row 0: digits 1..0 in ten 30 px columns from (8, 62), 34 px high.
    TEST_ASSERT_TRUE(isCell(at(8U, 62U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(37U, 95U), 0U, 0U));
    TEST_ASSERT_TRUE(isCell(at(38U, 62U), 0U, 1U));
    TEST_ASSERT_TRUE(isCell(at(307U, 95U), 0U, 9U));
    // Row 1: Backspace (columns 0-4) and Clear (5-9).
    TEST_ASSERT_TRUE(isCell(at(8U, 96U), 1U, 0U));
    TEST_ASSERT_TRUE(isCell(at(158U, 129U), 1U, 5U));
    // Below the pad and left of it: no pad target.
    TEST_ASSERT_FALSE(isCell(at(8U, 130U), 2U, 0U));
    TEST_ASSERT_FALSE(at(8U, 130U).has_value() &&
                      at(8U, 130U)->kind ==
                          device_platform::DeviceUiTargetKind::ContentCell);
    TEST_ASSERT_FALSE(at(4U, 70U).has_value() &&
                      at(4U, 70U)->kind ==
                          device_platform::DeviceUiTargetKind::ContentCell);
    TEST_ASSERT_TRUE(hasText(screen, "_"));
    TEST_ASSERT_TRUE(hasText(screen, "Enter 4-digit PIN"));
    TEST_ASSERT_TRUE(hasText(screen, "Del"));
    TEST_ASSERT_TRUE(hasText(screen, "Clear"));

    // Two digits: the entry line is a mask, the digits never appear there.
    for (const std::uint8_t column : {std::uint8_t{6U}, std::uint8_t{2U}}) {
        static_cast<void>(workspace.press(
            snapshot, {device_platform::DeviceUiTargetKind::ContentCell, 0U, 0U,
                       column}));
    }
    screen = pageScreen(snapshot, workspace);
    const auto entry = std::find_if(
        screen.commands.begin(), screen.commands.end(),
        [](const auto& command) {
            return command.kind ==
                       fermentation::main_ui::ScreenDrawKind::Text &&
                   command.rect.left == 96U && command.rect.top == 40U;
        });
    TEST_ASSERT_TRUE(entry != screen.commands.end());
    TEST_ASSERT_EQUAL_STRING("**_", entry->text.c_str());
    TEST_ASSERT_FALSE(hasText(screen, "73"));
}

void test_all_pages_draw_vector_stays_within_structural_bound() {
    using namespace fermentation;
    using namespace fermentation::main_ui;
    const auto packs = makeFermentationUiTextPacks();
    for (unsigned page = 0U;
         page <= static_cast<unsigned>(FermentationUiPage::SensorPreview);
         ++page) {
        for (const auto locale : {"de", "en", "es"}) {
            for (const auto mode : {FermentationHomeMode::Standby,
                                    FermentationHomeMode::ActiveRun,
                                    FermentationHomeMode::Recovery}) {
                FermentationUiSnapshot snapshot;
                snapshot.home.mode = mode;
                snapshot.service.available = true;
                FermentationTouchWorkspace workspace;
                workspace.setPage(static_cast<FermentationUiPage>(page));
                const auto screen = makeRepresentativeScreen(
                    snapshot, workspace, packs,
                    device_platform::LocaleId{locale},
                    device_platform::DeviceUiTarget{
                        device_platform::DeviceUiTargetKind::BottomSlot, 0U, 0U,
                        0U});
                TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaximumDrawCommands,
                                                 screen.commands.size());
                TEST_ASSERT_EQUAL_UINT32(kMaximumDrawCommands,
                                         screen.commands.capacity());
            }
        }
    }
}

// ---- #222 T222-13: every text command of every page and state ---------------

// Fixed texts are finite and listed in fixed_text_inventory.inc ("page|locale|
// kind|x|y|w|h|wrap|text", kind T = FittedText, N = Text): every text that is
// built only from texts of the text packs and separators, and single key caps.
// Dynamic fields (values, counters, names) are not listed one by one; each
// rectangle shape is declared below with its source and is proven at the worst
// case of its format by dynamic_field_worst_cases.inc, produced by the real
// renderer from extreme inputs. The geometry proof is replay-host-lvgl.py.
std::string inventoryEscape(const std::string& text) {
    std::string escaped;
    for (const auto raw : text) {
        const auto byte = static_cast<unsigned char>(raw);
        if (raw == '\\' || raw == '"') {
            escaped.push_back('\\');
            escaped.push_back(raw);
        } else if (byte < 0x20U || byte >= 0x7FU) {
            char octal[5];
            std::snprintf(octal, sizeof(octal), "\\%03o", byte);
            escaped += octal;
        } else {
            escaped.push_back(raw);
        }
    }
    return escaped;
}

struct DynamicField {
    const char* shape;  // "x|w|h|wrap" of the text rectangle
    char kind;  // V format bound, U user data (value may end at the field end)
    const char* source;
};

// Every dynamic rectangle shape of the local UI and where its text comes from.
constexpr DynamicField kDynamicFields[] = {
#include "dynamic_text_fields.inc"
};

class TextInventory {
   public:
    // `worst` marks screens produced from extreme inputs.
    void add(const char* page,
             const fermentation::main_ui::RepresentativeScreen& screen,
             const char* locale, bool worst) {
        const auto& texts = packTexts(locale);
        for (const auto& command : screen.commands) {
            const bool text =
                command.kind == fermentation::main_ui::ScreenDrawKind::Text ||
                command.kind ==
                    fermentation::main_ui::ScreenDrawKind::FittedText;
            if (!text || command.text.empty()) continue;
            // An enumeration value past its last enumerator (the sweeps run a
            // few values beyond) renders the visible technical key; that is no
            // text of the UI.
            if (command.text.rfind("fermentation.", 0U) == 0U) continue;
            const auto shape = std::to_string(command.rect.left) + "|" +
                               std::to_string(command.rect.width) + "|" +
                               std::to_string(command.rect.height) + "|" +
                               (command.wrapText ? "1" : "0");
            const auto line =
                std::string{page} + "|" + locale + "|" +
                (command.kind ==
                         fermentation::main_ui::ScreenDrawKind::FittedText
                     ? "T"
                     : "N") +
                "|" + std::to_string(command.rect.left) + "|" +
                std::to_string(command.rect.top) + "|" +
                std::to_string(command.rect.width) + "|" +
                std::to_string(command.rect.height) + "|" +
                (command.wrapText ? "1" : "0") + "|" + command.text;
            const auto cacheKey = std::string{locale} + "\x01" + command.text;
            auto classified = classified_.find(cacheKey);
            if (classified == classified_.end()) {
                classified =
                    classified_
                        .emplace(cacheKey,
                                 command.text.size() == 1U ||
                                     composedOfPackTexts(command.text, texts))
                        .first;
            }
            // The two new rows show a finite pair of codes. The older
            // generic fault field still has to fit any 16-bit hex value.
            const bool fixedControlCode =
                shape == "12|59|18|0" &&
                (command.text == "0x0301" || command.text == "0x0401");
            if (classified->second || fixedControlCode) {
                if (!worst) fixed_.insert(line);
                continue;
            }
            dynamicShapes_.insert(shape);
            examples_[shape] = command.text;
            // The user data pass records only the fixtures of names and notes.
            const bool marked =
                command.text.find("WWWWWWWW") != std::string::npos;
            if (worst && (pass == 'V' || marked))
                worstCases_.insert(std::string(1U, pass) + "|" + shape + "|" +
                                   line);
        }
    }
    const std::set<std::string>& fixed() const { return fixed_; }
    const std::set<std::string>& dynamicShapes() const {
        return dynamicShapes_;
    }
    std::set<std::string> worstCases_;
    // 'V': extreme values of formatted fields; 'U': widest user data.
    char pass = 'V';

    // The pack text values of a locale (fixed texts and their pieces).
    static const std::set<std::string>& packTexts(const char* locale) {
        static std::map<std::string, std::set<std::string>> cache;
        auto found = cache.find(locale);
        if (found == cache.end()) {
            std::set<std::string> values;
            for (const auto& pack :
                 fermentation::makeFermentationUiTextPacks()) {
                if (pack.locale.value() != locale) continue;
                for (const auto& entry : pack.translations)
                    values.insert(std::string{entry.value});
            }
            found = cache.emplace(locale, std::move(values)).first;
        }
        return found->second;
    }

   private:
    // True if the text is a sequence of pack texts and separators (and the
    // warning symbol), e.g. "Heatsink: Unavailable" or "End: Finish".
    static bool composedOfPackTexts(const std::string& full,
                                    const std::set<std::string>& values) {
        std::string text = full;
        if (text.rfind(fermentation::main_ui::kWarningSymbol, 0U) == 0U)
            text.erase(0U, std::strlen(fermentation::main_ui::kWarningSymbol));
        static const char* const separators[] = {": ", ", ", " ", ":", ","};
        std::vector<bool> reach(text.size() + 1U, false);
        reach[0] = true;
        for (std::size_t at = 0U; at < text.size(); ++at) {
            if (!reach[at]) continue;
            for (const auto* separator : separators) {
                const auto length = std::strlen(separator);
                if (text.compare(at, length, separator) == 0)
                    reach[at + length] = true;
            }
            for (const auto& value : values) {
                if (!value.empty() &&
                    text.compare(at, value.size(), value) == 0)
                    reach[at + value.size()] = true;
            }
        }
        return reach[text.size()];
    }
    std::set<std::string> fixed_;
    std::set<std::string> dynamicShapes_;

   public:
    std::map<std::string, std::string> examples_;

   private:
    std::map<std::string, bool> classified_;
};

// Composition of one complete frame (T222-13 d): every command lies on the
// display, no two text commands overlap, and the four bottom slots keep their
// touch targets.
void checkComposition(
    const char* page, const char* locale,
    const fermentation::main_ui::RepresentativeScreen& screen) {
    using fermentation::main_ui::ScreenDrawKind;
    std::vector<const fermentation::main_ui::ScreenDrawCommand*> texts;
    for (const auto& command : screen.commands) {
        const auto& r = command.rect;
        if (command.kind == ScreenDrawKind::Logo ||
            command.kind == ScreenDrawKind::QrCode)
            continue;
        TEST_ASSERT_LESS_OR_EQUAL_UINT32(320U, std::uint32_t{r.left} + r.width);
        TEST_ASSERT_LESS_OR_EQUAL_UINT32(240U, std::uint32_t{r.top} + r.height);
        if (isTextual(command.kind) && !command.text.empty())
            texts.push_back(&command);
    }
    for (std::size_t a = 0U; a < texts.size(); ++a) {
        for (std::size_t b = a + 1U; b < texts.size(); ++b) {
            // A text rectangle is 18 px for a 16 px line: compare the lines.
            auto first = texts[a]->rect;
            auto second = texts[b]->rect;
            first.height = static_cast<std::uint16_t>(first.height - 2U);
            second.height = static_cast<std::uint16_t>(second.height - 2U);
            if (overlaps(first, second)) {
                const auto message = std::string{page} + " " + locale + ": \"" +
                                     texts[a]->text + "\" overlaps \"" +
                                     texts[b]->text + "\"";
                TEST_FAIL_MESSAGE(message.c_str());
            }
        }
    }
    for (std::uint16_t slot = 0U; slot < 4U; ++slot) {
        const auto target = fermentation::main_ui::targetAt(
            screen, static_cast<std::uint16_t>(slot * 80U + 40U), 220U);
        TEST_ASSERT_TRUE(target.has_value());
        TEST_ASSERT_EQUAL_UINT8(slot, target->slotIndex);
    }
}

struct SweepInput {
    const fermentation::FermentationUiSnapshot* snapshot;
    fermentation::FermentationTouchWorkspace* workspace;
    const fermentation::ProgramCatalog* catalog;
    std::optional<device_platform::NetworkAccessPointInfo> accessPoint;
    device_platform::ClockViewInput clock;
};

void collectTexts(TextInventory& inventory, const char* page,
                  const SweepInput& input, bool worst) {
    static const auto packs = fermentation::makeFermentationUiTextPacks();
    for (const char* locale : {"de", "en", "es"}) {
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            *input.snapshot, *input.workspace, packs,
            device_platform::LocaleId{locale}, std::nullopt, input.catalog,
            device_platform::DeviceUiNetworkStatus::Connected, input.clock,
            input.accessPoint);
        inventory.add(page, screen, locale, worst);
        checkComposition(page, locale, screen);
    }
}

std::string seitenName(int page);

// Visits the first pager window and every further one the pager reaches: the
// page's own "down" slot where it has one, else the pager itself. The number of
// windows follows from the item count of the page view.
void collectPagerWindows(TextInventory& inventory, const char* page,
                         const SweepInput& input, bool worst,
                         bool openRows = false) {
    // The pages entered by pressing a row of the window (value edit, text edit,
    // choice pages), once per row of the window.
    const auto openEveryRow = [&] {
        if (!openRows) return;
        for (std::uint8_t row = 0U; row < 3U; ++row) {
            auto opened = *input.workspace;
            device_platform::DeviceUiTarget target;
            target.kind = device_platform::DeviceUiTargetKind::ContentCell;
            target.row = row;
            target.column = 0U;
            if (!opened.press(*input.snapshot, target, input.catalog).navigated)
                continue;
            SweepInput inner = input;
            inner.workspace = &opened;
            collectTexts(inventory,
                         seitenName(static_cast<int>(opened.page())).c_str(),
                         inner, worst);
        }
    };
    collectTexts(inventory, page, input, worst);
    openEveryRow();
    for (std::size_t window = 0U; window < 256U; ++window) {
        const auto view = input.workspace->view(*input.snapshot, input.catalog);
        if (!view.pager.canMoveDown()) break;
        bool moved = false;
        for (std::size_t slot = 0U; slot < view.slotActions.size(); ++slot) {
            if (view.slotActions[slot] ==
                    fermentation::FermentationUiWorkspaceSlotAction::
                        MovePagerDown &&
                view.bottomSlots[slot].enabled) {
                moved =
                    input.workspace
                        ->press(
                            *input.snapshot,
                            {device_platform::DeviceUiTargetKind::BottomSlot,
                             static_cast<std::uint8_t>(slot)},
                            input.catalog)
                        .navigated;
                break;
            }
        }
        if (!moved) {
            // Pages with the pager buttons at the right edge of the content.
            device_platform::DeviceUiTarget down;
            down.kind = device_platform::DeviceUiTargetKind::ContentCell;
            down.row = 1U;
            down.column = 1U;
            moved = input.workspace->press(*input.snapshot, down, input.catalog)
                        .navigated;
        }
        if (!moved) moved = input.workspace->movePagerDown();
        if (!moved) break;
        collectTexts(inventory, page, input, worst);
        openEveryRow();
    }
}

std::string seitenName(int page) {
    char name[16];
    std::snprintf(name, sizeof(name), "Seite%02d", page);
    return name;
}

void addTemperatures(fermentation::FermentationUiSnapshot& snapshot,
                     device_platform::SensorQuality quality, double value,
                     fermentation::TemperatureValueBasis basis,
                     std::uint64_t ageMs) {
    for (const auto role :
         {fermentation::FermentationTemperatureRole::CabinetAir,
          fermentation::FermentationTemperatureRole::Product,
          fermentation::FermentationTemperatureRole::Cooling}) {
        fermentation::TemperatureView view;
        view.role = role;
        view.valueCelsius = value;
        view.basis = basis;
        view.quality.quality = quality;
        view.quality.rawCelsius = value;
        view.quality.correctedCelsius = value;
        view.quality.filteredCelsius = value;
        view.quality.lastValidSampleAgeMs = ageMs;
        snapshot.temperatures.push_back(view);
    }
}

fermentation::RuntimeMessage makeMessage(std::uint32_t id,
                                         fermentation::MessageCode code,
                                         fermentation::MessageClass cls) {
    fermentation::RuntimeMessage message;
    message.id = id;
    message.code = code;
    message.messageClass = cls;
    message.active = true;
    return message;
}

// Every page, with every page state, over the text-selecting inputs: the
// states of the page itself, the values of each enumeration on its own (no
// product of independent states) and every pager window.
// ---- #28 sensor administration: every state of the sensor pages ------------
fermentation::FermentationUiSensorBusView sensorBusView(
    device_platform::Ds18b20DriverResult presence,
    std::initializer_list<device_platform::OneWireRom> roms,
    bool overflow = false, bool conflict = false) {
    fermentation::FermentationUiSensorBusView bus;
    bus.reported = true;
    bus.presence = presence;
    bus.enumerationResult = presence;
    for (const auto rom : roms) bus.roms[bus.count++] = rom;
    bus.overflow = overflow;
    bus.bindingConflict = conflict;
    return bus;
}

// Real ROMs with valid Dallas CRC (the canonical record validation checks it).
constexpr device_platform::OneWireRom kSensorAir = 0x160100000000FF28ULL;
constexpr device_platform::OneWireRom kSensorHeat = 0xF40200000000FF28ULL;
constexpr device_platform::OneWireRom kSensorProbe1 = 0x8B1100000000FF28ULL;
constexpr device_platform::OneWireRom kSensorProbe2 = 0x691200000000FF28ULL;
constexpr device_platform::OneWireRom kSensorProbe3 = 0x6300000000000C28ULL;
constexpr device_platform::OneWireRom kSensorProbe4 = 0x5400000000000D28ULL;
constexpr device_platform::OneWireRom kSensorSpareAir = 0xD100000000000A28ULL;
constexpr device_platform::OneWireRom kSensorSpareProduct =
    0xE600000000000B28ULL;

// A readable, valid record (two fixed roles, two product probes) on detected
// buses; `worst` puts the widest ROM text and the largest offsets through.
fermentation::FermentationUiSnapshot sensorSweepSnapshot(bool worst) {
    using device_platform::Ds18b20DriverResult;
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    snapshot.service.available = true;
    const device_platform::OneWireRom air = kSensorAir;
    // The widest offset text is "-9.999 C" (three decimals); the firmware limit
    // itself is +-10 C.
    const double offset = worst ? 9.999 : 0.5;
    auto& sensors = snapshot.sensors;
    sensors.configurationReadable = true;
    sensors.revision = fermentation::ServiceConfigurationRevision{7U};
    sensors.recordPresent = true;
    sensors.recordValid = true;
    sensors.recordFits = true;
    sensors.stored.hasChamberAir = true;
    sensors.stored.chamberAir = {air, offset};
    sensors.stored.hasHeatsink = true;
    sensors.stored.heatsink = {kSensorHeat, -offset};
    sensors.stored.productCount = 2U;
    sensors.stored.products[0] = {kSensorProbe1, offset};
    sensors.stored.products[1] = {kSensorProbe2, 0.0};
    sensors.bindingValid = true;
    sensors.expectedRomBus = sensorBusView(Ds18b20DriverResult::Ok,
                                           {air, kSensorHeat, kSensorSpareAir});
    // Exactly one device on the product bus (several are a wrong connection).
    sensors.singleDeviceBus =
        sensorBusView(Ds18b20DriverResult::Ok, {kSensorSpareProduct});
    sensors.sessionId = 3U;
    sensors.writeAuthorized = true;
    addTemperatures(snapshot, device_platform::SensorQuality::Valid, 21.5,
                    fermentation::TemperatureValueBasis::Qualified, 1200U);
    snapshot.temperatures[0].quality.identity =
        device_platform::SensorIdentity::create(air).identity;
    snapshot.temperatures[2].quality.identity =
        device_platform::SensorIdentity::create(kSensorHeat).identity;
    snapshot.temperatures[1].quality.identity =
        device_platform::SensorIdentity::create(kSensorProbe1).identity;
    return snapshot;
}

void sweepSensorTexts(TextInventory& inventory, bool worst) {
    using device_platform::Ds18b20DriverResult;
    using fermentation::FermentationUiPage;
    using fermentation::FermentationUiWorkspaceSlotAction;
    const auto collectPage =
        [&](const fermentation::FermentationUiSnapshot& snapshot,
            fermentation::FermentationTouchWorkspace& workspace) {
            collectPagerWindows(
                inventory,
                seitenName(static_cast<int>(workspace.page())).c_str(),
                {&snapshot, &workspace, nullptr, std::nullopt, {}}, worst);
        };
    const auto openList =
        [](const fermentation::FermentationUiSnapshot& snapshot) {
            fermentation::FermentationTouchWorkspace workspace;
            workspace.setPage(FermentationUiPage::SensorList);
            static_cast<void>(snapshot);
            return workspace;
        };
    const auto base = sensorSweepSnapshot(worst);

    // List states: configuration, record, enumeration and identity states.
    std::vector<fermentation::FermentationUiSnapshot> states;
    states.push_back(base);
    {
        auto s = base;
        s.sensors.configurationReadable = false;
        states.push_back(s);
        s = base;
        s.sensors.recordPresent = false;
        s.sensors.stored = {};
        states.push_back(s);
        s = base;
        s.sensors.recordValid = false;
        states.push_back(s);
        s = base;
        s.sensors.recordFits = false;
        states.push_back(s);
        s = base;
        s.sensors.expectedRomBus = {};
        s.sensors.singleDeviceBus = {};
        states.push_back(s);
        s = base;
        s.sensors.expectedRomBus =
            sensorBusView(Ds18b20DriverResult::Timeout, {});
        s.sensors.singleDeviceBus =
            sensorBusView(Ds18b20DriverResult::NotFound, {});
        states.push_back(s);
        s = base;
        s.sensors.expectedRomBus = sensorBusView(Ds18b20DriverResult::Ok,
                                                 {1U, 2U, 3U, 4U}, true, true);
        s.sensors.singleDeviceBus =
            sensorBusView(Ds18b20DriverResult::Ok, {1U, 2U, 3U, 4U}, true);
        states.push_back(s);
        s = base;
        // Several devices on the product bus: a conflict, all listed.
        s.sensors.singleDeviceBus = sensorBusView(
            Ds18b20DriverResult::Ok, {kSensorProbe1, kSensorSpareProduct});
        states.push_back(s);
        // The sampler's initial report: no determined fault.
        s = base;
        s.sensors.expectedRomBus = fermentation::FermentationUiSensorBusView{};
        s.sensors.expectedRomBus.reported = true;
        s.sensors.singleDeviceBus = s.sensors.expectedRomBus;
        states.push_back(s);
        // An existing but invalid record.
        s = base;
        s.sensors.recordValid = false;
        states.push_back(s);
        s = base;
        s.sensors.expectedRomBus = sensorBusView(Ds18b20DriverResult::Ok, {9U});
        s.sensors.singleDeviceBus =
            sensorBusView(Ds18b20DriverResult::Ok, {9U});
        states.push_back(s);
        // Used identity differs from the stored one, and no identity at all.
        s = base;
        s.temperatures[0].quality.identity =
            device_platform::SensorIdentity::create(0x1234U).identity;
        s.temperatures[1].quality.identity =
            device_platform::SensorIdentity::create(0x5678U).identity;
        s.temperatures[2].quality.identity.reset();
        states.push_back(s);
        for (const auto quality : {device_platform::SensorQuality::Stale,
                                   device_platform::SensorQuality::Failed}) {
            s = base;
            for (auto& view : s.temperatures) view.quality.quality = quality;
            states.push_back(s);
        }
        // Blocking reasons of the edit slot.
        s = base;
        s.sensors.writeAuthorized = false;
        states.push_back(s);
        s = base;
        s.service.available = false;
        states.push_back(s);
        s = base;
        s.sensors.runBlocksEdit = true;
        states.push_back(s);
        // A full product list has no add entry.
        s = base;
        s.sensors.stored.productCount = 4U;
        s.sensors.stored.products[2] = {kSensorProbe3, 0.0};
        s.sensors.stored.products[3] = {kSensorProbe4, 0.0};
        states.push_back(s);
    }
    for (const auto& snapshot : states) {
        auto workspace = openList(snapshot);
        collectPage(snapshot, workspace);
    }

    // Result feedback of every verdict.
    using fermentation::FermentationUiCommandResult;
    using Detail = fermentation::FermentationUiDetailStatus;
    const std::vector<fermentation::FermentationUiCommandDetail> verdicts{
        fermentation::ConfigurationCommitStatus::Activated,
        fermentation::ConfigurationCommitStatus::NoChange,
        fermentation::ConfigurationCommitStatus::ConfigurationConflictFailure,
        fermentation::ConfigurationCommitStatus::ConfigurationValidationFailure,
        fermentation::ConfigurationCommitStatus::PersistenceFailure,
        fermentation::ConfigurationPreviewStatus::NotAllowed,
        fermentation::ConfigurationPreviewStatus::InvalidCandidate,
        fermentation::ConfigurationPreviewStatus::StateChanged,
        Detail::SensorServiceLocked,
        Detail::SensorSessionChanged,
        Detail::SensorWriteNotAuthorized,
        Detail::SensorIdentityNotObserved,
        Detail::SensorDeltaNotAllowed,
    };
    for (const auto& verdict : verdicts) {
        auto workspace = openList(base);
        FermentationUiCommandResult result;
        result.detail = verdict;
        workspace.noteSensorCommissioningOutcome(result);
        collectPage(base, workspace);
    }
    {
        // An open candidate dropped by a session change shows "discarded".
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::SensorList);
        static_cast<void>(workspace.press(
            base, {device_platform::DeviceUiTargetKind::BottomSlot, 3U}));
        auto changed = base;
        changed.sensors.sessionId = 4U;
        workspace.reconcileSensorSession(changed);
        collectPage(changed, workspace);
    }

    // Edit and preview pages of every entry kind, driven by real presses.
    const auto slot = [&](fermentation::FermentationTouchWorkspace& workspace,
                          std::uint8_t index) {
        return workspace.press(
            base, {device_platform::DeviceUiTargetKind::BottomSlot, index});
    };
    const auto cell = [&](fermentation::FermentationTouchWorkspace& workspace,
                          std::uint8_t row) {
        return workspace.press(
            base,
            {device_platform::DeviceUiTargetKind::ContentCell, 0U, row, 0U});
    };
    {
        // First assignment of both fixed roles on an empty record: the edit
        // page with a ROM row per role and the two-change preview.
        auto unbound = base;
        unbound.sensors.recordPresent = false;
        unbound.sensors.stored = {};
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::SensorList);
        static_cast<void>(workspace.press(
            unbound, {device_platform::DeviceUiTargetKind::BottomSlot, 3U}));
        collectPage(unbound, workspace);
        static_cast<void>(workspace.press(
            unbound,
            {device_platform::DeviceUiTargetKind::ContentCell, 0U, 0U, 0U}));
        static_cast<void>(workspace.press(
            unbound,
            {device_platform::DeviceUiTargetKind::ContentCell, 0U, 1U, 0U}));
        collectPage(unbound, workspace);
        static_cast<void>(workspace.press(
            unbound, {device_platform::DeviceUiTargetKind::BottomSlot, 2U}));
        collectPage(unbound, workspace);
    }
    const auto entryCount = fermentation::sensorEntryCount(base.sensors);
    for (std::size_t entry = 0U; entry < entryCount; ++entry) {
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::SensorList);
        for (std::size_t line = 0U;
             line < entry * fermentation::kFermentationUiSensorLinesPerEntry;
             ++line) {
            static_cast<void>(slot(workspace, 2U));
        }
        static_cast<void>(slot(workspace, 3U));  // edit
        collectPage(base, workspace);
        // Row 0 (ROM or, for a stored product, the offset), then the other
        // row, then the preview.
        auto afterRom = workspace;
        static_cast<void>(cell(afterRom, 0U));
        collectPage(base, afterRom);
        static_cast<void>(slot(afterRom, 2U));  // preview (if offered)
        collectPage(base, afterRom);
        auto afterSecond = workspace;
        static_cast<void>(cell(afterSecond, 1U));  // offset, remove or ROM
        collectPage(base, afterSecond);
        // The offset keypad (after choosing a ROM for an added probe), a digit
        // and "ok", then the preview of the offset change.
        auto offsetFlow = workspace;
        const auto ref = offsetFlow.view(base).sensors->ref;
        if (ref.added) static_cast<void>(cell(offsetFlow, 0U));
        std::uint8_t offsetRow = 0U;
        for (std::uint8_t row = 0U; row < 2U; ++row) {
            if (fermentation::sensorEditRowAt(ref, row) ==
                fermentation::FermentationUiSensorEditRow::Offset)
                offsetRow = row;
        }
        static_cast<void>(cell(offsetFlow, offsetRow));
        collectPage(base, offsetFlow);
        static_cast<void>(offsetFlow.press(
            base,
            {device_platform::DeviceUiTargetKind::ContentCell, 0U, 1U, 1U}));
        static_cast<void>(slot(offsetFlow, 3U));  // ok
        static_cast<void>(slot(offsetFlow, 2U));  // preview
        collectPage(base, offsetFlow);
    }
}

void sweepAllTexts(TextInventory& inventory) {
    using fermentation::FermentationHomeMode;
    using fermentation::FermentationUiPage;
    using fermentation::ProcessState;
    auto catalog = makeRunnableCatalogForTest();
    const auto selectedId = catalog.programs.back().program.id;
    device_platform::NetworkAccessPointInfo accessPoint;
    accessPoint.ssid = "Fermentationsschrank";
    accessPoint.password = std::string(16U, 'A');
    accessPoint.ipv4Address = 0x0104A8C0U;
    device_platform::ClockViewInput trustedClock;
    trustedClock.trustedUtc = 86340;
    trustedClock.canonicalTimeZoneId = device_platform::TimeZoneId{
        device_platform::kSupportedTimeZones[0].canonicalIdentifier};
    trustedClock.timeZoneRule = device_platform::kSupportedTimeZones[0].rule;

    const auto allMessages = [] {
        std::vector<fermentation::MessageView> messages;
        std::uint32_t id = 1U;
        for (int cls = 0;
             cls <= static_cast<int>(fermentation::MessageClass::SafetyFault);
             ++cls) {
            for (int code = 0;
                 code <=
                 static_cast<int>(fermentation::MessageCode::SafetyFault);
                 ++code) {
                messages.push_back({makeMessage(
                    id++, static_cast<fermentation::MessageCode>(code),
                    static_cast<fermentation::MessageClass>(cls))});
            }
        }
        return messages;
    };

    // Home in every mode, process state and network mode.
    for (const auto mode :
         {FermentationHomeMode::Standby, FermentationHomeMode::ActiveRun,
          FermentationHomeMode::Waiting, FermentationHomeMode::Completed,
          FermentationHomeMode::Recovery, FermentationHomeMode::Restricted,
          FermentationHomeMode::Unavailable}) {
        for (int state = 0; state < 32; ++state) {
            for (const auto network :
                 {device_platform::NetworkMode::UNSELECTED,
                  device_platform::NetworkMode::AP_ONLY,
                  device_platform::NetworkMode::HOME_WIFI}) {
                fermentation::FermentationUiSnapshot snapshot;
                snapshot.home.mode = mode;
                snapshot.home.processState = static_cast<ProcessState>(state);
                snapshot.network.currentMode = network;
                fermentation::FermentationTouchWorkspace workspace;
                collectTexts(inventory, "Home",
                             {&snapshot, &workspace, &catalog, std::nullopt,
                              trustedClock},
                             false);
            }
        }
    }

    // Every page with its page states, and every pager window. The independent
    // states vary one at a time around a base state (no product).
    struct PageState {
        bool service = false;
        device_platform::NetworkMode network =
            device_platform::NetworkMode::UNSELECTED;
        fermentation::FermentationWebAccessState web =
            fermentation::FermentationWebAccessState::NotApplicable;
        int stage = 0;
        bool selected = false;
        bool ap = false;
    };
    std::vector<PageState> pageStates{PageState{}};
    for (const bool service : {true}) {
        PageState state;
        state.service = service;
        pageStates.push_back(state);
    }
    for (const auto network : {device_platform::NetworkMode::AP_ONLY,
                               device_platform::NetworkMode::HOME_WIFI}) {
        PageState state;
        state.network = network;
        pageStates.push_back(state);
    }
    for (const auto web :
         {fermentation::FermentationWebAccessState::Closed,
          fermentation::FermentationWebAccessState::WindowOpen}) {
        PageState state;
        state.web = web;
        pageStates.push_back(state);
    }
    for (int stage = 1;
         stage <= static_cast<int>(fermentation::FactoryResetStage::Finished);
         ++stage) {
        PageState state;
        state.stage = stage;
        pageStates.push_back(state);
    }
    {
        PageState state;
        state.selected = true;
        pageStates.push_back(state);
        state.ap = true;
        state.network = device_platform::NetworkMode::AP_ONLY;
        pageStates.push_back(state);
    }
    for (int page = static_cast<int>(FermentationUiPage::ProgramList);
         page <= static_cast<int>(FermentationUiPage::SensorPreview); ++page) {
        for (const auto& state : pageStates) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = FermentationHomeMode::Standby;
            snapshot.service.available = state.service;
            snapshot.network.currentMode = state.network;
            snapshot.webAccess = state.web;
            snapshot.factoryReset.stage =
                static_cast<fermentation::FactoryResetStage>(state.stage);
            snapshot.factoryReset.available = true;
            snapshot.messages = allMessages();
            addTemperatures(
                snapshot, device_platform::SensorQuality::Valid, 21.5,
                fermentation::TemperatureValueBasis::Qualified, 1200U);
            fermentation::FermentationTouchWorkspace workspace;
            if (state.selected) {
                TEST_ASSERT_TRUE(workspace.selectProgram(selectedId, catalog));
                workspace.setSelectedMessage(1U);
            }
            workspace.setPage(static_cast<FermentationUiPage>(page));
            collectPagerWindows(
                inventory, seitenName(page).c_str(),
                {&snapshot, &workspace, &catalog,
                 state.ap
                     ? std::optional<
                           device_platform::NetworkAccessPointInfo>{accessPoint}
                     : std::nullopt,
                 trustedClock},
                false);
        }
    }

    // Every value of the enumerations that select a text, on every page.
    // A value appended to an enumeration reaches a new text key, which the
    // key coverage test below reports.
    const auto sweepSnapshot = [&](int processState, int recoveryMode,
                                   int outcome, int cause,
                                   FermentationHomeMode mode, bool ready) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = mode;
        snapshot.home.processState = static_cast<ProcessState>(processState);
        snapshot.recovery.mode =
            static_cast<fermentation::RecoveryViewMode>(recoveryMode);
        snapshot.factoryReset.outcome =
            static_cast<fermentation::FactoryResetOutcome>(outcome);
        snapshot.factoryReset.stage = fermentation::FactoryResetStage::Finished;
        snapshot.factoryReset.available = true;
        snapshot.status.ready = ready;
        snapshot.status.presentation.resetCause =
            static_cast<device_platform::ResetCause>(cause);
        snapshot.messages = allMessages();
        snapshot.service.available = true;
        addTemperatures(snapshot, device_platform::SensorQuality::Valid, 21.5,
                        fermentation::TemperatureValueBasis::Qualified, 1200U);
        return snapshot;
    };
    // The pages whose renderer branches draw these enumerations: process state
    // (Home, Process, Completion, Status, Diagnostics), recovery mode (Status,
    // Recovery), factory reset outcome (FactoryReset), reset cause
    // (Diagnostics).
    for (const auto enumPage :
         {FermentationUiPage::Home, FermentationUiPage::Process,
          FermentationUiPage::Completion, FermentationUiPage::Status,
          FermentationUiPage::Diagnostics, FermentationUiPage::Recovery,
          FermentationUiPage::FactoryReset}) {
        const int page = static_cast<int>(enumPage);
        for (const auto mode :
             {FermentationHomeMode::Standby, FermentationHomeMode::ActiveRun,
              FermentationHomeMode::Recovery, FermentationHomeMode::Completed,
              FermentationHomeMode::Unavailable}) {
            for (const bool ready : {false, true}) {
                const auto visit = [&](int processState, int recoveryMode,
                                       int outcome, int cause) {
                    const auto snapshot =
                        sweepSnapshot(processState, recoveryMode, outcome,
                                      cause, mode, ready);
                    fermentation::FermentationTouchWorkspace workspace;
                    workspace.setPage(static_cast<FermentationUiPage>(page));
                    collectPagerWindows(inventory, seitenName(page).c_str(),
                                        {&snapshot, &workspace, &catalog,
                                         std::nullopt, trustedClock},
                                        false);
                };
                for (int v = 0; v < 32; ++v) visit(v, 0, 0, 0);
                for (int v = 0; v < 16; ++v) visit(0, v, 0, 0);
                for (int v = 0; v < 24; ++v) visit(0, 0, v, 0);
                for (int v = 0; v < 32; ++v) visit(0, 0, 0, v);
            }
        }
    }

    // The fixed FaultCode rows across both local pages and each Ack state.
    for (const auto page :
         {FermentationUiPage::Status, FermentationUiPage::Diagnostics}) {
        for (const bool acknowledged : {false, true}) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = FermentationHomeMode::Standby;
            addTemperatures(
                snapshot, device_platform::SensorQuality::Valid, 21.5,
                fermentation::TemperatureValueBasis::Qualified, 1200U);
            auto& state = snapshot.status.presentation;
            for (const auto code : fermentation::kPresentedControlFaults) {
                state.observedControlFaults |=
                    fermentation::ActuationInterlock::faultBit(code);
            }
            state.controlFaultEpisodes = {1U, 2U};
            if (acknowledged)
                state.acknowledgedControlFaults = state.observedControlFaults;
            fermentation::FermentationTouchWorkspace workspace;
            workspace.setPage(page);
            collectPagerWindows(
                inventory, seitenName(static_cast<int>(page)).c_str(),
                {&snapshot, &workspace, &catalog, std::nullopt, trustedClock},
                false);
        }
    }

    // Messages: every code and class, acknowledged, muted, resolved and
    // decision required, the list, the detail of each message and no message.
    for (int variant = 0; variant < 5; ++variant) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = FermentationHomeMode::Standby;
        snapshot.messages = allMessages();
        for (auto& view : snapshot.messages) {
            view.message.acknowledged = variant == 1;
            view.message.acousticMuted = variant == 2;
            view.message.resolved = variant == 3;
            view.message.decisionRequired = variant == 4;
        }
        for (const auto page :
             {FermentationUiPage::Messages, FermentationUiPage::MessageDetail,
              FermentationUiPage::Completion, FermentationUiPage::Home}) {
            for (const auto& view : snapshot.messages) {
                fermentation::FermentationTouchWorkspace workspace;
                workspace.setSelectedMessage(view.message.id);
                workspace.setPage(page);
                collectPagerWindows(inventory,
                                    seitenName(static_cast<int>(page)).c_str(),
                                    {&snapshot, &workspace, &catalog,
                                     std::nullopt, trustedClock},
                                    false);
            }
        }
    }
    {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = FermentationHomeMode::Standby;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::Messages);
        collectTexts(inventory, "Seite13",
                     {&snapshot, &workspace, &catalog, std::nullopt,
                      device_platform::ClockViewInput{}},
                     false);
    }

    // Clock: trusted and not trusted, on the clock page and in the header.
    for (const bool trusted : {false, true}) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = FermentationHomeMode::Standby;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::HeaderClock);
        collectTexts(
            inventory, "Seite23",
            {&snapshot, &workspace, &catalog, std::nullopt,
             trusted ? trustedClock : device_platform::ClockViewInput{}},
            false);
    }

    // Sensor quality on Home, Technical and Diagnostics, per quality and basis.
    for (const auto quality : {device_platform::SensorQuality::Valid,
                               device_platform::SensorQuality::Stale,
                               device_platform::SensorQuality::Failed}) {
        for (const auto basis :
             {fermentation::TemperatureValueBasis::Qualified,
              fermentation::TemperatureValueBasis::RawUnqualified}) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = FermentationHomeMode::Standby;
            addTemperatures(snapshot, quality, 21.5, basis, 12345U);
            for (const auto page :
                 {FermentationUiPage::Home, FermentationUiPage::Technical,
                  FermentationUiPage::Diagnostics}) {
                fermentation::FermentationTouchWorkspace workspace;
                workspace.setPage(page);
                collectPagerWindows(inventory,
                                    seitenName(static_cast<int>(page)).c_str(),
                                    {&snapshot, &workspace, &catalog,
                                     std::nullopt, trustedClock},
                                    false);
            }
        }
    }

    // Service PIN: every answer of the authentication owner.
    for (int status = 0;
         status <=
         static_cast<int>(fermentation::LocalServicePinStatus::Unavailable);
         ++status) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = FermentationHomeMode::Standby;
        snapshot.service.available = true;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::Pin);
        workspace.noteServicePinOutcome(
            {static_cast<fermentation::LocalServicePinStatus>(status), 30000U});
        collectTexts(
            inventory, "Seite19",
            {&snapshot, &workspace, &catalog, std::nullopt, trustedClock},
            false);
    }

    // Settings: at standby, with an active run (device name locked), after a
    // refused device name, and the language page after a refused change.
    for (const auto mode :
         {FermentationHomeMode::Standby, FermentationHomeMode::ActiveRun}) {
        for (const bool refused : {false, true}) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = mode;
            if (mode == FermentationHomeMode::ActiveRun)
                snapshot.home.activeRunId = "run-1";
            snapshot.service.available = true;
            fermentation::FermentationTouchWorkspace workspace;
            workspace.setPage(FermentationUiPage::Settings);
            if (refused) workspace.noteDeviceNameOutcome(false);
            collectPagerWindows(
                inventory, "Seite26",
                {&snapshot, &workspace, &catalog, std::nullopt, trustedClock},
                false, true);
            fermentation::FermentationTouchWorkspace language;
            language.setPage(FermentationUiPage::HeaderLanguage);
            if (refused) language.noteDisplayLanguageOutcome(false);
            collectTexts(
                inventory, "Seite21",
                {&snapshot, &language, &catalog, std::nullopt, trustedClock},
                false);
        }
    }

    // Program values: every value of each program enumeration on its own, on
    // every program page and pager window; a disabled, invalid and
    // not-installed program; invalid start values.
    using fermentation::CompletionMode;
    using fermentation::ProductSensorFailurePolicy;
    using fermentation::ReturnStrategy;
    using fermentation::SensorPreference;
    const auto programPages = [&](fermentation::ProgramCatalog& variant,
                                  bool invalidStart) {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = FermentationHomeMode::Standby;
        for (const auto page :
             {FermentationUiPage::ProgramList,
              FermentationUiPage::ProgramSummary,
              FermentationUiPage::ProgramEdit,
              FermentationUiPage::ProgramActions,
              FermentationUiPage::ProgramDeleteConfirmation}) {
            fermentation::FermentationTouchWorkspace workspace;
            if (!workspace.selectProgram(variant.programs.back().program.id,
                                         variant)) {
                workspace.setPage(page);
            } else {
                workspace.setPage(page);
            }
            if (invalidStart) {
                fermentation::FermentationUiStartCandidate candidate;
                candidate.programId = variant.programs.back().program.id;
                candidate.targetTemperatureCelsius = -1000.0;
                workspace.setStartCandidate(candidate);
            }
            if (page == FermentationUiPage::ProgramEdit) {
                workspace.setProgramEditOperation(
                    fermentation::FermentationUiProgramEditOperation::Edit);
                workspace.setProgramEditCandidate(variant.programs.back());
            }
            collectPagerWindows(
                inventory, seitenName(static_cast<int>(page)).c_str(),
                {&snapshot, &workspace, &variant, std::nullopt, trustedClock},
                false, true);
        }
    };
    for (int v = 0; v < 4; ++v) {
        auto variant = makeRunnableCatalogForTest();
        auto& program = variant.programs.back().program;
        program.sensorPreference = static_cast<SensorPreference>(v);
        programPages(variant, false);
    }
    for (int v = 0; v < 3; ++v) {
        auto variant = makeRunnableCatalogForTest();
        auto& program = variant.programs.back().program;
        program.productSensorFailure.policy =
            static_cast<ProductSensorFailurePolicy>(v);
        programPages(variant, false);
    }
    for (int v = 0; v < 3; ++v) {
        auto variant = makeRunnableCatalogForTest();
        auto& program = variant.programs.back().program;
        program.productSensorFailure.returnStrategy =
            static_cast<ReturnStrategy>(v);
        programPages(variant, false);
    }
    for (int v = 0; v < 4; ++v) {
        auto variant = makeRunnableCatalogForTest();
        auto& program = variant.programs.back().program;
        program.completion.mode = static_cast<CompletionMode>(v);
        if (v >= 2) {
            program.completion.coolingTargetCelsius = 8.0;
            program.completion.holdDurationMinutes = 120U;
        }
        programPages(variant, false);
    }
    {
        auto variant = makeRunnableCatalogForTest();
        variant.programs.back().program.preheat = true;
        programPages(variant, false);
        variant = makeRunnableCatalogForTest();
        variant.programs.back().program.enabled = false;
        programPages(variant, false);
        variant = makeRunnableCatalogForTest();
        variant.programs.back().program.maximumTargetReachMinutes = 0U;
        programPages(variant, false);
        variant = makeRunnableCatalogForTest();
        programPages(variant, true);
    }

    // The four keyboard modes.
    {
        fermentation::FermentationUiSnapshot snapshot;
        snapshot.home.mode = FermentationHomeMode::Standby;
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::TextEdit);
        for (int mode = 0; mode < 4; ++mode) {
            collectTexts(
                inventory, "Seite27",
                {&snapshot, &workspace, &catalog, std::nullopt, trustedClock},
                false);
            static_cast<void>(workspace.press(
                snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U},
                &catalog));
        }
    }
    // Sensor administration (#28): every state of the sensor pages.
    sweepSensorTexts(inventory, false);
}

// T222-13 (d), O4: the delete confirmation overlay shows the warning alone in
// two lines of its box, in both stages and every locale; the redundant
// "cancel  confirm" line is gone; the box lies in the content area above the
// bottom slots, is drawn before the slot labels and changes no touch target.
void test_issue222_confirmation_overlay_shows_the_warning_alone() {
    using fermentation::FermentationUiPage;
    using fermentation::main_ui::ScreenDrawKind;
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    auto catalog = makeRunnableCatalogForTest();
    const auto selectedId = catalog.programs.back().program.id;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    for (const auto page :
         {FermentationUiPage::ProgramDeleteConfirmation,
          FermentationUiPage::ProgramDeleteFinalConfirmation}) {
        for (const char* locale : {"de", "en", "es"}) {
            fermentation::FermentationTouchWorkspace workspace;
            TEST_ASSERT_TRUE(workspace.selectProgram(selectedId, catalog));
            workspace.setPage(page);
            const auto screen = fermentation::main_ui::makeRepresentativeScreen(
                snapshot, workspace, packs, device_platform::LocaleId{locale},
                std::nullopt, &catalog);
            const auto warning = device_platform::resolveText(
                packs, device_platform::LocaleId{locale},
                fermentation::fermentationTextKey("factory-reset-required"));
            std::size_t box = screen.commands.size();
            std::size_t text = screen.commands.size();
            std::size_t firstSlot = screen.commands.size();
            for (std::size_t index = 0U; index < screen.commands.size();
                 ++index) {
                const auto& command = screen.commands[index];
                TEST_ASSERT_TRUE(command.text != "cancel  confirm");
                if (command.kind == ScreenDrawKind::Fill &&
                    command.rect.left == 32U && command.rect.top == 146U) {
                    box = index;
                    TEST_ASSERT_EQUAL_UINT16(256U, command.rect.width);
                    TEST_ASSERT_EQUAL_UINT16(46U, command.rect.height);
                    TEST_ASSERT_LESS_OR_EQUAL_UINT16(
                        192U, command.rect.top + command.rect.height);
                }
                if (command.kind == ScreenDrawKind::FittedText &&
                    command.text == warning.value) {
                    text = index;
                    TEST_ASSERT_EQUAL_UINT16(40U, command.rect.left);
                    TEST_ASSERT_EQUAL_UINT16(152U, command.rect.top);
                    TEST_ASSERT_EQUAL_UINT16(240U, command.rect.width);
                    TEST_ASSERT_EQUAL_UINT16(34U, command.rect.height);
                    TEST_ASSERT_TRUE(command.wrapText);
                }
                if (command.kind == ScreenDrawKind::SlotLabel &&
                    firstSlot == screen.commands.size()) {
                    firstSlot = index;
                }
            }
            TEST_ASSERT_TRUE(box < text);
            TEST_ASSERT_TRUE(text < firstSlot);
            // The warning lies inside the box.
            const auto& boxCommand = screen.commands[box];
            const auto& textCommand = screen.commands[text];
            TEST_ASSERT_GREATER_OR_EQUAL_UINT16(boxCommand.rect.left,
                                                textCommand.rect.left);
            TEST_ASSERT_GREATER_OR_EQUAL_UINT16(boxCommand.rect.top,
                                                textCommand.rect.top);
            TEST_ASSERT_LESS_OR_EQUAL_UINT16(
                boxCommand.rect.left + boxCommand.rect.width,
                textCommand.rect.left + textCommand.rect.width);
            TEST_ASSERT_LESS_OR_EQUAL_UINT16(
                boxCommand.rect.top + boxCommand.rect.height,
                textCommand.rect.top + textCommand.rect.height);
            // The bottom slots keep their actions and their touch targets.
            for (std::uint16_t slot = 0U; slot < 4U; ++slot) {
                const auto target = fermentation::main_ui::targetAt(
                    screen, static_cast<std::uint16_t>(slot * 80U + 40U), 220U);
                TEST_ASSERT_TRUE(target.has_value());
                TEST_ASSERT_EQUAL_UINT8(slot, target->slotIndex);
            }
        }
    }
}

// T222-13 (d): on the text edit page the title column and the value field do
// not overlap and both stay on the screen; the PIN page keeps its geometry.
void test_issue222_text_edit_title_and_value_field_do_not_overlap() {
    using fermentation::FermentationUiPage;
    using fermentation::main_ui::ScreenDrawKind;
    fermentation::FermentationUiSnapshot snapshot;
    snapshot.home.mode = fermentation::FermentationHomeMode::Standby;
    const auto packs = fermentation::makeFermentationUiTextPacks();
    for (const char* locale : {"de", "en", "es"}) {
        fermentation::FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::TextEdit);
        const auto screen = fermentation::main_ui::makeRepresentativeScreen(
            snapshot, workspace, packs, device_platform::LocaleId{locale});
        const fermentation::main_ui::ScreenDrawCommand* title = nullptr;
        const fermentation::main_ui::ScreenDrawCommand* value = nullptr;
        for (const auto& command : screen.commands) {
            if (command.rect.top != 40U) continue;
            if (command.kind == ScreenDrawKind::FittedText &&
                command.rect.left == 8U)
                title = &command;
            if (command.kind == ScreenDrawKind::Text &&
                command.rect.left == 112U)
                value = &command;
        }
        TEST_ASSERT_NOT_NULL(title);
        TEST_ASSERT_NOT_NULL(value);
        TEST_ASSERT_EQUAL_UINT16(100U, title->rect.width);
        TEST_ASSERT_EQUAL_UINT16(200U, value->rect.width);
        TEST_ASSERT_LESS_OR_EQUAL_UINT16(value->rect.left,
                                         title->rect.left + title->rect.width);
        TEST_ASSERT_LESS_OR_EQUAL_UINT16(320U,
                                         value->rect.left + value->rect.width);
    }
    fermentation::FermentationTouchWorkspace pin;
    pin.setPage(FermentationUiPage::Pin);
    const auto pinScreen = fermentation::main_ui::makeRepresentativeScreen(
        snapshot, pin, packs, device_platform::LocaleId{"en"});
    bool titleSeen = false;
    bool maskSeen = false;
    for (const auto& command : pinScreen.commands) {
        if (command.kind == ScreenDrawKind::FittedText &&
            command.rect.top == 40U && command.rect.left == 8U) {
            TEST_ASSERT_EQUAL_UINT16(84U, command.rect.width);
            titleSeen = true;
        }
        if (command.kind == ScreenDrawKind::Text && command.rect.top == 40U &&
            command.rect.left == 96U) {
            TEST_ASSERT_EQUAL_UINT16(216U, command.rect.width);
            maskSeen = true;
        }
    }
    TEST_ASSERT_TRUE(titleSeen);
    TEST_ASSERT_TRUE(maskSeen);
}

// The worst case of every dynamic field, from the formats of the renderer: the
// extreme inputs go through the real renderer, so the text of each field comes
// from its own formatter and rectangle. Sources: temperatures from the
// DS18B20 range -55 to 125 C (tile) and the diagnostics saturation at
// +-999.5 (+OVF/-OVF); counters from kMaximumProgramCount and
// kMaximumRuntimeMessages (16); minutes and ages from the 32 and 64 bit types;
// IPv4 address 255.255.255.255; the fault code as 16 bit value; SoftAP SSID
// (28 bytes) and password (16 characters of the generator alphabet) and the
// user data (names, notes) with the widest letter.
// The age of the last valid sample is a 64 bit millisecond count since boot;
// the field shows seconds and holds 8 digits (3.1 years without a valid sample,
// far beyond a fermentation run and any supply interruption of the cabinet).
constexpr std::uint64_t kWorstAgeMs = 99999999999ULL;

void sweepWorstCases(TextInventory& inventory) {
    using fermentation::FermentationHomeMode;
    using fermentation::FermentationUiPage;
    device_platform::ClockViewInput clock;
    clock.trustedUtc = 86340;
    clock.canonicalTimeZoneId = device_platform::TimeZoneId{
        device_platform::kSupportedTimeZones[0].canonicalIdentifier};
    clock.timeZoneRule = device_platform::kSupportedTimeZones[0].rule;

    const std::array<fermentation::FaultCode, 11U> faults{
        fermentation::FaultCode::ConfigurationRuntimeFailure,
        fermentation::FaultCode::ConfigurationUnavailable,
        fermentation::FaultCode::ConfigurationIntegrityFailure,
        fermentation::FaultCode::ConfigurationCommitIndeterminate,
        fermentation::FaultCode::RunPersistenceUntrusted,
        fermentation::FaultCode::SafetySensorUnavailable,
        fermentation::FaultCode::ActuatorRequestWatchdog,
        fermentation::FaultCode::SystemProducerUnknown,
        fermentation::FaultCode::TemperatureSafetyLimit,
        static_cast<fermentation::FaultCode>(0xFFFFU),
        static_cast<fermentation::FaultCode>(0x8888U)};

    // One pass: V puts the extreme values of the formats through the real
    // renderer, U the widest user data (names, notes, SSID).
    for (const char pass : {'V', 'U'}) {
        inventory.pass = pass;
        const bool values = pass == 'V';
        device_platform::NetworkAccessPointInfo accessPoint;
        accessPoint.ssid =
            values ? "Fermentationsschrank" : std::string(28U, 'W');
        accessPoint.password =
            values ? std::string(16U, 'W') : "ACDEFHJKMNPQRTU3";
        accessPoint.ipv4Address = 0xFFFFFFFFU;

        // A catalog and a message list of the maximum size.
        auto catalog = makeRunnableCatalogForTest();
        const auto last = catalog.programs.back();
        while (catalog.programs.size() <
               fermentation::configuration_limits::kMaximumProgramCount) {
            auto copy = last;
            copy.program.id =
                "worst-" + std::to_string(catalog.programs.size());
            catalog.programs.push_back(copy);
        }
        for (auto& document : catalog.programs) {
            if (!values) {
                document.program.name = std::string(96U, 'W');
                document.program.notes = std::string(512U, 'W');
            }
        }
        if (values) {
            auto& program = catalog.programs.back().program;
            program.fermentationStages.front().targetTemperatureCelsius = 45.0;
            program.fermentationStages.front().durationMinutes = 0xFFFFFFFFU;
            program.completion.mode =
                fermentation::CompletionMode::CoolAndHoldForDuration;
            program.completion.coolingTargetCelsius = 25.0;
            program.completion.holdDurationMinutes = 0xFFFFFFFFU;
        }
        const auto selectedId = catalog.programs.back().program.id;
        std::vector<fermentation::MessageView> messages;
        for (std::uint32_t id = 1U;
             id <= fermentation::run_command_limits::kMaximumRuntimeMessages;
             ++id) {
            messages.push_back(
                {makeMessage(id, fermentation::MessageCode::SafetyFault,
                             fermentation::MessageClass::SafetyFault)});
        }

        const auto frame = [&](double value,
                               device_platform::SensorQuality quality,
                               fermentation::FaultCode fault,
                               FermentationHomeMode mode,
                               FermentationUiPage page) {
            fermentation::FermentationUiSnapshot snapshot;
            snapshot.home.mode = mode;
            if (!values) snapshot.home.programName = std::string(96U, 'W');
            snapshot.status.presentation.faultCode = fault;
            snapshot.status.ready = false;
            snapshot.messages = messages;
            snapshot.service.available = true;
            addTemperatures(snapshot, quality, value,
                            fermentation::TemperatureValueBasis::RawUnqualified,
                            kWorstAgeMs);
            fermentation::FermentationTouchWorkspace workspace;
            if (workspace.selectProgram(selectedId, catalog))
                workspace.setSelectedMessage(1U);
            if (!values) workspace.adoptDeviceName(std::string(96U, 'W'));
            workspace.setPage(page);
            collectPagerWindows(
                inventory, seitenName(static_cast<int>(page)).c_str(),
                {&snapshot, &workspace, &catalog, accessPoint, clock}, true,
                page == FermentationUiPage::Settings ||
                    page == FermentationUiPage::ProgramEdit);
        };
        if (values) {
            sweepSensorTexts(inventory, true);
            // Temperatures and ages on every page that shows them.
            for (const double extreme :
                 {125.0, -55.0, 999.4, -999.4, 1000.0, -1000.0, -99.9}) {
                for (const auto quality :
                     {device_platform::SensorQuality::Valid,
                      device_platform::SensorQuality::Failed}) {
                    for (const auto page : {FermentationUiPage::Technical,
                                            FermentationUiPage::Diagnostics}) {
                        frame(extreme, quality, fermentation::FaultCode::None,
                              FermentationHomeMode::Standby, page);
                    }
                    for (const auto mode : {FermentationHomeMode::Standby,
                                            FermentationHomeMode::ActiveRun}) {
                        frame(extreme, quality, fermentation::FaultCode::None,
                              mode, FermentationUiPage::Home);
                    }
                }
            }
            // Every fault code on the pages that show it.
            for (const auto fault : faults) {
                for (const auto page : {FermentationUiPage::Status,
                                        FermentationUiPage::Diagnostics})
                    frame(21.5, device_platform::SensorQuality::Valid, fault,
                          FermentationHomeMode::Standby, page);
            }
        }
        // Every page once, at standby and with an active run.
        for (int page = 0;
             page <= static_cast<int>(FermentationUiPage::SensorPreview);
             ++page) {
            for (const auto mode : {FermentationHomeMode::Standby,
                                    FermentationHomeMode::ActiveRun}) {
                frame(125.0, device_platform::SensorQuality::Valid,
                      fermentation::FaultCode::None, mode,
                      static_cast<FermentationUiPage>(page));
            }
        }
    }
    inventory.pass = 'V';
}

// T222-13: the commands of the sweeps (fixed texts, dynamic shapes) equal the
// versioned lists, every dynamic shape is declared with its source, and every
// declared shape is reached by the worst-case fixtures. Every text key of the
// packs is drawn by the renderer or is a bottom slot label.
void test_issue222_every_text_command_is_in_the_versioned_inventory() {
    TextInventory inventory;
    sweepAllTexts(inventory);
    sweepWorstCases(inventory);
    if (const char* path = std::getenv("ISSUE222_TEXT_INVENTORY_OUT")) {
        std::FILE* file = std::fopen(path, "w");
        TEST_ASSERT_NOT_NULL(file);
        std::fputs(
            "// Fixed text commands of every page and state in DE, EN and ES "
            "(#222, T222-13): texts built from\n"
            "// text pack texts, and key caps. Generated by "
            "test_issue222_every_text_command_is_in_the_versioned_inventory\n"
            "// with ISSUE222_TEXT_INVENTORY_OUT=<path>; format "
            "page|locale|kind|x|y|w|h|wrap|text, kind T = FittedText, N = "
            "Text.\n",
            file);
        for (const auto& line : inventory.fixed())
            std::fprintf(file, "\"%s\",\n", inventoryEscape(line).c_str());
        std::fclose(file);
    }
    if (const char* path = std::getenv("ISSUE222_TEXT_WORST_CASES_OUT")) {
        std::FILE* file = std::fopen(path, "w");
        TEST_ASSERT_NOT_NULL(file);
        std::fputs(
            "// Dynamic fields at the worst case of their format, produced by "
            "the real "
            "renderer from the\n"
            "// extreme inputs of sweepWorstCases (#222, T222-13); format "
            "x|w|h|wrap|page|locale|kind|x|y|w|h|wrap|text.\n",
            file);
        for (const auto& line : inventory.worstCases_)
            std::fprintf(file, "\"%s\",\n", inventoryEscape(line).c_str());
        std::fclose(file);
    }
    if (const char* path = std::getenv("ISSUE222_TEXT_SHAPES_OUT")) {
        std::FILE* file = std::fopen(path, "w");
        TEST_ASSERT_NOT_NULL(file);
        for (const auto& shape : inventory.dynamicShapes())
            std::fprintf(file, "%s|%s\n", shape.c_str(),
                         inventory.examples_[shape].c_str());
        std::fclose(file);
    }
    const std::set<std::string> expected{
#include "fixed_text_inventory.inc"
    };
    for (const auto& line : inventory.fixed())
        TEST_ASSERT_TRUE_MESSAGE(expected.count(line) == 1U, line.c_str());
    for (const auto& line : expected)
        TEST_ASSERT_TRUE_MESSAGE(inventory.fixed().count(line) == 1U,
                                 line.c_str());
    const std::set<std::string> expectedWorst{
#include "dynamic_field_worst_cases.inc"
    };
    for (const auto& line : inventory.worstCases_)
        TEST_ASSERT_TRUE_MESSAGE(expectedWorst.count(line) == 1U, line.c_str());
    for (const auto& line : expectedWorst)
        TEST_ASSERT_TRUE_MESSAGE(inventory.worstCases_.count(line) == 1U,
                                 line.c_str());

    std::set<std::string> declared;
    std::set<std::string> declaredKinds;
    for (const auto& field : kDynamicFields) {
        declared.insert(field.shape);
        declaredKinds.insert(std::string(1U, field.kind) + "|" + field.shape);
    }
    for (const auto& shape : inventory.dynamicShapes())
        TEST_ASSERT_TRUE_MESSAGE(
            declared.count(shape) == 1U,
            ("undeclared dynamic text shape " + shape).c_str());
    // Every declared field is reached by the fixtures of its kind.
    std::set<std::string> reached;
    for (const auto& line : inventory.worstCases_) {
        auto bar = line.find('|');
        for (int part = 0; part < 4; ++part) bar = line.find('|', bar + 1U);
        reached.insert(line.substr(0U, bar));
    }
    for (const auto& kind : declaredKinds)
        TEST_ASSERT_TRUE_MESSAGE(
            reached.count(kind) == 1U,
            ("declared field not reached " + kind).c_str());

    // Every text key of the packs is a bottom slot label, drawn in at least one
    // locale-independent command text, or explicitly not drawn by the local
    // renderer (the list names the reason).
    const SlotKeys slotKeys{
#include "bottom_slot_labels.inc"
    };
    static const std::set<std::string> notDrawnLocally{
#include "text_keys_not_drawn_locally.inc"
    };
    std::set<std::string> seenTexts;
    for (const auto& line : inventory.fixed())
        seenTexts.insert(line.substr(line.rfind('|') + 1U));
    for (const auto& line : inventory.worstCases_)
        seenTexts.insert(line.substr(line.rfind('|') + 1U));
    const auto texts = [&](const char* locale) {
        std::map<std::string, std::string> byKey;
        for (const auto& pack : fermentation::makeFermentationUiTextPacks()) {
            if (pack.locale.value() != locale) continue;
            for (const auto& entry : pack.translations)
                byKey[std::string{entry.key}] = std::string{entry.value};
        }
        return byKey;
    };
    const auto english = texts("en");
    const auto alnum = [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) != 0;
    };
    const auto containsPiece = [&](const std::string& value) {
        for (const auto& text : seenTexts) {
            for (auto at = text.find(value); at != std::string::npos;
                 at = text.find(value, at + 1U)) {
                const bool before =
                    at == 0U || !alnum(text[at - 1U]) || !alnum(value.front());
                const auto end = at + value.size();
                const bool after = end >= text.size() || !alnum(text[end]) ||
                                   !alnum(value.back());
                if (before && after) return true;
            }
        }
        return false;
    };
    std::string unreached;
    for (const auto& [key, value] : english) {
        if (slotKeys.count(key) == 1U || notDrawnLocally.count(key) == 1U)
            continue;
        if (!containsPiece(value)) unreached += " " + key;
    }
    TEST_ASSERT_TRUE_MESSAGE(
        unreached.empty(),
        ("text keys not reached by the sweeps:" + unreached).c_str());
    for (const auto& key : notDrawnLocally)
        TEST_ASSERT_TRUE_MESSAGE(english.count(key) == 1U,
                                 ("stale not-drawn key " + key).c_str());
}

// ---- #28 B1: the sensor list shows the three levels independently ----------

// The screen with the pager at `line` (the first visible line).
fermentation::main_ui::RepresentativeScreen sensorListAt(
    const fermentation::FermentationUiSnapshot& snapshot, std::size_t line,
    const char* locale = "en") {
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::SensorList);
    for (std::size_t step = 0U; step < line; ++step) {
        TEST_ASSERT_TRUE(
            workspace
                .press(snapshot,
                       {device_platform::DeviceUiTargetKind::BottomSlot, 2U})
                .navigated);
    }
    return pageScreen(snapshot, workspace, locale);
}

constexpr std::size_t kLinesPerEntry =
    fermentation::kFermentationUiSensorLinesPerEntry;

void test_sensor_list_without_a_record_shows_bus_and_used_identity() {
    auto snapshot = sensorSweepSnapshot(false);
    snapshot.sensors.recordPresent = false;
    snapshot.sensors.stored = {};
    // Entry 0 (air): not assigned, nothing stored, the bus observed and the
    // used identity named although nothing is stored.
    auto screen = sensorListAt(snapshot, 0U);
    TEST_ASSERT_TRUE(hasText(screen, "Cabinet air: not assigned"));
    TEST_ASSERT_TRUE(hasText(screen, "Stored: --"));
    TEST_ASSERT_TRUE(hasText(screen, "Bus: observed, nothing to compare"));
    screen = sensorListAt(snapshot, 3U);
    TEST_ASSERT_TRUE(hasText(screen, "Used: 160100000000FF28 valid") ==
                     false);  // another identity is never given its quality
    TEST_ASSERT_TRUE(hasText(screen, "Used: 160100000000FF28"));
    // The detected ROMs are listed, identifiable by value and bus.
    const auto entries = fermentation::sensorEntryCount(snapshot.sensors);
    TEST_ASSERT_EQUAL_UINT32(2U + 1U + 4U, entries);
    screen = sensorListAt(snapshot, 2U * kLinesPerEntry);
    TEST_ASSERT_TRUE(hasText(screen, "Product probes (bus): not assigned"));
    screen = sensorListAt(snapshot, 3U * kLinesPerEntry);
    TEST_ASSERT_TRUE(hasText(screen, "Detected, unassigned: fixed-ROM bus"));
    TEST_ASSERT_TRUE(hasText(screen, "ROM: 160100000000FF28"));
}

void test_sensor_list_names_unassigned_roms_with_a_full_registration() {
    auto snapshot = sensorSweepSnapshot(false);
    auto& stored = snapshot.sensors.stored;
    stored.productCount = 4U;
    stored.products[1] = {kSensorProbe2, 0.0};
    stored.products[2] = {kSensorProbe3, 0.0};
    stored.products[3] = {kSensorProbe4, 0.0};
    // air, heatsink, four probes, overview (nothing to add), two detected.
    TEST_ASSERT_EQUAL_UINT32(2U + 4U + 1U + 2U,
                             fermentation::sensorEntryCount(snapshot.sensors));
    auto screen = sensorListAt(snapshot, 6U * kLinesPerEntry);
    TEST_ASSERT_TRUE(hasText(screen, "Product probes (bus)"));
    TEST_ASSERT_FALSE(hasText(screen, "+ Add product probe"));
    TEST_ASSERT_TRUE(hasText(screen, "detected, unassigned: 1"));
    screen = sensorListAt(snapshot, 8U * kLinesPerEntry);
    TEST_ASSERT_TRUE(hasText(screen, "Detected, unassigned: single bus"));
    TEST_ASSERT_TRUE(hasText(screen, "ROM: E600000000000B28"));
}

void test_sensor_list_marks_a_single_bus_with_several_devices_as_conflict() {
    auto snapshot = sensorSweepSnapshot(false);
    snapshot.sensors.singleDeviceBus =
        sensorBusView(device_platform::Ds18b20DriverResult::Ok,
                      {kSensorProbe1, kSensorSpareProduct});
    // Product entry (index 2): the registered probe is on the bus, but the
    // bus is a wrong connection and never delivers a sample.
    auto screen = sensorListAt(snapshot, 2U * kLinesPerEntry + 2U);
    TEST_ASSERT_TRUE(hasText(screen, "Bus: bus conflict / too many devices"));
    TEST_ASSERT_FALSE(hasText(screen, "Bus: ROM detected on bus"));
    // The unregistered device on that bus says "conflict" as well, with its ROM
    // and bus (entries: air, heatsink, two probes, overview, spare fixed-bus
    // ROM, spare product probe).
    screen = sensorListAt(snapshot, 5U * kLinesPerEntry + 2U);
    TEST_ASSERT_TRUE(hasText(screen, "Bus: observed, nothing to compare"));
    screen = sensorListAt(snapshot, 6U * kLinesPerEntry + 2U);
    TEST_ASSERT_TRUE(hasText(screen, "Bus: bus conflict / too many devices"));
    screen = sensorListAt(snapshot, 6U * kLinesPerEntry);
    TEST_ASSERT_TRUE(hasText(screen, "Detected, unassigned: single bus"));
    // Also without a stored record.
    snapshot.sensors.recordPresent = false;
    snapshot.sensors.stored = {};
    const auto last = fermentation::sensorEntryCount(snapshot.sensors) - 1U;
    screen = sensorListAt(snapshot, last * kLinesPerEntry + 2U);
    TEST_ASSERT_TRUE(hasText(screen, "Bus: bus conflict / too many devices"));
    snapshot = sensorSweepSnapshot(false);
    snapshot.sensors.singleDeviceBus =
        sensorBusView(device_platform::Ds18b20DriverResult::Ok,
                      {kSensorProbe1, kSensorSpareProduct});
    // The unregistered device and the spare fixed-bus ROM are named.
    TEST_ASSERT_EQUAL_UINT32(
        2U, fermentation::sensorUnassignedCount(snapshot.sensors));
}

void test_sensor_list_does_not_report_a_bus_fault_before_the_first_cycle() {
    auto snapshot = sensorSweepSnapshot(false);
    snapshot.sensors.expectedRomBus =
        fermentation::FermentationUiSensorBusView{};
    snapshot.sensors.expectedRomBus.reported = true;
    snapshot.sensors.singleDeviceBus = snapshot.sensors.expectedRomBus;
    const auto screen = sensorListAt(snapshot, 2U);
    TEST_ASSERT_TRUE(hasText(screen, "Bus: bus not enumerated yet"));
    TEST_ASSERT_FALSE(hasText(screen, "Bus: bus not reachable"));
}

void test_sensor_list_attributes_quality_only_to_the_matching_identity() {
    auto snapshot = sensorSweepSnapshot(false);
    // Matching identity: the role's quality and the used ROM are shown.
    auto screen = sensorListAt(snapshot, 3U);
    TEST_ASSERT_TRUE(hasText(screen, "Used: 160100000000FF28 valid"));
    // A different identity in use: named, with a warning, and no quality.
    snapshot.temperatures[0].quality.identity =
        device_platform::SensorIdentity::create(kSensorSpareAir).identity;
    screen = sensorListAt(snapshot, 3U);
    TEST_ASSERT_TRUE(hasText(screen, "Used: D100000000000A28"));
    TEST_ASSERT_FALSE(hasText(screen, "Used: D100000000000A28 valid"));
    screen = sensorListAt(snapshot, 4U);
    TEST_ASSERT_TRUE(hasText(screen, "differs - effective after restart"));
    // No sample yet: nothing is invented.
    snapshot.temperatures[0].quality.identity.reset();
    screen = sensorListAt(snapshot, 3U);
    TEST_ASSERT_TRUE(hasText(screen, "Used: no sample yet"));
}

void test_a_transient_result_is_not_hidden_by_the_blocking_reason() {
    auto snapshot = sensorSweepSnapshot(false);
    snapshot.service.available = false;
    fermentation::FermentationTouchWorkspace workspace;
    workspace.setPage(fermentation::FermentationUiPage::SensorList);
    fermentation::FermentationUiCommandResult result;
    result.detail =
        fermentation::FermentationUiDetailStatus::SensorSessionChanged;
    workspace.noteSensorCommissioningOutcome(result);
    auto screen = pageScreen(snapshot, workspace, "en");
    TEST_ASSERT_TRUE(hasText(screen, "Rejected: session changed"));
    TEST_ASSERT_FALSE(hasText(screen, "Service unavailable"));
    // The next press ends the result; the standing reason is shown again.
    static_cast<void>(workspace.press(
        snapshot, {device_platform::DeviceUiTargetKind::BottomSlot, 1U}));
    screen = pageScreen(snapshot, workspace, "en");
    TEST_ASSERT_FALSE(hasText(screen, "Rejected: session changed"));
    TEST_ASSERT_TRUE(hasText(screen, "Service unavailable"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_sensor_list_without_a_record_shows_bus_and_used_identity);
    RUN_TEST(test_sensor_list_names_unassigned_roms_with_a_full_registration);
    RUN_TEST(
        test_sensor_list_marks_a_single_bus_with_several_devices_as_conflict);
    RUN_TEST(
        test_sensor_list_does_not_report_a_bus_fault_before_the_first_cycle);
    RUN_TEST(test_sensor_list_attributes_quality_only_to_the_matching_identity);
    RUN_TEST(test_a_transient_result_is_not_hidden_by_the_blocking_reason);
    RUN_TEST(test_all_pages_draw_vector_stays_within_structural_bound);
    RUN_TEST(
        test_representative_screen_uses_existing_workspace_and_three_locales);
    RUN_TEST(test_issue222_home_geometry_in_every_state_and_locale);
    RUN_TEST(test_issue222_bottom_slot_labels_cover_the_versioned_list);
    RUN_TEST(test_issue222_safety_relevant_slot_actions_are_unchanged);
    RUN_TEST(test_issue222_every_text_command_is_in_the_versioned_inventory);
    RUN_TEST(test_issue222_confirmation_overlay_shows_the_warning_alone);
    RUN_TEST(test_issue222_text_edit_title_and_value_field_do_not_overlap);
    RUN_TEST(test_bottom_press_returns_existing_target);
    RUN_TEST(test_network_header_target_matches_rendered_status_icon_rect);
    RUN_TEST(test_empty_home_omits_empty_pager_and_messages_pager_is_rendered);
    RUN_TEST(test_render_key_stable_for_same_snapshot_and_workspace);
    RUN_TEST(test_render_key_changes_on_workspace_navigation);
    RUN_TEST(test_render_key_changes_on_pager_move);
    RUN_TEST(test_render_key_changes_on_locale_change);
    RUN_TEST(test_no_touch_means_no_press_feedback_command);
    RUN_TEST(test_held_bottom_slot_renders_press_feedback_for_that_slot_only);
    RUN_TEST(test_program_list_page_shows_catalog_program_names);
    RUN_TEST(test_delete_confirmation_page_shows_selected_program_name);
    RUN_TEST(test_program_list_rows_are_40px_touch_rows_with_exact_hit_zones);
    RUN_TEST(
        test_program_list_window_follows_the_pager_and_hits_follow_the_window);
    RUN_TEST(test_program_list_hit_rows_exist_only_on_the_program_list_page);
    RUN_TEST(test_held_program_row_renders_press_feedback_for_that_row_only);
    RUN_TEST(test_pager_counter_sits_in_the_title_row_clear_of_the_rows);
    RUN_TEST(test_not_startable_program_row_is_dimmed_and_stays_hittable);
    RUN_TEST(test_program_summary_names_the_reason_of_a_not_startable_program);
    RUN_TEST(test_message_list_rows_are_hittable_and_follow_the_pager_window);
    RUN_TEST(test_empty_message_list_has_no_hittable_rows);
    RUN_TEST(test_message_detail_shows_code_class_and_state_in_all_locales);
    RUN_TEST(test_every_message_code_and_class_has_localized_text);
    RUN_TEST(
        test_language_page_rows_show_endonyms_mark_the_active_language_and_hit);
    RUN_TEST(test_language_page_row_hit_issues_the_language_intent);
    RUN_TEST(test_language_texts_exist_in_every_pack);
    RUN_TEST(test_language_failure_message_is_drawn_below_the_rows);
    RUN_TEST(test_service_page_shows_blocked_reason);
    RUN_TEST(test_home_service_status_uses_compact_locale_projection);
    RUN_TEST(test_recovery_page_shows_unavailable_capability_count);
    RUN_TEST(test_clock_text_dash_when_untrusted);
    RUN_TEST(test_clock_text_shows_zurich_local_time_not_utc);
    RUN_TEST(test_clock_text_follows_the_dst_boundary);
    RUN_TEST(test_clock_text_dash_without_trusted_utc_even_with_a_zone_rule);
    RUN_TEST(test_clock_text_dash_when_local_time_owner_yields_no_result);
    RUN_TEST(
        test_header_clock_hit_zone_edges_do_not_overlap_network_or_language);
    RUN_TEST(test_tapping_the_header_clock_opens_the_clock_screen);
    RUN_TEST(test_header_clock_page_shows_trust_zone_and_local_time);
    RUN_TEST(test_render_key_includes_the_prepared_zone_rule);
    RUN_TEST(test_network_status_icon_changes_token_and_has_r1_line_height);
    RUN_TEST(test_all_single_line_commands_have_r1_text_line_height);
    RUN_TEST(test_theme_is_sourced_from_canonical_r1_catalog);
    RUN_TEST(test_render_key_changes_on_network_status_and_clock);
    RUN_TEST(test_render_key_unchanged_workspace_remains_equal);
    RUN_TEST(test_render_key_changes_when_manual_holding_values_are_staged);
    RUN_TEST(test_render_key_changes_when_program_edit_candidate_enables_save);
    RUN_TEST(
        test_logo_command_is_native_size_and_does_not_overlap_header_boxes);
    RUN_TEST(
        test_network_page_projects_softap_data_only_in_local_display_model);
    RUN_TEST(test_unselected_network_mode_renders_localized_selection_prompt);
    RUN_TEST(
        test_network_action_labels_fit_without_changing_bottom_hit_targets);
    RUN_TEST(test_softap_wifi_qr_escapes_reserved_characters_deterministically);
    RUN_TEST(test_wifi_qr_max_payload_keeps_pinned_lvgl_geometry_contract);
    RUN_TEST(test_web_access_page_shows_the_application_state_in_all_locales);
    RUN_TEST(test_language_page_no_longer_offers_the_web_access_slot);
    RUN_TEST(test_network_page_missing_softap_info_is_explicit);
    RUN_TEST(test_program_summary_shows_program_values_and_marks_absent_ones);
    RUN_TEST(test_program_summary_applies_candidate_overrides_and_redraws);
    RUN_TEST(test_program_summary_reason_line_does_not_overlap_the_content);
    RUN_TEST(test_process_page_shows_state_and_effective_values);
    RUN_TEST(
        test_completion_page_shows_state_and_target_without_remaining_time);
    RUN_TEST(test_technical_page_shows_temperatures_with_quality_and_pages);
    RUN_TEST(test_status_page_shows_mode_readiness_and_fault_code);
    RUN_TEST(
        test_control_fault_rows_are_visible_and_have_distinct_touch_targets);
    RUN_TEST(test_recovery_page_names_mode_and_unavailable_time_correction);
    RUN_TEST(
        test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason);
    RUN_TEST(test_messages_page_shows_an_empty_state_only_without_messages);
    RUN_TEST(test_diagnostics_fixed_rows_show_reset_cause_fault_and_state);
    RUN_TEST(test_diagnostics_state_row_shows_the_established_process_state);
    RUN_TEST(test_diagnostics_numbers_are_never_truncated_and_fit_the_field);
    RUN_TEST(test_diagnostics_value_rows_are_self_contained_when_isolated);
    RUN_TEST(test_raw_unqualified_temperature_has_its_own_quality_label);
    RUN_TEST(
        test_diagnostics_rows_stay_within_the_304px_budget_in_every_window);
    RUN_TEST(test_diagnostics_text_keys_exist_in_all_locales);
    RUN_TEST(test_content_pages_are_bounded_deterministic_and_do_not_overlap);
    RUN_TEST(test_s7_values_outside_sensor_rows_change_the_refresh_revision);
    RUN_TEST(
        test_technical_sensor_values_change_the_key_without_a_refresh_revision);
    RUN_TEST(test_s7_text_packs_define_every_new_key_in_all_locales);
    RUN_TEST(test_program_summary_rows_and_pager_buttons_have_exact_hit_zones);
    RUN_TEST(
        test_value_edit_page_shows_the_candidate_and_a_keypad_with_exact_zones);
    RUN_TEST(test_value_edit_page_has_no_overlap_and_a_bounded_command_count);
    RUN_TEST(test_summary_press_feedback_follows_row_and_button_geometry);
    RUN_TEST(test_start_value_labels_exist_in_all_locales);
    RUN_TEST(test_manual_pages_show_real_values_and_the_not_released_reason);
    RUN_TEST(test_cooling_plan_row_has_its_own_hit_zone_below_the_page_content);
    RUN_TEST(test_settings_page_draws_the_rows_in_the_decided_order);
    RUN_TEST(test_settings_disabled_rows_show_their_reason);
    RUN_TEST(test_settings_rows_are_list_cells_with_exact_hit_zones);
    RUN_TEST(test_pin_page_has_exact_pad_hit_zones_and_shows_only_a_mask);
    RUN_TEST(
        test_keyboard_page_draws_the_mode_keys_and_has_exact_34px_hit_rows);
    RUN_TEST(test_keyboard_page_shows_the_tail_of_a_long_multibyte_candidate);
    RUN_TEST(
        test_program_editor_draws_rows_marks_changes_and_has_pager_buttons);
    RUN_TEST(test_s10_pages_are_bounded_deterministic_and_do_not_overlap);
    RUN_TEST(test_s10_text_keys_exist_in_all_locales);
    return UNITY_END();
}
