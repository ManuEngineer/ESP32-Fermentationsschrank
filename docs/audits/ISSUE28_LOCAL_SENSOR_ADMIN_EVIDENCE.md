# Issue #28 (mit #34) / PR #239 – lokale Sensorverwaltung: Umsetzungs- und Builder-Nachweis

Plan: [issue-28-local-sensor-service-integration-plan.md](../tasks/issue-28-local-sensor-service-integration-plan.md) Rev. 2 (vom Owner freigegeben auf `92f28d1455ce084114b94c84ac5d537cfc09a977`; E1=YES, E2=A, E3=ERWEITERT).
Stand: **Korrekturstand nach Reviewbefunden B1–B3** (`PR239_Korrekturauftrag`); frühere Zwischenstände sind ersetzt. Alle Aussagen sind **Builder-Nachweise** (lokal, nicht unabhängig verifiziert). Kein Flash, kein Gerätezugriff, keine Messung, keine Parameter- oder Gateänderung, keine Zielimagebindung. Der Schreibpfad ist ausschließlich in Native-/Simulationstests mit synthetischen Daten ausgeführt worden.

```text
IMPLEMENTATION=C1-C3_DONE+B1-B3_CORRECTED   INDEPENDENT_REVIEW=FIX_VERIFICATION_PENDING   PRE_READY_LOCAL_GATES=NOT_RUN   GITHUB_CI=NOT_RUN
SENSOR_WRITE_ON_DEVICE=NOT_RELEASED (sensorCommissioningWriteAuthorized=false)   SENSOR_QUALIFICATION=NONE   OFFSET_APPLIED_TO_MEASUREMENT=NOT_PROVEN
FLASH=NO   HARDWARE_SMOKE=NOT_RUN   DEVICE_ACTION=NONE
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Stände, Werkzeuge, Verfahren

| Gegenstand | Befund |
|---|---|
| Baseline | `main` `43da45a966a704692553656a153ed5ad7ad5dbf4`, sauberer eigener Worktree |
| Quellstand | `8d362ef…` (Code und Tests, einschließlich Restdelta B1: Buszuordnung der nicht zugeordneten ROMs); spätere Commits dieses PR ändern nur Dokumentation (Prüfung in §8). Ressourcen- und Stackzahlen (§4, §5) wurden auf `91d7b5a` erhoben; das Restdelta ändert nur eine Bool-Zuordnung in `classifySensorEntry` (Neubau beider Profile auf `8d362ef`: PASS, 0 Warnungen), die Zahlen sind nicht neu erhoben |
| ESP-IDF | `v6.1.1`; Build je Stand mit `scripts/build_esp_idf_profiles.py --require-clean-source-tree all` (beide Profile, Herkunfts-/Versions-/Profilprüfung); Arbeitsbaum je Stand unverändert (0 geänderte Dateien) |
| Ergebnis beider Builds | `PASS: angeforderte ESP-IDF-Profile wurden gebaut und validiert.`; Compilerwarnungen (`warning:` im Buildlog): Baseline 0, Quellstand 0 |
| Native Tests | vollständiger Lauf `pio test -e native` auf dem Quellstand: **2084 Testfälle, 2084 bestanden** (davon neu seit dem ersten Umsetzungsstand: Delta-/Beobachtungstests in `test_sensor_admin` und `test_press_dispatcher`, Renderer-Regressionen der Sensorliste, Steady-State der Sensorseiten) |
| Builder-Self-Check | `scripts/run_pre_ready_gates.sh self-check` auf dem Quellstand: `CLANG_FORMAT=PASS`, `CLANG_TIDY=PASS`, `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` (Base-Referenz `origin/main` = Baseline; der erste Lauf des Korrekturstands fand zwei fehlende Klammern, `readability-braces-around-statements`, behoben in `adf9815`) |
| Weitere Prüfungen | `check_architecture_boundaries.py` PASS (ADR-013), `check_secrets.py` PASS, Board-Profil-SSOT PASS |
| LVGL-Host-Replay | `docs/audits/issue222/replay-host-lvgl.py` mit LVGL 9.6.0 (Host-Build) auf dem Korrekturstand: `PASS: 168 Tastenbeschriftungen (56 Schlüssel × 3 Sprachen)`, `PASS: 2205 feste Texte, 27 dynamische Felder (2145 Werte im ungünstigsten Fall …), 855 als FittedText`, alle S8a-Prüfungen PASS, 0 `FAIL`. Der erste Lauf des Korrekturstands fand eine zweizeilige DE-Zeile (`Bus: beobachtet, keine Zuordnung zum Vergleich`); der Text ist gekürzt (`6e3021a`), die Inventare sind neu erzeugt |
| Rohdaten | außerhalb des Repositories (`evidence-pr239/`: Buildlogs, `collect.json` mit `esp_idf_size`-Daten, `main-su.json` mit Stackframes von `main/`, Builder-Skripte) |

## 2. Umgesetzter Umfang (Abgleich mit dem Plan)

| Plan | Umsetzung |
|---|---|
| C1 lesende Sensorseite | Service-Seite hat eine Inhaltszeile `Sensoren` (kein neuer Slot, keine neue Navigationsarchitektur; R-2 gelöst); Seite `SensorList` mit fünf Zeilen je Eintrag (Rolle/Zuordnung · gespeichert · Bus · verwendet · Hinweis), Pager eine Zeile je Druck; Quelle `FermentationUiSensorSource` (fest, ohne Heap) im `FermentationUiSnapshot`, befüllt von der Application; Enumeration kommt per `publishSensorEnumeration` (Wertkopie aus `Ds18b20Sampler::report()`, nur wenn der Sampler läuft); Texte DE/EN/ES |
| C2 Bearbeitungsablauf | Seiten `SensorEdit`/`SensorPreview`; Kandidat in fester Kapazitätsform; ROM-Wahl aus erkannten ROMs, Offset über die vorhandene `ValueEdit`-Seite, Vorschau alt→neu, Abbruch, Ergebnisrückmeldung; Produktfühler hinzufügen/entfernen (E3-Erweitert), Erstzuordnung beider fester Rollen auf leerem Datensatz; Application-Eintritt `applyLocalSensorCommissioning` |
| C3 Komposition/Nachweise/Status | `sensorCommissioningWriteAuthorized=false` im Gerätepfad (`main/app_main.cpp`, beide Profile; explizit gesetzt), `true` nur in Testfixtures; Statusnachführung (ROADMAP, SPECIFICATION_REVIEW, SENSOR_TUNING_COMMISSIONING, LOCAL_UI_SETTINGS_SERVICE, ACCEPTANCE_TESTS `SIM-28-S1-*`, Plan-Status); dieser Nachweis |

**Korrekturstand B1–B3 (Reviewbefunde):**

- **B1 Ansicht:** Die Zeilen je Eintrag sind jetzt fünf: Rolle und Zuordnungszustand · gespeicherte Zuordnung · Busbeobachtung · verwendete Identität (mit Qualität nur bei passender Identität) · Hinweis. Die drei Ebenen sind in `classifySensorEntry` unabhängig (kein früher Rücksprung mehr): Bus und verwendete Identität bleiben auch ohne Datensatz, bei ungültigem Datensatz oder voller Registrierung sichtbar. Der Einzelbus mit mehr als einem ROM ist `ConflictOrOverflow` (wie im Sampler: `count >= 2` ist Fehlanschluss); der Anfangsreport des Samplers (Presence/Enumeration `Other`, kein ROM) ist `EnumerationUnavailable`, kein festgestellter Busfehler (`sensorBusObserved`). Erkannte, nicht zugeordnete ROMs sind je Eintrag (`Detected`) mit ROM-Wert und Bus genannt, auch ohne Datensatz oder freien Slot; die Produktbus-Übersicht (`AddProduct`) ist immer vorhanden und trägt die verwendete Produktidentität. Keine Änderung am Sampler oder seinen Verträgen.
- **B2 Kandidat/Entfernen/Vorschau:** Zurück aus der Vorschau einer Entfernung verwirft den Kandidaten und zeigt die Liste (kein Bearbeitungsseite mit verschobenem Index); ein vorhandener, aber ungültiger Datensatz ist lesend gesperrt (kein `candidate = {}` mehr, keine implizite Löschung; nur der leere Datensatz erlaubt die Erstzuordnung); die Vorschau wird nur angeboten, wenn alle Änderungen (≤ 3) vollständig angezeigt werden, die Erstzuordnung zeigt beide Änderungen; Verlassen des Ablaufs über Header/andere Navigation verwirft Kandidat und Offset-Keypad-Kontext und entfernt die Sensorseiten aus dem Seitenstack (keine spätere Rücknavigation in einen leeren Ablauf); ein Ergebnis/Verwerfhinweis wird vor dem Sperrgrund gezeigt und endet mit dem nächsten Druck.
- **B3 Application-Grenze:** `applyLocalSensorCommissioning` prüft unter dem Serializer (`verifySensorDelta`, nach Lease/Sitzung/Freigabe und nach dem Revisionsvergleich, vor jedem Schreiben): höchstens ein geänderter Eintrag gegen den Datensatz derselben Revision (Erstzuordnung: beide feste Rollen, keine Produktfühler); ein neu zugeordnetes ROM muss am Bus seiner Rolle verlässlich beobachtet sein (feste Rollen: Bus der festen ROMs, Produkt: Einzelbus mit genau einem Gerät); unveränderte registrierte Identitäten brauchen keine aktuelle Anwesenheit; ein neues ROM trägt Offset 0, außer der Offset wurde ausdrücklich bearbeitet (`offsetEdited` im Kandidaten, nicht persistiert; kleinster Intent-Vertrag, keine neue Persistenz); ein ungültiger gespeicherter Datensatz wird nicht überschrieben. Neue Ablehnungen `IdentityNotObserved`/`DeltaNotAllowed` mit sichtbarem Ergebnistext. Bring-up-Pfad (`applySensorCommissioning`) und `sensorCommissioningWriteAuthorized=false` in beiden Geräteprofilen unverändert.
- **Aufräumen:** eine nicht verwendete Hilfsfunktion zum Entfernen eines Produktfühlers aus dem Datensatz (neben `removeSensorCandidateProduct`) wurde nicht eingeführt bzw. entfernt; es gibt genau eine Implementierung (`removeSensorCandidateProduct`).

**Umsetzungsentscheidungen innerhalb des Plans (keine materielle Abweichung):**

- **Dispatch:** Der Plan nannte die geschlossene `FermentationUiCommand`-Variante. Umgesetzt ist das vorhandene Muster der lokalen Befehle (PIN, Werksreset): `FermentationUiWorkspacePress::applySensorCommissioning` + `FermentationUiCommandBridge::applySensorCommissioning` + Dispatcher-Zweig + `noteSensorCommissioningOutcome`, **bewusst nicht** in der Variante `FermentationUiCommand::operation` (nie von Web oder anderen Oberflächen erreichbar – strenger als geplant).
- **Sitzungskennung:** `localServiceSessionId_` zählt bei Lease-Grant, `endLocalServiceSession`/Beenden durch Zustandsverlust und Re-Initialisierung weiter, nicht bei stillem Ablauf. Wirkung gleichwertig: ein abgelaufener Lease scheitert an `localServiceAvailableUnlocked()` (`ServiceLocked`), jede neue Anmeldung erhöht die Kennung (`SessionChanged` für den alten Kandidaten).
- **Ursprung:** Der vorhandene Ursprung `ChangeOriginKind::LocalDisplay` (`{LocalDisplay,2}`) wird verwendet; keine Erweiterung des Enums. Dass der Codec ihn akzeptiert, beweist der Commit-und-Neu-Laden-Test.
- **`calibrationFor`/Offset:** Das Verhalten der Bring-up-Befehle (`applySensorCommissioningCommand`) und der Offsetsemantik ist unverändert; die UI bildet sie nach (anderes ROM → Offset 0, gleiches ROM behält ihn) und weist aus, dass die Anwendung des Offsets auf die laufende Messung nicht belegt ist.
- **Validierung allokationsfrei:** `validateSensorCommissioning` (kanonisch, unverändert in der Semantik) arbeitet jetzt mit fester Kapazität statt `std::vector`, weil die Projektion sie in der UI-Schleife aufruft; der Steady-State-Test hatte 3 Allokationen je Durchlauf gefunden.
- **Service-Seite:** Der Platzhaltertext `zurückgestellt (#28)` (`deferred-28`) entfällt; die Seite zeigt die Zeile `Sensoren`. Folgen: Textpaket 235 → 290 Texte, die versionierten #222-Inventare und der Test `…test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason` (vormals `…deferred_pages_show_the_hint…`) sind nachgeführt.
- **Lesbarkeit ohne PIN:** Ohne Freigabe ist die lesende Sicht über `Status → Diagnose → Service → Sensoren` erreichbar; die Zeile `Service` unter `Einstellungen` führt ohne Freigabe weiter zur PIN-Eingabe.

## 3. Identitätstrennung, Delta und Sitzungsbindung (Nachweise)

- Drei Ebenen getrennt und unabhängig (`classifySensorEntry`): gespeicherte Zuordnung · letzte Busenumeration (Busstatus, fehlende/Anfangs-Enumeration, Overflow/Bindungskonflikt, Einzelbus-Mehrfachbelegung) · verwendete Identität. Qualität nur bei `Matches`; ein anderer Produktfühler gilt als „nicht aktiv“. Tests: `SIM-28-S1-01` (Modell und Renderer-Regressionen: fehlender Datensatz, volle Registrierung, unbekanntes ROM, Einzelbus-Konflikt, Anfangsreport).
- Offset folgt der ROM-Identität (kein stiller Übertrag), in UI **und** Application (`offsetEdited`): `SIM-28-S1-02`, Ende zu Ende `SIM-28-S1-04`/`-05`.
- Sitzungsbindung und Delta: Workspace verwirft Kandidat/Vorschau bei neuer Sitzung, verlorenem Service, Revisionswechsel, Lauf, entfallener Schreibfreigabe und beim Verlassen des Ablaufs; die **Application** lehnt unabhängig davon ab: `ServiceLocked`/`SessionChanged`/`WriteNotAuthorized`, danach Revision/Lauf/Validierung und das Delta gegen die aktuelle Busbeobachtung (`IdentityNotObserved`/`DeltaNotAllowed`), jeweils ohne Persistenzänderung (Revision und Journalkopf unverändert). Tests: `SIM-28-S1-03`, `SIM-28-S1-05`.

## 4. Ressourcenvergleich (Bytes, `esp_idf_size --format json2` auf der Map-Datei)

| Größe | Bring-up Baseline | Bring-up PR | Δ | Release Baseline | Release PR | Δ |
|---|---:|---:|---:|---:|---:|---:|
| App-Datei | 1 848 448 | 1 876 016 | +27 568 | 1 837 472 | 1 865 312 | +27 840 |
| Flash gesamt | 1 848 324 | 1 875 904 | +27 580 | 1 837 348 | 1 865 200 | +27 852 |
| Flash Code | 1 464 122 | 1 484 038 | +19 916 | 1 455 050 | 1 475 254 | +20 204 |
| Flash Data | 262 632 | 270 296 | +7 664 | 260 728 | 268 376 | +7 648 |
| IRAM (belegt / frei von 131 072) | 102 535 / 28 537 | 102 535 / 28 537 | 0 | 102 535 / 28 537 | 102 535 / 28 537 | 0 |
| DRAM statisch (belegt / frei von 180 736) | 93 747 / 86 989 | 93 747 / 86 989 | 0 | 93 739 / 86 997 | 93 739 / 86 997 | 0 |

Die Änderung kostet ausschließlich Flash (Code und Texte); IRAM und statischer DRAM sind unverändert. **Statischer DRAM ist kein Laufzeit-RAM-Nachweis:** Heap, Stack-Reserve und Laufzeit-Minimum sind nicht gemessen (§5, §7). Die App-Partition `factory` hat 3 080 192 B (`partitions/issue_90_state_store.csv`): Release-App 1 865 312 B (≈ 61 %). „frei“ = Region − belegt; es werden keine Byte-Schwellen bewertet und keine Budgets erfunden (`TBD_IMPLEMENTATION_BUDGET` bleibt).

## 5. Stack (statisch, Vollkette mit den vorhandenen Werkzeugen)

Quellen: `-fstack-usage` der Komponente `fermentation_app` (vorhanden, `CMakeLists.txt`) und – neu im Nachweis – dieselben Übersetzungsbefehle (`compile_commands.json`, Xtensa-Compiler, Release-Profil) für `main/app_main.cpp`, `main/fermentation_ui_renderer.cpp` und `main/fermentation_ui_press_dispatcher.cpp` mit `-fstack-usage` in einem Arbeitsverzeichnis (keine Änderung am Build). Beide Profile liefern gleiche Werte. Frames in Bytes:

| Funktion | Baseline | PR | Δ |
|---|---:|---:|---:|
| `updateProductUi` (main) | 848 | 848 | 0 |
| `processWorkspaceTouch` (main) | 2 592 | 3 232 | +640 |
| `dispatchWorkspacePress` (main) | 2 336 | 2 336 | 0 |
| `makeRepresentativeScreen` (main) | 3 280 | 3 536 | +256 |
| `FermentationTouchWorkspace::pressImpl` | 2 304 | 2 944 | +640 |
| `FermentationTouchWorkspace::makePageView` | 1 360 | 1 776 | +416 |
| `FermentationApplication::refreshUiSnapshot` | 672 | 976 | +304 |
| neu: `applyLocalSensorCommissioning` / `applySensorCommissioningUnlocked` / `verifySensorDelta` | – | 144 / 432 / 272 | – |
| neu: `addSensorListLine` / `addSensorPreview` / `addSensorEditRow` (main) | – | 1 264 / 1 072 / 464 | – |
| größter Einzelframe der Komponente `fermentation_app` | 14 880 | 14 880 | 0 |

**Die Ketten sind Summen instrumentierter Teilketten, keine vollständige Obergrenze:** `app_main` (Hauptschleife) und alle nicht instrumentierten Aufrufpfade fehlen (z. B. `ConfigurationService`-Interna unterhalb von `commitConfigurationChange`, LVGL und die Standardbibliothek): **Touchkette** (`updateProductUi` → `processWorkspaceTouch` → `routePress` → `press` → `pressImpl` → `view` → `makePageView`) 7 216 → 8 928 (+1 712); **Commitkette** (`updateProductUi` → `processWorkspaceTouch` → `dispatchWorkspacePress` → Bridge → `applyLocalSensorCommissioning` → `applySensorCommissioningUnlocked` → `verifySensorDelta` → `commitConfigurationChange`) 6 048 (ohne Sensorpfad) → 7 584; **Anzeigekette** (`updateProductUi` → `makeRepresentativeScreen` → `addSensorPreview`) 4 128 → 5 456. Die größte instrumentierte Teilkette liegt damit bei ≈ 9 KB (ohne die genannten fehlenden Anteile) gegenüber einer Main-Task-Stackgröße von 24 576 B (`CONFIG_ESP_MAIN_TASK_STACK_SIZE`). Das Wachstum kommt aus dem um den Befehl samt Kandidat (fester Kapazitätstyp) vergrößerten `FermentationUiWorkspacePress`, der in `pressImpl` und `processWorkspaceTouch` mehrfach als Rückgabewert/Temporär vorkommt, und aus der um die Sensorsicht vergrößerten `FermentationUiWorkspaceView`; der Änderungssatz der Vorschau ist auf vier Einträge begrenzt (`91d7b5a`, davor 720 B in `verifySensorDelta`). **Der Laufzeit-High-Water-Mark ist nicht gemessen** (keine Geräteaktion); das ist ein offener Punkt für den unabhängigen Review und eine spätere, vom Owner freigegebene Laufzeitmessung. Es gibt keinen bestehenden Byte-Schwellenwert, gegen den bewertet würde.

## 6. Allokationen im Steady State

`test_ui_steady_state_allocations::test_sensor_pages_steady_state_allocate_nothing`: Liste, Bearbeiten und Vorschau mit gespeichertem Datensatz, veröffentlichter Enumeration und offenem Kandidaten – 100 unveränderte Schleifendurchläufe zeichnen nichts und allokieren nichts; ein Pagerschritt ist genau ein Redraw; das Sitzungsende verwirft den Kandidaten mit genau einem Redraw. Die bestehenden Steady-State-Tests (35) bestehen unverändert. Die Messung ist ein Host-Zähler (`test/common/allocation_window.hpp`), kein ESP32-Heapnachweis.

## 7. Offene Punkte (außerhalb dieses PR, nicht verdeckt)

- **Schreiben am Gerät:** nicht freigegeben und nicht qualifiziert; die Freigabe ist eine eigene Ownerentscheidung. Reale Kalibrier-/Referenzmessnachweise und die Metadaten (Referenzmessgerät, Referenztemperatur, Datum, Bedienquelle) bleiben #34; es wurde kein vorsorgliches Schema ergänzt.
- **Offset und Messung:** die Anwendung des gespeicherten Offsets auf die laufende Messung ist im Produktivpfad nicht belegt (#35/#34); eine ROM-Änderung wirkt erst nach Neustart (kein Live-Rebinding).
- **Gerätedarstellung:** kein Board-Smoke der neuen Seiten (Photo-/Owner-Sichtprüfung `NOT_RUN`); Host-Replay und Inventare belegen Texte/Geometrie am Host, nicht auf dem Panel. Laufzeit-Stack-HWM und Heap-Minimum nicht gemessen (§5).
- **Gates:** kein vollständiger Pre-Ready-Lauf (`host`/`esp` einschließlich `run_esp_idf_static_analysis.py`), keine GitHub-CI, kein Independent Review; Pre-Ready und `Ready for review` nur auf Owneranweisung.
- Unverändert: I3/I5, V1/V2-Rest, C1/C2, `ACTUATOR_RELEASE=NO`; keine Änderung von Admission, Qualitätspipeline, Schutz, Planner, Aktoren, Recovery oder Run-Persistenz.

## 8. Prüfung „Quellstand unverändert“

Nach `8d362ef` ändern weitere Commits dieses PR nur Dokumentation (Prüfung: `git diff 8d362ef..HEAD -- lib main test src include` leer).
