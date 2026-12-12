# R1 – Touch-/UI-Ressourcenstabilisierung nach PR #239 (Plan Rev. 1)

**Status: Plan Rev. 1 vom Owner freigegeben (`APPROVED_PLAN_SHA=2911fd1a7294526bb4c20ccd38fed58491baeda4`); M1–M4 umgesetzt, Nachweise in [R1_UI_RESOURCE_STABILIZATION_EVIDENCE.md](../audits/R1_UI_RESOURCE_STABILIZATION_EVIDENCE.md). Keine Geräte-/Flash-Aktion.**
Basis: `main` `9eef624a4355bd1035e8f24477dd42429af25778` (nach Merge PR #239). Branch `agent/r1-ui-resource-stabilization`, ein Draft-PR (Plan, Umsetzung und Statusnachführung in einem PR).
Auftrag: `Auftrag_R1_UI_Ressourcenstabilisierung.md`. Bezug: #28, #192, #36/#37. Kein neuer Release-Scope. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`.

## 1. Ziel und Nicht-Ziele

**Ziel.** Die in [ISSUE28_LOCAL_SENSOR_ADMIN_EVIDENCE.md §5](../audits/ISSUE28_LOCAL_SENSOR_ADMIN_EVIDENCE.md) belegte Stackzunahme im gemeinsamen Touch-/Render-/Dispatchpfad (Touchkette +1 712 B, Frames `pressImpl` +640, `processWorkspaceTouch` +640, `makePageView` +416, `makeRepresentativeScreen` +256) gezielt und verhaltensgleich reduzieren, indem der **nachgewiesene** unnötige Kopier-/Temporärbedarf im bestehenden Code beseitigt wird.

**Nicht-Ziele.** Keine pauschale Heap-Verlagerung, keine Erhöhung von Task-Stacks, kein UI-Redesign, keine vorsorglichen Abstraktionen, keine allgemeine Analyseplattform; keine Änderung an Sensor-/Qualitäts-/Schutz-/Regelungslogik, produktiven Parametern, Schreibfreigabe (`sensorCommissioningWriteAuthorized=false` bleibt), Qualifikationsanforderungen, Hardware, Flash. Eigentums-, Lebensdauer- und Dispatchgrenzen bleiben (`FermentationUiWorkspacePress` wird weiter vom Workspace erzeugt und vom Dispatcher verbraucht; Befehle behalten ihre Typen).

## 2. Befund am gemergten Stand (gemessen, Release-Profil, Xtensa-Compiler)

Werkzeuge: vorhandene `-fstack-usage`-Artefakte der Komponente und dieselben `compile_commands.json`-Befehle für `main/` (wie im #239-Nachweis); `sizeof` auf dem Zielcompiler über ein Wegwerf-Übersetzungsfile; keine neue Plattform.

| Typ (Xtensa, Bytes) | Größe |
|---|---:|
| `FermentationUiWorkspacePress` | 832 |
| `FermentationUiWorkspaceView` | 1 136 |
| `FermentationUiSnapshot` | 816 |
| `FermentationUiProgramEditRequest` (Mitglied von `Press`) | 272 |
| `FermentationUiApplySensorCommissioningCommand` (Mitglied von `Press`) | 192 |
| `FermentationUiSensorPageView` (Mitglied von `View`) | 224 |

| Frame (Bytes) | vor #239 | gemergt |
|---|---:|---:|
| `FermentationTouchWorkspace::pressImpl` | 2 304 | 2 944 |
| `FermentationTouchWorkspace::pressSlot` | 832 | 1 040 |
| `FermentationTouchWorkspace::makePageView` | 1 360 | 1 776 |
| `processWorkspaceTouch` (main) | 2 592 | 3 232 |
| `makeRepresentativeScreen` (main) | 3 280 | 3 536 |

**Ursache (Hypothese mit Modellbeleg).** `pressImpl` hält gleichzeitig `current` (View, 1 136), `result` (Press, 832) und je Zweig ein zweites benanntes `pressed` (Press, 832); weil verschiedene benannte Objekte (`result`/`pressed`) zurückgegeben werden, entfällt NRVO, und das Ergebnis wird zusätzlich in den Rückgabeplatz kopiert. Rechnung: 1 136 + 832 + 832 ≈ 2 800 ≈ gemessene 2 944; das Wachstum von #239 (+640) entspricht genau den zusätzlich eingebetteten Mitgliedern (View +224, Press +192 je Press-Exemplar, zweimal). Ein Wegwerfmodell auf dem Zielcompiler (Struktur 832 B, Muster „`result` und `pressed` zurückgeben“ gegenüber „ein benanntes `result`, Helfer füllen es in place“) ergibt **1 712 B gegenüber 32 B Frame** – die Wirkung ist also belegbar, der Anteil im echten Code wird in der Umsetzung gemessen. Für `processWorkspaceTouch` (Press + Temporär aus `press = routePress(...)` + Screen) und `makeRepresentativeScreen` ist die Ursache noch nicht belegt (erste Untersuchung in M2/M3).

## 3. Maßnahmen (nur beibehalten, wenn der Vorher/Nachher-Frame messbar sinkt)

- **M1 – ein benanntes Press-Objekt in `pressImpl`.** Die privaten Helfer (`pressSlot`, `pressContentCell`, `pressSettingsRow`, `pressProgramEditCell`, `pressKeyboardCell`, `pressPinPadCell`, `commitTextEdit`, `pressSensorEditRow`) füllen ein vom Aufrufer übergebenes `FermentationUiWorkspacePress&` in place statt es zurückzugeben; `pressImpl` gibt ausschließlich `result` zurück (NRVO), die Kopie `pressed.interaction = result.interaction` entfällt. Dabei bleibt `interaction` erhalten (Helfer, die `result` ganz ersetzen, z. B. `commitTextEdit`, sichern/stellen `interaction` wieder her). Das öffentliche `press(...)` und alle Tests bleiben unverändert; reine Umformung ohne Verhaltensänderung.
- **M2 – `processWorkspaceTouch`.** Zuerst Ursache der +640 B am gemergten Stand ermitteln (Press-Temporär aus `press = routePress(...)`, `result.dispatch`, Screen). Falls ein Temporär nachweisbar ist, in place füllen (z. B. interne `routePress`-Variante mit Ausgabeparameter, die öffentliche `routePress` bleibt als dünner Wrapper) ohne die dokumentierte Reihenfolge (Screen vor Dispatch zerstören) zu ändern. Sonst: keine Änderung, Befund melden.
- **M3 – `makePageView` / `makeRepresentativeScreen`.** Gleichzeitig lebende View-Temporäre ermitteln (`view.x = make…()` mit Rückgabe großer Optionals, Kopie von `View` in den Screen); nur nachweisbar überflüssige Kopien/Temporäre beseitigen (z. B. direktes Befüllen statt Temporär). Kein Verkleinern von Datenmodellen, kein Zeigerersatz der View auf Workspace-Zustand (würde Lebensdauergrenzen ändern).
- **M4 – Dokumentation im selben PR.** [FUTURE_SCOPE.md](../FUTURE_SCOPE.md): den in #163 erfassten R2-Kandidaten (vier gleichzeitig nutzbare Messkanäle, flexible Bus-/ROM-Zuordnung) referenzieren (keine Lieferzusage, kein Vorbau); [ROADMAP](../ROADMAP.md): Merge #239 nachführen (mit diesem Plan-Commit erledigt), Stand der Umsetzung nachführen; kurzer Evidence-Abschnitt in einer neuen Datei `docs/audits/R1_UI_RESOURCE_STABILIZATION_EVIDENCE.md`.

Falls sich nach M1–M3 keine sinnvolle verhaltensgleiche Reduktion nachweisen lässt, wird der Befund kurz berichtet und keine Ersatzarbeit erzeugt (der PR bliebe dann Plan- und Befund-only bzw. würde nach Ownerentscheid geschlossen).

## 4. Nachweise und Tests (ein zusammenhängendes Paket)

- **Verhalten:** vollständiger `pio test -e native` (insbesondere `test_local_touch_ui`, `test_press_dispatcher`, `test_renderer_boundary`, `test_sensor_admin`, `test_ui_steady_state_allocations`, Persistenz-/Konfigurationstests) mit unveränderten Erwartungen; keine Anpassung von Testerwartungen, nur falls eine reine Signaturänderung privater Helfer Testzugriffe berührt (die Tests nutzen das öffentliche `press`). Steady-State-Allokationsinvariante und Redraw-Verhalten bleiben (vorhandene Tests).
- **Ressourcen Vorher/Nachher, beide Profile (`esp32_bringup`, `esp32_release`):** Frames der betroffenen Funktionen (`-fstack-usage` Komponente und `main/`-Dateien über die vorhandenen Compile-Befehle), `sizeof` der Kerntypen; Ketten als Summen **instrumentierter Teilketten** (Touch, Commit, Anzeige) einschließlich `app_main`/`updateProductUi`, soweit auflösbar. **Getrennt und ausdrücklich ausgewiesen:** nicht auflösbare Aufrufpfade (nicht instrumentierte Interna, LVGL, Standardbibliothek), Laufzeit-Stack-HWM und Heap-Minimum (nicht gemessen, keine Geräteaktion). Stack- und Heap-Nachweise werden nicht gleichgesetzt; statischer DRAM/IRAM wird nur als Größenvergleich geführt. Keine erfundenen Grenzwerte (kein Budget vorhanden); Vergleichsgröße ist ausschließlich der gemessene Vorherwert.
- **Gates:** Builder-Self-Check, ESP-IDF-Builds beider Profile (0 Warnungen), LVGL-Host-Replay nur falls Renderer-Text/Geometrie berührt (erwartet: nein). Pre-Ready-Lauf und `Ready for review` nur auf ausdrückliche Ownerfreigabe; Independent Review durch den Owner/Reviewer.

## 5. Risiken

- **R-1 In-place-Helfer ändern `result`-Semantik.** Gegenmaßnahme: Helfer, die `result` ersetzen, behandeln `interaction` explizit; die vorhandenen Touch-/Dispatcher-Tests (PIN, Werksreset, Programmverwaltung, Sensorverwaltung, Fehleranzeige) fangen Abweichungen.
- **R-2 Compiler-Verhalten.** Die tatsächliche Frame-Wirkung hängt von GCC (Xtensa) ab; sie wird je Maßnahme gemessen, nicht angenommen. Bleibt eine Maßnahme ohne Wirkung, wird sie verworfen.
- **R-3 Scope.** Jede Änderung außerhalb der genannten Dateien (`fermentation_touch_workspace.{hpp,cpp}`, `main/fermentation_ui_press_dispatcher.cpp`, `main/fermentation_ui_renderer.{hpp,cpp}`) oder jede Änderung der Datenmodelle ist eine materielle Abweichung (Stopp, Planrevision).

## 6. Umsetzungsschnitte (eine Freigabe deckt alle, Stopp bei materieller Abweichung)

1. M1 mit Messung beider Profile und Regression.
2. M2/M3 nach Ursachenermittlung, jeweils nur bei belegtem Gewinn.
3. M4 (FUTURE_SCOPE, ROADMAP-Stand, Evidence), Builder-Self-Check, Halt für Independent Review.

## 7. Kontextnachweis

`CONTEXT_BASELINE_SHA=9eef624a4355bd1035e8f24477dd42429af25778` · `CONTEXT_PLAN_SHA=2911fd1a7294526bb4c20ccd38fed58491baeda4` · Quellen: Auftrag, ISSUE28-Evidence §5, `fermentation_touch_workspace.{hpp,cpp}`, `main/fermentation_ui_*`, `docs/FUTURE_SCOPE.md`, `docs/ROADMAP.md`, Issue #163.

```text
PLAN_REV1=APPROVED(2911fd1)   IMPLEMENTATION=M1-M4_DONE_PENDING_INDEPENDENT_REVIEW   ACTUATOR_RELEASE=NO
FLASH=NO   DEVICE_ACTION=NONE   sensorCommissioningWriteAuthorized=false (unveraendert)
```
