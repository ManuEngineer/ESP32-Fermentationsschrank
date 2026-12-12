# R1 – Touch-/UI-Ressourcenstabilisierung (PR #240): Umsetzungs- und Builder-Nachweis

Plan: [r1-ui-resource-stabilization-plan.md](../tasks/r1-ui-resource-stabilization-plan.md) Rev. 1 (vom Owner freigegeben auf `2911fd1a7294526bb4c20ccd38fed58491baeda4`). Baseline: `main` `9eef624a4355bd1035e8f24477dd42429af25778` (nach PR #239).
Alle Aussagen sind **Builder-Nachweise** (lokal, nicht unabhängig verifiziert). Kein Flash, kein Gerätezugriff, keine Messung am Gerät, keine Änderung von Sensor-/Qualitäts-/Schutz-/Regelungslogik, Parametern, Schreibfreigabe (`sensorCommissioningWriteAuthorized=false`) oder Scope.

```text
STACK_STATIC_FRAMES=REDUCED (belegt, beide Profile)   RUNTIME_STACK_HWM=NOT_MEASURED   HEAP=NOT_MEASURED
BEHAVIOUR=UNCHANGED (Charakterisierungstests + vollständiger Native-Lauf)   DEVICE_ACTION=NONE   FLASH=NO
PRE_READY_LOCAL_GATES=NOT_RUN   GITHUB_CI=NOT_RUN   ACTUATOR_RELEASE=NO
```

## 1. Befund und Ursache (gemessen)

Ursache der in [ISSUE28_LOCAL_SENSOR_ADMIN_EVIDENCE.md §5](ISSUE28_LOCAL_SENSOR_ADMIN_EVIDENCE.md) belegten Zunahme war **nicht** der Zuwachs der Datentypen allein, sondern dass große Rückgabewerte (`FermentationUiWorkspacePress` 832 B, `FermentationUiWorkspaceView` 1 136 B, Xtensa) mehrfach gleichzeitig im Frame lebten: Wegen verschiedener benannter Rückgabeobjekte (`result` und `pressed`, bzw. `return makeHomeView(...)` neben `return view`) entfällt NRVO, und `x = f()` / `member = g()` legt ein Temporär an. Jeder neue Mitgliedertyp (Sensorbefehl +192 B im Press, Sensorseite +224 B in der View) wurde dadurch mehrfach bezahlt. Ein Zielcompiler-Modell (832-B-Struktur, gemischte benannte Rückgaben gegenüber ein benanntes Ergebnis in place) ergab 1 712 B gegenüber 32 B; die Wirkung im echten Code ist unten gemessen. Ein erster Versuch, nur `interaction` an die Helfer zu geben und weiter prvalue zurückzugeben (ohne in-place), blieb **ohne Wirkung** (`pressImpl` unverändert 2 944 B) und wurde verworfen.

## 2. Umgesetzte Maßnahmen (nur mit nachgewiesenem Gewinn)

- **M1 (`pressImpl`):** Die privaten Press-Helfer (`pressSlot`, `pressContentCell`, `pressSettingsRow`, `pressProgramEditCell`, `pressKeyboardCell`, `pressPinPadCell`, `pressSensorEditRow`, `commitTextEdit`) füllen ein übergebenes Press in place; `pressImpl` gibt nur noch `result` zurück. Der Confirm-Pfad übernimmt weiterhin **nur** die bisherige Feldauswahl (`navigated`, `action`, `transitionAction`, `resumeFallback`, `programEdit`, `applyNetworkMode`, `beginHomeWifiReconfiguration`, `openWebProvisioningWindow`, `factoryReset`) und behält seine eigene `interaction`; die übrigen Felder (`controlFaultAckRow`, `setDisplayLanguage`, `setDeviceName`, `verifyServicePin`, `endServiceSession`, `applySensorCommissioning`) werden nach dem Slotlauf auf den Defaultwert zurückgesetzt. `interaction` wird vom Aufrufer gesetzt und bleibt erhalten (auch bei `commitTextEdit`, das früher das ganze Ergebnis ersetzte).
- **M2 (`processWorkspaceTouch`):** neue öffentliche `FermentationTouchWorkspace::pressInto(...)` (`press()` ruft sie auf); der Dispatcher füllt sein `press` in place (dasselbe Ziel wie `routePress(screen, x, y)`: das bereits berechnete `targetAt`-Ergebnis derselben Koordinaten). `routePress` bleibt unverändert für die Tests.
- **M3 (View):** `makeHomeView`/`makePageView` füllen die View in place, `view()` bleibt Wrapper, neue `viewInto(...)` für `makeRepresentativeScreen` (kein Temporär für `screen.workspace`); die Sensorseite füllt `view.sensors` in place (`fillSensorPageView`, vorher `makeSensorPageView` mit Rückgabewert). Keine Änderung an Datenmodellen, Lebensdauer- oder Dispatchgrenzen.
- **Verworfen/nicht umgesetzt (kein nachweisbarer Gewinn oder außerhalb des Plans):** die erste, nur den `interaction`-Wert durchreichende Variante von M1 (kein Gewinn); eine Verkleinerung von Typen, ein Zeigerersatz in der View und eine Heap-Verlagerung (laut Plan ausgeschlossen); `dispatchWorkspacePress` (2 336 B, unverändert gegenüber vor #239), `refreshUiSnapshot` (+304 B durch #239, Application, nicht im Planumfang) und `app_main` (10 480 B, unverändert) wurden nicht angefasst.

## 3. Stand und Werkzeuge

| Gegenstand | Befund |
|---|---|
| Vergleich | Baseline `main` `9eef624`, Umsetzung `8482c3e…` (Code und Tests; spätere Commits dieses PR ändern nur Dokumentation) |
| Verfahren | je Stand `scripts/build_esp_idf_profiles.py --require-clean-source-tree all` (ESP-IDF v6.1.1, beide Profile); Arbeitsbaum je Stand unverändert; Compilerwarnungen Baseline 0, Umsetzung 0 |
| Frames | `-fstack-usage` der Komponente `fermentation_app` (vorhanden) und dieselben `compile_commands.json`-Befehle (Xtensa-Compiler, Release) für `main/app_main.cpp`, `main/fermentation_ui_renderer.cpp`, `main/fermentation_ui_press_dispatcher.cpp` mit `-fstack-usage` in einem Arbeitsverzeichnis (keine Änderung am Build) |
| Typgrößen | unverändert (Press 832 B, View 1 136 B, Snapshot 816 B) – es wurden keine Datenmodelle geändert |
| Verhalten | Charakterisierung `test_local_touch_ui::test_press_results_of_every_page_and_target_are_characterized` (Hash über 3 Zustände × 32 Seiten × 25 Ziele: Interaktion, Seitenwechsel, gesetzte Befehle) und `test_confirm_target_copies_only_the_selected_slot_result_fields`, **vor** der Umformung am gemergten Stand erzeugt und danach unverändert bestanden |

## 4. Vorher/Nachher (Frames in Bytes, beide Profile gleich)

| Funktion | Baseline | Umsetzung | Δ |
|---|---:|---:|---:|
| `pressImpl` | 2 944 | 1 376 | −1 568 |
| `pressSlot` | 1 040 | 480 | −560 |
| `makePageView` | 1 776 | 528 | −1 248 |
| `processWorkspaceTouch` (main) | 3 232 | 2 464 | −768 |
| `makeRepresentativeScreen` (main) | 3 536 | 2 512 | −1 024 |
| `press` / neu `pressInto` / neu `viewInto` | 48 / – / – | 32 / 48 / 32 | −16 / +48 / +32 |
| unverändert: `dispatchWorkspacePress`, `updateProductUi`, `routePress`, `applyLocalSensorCommissioning`, `applySensorCommissioningUnlocked`, `verifySensorDelta`, `commitConfigurationChange`, `refreshUiSnapshot`, `app_main` | 2 336 / 848 / 48 / 144 / 432 / 272 / 272 / 976 / 10 480 | gleich | 0 |

Ketten als **Summen instrumentierter Teilketten** einschließlich `app_main` (Frames der genannten Funktionen; eine Funktion pro Stufe, Maximum nicht gebildet):

| Kette | Baseline | Umsetzung | Δ |
|---|---:|---:|---:|
| Touch: `app_main` → `updateProductUi` → `processWorkspaceTouch` → `routePress`/`press`/`pressInto` → `pressImpl` → `view`/`makePageView` | 19 408 | 15 856 | −3 552 |
| Anzeige: `app_main` → `updateProductUi` → `processWorkspaceTouch` → `makeRepresentativeScreen` | 18 096 | 16 304 | −1 792 |
| Commit: `app_main` → `updateProductUi` → `processWorkspaceTouch` → `dispatchWorkspacePress` → Bridge → `applyLocal…` → `…Unlocked` → `verifySensorDelta` → `commitConfigurationChange` | 18 064 | 17 296 | −768 |

Größter Einzelframe der Komponente `fermentation_app` unverändert 14 880 B. Ressourcen (Release/Bring-up): App-Datei 1 865 312 → 1 860 592 (−4 720) bzw. 1 876 016 → 1 871 376 (−4 640); Flash Code −4 716 bzw. −4 636, Flash Data 0; IRAM und statischer DRAM unverändert (kein Laufzeit-RAM-Nachweis).

## 5. Getrennt ausgewiesen (nicht gleichgesetzt)

- **Statische Frames sind keine Laufzeitmessung.** Die Summen enthalten nur instrumentierte Frames; nicht aufgelöst sind Aufrufer oberhalb von `app_main`, nicht instrumentierte Aufrufpfade (`ConfigurationService`-Interna unterhalb von `commitConfigurationChange`, LVGL, Standardbibliothek, Tasks anderer Komponenten) und Inlining-Effekte, die Frames zusammenlegen. Es gibt keinen bestehenden Byte-Schwellenwert; verglichen wird nur gegen den gemessenen Vorherwert (Main-Task-Stackgröße: `CONFIG_ESP_MAIN_TASK_STACK_SIZE=24576`, sie wurde nicht verändert).
- **Laufzeit-Stack-High-Water-Mark und Heap-Minimum sind nicht gemessen** (keine Geräteaktion) und werden mit den statischen Frames nicht gleichgesetzt. Die Allokationsinvariante des Steady States (Heap-Allokationen der UI-Schleife) bleibt durch die vorhandenen Tests (`test_ui_steady_state_allocations`, 36 Fälle) belegt; sie sagt nichts über den Stack aus.
- **Residual:** `dispatchWorkspacePress` (2 336 B) und `app_main` (10 480 B) dominieren die Commit-/Touchketten und sind nicht Teil dieses Pakets.

## 6. Nachweise

- `pio test -e native`: 2086 von 2086 Testfällen bestanden (inkl. `test_local_touch_ui`, `test_press_dispatcher`, `test_renderer_boundary`, `test_sensor_admin`, `test_ui_steady_state_allocations`, Persistenz-/Konfigurationstests); Erwartungen unverändert, nur die beiden Charakterisierungstests sind neu.
- Builder-Self-Check (`scripts/run_pre_ready_gates.sh self-check`): `CLANG_FORMAT=PASS`, `CLANG_TIDY=PASS`, `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS`; `check_architecture_boundaries.py` PASS, `check_secrets.py` PASS, Link-/Diff-Check PASS. Beide ESP-IDF-Profile bauen mit 0 Warnungen. Der LVGL-Host-Replay wurde nicht erneut ausgeführt: Texte, Geometrie und Inventare sind unverändert (Plan: nur bei Renderer-Text/-Geometrie).
- Nicht ausgeführt: Pre-Ready (`host`/`esp`), GitHub-CI, Independent Review, Flash, Hardware-Smoke, Laufzeitmessungen.
