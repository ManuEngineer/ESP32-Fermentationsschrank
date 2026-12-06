# Issue #32 – Stufe C1: Planungsschnitt zur integrierten Lüfter- und Regelkette (Plan, Revision 1)

Status: **Plan zur Review und Ownerfreigabe der exakten Plan-SHA.** Hardwarefreie Planung und
Bestandsaufnahme. Keine Implementierung, kein Image, kein Flash, keine Gerätearbeit und keine
Aktoraktivierung vor Freigabe. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2` bleibt separat,
`REAL_PELTIER_TEST=NOT_RUN`.

## 0. Kontextbaseline und Quellen

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: ba5835b2b12d0d89c44048c4fab823a014e39e74   (Merge PR #223)
CONTEXT_HEAD_SHA: ba5835b2b12d0d89c44048c4fab823a014e39e74       (Branch agent/issue-32-c1-plan vor diesem Plan)
CONTEXT_PLAN_SHA: NONE (dieser Plan ist noch nicht freigegeben)
CONTEXT_REFRESH_MODE: INCREMENTAL
CONTEXT_DELTA: Bestandsaufnahme Application-/Planner-/Treiberkette gegen den C1-Scope aus dem
               Nachtrag 2026-12-05; #223 gemergt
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
- **Private Kette:** `FermentationApplication::tickControlChain()` baut die Evidenz je Tick neu,
  wertet den Interlock inklusive Firmware-Temperaturschutz (S6) aus und ruft
  `tickActuatorPlan(...)`. Das Ergebnis (`ActuatorPlanTickResult`: Status, Grund, Richtung,
  `outerFanEnabled`, `innerFanEnabled`, Admission) wird **verworfen**; weder die Application noch
  das Web noch die Treiber (`EspIdfBinaryOutputSink`, `EspIdfSharedEnableBridge`, keine `ESP_LOG`)
  stellen den Zustand nach aussen bereit.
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

Spalten: Bestand | digitaler Nachweis | tatsächlich fehlender Software-Nachweis | externe
Voraussetzung. „Keiner“ heisst: kein Softwaredelta nötig; nichts wird wiederholt.

| C1-Element (R1-Plan §8) | Bestand | Digitaler Nachweis | Fehlender Software-Nachweis | Externe Voraussetzung |
|---|---|---|---|---|
| Programmstart nur mit Regelbereitschaft (Admission G4), Prepare und Confirm | S2 in `FermentationApplication` | SIM-R1-S2 (`test_r1_control_chain_integration`: Admissionmatrix, Zustandssprung) | keiner | Werte aus G-P1 (#35) |
| C1-Parameter inkl. Thermalkonfiguration | Trial-Profil, strikter Konsolenparser, Planner-Writer, Release-Guards | SIM-R1-S3-S5 (`test_r1_trial_profile_and_commands`, `test_actuator_planner_writer`, `test_control_sensor_evidence`) | keiner | Ownerfreigabe der Werte (G-P1), Trial-Image-Flash (G-T): #35 |
| Echte `ControlRequest` | Orchestrator `evaluateTemperatureControl` | SIM-218-01 | **Gerätebeobachtbarkeit** (§4): das Ergebnis ist am Gerät nirgends sichtbar | G-C1, qualifizierte Fachperson |
| Planner→Driver-Signale (Richtung, Aussenlüfter vor Richtung, Bridge-Logik) | `ActuatorPlanSinkDriver`, `SharedEnableBridgeSink` | SIM-218-01/-04, SIM-33-01/-02, `test_actuator_plan_sink_driver` | Gerätebeobachtbarkeit (§4) | Leistungspfad nachweislich stromlos und BTS7960-Logik angeschlossen: externe Fachpersonenaufgabe (#33) |
| Innen-/Aussenlüfterzustände | Planner-Phasen, Sinks OUT1/OUT2 | `test_fans_follow_physical_output_and_independent_inner_phase`, `test_off_portion_matrix_...`, SIM-218-01; `HW-32-04/-05` `PASS` (Einzelpegel, nicht wiederholt) | Gerätebeobachtbarkeit (§4) | integrierter Lauf (G-C1) |
| Aussenlüfter-Nachlauf bei Stop | Planner-Nachlauf, endgültiger Abbau | SIM-218-01, SIM-218-08, `test_repulse_during_outer_fan_postrun_...`, `test_force_stop_creates_and_honors_inner_fan_deadline`, `test_s6_trip_keeps_the_planner_outer_fan_run_on` | Beobachtbarkeit der Frist (§4) | Ownerwerte für die Nachlaufzeiten (#35); physische Beobachtung |
| Fail-closed bei Sensorverlust | Interlock, Qualitätspipeline | SIM-218-02 (Kühlkörpersensor fällt aus), SIM-218-03 (veraltete Evidenz) | keiner | physische Sensor-Trennung ist Fehlerinjektion durch die Fachperson (vollständiger Katalog #36) |
| Fail-closed bei Trip (Firmware-Temperaturschutz S6) | `ThermalSafetySupervisor`, `FaultCode 0x0601` | SIM-R1-S6 (`test_thermal_safety_supervisor` 24 Fälle, `test_s6_*`) | keiner | Thermalgrenzen vom Owner (G-P1); unabhängige Schutzebene ist C2-Vorbedingung |
| Ausgangssicherheit beim Anhängen, Neustart und Abbau, Produkt-Default fail-closed | `attachActuationPorts`, `shutdownOutputs` | SIM-218-00, SIM-218-07, SIM-218-09, SIM-218-10, ausserdem SIM-218-05/-06 (unsicherer Persistenzzustand, Fault-Phase sperren den Peltier) | keiner | – |
| Summer | – | – | – | `NOT_REQUIRED_R1` (Ownerentscheid D7), kein `PASS` |

**Ergebnis der Bestandsaufnahme:** Die Kettenlogik ist für alle C1-Elemente digital bewiesen. Es
fehlt **kein** Logik- oder Sicherheitsnachweis. Es fehlt allein die Möglichkeit, das Ergebnis der
Kette am laufenden Gerät zu beobachten (§4). Die Hauptabhängigkeit ist #35: ohne vom Owner
freigegebene PI-, Planner-, Thermal- und Sensorqualitätswerte (G-P1) ist C1 nicht ausführbar; die
im Trial-Profil stehenden Zahlen sind `PROPOSAL_NOT_APPROVED` und werden hier weder bewertet noch
ersetzt.

## 4. Einziges geplantes Softwaredelta: C1-Beobachtbarkeit (Entscheidung D1)

**Befund.** Der Trial-Plan verlangt als C1-Nachweis „echte `ControlRequest`, Planner→Driver-
Signale, Innen-/Aussenlüfterzustände, Aussenlüfter-Nachlauf“. Verifiziert ist: das Tick-Ergebnis
wird in `tickControlChain()` verworfen, kein Treiber und keine Harness-Ausgabe zeigt Richtung,
Lüfterfreigaben, Interlock-Urteil oder Nachlauf-Fristen. Am Gerät wäre nur die Lüfterdrehung selbst
sichtbar; eine `ControlRequest`, der angeforderte Richtungswunsch bei stromlosem Peltier-Pfad und
die Nachlauf-Frist wären nicht belegbar. Das ist kein Logikfehler, aber ohne Delta wäre ein
C1-Ergebnis nicht auswertbar.

**Delta (nur wenn D1 = A).** Schreibfrei, nur lesend, ohne neue Bedienoberfläche:

1. **Schnitt A – Application:** `FermentationApplication::actuationObservation()` liefert einen
   kleinen Wertetyp mit dem zuletzt in `tickControlChain()` berechneten Stand (Tickzeit, Interlock-
   Urteil `ActuatorSafetyGateStatus`, Regelstatus und -grund der letzten Auswertung, Plan-Status,
   -Grund, angewandte Richtung, `outerFanEnabled`, `innerFanEnabled`, offene Nachlauf-Fristen aus
   `ActuatorPlanner::state()` relativ zur Tickzeit) und `std::nullopt` ohne angehängte Kette. Die
   Werte werden aus bereits vorhandenen Ergebnissen kopiert; keine neue Entscheidung, kein neuer
   Vertrag, kein Eingriff in Reihenfolge, Zeiten oder Interlock. Grösse über `static_assert`
   begrenzt.
2. **Schnitt B – Trial-Harness:** eine zusätzliche Statuszeile `R1_TRIAL_CHAIN` (bei Änderung und im
   bestehenden Status-Raster, kein Zeilenfluss je Tick). Der reine Formatierer liegt im
   bestehenden Header des Trial-Profils und ist nativ testbar. Das Release-Profil enthält weder
   Harness noch Aufrufer (bestehende Guards bleiben).
3. **Schnitt C – Nachweise und Dokumentation:** `ACCEPTANCE_TESTS.md` (Zeilen für den Schnitt,
   `HW-R1-C1` bleibt `NOT_RUN`), Evidence unter `docs/audits/`, `ROADMAP.md`.

**Alternative (D1 = B, kein Softwaredelta):** C1 bleibt wie dokumentiert; die Auswertung beschränkt
sich auf die physische Beobachtung der Lüfter und die bestehenden Zeilen. `ControlRequest`,
Richtungswunsch und Nachlauf-Frist bleiben dann unbelegt; das ist für den Abschluss von #32 und für
die Aussage „Planner→Driver-Signale“ ein Nachweisverzicht, den der Owner ausdrücklich akzeptiert.
**Empfehlung: A**, weil nur so die im Plan geforderten C1-Nachweise am Gerät überhaupt entstehen
können und die Änderung klein, lesend und nur im Trial-Build sichtbar ist.

Nicht Teil des Deltas: Änderungen an Planner, Interlock, Treibern, Zeiten, Grenzwerten, Persistenz,
Web, lokaler UI oder RAM-Gates.

## 5. Tests und Nachweise (nur bei D1 = A)

| ID | Prüfung | Ort |
|---|---|---|
| T32-01 | Der Beobachtungswert gleicht in den bestehenden Szenarien dem Tick-Ergebnis: positiver Start und Stop mit Nachlauf (SIM-218-01), Sensorausfall (SIM-218-02), verweigerter Aussenlüfter (SIM-218-04), S6-Trip mit Nachlauf, endgültiger Abbau (SIM-218-08); `std::nullopt` ohne Kette und im Produkt-Default (SIM-218-09/-10) | `test_r1_control_chain_integration` (bestehende Fixtures) |
| T32-02 | Die Beobachtung ist rein lesend: keine Seiteneffekte auf Tick, Sinks, Persistenz; Tickfolge und Sink-Aufrufe mit und ohne Abfrage identisch | ebenda |
| T32-03 | Zeilenformatierer: alle Enumerationswerte, begrenzter Puffer ohne Abschneiden von Pflichtfeldern, unbekannte Werte nachvollziehbar, kein Parameterwert im Text | `test_r1_trial_profile_and_commands` |
| T32-04 | Guards: Harness ruft nirgends Aktorfunktionen; Release-Profil und Bibliotheken kennen weder Profil noch Zeile (bestehende Release-Guards und SIM-218-00 erweitert) | ebenda, `check_architecture_boundaries.py` |
| T32-05 | Builds `esp32_bringup`, `esp32_release`, Trial-Build: Flash- und statischer RAM-Unterschied gegen `ba5835b` berichtet; Strukturgrösse `static_assert` | Build-Skripte, `build_report.py` |

Gezielte Native-Läufe: die genannten Suiten und die direkt betroffenen Konsumenten
(`test_actuator_planner`, `test_actuator_plan_sink_driver`, `test_thermal_safety_supervisor`).
Vollständiger Pre-Ready-Lauf nur nach Review und Owneranweisung.

## 6. Externe, ausstehende Voraussetzungen (nicht Teil dieses Plans)

Alles Folgende ist `NOT_RUN`/`NOT_GRANTED` und bleibt Aufgabe des Owners bzw. einer qualifizierten
erwachsenen Fachperson; dieser Plan veranlasst nichts davon und enthält keine Anleitung dafür:

- `G-P1` (C1-Parameter inkl. Thermalschutzkonfiguration, Ownerwerte: #35), `G-T` (Trial-Image und
  Hash-gebundener Flash), `G-C1` (physische Freigabe).
- Physische Bestätigung, dass der Peltier-Leistungspfad stromlos ist, und dass die BTS7960-Logik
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

- **D1 (Owner):** Softwaredelta „C1-Beobachtbarkeit“ (A, empfohlen) oder kein Softwaredelta (B).
  Mit Freigabe der Plan-SHA ohne weitere Angabe gilt A. Wählt der Owner B, wird dieser Plan
  konsolidiert, es entsteht keine Implementierung.
- Keine weitere Entscheidung zu Parametern; sie sind nicht Gegenstand dieses Plans.
- **Risiken:** (1) die Beobachtung wird als Safety-Nachweis missverstanden: sie ist nur
  Diagnoseausgabe ohne Eingriff und ersetzt weder Schutzebene noch Fachpersonenbeurteilung;
  (2) der Wertetyp wächst: durch `static_assert` begrenzt; (3) Zeilenfluss im Trial-Log: nur bei
  Änderung und im bestehenden Raster; (4) C1 bleibt ohne G-P1-Werte nicht ausführbar, unabhängig
  vom Softwaredelta.
- **Gates danach:** Builder-Self-Check, Independent Review, Pre-Ready nur auf Owneranweisung. Kein
  Flash, kein Gerätezugriff, `ACTUATOR_RELEASE=NO`.
