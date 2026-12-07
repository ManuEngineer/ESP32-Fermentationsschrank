# Issue #35 – Planungsschnitt: Auflösung der zirkulären Abhängigkeiten #32/#33, #34, #35 (Plan, Revision 3)

Status: **Plan zur Review und Ownerfreigabe der exakten Plan-SHA. Reiner Dokumentationsschnitt, keine Implementierung.**
Auftrag: „PR #224 – Scopeabschluss und Weiterplanung #35“ (Owner-Vorlage 2026-12-07, Abschnitt Weiterplanung) und „PR #225 – Korrekturdelta Plan Rev. 1“ (Review-HEAD `e75c4d2c7baa4cfdd7a6fb90a43cc33c0ddf84ac`, Korrekturen B1–B3 in-place eingearbeitet) und „PR #225 – Konsolidierung der Rezept- und Parametergrundlagen“ (Owner-Auftrag 2026-12-07, Ausgangs-HEAD `0f80e2ad1425b3471e39e67f9d776dc6b3d5056e`, Planbasis Rev. 2 `0cb19e76616738c7cff33395a375a81dc1ecfef6`; inhaltliche Scope-Ergänzung von Schnitt 1, §5.1).
Der Plan legt **keine** Betriebs- oder Schutzwerte (Maschinenparameter) fest, leitet **keine** Gerätearbeit an und baut nichts „auf Verdacht“. Die Rezeptreferenzwerte in §5.1 sind vom
Owner gelieferte Vorschläge für Programmdokumente, nicht vom Agenten vorgeschlagen und keine Geräte-, Schutz- oder Lebensmittelsicherheitsparameter.

```text
PLAN_ONLY=YES                      IMPLEMENTATION_GO=NOT_REQUESTED
MACHINE_PARAMETER_VALUES_PROPOSED=NONE   ACTUATOR_RELEASE=NO
RECIPE_REFERENCE_VALUES=OWNER_PROVIDED_PROPOSALS (§5.1, nicht freigegeben)
C1=NOT_RUN   C2=BLOCKED            G-P1/G-P2/G-T/G-C1/G-C2=NOT_GRANTED
```

