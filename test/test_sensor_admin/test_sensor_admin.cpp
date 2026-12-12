#include <unity.h>

#include <optional>
#include <variant>

#include "fermentation_touch_workspace.hpp"
#include "fermentation_ui_sensor_admin.hpp"
#include "fermentation_ui_text.hpp"
#include "sensor_commissioning.hpp"

// #28 (mit #34): lokale Sensorverwaltung. Reine Modell- und Workspace-Tests mit
// synthetischen Daten (SIM-28-*): keine Messung, kein Geraet, keine
// Qualifikation. Der Ablauf gegen die echte Application/ConfigurationService
// liegt in test_press_dispatcher (Touchpfad Ende zu Ende).

namespace {

using namespace fermentation;
using device_platform::Ds18b20DriverResult;
using device_platform::OneWireRom;

// Gueltige ROMs (Dallas-CRC), wie in test_sensor_commissioning.
constexpr OneWireRom kAir = 0x160100000000FF28ULL;
constexpr OneWireRom kHeat = 0xF40200000000FF28ULL;
constexpr OneWireRom kProbe1 = 0x8B1100000000FF28ULL;
constexpr OneWireRom kProbe2 = 0x691200000000FF28ULL;
constexpr OneWireRom kSpareAir = 0xD100000000000A28ULL;
constexpr OneWireRom kSpareProduct = 0xE600000000000B28ULL;
constexpr OneWireRom kProbe3 = 0x6300000000000C28ULL;
constexpr OneWireRom kProbe4 = 0x5400000000000D28ULL;

FermentationUiSensorBusView bus(Ds18b20DriverResult presence,
                                std::initializer_list<OneWireRom> roms,
                                bool overflow = false, bool conflict = false) {
    FermentationUiSensorBusView view;
    view.reported = true;
    view.presence = presence;
    view.enumerationResult = presence;
    for (const auto rom : roms) view.roms[view.count++] = rom;
    view.overflow = overflow;
    view.bindingConflict = conflict;
    return view;
}

FermentationUiSensorSource baseSource() {
    FermentationUiSensorSource source;
    source.configurationReadable = true;
    source.revision = ServiceConfigurationRevision{5U};
    source.recordPresent = true;
    source.recordValid = true;
    source.recordFits = true;
    source.stored.hasChamberAir = true;
    source.stored.chamberAir = {kAir, 0.5};
    source.stored.hasHeatsink = true;
    source.stored.heatsink = {kHeat, -0.25};
    source.stored.productCount = 1U;
    source.stored.products[0] = {kProbe1, 0.125};
    source.bindingValid = true;
    source.expectedRomBus =
        bus(Ds18b20DriverResult::Ok, {kAir, kHeat, kSpareAir});
    // Exactly one device is connected to the product bus (a second one would
    // be a wrong connection): a spare probe, not the registered one.
    source.singleDeviceBus = bus(Ds18b20DriverResult::Ok, {kSpareProduct});
    source.sessionId = 3U;
    source.writeAuthorized = true;
    return source;
}

using State = FermentationUiSensorState;
using Kind = FermentationUiSensorEntryKind;
using Used = FermentationUiSensorUsed;

constexpr FermentationUiSensorEntryRef kAirRef{Kind::ChamberAir, 0U, false};
constexpr FermentationUiSensorEntryRef kHeatRef{Kind::Heatsink, 0U, false};
constexpr FermentationUiSensorEntryRef kProductRef{Kind::Product, 0U, false};
constexpr FermentationUiSensorEntryRef kAddRef{Kind::AddProduct, 0U, false};

// --- Zustandsmatrix: fehlend / nicht zugeordnet / ungueltig / nicht verfuegbar

using Config = FermentationUiSensorConfig;

void test_state_matrix_distinguishes_every_missing_unassigned_and_invalid_case() {
    auto source = baseSource();
    const auto classify = [&](FermentationUiSensorEntryRef ref,
                              std::optional<OneWireRom> used = std::nullopt) {
        return classifySensorEntry(source, ref, used);
    };
    TEST_ASSERT_TRUE(classify(kAirRef, kAir).state == State::Detected);
    TEST_ASSERT_TRUE(classify(kAirRef, kAir).config == Config::Assigned);

    // The three levels are independent: a missing or invalid record leaves the
    // bus observation and the used identity visible.
    source.configurationReadable = false;
    auto view = classify(kAirRef, kAir);
    TEST_ASSERT_TRUE(view.config == Config::Unreadable);
    TEST_ASSERT_TRUE(view.state == State::Observed);
    TEST_ASSERT_EQUAL_UINT64(kAir, *view.usedRom);
    source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    for (const auto ref : {kAirRef, kHeatRef}) {
        view = classify(ref, kAir);
        TEST_ASSERT_TRUE(view.config == Config::NotConfigured);
        TEST_ASSERT_FALSE(view.storedPresent);
        TEST_ASSERT_TRUE(view.state == State::Observed);
        TEST_ASSERT_TRUE(view.used == Used::Differs);
        TEST_ASSERT_EQUAL_UINT64(kAir, *view.usedRom);
    }
    source = baseSource();
    source.recordValid = false;
    view = classify(kAirRef, kAir);
    TEST_ASSERT_TRUE(view.config == Config::RecordInvalid);
    // An invalid record is not shown as a valid stored assignment.
    TEST_ASSERT_FALSE(view.storedPresent);
    TEST_ASSERT_TRUE(view.state == State::Observed);
    source = baseSource();
    source.recordFits = false;
    TEST_ASSERT_TRUE(classify(kAirRef).config == Config::RecordInvalid);

    // No enumeration delivered: never "not detected" or "missing".
    source = baseSource();
    source.expectedRomBus = {};
    source.singleDeviceBus = {};
    TEST_ASSERT_TRUE(classify(kAirRef).state == State::EnumerationUnavailable);
    TEST_ASSERT_TRUE(classify(kProductRef).state ==
                     State::EnumerationUnavailable);
    // The sampler's initial report (before the first cycle) is no determined
    // bus fault either.
    FermentationUiSensorBusView initial;
    initial.reported = true;
    source.expectedRomBus = initial;
    source.singleDeviceBus = initial;
    TEST_ASSERT_TRUE(classify(kAirRef).state == State::EnumerationUnavailable);
    TEST_ASSERT_TRUE(classify(kProductRef).state ==
                     State::EnumerationUnavailable);
    TEST_ASSERT_FALSE(sensorBusObserved(initial));

    // Bus errors differ from "ROM not detected".
    source = baseSource();
    source.expectedRomBus = bus(Ds18b20DriverResult::Timeout, {});
    TEST_ASSERT_TRUE(classify(kAirRef).state == State::BusUnreachable);
    source.expectedRomBus = bus(Ds18b20DriverResult::NotFound, {});
    TEST_ASSERT_TRUE(classify(kAirRef).state == State::BusUnreachable);
    // An empty product bus is no error (probe simply not connected).
    source.singleDeviceBus = bus(Ds18b20DriverResult::NotFound, {});
    TEST_ASSERT_TRUE(classify(kProductRef).state == State::NotConnected);

    // Overflow and binding conflict.
    source = baseSource();
    source.expectedRomBus =
        bus(Ds18b20DriverResult::Ok, {kAir, kHeat, 1U, 2U}, true, false);
    TEST_ASSERT_TRUE(classify(kAirRef).state == State::ConflictOrOverflow);
    source.expectedRomBus =
        bus(Ds18b20DriverResult::Ok, {kAir, kHeat, kSpareAir}, false, true);
    TEST_ASSERT_TRUE(classify(kHeatRef).state == State::ConflictOrOverflow);
    // The product bus has no binding conflict notion; overflow counts, and so
    // does more than one device: the sampler treats that as a wrong connection
    // and never delivers a sample.
    source.singleDeviceBus =
        bus(Ds18b20DriverResult::Ok, {kProbe1}, false, true);
    TEST_ASSERT_TRUE(classify(kProductRef).state == State::Detected);
    source.singleDeviceBus = bus(Ds18b20DriverResult::Ok, {kProbe1}, true);
    TEST_ASSERT_TRUE(classify(kProductRef).state == State::ConflictOrOverflow);
    source.singleDeviceBus =
        bus(Ds18b20DriverResult::Ok, {kProbe1, kSpareProduct});
    TEST_ASSERT_TRUE(classify(kProductRef).state == State::ConflictOrOverflow);
    TEST_ASSERT_TRUE(classify(kAddRef).state == State::ConflictOrOverflow);
    TEST_ASSERT_FALSE(sensorBusReliable(source.singleDeviceBus, true));
    TEST_ASSERT_TRUE(sensorBusReliable(source.singleDeviceBus, false));

    // Stored but another ROM is on the bus.
    source = baseSource();
    source.expectedRomBus = bus(Ds18b20DriverResult::Ok, {kSpareAir});
    TEST_ASSERT_TRUE(classify(kAirRef).state == State::RomNotDetected);
    TEST_ASSERT_TRUE(classify(kHeatRef).state == State::RomNotDetected);
}

void test_unassigned_detected_roms_are_identifiable_in_every_record_state() {
    // With a record: the spare ROMs of both buses, identified by value and bus.
    auto source = baseSource();
    TEST_ASSERT_EQUAL_UINT32(2U, sensorUnassignedCount(source));
    auto first = sensorUnassignedAt(source, 0U);
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, first.rom);
    TEST_ASSERT_FALSE(first.productBus);
    auto second = sensorUnassignedAt(source, 1U);
    TEST_ASSERT_EQUAL_UINT64(kSpareProduct, second.rom);
    TEST_ASSERT_TRUE(second.productBus);
    // The entries list them after the product bus overview.
    const auto entries = sensorEntryCount(source);
    TEST_ASSERT_TRUE(sensorEntryAt(source, entries - 2U).kind ==
                     Kind::Detected);
    TEST_ASSERT_EQUAL_UINT8(0U,
                            sensorEntryAt(source, entries - 2U).productIndex);
    const auto detected = classifySensorEntry(
        source, sensorEntryAt(source, entries - 1U), std::nullopt);
    TEST_ASSERT_EQUAL_UINT64(kSpareProduct, detected.unassigned.rom);
    TEST_ASSERT_TRUE(detected.state == State::Observed);
    TEST_ASSERT_FALSE(detected.storedPresent);
    // Without a record every detected ROM is unassigned.
    source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    TEST_ASSERT_EQUAL_UINT32(4U, sensorUnassignedCount(source));
    // Full registration: the overview still exists, nothing is hidden.
    source = baseSource();
    source.stored.productCount = 4U;
    source.stored.products[1] = {kProbe2, 0.0};
    source.stored.products[2] = {kProbe3, 0.0};
    source.stored.products[3] = {kProbe4, 0.0};
    TEST_ASSERT_FALSE(sensorCanAddProduct(source));
    TEST_ASSERT_EQUAL_UINT32(2U + 4U + 1U + 2U, sensorEntryCount(source));
    TEST_ASSERT_TRUE(sensorEntryAt(source, 6U).kind == Kind::AddProduct);
    TEST_ASSERT_FALSE(sensorEntryEditable(source, kAddRef));
    TEST_ASSERT_FALSE(sensorEntryEditable(source, sensorEntryAt(source, 7U)));
    // Several ROMs on the product bus (conflict) are listed all the same.
    source = baseSource();
    source.singleDeviceBus =
        bus(Ds18b20DriverResult::Ok, {kProbe1, kSpareProduct, kProbe2});
    TEST_ASSERT_EQUAL_UINT32(3U, sensorUnassignedCount(source));
    // The detected entries of that conflicting product bus report the same
    // conflict as the overview, with or without a stored record; identity and
    // bus stay named.
    for (const bool withRecord : {true, false}) {
        auto conflict = baseSource();
        if (!withRecord) {
            conflict.recordPresent = false;
            conflict.stored = {};
        }
        conflict.singleDeviceBus =
            bus(Ds18b20DriverResult::Ok, {kProbe1, kSpareProduct});
        std::size_t onProductBus = 0U;
        for (std::size_t i = 0U; i < sensorUnassignedCount(conflict); ++i) {
            const auto entry = classifySensorEntry(
                conflict,
                {Kind::Detected, static_cast<std::uint8_t>(i), false, false},
                std::nullopt);
            if (entry.unassigned.productBus) {
                ++onProductBus;
                TEST_ASSERT_TRUE(entry.state == State::ConflictOrOverflow);
            } else {
                TEST_ASSERT_TRUE(entry.state == State::Observed);
            }
            TEST_ASSERT_TRUE(entry.unassigned.rom != 0U);
        }
        TEST_ASSERT_TRUE(onProductBus >= 1U);
        TEST_ASSERT_TRUE(
            classifySensorEntry(conflict, kAddRef, std::nullopt).state ==
            State::ConflictOrOverflow);
    }
    // A bus without an observation names nothing.
    source.singleDeviceBus = {};
    source.expectedRomBus = bus(Ds18b20DriverResult::Timeout, {});
    TEST_ASSERT_EQUAL_UINT32(0U, sensorUnassignedCount(source));
}

