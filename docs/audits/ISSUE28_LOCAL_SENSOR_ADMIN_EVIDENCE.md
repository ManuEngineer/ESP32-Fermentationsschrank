# Issue #28 (mit #34) / PR #239 – lokale Sensorverwaltung: Umsetzungs- und Builder-Nachweis

Plan: [issue-28-local-sensor-service-integration-plan.md](../tasks/issue-28-local-sensor-service-integration-plan.md) Rev. 2 (vom Owner freigegeben auf `92f28d1455ce084114b94c84ac5d537cfc09a977`; E1=YES, E2=A, E3=ERWEITERT).
Alle Aussagen sind **Builder-Nachweise** (lokal, nicht unabhängig verifiziert). Kein Flash, kein Gerätezugriff, keine Messung, keine Parameter- oder Gateänderung, keine Zielimagebindung. Der Schreibpfad ist ausschließlich in Native-/Simulationstests mit synthetischen Daten ausgeführt worden.

```text
IMPLEMENTATION=C1-C3_DONE   INDEPENDENT_REVIEW=NOT_RUN   PRE_READY_LOCAL_GATES=NOT_RUN   GITHUB_CI=NOT_RUN
SENSOR_WRITE_ON_DEVICE=NOT_RELEASED (sensorCommissioningWriteAuthorized=false)   SENSOR_QUALIFICATION=NONE   OFFSET_APPLIED_TO_MEASUREMENT=NOT_PROVEN
FLASH=NO   HARDWARE_SMOKE=NOT_RUN   DEVICE_ACTION=NONE
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Stände, Werkzeuge, Verfahren

| Gegenstand | Befund |
|---|---|
| Baseline | `main` `43da45a966a704692553656a153ed5ad7ad5dbf4`, sauberer eigener Worktree |
| Quellstand | `2705476…` (Code und Tests); spätere Commits dieses PR ändern nur Dokumentation (Prüfung in §8) |
| ESP-IDF | `v6.1.1`; Build je Stand mit `scripts/build_esp_idf_profiles.py --require-clean-source-tree all` (beide Profile, Herkunfts-/Versions-/Profilprüfung); Arbeitsbaum je Stand unverändert (0 geänderte Dateien) |
| Ergebnis beider Builds | `PASS: angeforderte ESP-IDF-Profile wurden gebaut und validiert.`; Compilerwarnungen (`warning:` im Buildlog): Baseline 0, Quellstand 0 |
| Native Tests | vollständiger Lauf `pio test -e native` auf dem Quellstand: **2068 Testfälle, 2068 bestanden** (Zwischenstand `c13d921`: 2065; die Korrektur `2705476` fügt die Erstzuordnung auf leerem Store, deren Modelltest und den Steady-State-Test der Sensorseiten hinzu) |
| Builder-Self-Check | `scripts/run_pre_ready_gates.sh self-check`: `CLANG_FORMAT=PASS`, `CLANG_TIDY=PASS`, `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` (Base-Referenz `origin/main` = Baseline) |
| Weitere Prüfungen | `check_architecture_boundaries.py` PASS (ADR-013), `check_secrets.py` PASS, Board-Profil-SSOT PASS |
| LVGL-Host-Replay | `docs/audits/issue222/replay-host-lvgl.py` mit LVGL 9.6.0 (Host-Build): `PASS: 168 Tastenbeschriftungen (56 Schlüssel × 3 Sprachen)` (neu: Slotlabel `preview`), `PASS: 2121 feste Texte, 27 dynamische Felder (1749 Werte im ungünstigsten Fall …), 771 als FittedText`, alle S8a-Prüfungen PASS, 0 `FAIL` |
| Rohdaten | außerhalb des Repositories (`evidence-pr239/`: Buildlogs, `collect.json` mit `esp_idf_size`-Daten, Builder-Skripte) |

## 2. Umgesetzter Umfang (Abgleich mit dem Plan)

| Plan | Umsetzung |
|---|---|
| C1 lesende Sensorseite | Service-Seite hat eine Inhaltszeile `Sensoren` (kein neuer Slot, keine neue Navigationsarchitektur; R-2 gelöst); Seite `SensorList` mit vier Zeilen je Eintrag (Rolle/Zustand · gespeichert · Bus/verwendet · Hinweis), Pager eine Zeile je Druck; Quelle `FermentationUiSensorSource` (fest, ohne Heap) im `FermentationUiSnapshot`, befüllt von der Application; Enumeration kommt per `publishSensorEnumeration` (Wertkopie aus `Ds18b20Sampler::report()`, nur wenn der Sampler läuft); Texte DE/EN/ES |
| C2 Bearbeitungsablauf | Seiten `SensorEdit`/`SensorPreview`; Kandidat in fester Kapazitätsform; ROM-Wahl aus erkannten ROMs, Offset über die vorhandene `ValueEdit`-Seite, Vorschau alt→neu, Abbruch, Ergebnisrückmeldung; Produktfühler hinzufügen/entfernen (E3-Erweitert, `removeProductProbe`), Erstzuordnung beider fester Rollen auf leerem Datensatz; Application-Eintritt `applyLocalSensorCommissioning` |
| C3 Komposition/Nachweise/Status | `sensorCommissioningWriteAuthorized=false` im Gerätepfad (`main/app_main.cpp`, beide Profile; explizit gesetzt), `true` nur in Testfixtures; Statusnachführung (ROADMAP, SPECIFICATION_REVIEW, SENSOR_TUNING_COMMISSIONING, LOCAL_UI_SETTINGS_SERVICE, ACCEPTANCE_TESTS `SIM-28-S1-*`, Plan-Status); dieser Nachweis |

**Umsetzungsentscheidungen innerhalb des Plans (keine materielle Abweichung):**

- **Dispatch:** Der Plan nannte die geschlossene `FermentationUiCommand`-Variante. Umgesetzt ist das vorhandene Muster der lokalen Befehle (PIN, Werksreset): `FermentationUiWorkspacePress::applySensorCommissioning` + `FermentationUiCommandBridge::applySensorCommissioning` + Dispatcher-Zweig + `noteSensorCommissioningOutcome`, **bewusst nicht** in der Variante `FermentationUiCommand::operation` (nie von Web oder anderen Oberflächen erreichbar – strenger als geplant).
- **Sitzungskennung:** `localServiceSessionId_` zählt bei Lease-Grant, `endLocalServiceSession`/Beenden durch Zustandsverlust und Re-Initialisierung weiter, nicht bei stillem Ablauf. Wirkung gleichwertig: ein abgelaufener Lease scheitert an `localServiceAvailableUnlocked()` (`ServiceLocked`), jede neue Anmeldung erhöht die Kennung (`SessionChanged` für den alten Kandidaten).
- **Ursprung:** Der vorhandene Ursprung `ChangeOriginKind::LocalDisplay` (`{LocalDisplay,2}`) wird verwendet; keine Erweiterung des Enums. Dass der Codec ihn akzeptiert, beweist der Commit-und-Neu-Laden-Test.
- **`calibrationFor`/Offset:** Das Verhalten der Bring-up-Befehle (`applySensorCommissioningCommand`) und der Offsetsemantik ist unverändert; die UI bildet sie nach (anderes ROM → Offset 0, gleiches ROM behält ihn) und weist aus, dass die Anwendung des Offsets auf die laufende Messung nicht belegt ist.
- **Validierung allokationsfrei:** `validateSensorCommissioning` (kanonisch, unverändert in der Semantik) arbeitet jetzt mit fester Kapazität statt `std::vector`, weil die Projektion sie in der UI-Schleife aufruft; der Steady-State-Test hatte 3 Allokationen je Durchlauf gefunden.
- **Service-Seite:** Der Platzhaltertext `zurückgestellt (#28)` (`deferred-28`) entfällt; die Seite zeigt die Zeile `Sensoren`. Folgen: Textpaket 235 → 280 Texte, die versionierten #222-Inventare und der Test `…test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason` (vormals `…deferred_pages_show_the_hint…`) sind nachgeführt.
- **Lesbarkeit ohne PIN:** Ohne Freigabe ist die lesende Sicht über `Status → Diagnose → Service → Sensoren` erreichbar; die Zeile `Service` unter `Einstellungen` führt ohne Freigabe weiter zur PIN-Eingabe.

## 3. Identitätstrennung und Sitzungsbindung (Nachweise)

- Drei Ebenen getrennt (`classifySensorEntry`): gespeicherte Zuordnung · letzte Busenumeration (Busstatus, fehlende Enumeration, Overflow/Bindungskonflikt, ROM auf dem Bus der Rolle) · verwendete Identität (`SensorQualitySnapshot::identity` der Rolle). Qualität wird nur bei `Matches` angezeigt; ein anderer Produktfühler gilt als „nicht aktiv“, nie als Abweichung dieses Eintrags. Tests: `SIM-28-S1-01`.
- Offset folgt der ROM-Identität (kein stiller Übertrag): `SIM-28-S1-02`, Ende zu Ende `SIM-28-S1-04` (nach ROM-Wechsel `0 °C`, nach Entfernen/Wiederhinzufügen `0 °C` statt `0,125 °C`).
- Sitzungsbindung: Workspace verwirft Kandidat/Vorschau bei neuer Sitzung, verlorenem Service, Revisionswechsel, Lauf, entfallener Schreibfreigabe (`reconcileSensorSession`, bei jedem Snapshot und vor jedem Druck); die **Application** lehnt unabhängig davon ab, auch bei direktem Befehl ohne Workspace: `ServiceLocked`/`SessionChanged`/`WriteNotAuthorized`, danach Revisionskonflikt/Lauf/Validierung der vorhandenen Logik. Tests: `SIM-28-S1-03`, `SIM-28-S1-05`.

## 4. Ressourcenvergleich (Bytes, `esp_idf_size --format json2` auf der Map-Datei)

| Größe | Bring-up Baseline | Bring-up PR | Δ | Release Baseline | Release PR | Δ |
|---|---:|---:|---:|---:|---:|---:|
| App-Datei | 1 848 448 | 1 871 248 | +22 800 | 1 837 472 | 1 860 576 | +23 104 |
| Flash gesamt | 1 848 324 | 1 871 128 | +22 804 | 1 837 348 | 1 860 456 | +23 108 |
| Flash Code | 1 464 122 | 1 480 622 | +16 500 | 1 455 050 | 1 471 854 | +16 804 |
| Flash Data | 262 632 | 268 936 | +6 304 | 260 728 | 267 032 | +6 304 |
| IRAM (belegt / frei von 131 072) | 102 535 / 28 537 | 102 535 / 28 537 | 0 | 102 535 / 28 537 | 102 535 / 28 537 | 0 |
| DRAM statisch (belegt / frei von 180 736) | 93 747 / 86 989 | 93 747 / 86 989 | 0 | 93 739 / 86 997 | 93 739 / 86 997 | 0 |

Die Änderung kostet ausschließlich Flash (Code und Texte); IRAM und statischer DRAM sind unverändert. Die App-Partition `factory` hat 3 080 192 B (`partitions/issue_90_state_store.csv`): Release-App 1 860 576 B (≈ 60 %). „frei“ = Region − belegt, **kein** Heap-, Stack- oder Laufzeitwert; es werden keine Byte-Schwellen bewertet (`TBD_IMPLEMENTATION_BUDGET` bleibt).

## 5. Stack (statisch, `-fstack-usage` der Komponente `fermentation_app`, beide Profile gleich)

| Funktion (Auszug der Touch-/Anzeigepfade) | Baseline | PR | Δ |
|---|---:|---:|---:|
| `FermentationTouchWorkspace::press` (Frame der Druckverarbeitung) | 2 304 | 2 800 | +496 |
| `FermentationTouchWorkspace::makePageView` | 1 360 | 1 680 | +320 |
| `FermentationApplication::refreshUiSnapshot` | 672 | 976 | +304 |
| `FermentationUiProjector::projectInto` | 688 | 976 | +288 |
| größter Einzelframe der Komponente | 14 880 | 14 880 | 0 |

Auf dem Touchpfad (`press` → `makePageView`) wächst die statische Frametiefe um etwa 0,8 KiB gegenüber einer Main-Task-Stackgröße von 24 576 B (`CONFIG_ESP_MAIN_TASK_STACK_SIZE`). **Der Laufzeit-High-Water-Mark ist nicht gemessen** (keine Geräteaktion); die Frames in `main/` (Renderer/Dispatcher) sind im Analysebuild nicht instrumentiert. Dieser Punkt ist für den unabhängigen Review und eine spätere, vom Owner freigegebene Laufzeitmessung offen.

## 6. Allokationen im Steady State

`test_ui_steady_state_allocations::test_sensor_pages_steady_state_allocate_nothing`: Liste, Bearbeiten und Vorschau mit gespeichertem Datensatz, veröffentlichter Enumeration und offenem Kandidaten – 100 unveränderte Schleifendurchläufe zeichnen nichts und allokieren nichts; ein Pagerschritt ist genau ein Redraw; das Sitzungsende verwirft den Kandidaten mit genau einem Redraw. Die bestehenden Steady-State-Tests (35) bestehen unverändert. Die Messung ist ein Host-Zähler (`test/common/allocation_window.hpp`), kein ESP32-Heapnachweis.

## 7. Offene Punkte (außerhalb dieses PR, nicht verdeckt)

- **Schreiben am Gerät:** nicht freigegeben und nicht qualifiziert; die Freigabe ist eine eigene Ownerentscheidung. Reale Kalibrier-/Referenzmessnachweise und die Metadaten (Referenzmessgerät, Referenztemperatur, Datum, Bedienquelle) bleiben #34; es wurde kein vorsorgliches Schema ergänzt.
- **Offset und Messung:** die Anwendung des gespeicherten Offsets auf die laufende Messung ist im Produktivpfad nicht belegt (#35/#34); eine ROM-Änderung wirkt erst nach Neustart (kein Live-Rebinding).
- **Gerätedarstellung:** kein Board-Smoke der neuen Seiten (Photo-/Owner-Sichtprüfung `NOT_RUN`); Host-Replay und Inventare belegen Texte/Geometrie am Host, nicht auf dem Panel. Laufzeit-Stack-HWM und Heap-Minimum nicht gemessen (§5).
- **Gates:** kein vollständiger Pre-Ready-Lauf (`host`/`esp` einschließlich `run_esp_idf_static_analysis.py`), keine GitHub-CI, kein Independent Review; Pre-Ready und `Ready for review` nur auf Owneranweisung.
- Unverändert: I3/I5, V1/V2-Rest, C1/C2, `ACTUATOR_RELEASE=NO`; keine Änderung von Admission, Qualitätspipeline, Schutz, Planner, Aktoren, Recovery oder Run-Persistenz.

## 8. Prüfung „Quellstand unverändert“

Nach `2705476` ändern weitere Commits dieses PR nur Dokumentation (Prüfung: `git diff 2705476..HEAD -- lib main test src include` leer).
