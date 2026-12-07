# Issue #32 – Stufe C1: Planungsschnitt zur integrierten Lüfter- und Regelkette (Plan, Revision 2)

Status: **Plan zur Fix Verification und Ownerfreigabe der exakten Plan-SHA.** Revision 2
konsolidiert den Ownerentscheid D1 = A und die Korrekturen B1 bis B3 aus der Review von Revision 1
(Reviewbasis `79ebaf3`). Hardwarefreie Planung und Bestandsaufnahme. Keine Implementierung, kein
Image, kein Flash, keine Gerätearbeit und keine Aktoraktivierung vor Freigabe.

```text
D1=A
D1_OWNER_DECISION=ACCEPTED
IMPLEMENTATION_GO=PENDING_PLAN_FIX_VERIFICATION_AND_APPROVAL
C1=NOT_RUN
ACTUATOR_RELEASE=NO
```

`C2` bleibt separat, `REAL_PELTIER_TEST=NOT_RUN`.

## 0. Kontextbaseline und Quellen

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: ba5835b2b12d0d89c44048c4fab823a014e39e74   (Merge PR #223)
CONTEXT_HEAD_SHA: 79ebaf353d7bdd31d48ec75b7be3f7dca07320c4       (Plan Revision 1, nur docs/)
CONTEXT_PLAN_SHA: NONE (dieser Plan ist noch nicht freigegeben)
CONTEXT_REFRESH_MODE: INCREMENTAL
CONTEXT_DELTA: Bestandsaufnahme Application-/Planner-/Treiberkette gegen den C1-Scope aus dem
               Nachtrag 2026-12-05; #223 gemergt; Rev. 2: D1 = A, Korrekturen B1 bis B3
SOURCE_OF_TRUTH_CONFLICT: NONE
```

Quellen: [Issue #32](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/32) (Live),
[R1-Trial-Plan §8, §9 und Nachtrag 2026-12-05](r1-sensor-display-and-control-trial-plan.md),
[Plan #218](issue-218-r1-control-chain-integration-plan.md) und
[Evidence #218](../audits/ISSUE218_CONTROL_CHAIN_EVIDENCE.md),
[Plan #32 reale Lüfterprüfung](issue-32-real-fan-verification-plan.md),
[ACTUATOR_TIMING](../ACTUATOR_TIMING.md), [ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md) (SIM-218-*,
SIM-R1-*, SIM-32-*, HW-32-*, HW-R1-C1), [ROADMAP](../ROADMAP.md),
[ADR-013](../ADR-013_REUSABLE_DEVICE_PLATFORM.md), [CI_AND_QUALITY_GATES](../CI_AND_QUALITY_GATES.md).
Der Planungsauftrag „Issue #32 – C1: nächster Planungsschnitt nach PR #223“ liegt als
Owner-Auftragsdatei vor.

Stand #222/#223: PR #223 ist gemergt, #222 ist softwareseitig abgeschlossen, die Geräte-Evidence
bleibt `PARTIAL`, die Owner-Akzeptanz ist `ACCEPTED_WITH_DEVIATIONS`. Daraus wird kein technisches
Hardware-PASS abgeleitet.

## 1. Ziel und Nicht-Ziele

Ziel: für Stufe C1 aus dem R1-Trial-Plan (§8) feststellen, was auf `main` bereits implementiert und
digital bewiesen ist, was an Software-Nachweis tatsächlich fehlt und was ausschliesslich externe
Hardware-/Safety-Voraussetzung ist, und daraus den kleinsten sinnvollen hardwarefreien nächsten
Schnitt ableiten (oder festhalten, dass keiner nötig ist).

Nicht-Ziele: Festlegen oder Vorschlagen von Parametern, Grenzwerten oder Trial-Werten
(`PROPOSAL_NOT_APPROVED` bleibt Ownerentscheid in #35/G-P1); neue Bedienoberfläche;
Wegwerf-Testsoftware; allgemeine RAM-Optimierung; Summer (`NOT_REQUIRED_R1`, kein `PASS`); BTS7960-
Leistungspfad und C2 (#33/#34); Fehlerinjektionskatalog und Dauerlauf (#36/#37); produktiver
Fault-Reset und Aktorplaner-Produktivwerte (#35/#106); Wiederholung von `HW-32-04/-05`. Der Plan
enthält keine ausführbare Geräte-, Verdrahtungs-, Flash-, Parameter- oder Aktortest-Anleitung.
Physische Qualifikation ist ausschliesslich eine ausstehende externe Aufgabe einer qualifizierten
erwachsenen Fachperson (§6).

## 2. Verifizierte Ausgangslage (Code `main` `ba5835b`)

- **Kette im Produktpfad:** `app_main.cpp` hängt die Aktorik über den einen Aufruf
  `application.attachActuationPorts(ports, selectedControlChainParameters())` an
  (`peltierBridge`, `outerFanOutput` OUT2/GPIO17, `innerFanOutput` OUT1/GPIO16). Im Produkt ist der
  Regler `Unconfigured` und ohne Sensorqualitätskonfiguration entsteht keine Evidenz: fail-closed.
  Nur der Trial-Build (`APP_R1_CONTROL_TRIAL`, `scripts/build_r1_control_trial.py`) injiziert das
  Profil `TRIAL_NOT_COMMISSIONED` und die Konsole.
- **Private Kette:** `FermentationApplication::tickControlChain()` (aufgerufen aus `update()` und
  aus `clearThermalSafetyConfiguration()`, jeweils unter `applicationCallSerializer_`) baut die
  Evidenz je Tick neu, wertet den Interlock inklusive Firmware-Temperaturschutz (S6) aus und ruft
  `tickActuatorPlan(...)`. Das Ergebnis (`ActuatorPlanTickResult`: Status, Grund, Richtung,
  `outerFanEnabled`, `innerFanEnabled`, Admission, `acceptedCommandSequence`) und das Ergebnis der
  letzten Reglerauswertung (`TemperatureControlResult` mit optionaler `ControlRequest`: Identität,
  Richtung, `timeQuote`) werden **verworfen**; weder die Application noch das Web noch die Treiber
  (`EspIdfBinaryOutputSink`, `EspIdfSharedEnableBridge`, keine `ESP_LOG`) stellen den Zustand nach
  aussen bereit.
- **Treiber ohne Rückmeldung:** `ActuatorPlanSinkDriver::apply(const ActuatorPlanTickResult&)`
  liefert `void`; die Sinks liefern nur `setEnabled(bool)` an den Treiber. Eine nachgelagerte
  Ablehnung (zum Beispiel Aussenlüfter) ist für die Application nicht sichtbar.
- **Kettenlebenszyklus:** die Kette entsteht in `buildControlChain()` und endet in
  `teardownControlChain()` (Ersatz des Persistenz-Koordinators, `begin()`-Wiederholung, Abbau);
  `tickControlChain()` kehrt ohne Kette, ohne Laufzustand oder ohne Zeitquelle zurück.
- **Trial-Harness** (`main/r1_control_trial_harness.cpp`): protokolliert Rohwerte, Thermalstatus,
  Plannerparameter und `R1_TRIAL_STATUS` (Lifecycle, Fault, `run_active`), nimmt nur
  Parameter-Konsolenbefehle an und steuert nie einen Aktor. Kein Planner-Tick, keine Richtung, kein
  Lüfterzustand, keine Nachlauf-Frist.
- **Planner:** Aussenlüfter bei aktiver Richtung mit konfigurierbarem Nachlauf, Innenlüfter während
  der temperaturgeregelten Phase mit konfigurierbarem Nachlauf (`ACTUATOR_TIMING.md`),
  Nachlauf-Deadlines absolut und überlaufsicher.
- **Parameter:** Planner- und Thermalwerte entstehen zur Laufzeit über die Konsole; PI-Parameter und
  Sensorqualität sind Kompilierzeitwerte im Trial-Profil (`r1_control_trial_profile.hpp`), jeweils
  `PROPOSAL_NOT_APPROVED`.

## 3. Gap-Matrix C1

Spalten: Bestand | kanonischer digitaler Nachweis (Acceptance-ID) | Testfunktionen (nur Namen
einzelner Funktionen, keine eigenen Acceptance-IDs) | tatsächlich fehlender Software-Nachweis |
externe Voraussetzung. „Keiner“ heisst: kein Softwaredelta nötig; nichts wird wiederholt.

| C1-Element (R1-Plan §8) | Bestand | Kanonischer Nachweis | Testfunktionen | Fehlender Software-Nachweis | Externe Voraussetzung |
|---|---|---|---|---|---|
| Programmstart nur mit Regelbereitschaft (Admission G4), Prepare und Confirm | S2 in `FermentationApplication` | SIM-R1-S2 | `test_s2_start_admission_matrix`, `test_s2_state_jump_between_prepare_and_confirm_is_refused` | keiner | Werte aus G-P1 (#35) |
| C1-Parameter inkl. Thermalkonfiguration; Anbindung nur über einen Aufruf | Trial-Profil, strikter Konsolenparser, Planner-Writer, Release-Guards | SIM-R1-S3-S5, SIM-218-00 | Suiten `test_r1_trial_profile_and_commands`, `test_actuator_planner_writer`, `test_control_sensor_evidence`, `test_peltier_composition_guard` | keiner | Ownerfreigabe der Werte (G-P1), Trial-Image-Flash (G-T): #35 |
| Echte `ControlRequest` | Orchestrator `evaluateTemperatureControl` | SIM-218-01 | `test_sim_218_01_positive_chain_and_stop` | **Diagnose am Gerät** (§4): das Ergebnis ist nirgends sichtbar | G-C1, qualifizierte Fachperson |
| Planner→Driver-Signale (Richtung, Aussenlüfter vor Richtung, Bridge-Logik); verweigerter Aussenlüfter | `ActuatorPlanSinkDriver`, `SharedEnableBridgeSink` | SIM-218-01, SIM-218-02 (Aussenlüfter-EIN verweigert: Peltier AUS, Richtung nie ohne Aussenlüfter), SIM-33-01, SIM-33-02 | `test_sim_218_04_refused_outer_fan_blocks_peltier`, `test_actuator_plan_sink_driver` | Diagnose am Gerät (§4); eine **Treiberrückmeldung existiert nicht** (`apply()` liefert `void`) und wird nicht eingeführt | Leistungspfad nachweislich stromlos und BTS7960-Logik angeschlossen: externe Fachpersonenaufgabe (#33) |
| Innen-/Aussenlüfterzustände | Planner-Phasen, Sinks OUT1/OUT2 | SIM-218-01; `HW-32-04/-05` `PASS` (Einzelpegel, nicht wiederholt) | `test_fans_follow_physical_output_and_independent_inner_phase`, `test_off_portion_matrix_against_physical_output_and_outer_fan` | Diagnose am Gerät (§4) | integrierter Lauf (G-C1) |
| Aussenlüfter-Nachlauf bei Stop und bei Trip | Planner-Nachlauf, endgültiger Abbau | SIM-218-01 (STOP, Nachlauf endet), SIM-218-03 (normaler Lauf-STOP behält den Nachlauf, Abbau beendet ihn), SIM-R1-S6 (Nachlauf planmässig) | `test_sim_218_08_final_teardown_ends_open_fan_run_on`, `test_repulse_during_outer_fan_postrun_holds_fan_without_restart`, `test_force_stop_creates_and_honors_inner_fan_deadline`, `test_s6_trip_keeps_the_planner_outer_fan_run_on` | Diagnose der Frist am Gerät (§4) | Ownerwerte für die Nachlaufzeiten (#35); physische Beobachtung |
| Fail-closed bei Sensorverlust und veralteter Evidenz | Interlock, Qualitätspipeline | SIM-218-02 (Kühlkörpersensor fällt aus, keine frische Evidenz) | `test_sim_218_02_cooling_sensor_failure_locks_peltier`, `test_sim_218_03_stale_evidence_locks_peltier` | keiner | physische Sensortrennung ist Fehlerinjektion durch die Fachperson (vollständiger Katalog #36) |
| Fail-closed bei Trip (Firmware-Temperaturschutz S6) | `ThermalSafetySupervisor`, `FaultCode 0x0601` | SIM-R1-S6 | `test_thermal_safety_supervisor` (24 Fälle), `test_s6_*` | keiner | Thermalgrenzen vom Owner (G-P1); unabhängige Schutzebene ist C2-Vorbedingung |
| Produkt-Default, Neustart und Abbau fail-closed | `attachActuationPorts`, `shutdownOutputs`, `begin()` | SIM-218-03 (Produkt-Default, Abbau), SIM-218-02 (Neustart mit altem `Applied`, unsicherer Persistenzzustand, Fault-Phase), SIM-218-00 | `test_sim_218_09_product_default_is_fail_closed`, `test_sim_218_10_no_ports_no_chain_and_late_attach_rejected`, `test_sim_218_07_rebegin_tears_down_and_never_reactivates`, `test_sim_218_05_unsafe_persistence_locks_peltier`, `test_sim_218_06_fault_phase_locks_peltier` | keiner | – |
| Summer | – | – | – | – | `NOT_REQUIRED_R1` (Ownerentscheid D7), kein `PASS` |

**Ergebnis der Bestandsaufnahme (begrenzt).** Soweit die kanonischen Nachweise reichen (digitale
Host-Nachweise der Software, Testfixtures statt Produktwerte, keine Hardware), fehlt in der
Software für die C1-Elemente kein weiterer Logik- oder Sicherheitsnachweis. Das ist keine Aussage
über die Sicherheit des integrierten Aufbaus; **alle physischen Nachweise bleiben offen** (§6).
Es fehlt allein die Möglichkeit, das berechnete Ergebnis der Kette am laufenden Gerät auszulesen
(§4). Die Hauptabhängigkeit ist #35: ohne vom Owner freigegebene PI-, Planner-, Thermal- und
Sensorqualitätswerte (G-P1) ist C1 nicht ausführbar; die Zahlen im Trial-Profil sind
`PROPOSAL_NOT_APPROVED` und werden hier weder bewertet noch ersetzt.

## 4. Softwaredelta: C1-Diagnose der berechneten Kettenergebnisse (D1 = A, entschieden)

Ownerentscheid: D1 = A (`D1_OWNER_DECISION=ACCEPTED`); Variante B entfällt. Das ist keine
Implementierungsfreigabe: sie folgt erst nach bestandener Fix Verification dieser Revision und
Freigabe der exakten Plan-SHA.

### 4.1 Aussagegrenze: Diagnose, kein Nachweis

Es gibt genau drei Kategorien, nur die ersten beiden werden ausgegeben:

- **berechnet:** die Ergebnisse, die der vorhandene Code im Tick selbst erzeugt (Interlock-Urteil,
  Ergebnis der Reglerauswertung, `ActuatorPlanTickResult`) und die an `ActuatorPlanSinkDriver::apply`
  übergeben werden. Alle Ausgabefelder tragen diese Bedeutung und heissen entsprechend.
- **unbekannt:** kein Tick seit Aufbau der Kette, keine Kette, keine Auswertung in dieser Kette.
  Unbekannt wird nie als Wert oder als Erfolg dargestellt.
- **bestätigt:** existiert nicht. `apply()` liefert `void`; die Application erfährt nicht, ob ein
  Sink ablehnt. Es wird **keine** neue Treiberrückmeldung, keine neue Steuerungsfunktion und kein
  Eingriff in Planner, Interlock oder Treiber eingeführt. Die Ausgabe enthält die feste Angabe
  `driver=unconfirmed`. Die Diagnose behauptet nie einen physischen Ausgangszustand; ein
  physischer Nachweis bleibt externe Aufgabe der Fachperson.

### 4.2 Wertetyp, Gültigkeit und Lebensdauer

`FermentationApplication::actuationObservation()` liefert eine **Kopie** (`std::optional<
ActuationObservation>`, keine Zeiger in die Kette) und nimmt wie die anderen Getter
`applicationCallSerializer_` in Anspruch. Geschrieben wird der Wert ausschliesslich am Ende von
`tickControlChain()` (dort bereits unter derselben Serialisierung), aus bereits berechneten
Ergebnissen; die Abfrage ändert nichts.

Inhalt (nur Werte bestehender Ergebnisse, keine Parameter, keine Grenzwerte):

- Kennung: `chainEpoch` (zählt `buildControlChain()`), `tickSequence`, `observedAtMillis`.
- Tick-Urteile: Interlock-Urteil `ActuatorSafetyGateStatus`, Thermalstatus.
- Plan (aus `ActuatorPlanTickResult`): Status, Grund, angewandte Richtung, `outerFanEnabled`,
  `innerFanEnabled`, `counterDirectionConfirming`, `admissionOutcome`, `acceptedCommandSequence`,
  `watchdogFaultActive`; offene Nachlauf-Fristen von Aussen- und Innenlüfter (verbleibende
  Millisekunden zur Tickzeit aus `ActuatorPlanner::state()`, sonst leer).
- Reglerauswertung (**optional**, nur wenn in dieser Kette bereits ausgewertet wurde): Zeitpunkt,
  Status, Grund, Luftlimit-Zustand und, falls vorhanden, die `ControlRequest` (Sequenz, Richtung,
  `timeQuote`).
- `transitionCount` (§4.4).

**Gültigkeit.** `std::nullopt`, solange kein Tick seit dem Aufbau der Kette abgeschlossen wurde;
`buildControlChain()` und `teardownControlChain()` (Abbau, `begin()`-Wiederholung, Ersatz des
Persistenz-Koordinators) setzen den Wert zurück; ein Tick, der vor der Auswertung zurückkehrt (keine
Kette, kein Laufzustand, keine Zeitquelle), löscht ihn. Ein Lebenszykluswechsel erzeugt keinen
Sonderfall: jeder Tick schreibt den dann berechneten Stand, einschliesslich `Idle`-/`Unconfigured`-
Ergebnissen. Die Reglerauswertung wird beim Aufbau der Kette gelöscht und nur bei einer neuen
Auswertung ersetzt; sie trägt ihren eigenen Zeitpunkt und gilt nie als „aktuell“ eines späteren
Ticks. Es wird kein veralteter Wert als aktuell ausgegeben: jeder Wert trägt seine Zeit, der Leser
bildet das Alter bei der Ausgabe aus der Zeitquelle, und die Ausgabe nennt, ob seit der letzten
Ausgabe Ticks abgeschlossen wurden (§4.3). Es gibt keine Schwelle, ab der etwas als „veraltet“ oder
„aktuell“ gilt.

**Produkt-Default und `nullopt`.** `nullopt` bedeutet „keine Kette oder noch kein Tick“, nicht
„unkonfiguriert“. Der Produkt-Default besitzt eine angehängte, aber unkonfigurierte Kette
(SIM-218-03): nach dem ersten Tick ist die Beobachtung vorhanden und zeigt Plan
`Unconfigured`/`NoCommissioning` und **keine** Reglerauswertung (ohne Sensorqualitätskonfiguration
entsteht keine frische Evidenz); ist die Auswertung vorhanden, aber `Unavailable`/`NoCommissioning`,
wird sie als solche ausgegeben. Weder Wertetyp noch Ausgabe haben ein Feld oder Wort für „ok“ oder
„erfolgreich“.

**Aussage zur `ControlRequest`.** Sie wird nicht aus Status und Grund abgeleitet. Eine
`ControlRequest` gilt in der Diagnose nur als „vom Planner angenommen“, wenn die Reglerauswertung
eine Anforderung mit Sequenz *s* enthält **und** `admissionOutcome == Accepted` **und**
`acceptedCommandSequence == s` im selben Tick berechnet wurden; die Ausgabe nennt beide Sequenzen und
`request_match=0|1`. Auch das heisst nicht, dass der Treiber sie umgesetzt hat.

### 4.3 Begrenzte Ausgabe im Trial-Harness

- Die Zeile `R1_TRIAL_CHAIN` entsteht **nur** in `logStatus()` und damit im bestehenden
  Status-Raster (`kStatusPeriodMs` = 5000 ms). Keine Zusatzzeile bei Änderung, keine Ausgabe je
  Tick, keine Ereigniswarteschlange, keine neue Task.
- Zeitstempel und fortlaufende Zeitwerte (Alter, verbleibende Frist, `observedAtMillis`) sind
  **kein** Änderungskriterium und lösen nie eine Ausgabe aus: die Ausgaberate ist durch das Raster
  bestimmt.
- Inhalt: `epoch`, `tick_seq`, `ticks_since_last`, `transitions_since_last`, `age_ms`, Interlock-
  Urteil, Thermalstatus, Auswertung (oder `eval=none`), `request_seq`, `accepted_seq`,
  `request_match`, Plan-Status/-Grund, Richtung, Aussen-/Innenlüfter, Nachlauf-Fristen,
  `driver=unconfirmed`. Ohne Beobachtung: `R1_TRIAL_CHAIN state=none` mit Epoche.
- Der Formatierer ist eine reine Funktion im Header des Trial-Profils (nativ testbar), schreibt in
  einen Puffer von höchstens **256 Byte** einschliesslich Abschluss und enthält keine
  Parameterwerte.
- **Grenze des Nachweises:** die Ausgabe ist eine Stichprobe im 5-s-Raster. Zustandswechsel zwischen
  zwei Ausgaben werden nur gezählt, nicht beschrieben; Kurzzustände können fehlen, und auch Zeilen
  des UART-Mitschnitts können verloren gehen. Es gibt keine lückenlose Ereigniserfassung und
  keine Aussage über Zustände zwischen den Ausgaben.

### 4.4 Zustandswechsel, Speicher- und Stack-Grenzen

- **Wechselzähler:** `transitionCount` steigt in `tickControlChain()` genau dann, wenn sich der
  **semantische Schlüssel** gegenüber dem vorherigen Tick ändert: Interlock-Urteil, Thermalstatus,
  Plan-Status/-Grund/-Richtung/-Lüfterfreigaben/-Gegenrichtungsbestätigung/-Admission,
  Watchdog-Fehler, Vorhandensein und Status/Grund/Luftlimit/Richtung der Reglerauswertung und der
  `ControlRequest`. **Nicht** im Schlüssel: alle Zeiten, Sequenznummern, Quoten, Fristen und
  der Zähler selbst. Zeitliches Fortschreiten bei gleichem Zustand erzeugt keinen Wechsel.
- **Obergrenzen:** `sizeof(ActuationObservation)` höchstens **192 Byte** (`static_assert`); genau
  eine Instanz und ein Schlüssel in der Application, kein Verlauf, keine Warteschlange; der
  Ausgabepuffer ist statischer Speicher ausserhalb des `app_main`-Stackframes; der Harness
  wächst um höchstens **32 Byte** (Zähler der letzten Ausgabe); in `app_main` entsteht kein neuer
  automatischer Puffer. Der tatsächliche Zuwachs wird gemessen und im Nachweis genannt (T32-07).
  Eine Stack-Reserve wird nur am Gerät gemessen und hier nicht behauptet; der in #192
  dokumentierte Vergleichswert wird weder verändert noch neu interpretiert. Keine allgemeine
  RAM-Optimierung.

Nicht Teil des Deltas: Änderungen an Planner, Interlock, Treibern, Zeiten, Grenzwerten, Persistenz,
Web, lokaler UI, RAM-Gates, eine Treiberrückmeldung und jede Steuerungsfunktion.

## 5. Umsetzungsschnitte, Tests und Nachweise

Schnitte nach Freigabe: **A** Application (Wertetyp, Schreiben im Tick, Zurücksetzen, Zähler, Getter),
**B** Trial-Harness und Formatierer, **C** Nachweise und Dokumentation (`ACCEPTANCE_TESTS.md`: neue
kanonische Zeile `SIM-32-06`, `HW-R1-C1` bleibt `NOT_RUN`; Evidence; `ROADMAP.md`). Bestehende
Fixtures und Testorte werden wiederverwendet; kein neues Testframework.

| ID | Prüfung | Ort |
|---|---|---|
| T32-01 | Positiv: die Beobachtung gleicht dem im selben Tick berechneten Stand: Start mit angenommener `ControlRequest` (`request_match`), Aussenlüfter vor Richtung, STOP mit Nachlauf-Frist und deren Ende, Trip mit Nachlauf (SIM-218-01, SIM-R1-S6) | `test_r1_control_chain_integration` (bestehende Fixtures) |
| T32-02 | Negativ, je mit der Aussage der Diagnose: (a) vor dem ersten Tick und ohne Kette `nullopt`; (b) nach Abbau, `begin()`-Wiederholung und Ersatz des Koordinators `nullopt` bis zum ersten neuen Tick, Epoche erhöht (SIM-218-03, SIM-218-02); (c) Tick ohne Laufzustand löscht den Wert; (d) Produkt-Default mit angehängter, unkonfigurierter Kette (SIM-218-03): nach dem ersten Tick vorhanden, Plan `Unconfigured`, keine Reglerauswertung, Ausgabe ohne Erfolgswort, nicht gleich `nullopt`; (e) verweigerter Aussenlüfter (SIM-218-02): die Beobachtung bleibt der berechnete Planstand und trägt weiter `driver=unconfirmed`; es erscheint keine Ablehnung als Tatsache; (f) Sensorausfall und veraltete Evidenz (SIM-218-02): keine neue `ControlRequest`, Alter der Auswertung wächst, kein Wert gilt als aktuell; (g) Reglerauswertung eines früheren Ticks bleibt mit ihrem Zeitpunkt gekennzeichnet | ebenda |
| T32-03 | Rein lesend und serialisiert: die Abfrage ändert weder `tickSequence` noch Sink-Aufrufe, Persistenz oder Planner; Tickfolge und Sink-Aufrufe sind mit und ohne Abfrage identisch; der Getter nimmt die Application-Serialisierung wie die übrigen Getter | ebenda |
| T32-04 | Wechselzähler: Zeitfortschritt bei gleichem Zustand ohne Wechsel (viele Ticks, lange Zeit); jeder Zustandswechsel genau ein Wechsel; Sequenz-, Quoten- und Fristwerte verändern den Schlüssel nicht; Zählerüberlauf (u32) ohne Folgefehler | ebenda |
| T32-05 | Formatierer: Puffer höchstens 256 Byte ohne Abschneiden von Pflichtfeldern, alle Enumerationswerte, `state=none`, `eval=none`, `request_match` nur bei gleichen Sequenzen, feste Angabe `driver=unconfirmed`, kein Parameterwert, unbekannte Enumerationswerte nachvollziehbar | `test_r1_trial_profile_and_commands` |
| T32-06 | Guards: der Harness ruft nirgends Aktor- oder Planner-Schreibfunktionen; Release-Profil und Bibliotheken enthalten weder Harness noch Zeile; der Wertetyp enthält keine Parameter- oder Grenzwertfelder (SIM-218-00 und die Release-Guards erweitert) | `test_peltier_composition_guard`, `test_r1_trial_profile_and_commands`, `check_architecture_boundaries.py` |
| T32-07 | Builds `esp32_bringup`, `esp32_release` und Trial-Build: Flash- und statischer DRAM-/IRAM-Unterschied gegen `ba5835b`; `sizeof(ActuationObservation)` ≤ 192 B und `sizeof`-Zuwachs des Harness ≤ 32 B berichtet; keine neuen Puffer im `app_main`-Frame (Quellprüfung); keine Stack-Reserve ohne Gerätemessung behauptet | Build-Skripte, `build_report.py` |

Gezielte Native-Läufe: die genannten Suiten und die direkt betroffenen Konsumenten
(`test_actuator_planner`, `test_actuator_plan_sink_driver`, `test_thermal_safety_supervisor`,
`test_temperature_control`). Builder-Self-Check; vollständiger Pre-Ready-Lauf nur nach Review und
Owneranweisung.

## 6. Externe, ausstehende Voraussetzungen (nicht Teil dieses Plans)

Alles Folgende ist `NOT_RUN`/`NOT_GRANTED` und bleibt Aufgabe des Owners bzw. einer qualifizierten
erwachsenen Fachperson; dieser Plan veranlasst nichts davon und enthält keine Anleitung dafür.
Die Diagnose aus §4 ersetzt keinen dieser Punkte.

- `G-P1` (C1-Parameter inkl. Thermalschutzkonfiguration, Ownerwerte: #35), `G-T` (Trial-Image und
  Hash-gebundener Flash), `G-C1` (physische Freigabe).
- Physische Bestätigung, dass der Peltier-Leistungspfad stromlos ist und dass die BTS7960-Logik
  angeschlossen ist (Hardwarescope #33, Sicherheitsbeurteilung der Fachperson).
- Physische Beobachtung von Innen-/Aussenlüfter und Nachlauf im integrierten Lauf sowie jede
  physische Fehlerinjektion (Sensorverlust).
- Auswertung des C1-Ergebnisses und der Abschlussentscheid zu #32 beim Owner. #32 gilt weiter erst
  nach nachgewiesener produktiver Lüfterfunktion und Aussenlüfter-Nachlauf im integrierten
  Regelversuch als fachlich abschliessbar; `HW-32-04/-05` werden nicht wiederholt.

## 7. Abgrenzung zu anderen Issues

| Issue | Abgrenzung |
|---|---|
| #33 | BTS7960, Leistungspfad, C2, `HW-33-01` bis `-05`; hier nur die Logikseite im Leistungspfad-stromlosen C1 |
| #34 / #35 | Sensorvergleich, Parameter und Grenzen (G-P1/G-P2), Trial-Werte `PROPOSAL_NOT_APPROVED`; produktiver Fault-Reset |
| #36 / #37 | vollständige Fehlerinjektion, Boot/Reset/Brownout-Matrix, Dauerlauf, Abnahme |
| #106 | Aktorplaner-Produktivwerte und Recovery-Bindung, an #35 gebunden |
| Summer | `NOT_REQUIRED_R1`, kein Treiber, keine Muster, kein `PASS` |

## 8. Entscheidungen, Gates, Risiken

- **D1 = A: entschieden** (Owner, `D1_OWNER_DECISION=ACCEPTED`), in §4 konsolidiert. Keine weitere
  Entscheidung zu Parametern; sie sind nicht Gegenstand dieses Plans.
- **Risiken:** (1) die Diagnose wird als Safety- oder Hardwarenachweis missverstanden: sie zeigt
  berechnete Software-Ergebnisse ohne Treiberbestätigung, ist nur Diagnose ohne Eingriff und ersetzt
  weder Schutzebene noch Fachpersonenbeurteilung noch einen physischen Nachweis; (2) Stichprobenlücken
  im 5-s-Raster (§4.3); (3) der Wertetyp wächst: durch `static_assert` auf 192 B begrenzt; (4) die
  zusätzliche Ausgabe belastet Stack oder Log: nur im Raster, statischer Puffer, Messung in T32-07;
  (5) C1 bleibt ohne G-P1-Werte nicht ausführbar, unabhängig vom Softwaredelta.
- **Gates danach:** Fix Verification dieser Revision, Freigabe der exakten Plan-SHA, Umsetzung nur
  des freigegebenen Deltas, Builder-Self-Check, Independent Review, Pre-Ready nur auf
  Owneranweisung. Kein Flash, kein Gerätezugriff, `ACTUATOR_RELEASE=NO`.