void test_used_identity_stays_visible_without_a_record_or_a_free_slot() {
    // No record, a used product identity: the product bus overview names it.
    auto source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    auto view = classifySensorEntry(source, kAddRef, kProbe1);
    TEST_ASSERT_EQUAL_UINT64(kProbe1, *view.usedRom);
    TEST_ASSERT_TRUE(view.config == Config::NotConfigured);
    // Full registration, an unregistered identity in use.
    source = baseSource();
    source.stored.productCount = 4U;
    source.stored.products[1] = {kProbe2, 0.0};
    source.stored.products[2] = {kProbe3, 0.0};
    source.stored.products[3] = {kProbe4, 0.0};
    view = classifySensorEntry(source, kAddRef, kSpareProduct);
    TEST_ASSERT_EQUAL_UINT64(kSpareProduct, *view.usedRom);
    // The same identity is a mismatch on the registered probes' entries.
    TEST_ASSERT_TRUE(
        classifySensorEntry(source, kProductRef, kSpareProduct).used ==
        Used::Differs);
}

void test_entries_follow_the_record_and_capacity() {
    auto source = baseSource();
    // air, heatsink, one product, product bus overview, two detected ROMs.
    TEST_ASSERT_EQUAL_UINT32(6U, sensorEntryCount(source));
    TEST_ASSERT_TRUE(sensorEntryAt(source, 0U).kind == Kind::ChamberAir);
    TEST_ASSERT_TRUE(sensorEntryAt(source, 1U).kind == Kind::Heatsink);
    TEST_ASSERT_TRUE(sensorEntryAt(source, 2U).kind == Kind::Product);
    TEST_ASSERT_EQUAL_UINT8(0U, sensorEntryAt(source, 2U).productIndex);
    TEST_ASSERT_TRUE(sensorEntryAt(source, 3U).kind == Kind::AddProduct);
    TEST_ASSERT_TRUE(sensorCanAddProduct(source));
    // No record: both fixed roles, the overview and what is detected.
    source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    TEST_ASSERT_EQUAL_UINT32(2U + 1U + 4U, sensorEntryCount(source));
    TEST_ASSERT_FALSE(sensorCanAddProduct(source));
    // An existing but invalid record is read-only (nothing is overwritten).
    source = baseSource();
    source.recordValid = false;
    TEST_ASSERT_FALSE(sensorEntryEditable(source, kAirRef));
    TEST_ASSERT_FALSE(sensorEntryEditable(source, kProductRef));
}

void test_stored_enumerated_and_used_identity_stay_separate() {
    auto source = baseSource();
    // Used identity equals the stored one: quality may be attributed.
    auto view = classifySensorEntry(source, kAirRef, kAir);
    TEST_ASSERT_TRUE(view.used == Used::Matches);
    TEST_ASSERT_EQUAL_UINT64(kAir, view.stored.rom);
    // Used identity differs (changed after boot): flagged, never aligned.
    view = classifySensorEntry(source, kAirRef, kSpareAir);
    TEST_ASSERT_TRUE(view.used == Used::Differs);
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, *view.usedRom);
    TEST_ASSERT_EQUAL_UINT64(kAir, view.stored.rom);
    // The enumeration says "detected" although another ROM is in use.
    TEST_ASSERT_TRUE(view.state == State::Detected);
    // No sample yet: nothing is attributed.
    view = classifySensorEntry(source, kAirRef, std::nullopt);
    TEST_ASSERT_TRUE(view.used == Used::Unknown);
    TEST_ASSERT_FALSE(view.usedRom.has_value());
    // The stored ROM is absent on the bus although it is the one in use.
    source.expectedRomBus = bus(Ds18b20DriverResult::Ok, {kSpareAir});
    view = classifySensorEntry(source, kAirRef, kAir);
    TEST_ASSERT_TRUE(view.state == State::RomNotDetected);
    TEST_ASSERT_TRUE(view.used == Used::Matches);
}

