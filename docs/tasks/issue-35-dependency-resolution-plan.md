# Issue #35 – Planungsschnitt: Auflösung der zirkulären Abhängigkeiten #32/#33, #34, #35 (Plan, Revision 1)

Status: **Plan zur Review und Ownerfreigabe der exakten Plan-SHA. Reiner Dokumentationsschnitt, keine Implementierung.**
Auftrag: „PR #224 – Scopeabschluss und Weiterplanung #35“ (Owner-Vorlage 2026-12-07, Abschnitt Weiterplanung).
Der Plan legt **keine** Betriebs- oder Schutzwerte fest, leitet **keine** Gerätearbeit an und baut nichts „auf Verdacht“.

```text
PLAN_ONLY=YES                      IMPLEMENTATION_GO=NOT_REQUESTED
PARAMETER_VALUES_PROPOSED=NONE     ACTUATOR_RELEASE=NO
C1=NOT_RUN   C2=BLOCKED            G-P1/G-P2/G-T/G-C1/G-C2=NOT_GRANTED
```

## 0. Kontextbaseline

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: ba5835b2b12d0d89c44048c4fab823a014e39e74
CONTEXT_REFERENCE_PR224_HEAD: a990142844b394d5ee28859e6a1b6b989f99543e   (Draft, nicht gemergt; nur verlinkt, nicht gestapelt)
CONTEXT_REFRESH_MODE: INCREMENTAL
SOURCE_OF_TRUTH_CONFLICT: SIEHE §2.3 (zwei Vertragslücken SSOT ↔ Code, dem Owner vorgelegt, nicht still aufgelöst)
```

Dieser Branch basiert auf kanonischem `main` und enthält nur diesen Plan. Die Entscheidungsgrundlage aus PR #224 wird
**per Commit-SHA verlinkt**, nicht kopiert (kein gestapelter PR, kein zweiter Parametervertrag):
[G-P1-Entscheidungsgrundlage](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/a990142844b394d5ee28859e6a1b6b989f99543e/docs/audits/R1_C1_GP1_DECISION_BASIS.md),
[Gatepaket C1](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/a990142844b394d5ee28859e6a1b6b989f99543e/docs/audits/R1_C1_GATE_PACKAGE.md).
Nach dem Merge von PR #224 werden diese Verweise auf `main` umgestellt (reine Linkpflege).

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
keine separate dauerhafte Trial-Parameterquelle; keine doppelte Testkampagne. #34-Messnachweise, die #35-Parameterrevision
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
Betrieb braucht Schutz- und Betriebswerte (#35).** Zwei Kanten sind bereits durch Ownerentscheide entschärft:
(1) R1-Plan §7 / D6 trennt `G-P1` (C1, technisch gültig, Leistungspfad stromlos) von `G-P2` (C2, am realen Aufbau angepasst);
(2) Issue #33 (Statusabgleich 2026-11-20) verlangt für einen *eng begrenzten* ersten Peltier-Serviceversuch ausdrücklich
**keine** neue Wertfreigabe für #35, sondern geklärte Sicherheitsvoraussetzungen.

### 2.2 Bereits vorhanden und wiederverwendet (nichts davon wird neu gebaut)

- Konsolen- und Validierungsvertrag `planner set` / `thermal set`, Trial-Profil und Admission G4 (PR #221), Start fail-closed ohne Werte.
- Firmwarefeste Aussengrenzen und Validierung des **Thermalschutzes** (`validateThermalSafetyLimits`: Messbereich, Ordnung, Trendfenster, Probenalter, Latch).
- Lesende Diagnose und digitale Nachweise der Kette (PR #224, `SIM-32-06`), Evidence-Bindung des Trial-Images.
- G-P1-Entscheidungsgrundlage mit Repo-Ankern je Feld (PR #224); sie ist die Eingabe für Paket A2 und für den Revisionsstand R-C1.

### 2.3 Prüfung der gemeldeten möglichen Vertragslücken gegen Code und SSOT

**V1 – Firmwarefeste Zeitgrenzen des Aktorplaners (Status: `CONFIRMED_BY_CODE_AND_TEST_SEARCH`).**

| Seite | Aussage | Stelle |
|---|---|---|
| SSOT | „Die firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten werden.“ | [TEMPERATURE_CONTROL](../TEMPERATURE_CONTROL.md) Z. 155; [ACTUATOR_TIMING](../ACTUATOR_TIMING.md) Z. 165; [SETTINGS_AND_STORAGE](../SETTINGS_AND_STORAGE.md) Z. 217–223 |
| SSOT | Nachlaufzeit „innerhalb firmwarefester Mindest- und Maximalgrenzen“; Mindest-Ein/-Aus „innerhalb firmwarefester Grenzen“ (akzeptierte Entscheidung `[x]`) | ACTUATOR_TIMING Z. 240, 330; Konkrete Sekundenwerte bleiben `TBD_COMMISSIONING`, „sofern sie nicht als firmwarefeste Mindestgrenze aus Sicherheitsgründen bereits vorher definiert werden müssen“ (Z. 12–14) |
| SSOT | „firmwarefeste Grenzen können durch Konfiguration nur verschärft werden“ | [SPECIFICATION_REVIEW](../SPECIFICATION_REVIEW.md) Z. 128 |
| Code | `classifyActuatorPlannerParameters` (`actuator_plan_types.hpp`) prüft ausschliesslich Relationen (alle Zeiten `> 0`, Mindest-Ein ≤ Fenster, Kappe ≥ Mindest-Ein, Quote `(0,1]`) und die Obergrenze 2^53 für das Schaltfenster; **keine** Konstante für Mindesttotzeit, Mindest-Ein/-Aus oder Nachlauf-Min/-Max. Dieselbe Funktion wird in Application-Writer, Run-Persistenz, beiden Codecs und Planner verwendet (fünf Dateien); eine weitere zeitbezogene Grenzprüfung habe ich dort nicht gefunden |
| Test/Akzeptanz | Suche nach `Mindesttotzeit`/`minimum dead` in `lib/`, `main/`, `test/` ohne Treffer; keine Zeile in `ACCEPTANCE_TESTS.md` | Suche 2026-12-07 |
| Gegenbeispiel | Der Thermalschutz hat dagegen firmwarefeste Grenzen (`kThermalSafetyMin/Max…`) mit Tests | `thermal_safety_supervisor.hpp` Z. 95–100 |

Bewertung: **SSOT fordert, Code und Tests erzwingen es nicht.** Wirkung: Ein formal gültiger Planner-Parametersatz kann eine
beliebig kleine Polaritäts-Totzeit (ab 1 ms) oder einen beliebig langen Nachlauf enthalten. In C1 (Leistungspfad stromlos)
ist das ein Vertrags-, kein Leistungsrisiko; vor **C2** (bestromt, Richtungswechsel) ist es ein Safety-Vertragsbefund.
Ob und mit welchen Zahlen firmwarefeste Grenzen eingeführt werden, ist eine **Ownerentscheidung mit Sicherheitsbegründung**
und nicht Teil dieses Plans (Paket B1).

**V2 – Grundlage des Request-Watchdogs (Status: `CONFIRMED_BY_CODE_READING`, Messgrössen offen).**

| Seite | Aussage | Stelle |
|---|---|---|
| SSOT | Der Watchdog-Zeitraum „wird aus Reglerzyklus, Sensorzyklus und maximaler zulässiger Softwarelatenz abgeleitet“; der Wert steht auf der Liste der offenen Werte | ACTUATOR_TIMING Z. 303, 370 |
| SSOT | nominaler Messzyklus „ungefähr 2 Sekunden“, ein neuer Regelmesswert entsteht „nominal ungefähr alle zwei Sekunden“; Tasktakt kann feiner sein | [SENSOR_TUNING_COMMISSIONING](../SENSOR_TUNING_COMMISSIONING.md) Z. 16–24 |
| Code | Eine neue `ControlRequest` entsteht **nur bei frischer Evidenzpublikation** (`freshPublication`), nicht bei jedem Tick | `fermentation_application.cpp` `tickControlChain()` |
| Code | `request.identity.createdAtMonotonicMillis` ist der **Auswertezeitpunkt der Sensorevidenz** (`input.sampleTimestampMonotonicMillis`), nicht der Tickzeitpunkt | `temperature_control.cpp` (Request-Identität), `fermentation_application.cpp` Zuweisung `sampleTimestampMonotonicMillis` |
| Code | Der Planner vergleicht `requestWatchdogMillis` gegen dieses Alter: bei Ankunft (`StaleOnArrivalWatchdog`) und im Lauf (`runningWatchdogTripped`) | `actuator_planner.cpp` |
| Code | Keine Konstante, Relation oder Untergrenze, die den Watchdog an Evidenzperiode oder Latenz bindet; der Planner kennt die Evidenzperiode nicht | Code-Suche; `classifyActuatorPlannerParameters` verlangt nur `> 0` |

Bewertung: Die Ableitungsregel der SSOT ist **dokumentiert, aber im Code nicht abgesichert**, und die Zeitbasis (Alter ab
Evidenzauswertung) macht die Evidenzperiode **plus** Pipeline-Latenz zur Mindestanforderung. Ein zu kurzer Wert löst im
normalen Lauf fail-closed aus (Stop, Fehler: funktionsunfähig, nicht gefährlich), ein zu langer verzögert die Erkennung einer
veralteten Anforderung. Die reale Evidenzperiode und die Latenz sind **Messgrössen** (Klasse C, externe Fachperson); die
Relation und ein möglicher Code-/Admission-Schutz sind **Vertragsfragen** (Klasse B). Ergänzende Klarstellung zu PR #224:
die dortige Aussage „Regeltakt nicht als Konstante“ gilt unverändert; präzisiert wird die Zeitbasis (Evidenzpublikation).

**Beide Befunde sind dem Owner vorgelegt (§7), nicht still aufgelöst, und lösen ohne Freigabe keine Implementierung aus.**

## 3. Arbeitspaketmodell

Je Paket: **Eigentümer** (owning Issue), **Evidenzart** (D = dokumentarisch, T = digital/Host-Test, M = Messung/Beobachtung durch
Fachperson, Q = Qualifikation/Sicherheitsbeurteilung durch Fachperson), **Voraussetzung**. Das Modell erhält die bestehenden
Akzeptanzkriterien unverändert; Technik-Evidenz und Freigaben bleiben getrennt.

### Klasse A – bereits begründbare Anforderungen (ohne Messung ableitbar)

| ID | Inhalt | Eigentümer | Art | Voraussetzung |
|---|---|---|---|---|
| A1 | Strukturelle Gültigkeit (Relationen, Ordnung der Thermalbänder, Aussengrenzen) ist vorhanden und getestet; nur inventarisieren und verlinken | #35 | D | – |
| A2 | **Konsistenzmatrix** der Parameterbeziehungen als Relationen **ohne Zahlen** (z. B. Watchdog ↔ Evidenzperiode + Latenz; Mindest-Aus ↔ Totzeit; Nachlauf ↔ Beobachtbarkeit/Wärmeabfuhr; Probenalter ↔ Evidenzperiode; Thermalbänder ↔ Luftlimits ↔ Sensorplausibilität); Eingabe: G-P1-Entscheidungsgrundlage | #35 | D | Freigabe dieses Plans |
| A3 | **Ein kanonischer Parameterort je Gruppe** und Ablösebedingung der Trial-Pfade (compile-time-Trial-Profil, `planner set`/`thermal set`-Konsole): kein zweiter dauerhafter Ort, Trial-Pfad nur mit benannter Ablösebedingung | #35 (Owner entscheidet, §7 D4) | D | A2 |

### Klasse B – fehlende technische Vertragsnachweise (Code ↔ SSOT)

| ID | Inhalt | Eigentümer | Art | Voraussetzung |
|---|---|---|---|---|
| B1 | **V1:** (1) Bestandsaufnahme aller Schreib-/Ladepfade gegen den einzigen Gültigkeitsstellvertreter; (2) **Ownerentscheid**, ob und welche firmwarefesten Zeitgrenzen eingeführt werden (Sicherheitsbegründung, Zahlen vom Owner, nicht vom Agenten); (3) nach Freigabe: Vertragsänderung samt Kompatibilität für bereits persistierte Parametersätze (fail-closed bei Unterschreitung), Tests, `ACCEPTANCE_TESTS`-Zeilen | #35 (Vertrag), Safety-Anteil mit #36 abgestimmt | D → T | Owner D2/D3; Umsetzung erst nach Freigabe |
| B2 | **V2:** (1) digitale Bestätigung der Zeitbasis (Alter ab Evidenzauswertung, Publikationsrhythmus) als Befundbericht; (2) Optionen zur Absicherung ohne Zahlen (nur dokumentierte Ableitungsregel; Prüfung bei Parametrierung/Admission; Planner-seitige Relation); (3) Ownerentscheid; (4) nach Freigabe: Umsetzung und Tests | #35 | T → D | Owner D3 |
| B3 | Akzeptanzlücke: Prüfzeilen für B1/B2 in `ACCEPTANCE_TESTS.md` (neue IDs erst nach Entscheid) | #35 | D | B1/B2 |
| B4 | Produktiver Fault-Reset/Rearm (Watchdog-Latch, Thermal-Trip): bleibt offen in #35/#36 (R1-Plan §7); hier nur als Abhängigkeit geführt, nicht gelöst | #35 / #36 | – | – |

### Klasse C – messabhängige Parameter (Messung → Wert, Wert nur durch den Owner)

Alle Messdaten entstehen in den Eigentümer-Issues (#34, #33/C2) und werden von #35 **konsumiert**, nicht erneut erhoben:

| ID | Parametergruppe (Scope Issue #35) | Messgrundlage aus | Art |
|---|---|---|---|
| C1 | vier PI-Sätze (Luft/Produkt × Heizen/Kühlen), Neutralband, max. Quote, Luftlimits (Reduktion/Sperre) | #34 Messreihen, Sprungantworten | M |
| C2 | Schaltfenster, Mindest-Ein/-Aus, Totzeit, Impulskappe, Gegenrichtung (Schwelle, Dauer, Versuche), Nachlaufzeiten | #34/#33 thermische Reaktion, Wärmeabfuhr | M |
| C3 | Request-Watchdog (Evidenzperiode, Latenz als Messgrössen) und Probenalter | reale Perioden/Latenzen aus Lauf-Logs | M |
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

## 4. Auflösung des Zyklus (Revisionsmodell, ohne Zahlen)

Die Parameter werden nicht in einem Schritt „fertig“, sondern in **nummerierten Revisionen derselben Quelle** geführt. Jede Revision
hat einen Status und eine Geltung; keine Revision ersetzt die Anforderungen der nächsten.

| Revision | Geltung | Gate | Entsteht aus | Löst Kante |
|---|---|---|---|---|
| R-C1 | technisch gültiger Satz inkl. Thermalschutz für C1 bei **stromlosem** Leistungspfad | `G-P1` | A2 und G-P1-Entscheidungsgrundlage; keine Messung nötig | Rückkante 1 |
| R-C2 | konservativer, am realen Aufbau begründeter Rahmen für beaufsichtigte, begrenzte erste bestromte Läufe, getragen von der unabhängigen Schutzebene und den C2-Vorbedingungen (a)–(d) | `G-P2` | Datenblätter, Aufbau, Fachperson; **keine** finalen Werte | Rückkanten 2 und 3 |
| R-FINAL | gemessen und qualifiziert | #35 Definition of Done | #34-Messreihen, Klasse C und D | inhaltliche Gegenkante |

Eigenschaften: (1) **eine** Quelle, mehrere Revisionen mit Status `PROPOSAL`/`APPROVED_C1`/`APPROVED_C2`/`FINAL`; (2) die bestehenden
Trial-Pfade sind Übergangsmechanismen mit benannter Ablösebedingung (A3), keine eigene Wahrheit; (3) jede Wertänderung am Image
bleibt an Hash-Bindung und Gate (`G-T`) gebunden; (4) ob R-C2 überhaupt als Zwischenstand gewünscht ist oder der Owner zuerst die
Messungen unter reiner Aufsicht ohne Regelung bevorzugt (Issue-#33-Pfad), ist **Ownerentscheid D1**.

**Keine doppelte Testkampagne – Evidence-Eigentum je Kriterium** (eine Kampagne, mehrere Konsumenten):

| Kriterium | Eigentümer der Kampagne | Konsumenten |
|---|---|---|
| `HW-R1-C1` (K1–K8, Lüfter/Nachlauf/Fail-closed, stromlos) | #32 ([Gatepaket C1](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/a990142844b394d5ee28859e6a1b6b989f99543e/docs/audits/R1_C1_GATE_PACKAGE.md)) | #35 (R-C1-Bestätigung), #36 |
| `HW-R1-C2`, begrenzter Peltier-/Leistungspfad, Schutzebene | #33 | #34 (sicherer Rahmen), #35 (R-C2) |
| thermische Messreihen, Offsets, Sensorpositionen, Referenzmessung | #34 (Messprotokolle) | #35 (Klasse C), #36 |
| Sprungantwort, Sollwerthalten, Überschwingen, Notgrenze | **eine** Kampagne, geführt über #34-Protokolle und #35-Akzeptanz; Zuordnung im Schnitt 1 mit dem Owner bestätigt | #36/#37 |

## 5. Schnitte der Folgearbeit (jeweils eigene Freigabe; nichts davon in diesem Plan-Commit)

| Schnitt | Inhalt | Art | Gate |
|---|---|---|---|
| 1 | A2/A3 und Evidence-Eigentum in die kanonische SSOT-Stelle von #35 einarbeiten (Relationen ohne Zahlen, Revisionsmodell, Kampagnenzuordnung) | Dokumentation | Plan-SHA-Freigabe, Review |
| 2 | B1(1) und B2(1): digitale Befundbestätigung (Bestandsaufnahme der Pfade, Zeitbasis) und Befundbericht; falls Charakterisierungstests nötig sind, nur mit ausdrücklicher Freigabe | Befund | Owner |
| 3 | B1(3)/B2(4)/B3: Vertragsänderung samt Tests, **nur nach Ownerentscheid zu D2/D3** und eigenem Plan, mit Kompatibilitäts- und Recovery-Betrachtung (persistierte Sätze, Run-Snapshot) | Implementierung | eigener Plan und Freigabe |
| 4 | Revision R-C2/R-FINAL: nur nach Messdaten und Ownerfreigabe in #35 | Parameter | `G-P2`, #34-Daten |

Jede Stufe hält an, bevor die nächste beginnt. Pre-Ready, Ready und Merge liegen ausschliesslich beim Owner.

## 6. Tests, Nachweise und Dokumentationswirkung

Dieser Plan enthält keinen Code und führt keine Tests aus. Nachweise des Plan-Schnitts: Links und Zeilenverweise geprüft,
Geheimnisscan, `git diff --check`. Dokumentationswirkung dieses Schnitts: nur dieser Plan; die ROADMAP trägt den Eintrag zur
Weiterplanung bereits aus PR #224 (zur Vermeidung eines Merge-Konflikts in derselben Tabellenzelle); nach dem Merge von PR #224
wird die Roadmap auf diesen Plan verlinkt. Die Ableitung neuer `SIM-`/`HW-`-Zeilen erfolgt erst in Schnitt 3 nach Ownerentscheid.

## 7. Offene Entscheidungen des Owners

| Nr. | Entscheidung | Optionen (ohne Zahlen) | Vorschlag des Plans |
|---|---|---|---|
| D0 | Freigabe der exakten Plan-SHA dieses Plans | – | – |
| D1 | Revisionsmodell R-C1 → R-C2 → R-FINAL bestätigen oder Variante ohne R-C2 (nur beaufsichtigte Messung ohne Regelung, Issue-#33-Pfad) | Modell mit R-C2 / Modell ohne R-C2 | Modell mit R-C2, weil es Rückkanten 2 und 3 auflöst; Entscheid beim Owner |
| D2 | V1: Sollen firmwarefeste Zeitgrenzen für Mindesttotzeit/Mindest-Ein/-Aus/Nachlauf eingeführt werden, und wann (vor C2 oder erst mit R-FINAL)? Zahlen und Sicherheitsbegründung ausschliesslich vom Owner | jetzt vor C2 / mit R-FINAL / SSOT-Anforderung aufweichen | vor C2, weil SSOT sie verlangt und Polaritätsumkehr bestromt stattfindet; Entscheid beim Owner |
| D3 | V2: Absicherung der Watchdog-Grundlage | nur Ableitungsregel dokumentieren / Prüfung bei Parametrierung bzw. Admission / Planner-Relation | Befundbericht (Schnitt 2) abwarten, dann entscheiden |
| D4 | A3: Kanonischer Parameterort je Gruppe und Ablösebedingung der Trial-Pfade | Trial-Pfad bis R-FINAL erhalten / früher ablösen | Entscheid nach Schnitt 1 |
| D5 | Kampagnenzuordnung der Sprungantwort/Sollwerthalten-Kampagne (§4) | #34-geführt / #35-geführt / getrennt | #34-geführte Protokolle, #35 konsumiert |
| D6 | Basis und Reihenfolge der Folge-PRs (nach Merge von #224 auf `main`, gestapelt nur mit ausdrücklicher Freigabe) | nach Merge / gestapelt | nach Merge |

## 8. Risiken und Grenzen

- **R1** Vertragsänderung B1 greift in persistierte Parametersätze und Run-Snapshots ein (Schema/Recovery): eigener Plan, Kompatibilität
  fail-closed, Migrationsentscheid beim Owner.
- **R2** Eine zu enge Zeitgrenze kann bestehende Trial-Sätze ungültig machen; Wirkung auf PR #224/#32-Vorbereitung wird in Schnitt 3 geprüft.
- **R3** R-C2 wird als Freigabe missverstanden: er ist ein Parameter-Revisionsstand, keine Aktor- oder Sicherheitsfreigabe.
- **R4** Messgrössen (Evidenzperiode, Latenz) werden aus Plausibilität statt Messung angesetzt: ausgeschlossen, Klasse C.
- **Grenzen:** `ACTUATOR_RELEASE=NO`; keine Gerätearbeit, keine Parametrierung, kein Flash, keine Betriebs-/Schutzwerte in diesem Plan; Summer
  `NOT_REQUIRED_R1`; OTA nicht Release 1.
