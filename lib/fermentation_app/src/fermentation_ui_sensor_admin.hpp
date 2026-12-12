#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "configuration_documents.hpp"
#include "ds18b20_bus.hpp"
#include "sensor_commissioning.hpp"

// Lokale Sensorverwaltung (#28, mit #34): renderer-unabhaengige Modelle und
// reine Funktionen. Es gibt keinen zweiten Datensatz und keine eigene
// Persistenz: der Kandidat ist nur die feste Kapazitaetsform des vorhandenen
// SensorCommissioningRecord (Heap-frei, damit er im Steady State nicht
// allokiert), die Validierung ist validateSensorCommissioning.
//
// Drei Identitaetsebenen werden getrennt gefuehrt und nie vermischt:
//  (1) gespeicherte Zuordnung  = FermentationUiSensorSource::stored
//  (2) letzte Busenumeration   = FermentationUiSensorSource::*Bus
//  (3) tatsaechlich verwendete = SensorQualitySnapshot::identity der Rolle
namespace fermentation {

inline constexpr std::size_t kFermentationUiSensorProductCapacity =
    kMaximumKnownProductProbes;
inline constexpr std::size_t kFermentationUiSensorBusRomCapacity =
    device_platform::kMaxOneWireDevicesPerBus;
// Anzeigezeilen je Eintrag: Rolle und Zuordnungszustand, gespeicherte
// Zuordnung, Busbeobachtung, verwendete Identitaet, Hinweis.
inline constexpr std::size_t kFermentationUiSensorLinesPerEntry = 5U;
// Hoechstens so viele erkannte, nicht zugeordnete ROMs (beide Busse).
inline constexpr std::size_t kFermentationUiSensorMaxUnassigned =
    2U * device_platform::kMaxOneWireDevicesPerBus;

struct FermentationUiSensorEntry {
    device_platform::OneWireRom rom{0U};
    double offsetCelsius{0.0};
    // Der Offset wurde in diesem Kandidaten ausdruecklich bearbeitet. Ein
    // neues ROM beginnt mit Offset 0 und `false`; nur mit `true` darf ein
    // neu registriertes ROM einen Offset ungleich 0 tragen (kein stiller
    // Uebertrag eines Altwerts). Nicht Teil des Vergleichs.
    bool offsetEdited{false};
};

[[nodiscard]] inline bool operator==(
    const FermentationUiSensorEntry& left,
    const FermentationUiSensorEntry& right) noexcept {
    return left.rom == right.rom && left.offsetCelsius == right.offsetCelsius;
}

// Feste Kapazitaetsform des Datensatzes (Kandidat und gespeicherter Stand).
struct FermentationUiSensorCandidate {
    bool hasChamberAir{false};
    FermentationUiSensorEntry chamberAir;
    bool hasHeatsink{false};
    FermentationUiSensorEntry heatsink;
    std::array<FermentationUiSensorEntry, kFermentationUiSensorProductCapacity>
        products{};
    std::uint8_t productCount{0U};
};

[[nodiscard]] bool operator==(
    const FermentationUiSensorCandidate& left,
    const FermentationUiSensorCandidate& right) noexcept;

// Datensatz -> feste Kapazitaetsform. `fits` ist false, wenn mehr
// Produktfuehler vorliegen als die Kapazitaet fasst (dann nicht bearbeitbar).
struct FermentationUiSensorStoredView {
    FermentationUiSensorCandidate candidate;
    bool fits{true};
};
[[nodiscard]] FermentationUiSensorStoredView sensorCandidateFromRecord(
    const SensorCommissioningRecord& record) noexcept;

// Kandidat -> Datensatz fuer den Commit-Pfad der Anwendung (darf allokieren).
// nullopt, wenn ein Offset nicht als SensorOffset darstellbar ist (nicht
// endlich, ausserhalb der Firmwaregrenze). Fehlende feste Rollen bleiben
// fehlend; die Validierung des Datensatzes entscheidet.
[[nodiscard]] std::optional<SensorCommissioningRecord>
sensorRecordFromCandidate(const FermentationUiSensorCandidate& candidate);

// Kandidat besteht die kanonische Datensatzvalidierung.
[[nodiscard]] bool sensorCandidateValid(
    const FermentationUiSensorCandidate& candidate);

// Eine Busbeobachtung (letzte Enumeration), Wertuebergabe ohne Heap.
struct FermentationUiSensorBusView {
    // false: noch keine Enumeration geliefert (z. B. Sampler nicht gestartet).
    bool reported{false};
    device_platform::Ds18b20DriverResult presence{
        device_platform::Ds18b20DriverResult::Other};
    device_platform::Ds18b20DriverResult enumerationResult{
        device_platform::Ds18b20DriverResult::Other};
    std::array<device_platform::OneWireRom, kFermentationUiSensorBusRomCapacity>
        roms{};
    std::uint8_t count{0U};
    bool overflow{false};
    bool bindingConflict{false};
};

[[nodiscard]] bool operator==(
    const FermentationUiSensorBusView& left,
    const FermentationUiSensorBusView& right) noexcept;

// Schreibfreies UI-Quellobjekt der Sensorverwaltung. Es traegt weder einen
// simulierten Wert noch eine Qualifikation; "gespeichert" ist keine Aussage
// ueber eine Wirkung auf die laufende Messung.
struct FermentationUiSensorSource {
    // Die Konfiguration war lesbar (Runtime-Lease erteilt).
    bool configurationReadable{false};
    std::optional<ServiceConfigurationRevision> revision;
    bool recordPresent{false};
    // Datensatz besteht validateSensorCommissioning.
    bool recordValid{false};
    // Produktfuehler passen in die feste Kapazitaet.
    bool recordFits{true};
    FermentationUiSensorCandidate stored;
    // Bindung des Samplers (beim Boot gesetzt) war gueltig.
    bool bindingValid{false};
    // Bus der festen ROMs (Schrankluft, Kuehlkoerper) und Einzelbus (Produkt).
    FermentationUiSensorBusView expectedRomBus;
    FermentationUiSensorBusView singleDeviceBus;
    std::optional<device_platform::OneWireRom> singleDeviceLastSeen;
    // Sitzungskennung der lokalen Service-Lease (monoton, nie wiederverwendet).
    std::uint64_t sessionId{0U};
    // Kompositionsmerkmal: im Geraetepfad false (nur lesend).
    bool writeAuthorized{false};
    // Aktiver Programm-/Manuallauf sperrt die Bearbeitung.
    bool runBlocksEdit{false};
};

[[nodiscard]] bool operator==(const FermentationUiSensorSource& left,
                              const FermentationUiSensorSource& right) noexcept;

// ---- Eintraege der Sensorseite --------------------------------------------

enum class FermentationUiSensorEntryKind : std::uint8_t {
    ChamberAir,
    Heatsink,
    Product,
    // Uebersicht des Produktbusses; bietet das Hinzufuegen einer registrierten
    // Produktidentitaet (E3-Erweitert), solange ein Datensatz vorliegt und
    // Kapazitaet frei ist. Sie ist immer vorhanden, damit die verwendete
    // Produktidentitaet auch ohne Datensatz oder bei voller Registrierung
    // sichtbar bleibt.
    AddProduct,
    // Erkanntes, keiner Rolle zugeordnetes ROM (`productIndex` = Position in
    // der Liste der nicht zugeordneten ROMs). Nur lesend.
    Detected,
};

struct FermentationUiSensorEntryRef {
    FermentationUiSensorEntryKind kind{
        FermentationUiSensorEntryKind::ChamberAir};
    std::uint8_t productIndex{0U};
    // A product probe that is being added in the open candidate (not stored
    // yet): its ROM is chosen, an existing one only gets an offset or is
    // removed.
    bool added{false};
    // First assignment of the two fixed roles (no valid record is stored): the
    // edit page carries both roles, one ROM row each, like the bring-up bind;
    // offsets start at 0 and are edited after the first commit.
    bool bind{false};
};

[[nodiscard]] bool operator==(
    const FermentationUiSensorEntryRef& left,
    const FermentationUiSensorEntryRef& right) noexcept;

// Erkanntes, keiner gespeicherten Rolle zugeordnetes ROM.
struct FermentationUiSensorUnassigned {
    device_platform::OneWireRom rom{0U};
    // true: am Einzelbus (Produkt), false: am Bus der festen ROMs.
    bool productBus{false};
};
[[nodiscard]] std::size_t sensorUnassignedCount(
    const FermentationUiSensorSource& source) noexcept;
[[nodiscard]] FermentationUiSensorUnassigned sensorUnassignedAt(
    const FermentationUiSensorSource& source, std::size_t index) noexcept;

// Die letzte Enumeration des Busses liegt vor und ist eine echte Beobachtung
// (nicht der Anfangszustand des Samplers vor dem ersten Zyklus: Presence und
// Enumeration `Other` ohne ROM sind kein festgestellter Busfehler).
[[nodiscard]] bool sensorBusObserved(
    const FermentationUiSensorBusView& bus) noexcept;
// Die Enumeration ist als Auswahl-/Registrierungsgrundlage verlaesslich:
// beobachtet, Presence und Enumeration Ok, kein Overflow; am Einzelbus
// zusaetzlich hoechstens ein Teilnehmer (mehrere Geraete sind dort ein
// Fehlanschluss, der Sampler liefert dann nie eine Probe).
[[nodiscard]] bool sensorBusReliable(const FermentationUiSensorBusView& bus,
                                     bool singleDevice) noexcept;

// Reihenfolge: Schrankluft, Kuehlkoerper, Produktfuehler, Produktbus
// (Hinzufuegen), nicht zugeordnete erkannte ROMs.
[[nodiscard]] std::size_t sensorEntryCount(
    const FermentationUiSensorSource& source) noexcept;
// Das Hinzufuegen ist moeglich (Datensatz gueltig, Kapazitaet frei).
[[nodiscard]] bool sensorCanAddProduct(
    const FermentationUiSensorSource& source) noexcept;
// Der Eintrag kann bearbeitet werden (sonst nur lesend).
[[nodiscard]] bool sensorEntryEditable(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorEntryRef& ref) noexcept;
[[nodiscard]] FermentationUiSensorEntryRef sensorEntryAt(
    const FermentationUiSensorSource& source, std::size_t index) noexcept;

// Zuordnungszustand (gespeicherte Ebene), unabhaengig von Bus und Nutzung.
enum class FermentationUiSensorConfig : std::uint8_t {
    // Konfiguration nicht lesbar.
    Unreadable,
    // Gespeicherter Datensatz ungueltig oder ueber der Kapazitaet.
    RecordInvalid,
    // Keine Zuordnung gespeichert.
    NotConfigured,
    Assigned,
};

// Busbeobachtung (Enumerationsebene), unabhaengig von Zuordnung und Nutzung.
enum class FermentationUiSensorState : std::uint8_t {
    // Keine Enumeration geliefert oder noch keine echte Beobachtung (Sampler
    // vor dem ersten Zyklus): kein festgestellter Busfehler.
    EnumerationUnavailable,
    // Bus nicht erreichbar (kein Presence/Timeout/Fehler).
    BusUnreachable,
    // Einzelbus ohne Teilnehmer: kein Fehler (Produktfuehler nicht
    // angeschlossen).
    NotConnected,
    // Mehr als vier Teilnehmer, unbekanntes zusaetzliches ROM am Bus der
    // festen ROMs oder mehr als ein Teilnehmer am Einzelbus.
    ConflictOrOverflow,
    // Zugeordnet, ROM aber nicht in der letzten Enumeration.
    RomNotDetected,
    // Zugeordnet und in der letzten Enumeration vorhanden.
    Detected,
    // Bus verlaesslich beobachtet, aber keine Zuordnung zum Vergleichen.
    Observed,
};

// Verhaeltnis der tatsaechlich verwendeten Identitaet zur gespeicherten.
enum class FermentationUiSensorUsed : std::uint8_t {
    // Keine verwendete Identitaet bekannt (nie eine akzeptierte Probe).
    Unknown,
    Matches,
    // Weicht ab: gespeichert wirkt erst nach einem Neustart; die Qualitaet der
    // verwendeten Identitaet wird dieser Zeile nicht zugeschrieben.
    Differs,
};

struct FermentationUiSensorEntryView {
    FermentationUiSensorEntryRef ref;
    FermentationUiSensorConfig config{FermentationUiSensorConfig::Unreadable};
    FermentationUiSensorState state{
        FermentationUiSensorState::EnumerationUnavailable};
    bool storedPresent{false};
    FermentationUiSensorEntry stored;
    FermentationUiSensorUsed used{FermentationUiSensorUsed::Unknown};
    // Immer gesetzt, wenn die Rolle eine verwendete Identitaet hat (auch ohne
    // Datensatz oder bei voller Registrierung); bei `Matches` gehoert die
    // Qualitaet der Rolle zu diesem Eintrag.
    std::optional<device_platform::OneWireRom> usedRom;
    // Nicht zugeordnete erkannte ROMs (nur Produktbus-Uebersicht).
    std::uint8_t unassignedDetected{0U};
    // Nicht zugeordnetes erkanntes ROM (nur `Detected`).
    FermentationUiSensorUnassigned unassigned;
};

// Rein: Zustand eines Eintrags aus Konfigurationsstand, Busbeobachtung und
// verwendeter Identitaet. `usedRom` ist die Identitaet, mit der die Pipeline
// der Rolle arbeitet (SensorQualitySnapshot::identity), nie eine andere.
[[nodiscard]] FermentationUiSensorEntryView classifySensorEntry(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorEntryRef& ref,
    std::optional<device_platform::OneWireRom> usedRom) noexcept;

// Erkannte ROMs, aus denen fuer den Eintrag gewaehlt werden kann: Bus der
// Rolle, ohne ROMs, die der Kandidat bereits einer anderen Rolle zuordnet.
// Das aktuell zugeordnete ROM des Eintrags bleibt waehlbar.
struct FermentationUiSensorRomChoices {
    std::array<device_platform::OneWireRom, kFermentationUiSensorBusRomCapacity>
        roms{};
    std::uint8_t count{0U};
};
[[nodiscard]] FermentationUiSensorRomChoices sensorRomChoices(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorCandidate& candidate,
    const FermentationUiSensorEntryRef& ref) noexcept;

// ---- Kandidatenbearbeitung (rein) -----------------------------------------

// Zeilen der Bearbeitungsseite: feste Rollen und neuer Produktfuehler = ROM +
// Offset; bestehender Produktfuehler = Offset + Entfernen.
[[nodiscard]] std::size_t sensorEditRowCount(
    const FermentationUiSensorEntryRef& ref) noexcept;

// Reihenfolge der Zeilen.
enum class FermentationUiSensorEditRow : std::uint8_t {
    Rom,
    Offset,
    Remove,
};
[[nodiscard]] FermentationUiSensorEditRow sensorEditRowAt(
    const FermentationUiSensorEntryRef& ref, std::size_t row) noexcept;
// Eintrag, auf den sich die Zeile bezieht: der bearbeitete Eintrag, bei der
// Erstzuordnung (`bind`) Zeile 0 = Schrankluft, Zeile 1 = Kuehlkoerper.
[[nodiscard]] FermentationUiSensorEntryRef sensorEditRowTarget(
    const FermentationUiSensorEntryRef& ref, std::size_t row) noexcept;

// Eintragszeiger im Kandidaten (nullptr, wenn der Eintrag fehlt).
[[nodiscard]] FermentationUiSensorEntry* sensorCandidateEntry(
    FermentationUiSensorCandidate& candidate,
    const FermentationUiSensorEntryRef& ref) noexcept;
[[nodiscard]] const FermentationUiSensorEntry* sensorCandidateEntry(
    const FermentationUiSensorCandidate& candidate,
    const FermentationUiSensorEntryRef& ref) noexcept;

// Oeffnet einen Kandidaten fuer den Eintrag. Fuer AddProduct wird ein neuer
// Produktfuehler (ROM 0, Offset 0) angehaengt und `ref` auf ihn gerichtet.
// false: Eintrag nicht bearbeitbar (kein Datensatz, Kapazitaet voll, ...).
[[nodiscard]] bool beginSensorCandidate(
    const FermentationUiSensorSource& source, FermentationUiSensorEntryRef& ref,
    FermentationUiSensorCandidate& candidate) noexcept;

// Setzt das ROM. Offsetsemantik: der Offset gehoert zur ROM-Identitaet; ein
// anderes ROM als das gespeicherte beginnt mit Offset 0 (kein Uebertrag auf
// eine andere Identitaet), das gespeicherte ROM behaelt seinen Offset.
[[nodiscard]] bool setSensorCandidateRom(
    const FermentationUiSensorSource& source,
    const FermentationUiSensorEntryRef& ref,
    FermentationUiSensorCandidate& candidate,
    device_platform::OneWireRom rom) noexcept;
[[nodiscard]] bool setSensorCandidateOffset(
    const FermentationUiSensorEntryRef& ref,
    FermentationUiSensorCandidate& candidate, double offsetCelsius) noexcept;
// Entfernt einen bestehenden Produktfuehler aus dem Kandidaten.
[[nodiscard]] bool removeSensorCandidateProduct(
    const FermentationUiSensorEntryRef& ref,
    FermentationUiSensorCandidate& candidate) noexcept;

// Alt -> neu der Vorschau: eine Zeile je geaendertem Eintrag.
enum class FermentationUiSensorChangeKind : std::uint8_t {
    RomChanged,
    OffsetChanged,
    ProductAdded,
    ProductRemoved,
};
struct FermentationUiSensorChange {
    FermentationUiSensorEntryRef ref;
    FermentationUiSensorChangeKind kind{
        FermentationUiSensorChangeKind::OffsetChanged};
    FermentationUiSensorEntry before;
    FermentationUiSensorEntry after;
};
// Der Satz haelt nur so viele Aenderungen, wie die Vorschau vollstaendig zeigt
// (drei Zeilen) plus eine zum Erkennen einer Ueberschreitung; mehr Aenderungen
// werden nie zur Bestaetigung angeboten (die Application lehnt mehr als eine
// ab, die Erstzuordnung hat zwei). Haelt den Stack der Touch-/Commitpfade
// klein.
inline constexpr std::size_t kFermentationUiSensorMaxChanges = 4U;
struct FermentationUiSensorChangeSet {
    std::array<FermentationUiSensorChange, kFermentationUiSensorMaxChanges>
        changes{};
    std::uint8_t count{0U};
};
[[nodiscard]] FermentationUiSensorChangeSet diffSensorCandidate(
    const FermentationUiSensorCandidate& stored,
    const FermentationUiSensorCandidate& candidate) noexcept;

// Zulaessiges Aenderungsdelta gegen den gespeicherten Datensatz (Plan Rev. 2,
// durchgesetzt in der Application unter dem Serializer, nicht nur in der UI):
//  - ohne Datensatz: nur die Erstzuordnung beider fester Rollen, keine
//    Produktfuehler;
//  - mit gueltigem Datensatz: hoechstens ein Eintrag aendert sich (ROM einer
//    festen Rolle, Offset, Produktfuehler hinzufuegen oder entfernen), alle
//    anderen bleiben unveraendert (auch ohne aktuelle Anwesenheit am Bus);
//  - ein neu zugeordnetes ROM muss am passenden Bus verlaesslich beobachtet
//    sein (feste Rollen: Bus der festen ROMs, Produkt: Einzelbus);
//  - ein neues ROM traegt Offset 0, ausser der Offset wurde ausdruecklich
//    bearbeitet (kein stiller Uebertrag eines Altwerts);
//  - ein ungueltiger gespeicherter Datensatz wird nicht ueberschrieben.
enum class FermentationUiSensorDeltaVerdict : std::uint8_t {
    Allowed,
    // Ein neu zugeordnetes ROM ist am passenden Bus nicht verlaesslich
    // beobachtet.
    NotObserved,
    // Das Delta liegt ausserhalb des erlaubten Umfangs.
    NotAllowed,
};
[[nodiscard]] FermentationUiSensorDeltaVerdict verifySensorDelta(
    const FermentationUiSensorSource& current,
    const FermentationUiSensorCandidate& candidate) noexcept;

}  // namespace fermentation