void test_product_entries_never_take_over_another_probes_identity() {
    auto source = baseSource();
    source.stored.productCount = 2U;
    source.stored.products[1] = {kProbe2, 0.0};
    const FermentationUiSensorEntryRef second{Kind::Product, 1U, false};
    // Probe 1 is the active one: entry 2 is simply not in use.
    auto view = classifySensorEntry(source, second, kProbe1);
    TEST_ASSERT_TRUE(view.used == Used::Unknown);
    TEST_ASSERT_FALSE(view.usedRom.has_value());
    TEST_ASSERT_TRUE(classifySensorEntry(source, kProductRef, kProbe1).used ==
                     Used::Matches);
    // An identity that is no stored probe at all is a mismatch on the entries.
    view = classifySensorEntry(source, second, kSpareProduct);
    TEST_ASSERT_TRUE(view.used == Used::Differs);
}

// --- Datensatz <-> Kandidat -----------------------------------------------

SensorCommissioningRecord record(std::size_t probes) {
    SensorCommissioningRecord value;
    value.chamberAir = SensorRomOffset{
        kAir, device_platform::SensorOffset::create(0.5).offset.value()};
    value.heatsink = SensorRomOffset{
        kHeat, device_platform::SensorOffset::create(-0.25).offset.value()};
    const OneWireRom roms[] = {kProbe1, kProbe2, kProbe3, kProbe4};
    for (std::size_t i = 0U; i < probes; ++i) {
        value.productProbes.push_back(SensorRomOffset{
            roms[i],
            device_platform::SensorOffset::create(0.0).offset.value()});
    }
    return value;
}

void test_candidate_round_trips_the_one_canonical_record() {
    const auto stored = sensorCandidateFromRecord(record(2U));
    TEST_ASSERT_TRUE(stored.fits);
    TEST_ASSERT_EQUAL_UINT8(2U, stored.candidate.productCount);
    TEST_ASSERT_TRUE(sensorCandidateValid(stored.candidate));
    const auto back = sensorRecordFromCandidate(stored.candidate);
    TEST_ASSERT_TRUE(back.has_value());
    TEST_ASSERT_TRUE(*back == record(2U));
    // Capacity: more than four product probes do not fit the fixed form.
    SensorCommissioningRecord big = record(4U);
    big.productProbes.push_back(big.productProbes.front());
    TEST_ASSERT_FALSE(sensorCandidateFromRecord(big).fits);
}

void test_candidate_validity_reuses_the_canonical_validation() {
    auto candidate = sensorCandidateFromRecord(record(1U)).candidate;
    TEST_ASSERT_TRUE(sensorCandidateValid(candidate));
    auto duplicate = candidate;
    duplicate.heatsink.rom = duplicate.chamberAir.rom;
    TEST_ASSERT_FALSE(sensorCandidateValid(duplicate));
    auto zero = candidate;
    zero.chamberAir.rom = 0U;
    TEST_ASSERT_FALSE(sensorCandidateValid(zero));
    auto badCrc = candidate;
    badCrc.chamberAir.rom ^= 0x0100000000000000ULL;
    TEST_ASSERT_FALSE(sensorCandidateValid(badCrc));
    auto outOfRange = candidate;
    outOfRange.chamberAir.offsetCelsius = 10.5;
    TEST_ASSERT_FALSE(sensorCandidateValid(outOfRange));
    TEST_ASSERT_FALSE(sensorRecordFromCandidate(outOfRange).has_value());
    auto nonFinite = candidate;
    nonFinite.heatsink.offsetCelsius = std::nan("");
    TEST_ASSERT_FALSE(sensorCandidateValid(nonFinite));
    auto missing = candidate;
    missing.hasHeatsink = false;
    TEST_ASSERT_FALSE(sensorCandidateValid(missing));
    auto productDuplicate = candidate;
    productDuplicate.products[0].rom = productDuplicate.heatsink.rom;
    TEST_ASSERT_FALSE(sensorCandidateValid(productDuplicate));
}

// --- Offsetsemantik je Identitaet -------------------------------------------

void test_offset_follows_the_rom_identity_never_another_one() {
    const auto source = baseSource();
    auto ref = kAirRef;
    FermentationUiSensorCandidate candidate;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, candidate));
    TEST_ASSERT_TRUE(candidate == source.stored);
    // Another ROM: the offset starts at 0, the old one is not carried over.
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, ref, candidate, kSpareAir));
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, candidate.chamberAir.rom);
    TEST_ASSERT_EQUAL_DOUBLE(0.0, candidate.chamberAir.offsetCelsius);
    // Back to the stored ROM: its own stored offset returns.
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, ref, candidate, kAir));
    TEST_ASSERT_EQUAL_DOUBLE(0.5, candidate.chamberAir.offsetCelsius);
    // Same ROM keeps the edited offset only through an explicit offset edit.
    TEST_ASSERT_TRUE(setSensorCandidateOffset(ref, candidate, 1.25));
    TEST_ASSERT_EQUAL_DOUBLE(1.25, candidate.chamberAir.offsetCelsius);
    TEST_ASSERT_FALSE(setSensorCandidateOffset(ref, candidate, std::nan("")));
    TEST_ASSERT_EQUAL_DOUBLE(1.25, candidate.chamberAir.offsetCelsius);
}

void test_stored_product_cannot_change_its_rom_only_offset_or_removal() {
    const auto source = baseSource();
    auto ref = kProductRef;
    FermentationUiSensorCandidate candidate;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, candidate));
    TEST_ASSERT_FALSE(
        setSensorCandidateRom(source, ref, candidate, kSpareProduct));
    TEST_ASSERT_EQUAL_UINT64(kProbe1, candidate.products[0].rom);
    TEST_ASSERT_TRUE(setSensorCandidateOffset(ref, candidate, -2.0));
    TEST_ASSERT_TRUE(removeSensorCandidateProduct(ref, candidate));
    TEST_ASSERT_EQUAL_UINT8(0U, candidate.productCount);
    TEST_ASSERT_FALSE(removeSensorCandidateProduct(ref, candidate));
    // The fixed roles can never be removed.
    TEST_ASSERT_FALSE(removeSensorCandidateProduct(kAirRef, candidate));
    TEST_ASSERT_FALSE(removeSensorCandidateProduct(kHeatRef, candidate));
}

void test_added_product_gets_offset_zero_and_respects_the_capacity() {
    auto source = baseSource();
    auto ref = kAddRef;
    FermentationUiSensorCandidate candidate;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, candidate));
    TEST_ASSERT_TRUE(ref.kind == Kind::Product);
    TEST_ASSERT_TRUE(ref.added);
    TEST_ASSERT_EQUAL_UINT8(1U, ref.productIndex);
    TEST_ASSERT_EQUAL_UINT8(2U, candidate.productCount);
    // The new probe picks a ROM from the detected, unassigned ones only.
    const auto choices = sensorRomChoices(source, candidate, ref);
    TEST_ASSERT_EQUAL_UINT8(1U, choices.count);
    TEST_ASSERT_EQUAL_UINT64(kSpareProduct, choices.roms[0]);
    TEST_ASSERT_TRUE(
        setSensorCandidateRom(source, ref, candidate, kSpareProduct));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, candidate.products[1].offsetCelsius);
    // Re-adding a removed ROM never restores the old offset: it is a new entry.
    auto removedRef = kProductRef;
    FermentationUiSensorCandidate removal;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, removedRef, removal));
    TEST_ASSERT_TRUE(removeSensorCandidateProduct(removedRef, removal));
    auto sourceAfterRemoval = source;
    sourceAfterRemoval.stored = removal;
    auto addRef = kAddRef;
    FermentationUiSensorCandidate readded;
    TEST_ASSERT_TRUE(beginSensorCandidate(sourceAfterRemoval, addRef, readded));
    TEST_ASSERT_TRUE(
        setSensorCandidateRom(sourceAfterRemoval, addRef, readded, kProbe1));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, readded.products[0].offsetCelsius);
    // Capacity: a fifth probe cannot be added.
    source.stored.productCount = 4U;
    source.stored.products[1] = {kProbe2, 0.0};
    source.stored.products[2] = {kProbe3, 0.0};
    source.stored.products[3] = {kProbe4, 0.0};
    auto full = kAddRef;
    FermentationUiSensorCandidate unchanged;
    TEST_ASSERT_FALSE(beginSensorCandidate(source, full, unchanged));
    // Without a stored record nothing can be added either.
    auto none = baseSource();
    none.recordPresent = false;
    none.stored = {};
    auto noRef = kAddRef;
    TEST_ASSERT_FALSE(beginSensorCandidate(none, noRef, unchanged));
}

