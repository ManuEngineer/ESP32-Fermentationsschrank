# Issue #28 (mit #34) – Plan: lokale Sensor-/Serviceintegration

**Status: Plan Rev. 1 – wartet auf Planreview und Ownerfreigabe der exakten Plan-SHA. Keine Implementierung vor der Freigabe. Keine Geräte-/Flash-Aktion.**
Basis: `main` `43da45a966a704692553656a153ed5ad7ad5dbf4` (nach PR #238). Branch `agent/issue-28-local-sensor-service-integration`, ein Draft-PR (Planung, Umsetzung und Statusnachführung im selben PR).
Auftrag: `Auftrag_R1_Lokale_Sensor_Serviceintegration.md`. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`, `TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK` unverändert.

## 1. Ziel, Nutzen, Nicht-Ziele

**Ziel.** Die in ServiceConfiguration Schema 3 vorhandenen Sensordaten (ROM, Rolle, Offset; [SENSOR_TUNING_COMMISSIONING „Kalibrierung“](../SENSOR_TUNING_COMMISSIONING.md)) werden auf der realen lokalen Touchoberfläche sichtbar und im Native-/Simulationspfad PIN-geschützt bearbeitbar. Der Schreibpfad existiert bisher nur im Bring-up (UART, [issue_30_sensor_commissioning_harness](../../main/issue_30_sensor_commissioning_harness.cpp)); die Anwendungsschicht bietet ihn bereits (`FermentationApplication::sensorCommissioning()` / `applySensorCommissioning()`, Validierung, Lauf-Sperre, Revisionskonflikt). Es fehlt allein die Bedienintegration.

**Nicht-Ziele.** Web-Service-Oberfläche, Export/Journal, Kalibrierautomatik, neue Hardware-Testfunktion, allgemeiner R2-Service-/Mock-Aktor-Assistent, Änderung an #35-Schutzwerten, I3/I5, neues Schema oder Persistenz für ROM/Rolle/Offset, Referenzmessgerät/Referenztemperatur/Datum/Bedienquelle (bleiben #34), neue PIN-Implementierung, Änderung des Bring-up-UART-Pfads, Änderung an Admission, Qualität, Schutz oder Aktorfreigabe, jede Geräteaktion, jeder Flash, jede Zielimagebindung.

## 2. Verifizierte Ausgangslage (Repository `43da45a`)

| Befund | Beleg |
|---|---|
| Datenmodell und Validierung vorhanden | `sensor_commissioning.{hpp,cpp}`: `SensorCommissioningRecord` (Schrankluft, Kühlkörper, ≤ 4 Produktfühler; `validateSensorCommissioning`), Offsetgrenze `sensor_limits::kMaxAbsoluteOffsetCelsius` (`sensor_offset.hpp`) |
| Anwendungsschreibpfad vorhanden, aber ohne Lease-/Zustandsprüfung | `FermentationApplication::applySensorCommissioning(record, expectedRevision)`: verweigert bei aktivem Programm-/Manuallauf, ungültigem Datensatz, fehlender oder veralteter Revision; schreibt über `commitConfigurationChange` (echter ConfigurationService) in **einem** Schritt (kein Preview-Handle) mit fest verdrahtetem Ursprung `ChangeOriginKind::InternalSystem`. Er prüft **weder** Service-Lease **noch** Recovery-/Fault-/ServiceRequired-Zustand. |
| Vorhandenes Zulassungsprädikat | `localServiceAvailableUnlocked()` (Application): Lifecycle `Ready`, Prozess `Standby`, kein offener Recovery-Eintrag, kein Fallback-Recovery-Pending, gültige Storage-Epoche **und** aktive Lease (`ServiceSessionLease`); wird von `ServiceAvailabilityView` und dem PIN-geschützten Werksreset verwendet |
| Einziger Verbraucher bisher | `main/issue_30_sensor_commissioning_harness.cpp` (Bring-up-only); `app_main.cpp` liest den Datensatz nur zum Boot-Binden des Samplers |
| Bindung wirkt nur beim Boot; Offset hat heute keinen Produktivverbraucher | `Ds18b20SamplingEngine::setBinding` wird beim Start über `toChannelBindings` gesetzt (`app_main.cpp`); eine gespeicherte ROM-Änderung wirkt erst nach Neustart. `SensorCommissioningRecord::calibrationFor` hat ausserhalb von Tests **keinen** Verbraucher: der gespeicherte Offset wird im Produktivpfad derzeit nirgends angewendet (Anbindung folgt mit der Regelungskomposition #35). **Die UI weist beides getrennt aus („ROM: wirkt nach Neustart“, „Offset: gespeichert, noch nicht angewendet“); kein Live-Rebinding, keine Anwendung des Offsets in diesem PR.** |
| Lokale Navigation und PIN-Lease vorhanden | `FermentationTouchWorkspace`: Seiten `Diagnostics` (D1, nur lesend, 9 feste Zeilen + Fehlerzeilen), `Service`, `Pin`, `ValueEdit` (Keypad), `Settings`; `ServicePinCommit`/`ServiceSignOut`; `snapshot.service.available`/`unavailableReason`; Service-Seite hat heute drei belegte Slots (Anmelden/Abmelden, Werksreset/Status, Slot-Recovery) |
| Sensor-/Qualitätsstatus vorhanden | D1-Diagnose zeigt Rolle/Qualität/Alter und Roh-/korrigiert/gefiltert je Rolle (`FermentationUiSnapshot`, `SensorQualitySnapshot`) |
| Erkannte ROMs nicht im Anwendungspfad | `Ds18b20SamplingEngine::report()` (Enumeration je Bus, ≤ `kMaxOneWireDevicesPerBus` = 4) ist nur im ESP-IDF-Sampler und im Bring-up-Harness erreichbar; die Anwendung hat keine Sicht darauf |
| Fachvorgabe | [DIAGNOSTICS_AND_MAINTENANCE](../DIAGNOSTICS_AND_MAINTENANCE.md): Sensorrolle/Offset ändern im Lauf **gesperrt**; Sperrgrund wird genannt; fehlende, nicht benötigte Produktfühler sind „nicht angeschlossen“, kein Fehler |
| Verbraucher geprüft, keine Duplikation | Keine zweite Konsumstelle von `sensorCommissioning` ausser Bring-up, Konfigurationscodec und Tests; D1 zeigt keine ROM-/Offset-Konfiguration |

## 3. Ownerentscheidungen (mit Planfreigabe zu treffen)

- **E1 – Aufnahme in R1.** Der bisherige R1/R2-Zuschnitt von #28 ([Issue-Body „Aktueller R1/R2-Scope“](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/28)) ordnet geführte Service-UI als `R2_KANDIDAT` ein. Die Aufnahme **nur dieser Sensorverwaltung** (Anzeige und Bearbeitung vorhandener Daten) in R1 ist ein konkreter Zusatznutzen. Der allgemeine R2-Assistent bleibt vorgemerkt. *Empfehlung: ja, eng begrenzt.* Ohne ausdrückliches „ja“ wird nichts umgesetzt.
- **E2 – Schreibberechtigung auf dem Gerät.** *Empfehlung A:* Die Bearbeitung ist ein Kompositionsmerkmal `sensorCommissioningWriteAuthorized`; im Gerätepfad (`src/main.cpp`/`main/app_main.cpp`) ist es `false` mit sichtbarem Sperrgrund „Sensorschreiben nicht freigegeben“; im Native-/Simulationspfad `true`. Der Gerätepfad bleibt lesend; die spätere Freigabe ist eine eigene Ownerentscheidung und kein Teil dieses PR. *Alternative B:* auf dem Gerät freigeben (PIN-Lease + vorhandene Lauf-Sperre). B widerspricht dem Auftrag („keine neue produktive Schreibberechtigung“) und wird nicht vorgeschlagen.
- **E3 – Bearbeitungsumfang.** *Empfehlung:* (a) feste Rollen Schrankluft/Kühlkörper: ROM-Zuordnung aus den **erkannten** ROMs wählen (kein Eintippen von 64-Bit-Adressen) und Offset ändern; (b) bereits konfigurierte Produktfühler: nur Offset ändern. **Nicht** in diesem PR: Produktfühler hinzufügen/entfernen, Datensatz löschen (`Clear` bleibt Bring-up).

## 4. Zielbild (KISS, keine neue Architektur)

**Sicht (lesend, immer).** Eine Sensorseite im Service-Bereich (Platzierung innerhalb der vorhandenen Slot-Geometrie, siehe R-2; keine neue Navigationsarchitektur) zeigt je Rolle eine Zeile über den vorhandenen Pager:

- konfigurierte Identität (ROM gekürzt), Rolle, gespeicherter Offset;
- Zustand deutlich unterschieden: *nicht konfiguriert* · *konfiguriert, ROM nicht erkannt* · *erkannt, Qualität gültig/veraltet/ausgefallen* (vorhandene Qualität/Alter aus D1 wiederverwendet, keine zweite Diagnose) · *unzugeordnet erkanntes ROM* · *Datensatz ungültig/nicht lesbar*;
- keine simulierten Werte als real; fehlende Proben bleiben fehlend;
- Hinweise: „Änderung wirkt nach Neustart“, „nicht qualifiziert“, Sperrgrund (Lauf, Lease fehlt, Schreiben nicht freigegeben).

**Bearbeitung (nur Service-Lease, Standby, `writeAuthorized`).** Zustandsfolge im Workspace: *Kandidat öffnen → ROM wählen (feste Rollen) und/oder Offset über die vorhandene `ValueEdit`-Seite → Vorschau (alt → neu, Hinweise) → Bestätigen oder Abbruch → Ergebnisrückmeldung*. Abbruch verwirft den Kandidaten ohne Konfigurationszugriff.

**Wo die Prüfung liegt (sicherheitsrelevant).** Die Sperre wird **zur Ausführung in der Anwendung** erzwungen, nicht nur durch Slot-Freigabe im Workspace (eine Lease kann zwischen Öffnen und Bestätigen ablaufen). Die Anwendung erhält eine neue, kleine Eintrittsmethode `applyLocalSensorCommissioning(record, expectedRevision)` für den lokalen Touchpfad, die unter dem `applicationCallSerializer_` (1) `localServiceAvailableUnlocked()` (Lease, Standby, kein Recovery/Fallback-Pending, Ready), (2) das Kompositionsmerkmal `sensorCommissioningWriteAuthorized` prüft und danach die bestehende Logik von `applySensorCommissioning` (Lauf-Sperre, Validierung, Revision) wiederverwendet; Ablehnung vor jedem Konfigurationszugriff mit eigenem Status (`ServiceLocked`, `WriteNotAuthorized`). Die bestehende Methode bleibt für den Bring-up unverändert; die gemeinsame Commit-Logik wird in eine private Hilfsfunktion gezogen (kein Duplikat). Der Ursprung wird als Parameter geführt (lokaler Service statt hartcodiertem `InternalSystem`); die Prüfung gegen den Ursprungsvertrag der Konfigurationshistorie ist Teil von C2, eine Erweiterung des Ursprungsenums (falls `InternalSystem` der einzig zulässige Wert ist) ist eine materielle Abweichung (Stopp).

**Dispatch.** Der Workspace ruft die Anwendung nicht direkt: neuer typisierter Befehl `FermentationUiApplySensorCommissioningCommand` (Kandidat als fester Kapazitätstyp + erwartete Service-Revision) in der geschlossenen `FermentationUiCommand`-Variante, Behandlung in `FermentationUiCommandBridge`, Rückmeldung über `noteSensorCommissioningOutcome(...)` im Workspace (Muster `noteServicePinOutcome`), Ergebnistexte DE/EN/ES.

**Vorschau.** `applySensorCommissioning` ist der vorhandene Einschritt-Schreibpfad für ServiceConfiguration (wie `applyUserSettings`/`applyActuatorPlannerParameters`); der Preview-Handle-Zweig (`FermentationUiConfigurationCommitCommand`) gehört zum Programm-/Benutzerkonfigurationspfad. Die „Vorschau“ ist deshalb eine reine UI-Gegenüberstellung alt→neu auf Basis der bereits gelesenen Revision plus der Validierung `validateSensorCommissioning`; sie ist kein zweiter Preview-Mechanismus. Revisionskonflikt → Ergebnis „Konfiguration geändert“.

**Eingänge.** Genau ein neues schmales, schreibfreies UI-Quellobjekt `FermentationUiSensorSource` (Konfigurationsstand + Revision, erkannte ROMs je Bus als feste Arrays ≤ 4, `writeAuthorized`), befüllt vom Application-Layer; die Kompositionswurzel reicht die erkannten ROMs aus `Ds18b20SamplingEngine::report()` an die Anwendung weiter (Setter analog zu den bestehenden Quellen; kein Zugriff der Anwendung auf ESP-IDF). Kein neuer Port in `device_platform`, solange eine reine Wertübergabe genügt (Prüfpunkt in C1).

## 5. Umsetzungsschnitte (ein PR; eine Freigabe deckt alle Schnitte, Stopp bei materieller Abweichung)

- **C1 – lesende Sensorseite.** `FermentationUiSensorSource` und Projektion, Seite/Zeilen/Slots im Workspace, Texte DE/EN/ES in `fermentation_ui_text`, ROM-Eingang an der Anwendung. Tests: Zustandsmatrix der Zeilen (alle Zustände aus §4, ohne Konfiguration, ungültiger Datensatz, Produktfühler fehlt), Sperrgrundanzeige, Sprachen, keine neuen Allokationen im Steady State.
- **C2 – Bearbeitungsablauf.** Kandidat (fester Kapazitätstyp statt `std::vector`, siehe R-1), ROM-Wahl, Offset über `ValueEdit`, Vorschau, Abbruch, neuer Befehl + Bridge + `applyLocalSensorCommissioning` (Lease-/Zustands-/`writeAuthorized`-Prüfung in der Anwendung, Ursprungsparameter), Ergebnistexte. Tests mit **echtem** ConfigurationService und simuliertem Persistenzbackend: zulässiger synthetischer Kandidat → Commit → Neu-Laden (neuer Service auf demselben Backend) → Anzeige gleich; ungültig/inkonsistent (doppelte ROM, ROM 0, Offset ausserhalb Grenze, ungültiger ROM-CRC) abgelehnt ohne Änderung; Abbruch ohne Änderung (Revision unverändert); Revisionskonflikt; aktiver Lauf, offene Recovery, Fault/ServiceRequired gesperrt (je ein Test gegen `localServiceAvailableUnlocked()`); Lease zwischen Öffnen und Bestätigen abgelaufen → Ablehnung ohne Konfigurationsänderung; `writeAuthorized=false` (Gerätepfad) bleibt lesend, kein Commit möglich, auch bei direktem Befehl am Workspace vorbei.
- **C3 – Komposition, Nachweise, Status.** Kompositionsmerkmal `writeAuthorized`: Gerätekomposition (`main/app_main.cpp`, Release und Bring-up) `false`; `true` nur in den Native-Testfixtures (Testcode der Suiten aus C2; ausgeliefert wird nichts mit aktivem Schreiben, Abnahmekriterium 2 wird durch diese Tests erfüllt); Einspeisung der erkannten ROMs; Architektur-Guard und Regressionstests (`test_local_touch_ui`, `test_fermentation_ui_*`, `test_sensor_commissioning`, `test_configuration_service`, `test_ui_steady_state_allocations`, Architekturcheck); Build beider ESP-IDF-Profile und Ressourcenvergleich gegen `main` `43da45a` (Flash/IRAM/DRAM, Stack, Allokationen); Statusnachführung (ROADMAP, [SPECIFICATION_REVIEW](../SPECIFICATION_REVIEW.md) R1/R2-Zuschnitt nur bei E1 = ja, SENSOR_TUNING_COMMISSIONING „Umsetzungsstand“, LOCAL_UI_SETTINGS_SERVICE, Issue #28/#34-Wortlaut) und ein kurzer Evidence-Abschnitt. Kein `pre-ready`-Lauf ohne ausdrückliche Ownerautorisierung.

## 6. Sicherheits- und Grenzbetrachtung (nur soweit betroffen)

- Es wird kein Produktivwert gesetzt und aus einem Software-Commit keine Sensorqualifikation abgeleitet; die Seite sagt dies ausdrücklich („nicht qualifiziert“, Qualifikation durch #34).
- Keine Änderung an Admission, Qualitätspipeline, Schutz, Planner, Aktoren, Recovery, Run-Persistenz; die bestehende Lauf-/Recovery-Sperre in `applySensorCommissioning` wird nicht umgangen; die UI sperrt zusätzlich vor dem Kandidaten und nennt den Grund.
- Fehlerzustände fail-closed: Konfiguration nicht lesbar → Seite nur Anzeige „nicht verfügbar“, kein Bearbeiten.
- Schreibberechtigung nur über die bestehende PIN-Lease und `localServiceAvailableUnlocked()`, erzwungen in der Anwendung zum Ausführungszeitpunkt; keine neue PIN-Logik, kein neues Geheimnis in der UI. Das Kompositionsmerkmal `writeAuthorized` ist kein Sicherheitsfreigabeersatz, sondern nur ein Sperrriegel: ohne Owner-Freigabe bleibt es auf dem Gerät `false`.
- Gerätepfad: kein Flash, kein Gerätelauf, keine Hardwareprüfanleitung. Realer Gerätenachweis der Seite und jede reale Kalibrier-/Messung bleiben getrennt offen (#34, Fachperson).

## 7. Risiken

- **R-1 Heap/Steady-State.** `SensorCommissioningRecord::productProbes` ist ein `std::vector`; ein Kandidat im Workspace darf im Betrieb nicht allokieren (`test_ui_steady_state_allocations`). Gegenmassnahme: fester Kapazitätstyp (≤ 4) im Workspace, Umwandlung erst im Commit-Pfad der Anwendung. Zeigt der Nachweis ein Budgetproblem, Stopp und Rückfrage.
- **R-2 Slot-Platzierung.** Die Service-Seite hat drei belegte Slots. Die Platzierung (Zeile im Settings-/Service-Pager oder Zugang über die Diagnose) wird in C1 innerhalb der vorhandenen Geometrie gewählt und im PR begründet; erzwingt sie eine Änderung der Slot-Architektur, ist das eine materielle Abweichung (Stopp, Planrevision).
- **R-3 Ressourcen/DRAM.** Die UI-Textkataloge und der Workspace wachsen. Gegenmassnahme: Ressourcenvergleich in C3; Überschreitung eines vorhandenen Budgets ist Blocker.
- **R-5 Offset ohne Verbraucher.** Der Offset ist heute nur gespeichert und nicht angewendet (§2). Die Seite darf ihn nicht als wirksame Korrektur darstellen; ein Hinweistext ist Abnahmekriterium von C1.
- **R-4 Erkannte ROMs.** Die Einspeisung aus dem Sampler berührt die Kompositionswurzel; sie bleibt wertübergebend, thread-sicher über den vorhandenen `report()`-Snapshot. Falls dafür ein neuer Port nötig wäre (ADR-013), Stopp und Rückfrage statt stiller Erweiterung.

## 8. Dokumentationswirkung und Gates

Statusnachführung in C3 (§5). Unverändert: alle Gate-Status, Schutzanforderungen, Parameter, Schema. #34 behält reale Kalibrier-/Messnachweise; es werden keine Metadatenfelder vorsorglich aufgenommen. C1 (#32) bleibt kritischer Pfad und unabhängig; dieser PR erzeugt keine C1-Voraussetzung und rechnet #230 nicht an. Nach Umsetzung: Builder-Self-Check, dann Halt für unabhängigen Review; Pre-Ready, „Ready“ und Merge nur durch den Owner.

## 9. Kontextnachweis

`CONTEXT_BASELINE_SHA=43da45a966a704692553656a153ed5ad7ad5dbf4` · `CONTEXT_PLAN_SHA=NONE_PENDING_OWNER_APPROVAL` · Quellen: Auftrag, Issue #28 (Body), ROADMAP, SENSOR_TUNING_COMMISSIONING, DIAGNOSTICS_AND_MAINTENANCE, CONFIGURATION_PERSISTENCE, Code unter `lib/fermentation_app/src/` (`sensor_commissioning`, `fermentation_application`, `fermentation_touch_workspace`), `lib/device_platform/src/ds18b20_*`, `main/app_main.cpp`.

```text
PLAN_REV1=PENDING_OWNER_APPROVAL   E1/E2/E3=OPEN   IMPLEMENTATION=NOT_STARTED
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   FLASH=NO   DEVICE_ACTION=NONE
```
