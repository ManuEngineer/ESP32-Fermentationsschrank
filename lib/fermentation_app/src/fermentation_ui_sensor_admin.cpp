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

std::size_t sensorEntryCount(
    const FermentationUiSensorSource& source) noexcept {
    const bool canAdd =
        source.configurationReadable && source.recordPresent &&
        source.recordValid && source.recordFits &&
        source.stored.productCount < kFermentationUiSensorProductCapacity;
    return 2U + source.stored.productCount + (canAdd ? 1U : 0U);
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
    return {FermentationUiSensorEntryKind::AddProduct, 0U};
}

FermentationUiSensorEntryView classifySensorEntry(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorEntryRef& ref,
    std::optional<OneWireRom> usedRom) noexcept {
    FermentationUiSensorEntryView view;
    view.ref = ref;
    const auto& bus = busFor(source, ref.kind);
    const bool isAdd = ref.kind == FermentationUiSensorEntryKind::AddProduct;

    if (!source.configurationReadable) {
        view.state = FermentationUiSensorState::ConfigurationUnreadable;
        return view;
    }
    if (!source.recordPresent) {
        view.state = FermentationUiSensorState::NotConfigured;
        return view;
    }
    if (!source.recordValid || !source.recordFits) {
        view.state = FermentationUiSensorState::RecordInvalid;
        return view;
    }
    if (isAdd) {
        view.state = FermentationUiSensorState::AddProductEntry;
        if (bus.reported) {
            for (std::size_t i = 0U; i < bus.count && i < bus.roms.size();
                 ++i) {
                if (!candidateUsesRom(source.stored, bus.roms[i])) {
                    ++view.unassignedDetected;
                }
            }
        }
        return view;
    }
    view.storedPresent = entryOf(source.stored, ref, view.stored);
    if (!view.storedPresent) {
        view.state = FermentationUiSensorState::NotConfigured;
        return view;
    }
    // Verwendete Identitaet getrennt von der gespeicherten ausweisen.
    view.usedRom = usedRom;
    if (usedRom.has_value()) {
        if (*usedRom == view.stored.rom) {
            view.used = FermentationUiSensorUsed::Matches;
        } else if (ref.kind == FermentationUiSensorEntryKind::Product &&
                   std::any_of(source.stored.products.begin(),
                               source.stored.products.begin() +
                                   source.stored.productCount,
                               [&usedRom](const FermentationUiSensorEntry& e) {
                                   return e.rom == *usedRom;
                               })) {
            // Another registered probe is the active one: this probe is simply
            // not in use and nothing of it is attributed to this entry.
            view.used = FermentationUiSensorUsed::Unknown;
            view.usedRom.reset();
        } else {
            view.used = FermentationUiSensorUsed::Differs;
        }
    }
    const bool singleBus = ref.kind == FermentationUiSensorEntryKind::Product;
    if (!bus.reported) {
        view.state = FermentationUiSensorState::EnumerationUnavailable;
    } else if (singleBus && bus.presence == Ds18b20DriverResult::NotFound) {
        view.state = FermentationUiSensorState::NotConnected;
    } else if (bus.presence != Ds18b20DriverResult::Ok ||
               bus.enumerationResult != Ds18b20DriverResult::Ok) {
        view.state = FermentationUiSensorState::BusUnreachable;
    } else if (bus.overflow || (!singleBus && bus.bindingConflict)) {
        view.state = FermentationUiSensorState::ConflictOrOverflow;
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
    if (!bus.reported || bus.presence != Ds18b20DriverResult::Ok ||
        bus.enumerationResult != Ds18b20DriverResult::Ok || bus.overflow) {
        return choices;
    }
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
    if (!source.configurationReadable || !source.recordFits) return false;
    candidate = source.stored;
    switch (ref.kind) {
        case FermentationUiSensorEntryKind::ChamberAir:
        case FermentationUiSensorEntryKind::Heatsink:
            if (!source.recordPresent || !source.recordValid) {
                // Erstzuordnung (oder Neuzuordnung eines ungueltigen
                // Datensatzes): beide feste Rollen werden gemeinsam gesetzt,
                // wie beim Bring-up-Bind; der Offset beginnt mit 0.
                candidate = {};
                candidate.hasChamberAir = true;
                candidate.hasHeatsink = true;
                ref.bind = true;
                return true;
            }
            candidate.hasChamberAir = true;
            candidate.hasHeatsink = true;
            return true;
        case FermentationUiSensorEntryKind::Product:
            return ref.productIndex < candidate.productCount;
        case FermentationUiSensorEntryKind::AddProduct:
            if (!source.recordPresent || !source.recordValid ||
                candidate.productCount >= candidate.products.size()) {
                return false;
            }
            candidate.products[candidate.productCount] = {};
            ref = {FermentationUiSensorEntryKind::Product,
                   candidate.productCount, true};
            ++candidate.productCount;
            return true;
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
    // jedes andere ROM beginnt mit Offset 0.
    entry->offsetCelsius =
        hadStored && before.rom == rom ? before.offsetCelsius : 0.0;
    return true;
}

bool setSensorCandidateOffset(const FermentationUiSensorEntryRef& ref,
                              FermentationUiSensorCandidate& candidate,
                              double offsetCelsius) noexcept {
    auto* entry = sensorCandidateEntry(candidate, ref);
    if (entry == nullptr || !std::isfinite(offsetCelsius)) return false;
    entry->offsetCelsius = offsetCelsius;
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

}  // namespace fermentation