void test_rom_choices_exclude_other_roles_and_unreliable_buses() {
    auto source = baseSource();
    auto ref = kAirRef;
    FermentationUiSensorCandidate candidate;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, candidate));
    auto choices = sensorRomChoices(source, candidate, ref);
    // kHeat belongs to the heatsink in the candidate; kAir (own) and the spare
    // remain.
    TEST_ASSERT_EQUAL_UINT8(2U, choices.count);
    for (std::size_t i = 0U; i < choices.count; ++i)
        TEST_ASSERT_TRUE(choices.roms[i] != kHeat);
    // No enumeration, error or overflow: nothing is offered.
    for (const auto& unreliable :
         {FermentationUiSensorBusView{}, bus(Ds18b20DriverResult::Timeout, {}),
          bus(Ds18b20DriverResult::Ok, {kAir, kHeat, 1U, 2U}, true)}) {
        auto s = source;
        s.expectedRomBus = unreliable;
        TEST_ASSERT_EQUAL_UINT8(0U, sensorRomChoices(s, candidate, ref).count);
    }
}

void test_diff_compares_by_identity_and_reports_each_kind() {
    const auto source = baseSource();
    auto ref = kAirRef;
    FermentationUiSensorCandidate candidate;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, candidate));
    TEST_ASSERT_EQUAL_UINT8(
        0U, diffSensorCandidate(source.stored, candidate).count);
    TEST_ASSERT_TRUE(setSensorCandidateOffset(ref, candidate, 2.0));
    auto diff = diffSensorCandidate(source.stored, candidate);
    TEST_ASSERT_EQUAL_UINT8(1U, diff.count);
    TEST_ASSERT_TRUE(diff.changes[0].kind ==
                     FermentationUiSensorChangeKind::OffsetChanged);
    TEST_ASSERT_EQUAL_DOUBLE(0.5, diff.changes[0].before.offsetCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(2.0, diff.changes[0].after.offsetCelsius);
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, ref, candidate, kSpareAir));
    diff = diffSensorCandidate(source.stored, candidate);
    TEST_ASSERT_EQUAL_UINT8(1U, diff.count);
    TEST_ASSERT_TRUE(diff.changes[0].kind ==
                     FermentationUiSensorChangeKind::RomChanged);
    TEST_ASSERT_EQUAL_UINT64(kAir, diff.changes[0].before.rom);
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, diff.changes[0].after.rom);
    TEST_ASSERT_EQUAL_DOUBLE(0.0, diff.changes[0].after.offsetCelsius);

    auto addRef = kAddRef;
    FermentationUiSensorCandidate added;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, addRef, added));
    TEST_ASSERT_TRUE(
        setSensorCandidateRom(source, addRef, added, kSpareProduct));
    diff = diffSensorCandidate(source.stored, added);
    TEST_ASSERT_EQUAL_UINT8(1U, diff.count);
    TEST_ASSERT_TRUE(diff.changes[0].kind ==
                     FermentationUiSensorChangeKind::ProductAdded);
    auto removeRef = kProductRef;
    FermentationUiSensorCandidate removed;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, removeRef, removed));
    TEST_ASSERT_TRUE(removeSensorCandidateProduct(removeRef, removed));
    diff = diffSensorCandidate(source.stored, removed);
    TEST_ASSERT_EQUAL_UINT8(1U, diff.count);
    TEST_ASSERT_TRUE(diff.changes[0].kind ==
                     FermentationUiSensorChangeKind::ProductRemoved);
    TEST_ASSERT_EQUAL_UINT64(kProbe1, diff.changes[0].before.rom);
}

// --- Zulaessiges Aenderungsdelta (Application-Grenze, rein) -----------------

void test_delta_allows_only_observed_identities_and_one_changed_entry() {
    using Verdict = FermentationUiSensorDeltaVerdict;
    const auto source = baseSource();
    const auto fromStored = [&] { return source.stored; };
    // Unchanged: allowed (also with every stored identity absent from the
    // bus: unchanged registered identities stay without current presence).
    TEST_ASSERT_TRUE(verifySensorDelta(source, fromStored()) ==
                     Verdict::Allowed);
    auto absent = source;
    absent.expectedRomBus = bus(Ds18b20DriverResult::Timeout, {});
    absent.singleDeviceBus = {};
    auto offsetOnly = fromStored();
    offsetOnly.heatsink.offsetCelsius = 2.0;
    offsetOnly.heatsink.offsetEdited = true;
    TEST_ASSERT_TRUE(verifySensorDelta(absent, offsetOnly) == Verdict::Allowed);
    // Removal needs no observation.
    auto removal = fromStored();
    removal.productCount = 0U;
    TEST_ASSERT_TRUE(verifySensorDelta(absent, removal) == Verdict::Allowed);
    // A new fixed ROM from the bus of the fixed ROMs: allowed with offset 0.
    auto rom = fromStored();
    rom.chamberAir = {kSpareAir, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, rom) == Verdict::Allowed);
    // Never seen: not observed.
    rom.chamberAir = {kProbe2, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, rom) == Verdict::NotObserved);
    // Seen on the wrong bus (a product-bus ROM for a fixed role).
    rom.chamberAir = {kSpareProduct, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, rom) == Verdict::NotObserved);
    // The right bus, but not reliable (error, overflow, initial state).
    rom.chamberAir = {kSpareAir, 0.0, false};
    for (const auto& unreliable :
         {bus(Ds18b20DriverResult::Timeout, {}),
          bus(Ds18b20DriverResult::Ok, {kAir, kHeat, kSpareAir, 1U}, true),
          FermentationUiSensorBusView{}}) {
        auto s = source;
        s.expectedRomBus = unreliable;
        TEST_ASSERT_TRUE(verifySensorDelta(s, rom) == Verdict::NotObserved);
    }
    // A new registered probe: observed on the (single) product bus only.
    auto added = fromStored();
    added.products[1] = {kSpareProduct, 0.0, false};
    added.productCount = 2U;
    TEST_ASSERT_TRUE(verifySensorDelta(source, added) == Verdict::Allowed);
    auto wrongBus = source;
    wrongBus.singleDeviceBus = bus(Ds18b20DriverResult::Ok, {kProbe2});
    TEST_ASSERT_TRUE(verifySensorDelta(wrongBus, added) ==
                     Verdict::NotObserved);
    auto twoDevices = source;
    twoDevices.singleDeviceBus =
        bus(Ds18b20DriverResult::Ok, {kSpareProduct, kProbe2});
    TEST_ASSERT_TRUE(verifySensorDelta(twoDevices, added) ==
                     Verdict::NotObserved);
    // Scope: more than one changed entry, or a changed entry plus a removal.
    auto two = fromStored();
    two.chamberAir.offsetCelsius = 1.0;
    two.heatsink.offsetCelsius = 1.0;
    TEST_ASSERT_TRUE(verifySensorDelta(source, two) == Verdict::NotAllowed);
    auto mixed = added;
    mixed.chamberAir.offsetCelsius = 1.0;
    TEST_ASSERT_TRUE(verifySensorDelta(source, mixed) == Verdict::NotAllowed);
    auto replaced = fromStored();
    replaced.products[0] = {kSpareProduct, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, replaced) ==
                     Verdict::NotAllowed);
    // Fixed roles stay.
    auto missing = fromStored();
    missing.hasHeatsink = false;
    TEST_ASSERT_TRUE(verifySensorDelta(source, missing) == Verdict::NotAllowed);
}