## 0. Kontextbaseline

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: 964d3d3e115b609928c630672c8a46f2031166e3   (PR #224 gemergt; dieser Branch enthält main per Merge)
CONTEXT_REFRESH_MODE: INCREMENTAL
FINDINGS_CODE_STATE: ba5835b2b12d0d89c44048c4fab823a014e39e74 (Permalinks unten)
SOURCE_OF_TRUTH_CONFLICT: SIEHE §2.3 (zwei Befunde SSOT ↔ Code, dem Owner vorgelegt, nicht still aufgelöst)
```

Dieser Branch basiert auf kanonischem `main` und enthält nur diesen Plan. Die Vorbereitung aus PR #224 liegt auf `main` und wird relativ
verlinkt, nicht kopiert (kein zweiter Parametervertrag):
[G-P1-Entscheidungsgrundlage](../audits/R1_C1_GP1_DECISION_BASIS.md), [Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md).
Prüfstand der Befunde: Die Befund-Dateien (`actuator_plan_types.hpp`, `actuator_planner.cpp`, `temperature_control.cpp`,
`thermal_safety_supervisor.hpp` sowie die SSOT-Dokumente) sind auf `main` 964d3d3 gegenüber `ba5835b` unverändert; in
`fermentation_application.cpp` kamen durch #224 nur lesende Diagnosezeilen hinzu, die Auswertung nur bei frischer Evidenzpublikation besteht
unverändert. Die Zeilenverweise unten sind deshalb unveränderliche Permalinks auf `ba5835b`.

Quellen (nur referenziert): Issues #32–#35; [R1-Trial-Plan §7, §8, §9, Anhang A](r1-sensor-display-and-control-trial-plan.md);
[IMPLEMENTATION_ISSUES](../IMPLEMENTATION_ISSUES.md); [ACTUATOR_TIMING](../ACTUATOR_TIMING.md);
[TEMPERATURE_CONTROL](../TEMPERATURE_CONTROL.md); [SETTINGS_AND_STORAGE](../SETTINGS_AND_STORAGE.md);
[SENSOR_TUNING_COMMISSIONING](../SENSOR_TUNING_COMMISSIONING.md); [SAFETY_COMPONENT_FAULTS](../SAFETY_COMPONENT_FAULTS.md);
[SPECIFICATION_REVIEW](../SPECIFICATION_REVIEW.md); [ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md).

## 1. Ziel und Nicht-Ziele

**Ziel.** Die Abhängigkeiten zwischen #32/#33, #34 und #35 so in **fachliche Arbeitspakete** zerlegen, dass jedes Paket
genau einen Eigentümer, eine Voraussetzung und eine Evidenzart hat und der Zyklus an benannten Stellen aufgelöst wird.
Vier Klassen werden getrennt: **A** bereits begründbare Anforderungen, **B** fehlende technische Vertragsnachweise,
**C** messabhängige Parameter, **D** abschliessende Qualifikation. Zusätzlich werden die gemeldeten möglichen Vertragslücken
(firmwarefeste Zeitgrenzen, Grundlage des Request-Watchdogs) gegen Code und SSOT geprüft (§2.3).

**Nicht-Ziele.** Keine Zahl für PI, Planner, Thermalschutz, Totzeit, Nachlauf oder Watchdog; keine Gerätearbeit,
Messanleitung oder Sicherheitsbeurteilung (externe Aufgaben einer qualifizierten erwachsenen Fachperson); kein Code,
keine Tests, keine Schema-/Codec-Änderung, keine Build-/Toolchain-Entscheidung; keine Freigabe von G-P1/G-P2/G-T/G-C1/G-C2;
keine separate dauerhafte Trial-Parameterquelle; keine doppelte Testkampagne; kein neuer Factory-Eintrag, keine Programm- oder Trialwert-Aktivierung, keine Änderung von Modellgrenzen (`program_limits.hpp`) oder Schutzgrenzen. #34-Messnachweise, die #35-Parameterrevision
sowie #106/#36/#37 bleiben in ihren Eigentümer-Issues. #35 bleibt SSOT-Eigentümer der Werte und Grenzen.

## 2. Verifizierte Ausgangslage

### 2.1 Der Zyklus: formale Kanten und faktische Rückkanten

| Art | Kante | Quelle |
|---|---|---|
| formal (SSOT) | `#23/#24/#29/#30/#32 → #33`; `#29–#33 → #34`; `#22/#23/#24/#33/#34 → #35` (azyklisch: #32 → #33 → #34 → #35) | [IMPLEMENTATION_ISSUES](../IMPLEMENTATION_ISSUES.md) (Abhängigkeitsgraph), Issue-Körper #33/#34/#35 |
| faktische Rückkante 1 | #32 (C1, Aussenlüfter-Nachlauf, geregelter Lauf) braucht freigegebene PI-/Planner-/Thermal-/Sensorwerte aus #35 (`G-P1`) | R1-Plan §7 (Zweistufigkeit), §8 (C1-Zeile); ROADMAP #32: Nachlauf-Hardware „nicht ohne die #35-Parameter nachweisbar“ |
| faktische Rückkante 2 | #33 (C2, Peltier unter Last) braucht vor dem ersten bestromten Lauf angepasste Schutzgrenzen (`G-P2`) aus #35 | R1-Plan §7 (C2-Thermalkonfiguration), §8 (C2-Zeile, Vorbedingungen a–d) |
| faktische Rückkante 3 | #34 (thermische Messreihen: Aufheizen, Abkühlen, Halten) braucht einen geregelten oder zumindest geschützten Betrieb, also Parameter und Schutz aus #35 | Issue #34 Scope (Aufheizen, Abkühlen, Halten) und Tests (Richtungswechsel); **Ableitung:** dafür ist bestromter Betrieb nötig, also Schutz und Betriebswerte |
| inhaltliche Gegenkante | #35 (final) braucht Messreihen aus #34 und stabile Läufe bei mehreren Massen; `keine Grenzwerte ohne Messgrundlage als final` | Issue #35 Akzeptanzkriterien, Issue #34 Akzeptanzkriterien |

Zyklus in einem Satz: **finale Werte (#35) brauchen Messungen (#34), Messungen brauchen bestromten Betrieb (#33/C2), bestromter
Betrieb braucht Schutz- und Betriebswerte (#35).** **Eine** Kante ist bereits durch Ownerentscheid entschärft: R1-Plan §7 / D6 trennt `G-P1`
(C1, technisch gültig, Leistungspfad stromlos) von `G-P2` (C2, am realen Aufbau angepasst). Der Hinweis in Issue #33
(Statusabgleich 2026-11-20) auf einen eng begrenzten ersten Peltier-Serviceversuch ist **keine** Auflösung und **kein** Ersatz für `G-P2`
und die C2-Vorbedingungen (a)–(d) des R1-Plans §8; die Art der externen Messung entscheidet die Fachperson, ein abweichender bestromter Pfad
wäre ein eigener, begründeter Scopeentscheid.

### 2.2 Bereits vorhanden und wiederverwendet (nichts davon wird neu gebaut)

- Konsolen- und Validierungsvertrag `planner set` / `thermal set`, Trial-Profil und Admission G4 (PR #221), Start fail-closed ohne Werte.
- Firmwarefeste Aussengrenzen und Validierung des **Thermalschutzes** (`validateThermalSafetyLimits`: Messbereich, Ordnung, Trendfenster, Probenalter, Latch).
- Lesende Diagnose und digitale Nachweise der Kette (PR #224, `SIM-32-06`), Evidence-Bindung des Trial-Images.
- G-P1-Entscheidungsgrundlage mit Repo-Ankern je Feld (PR #224, auf `main`); sie ist die Eingabe für Paket A2 und für den G-P1-Stand.
- Producer-/Schema-/Snapshotvertrag aus #106 (PR #157): `ServiceConfiguration.actuatorPlannerParameters` ist der kanonische Ort der Planner-Parameter, der Fresh-Start-Snapshot liest nur diesen; `planner set` ist ein Trial-Schreibweg darauf (R1-Plan §7), kein zweiter Ort.

### 2.3 Prüfung der gemeldeten möglichen Vertragslücken gegen Code und SSOT

**V1 – Firmwarefeste Zeitgrenzen des Aktorplaners (Status: `CONFIRMED_BY_CODE_AND_TEST_SEARCH`; die Anforderung der SSOT gilt verbindlich).**

| Seite | Aussage | Stelle |
|---|---|---|
| SSOT | „Die firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten werden.“ | TEMPERATURE_CONTROL [Z. 155](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/TEMPERATURE_CONTROL.md#L155); ACTUATOR_TIMING [Z. 165](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/ACTUATOR_TIMING.md#L165); SETTINGS_AND_STORAGE [Z. 217–223](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/SETTINGS_AND_STORAGE.md#L217-L223) |
| SSOT | Nachlaufzeit „innerhalb firmwarefester Mindest- und Maximalgrenzen“; Mindest-Ein/-Aus „innerhalb firmwarefester Grenzen“ (akzeptierte Entscheidung `[x]`) | ACTUATOR_TIMING [Z. 240](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/ACTUATOR_TIMING.md#L240), [Z. 330](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/ACTUATOR_TIMING.md#L330); Konkrete Sekundenwerte bleiben `TBD_COMMISSIONING`, „sofern sie nicht als firmwarefeste Mindestgrenze aus Sicherheitsgründen bereits vorher definiert werden müssen“ ([Z. 13–15](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/ACTUATOR_TIMING.md#L13-L15)) |
| SSOT | „firmwarefeste Grenzen können durch Konfiguration nur verschärft werden“ | SPECIFICATION_REVIEW [Z. 128](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/SPECIFICATION_REVIEW.md#L128) |
| Code | `classifyActuatorPlannerParameters` ([actuator_plan_types.hpp Z. 157](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/actuator_plan_types.hpp#L157)) prüft ausschliesslich Relationen (alle Zeiten `> 0`, Mindest-Ein ≤ Fenster, Kappe ≥ Mindest-Ein, Quote `(0,1]`) und die Obergrenze 2^53 für das Schaltfenster; **keine** Konstante für Mindesttotzeit, Mindest-Ein/-Aus oder Nachlauf-Min/-Max. Dieselbe Funktion wird in Application-Writer, Run-Persistenz, beiden Codecs und Planner verwendet (fünf Dateien); eine weitere zeitbezogene Grenzprüfung habe ich dort nicht gefunden |
| Test/Akzeptanz | Suche nach `Mindesttotzeit`/`minimum dead` in `lib/`, `main/`, `test/` ohne Treffer; keine Zeile in `ACCEPTANCE_TESTS.md` | Suche 2026-12-07 |
| Gegenbeispiel | Der Thermalschutz hat dagegen firmwarefeste Grenzen (`kThermalSafetyMin/Max…`) mit Tests | [thermal_safety_supervisor.hpp Z. 95–100](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/thermal_safety_supervisor.hpp#L95-L100) |

Bewertung: **SSOT fordert, Code und Tests erzwingen es nicht.** Die Anforderung ist der **verbindliche Ausgangspunkt**; der Plan
stellt sie nicht zur Auswahl und lockert sie nicht. Getrennt geführt werden (1) der **offene technische Nachweis** (Erzwingung samt Tests
fehlt) und (2) die **spätere fachliche Festlegung der Grenzwerte** (Zahlen und Sicherheitsbegründung ausschliesslich vom Owner, Eigentümer
#35, Safety-Anteil #36). Wirkung: Ein formal gültiger Planner-Parametersatz kann eine beliebig kleine Polaritäts-Totzeit (ab 1 ms) oder einen
beliebig langen Nachlauf enthalten. In C1 (Leistungspfad stromlos) ist das ein Vertrags-, kein Leistungsrisiko; ab **C2** (bestromt,
Richtungswechsel) ist es ein Safety-Vertragsbefund und fliesst als offener Punkt in die Prüfung von `G-P2`/`G-C2` ein. Eine Vertragsänderung
(Lockerung der Anforderung) wäre eine ausdrücklich begründete, separate Ownerentscheidung und ist nicht Teil dieses Plans.

**V2 – Grundlage des Request-Watchdogs (Status: Zeitbasen `CONFIRMED_BY_CODE_READING`; Ableitungsnachweis offen; Wirkung im Normalbetrieb noch digital zu bestätigen).**

| Seite | Aussage | Stelle |
|---|---|---|
| SSOT | Der Watchdog-Zeitraum „wird aus Reglerzyklus, Sensorzyklus und maximaler zulässiger Softwarelatenz abgeleitet“ (verlangt wird eine **begründete Ableitung des Werts**, nicht automatisch eine zusätzliche dynamische Planner-Relation); der Wert steht auf der Liste der offenen Werte | ACTUATOR_TIMING [Z. 303–304](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/ACTUATOR_TIMING.md#L303-L304), [Z. 370](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/ACTUATOR_TIMING.md#L370) |
| SSOT | nominaler Messzyklus „ungefähr 2 Sekunden“; ein neuer Regelmesswert entsteht „nominal ungefähr alle zwei Sekunden“; der Tasktakt kann feiner sein | SENSOR_TUNING_COMMISSIONING [Z. 19–27](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/docs/SENSOR_TUNING_COMMISSIONING.md#L19-L27) |
| Code | Eine neue `ControlRequest` wird **nur bei frischer Evidenzpublikation** (`freshPublication`) ausgewertet, nicht bei jedem Tick | [fermentation_application.cpp Z. 2814](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/fermentation_application.cpp#L2814), [Z. 2828](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/fermentation_application.cpp#L2828) |
| Code | **Zeitbasis 1 (Ankunft):** `request.identity.createdAtMonotonicMillis` ist der Auswertezeitpunkt der Sensorevidenz (`sensors.evaluationMonotonicMillis` → `sampleTimestampMonotonicMillis` → Request-Identität). Der Planner prüft bei Ankunft `now − createdAt ≥ requestWatchdogMillis` ⇒ `StaleOnArrivalWatchdog` | [fermentation_application.cpp Z. 2830–2831](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/fermentation_application.cpp#L2830-L2831), [temperature_control.cpp Z. 374](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/temperature_control.cpp#L374), [actuator_planner.cpp Z. 1028–1031](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/actuator_planner.cpp#L1028-L1031) |
| Code | **Zeitbasis 2 (laufend):** `runningWatchdogTripped` vergleicht `now` mit `lastNewRequestAcceptedAtMonotonicMillis`, ersatzweise mit dem Episodenstart (`watchdogEpisodeStartedAtMonotonicMillis`), nur in der temperaturgeregelten Phase. `lastNewRequestAcceptedAtMonotonicMillis` wird auf den **Planner-Tickzeitpunkt** `input.nowMonotonicMillis` gesetzt, sobald eine neue Request (oder eine lebende requestlose Auswertung) angenommen wird | [actuator_planner.cpp Z. 932–944](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/actuator_planner.cpp#L932-L944), [Z. 986–988](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/actuator_planner.cpp#L986-L988), [Z. 1058](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/actuator_planner.cpp#L1058), [Z. 1234–1236](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/ba5835b2b12d0d89c44048c4fab823a014e39e74/lib/fermentation_app/src/actuator_planner.cpp#L1234-L1236) |
| Code | Keine Konstante, Relation oder Untergrenze bindet den Wert an Evidenzperiode oder Latenz; die Gültigkeitsprüfung verlangt nur `> 0` (damit ist die SSOT-Regel durch **Ableitungsnachweis** zu erfüllen, nicht notwendig durch Code) | `classifyActuatorPlannerParameters` (V1-Tabelle); Code-Suche |

Bewertung: Es gibt **zwei** Zeitbasen (Alter ab Evidenzauswertung bei Ankunft; Abstand zwischen angenommenen neuen Requests im Lauf). Aus dem
Lesen folgt nur, dass die laufende Basis an die Folge angenommener neuer Requests gebunden ist, und diese an die Evidenzpublikation. **Welche
Basis im Normalbetrieb bindend ist und wie gross der Abstand zwischen Publikationen real ausfällt, ist nicht belegt.** Vorgehen: zuerst
digitale Befundbestätigung und **Ableitungsnachweis** (B2) mit bestehenden Tests und Verträgen; ein Softwaredelta ist nur durch einen
**konkreten Befund** begründet, nicht durch Verdacht. Reale Periode und Latenz sind Messgrössen der Klasse C (Messung durch die Fachperson).
Ein zu kleiner Wert kann im normalen Lauf fail-closed auslösen (funktionsunfähig, nicht gefährlich), ein zu grosser verzögert die Erkennung
einer veralteten Anforderung. Ergänzung zu PR #224: die dortige Aussage „Regeltakt nicht als Konstante“ gilt unverändert; hier präzisiert um die
beiden Zeitbasen.

**Beide Befunde sind dem Owner vorgelegt, nicht still aufgelöst, und lösen ohne Freigabe keine Implementierung aus.**

## 3. Arbeitspaketmodell

Je Paket: **Eigentümer** (owning Issue), **Evidenzart** (D = dokumentarisch, T = digital/Host-Test, M = Messung/Beobachtung durch
Fachperson, Q = Qualifikation/Sicherheitsbeurteilung durch Fachperson), **Voraussetzung**. Das Modell erhält die bestehenden
Akzeptanzkriterien unverändert; Technik-Evidenz und Freigaben bleiben getrennt.

### Klasse A – bereits begründbare Anforderungen (ohne Messung ableitbar)

| ID | Inhalt | Eigentümer | Art | Voraussetzung |
|---|---|---|---|---|
| A1 | Strukturelle Gültigkeit (Relationen, Ordnung der Thermalbänder, Aussengrenzen) ist vorhanden und getestet; nur inventarisieren und verlinken | #35 | D | – |
| A2 | **Konsistenzmatrix** der Parameterbeziehungen als Relationen **ohne Zahlen** (z. B. Watchdog ↔ Evidenzperiode + Latenz als Ableitungsregel der SSOT, nicht als Planner-Relation; Mindest-Aus ↔ Totzeit; Nachlauf ↔ Beobachtbarkeit/Wärmeabfuhr; Probenalter ↔ Evidenzperiode; Thermalbänder ↔ Luftlimits ↔ Sensorplausibilität); Eingabe: G-P1-Entscheidungsgrundlage | #35 | D | Freigabe dieses Plans |
| A3 | **Abgrenzung zum bestehenden #106-Producer-/Snapshotvertrag:** #35 verantwortet die fachlichen Werte und Grenzen, #106 den strukturellen Mechanismus (PR #157; produktive Aktivierung erst mit den durch #35 freigegebenen Werten, #106 legt keine Werte fest); beides wird nicht erneut entschieden. Die Trial-Pfade (compile-time-Trial-Profil, `planner set`/`thermal set`) bleiben Übergangsmechanismen ohne eigene Wahrheit, Ablösebedingung: produktiver Producer mit den freigegebenen #35-Werten | #35 (Werte), #106 (Mechanismus) | D | A2 |

Als **einzige tatsächlich offene Integrationsfrage** wird geführt: Nach Stand des Codes enthält `ServiceConfiguration` nur Plannerparameter und
Sensor-Inbetriebnahme; für PI-, Sensorqualitäts- und Thermalschutzwerte existiert **kein** produktiver Producer (nur Trial-Profil und flüchtiges
`thermal set`). Seine Einführung gehört zur produktiven Aktivierung von #106/#35 (additiv, schema-versioniert) und wird hier **nicht** geplant oder
entschieden.

### Klasse B – fehlende technische Vertragsnachweise (Code ↔ SSOT)

| ID | Inhalt | Eigentümer | Art | Voraussetzung |
|---|---|---|---|---|
| B1 | **V1 (verbindliche SSOT-Anforderung, offener technischer Nachweis):** (1) Bestandsaufnahme aller Schreib-/Ladepfade gegen den einzigen Gültigkeitsstellvertreter; (2) fachliche Festlegung der Grenzwerte (Zahlen und Sicherheitsbegründung ausschliesslich vom Owner, nicht vom Agenten) getrennt vom Nachweis; (3) nach dieser Festlegung: Erzwingung samt Kompatibilität für bereits persistierte Parametersätze (fail-closed bei Unterschreitung), Tests, `ACCEPTANCE_TESTS`-Zeilen. Keine stillschweigende Lockerung | #35 (Vertrag), Safety-Anteil mit #36 abgestimmt | D → T | (2) Owner; (3) erst nach Festlegung und eigener Plan-Freigabe |
| B2 | **V2 (Ableitungsnachweis zuerst):** (1) digitale Bestätigung beider Zeitbasen und des Publikationsrhythmus als Befundbericht, unter Wiederverwendung der vorhandenen Watchdog-Tests und -Verträge (u. a. `test_actuator_planner`, `test_r1_control_chain_integration`); (2a) **Ableitungsregel** aus der SSOT dokumentieren (nominaler Zyklus laut SENSOR_TUNING_COMMISSIONING, Latenz als Grösse; digital, ohne Zahl); (2b) die **endgültige, messgestützte Parameterrevision** des Werts folgt erst nach der Messung von Periode und Latenz (Klasse C3, Endstand Ü8) und wird nur vom Owner gesetzt; frühere Stände (G-P1-/G-P2-Stand, Ü3/Ü6) setzen keine Messung voraus, ihre fachlich begründeten Voraussetzungen (2a) bleiben getrennt davon offen ausgewiesen; (3) **nur bei einem konkreten Befund** (z. B. Basis im Normalbetrieb nicht ableitbar oder fehlerhaft auslösend): Softwaredelta mit eigenem Plan | #35 | T → D | (1), (2a) Freigabe Schnitt 2; (2b) endgültige Revision: Klasse C; (3) konkreter Befund |
| B3 | Akzeptanzlücke: Prüfzeilen für B1/B2 in `ACCEPTANCE_TESTS.md` (neue IDs erst nach Festlegung beziehungsweise Befund) | #35 | D | B1/B2 |
| B4 | Produktiver Fault-Reset/Rearm (Watchdog-Latch, Thermal-Trip): bleibt offen in #35/#36 (R1-Plan §7); hier nur als Abhängigkeit geführt, nicht gelöst | #35 / #36 | – | – |

### Klasse C – messabhängige Parameter (Messung → Wert, Wert nur durch den Owner)

Alle Messdaten entstehen in den Eigentümer-Issues (#34, #33/C2) und werden von #35 **konsumiert**, nicht erneut erhoben:

| ID | Parametergruppe (Scope Issue #35) | Messgrundlage aus | Art |
|---|---|---|---|
| C1 | vier PI-Sätze (Luft/Produkt × Heizen/Kühlen), Neutralband, max. Quote, Luftlimits (Reduktion/Sperre) | #34 Messreihen, Sprungantworten | M |
| C2 | Schaltfenster, Mindest-Ein/-Aus, Totzeit, Impulskappe, Gegenrichtung (Schwelle, Dauer, Versuche), Nachlaufzeiten | #34/#33 thermische Reaktion, Wärmeabfuhr | M |
| C3 | Request-Watchdog (Evidenzperiode, Latenz als Messgrössen) und Probenalter: **endgültige** messgestützte Revision (Endstand Ü8); frühere Stände Ü3/Ü6 setzen keine Messung voraus | reale Perioden/Latenzen aus Lauf-Logs | M |
| C4 | Thermalschutz Eingriffs-/Notgrenzen, Trend (`G-P2`) | #34 kritische Stellen, Datenblätter, Aufbau | M/Q |
| C5 | Sensorqualität/Filter, Zielband, Gnadenzeit, Rückkehrstabilität; Offsets (je ROM, #34) | #34 | M |
| C6 | einmalige Temperatursicherung: Auswahl, Auslösetemperatur, Rating, Montageort | #34 (Ort), #35 (Auswahl), Fachperson | M/Q |

### Klasse D – abschliessende Qualifikation

| ID | Inhalt | Eigentümer | Art |
|---|---|---|---|
| D1 | Stabilität bei mehreren Massen, kein kritisches Überschwingen, keine unkontrollierten Richtungswechsel | #35 (Akzeptanz), Daten aus #34 | M |
| D2 | Eingriffs- und Notgrenze **getrennt** nachgewiesen; Temperatursicherung dokumentiert | #35 / #36 | M/Q |
| D3 | Parameterrevision FINAL, Sicherheitsfreigabe, alle `TBD_COMMISSIONING` des Scopes aktualisiert | #35 | D/Q |
| D4 | Fehlerinjektionen, Boot-/Reset-/Brownout, Dauerlauf, Recovery-Bindung | #36 / #37 / #106 | M |

Physische Funktions-/Messnachweise und jede Sicherheitsbeurteilung sind **externe Aufgaben einer qualifizierten erwachsenen
Fachperson**; dieser Plan leitet sie nicht an.

## 4. Auflösung des Zyklus: eine Abhängigkeitsübersicht der Folgearbeit

Die Parameter werden nicht in einem Schritt „fertig“, sondern in **aufeinander folgenden Ständen derselben Quelle** geführt. „G-P1-Stand“, „G-P2-Stand“
und „Endstand“ sind **reine Etiketten für die bestehenden Gates** (`G-P1`, `G-P2` nach R1-Plan §7/D6, Definition of Done von #35); es gibt **keinen neuen
Statuswert, keine zusätzliche Kampagne und keine zusätzliche Freigabestufe**. Kein Stand ersetzt die Anforderungen des nächsten, und jede Wertänderung
am Image bleibt an Hash-Bindung und `G-T` gebunden. Der Plan beschreibt **keine operative Durchführung**; physische Voraussetzungen werden benannt und
bleiben **offen**.

**Reihenfolge ohne Rückkante:** Jeder Übergang konsumiert nur Ergebnisse der unter „Voraus.“ genannten früheren Übergänge.

| Ü | Übergang | Voraus. | Eigentümer-Issue | notwendige Evidence | bestehende Freigabe | physische Voraussetzung (offen, nicht Teil des Plans) |
|---|---|---|---|---|---|---|
| Ü1 | dokumentarische Vorarbeit: A2, A3-Abgrenzung, Evidence-Eigentum | Plan-SHA | #35 | D | je Schnitt eigene Freigabe | keine |
| Ü2 | digitaler Befund: B1(1), B2(1), B2(2a) | Ü1 | #35 | T (vorhandene Tests und Verträge) | Freigabe Schnitt 2 | keine |
| Ü3 | **G-P1-Stand** (C1-Teilumfang, Leistungspfad stromlos): Ownerrückmeldung zur [G-P1-Entscheidungsgrundlage](../audits/R1_C1_GP1_DECISION_BASIS.md) (Rückmeldeformular §6, Eintrag ins Parameterprotokoll des [Gatepakets C1 §5.4](../audits/R1_C1_GATE_PACKAGE.md)); die endgültige produktive Parametrierung bleibt #35 | Ü1 (A2) | #32 (C1-Teilumfang), #35 (final) | Ownerentscheid; **keine Messung nötig**; fachliche Voraussetzungen (B2(2a), V1/V2) offen ausgewiesen, keine Freigabe aus der Planfreigabe | `G-P1`, je Image `G-T` | stromloser Leistungspfad (K8) nur durch externe Bestätigung; offen |
| Ü4 | **externe C1-Evidenz** `HW-R1-C1` und ihre Dokumentation | Ü3 | #32 (offener Restumfang, `C1=NOT_RUN`); #35 konsumiert zur Bestätigung des G-P1-Stands | externe Evidenz durch qualifizierte Fachperson | `G-C1` | Gerät, Flash-Gate, Beobachtung; offen |
| Ü5 | Vertragsnachweis **V1** (Erzwingung nach fachlicher Festlegung der Grenzwerte, OE1); **V2** nur bei konkretem Befund | Ü2 | #35 (Safety-Anteil #36) | T, `ACCEPTANCE_TESTS` | eigener Plan, Freigabe Schnitt 3 | keine |
| Ü6 | **G-P2-Stand:** begründeter konservativer Rahmen aus Datenblättern und Aufbau (kein Endwert) | Ü4 (Stufenfolge C1 vor C2, R1-Plan §8), Ü5 für V1 | #35 (Grenzen), #33 (Vorbedingungen) | D/T; Aufbaubeurteilung durch die Fachperson | `G-P2`, `G-C2` | C2-Vorbedingungen (a)–(d) des R1-Plans §8 (unabhängige Schutzebene, Firmware-Cutoff, manuelle Überwachung, geprüfter Aussenlüfter); alle offen, bei Lücke `C2=BLOCKED` |
| Ü7 | **externe C2-/Messevidenz:** Messprotokolle (#34) werden von #35 konsumiert | Ü6 | #33 (C2), #34 (Messprotokolle) | externe Messung/Beobachtung (Art entscheidet die Fachperson) | `G-C2`, bestehende #34-Akzeptanz | alle Vorbedingungen aus Ü6; offen |
| Ü8 | **messgestützte Endrevision** (Endstand): Klasse C und D | Ü7 | #35 (Werte, Qualifikation); #36/#37/#106 für D4 | Messreihen aus Ü7, stabile Läufe bei mehreren Massen, Qualifikation durch Fachperson | #35 Definition of Done, Sicherheitsfreigabe durch Fachperson | offen |

**Wie der Zyklus aufgelöst ist.** Rückkante 1 (#32 braucht #35-Werte) wird durch Ü3 vor Ü4 aufgelöst, ohne Messung. Rückkanten 2 und 3 (C2 und
bestromte Messreihen brauchen Schutz- und Betriebswerte) werden durch Ü6 vor Ü7 aufgelöst; Ü6 verlangt einen **begründeten konservativen Rahmen**
und die bestehenden Schutz- und Freigabeverträge, **keine** finalen Werte. Die inhaltliche Gegenkante (Endwerte brauchen Messungen) ist Ü8 nach Ü7.
Die V1-Anforderung der SSOT gilt für den bestromten Betrieb und ist bis zum Abschluss von Ü5 nicht erfüllt; Ü6 setzt Ü5 für V1 voraus. Ein abweichender
bestromter Pfad ohne die bestehenden Schutz- und Freigabeverträge ist **nicht** Teil dieses Plans; er wäre ein eigener, begründeter Scopeentscheid und
kein Ersatz für erforderliche Schutzgrenzen.

**Offen ausgewiesene fachliche Voraussetzungen früherer Stände (getrennt von der messgestützten Endrevision).** Der G-P1-Stand (Ü3) und der
G-P2-Stand (Ü6) setzen keine Messung voraus. Ihre fachlich begründeten Voraussetzungen bleiben dennoch **offen** und werden bei der jeweiligen
Gate-Entscheidung als solche ausgewiesen: die Ableitungsregel des Watchdogs (B2(2a)), die Erfüllung der V1-Anforderung (Ü5), die Relationen aus A2
sowie die Aufbau- und Datenblattgrundlagen der Fachperson. Fehlende fachliche Grundlagen bleiben offen; aus der Freigabe dieses Plans folgt weder
eine Parameter- noch eine Gate- oder Aktorfreigabe. Der Plan ergänzt keine Werte und keine Mess- oder Geräteanleitung.

**Keine doppelte Testkampagne – Evidence-Eigentum je Kriterium** (eine Kampagne, mehrere Konsumenten; keine separate dauerhafte Trial-Parameterquelle):

| Kriterium | Eigentümer der Kampagne | Konsumenten |
|---|---|---|
| `HW-R1-C1` (K1–K8, Lüfter/Nachlauf/Fail-closed, stromlos) | #32 ([Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md)); Ergebnis wird in #32 dokumentiert | #35 (Bestätigung des G-P1-Stands), #36 |
| `HW-R1-C2`, begrenzter Peltier-/Leistungspfad, Schutzebene | #33 | #34 (sicherer Rahmen), #35 (G-P2-Stand) |
| thermische Messreihen, Offsets, Sensorpositionen, Referenzmessung | #34 (Messprotokolle) | #35 (Klasse C), #36 |
| Sprungantwort, Sollwerthalten, Überschwingen, Notgrenze | #34 führt die Messprotokolle, #35 konsumiert und verantwortet die Akzeptanz | #36/#37 |

## 5. Schnitte der Folgearbeit (jeweils eigene Freigabe; nichts davon in diesem Plan-Commit)

Folge-PRs basieren auf kanonischem `main` (PR #224 ist gemergt); gestapelte PRs nur mit ausdrücklicher Ownerfreigabe. Jede Stufe hält an, bevor die
nächste beginnt.

| Schnitt | Inhalt | Art | Übergang | Eigentümer-Issue | Voraussetzung / Gate |
|---|---|---|---|---|---|
| 1 | A2/A3-Abgrenzung, Übergangsübersicht (§4) und Evidence-Eigentum in **bestehende** Dokumente einarbeiten, kein neues Dokument: Relationen ohne Zahlen bei den dort geführten `TBD_COMMISSIONING`-Werten (ACTUATOR_TIMING, TEMPERATURE_CONTROL, SENSOR_TUNING_COMMISSIONING), Übersicht im Abhängigkeitsabschnitt von IMPLEMENTATION_ISSUES (**Teil 1a**, umgesetzt und technisch reviewt auf `0f80e2a`); Rezept- und Maschinenanforderungsgrundlage (**Teil 1b**, §5.1) | Dokumentation | Ü1 | #35 | Plan-SHA-Freigabe, Review |
| 2 | B1(1), B2(1), B2(2a): Bestandsaufnahme der Schreib-/Ladepfade, digitale Bestätigung der Zeitbasen, dokumentierte Ableitungsregel; Befundbericht mit vorhandenen Tests; Charakterisierungstests nur mit ausdrücklicher Freigabe | Befund | Ü2 | #35 | Schnitt 1 |
| 3 | B1(3)/B3 (V1-Erzwingung samt Tests, Kompatibilität persistierter Sätze und Run-Snapshot) und nur bei konkretem Befund B2(3) | Implementierung | Ü5 | #35 (Safety #36) | Befund aus Schnitt 2, fachliche Festlegung der Grenzwerte durch den Owner (OE1), eigener Plan und Freigabe |
| 4 | Entgegennahme der Ownerrückmeldung zur G-P1-Entscheidungsgrundlage (Formular §6) und Eintrag ins bestehende Parameterprotokoll (Gatepaket C1 §5.4); nur Dokumentation, keine Geräteaktion, keine zweite Parameterquelle | Dokumentation | Ü3 | #32 (C1-Teilumfang) | Ü1 (Schnitt 1) laut §4, **keine** Abhängigkeit von Schnitt 2 oder 3; Ownerwerte, `G-P1`, `G-T` je Image |
| 5 | **G-P2-Stand** und Übernahme der C2-/Messevidenz in #35 | Parameter/Dokumentation | Ü6, Ü7 | #35, #33, #34 | laut §4: Ü6 setzt **Ü4** (externe C1-Evidenz, #32, offener Restumfang) und Ü5 (Schnitt 3, für V1; V2 nur bei Befund) voraus; Übernahme der Evidenz (Ü7) setzt Ü6 und die externe C2-/Messevidenz voraus; C2-Vorbedingungen aus R1-Plan §8 durch den Owner bestätigt, `G-P2`, `G-C2` |
| 6 | **Endstand** (Klasse C und D) | Parameter/Qualifikation | Ü8 | #35 | laut §4: Ü8 setzt Ü7 (Schnitt 5) voraus; #34-Messdaten, #35 Definition of Done, Ownerfreigabe |

### 5.1 Schnitt 1b – Rezept- und Maschinenanforderungsgrundlage (Scope-Ergänzung)

Reine Dokumentation in **bestehenden** Dokumenten, keine eigenständige Auditkampagne, kein neues Issue, kein paralleles Parameterdokument, keine
Codeänderung. Rezeptwerte sind **fachliche Vorschläge für Programmdokumente**, keine freigegebenen Geräte- oder Sicherheitsparameter; Rezepte sind
Programmdaten, Maschinenparameter werden nicht pro Rezept dupliziert. Die Rezeptmatrix ist keine Grundlage für PI-Verstärkungen, Aktorzeiten, Watchdog- oder
Thermalschutzgrenzen.

1. **`docs/PROGRAMS.md` – Rezeptmatrix** (Ausgangsbasis gemäss Owner-Auftrag; kanonisch wird `PROGRAMS.md`, Quellen Q1–Q12 dort mit Fundstelle). R1 behält
   die vier bestehenden Factory-Programme; weitere Anwendungen sind ausschliesslich Anforderungsreferenzen:

   | Anwendung | Referenzvorschlag / Konsequenz | Zuordnung |
   |---|---|---|
   | Joghurt mild | 43 °C, 300 min (kulturabhängig) | R1 |
   | Joghurt stichfest | 43 °C, 300 min; 6 h nicht als notwendig belegt | R1 |
   | Milchkefir | 22 °C, 1440 min | R1 |
   | Wasserkefir | keine pauschale Zeit-/Temperaturvorgabe (kulturabhängig, Alkoholbildung möglich); fachlich validierte Lebensmittelgrundlage erforderlich, keine Zusicherung eines alkoholfreien Ergebnisses | bestehender R1-Katalogeintrag, Werte offen |
   | Sauerteig | Arbeitsbereich abgedeckt, Dauer starter-/rezeptabhängig | Referenzanwendung |
   | Sauerkraut/Gemüse | typisch 3–4 Wochen; die 14-Tage-Modellgrenze reicht nicht | Referenzanwendung |
   | Reis-Koji | Temperaturbereich allein genügt nicht zur Eignungsbehauptung (Temperaturführung, Feuchte, Belüftung, Eigenerwärmung); keine neue Automatik | Referenzanwendung |
   | Tempeh | Eigenerwärmung sowie Einfluss von Substrat, Belüftung und Feuchte: thermische Produktlast bei der Anforderungsbewertung berücksichtigen; keine neue Automatik | Referenzanwendung |
   | Reis-Koji-Amazake | Hochtemperatur-Saccharifizierung ausserhalb 45 °C | ausserhalb R1 (Future) |
   | Schwarzer Knoblauch | thermische Reifung statt klassischer mikrobieller Fermentation: Hochtemperatur-/Langzeitanforderung, Feuchte, Material- und Dauerbetriebseignung, Lebensmittelsicherheit und Unterbrechungsbewertung separat qualifizieren; **kein Prozessprofil und kein Betriebsversuch für den aktuellen Aufbau** | ausserhalb R1 |

   Dazu ein **Feldinventar der vier Programme** anhand von `ProgramDefinition` (Solltemperatur, Dauer, Regelmodus, Vorheizen, Qualifikation, Zielerreichungszeit,
   Produktwartezeit, Warnungen, Abschluss/Kühlung, Fallback) mit Herkunft, Status und offener Begründung; nicht modellierte Felder werden als solche
   ausgewiesen und nicht ergänzt, **keine Defaults** für nicht belegte Pflichtfelder (heute tragen die Factory-Programme Temperatur und Dauer als leer). Die Liste „Offene Entscheidungen für Phase 2B“ in `PROGRAMS.md` bleibt offen; die Matrix schliesst sie nicht. Festgehalten
   werden Kultur-/Herstellerabhängigkeit, der Unterschied zwischen biologischem Prozessbeginn und softwareseitiger Zielqualifikation sowie: ein Timer ist kein
   Nachweis der Lebensmittelsicherheit, Kühlung und Lagerfähigkeit hängen vom Produkt und der nachgewiesenen Leistungsfähigkeit ab.
2. **`docs/SENSOR_TUNING_COMMISSIONING.md` – Maschinenanforderungen** als **Vorschlag**, nicht als bestandene Akzeptanzgrenzen: Produkttemperaturabweichung
   absolut höchstens ±1 °C; zeitliche Abweichung im eingeschwungenen Zustand höchstens ±0,5 °C (**Messdefinition festzulegen**, nicht Spitze-Spitze);
   Sensorvergleich nach Kalibrierung bei gleicher Referenztemperatur höchstens 0,3 °C als Ziel; räumliche Differenz im Schrank möglichst höchstens 2 °C. Die
   DS18B20-Herstellerangabe (±0,5 °C im Bereich −10 bis +85 °C) wird von Auflösung, Systemmessunsicherheit, Einbaufehler und Kalibrierung unterschieden; die Ziele
   sind eigene Engineering-Ziele, keine garantierten Werte und keine lebensmitteltechnischen Schutzgrenzen. #34 liefert Messnachweise, #35 konsumiert sie;
   keine separate Messkampagne. Bestehende Verträge gelten zuerst: `OPEN_POINTS.md` und `ACCEPTANCE_TESTS.md` führen bisher nur die Messung von Sensorpositionen und
   Temperaturverteilung ohne numerisches Ziel; die vorgeschlagenen Ziele ergänzen das als Vorschlag, eine Abweichung zu einem bestehenden Vertrag wird dem Owner vorgelegt
   und nicht still aufgelöst.
3. **Abgleich mit den Verträgen:** Modellgrenzen aus `program_limits.hpp` (Temperatur 4–45 °C, Dauer 1–20 160 min, genau eine Fermentationsphase,
   Qualifikationsband 0,1–2 °C, Kühlziel 4–25 °C) werden dokumentiert; Modellvalidität ist keine Hardware- oder Lebensmittelqualifikation. 45 °C und eine
   Phase bleiben für R1 unverändert; die erwogene Erweiterung der Maximaldauer auf 90 Tage wird als **offener Produktentscheid** dokumentiert, nicht implementiert
   (Recovery und Dauerbetrieb wären dabei zu beurteilen). Der **Konflikt** der Trial-Luftbegrenzungen (`main/r1_control_trial_profile.hpp`, obere Reduktion ab 38 °C und
   Sperre bei 42 °C, damit unterhalb der 43-°C-Referenz; die Luftbegrenzung wirkt nach `temperature_control.cpp` nur mit Produkt als Regelsensor, daher kann das insbesondere im produktgeführten Betrieb kollidieren) mit der Joghurtanforderung wird in `TEMPERATURE_CONTROL.md` oder per Verweis
   auf die Rezeptmatrix erfasst; **keine** Schutz- oder Luftgrenze wird daraus abgeleitet oder geändert. Die Trialwerte bleiben `PROPOSAL_NOT_APPROVED`, ihre
   Herkunft, fehlende Messbegründung und Ablösebedingung bleiben in den vorhandenen Unterlagen erhalten. V1/V2 und die Zuständigkeiten #34/#35/#106 bleiben
   unverändert.
4. **Quellen** (Q1–Q12 laut Owner-Auftrag) werden bei der Integration auf konkrete Aussagen geprüft; Abrufdatum und genaue Fundstelle werden dokumentiert. Unterschieden
   werden Herstellerrezept, wissenschaftliche Beobachtung, vorgeschlagener Default und technische Qualifikation; eine nicht prüfbare Aussage wird als nicht verifiziert
   gekennzeichnet und nicht als Grundlage verwendet. Quellen sind keine pauschale Freigabe.

Die Roadmap wird nur um den tatsächlichen Stand ergänzt. Physische Qualifikation und sicherheitsrelevante Festlegungen bleiben Aufgabe einer qualifizierten
erwachsenen Fachperson. Danach bleibt die digitale Befundbearbeitung (Schnitt 2) bestehen.

Teil 1b ist **keine** Voraussetzung von Ü2 und Ü3 (Schnitt 2 und 4); Ü3 bleibt an A2 gebunden, kein Übergang in §4 verbraucht Rezeptdaten.

Die Voraussetzungen der Schnitte folgen der Spalte „Voraus.“ in §4. Wo §4 nur Ü1 verlangt (Schnitt 4), besteht keine Abhängigkeit von Schnitt 2 oder 3.
Ü4 (externe C1-Evidenz) und Ü7 (externe C2-/Messevidenz) sind keine Schnitte dieses Plans, sondern externe Evidenz in den Eigentümer-Issues; es wird
keine zusätzliche Stufe eingeführt.

Pre-Ready, Ready und Merge liegen ausschliesslich beim Owner.

## 6. Tests, Nachweise und Dokumentationswirkung

Dieser Plan enthält keinen Code und führt keine Tests aus. Nachweise des Plan-Schnitts: Links und Zeilenverweise geprüft,
Geheimnisscan, `git diff --check`; für Schnitt 1b zusätzlich Quellenprüfung mit Abrufdatum und Fundstelle. Dokumentationswirkung dieses Schnitts: dieser Plan und der Roadmap-Eintrag im #34/#35-Zeilenblock (Beginn des PR,
AGENTS.md; nach dem Merge von PR #224 auf aktueller `main`-Basis konsolidiert). Die Ableitung neuer `SIM-`/`HW-`-Zeilen erfolgt erst in Schnitt 3 nach
fachlicher Festlegung beziehungsweise konkretem Befund.

## 7. Freigabe, Planungsvorgaben und später auszulösende Ownerentscheidungen

**Jetzt zu entscheiden ist nur D0.** Alles andere sind Planungsvorgaben für bereits geklärte Zuständigkeiten (keine weitere Entscheidungsrunde) oder
Entscheidungen, die erst durch einen Nachweis ausgelöst werden.

| Nr. | Gegenstand | Inhalt |
|---|---|---|
| D0 | Freigabe der exakten Plan-SHA dieses Plans | einzige Entscheidung dieser Stufe |

**Planungsvorgaben (keine Auswahl):**

| Nr. | Vorgabe | Quelle |
|---|---|---|
| P1 | Parameterstände sind Etiketten für die bestehenden Gates `G-P1`/`G-P2`/#35-DoD; keine neue Stufe, keine zusätzliche Kampagne | R1-Plan §7/D6, §4 |
| P2 | Die firmwarefesten Zeitgrenzen (V1) sind verbindliche SSOT-Anforderung; offen ist der Nachweis, getrennt von der späteren Wertfestlegung | SSOT, §2.3 |
| P3 | Watchdog (V2): Ableitungsnachweis und digitale Befundbestätigung zuerst, Softwaredelta nur bei konkretem Befund | ACTUATOR_TIMING, §2.3 |
| P4 | #35 verantwortet Werte und Grenzen; Producer-/Persistenz-/Snapshotvertrag aus #106 bleibt unverändert, eine zweite Parameterquelle gibt es nicht | #106, A3 |
| P5 | #34 führt Messprotokolle, #35 konsumiert; eine Kampagne je Kriterium | §4 |
| P6 | Folgearbeit auf `main` nach Merge von #224 (erfüllt); gestapelte PRs nur mit ausdrücklicher Freigabe | AGENTS.md |
| P7 | Rezepte sind Programmdaten; Maschinenparameter werden nicht pro Rezept dupliziert; Rezeptwerte sind Vorschläge und keine Geräte- oder Sicherheitsparameter | §5.1 |

**Später auszulösende Ownerentscheidungen (nicht Teil dieser Freigabe, keine Optionen vorab):**

| Nr. | Auslöser | Inhalt |
|---|---|---|
| OE1 | Schnitt 2 abgeschlossen | fachliche Festlegung der Grenzwerte zu V1: Zahlen und Sicherheitsbegründung ausschliesslich vom Owner; eine Lockerung der Anforderung wäre eine ausdrücklich begründete, separate Entscheidung |
| OE2 | konkreter Befund aus Schnitt 2 | ob und welches Softwaredelta zu V2 geplant wird |

Offene **Produktentscheide** (dokumentiert, nicht entschieden, nicht implementiert): Maximaldauer des Programmmodells (erwogen 90 Tage), Werte des Wasserkefir-Eintrags,
Umgang mit Referenzanwendungen, die das R1-Modell übersteigen (z. B. Sauerkraut über 14 Tage, Temperaturen über 45 °C).

Die offene Integrationsfrage zu A3 (kein produktiver Producer für PI-/Sensorqualitäts-/Thermalwerte) ist keine Ownerentscheidung dieses Plans, sondern
als Frage von #106/#35 markiert.

## 8. Risiken und Grenzen

- **R1** Vertragsänderung B1 greift in persistierte Parametersätze und Run-Snapshots ein (Schema/Recovery): eigener Plan, Kompatibilität
  fail-closed, Migrationsentscheid beim Owner.
- **R2** Eine zu enge Zeitgrenze kann bestehende Trial-Sätze ungültig machen; Wirkung auf die #32-Vorbereitung (G-P1-Entscheidungsgrundlage) wird in Schnitt 3 geprüft.
- **R3** G-P2-Stand wird als Freigabe missverstanden: er ist ein Parameterstand, keine Aktor- oder Sicherheitsfreigabe, und ersetzt weder die C2-Vorbedingungen (a)–(d) noch `G-C2`.
- **R4** Messgrössen (Evidenzperiode, Latenz) werden aus Plausibilität statt Messung angesetzt: ausgeschlossen, Klasse C.
- **R5** Ein Rezeptvorschlag wird als Geräte-, Schutz- oder Lebensmittelsicherheitsfreigabe missverstanden: ausgeschlossen, Vorschläge sind als solche gekennzeichnet.
- **R6** Eine Quelle trägt die Aussage nicht oder ist nicht prüfbar: wird als nicht verifiziert gekennzeichnet, nicht als Grundlage verwendet.
- **Grenzen:** `ACTUATOR_RELEASE=NO`; keine Gerätearbeit, keine Parametrierung, kein Flash, keine Betriebs-/Schutzwerte in diesem Plan; Summer
  `NOT_REQUIRED_R1`; OTA nicht Release 1.
