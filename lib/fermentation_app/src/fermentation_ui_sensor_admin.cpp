#include "fermentation_ui_sensor_admin.hpp"

#include <algorithm>
#include <cmath>

namespace fermentation {

namespace {

using device_platform::Ds18b20DriverResult;
using device_platform::OneWireRom;

bool containsRom(const FermentationUiSensorBusView& bus,
                 OneWireRom rom) noexcept {
    for (std::size_t i = 0U; i < bus.count && i < bus.roms.size(); ++i) {
        if (bus.roms[i] == rom) return true;
    }
    return false;
}

bool candidateUsesRom(const FermentationUiSensorCandidate& candidate,
                      OneWireRom rom) noexcept {
    if (candidate.hasChamberAir && candidate.chamberAir.rom == rom) return true;
    if (candidate.hasHeatsink && candidate.heatsink.rom == rom) return true;
    for (std::size_t i = 0U; i < candidate.productCount; ++i) {
        if (candidate.products[i].rom == rom) return true;
    }
    return false;
}

bool busIsSingle(FermentationUiSensorEntryKind kind) noexcept {
    return kind == FermentationUiSensorEntryKind::Product ||
           kind == FermentationUiSensorEntryKind::AddProduct;
}

const FermentationUiSensorBusView& busFor(
    const FermentationUiSensorSource& source,
    FermentationUiSensorEntryKind kind) noexcept {
    return kind == FermentationUiSensorEntryKind::ChamberAir ||
                   kind == FermentationUiSensorEntryKind::Heatsink
               ? source.expectedRomBus
               : source.singleDeviceBus;
}

bool entryOf(const FermentationUiSensorCandidate& candidate,
             const FermentationUiSensorEntryRef& ref,
             FermentationUiSensorEntry& out) noexcept {
    const auto* entry = sensorCandidateEntry(candidate, ref);
    if (entry == nullptr) return false;
    out = *entry;
    return true;
}

}  // namespace

bool operator==(const FermentationUiSensorCandidate& left,
                const FermentationUiSensorCandidate& right) noexcept {
    if (left.hasChamberAir != right.hasChamberAir ||
        left.hasHeatsink != right.hasHeatsink ||
        left.productCount != right.productCount) {
        return false;
    }
    if (left.hasChamberAir && !(left.chamberAir == right.chamberAir)) {
        return false;
    }
    if (left.hasHeatsink && !(left.heatsink == right.heatsink)) return false;
    for (std::size_t i = 0U; i < left.productCount; ++i) {
        if (!(left.products[i] == right.products[i])) return false;
    }
    return true;
}

bool operator==(const FermentationUiSensorBusView& left,
                const FermentationUiSensorBusView& right) noexcept {
    return left.reported == right.reported && left.presence == right.presence &&
           left.enumerationResult == right.enumerationResult &&
           left.roms == right.roms && left.count == right.count &&
           left.overflow == right.overflow &&
           left.bindingConflict == right.bindingConflict;
}

bool operator==(const FermentationUiSensorSource& left,
                const FermentationUiSensorSource& right) noexcept {
    return left.configurationReadable == right.configurationReadable &&
           left.revision == right.revision &&
           left.recordPresent == right.recordPresent &&
           left.recordValid == right.recordValid &&
           left.recordFits == right.recordFits && left.stored == right.stored &&
           left.bindingValid == right.bindingValid &&
           left.expectedRomBus == right.expectedRomBus &&
           left.singleDeviceBus == right.singleDeviceBus &&
           left.singleDeviceLastSeen == right.singleDeviceLastSeen &&
           left.sessionId == right.sessionId &&
           left.writeAuthorized == right.writeAuthorized &&
           left.runBlocksEdit == right.runBlocksEdit;
}

bool operator==(const FermentationUiSensorEntryRef& left,
                const FermentationUiSensorEntryRef& right) noexcept {
    return left.kind == right.kind && left.added == right.added &&
           left.bind == right.bind &&
           (left.kind != FermentationUiSensorEntryKind::Product ||
            left.productIndex == right.productIndex);
}

FermentationUiSensorStoredView sensorCandidateFromRecord(
    const SensorCommissioningRecord& record) noexcept {
    FermentationUiSensorStoredView view;
    auto& candidate = view.candidate;
    if (record.chamberAir.has_value()) {
        candidate.hasChamberAir = true;
        candidate.chamberAir = {record.chamberAir->rom,
                                record.chamberAir->offset.celsius()};
    }
    if (record.heatsink.has_value()) {
        candidate.hasHeatsink = true;
        candidate.heatsink = {record.heatsink->rom,
                              record.heatsink->offset.celsius()};
    }
    view.fits = record.productProbes.size() <= candidate.products.size();
    const auto count =
        std::min(record.productProbes.size(), candidate.products.size());
    for (std::size_t i = 0U; i < count; ++i) {
        candidate.products[i] = {record.productProbes[i].rom,
                                 record.productProbes[i].offset.celsius()};
    }
    candidate.productCount = static_cast<std::uint8_t>(count);
    return view;
}

std::optional<SensorCommissioningRecord> sensorRecordFromCandidate(
    const FermentationUiSensorCandidate& candidate) {
    const auto make = [](const FermentationUiSensorEntry& entry)
        -> std::optional<SensorRomOffset> {
        const auto offset =
            device_platform::SensorOffset::create(entry.offsetCelsius);
        if (!offset.offset.has_value()) return std::nullopt;
        return SensorRomOffset{entry.rom, *offset.offset};
    };
    SensorCommissioningRecord record;
    if (candidate.hasChamberAir) {
        record.chamberAir = make(candidate.chamberAir);
        if (!record.chamberAir.has_value()) return std::nullopt;
    }
    if (candidate.hasHeatsink) {
        record.heatsink = make(candidate.heatsink);
        if (!record.heatsink.has_value()) return std::nullopt;
    }
    if (candidate.productCount > candidate.products.size()) return std::nullopt;
    record.productProbes.reserve(candidate.productCount);
    for (std::size_t i = 0U; i < candidate.productCount; ++i) {
        const auto probe = make(candidate.products[i]);
        if (!probe.has_value()) return std::nullopt;
        record.productProbes.push_back(*probe);
    }
    return record;
}

bool sensorCandidateValid(const FermentationUiSensorCandidate& candidate) {
    const auto record = sensorRecordFromCandidate(candidate);
    return record.has_value() && validateSensorCommissioning(*record) ==
                                     SensorCommissioningStatus::Success;
}

bool sensorBusObserved(const FermentationUiSensorBusView& bus) noexcept {
    if (!bus.reported) return false;
    // Anfangszustand des Samplers vor dem ersten Zyklus: Presence und
    // Enumeration `Other`, kein ROM, keine Kennzeichen. Das ist keine
    // Beobachtung eines Busfehlers.
    const bool initial = bus.presence == Ds18b20DriverResult::Other &&
                         bus.enumerationResult == Ds18b20DriverResult::Other &&
                         bus.count == 0U && !bus.overflow &&
                         !bus.bindingConflict;
    return !initial;
}

bool sensorBusReliable(const FermentationUiSensorBusView& bus,
                       bool singleDevice) noexcept {
    return sensorBusObserved(bus) && bus.presence == Ds18b20DriverResult::Ok &&
           bus.enumerationResult == Ds18b20DriverResult::Ok && !bus.overflow &&
           (!singleDevice || bus.count <= 1U);
}

namespace {

// ROMs, die eine Enumeration namentlich liefert (Presence und Enumeration Ok):
// auch bei Overflow oder Mehrfachbelegung sind die gelisteten ROMs erkennbar.
bool romsListed(const FermentationUiSensorBusView& bus) noexcept {
    return sensorBusObserved(bus) && bus.presence == Ds18b20DriverResult::Ok &&
           bus.enumerationResult == Ds18b20DriverResult::Ok;
}

}  // namespace

std::size_t sensorUnassignedCount(
    const FermentationUiSensorSource& source) noexcept {
    std::size_t count = 0U;
    for (const bool productBus : {false, true}) {
        const auto& bus =
            productBus ? source.singleDeviceBus : source.expectedRomBus;
        if (!romsListed(bus)) continue;
        for (std::size_t i = 0U; i < bus.count && i < bus.roms.size(); ++i) {
            if (bus.roms[i] != 0U &&
                !candidateUsesRom(source.stored, bus.roms[i])) {
                ++count;
            }
        }
    }
    return count;
}

FermentationUiSensorUnassigned sensorUnassignedAt(
    const FermentationUiSensorSource& source, std::size_t index) noexcept {
    for (const bool productBus : {false, true}) {
        const auto& bus =
            productBus ? source.singleDeviceBus : source.expectedRomBus;
        if (!romsListed(bus)) continue;
        for (std::size_t i = 0U; i < bus.count && i < bus.roms.size(); ++i) {
            if (bus.roms[i] == 0U ||
                candidateUsesRom(source.stored, bus.roms[i])) {
                continue;
            }
            if (index == 0U) return {bus.roms[i], productBus};
            --index;
        }
    }
    return {};
}

bool sensorCanAddProduct(const FermentationUiSensorSource& source) noexcept {
    return source.configurationReadable && source.recordPresent &&
           source.recordValid && source.recordFits &&
           source.stored.productCount < kFermentationUiSensorProductCapacity;
}

std::size_t sensorEntryCount(
    const FermentationUiSensorSource& source) noexcept {
    return 2U + source.stored.productCount + 1U + sensorUnassignedCount(source);
}

FermentationUiSensorEntryRef sensorEntryAt(
    const FermentationUiSensorSource& source, std::size_t index) noexcept {
    if (index == 0U) return {FermentationUiSensorEntryKind::ChamberAir, 0U};
    if (index == 1U) return {FermentationUiSensorEntryKind::Heatsink, 0U};
    const auto product = index - 2U;
    if (product < source.stored.productCount) {
        return {FermentationUiSensorEntryKind::Product,
                static_cast<std::uint8_t>(product)};
    }
    const auto after = product - source.stored.productCount;
    if (after == 0U) return {FermentationUiSensorEntryKind::AddProduct, 0U};
    return {FermentationUiSensorEntryKind::Detected,
            static_cast<std::uint8_t>(after - 1U)};
}

bool sensorEntryEditable(const FermentationUiSensorSource& source,
                         const FermentationUiSensorEntryRef& ref) noexcept {
    if (!source.configurationReadable || !source.recordFits) return false;
    // Ein vorhandener, aber ungueltiger Datensatz wird nicht ueberschrieben
    // (Neuzuordnung wuerde andere Eintraege implizit loeschen): nur lesend.
    if (source.recordPresent && !source.recordValid) return false;
    switch (ref.kind) {
        case FermentationUiSensorEntryKind::ChamberAir:
        case FermentationUiSensorEntryKind::Heatsink:
            return true;
        case FermentationUiSensorEntryKind::Product:
            return ref.productIndex < source.stored.productCount;
        case FermentationUiSensorEntryKind::AddProduct:
            return sensorCanAddProduct(source);
        case FermentationUiSensorEntryKind::Detected:
            return false;
    }
    return false;
}

FermentationUiSensorEntryView classifySensorEntry(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorEntryRef& ref,
    std::optional<OneWireRom> usedRom) noexcept {
    FermentationUiSensorEntryView view;
    view.ref = ref;
    const bool detectedEntry =
        ref.kind == FermentationUiSensorEntryKind::Detected;
    const bool overview = ref.kind == FermentationUiSensorEntryKind::AddProduct;
    // Ein nicht zugeordnetes ROM gehoert zu dem Bus, an dem es erkannt wurde;
    // dieselbe Zuordnung bestimmt Beobachtung und Konfliktregel.
    const bool detectedOnProductBus =
        detectedEntry &&
        sensorUnassignedAt(source, ref.productIndex).productBus;
    const bool singleBus = ref.kind == FermentationUiSensorEntryKind::Product ||
                           overview || detectedOnProductBus;
    const auto& bus = detectedEntry
                          ? (detectedOnProductBus ? source.singleDeviceBus
                                                  : source.expectedRomBus)
                          : busFor(source, ref.kind);

    // (1) Zuordnungsebene.
    if (!source.configurationReadable) {
        view.config = FermentationUiSensorConfig::Unreadable;
    } else if (!source.recordPresent) {
        view.config = FermentationUiSensorConfig::NotConfigured;
    } else if (!source.recordValid || !source.recordFits) {
        view.config = FermentationUiSensorConfig::RecordInvalid;
    } else {
        view.config = FermentationUiSensorConfig::Assigned;
    }
    // Gespeicherte Werte nur, wenn sie lesbar und der Datensatz stimmig ist;
    // ein ungueltiger Datensatz wird nicht als gueltige Zuordnung gezeigt.
    if (!overview && !detectedEntry &&
        view.config == FermentationUiSensorConfig::Assigned) {
        view.storedPresent = entryOf(source.stored, ref, view.stored);
        if (!view.storedPresent) {
            view.config = FermentationUiSensorConfig::NotConfigured;
        }
    }
    if (detectedEntry) {
        view.unassigned = sensorUnassignedAt(source, ref.productIndex);
        view.stored.rom = view.unassigned.rom;
    }

    // (3) Verwendete Identitaet: unabhaengig von Zuordnung und Bus; eine
    // Qualitaet gehoert nur zu `Matches`.
    view.usedRom = detectedEntry ? std::nullopt : usedRom;
    if (view.usedRom.has_value() && !detectedEntry) {
        if (overview) {
            // Die Produktbus-Uebersicht hat keine eigene Zuordnung: die
            // verwendete Identitaet wird genannt, nie bewertet.
            view.used = FermentationUiSensorUsed::Unknown;
        } else if (view.storedPresent && *view.usedRom == view.stored.rom) {
            view.used = FermentationUiSensorUsed::Matches;
        } else if (ref.kind == FermentationUiSensorEntryKind::Product &&
                   view.storedPresent &&
                   std::any_of(source.stored.products.begin(),
                               source.stored.products.begin() +
                                   source.stored.productCount,
                               [&view](const FermentationUiSensorEntry& e) {
                                   return e.rom == *view.usedRom;
                               })) {
            // Ein anderer registrierter Fuehler ist der aktive: dieser ist
            // schlicht nicht in Benutzung, nichts davon wird ihm zugeschrieben.
            view.used = FermentationUiSensorUsed::Unknown;
            view.usedRom.reset();
        } else {
            view.used = FermentationUiSensorUsed::Differs;
        }
    }

    // (2) Busebene.
    if (overview) {
        view.unassignedDetected = 0U;
        for (std::size_t i = 0U; i < sensorUnassignedCount(source); ++i) {
            if (sensorUnassignedAt(source, i).productBus) {
                ++view.unassignedDetected;
            }
        }
    }
    if (!sensorBusObserved(bus)) {
        view.state = FermentationUiSensorState::EnumerationUnavailable;
    } else if (singleBus && bus.presence == Ds18b20DriverResult::NotFound) {
        view.state = FermentationUiSensorState::NotConnected;
    } else if (bus.presence != Ds18b20DriverResult::Ok ||
               bus.enumerationResult != Ds18b20DriverResult::Ok) {
        view.state = FermentationUiSensorState::BusUnreachable;
    } else if (bus.overflow || (!singleBus && bus.bindingConflict) ||
               (singleBus && bus.count > 1U)) {
        view.state = FermentationUiSensorState::ConflictOrOverflow;
    } else if (detectedEntry || !view.storedPresent) {
        view.state = FermentationUiSensorState::Observed;
    } else if (!containsRom(bus, view.stored.rom)) {
        view.state = FermentationUiSensorState::RomNotDetected;
    } else {
        view.state = FermentationUiSensorState::Detected;
    }
    return view;
}

FermentationUiSensorRomChoices sensorRomChoices(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorCandidate& candidate,
    const FermentationUiSensorEntryRef& ref) noexcept {
    FermentationUiSensorRomChoices choices;
    const auto& bus = busFor(source, ref.kind);
    // Nur ein verlaesslich enumerierter Bus bietet ROMs an.
    if (!sensorBusReliable(bus, busIsSingle(ref.kind))) return choices;
    const auto* own = sensorCandidateEntry(candidate, ref);
    for (std::size_t i = 0U; i < bus.count && i < bus.roms.size(); ++i) {
        const auto rom = bus.roms[i];
        if (rom == 0U) continue;
        const bool isOwn = own != nullptr && own->rom == rom;
        if (!isOwn && candidateUsesRom(candidate, rom)) continue;
        choices.roms[choices.count++] = rom;
    }
    return choices;
}

std::size_t sensorEditRowCount(const FermentationUiSensorEntryRef&) noexcept {
    return 2U;
}

FermentationUiSensorEntryRef sensorEditRowTarget(
    const FermentationUiSensorEntryRef& ref, std::size_t row) noexcept {
    if (!ref.bind) return ref;
    return {row == 0U ? FermentationUiSensorEntryKind::ChamberAir
                      : FermentationUiSensorEntryKind::Heatsink,
            0U, false, false};
}

FermentationUiSensorEditRow sensorEditRowAt(
    const FermentationUiSensorEntryRef& ref, std::size_t row) noexcept {
    if (ref.bind) return FermentationUiSensorEditRow::Rom;
    if (ref.kind == FermentationUiSensorEntryKind::Product && !ref.added) {
        return row == 0U ? FermentationUiSensorEditRow::Offset
                         : FermentationUiSensorEditRow::Remove;
    }
    return row == 0U ? FermentationUiSensorEditRow::Rom
                     : FermentationUiSensorEditRow::Offset;
}

FermentationUiSensorEntry* sensorCandidateEntry(
    FermentationUiSensorCandidate& candidate,
    const FermentationUiSensorEntryRef& ref) noexcept {
    switch (ref.kind) {
        case FermentationUiSensorEntryKind::ChamberAir:
            return candidate.hasChamberAir ? &candidate.chamberAir : nullptr;
        case FermentationUiSensorEntryKind::Heatsink:
            return candidate.hasHeatsink ? &candidate.heatsink : nullptr;
        case FermentationUiSensorEntryKind::Product:
        case FermentationUiSensorEntryKind::AddProduct:
            return ref.productIndex < candidate.productCount
                       ? &candidate.products[ref.productIndex]
                       : nullptr;
        case FermentationUiSensorEntryKind::Detected:
            return nullptr;
    }
    return nullptr;
}

const FermentationUiSensorEntry* sensorCandidateEntry(
    const FermentationUiSensorCandidate& candidate,
    const FermentationUiSensorEntryRef& ref) noexcept {
    return sensorCandidateEntry(
        const_cast<FermentationUiSensorCandidate&>(candidate), ref);
}

bool beginSensorCandidate(const FermentationUiSensorSource& source,
                          FermentationUiSensorEntryRef& ref,
                          FermentationUiSensorCandidate& candidate) noexcept {
    if (!sensorEntryEditable(source, ref)) return false;
    candidate = source.stored;
    switch (ref.kind) {
        case FermentationUiSensorEntryKind::ChamberAir:
        case FermentationUiSensorEntryKind::Heatsink:
            if (!source.recordPresent) {
                // Erstzuordnung: beide feste Rollen werden gemeinsam gesetzt,
                // wie beim Bring-up-Bind; der Offset beginnt mit 0. Es gibt
                // nichts, was dabei verloren ginge (ein vorhandener, aber
                // ungueltiger Datensatz ist nicht bearbeitbar).
                candidate = {};
                candidate.hasChamberAir = true;
                candidate.hasHeatsink = true;
                ref.bind = true;
                return true;
            }
            return true;
        case FermentationUiSensorEntryKind::Product:
            return true;
        case FermentationUiSensorEntryKind::AddProduct:
            candidate.products[candidate.productCount] = {};
            ref = {FermentationUiSensorEntryKind::Product,
                   candidate.productCount, true};
            ++candidate.productCount;
            return true;
        case FermentationUiSensorEntryKind::Detected:
            return false;
    }
    return false;
}

bool setSensorCandidateRom(const FermentationUiSensorSource& source,
                           const FermentationUiSensorEntryRef& ref,
                           FermentationUiSensorCandidate& candidate,
                           OneWireRom rom) noexcept {
    auto* entry = sensorCandidateEntry(candidate, ref);
    if (entry == nullptr) return false;
    // Nur feste Rollen und der neue (noch ungespeicherte) Produktfuehler
    // duerfen ein ROM wechseln; ein gespeicherter Produktfuehler wird entfernt
    // und neu hinzugefuegt.
    FermentationUiSensorEntry before;
    const bool hadStored = entryOf(source.stored, ref, before);
    if (ref.kind == FermentationUiSensorEntryKind::Product && hadStored) {
        return false;
    }
    entry->rom = rom;
    // Offsetsemantik je Identitaet: das gespeicherte ROM behaelt seinen Offset,
    // jedes andere ROM beginnt mit Offset 0 (nicht ausdruecklich bearbeitet).
    entry->offsetCelsius =
        hadStored && before.rom == rom ? before.offsetCelsius : 0.0;
    entry->offsetEdited = false;
    return true;
}

bool setSensorCandidateOffset(const FermentationUiSensorEntryRef& ref,
                              FermentationUiSensorCandidate& candidate,
                              double offsetCelsius) noexcept {
    auto* entry = sensorCandidateEntry(candidate, ref);
    if (entry == nullptr || !std::isfinite(offsetCelsius)) return false;
    entry->offsetCelsius = offsetCelsius;
    entry->offsetEdited = true;
    return true;
}

bool removeSensorCandidateProduct(
    const FermentationUiSensorEntryRef& ref,
    FermentationUiSensorCandidate& candidate) noexcept {
    if (ref.kind != FermentationUiSensorEntryKind::Product ||
        ref.productIndex >= candidate.productCount) {
        return false;
    }
    for (std::size_t i = ref.productIndex; i + 1U < candidate.productCount;
         ++i) {
        candidate.products[i] = candidate.products[i + 1U];
    }
    --candidate.productCount;
    candidate.products[candidate.productCount] = {};
    return true;
}

FermentationUiSensorChangeSet diffSensorCandidate(
    const FermentationUiSensorCandidate& stored,
    const FermentationUiSensorCandidate& candidate) noexcept {
    FermentationUiSensorChangeSet set;
    const auto add = [&set](FermentationUiSensorEntryRef ref,
                            FermentationUiSensorChangeKind kind,
                            FermentationUiSensorEntry before,
                            FermentationUiSensorEntry after) {
        if (set.count >= set.changes.size()) return;
        set.changes[set.count++] = {ref, kind, before, after};
    };
    const auto fixedRole = [&](FermentationUiSensorEntryKind kind, bool hadOld,
                               const FermentationUiSensorEntry& oldEntry,
                               bool hasNew,
                               const FermentationUiSensorEntry& newEntry) {
        if (!hasNew) return;
        const FermentationUiSensorEntryRef ref{kind, 0U};
        if (!hadOld || oldEntry.rom != newEntry.rom) {
            add(ref, FermentationUiSensorChangeKind::RomChanged,
                hadOld ? oldEntry : FermentationUiSensorEntry{}, newEntry);
        } else if (oldEntry.offsetCelsius != newEntry.offsetCelsius) {
            add(ref, FermentationUiSensorChangeKind::OffsetChanged, oldEntry,
                newEntry);
        }
    };
    fixedRole(FermentationUiSensorEntryKind::ChamberAir, stored.hasChamberAir,
              stored.chamberAir, candidate.hasChamberAir, candidate.chamberAir);
    fixedRole(FermentationUiSensorEntryKind::Heatsink, stored.hasHeatsink,
              stored.heatsink, candidate.hasHeatsink, candidate.heatsink);
    // Produktfuehler werden ueber ihre ROM-Identitaet verglichen, nicht ueber
    // die Position (Entfernen verschiebt die Positionen).
    for (std::size_t i = 0U; i < stored.productCount; ++i) {
        bool found = false;
        for (std::size_t j = 0U; j < candidate.productCount; ++j) {
            if (candidate.products[j].rom != stored.products[i].rom) continue;
            found = true;
            if (candidate.products[j].offsetCelsius !=
                stored.products[i].offsetCelsius) {
                add({FermentationUiSensorEntryKind::Product,
                     static_cast<std::uint8_t>(j)},
                    FermentationUiSensorChangeKind::OffsetChanged,
                    stored.products[i], candidate.products[j]);
            }
            break;
        }
        if (!found) {
            add({FermentationUiSensorEntryKind::Product,
                 static_cast<std::uint8_t>(i)},
                FermentationUiSensorChangeKind::ProductRemoved,
                stored.products[i], {});
        }
    }
    for (std::size_t j = 0U; j < candidate.productCount; ++j) {
        bool found = false;
        for (std::size_t i = 0U; i < stored.productCount; ++i) {
            if (stored.products[i].rom == candidate.products[j].rom) {
                found = true;
                break;
            }
        }
        if (!found) {
            add({FermentationUiSensorEntryKind::Product,
                 static_cast<std::uint8_t>(j)},
                FermentationUiSensorChangeKind::ProductAdded, {},
                candidate.products[j]);
        }
    }
    return set;
}

namespace {

bool observedOn(const FermentationUiSensorBusView& bus, bool singleDevice,
                OneWireRom rom) noexcept {
    return rom != 0U && sensorBusReliable(bus, singleDevice) &&
           containsRom(bus, rom);
}

// Ein neu zugeordnetes ROM traegt Offset 0, ausser er wurde ausdruecklich
// bearbeitet.
bool offsetOfNewIdentityIsExplicit(
    const FermentationUiSensorEntry& entry) noexcept {
    return entry.offsetCelsius == 0.0 || entry.offsetEdited;
}

}  // namespace

FermentationUiSensorDeltaVerdict verifySensorDelta(
    const FermentationUiSensorSource& current,
    const FermentationUiSensorCandidate& candidate) noexcept {
    using Verdict = FermentationUiSensorDeltaVerdict;
    if (!current.configurationReadable || !current.recordFits) {
        return Verdict::NotAllowed;
    }
    if (!current.recordPresent) {
        // Erstzuordnung: beide feste Rollen, keine Produktfuehler.
        if (!candidate.hasChamberAir || !candidate.hasHeatsink ||
            candidate.productCount != 0U) {
            return Verdict::NotAllowed;
        }
        if (!offsetOfNewIdentityIsExplicit(candidate.chamberAir) ||
            !offsetOfNewIdentityIsExplicit(candidate.heatsink)) {
            return Verdict::NotAllowed;
        }
        return observedOn(current.expectedRomBus, false,
                          candidate.chamberAir.rom) &&
                       observedOn(current.expectedRomBus, false,
                                  candidate.heatsink.rom)
                   ? Verdict::Allowed
                   : Verdict::NotObserved;
    }
    // Ein ungueltiger Datensatz wird nicht ueberschrieben.
    if (!current.recordValid) return Verdict::NotAllowed;
    // Die festen Rollen bleiben bestehen.
    if (!candidate.hasChamberAir || !candidate.hasHeatsink) {
        return Verdict::NotAllowed;
    }
    const auto delta = diffSensorCandidate(current.stored, candidate);
    if (delta.count == 0U) return Verdict::Allowed;
    if (delta.count > 1U) return Verdict::NotAllowed;
    const auto& change = delta.changes[0];
    switch (change.kind) {
        case FermentationUiSensorChangeKind::OffsetChanged:
        case FermentationUiSensorChangeKind::ProductRemoved:
            return Verdict::Allowed;
        case FermentationUiSensorChangeKind::RomChanged:
            if (change.ref.kind != FermentationUiSensorEntryKind::ChamberAir &&
                change.ref.kind != FermentationUiSensorEntryKind::Heatsink) {
                return Verdict::NotAllowed;
            }
            if (!offsetOfNewIdentityIsExplicit(change.after)) {
                return Verdict::NotAllowed;
            }
            return observedOn(current.expectedRomBus, false, change.after.rom)
                       ? Verdict::Allowed
                       : Verdict::NotObserved;
        case FermentationUiSensorChangeKind::ProductAdded:
            if (!offsetOfNewIdentityIsExplicit(change.after)) {
                return Verdict::NotAllowed;
            }
            return observedOn(current.singleDeviceBus, true, change.after.rom)
                       ? Verdict::Allowed
                       : Verdict::NotObserved;
    }
    return Verdict::NotAllowed;
}

}  // namespace fermentation