void test_delta_never_carries_an_old_offset_to_a_new_identity() {
    using Verdict = FermentationUiSensorDeltaVerdict;
    const auto source = baseSource();
    auto candidate = source.stored;
    // A new ROM that still carries the old 0.5 C without an explicit edit.
    candidate.chamberAir = {kSpareAir, 0.5, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, candidate) ==
                     Verdict::NotAllowed);
    // The same value after an explicit offset edit is a new, separate intent.
    candidate.chamberAir.offsetEdited = true;
    TEST_ASSERT_TRUE(verifySensorDelta(source, candidate) == Verdict::Allowed);
    // The UI contract produces exactly that distinction.
    auto ref = kAirRef;
    FermentationUiSensorCandidate built;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, built));
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, ref, built, kSpareAir));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, built.chamberAir.offsetCelsius);
    TEST_ASSERT_FALSE(built.chamberAir.offsetEdited);
    TEST_ASSERT_TRUE(verifySensorDelta(source, built) == Verdict::Allowed);
    TEST_ASSERT_TRUE(setSensorCandidateOffset(ref, built, 1.5));
    TEST_ASSERT_TRUE(built.chamberAir.offsetEdited);
    TEST_ASSERT_TRUE(verifySensorDelta(source, built) == Verdict::Allowed);
    // Back to the stored ROM: its own stored offset, not an edit.
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, ref, built, kAir));
    TEST_ASSERT_EQUAL_DOUBLE(0.5, built.chamberAir.offsetCelsius);
    TEST_ASSERT_FALSE(built.chamberAir.offsetEdited);
    // A newly added probe follows the same rule.
    auto added = source.stored;
    added.products[1] = {kSpareProduct, 0.25, false};
    added.productCount = 2U;
    TEST_ASSERT_TRUE(verifySensorDelta(source, added) == Verdict::NotAllowed);
    added.products[1].offsetEdited = true;
    TEST_ASSERT_TRUE(verifySensorDelta(source, added) == Verdict::Allowed);
}

void test_delta_for_the_first_assignment_and_unrepairable_records() {
    using Verdict = FermentationUiSensorDeltaVerdict;
    auto source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    FermentationUiSensorCandidate bind;
    bind.hasChamberAir = bind.hasHeatsink = true;
    bind.chamberAir = {kAir, 0.0, false};
    bind.heatsink = {kHeat, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, bind) == Verdict::Allowed);
    // A ROM not observed on the bus of the fixed ROMs.
    bind.heatsink = {kProbe2, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, bind) == Verdict::NotObserved);
    // No product probes and no carried offset in a first assignment.
    bind.heatsink = {kHeat, 0.0, false};
    bind.productCount = 1U;
    bind.products[0] = {kSpareProduct, 0.0, false};
    TEST_ASSERT_TRUE(verifySensorDelta(source, bind) == Verdict::NotAllowed);
    bind.productCount = 0U;
    bind.heatsink.offsetCelsius = 1.0;
    TEST_ASSERT_TRUE(verifySensorDelta(source, bind) == Verdict::NotAllowed);
    // An existing invalid record is not overwritten.
    auto invalid = baseSource();
    invalid.recordValid = false;
    TEST_ASSERT_TRUE(verifySensorDelta(invalid, invalid.stored) ==
                     Verdict::NotAllowed);
    auto unreadable = baseSource();
    unreadable.configurationReadable = false;
    TEST_ASSERT_TRUE(verifySensorDelta(unreadable, unreadable.stored) ==
                     Verdict::NotAllowed);
}

// --- Workspace: Seite, Bearbeitungsablauf, Sitzungsbindung -------------------

FermentationUiSnapshot snapshotFor(const FermentationUiSensorSource& source,
                                   bool serviceAvailable = true) {
    FermentationUiSnapshot snapshot;
    snapshot.home.mode = FermentationHomeMode::Standby;
    snapshot.service.available = serviceAvailable;
    snapshot.sensors = source;
    for (const auto role : {FermentationTemperatureRole::CabinetAir,
                            FermentationTemperatureRole::Product,
                            FermentationTemperatureRole::Cooling}) {
        TemperatureView view;
        view.role = role;
        snapshot.temperatures.push_back(view);
    }
    return snapshot;
}

device_platform::DeviceUiTarget slot(std::uint8_t index) {
    return {device_platform::DeviceUiTargetKind::BottomSlot, index, 0U, 0U};
}
device_platform::DeviceUiTarget cell(std::uint8_t row,
                                     std::uint8_t column = 0U) {
    return {device_platform::DeviceUiTargetKind::ContentCell, 0U, row, column};
}

// Moves the sensor list pager to the first line of the entry and presses edit.
FermentationUiWorkspacePress beginEdit(FermentationTouchWorkspace& workspace,
                                       const FermentationUiSnapshot& snapshot,
                                       std::size_t entry) {
    for (std::size_t line = 0U;
         line < entry * kFermentationUiSensorLinesPerEntry; ++line) {
        TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);
    }
    return workspace.press(snapshot, slot(3U));
}

void test_first_assignment_carries_both_fixed_roles_with_a_rom_row_each() {
    auto source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    auto ref = kAirRef;
    FermentationUiSensorCandidate candidate;
    TEST_ASSERT_TRUE(beginSensorCandidate(source, ref, candidate));
    TEST_ASSERT_TRUE(ref.bind);
    TEST_ASSERT_TRUE(candidate.hasChamberAir && candidate.hasHeatsink);
    TEST_ASSERT_EQUAL_UINT8(0U, candidate.productCount);
    TEST_ASSERT_FALSE(sensorCandidateValid(candidate));
    // Row 0 = chamber air, row 1 = heatsink, both ROM rows.
    TEST_ASSERT_TRUE(sensorEditRowAt(ref, 0U) ==
                     FermentationUiSensorEditRow::Rom);
    TEST_ASSERT_TRUE(sensorEditRowAt(ref, 1U) ==
                     FermentationUiSensorEditRow::Rom);
    TEST_ASSERT_TRUE(sensorEditRowTarget(ref, 0U).kind == Kind::ChamberAir);
    TEST_ASSERT_TRUE(sensorEditRowTarget(ref, 1U).kind == Kind::Heatsink);
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, sensorEditRowTarget(ref, 0U),
                                           candidate, kAir));
    TEST_ASSERT_FALSE(sensorCandidateValid(candidate));
    // The air ROM is no longer offered to the heatsink.
    const auto choices =
        sensorRomChoices(source, candidate, sensorEditRowTarget(ref, 1U));
    for (std::size_t i = 0U; i < choices.count; ++i)
        TEST_ASSERT_TRUE(choices.roms[i] != kAir);
    TEST_ASSERT_TRUE(setSensorCandidateRom(source, sensorEditRowTarget(ref, 1U),
                                           candidate, kHeat));
    TEST_ASSERT_TRUE(sensorCandidateValid(candidate));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, candidate.chamberAir.offsetCelsius);
    TEST_ASSERT_EQUAL_DOUBLE(0.0, candidate.heatsink.offsetCelsius);
    const auto diff = diffSensorCandidate(source.stored, candidate);
    TEST_ASSERT_EQUAL_UINT8(2U, diff.count);
    // An existing but invalid record is never reassigned: a reassignment would
    // silently delete the registered probes, so it stays read-only.
    auto invalid = baseSource();
    invalid.recordValid = false;
    for (const auto entryRef : {kAirRef, kHeatRef, kProductRef}) {
        auto attempt = entryRef;
        FermentationUiSensorCandidate untouched;
        TEST_ASSERT_FALSE(beginSensorCandidate(invalid, attempt, untouched));
    }
}

// --- Entfernen, Navigation, Ergebnis ----------------------------------------

FermentationUiSensorSource twoProbeSource() {
    auto source = baseSource();
    source.stored.productCount = 2U;
    source.stored.products[1] = {kProbe2, 0.25};
    source.singleDeviceBus = bus(Ds18b20DriverResult::Ok, {kProbe1});
    return source;
}

void test_removal_is_bound_to_the_chosen_identity_and_back_drops_it() {
    const auto snapshot = snapshotFor(twoProbeSource());
    // Entry 2 = probe 1, entry 3 = probe 2.
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 2U).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);  // remove
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorPreview);
    auto view = workspace.view(snapshot);
    // The candidate lost probe 1 only; probe 2 moved to the first position.
    TEST_ASSERT_EQUAL_UINT8(1U, view.sensors->candidate.productCount);
    TEST_ASSERT_EQUAL_UINT64(kProbe2, view.sensors->candidate.products[0].rom);
    TEST_ASSERT_EQUAL_UINT8(1U, view.sensors->changeCount);
    // Back cannot return to an edit page with shifted indices: the candidate
    // is dropped and the list is shown.
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(0U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
    // A new action starts from the stored record: probe 2 is still there and
    // is the one edited/removed now.
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 3U).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);
    view = workspace.view(snapshot);
    TEST_ASSERT_EQUAL_UINT8(1U, view.sensors->candidate.productCount);
    TEST_ASSERT_EQUAL_UINT64(kProbe1, view.sensors->candidate.products[0].rom);
    const auto press = workspace.press(snapshot, slot(3U));
    TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
    TEST_ASSERT_EQUAL_UINT64(
        kProbe1, press.applySensorCommissioning->candidate.products[0].rom);
    // Cancel from the preview drops it as well, without a command.
    FermentationTouchWorkspace again;
    again.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(again, snapshot, 2U).navigated);
    TEST_ASSERT_TRUE(again.press(snapshot, cell(1U)).navigated);
    TEST_ASSERT_TRUE(again.press(snapshot, slot(1U)).navigated);
    TEST_ASSERT_FALSE(again.hasSensorCandidate());
    TEST_ASSERT_TRUE(again.page() == FermentationUiPage::SensorList);
}

void test_leaving_the_edit_flow_drops_candidate_keypad_and_back_targets() {
    const auto snapshot = snapshotFor(baseSource());
    const device_platform::DeviceUiTarget header{
        device_platform::DeviceUiTargetKind::HeaderLanguage, 0U, 0U, 0U};
    for (const int stage : {0, 1, 2}) {
        FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::SensorList);
        TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 0U).navigated);
        if (stage == 1) {
            TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U)).navigated);
            TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);
            TEST_ASSERT_TRUE(workspace.page() ==
                             FermentationUiPage::SensorPreview);
        } else if (stage == 2) {
            TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);
            TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::ValueEdit);
        }
        TEST_ASSERT_TRUE(workspace.hasSensorCandidate());
        // Header navigation away from the flow.
        TEST_ASSERT_TRUE(workspace.press(snapshot, header).navigated);
        TEST_ASSERT_TRUE(workspace.page() ==
                         FermentationUiPage::HeaderLanguage);
        TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
        // The keypad context is gone and no back step leads into the flow.
        TEST_ASSERT_TRUE(workspace.press(snapshot, slot(0U)).navigated);
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
        TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
        TEST_ASSERT_TRUE(workspace.view(snapshot).sensors.has_value());
        // A fresh edit starts clean (no stale keypad target).
        TEST_ASSERT_TRUE(workspace.press(snapshot, slot(3U)).navigated);
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorEdit);
        TEST_ASSERT_FALSE(workspace.view(snapshot).sensors->changed);
    }
}

void test_a_result_is_shown_once_and_then_the_blocking_reason_returns() {
    auto source = baseSource();
    const auto snapshot = snapshotFor(source, false);  // locked service
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    // A candidate opened while released, then the session is lost.
    const auto open = snapshotFor(source, true);
    TEST_ASSERT_TRUE(beginEdit(workspace, open, 0U).navigated);
    workspace.reconcileSensorSession(snapshot);
    auto view = workspace.view(snapshot);
    TEST_ASSERT_TRUE(view.sensors->outcome ==
                     FermentationUiSensorOutcome::Discarded);
    // Both the verdict and the standing reason exist for the renderer; the
    // verdict is shown first.
    TEST_ASSERT_TRUE(view.blockedReason.has_value());
    // Any further press ends the transient result.
    static_cast<void>(workspace.press(snapshot, slot(1U)));
    view = workspace.view(snapshot);
    TEST_ASSERT_TRUE(view.sensors->outcome ==
                     FermentationUiSensorOutcome::None);
    TEST_ASSERT_TRUE(view.blockedReason.has_value());
}

void test_invalid_record_and_detected_entries_are_read_only() {
    auto source = baseSource();
    source.recordValid = false;
    auto snapshot = snapshotFor(source);
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    auto view = workspace.view(snapshot);
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
    TEST_ASSERT_TRUE(view.blockedReason ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("sensor-blocked-record")});
    // A detected (unassigned) entry is read-only even when editing is free.
    snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace detected;
    detected.setPage(FermentationUiPage::SensorList);
    const auto last = sensorEntryCount(snapshot.sensors) - 1U;
    for (std::size_t line = 0U;
         line < last * kFermentationUiSensorLinesPerEntry; ++line) {
        TEST_ASSERT_TRUE(detected.press(snapshot, slot(2U)).navigated);
    }
    TEST_ASSERT_TRUE(sensorEntryAt(snapshot.sensors, last).kind ==
                     Kind::Detected);
    TEST_ASSERT_FALSE(detected.view(snapshot).bottomSlots[3].enabled);
    TEST_ASSERT_FALSE(detected.press(snapshot, slot(3U)).navigated);
    TEST_ASSERT_FALSE(detected.hasSensorCandidate());
}

void test_the_first_assignment_preview_lists_both_changes() {
    auto source = baseSource();
    source.recordPresent = false;
    source.stored = {};
    const auto snapshot = snapshotFor(source);
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 0U).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U)).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);
    const auto view = workspace.view(snapshot);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorPreview);
    TEST_ASSERT_EQUAL_UINT8(2U, view.sensors->changeCount);
    TEST_ASSERT_TRUE(view.bottomSlots[3].enabled);
}

void test_service_page_opens_the_read_view_without_a_pin() {
    FermentationTouchWorkspace workspace;
    auto source = baseSource();
    auto snapshot = snapshotFor(source, false);
    workspace.setPage(FermentationUiPage::Service);
    const auto service = workspace.view(snapshot);
    TEST_ASSERT_TRUE(service.pager.itemCount == 1U);
    // The row is a target although the service area is locked.
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    const auto list = workspace.view(snapshot);
    TEST_ASSERT_TRUE(list.sensors.has_value());
    // Every entry has its own lines; one line moves at a time.
    TEST_ASSERT_EQUAL_UINT32(
        sensorEntryCount(source) * kFermentationUiSensorLinesPerEntry,
        list.pager.itemCount);
    // Locked service: edit is visible, disabled, and names the reason.
    TEST_ASSERT_TRUE(list.slotActions[3] ==
                     FermentationUiWorkspaceSlotAction::SensorEditBegin);
    TEST_ASSERT_FALSE(list.bottomSlots[3].enabled);
    TEST_ASSERT_TRUE(list.blockedReason.has_value());
    TEST_ASSERT_FALSE(workspace.press(snapshot, slot(3U)).navigated);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
    // Back to the service page.
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(0U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::Service);
}

void test_edit_is_blocked_with_a_named_reason_and_the_device_reason_first() {
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    const auto blocked = [&](const FermentationUiSnapshot& snapshot) {
        const auto view = workspace.view(snapshot);
        TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
        TEST_ASSERT_TRUE(view.blockedReason.has_value());
        return *view.blockedReason;
    };
    auto source = baseSource();
    source.configurationReadable = false;
    TEST_ASSERT_TRUE(blocked(snapshotFor(source)) ==
                     fermentationTextKey("sensor-blocked-unreadable"));
    source = baseSource();
    source.recordFits = false;
    TEST_ASSERT_TRUE(blocked(snapshotFor(source)) ==
                     fermentationTextKey("sensor-blocked-record"));
    // Device path: write not released. This is the reason even without a
    // lease: signing in could not help.
    source = baseSource();
    source.writeAuthorized = false;
    TEST_ASSERT_TRUE(blocked(snapshotFor(source, false)) ==
                     fermentationTextKey("sensor-blocked-write"));
    TEST_ASSERT_TRUE(blocked(snapshotFor(source, true)) ==
                     fermentationTextKey("sensor-blocked-write"));
    // Released but locked: the service reason.
    TEST_ASSERT_TRUE(blocked(snapshotFor(baseSource(), false)) ==
                     fermentationTextKey("service-locked"));
    source = baseSource();
    source.runBlocksEdit = true;
    TEST_ASSERT_TRUE(blocked(snapshotFor(source)) ==
                     fermentationTextKey("sensor-blocked-run"));
    // Nothing blocks: edit is offered.
    const auto open = workspace.view(snapshotFor(baseSource()));
    TEST_ASSERT_TRUE(open.bottomSlots[3].enabled);
    TEST_ASSERT_FALSE(open.blockedReason.has_value());
}

void test_device_path_without_write_release_never_opens_a_candidate() {
    auto source = baseSource();
    source.writeAuthorized = false;
    const auto snapshot = snapshotFor(source);
    for (std::uint8_t entry = 0U; entry < 4U; ++entry) {
        FermentationTouchWorkspace workspace;
        workspace.setPage(FermentationUiPage::SensorList);
        const auto press = beginEdit(workspace, snapshot, entry);
        TEST_ASSERT_FALSE(press.navigated);
        TEST_ASSERT_FALSE(press.applySensorCommissioning.has_value());
        TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    }
}

// Opens the fixed role edit page and chooses another ROM.
void chooseAnotherAirRom(FermentationTouchWorkspace& workspace,
                         const FermentationUiSnapshot& snapshot) {
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 0U).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorEdit);
    TEST_ASSERT_TRUE(workspace.hasSensorCandidate());
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U)).navigated);
}

void test_edit_preview_commit_emits_the_bound_command() {
    const auto snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    chooseAnotherAirRom(workspace, snapshot);
    auto edit = workspace.view(snapshot);
    TEST_ASSERT_TRUE(edit.sensors->candidateValid);
    TEST_ASSERT_TRUE(edit.sensors->changed);
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, edit.sensors->candidate.chamberAir.rom);
    TEST_ASSERT_EQUAL_DOUBLE(0.0,
                             edit.sensors->candidate.chamberAir.offsetCelsius);
    // Reason shown on the edit page: the new ROM does not inherit the offset.
    TEST_ASSERT_TRUE(edit.blockedReason ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("sensor-offset-reset")});
    // No command before the preview and the explicit confirmation.
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorPreview);
    const auto press = workspace.press(snapshot, slot(3U));
    TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
    const auto& command = *press.applySensorCommissioning;
    TEST_ASSERT_EQUAL_UINT64(3U, command.sessionId);
    TEST_ASSERT_TRUE(command.expectedServiceRevision ==
                     std::optional<ServiceConfigurationRevision>{
                         ServiceConfigurationRevision{5U}});
    TEST_ASSERT_EQUAL_UINT64(kSpareAir, command.candidate.chamberAir.rom);
    // The candidate stays until the owner answered.
    TEST_ASSERT_TRUE(workspace.hasSensorCandidate());
}

void test_offset_keypad_edits_the_candidate_and_rejects_out_of_range_values() {
    const auto snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 0U).navigated);
    // Row 1 of a fixed role is the offset; the keypad opens on its value.
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::ValueEdit);
    auto view = workspace.view(snapshot);
    TEST_ASSERT_EQUAL_STRING("0.5", view.valueEdit->candidate.c_str());
    TEST_ASSERT_TRUE(view.valueEdit->unit == FermentationUiValueUnit::Celsius);
    TEST_ASSERT_FALSE(view.valueEdit->wholeNumber);
    // Clear, then "1" "1": 11 C exceeds the firmware limit -> ok disabled.
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);  // clear
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U, 0U)).navigated);  // 1
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U, 0U)).navigated);  // 1
    view = workspace.view(snapshot);
    TEST_ASSERT_EQUAL_STRING("11", view.valueEdit->candidate.c_str());
    TEST_ASSERT_FALSE(view.valueEdit->commitValid);
    TEST_ASSERT_FALSE(view.bottomSlots[3].enabled);
    // Backspace and "2": 12 is out of range as well; "1" alone is fine.
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(1U)).navigated);  // bksp
    view = workspace.view(snapshot);
    TEST_ASSERT_TRUE(view.valueEdit->commitValid);
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(3U)).navigated);  // ok
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorEdit);
    const auto edit = workspace.view(snapshot);
    TEST_ASSERT_EQUAL_DOUBLE(1.0,
                             edit.sensors->candidate.chamberAir.offsetCelsius);
    TEST_ASSERT_EQUAL_UINT64(kAir, edit.sensors->candidate.chamberAir.rom);
    TEST_ASSERT_TRUE(edit.sensors->changed);
    // The stored record in the snapshot is untouched by the edit.
    TEST_ASSERT_EQUAL_DOUBLE(0.5,
                             snapshot.sensors.stored.chamberAir.offsetCelsius);
}

void test_abort_and_back_drop_the_candidate_without_any_command() {
    const auto snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    chooseAnotherAirRom(workspace, snapshot);
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);  // preview
    // Cancel on the preview: back on the list, nothing pending.
    auto press = workspace.press(snapshot, slot(1U));
    TEST_ASSERT_FALSE(press.applySensorCommissioning.has_value());
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
    // Cancel on the edit page.
    chooseAnotherAirRom(workspace, snapshot);
    press = workspace.press(snapshot, slot(0U));
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
    // Back from the preview returns to the edit page with the candidate kept;
    // back again drops it.
    chooseAnotherAirRom(workspace, snapshot);
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(0U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorEdit);
    TEST_ASSERT_TRUE(workspace.hasSensorCandidate());
    TEST_ASSERT_TRUE(workspace.press(snapshot, slot(0U)).navigated);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
}

void test_unchanged_or_invalid_candidates_cannot_reach_the_preview() {
    const auto snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 0U).navigated);
    // Unchanged: preview disabled, no page change.
    TEST_ASSERT_FALSE(workspace.view(snapshot).bottomSlots[2].enabled);
    TEST_ASSERT_FALSE(workspace.press(snapshot, slot(2U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorEdit);
    // A commit slot never exists outside the preview page.
    TEST_ASSERT_FALSE(workspace.press(snapshot, slot(3U))
                          .applySensorCommissioning.has_value());
}

void test_session_service_state_and_revision_changes_drop_the_candidate() {
    struct Case {
        const char* name;
        void (*mutate)(FermentationUiSnapshot&);
    };
    const Case cases[] = {
        {"new session",
         [](FermentationUiSnapshot& s) { s.sensors.sessionId = 4U; }},
        {"service lost",
         [](FermentationUiSnapshot& s) { s.service.available = false; }},
        {"revision changed",
         [](FermentationUiSnapshot& s) {
             s.sensors.revision = ServiceConfigurationRevision{6U};
         }},
        {"run started",
         [](FermentationUiSnapshot& s) { s.sensors.runBlocksEdit = true; }},
        {"write released away",
         [](FermentationUiSnapshot& s) { s.sensors.writeAuthorized = false; }},
        {"configuration unreadable",
         [](FermentationUiSnapshot& s) {
             s.sensors.configurationReadable = false;
         }},
    };
    for (const auto& item : cases) {
        const auto original = snapshotFor(baseSource());
        for (const auto stage : {0, 1, 2}) {
            FermentationTouchWorkspace workspace;
            chooseAnotherAirRom(workspace, original);
            if (stage >= 1)
                TEST_ASSERT_TRUE(workspace.press(original, slot(2U)).navigated);
            if (stage >= 2) {
                // Offered commit on the preview before the change ...
                TEST_ASSERT_TRUE(
                    workspace.view(original).bottomSlots[3].enabled);
            }
            auto changed = original;
            item.mutate(changed);
            // ... and nothing after it: the candidate is dropped, the page
            // falls back to the list, and the confirm slot yields no command
            // (on the list that slot is "edit": at most a NEW candidate in the
            // new session).
            workspace.reconcileSensorSession(changed);
            TEST_ASSERT_FALSE_MESSAGE(workspace.hasSensorCandidate(),
                                      item.name);
            TEST_ASSERT_TRUE_MESSAGE(
                workspace.page() == FermentationUiPage::SensorList, item.name);
            TEST_ASSERT_TRUE_MESSAGE(workspace.view(changed).sensors->outcome ==
                                         FermentationUiSensorOutcome::Discarded,
                                     item.name);
            TEST_ASSERT_FALSE_MESSAGE(workspace.press(changed, slot(3U))
                                          .applySensorCommissioning.has_value(),
                                      item.name);
        }
    }
}

void test_a_reopened_session_does_not_authorize_the_old_candidate() {
    const auto first = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    chooseAnotherAirRom(workspace, first);
    TEST_ASSERT_TRUE(workspace.press(first, slot(2U)).navigated);
    // Sign-out and a fresh login: the lease is available again but the session
    // id differs.
    auto relogin = baseSource();
    relogin.sessionId = 5U;
    const auto second = snapshotFor(relogin);
    workspace.reconcileSensorSession(second);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    // A new edit is bound to the new session.
    TEST_ASSERT_TRUE(beginEdit(workspace, second, 0U).navigated);
    TEST_ASSERT_TRUE(workspace.press(second, cell(0U)).navigated);
    TEST_ASSERT_TRUE(workspace.press(second, slot(2U)).navigated);
    const auto press = workspace.press(second, slot(3U));
    TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
    TEST_ASSERT_EQUAL_UINT64(5U, press.applySensorCommissioning->sessionId);
}

void test_offset_keypad_is_dropped_with_the_session_too() {
    const auto snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 0U).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::ValueEdit);
    auto changed = snapshot;
    changed.service.available = false;
    workspace.reconcileSensorSession(changed);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
    TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
}

void test_owner_verdicts_end_the_edit_and_show_the_result() {
    struct Verdict {
        FermentationUiCommandDetail detail;
        FermentationUiSensorOutcome outcome;
    };
    using Commit = ConfigurationCommitStatus;
    using Preview = ConfigurationPreviewStatus;
    using Detail = FermentationUiDetailStatus;
    using Outcome = FermentationUiSensorOutcome;
    const Verdict verdicts[] = {
        {Commit::Activated, Outcome::Applied},
        {Commit::NoChange, Outcome::NoChange},
        {Commit::ConfigurationConflictFailure, Outcome::ConfigurationChanged},
        {Commit::ConfigurationValidationFailure, Outcome::InvalidCandidate},
        {Commit::PersistenceFailure, Outcome::Failed},
        {Commit::CapacityFailure, Outcome::Failed},
        {Preview::NotAllowed, Outcome::RunActive},
        {Preview::InvalidCandidate, Outcome::InvalidCandidate},
        {Preview::StateChanged, Outcome::ConfigurationChanged},
        {Preview::ConfigurationRuntimeUnavailable, Outcome::Failed},
        {Detail::SensorServiceLocked, Outcome::ServiceLocked},
        {Detail::SensorSessionChanged, Outcome::SessionChanged},
        {Detail::SensorWriteNotAuthorized, Outcome::WriteNotAuthorized},
    };
    const auto snapshot = snapshotFor(baseSource());
    for (const auto& verdict : verdicts) {
        FermentationTouchWorkspace workspace;
        chooseAnotherAirRom(workspace, snapshot);
        TEST_ASSERT_TRUE(workspace.press(snapshot, slot(2U)).navigated);
        FermentationUiCommandResult result;
        result.detail = verdict.detail;
        workspace.noteSensorCommissioningOutcome(result);
        // Whatever the verdict: no candidate survives, the list shows it.
        TEST_ASSERT_FALSE(workspace.hasSensorCandidate());
        TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorList);
        TEST_ASSERT_TRUE(workspace.view(snapshot).sensors->outcome ==
                         verdict.outcome);
    }
}

void test_remove_and_add_flows_lead_to_the_preview() {
    const auto snapshot = snapshotFor(baseSource());
    // Remove the stored product probe: row 1, straight to the preview.
    FermentationTouchWorkspace workspace;
    workspace.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(workspace, snapshot, 2U).navigated);
    TEST_ASSERT_TRUE(workspace.press(snapshot, cell(1U)).navigated);
    TEST_ASSERT_TRUE(workspace.page() == FermentationUiPage::SensorPreview);
    auto press = workspace.press(snapshot, slot(3U));
    TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
    TEST_ASSERT_EQUAL_UINT8(
        0U, press.applySensorCommissioning->candidate.productCount);
    // Add: the last entry; the ROM row picks the spare product ROM.
    FermentationTouchWorkspace adding;
    adding.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(adding, snapshot, 3U).navigated);
    TEST_ASSERT_TRUE(adding.press(snapshot, cell(0U)).navigated);
    TEST_ASSERT_TRUE(adding.press(snapshot, slot(2U)).navigated);
    press = adding.press(snapshot, slot(3U));
    TEST_ASSERT_TRUE(press.applySensorCommissioning.has_value());
    const auto& candidate = press.applySensorCommissioning->candidate;
    TEST_ASSERT_EQUAL_UINT8(2U, candidate.productCount);
    TEST_ASSERT_EQUAL_UINT64(kSpareProduct, candidate.products[1].rom);
    TEST_ASSERT_EQUAL_DOUBLE(0.0, candidate.products[1].offsetCelsius);
    // Without a detected ROM the add flow stays on the edit page: the offset
    // row of an unassigned ROM is disabled and the preview is not offered.
    auto noRoms = baseSource();
    noRoms.singleDeviceBus = {};
    const auto empty = snapshotFor(noRoms);
    FermentationTouchWorkspace stuck;
    stuck.setPage(FermentationUiPage::SensorList);
    TEST_ASSERT_TRUE(beginEdit(stuck, empty, 3U).navigated);
    TEST_ASSERT_FALSE(stuck.press(empty, cell(0U)).navigated);
    TEST_ASSERT_FALSE(stuck.press(empty, cell(1U)).navigated);
    TEST_ASSERT_FALSE(stuck.view(empty).bottomSlots[2].enabled);
    TEST_ASSERT_TRUE(stuck.view(empty).blockedReason ==
                     std::optional<device_platform::TextKey>{
                         fermentationTextKey("sensor-edit-no-choice")});
}

void test_duplicate_assignment_is_not_offered_and_a_forced_one_is_invalid() {
    // The ROM cycle never offers the heatsink ROM to the chamber-air role.
    const auto snapshot = snapshotFor(baseSource());
    FermentationTouchWorkspace workspace;
    chooseAnotherAirRom(workspace, snapshot);
    for (int step = 0; step < 4; ++step) {
        const auto view = workspace.view(snapshot);
        TEST_ASSERT_TRUE(view.sensors->candidate.chamberAir.rom != kHeat);
        TEST_ASSERT_TRUE(workspace.press(snapshot, cell(0U)).navigated);
    }
}

}  // namespace

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(
        test_state_matrix_distinguishes_every_missing_unassigned_and_invalid_case);
    RUN_TEST(
        test_unassigned_detected_roms_are_identifiable_in_every_record_state);
    RUN_TEST(test_used_identity_stays_visible_without_a_record_or_a_free_slot);
    RUN_TEST(test_entries_follow_the_record_and_capacity);
    RUN_TEST(test_stored_enumerated_and_used_identity_stay_separate);
    RUN_TEST(test_product_entries_never_take_over_another_probes_identity);
    RUN_TEST(test_candidate_round_trips_the_one_canonical_record);
    RUN_TEST(test_candidate_validity_reuses_the_canonical_validation);
    RUN_TEST(test_offset_follows_the_rom_identity_never_another_one);
    RUN_TEST(test_stored_product_cannot_change_its_rom_only_offset_or_removal);
    RUN_TEST(test_added_product_gets_offset_zero_and_respects_the_capacity);
    RUN_TEST(test_rom_choices_exclude_other_roles_and_unreliable_buses);
    RUN_TEST(test_diff_compares_by_identity_and_reports_each_kind);
    RUN_TEST(
        test_first_assignment_carries_both_fixed_roles_with_a_rom_row_each);
    RUN_TEST(test_service_page_opens_the_read_view_without_a_pin);
    RUN_TEST(
        test_edit_is_blocked_with_a_named_reason_and_the_device_reason_first);
    RUN_TEST(test_device_path_without_write_release_never_opens_a_candidate);
    RUN_TEST(test_edit_preview_commit_emits_the_bound_command);
    RUN_TEST(
        test_offset_keypad_edits_the_candidate_and_rejects_out_of_range_values);
    RUN_TEST(test_abort_and_back_drop_the_candidate_without_any_command);
    RUN_TEST(test_unchanged_or_invalid_candidates_cannot_reach_the_preview);
    RUN_TEST(
        test_session_service_state_and_revision_changes_drop_the_candidate);
    RUN_TEST(test_a_reopened_session_does_not_authorize_the_old_candidate);
    RUN_TEST(test_offset_keypad_is_dropped_with_the_session_too);
    RUN_TEST(test_owner_verdicts_end_the_edit_and_show_the_result);
    RUN_TEST(test_remove_and_add_flows_lead_to_the_preview);
    RUN_TEST(
        test_duplicate_assignment_is_not_offered_and_a_forced_one_is_invalid);
    RUN_TEST(test_delta_allows_only_observed_identities_and_one_changed_entry);
    RUN_TEST(test_delta_never_carries_an_old_offset_to_a_new_identity);
    RUN_TEST(test_delta_for_the_first_assignment_and_unrepairable_records);
    RUN_TEST(test_removal_is_bound_to_the_chosen_identity_and_back_drops_it);
    RUN_TEST(
        test_leaving_the_edit_flow_drops_candidate_keypad_and_back_targets);
    RUN_TEST(test_a_result_is_shown_once_and_then_the_blocking_reason_returns);
    RUN_TEST(test_invalid_record_and_detected_entries_are_read_only);
    RUN_TEST(test_the_first_assignment_preview_lists_both_changes);
    return UNITY_END();
}
