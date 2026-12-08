# Issue #35 – Schnitt 3: Erzwingung der firmwarefesten Zeitgrenzen (V1) – Plan, Revision 2 (Vorbereitung)

Status: **Planentwurf zur Review und Ownerfreigabe der exakten Plan-SHA. Keine Implementierung.**
Auftrag: Owner-Anweisung 2026-12-08 „GO für die Vorbereitung von Schnitt 3“ nach Independent Review und Fix Verification von Schnitt 1 und 2
(PR #225); Revision 2 arbeitet das Korrekturdelta „PR #225 – Schnitt 3, Plan Rev. 1“ (Review-HEAD `711638008172fa4a75e678a105a667dce1a9af6e`) in der
Plandatei selbst ein. Übergeordneter Plan: `docs/tasks/issue-35-dependency-resolution-plan.md` Rev. 3 (freigegebene SHA
`2f71b6f705cc74f7894e7f36a9b093f8c059fc59`), Schnitt 3 laut §5, Übergang Ü5.

```text
PLAN_ONLY=YES                        IMPLEMENTATION_GO=NOT_REQUESTED
OE1_VALUES=NOT_PROVIDED              MACHINE_PARAMETER_VALUES_PROPOSED=NONE
ACTUATOR_RELEASE=NO                  C1=NOT_RUN   C2=BLOCKED
G-P1/G-P2/G-T/G-C1/G-C2=NOT_GRANTED
```

Dieser Plan enthält **keine Zahl**. Die Zahlen der firmwarefesten Grenzen und ihre Sicherheitsbegründung legt ausschließlich der Owner fest (OE1).
Ohne diese Eingabe ist der Plan nicht ausführbar; die Umsetzung beginnt erst nach Freigabe der exakten Plan-SHA **und** nach OE1.

## 1. Ziel und Nicht-Ziele

**Ziel:** Die verbindliche SSOT-Anforderung „firmwarefeste Grenzen, die durch Konfiguration nur verschärft werden können“ für die
Aktorplaner-Zeitparameter im Code erzwingen und beweisen (Paket B1(3) und B3 des übergeordneten Plans).

**Nicht-Ziele:**
- Keine Festlegung, Ableitung oder Empfehlung von Zahlen; keine Betriebs- oder Schutzwerte; keine Lockerung der Anforderung.
- Kein Softwaredelta zu V2 (Request-Watchdog) und keine Erledigung von V2 aus diesem Plan: V2/OE2 (integrierte Vertragsbewertung, fehlender Nachweis auf
  Anwendungsebene, Hauptschleifenüberwachung) bleibt ein **offener, separater Befund** des Befundberichts (§3.3, §5) in der Zuständigkeit des
  Owners (OE2). Der Watchdog erhält hier keine Grenze.
- Keine Änderung der Prioritätsordnung des Planners, des Interlocks, der Thermalschutzgrenzen oder der PI-Parameter.
- Kein produktiver Producer für PI-, Sensorqualitäts- und Thermalwerte (A3, #106), keine Aktorfreigabe, kein Flash, keine Gerätearbeit,
  keine Änderung am G-P1-Stand.
- Kein neues Persistenzformat, keine Schema-Migration, solange der Owner sie nicht ausdrücklich wählt (Entscheidung E2).

## 2. Verifizierte Ausgangslage

Quellen: Befundbericht `docs/audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md` (B1-F1 bis B1-F4), Code-Stand `lib/`, `main/`, `test/` identisch mit `main`
`964d3d3`.

- **SSOT-Anforderung:** `TEMPERATURE_CONTROL.md` („firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten werden“, Z. 155),
  `ACTUATOR_TIMING.md` (Schaltfenster Z. 34–48, Mindesttotzeit Z. 165, Nachlauf innerhalb firmwarefester Mindest- und Maximalgrenzen Z. 240, Mindest-Ein/-Aus innerhalb
  firmwarefester Grenzen Z. 330), `SETTINGS_AND_STORAGE.md` (Z. 223, 231), `SPECIFICATION_REVIEW.md` (Z. 128: „nur verschärft“).
- **Code:** `classifyActuatorPlannerParameters` (`actuator_plan_types.hpp:157`) prüft ausschließlich Relationen und die Obergrenze 2^53 des
  Schaltfensters; es gibt keine Konstante für Mindesttotzeit, Mindest-Ein/-Aus oder Nachlauf-Min/-Max.
- **Genau ein Gültigkeitsstellvertreter:** Alle validierenden Pfade P1 und P3–P11 des Befundberichts (§2.1) führen über diese Funktion; P2 hat
  keine eigene Prüfung (Syntaxfehler erreichen den Writer nicht, `planner clear` ist ein gültiges Entfernen), P12 (Konstruktor) prüft erst beim
  Verbrauch. Der
  Thermalschutz zeigt das Vorbild im Repo: firmwarefeste Konstanten `kThermalSafetyMin…/Max…` in `thermal_safety_supervisor.hpp` mit Tests.
- **Persistierte Sätze:** Der Planner-Satz liegt in `ServiceConfiguration` (Konfigurationsdokument) und als Snapshot im aktiven Run-Checkpoint
  (Schema ≥ 6). `planner set` bleibt über Neustarts bestehen (G-P1-Entscheidungsgrundlage, „Lebensdauer der Werte“). Ein **tatsächlich gespeicherter**
  Satz ist im Repository nicht belegt (C0: `planner state=absent`, `planner`-Befehle ausgeschlossen; `G-P1` nicht erteilt; Produktionsimages ohne Satz);
  ein Altbestand ist hypothetisch, eine Geräteabfrage findet nicht statt.
- **Dekodierung eines ungültigen Konfigurationssatzes (Code-Lesen, kein Test für genau diesen Fall):** `decodeServiceConfigurationPayload`
  liefert `InvalidWireValue`; der Graph-Scan wertet das als `ConfigurationGraphSemanticFailure` (`configuration_graph_store.cpp:283–286`).
  Beim Laden wird der Zweig mit diesem Fehler nicht übernommen; es folgt der Fallback-Zweig, und scheitern alle Kandidaten, endet das Laden mit
  `ConfigurationGraphIntegrityFailure` (`toLoadStatus`, `:633–643`; Ladeschleife `:1105–1180`), im Recovery-Dienst mit
  `ConfigurationRecoveryStatus::ConfigurationIntegrityFailure` (`configuration_recovery_service.cpp:36–57`), also dem Safety-Fehler der
  **gesamten** Konfiguration, nicht nur des Planner-Satzes. Vorhandene Tests decken Commit-Auflösungen mit `GraphSemanticFailure`
  (`test_configuration_graph_store.cpp:1404, 1739`), nicht den Fall eines unzulässigen Planner-Satzes beim Boot.
- **Testlage (B1-F2):** Negativtests der Ungültigkeit sind vorhanden für Writer, Planner (I-2a/I-2b), Konfigurations-Serialisierung
  (`minimumOnMillis = 0`) und die Dekodierung eines nicht endlichen Schwellwerts; für den Run-Checkpoint-Decoder (P8) wurde per Suche keiner
  gefunden.

## 3. Umfang der Erzwingung

### 3.1 Betroffene Felder (Existenz der Grenze verbindlich, Zahlen: OE1, offen)

Zu unterscheiden sind **(a)** die verbindliche Existenz einer firmwarefesten Grenze (bestehende Anforderung der SSOT, nicht zur Auswahl gestellt, eine
Änderung wäre ein eigener begründeter Ownerentscheid) und **(b)** der noch offene fachlich qualifizierte Zahlenwert (OE1, Zahlen und
Sicherheitsbegründung ausschließlich vom Owner). Die Spalte „Grenzart“ benennt Untergrenze und Obergrenze getrennt; eine leere Wertzelle heißt
„Zahl offen“, nicht „keine Grenze“.

| Feld (`ActuatorPlannerParameters`) | SSOT-Anknüpfung (Existenz der Grenze) | Grenzart laut SSOT | Zahl (OE1) |
|---|---|---|---|
| `polarityDeadTimeMillis` | `TEMPERATURE_CONTROL.md` („firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten werden“), `ACTUATOR_TIMING.md`, `SETTINGS_AND_STORAGE.md` | **Untergrenze** (verbindlich) | offen |
| `minimumOnMillis` | `ACTUATOR_TIMING.md` („Mindest-Ein- und Mindest-Auszeit innerhalb firmwarefester Grenzen“, Zeile 104, 330) | feste Grenzen; Unter-/Obergrenze je nach Ownerfestlegung, SSOT nennt keine Richtung | offen |
| `minimumOffMillis` | dieselbe Stelle | wie `minimumOnMillis` | offen |
| `switchingWindowMillis` | `ACTUATOR_TIMING.md` („Gemeinsames zeitproportionales Schaltfenster“, Zeile 35–48: Serviceeinstellung „innerhalb firmwarefester Grenzen“, nicht außerhalb des „freigegebenen Bereichs“, nicht so kurz, dass es „faktisch zu hochfrequentem Peltier-PWM“ wird) | **Untergrenze** (kein hochfrequentes PWM) und **Obergrenze** (freigegebener Bereich); die vorhandene Obergrenze 2^53 ist nur eine Arithmetik-Schranke, nicht der fachliche Bereich | offen |
| `outerFanPostRunMillis` | `ACTUATOR_TIMING.md` (Zeile 240: „innerhalb firmwarefester Mindest- und Maximalgrenzen“) | **Untergrenze und Obergrenze** (verbindlich) | offen |
| `innerFanPostRunMillis` | `ACTUATOR_TIMING.md` („konfigurierbar“); 0 = kein Nachlauf ist zulässig | SSOT nennt keine firmwarefeste Grenze; ob eine **Obergrenze** besteht, ist Ownerfrage | offen |

**Abgrenzung, Vertragsbefund mit Zuständigkeit:** Die Inventur der Rev. 3 des übergeordneten Plans (§2.3, V1) führte `switchingWindowMillis` nicht
auf; der Schnitt-3-Plan nimmt das Schaltfenster **in den Umfang** auf, weil `ACTUATOR_TIMING.md` es ausdrücklich an firmwarefeste Grenzen bindet. Das ist
eine Ergänzung der Inventur, keine Änderung einer Anforderung und keine Lockerung. Nicht in den Umfang fallen und als **verbleibender
Vertragsbefund** geführt werden (Zuständigkeit: #35 für den Vertrag, #36 für den Safety-Anteil, Entscheid beim Owner): die Impulsgrenze
`pulseAccumulatorCapMillis` (`ACTUATOR_TIMING.md` Zeile 89 nennt „eine feste Obergrenze“ des Akkumulators, Zeile 186/367 führen die Carry-Grenze
als `TBD_COMMISSIONING`; ob das eine firmwarefeste Grenze im Sinne von V1 ist, ist nicht entschieden). Übrige Felder (Gegenrichtung: Quote und Dauer,
Watchdog) tragen in der SSOT keine firmwarefeste Grenze und bleiben unverändert; der Watchdog ist V2.

Die SSOT-Formulierung „nur verschärft“ (`SPECIFICATION_REVIEW.md` Zeile 128) bedeutet: Konfiguration darf nur innerhalb der Grenzen liegen, nie außerhalb.
Daraus folgt keine zusätzliche Relation; sie ist die Grenze selbst.

### 3.2 Konstruktionsprinzip (KISS, Repository-first)

- Die Grenzen stehen als `inline constexpr`-Konstanten neben `classifyActuatorPlannerParameters` (Muster des Thermalschutzes); `classify`
  bleibt der **einzige** Gültigkeitsstellvertreter, es entsteht keine zweite Prüfung und keine zweite Parameterquelle.
- Konsistenz der Grenzen mit den bestehenden Relationen (z. B. Mindest-Ein ≤ Fenster, Kappe ≥ Mindest-Ein, 2^53) wird per `static_assert`
  beziehungsweise Test belegt; ein Widerspruch zwischen Owner-Zahlen und bestehenden Relationen wird dem Owner vorgelegt, nicht still aufgelöst.
- Keine Zahl erscheint in Konsolenhilfe, Dokumenten oder Tests ohne Bezug auf die Ownerangabe; `TBD_COMMISSIONING` ist nie ein Laufzeitwert.

## 4. Entscheidungen des Owners (vor der Umsetzung)

| Nr. | Entscheidung | Inhalt |
|---|---|---|
| E1 (= OE1) | Grenzwerte | Zahlen und Sicherheitsbegründung je Zeile aus §3.1, einschließlich der Frage zum Innenlüfter-Nachlauf und der Zuordnung der Impulsgrenze. Die **Existenz** der Grenzen ist verbindlich und steht nicht zur Auswahl. Ohne E1 keine Umsetzung. |
| E2 | Vertragsfrage zu bereits gespeicherten Werten | siehe §4.1; **offene Vertragsfrage**, keine Empfehlung |

### 4.1 E2 – Werte unterhalb oder oberhalb der neuen Grenzen in gespeicherten Daten

**Bedarf.** Ein tatsächlicher Kompatibilitätsbedarf ist im Repository **nicht belegt**: Der einzige dokumentierte Gerätelauf mit dem Trial-Image
(C0, `NOT_PASS`) hat `planner`-Befehle ausdrücklich ausgeschlossen (`R1_C0_GATE_PACKAGE.md`, nur lesend) und `planner state=absent` gemeldet;
`G-P1` ist nicht erteilt, `C1=NOT_RUN`, Produktionsimages tragen keinen Satz. Ein Altbestand ist damit **hypothetisch**; eine Geräteabfrage findet nicht
statt. Der Plan begründet keine Option mit möglichen Trial-Altbeständen. Entscheidend sind die bestehenden Verträge:

- `SETTINGS_AND_STORAGE.md`, „Serviceparameter innerhalb harter Grenzen“: „Technische Werte sind nur innerhalb firmwarefester Bereiche speicherbar.
  Ein fehlender oder ungültiger Wert erzeugt keine unsichere Annahme; die Funktion wird gesperrt, wenn kein eindeutig sicherer Ersatzwert existiert.“
  Zu den Datenintegritäts- und Validierungsregeln zählt außerdem die Liste „Firmwarefeste Grenzen“.
- #106-Snapshotvertrag (`RUN_PERSISTENCE.md`, „Schema 6: unveränderlicher Planner-Snapshot pro Run“): Der Snapshot ist „vollständig validiert“ und
  unveränderlich; Current und Fallback tragen ihn byte-identisch; weder RAM noch Planner dürfen Werte aus der aktuellen Service-Konfiguration ergänzen.
  Ein Lauf ohne Block ist actor-free.

**Offene Vertragsfragen (Entscheid beim Owner, keine stillschweigende Vertragsänderung):**

| Nr. | Frage |
|---|---|
| Q1 | Gilt „nur innerhalb firmwarefester Bereiche speicherbar“ auch rückwirkend für bereits gespeicherte Datensätze, oder nur für neue Schreibvorgänge? |
| Q2 | **Konfigurationsintegrität:** Darf ein einzelner Planner-Satz außerhalb der Grenzen die gesamte Konfiguration (Integritätsfehler, Safety-Fehler `ConfigurationIntegrityFailure`) betreffen, oder soll er auf den Planner-Satz begrenzt bleiben? |
| Q3 | **Gespeicherter aktiver Lauf:** Darf der unveränderliche, „vollständig validierte“ Run-Snapshot nach einer Firmwareänderung, die Grenzen verschärft, abgelehnt (Lauf nicht wiederherstellbar) oder nur nicht verbraucht (actor-free) werden? Beides ändert die Lesart des #106-Vertrags. |

**Optionen** (nach Bedarf und Komplexität; jede Option hat vertragliche Wirkung; **keine Empfehlung**, bis Q1–Q3 entschieden sind):

| Option | Verhalten | Vertragswirkung und Komplexität (Stand Code-Lesen, §2) |
|---|---|---|
| A | `classify` überall strikt, einschließlich Decoder (P4, P8); kein neuer Zustand | Kleinste Codeänderung, entspricht dem Wortlaut von „nur innerhalb speicherbar“ und „vollständig validiert“. Folge: Ein unzulässiger Satz im Konfigurationsdokument verwirft den Zweig; scheitert auch der Fallback-Zweig, gilt die **gesamte** Konfiguration als `ConfigurationIntegrityFailure` (Q2). Ein aktiver Run-Snapshot außerhalb der Grenzen wird nicht dekodiert (Q3). Gilt nur, wenn ein solcher Datensatz existiert; der Bedarf ist hypothetisch. |
| B | zusätzlicher Wert der Enumeration „strukturell gültig, aber außerhalb der firmwarefesten Grenzen“; strenge Pfade P1, P5, P9, P10, P11, speichertreue Pfade P3, P4, P6–P8 | Größere Änderung (neuer Zustand, geänderte Semantik in sieben Pfaden), **schwächt** die Lesart von „nur innerhalb speicherbar“ und „vollständig validiert“ (Q1, Q3), begrenzt aber den Schaden auf den Planner-Satz. Fail-open-Falle: der Planner-Tick (P10, `actuator_planner.cpp:1094–1105`) prüft einzeln `== Unconfigured`/`== Invalid` und ließe einen neuen Wert ungeprüft durch; P10 müsste ihn ausdrücklich auf `InvalidConfiguration` abbilden und einen eigenen Test erhalten. Der All-Null-Test (`Unconfigured`) bliebe vor jeder Grenzprüfung. Die Serialisierung (P3) müsste speichertreu bleiben, weil sie bei jeder Konfigurationsänderung den ganzen `ServiceConfiguration`-Satz neu schreibt. |
| C | Schemaversion erhöhen und gespeicherte Planner-Sätze bei der Migration verwerfen | Eindeutiges Ergebnis, aber Schema-/Migrationsarbeit und Eingriff in Persistenzverträge; ohne belegten Bedarf nicht begründet. |

**Evidenz für die Entscheidung (digital, ohne neue Tests):** Code-Lesen mit Stellenangaben in §2 und die **bereits vorhandenen** Tests der beteiligten
Mechanismen (Graph-Scan mit ungültigem aktivem Zweig und Promotion des Fallbacks, `test_invalid_active_branch_promotes_complete_fallback`; Abbildung auf
`ConfigurationIntegrityFailure` im Recovery-Dienst, `test_configuration_recovery_service`; Run-Checkpoint-Matrix von Current und Fallback,
`test_load_fallback_orphan_and_schema_epoch_matrix`, `test_current_fallback_snapshot_identity_contract`). Es gibt keinen Test für genau den Fall eines
unzulässigen Planner-Satzes; **zusätzliche Tests werden ohne ausdrückliche Freigabe (F1) nicht geschrieben**, und die Entscheidung E2 hängt nicht von
ihnen ab.

## 5. Umsetzungsschnitte (nach Freigabe der Plan-SHA und E1/E2)

Eigener Branch und eigener Draft-PR auf kanonischem `main`; Folge-PRs gestapelt nur mit ausdrücklicher Ownerfreigabe (Voraussetzung: PR #225 gemergt,
siehe §8). Nach jedem Schnitt hält der Agent nur an, wenn die Freigabe es verlangt.

| Schnitt | Inhalt | Art |
|---|---|---|
| S0 | Entfällt als Pflichtschritt. Ein Charakterisierungstest zum Folgeverhalten ist nur nach ausdrücklicher Freigabe (F1) zulässig und kein Eingang für E2. | – |
| S1 | Konstanten (Unter- und Obergrenzen je Feld getrennt) und Erweiterung von `classifyActuatorPlannerParameters` gemäß E1/E2; Konsistenz-`static_assert`; Einheitentests je Feld an den Grenzen (Grenze, Grenze ∓ 1, 0, Obergrenze) | Implementierung |
| S2 | Negativ- und Konsistenztests je Pfad P1–P11 des Befundberichts, einschließlich der bisher fehlenden Prüfung des Run-Checkpoint-Decoders (P8); Kompatibilitätstests gemäß E2 (gespeicherter Satz unter Grenze: Konfiguration, Fresh-Start, aktiver Run, `planner set`/`clear`) | Tests |
| S3 | Anpassung vorhandener Testfixtures, soweit die Ownerzahlen sie ungültig machen; die Konsole bleibt unverändert (die Ablehnung erscheint bereits als `InvalidCandidate`) | Tests |
| S4 | Dokumentation: `ACTUATOR_TIMING.md`, `TEMPERATURE_CONTROL.md`, `SETTINGS_AND_STORAGE.md` (Bereichsangaben), `R1_C1_GP1_DECISION_BASIS.md` (Wirkung auf die E2-Felder), `ACCEPTANCE_TESTS.md` (neue `SIM-`-Zeilen, B3), `ROADMAP.md`; Wirkung auf die #32-Vorbereitung (Plan R2) | Dokumentation |

Pro Schnitt ein Commit; kein Schnitt ändert eine Aktor-, Planner-Prioritäts- oder Interlock-Logik.

## 6. Tests, Nachweise und Dokumentationswirkung

- **Gezielte lokale Tests (Draft):** `test_actuator_planner`, `test_actuator_planner_writer`, `test_configuration_codecs`,
  `test_run_checkpoint_codec`, `test_configuration_service`, `test_configuration_graph_store`, `test_run_persistence_coordinator`,
  `test_r1_trial_profile_and_commands`, `test_r1_control_chain_integration` sowie alle direkten Konsumenten; Fixtures mit Ownerzahlen.
- **Akzeptanz:** neue `SIM-`-Zeilen in `ACCEPTANCE_TESTS.md` erst nach E1 (B3); Status ausschließlich aus ausgeführten Tests.
- **Pre-Ready:** nur nach abgeschlossenem Independent Review, `OPEN_BLOCKERS=0` und ausdrücklicher Owneranweisung. Eine Änderung am Image betrifft
  die Hash-Bindung der Trial-Evidenz (`G-T` je Image); eine neue Hardware-Evidenz wird dadurch weder erzeugt noch ersetzt.
- **Keine** Gerätearbeit, kein Flash, keine neue C1/C2-Evidenz.

## 7. Risiken und Grenzen

- **R1** Gespeicherte Daten außerhalb der Grenzen (hypothetisch, kein Repository-Beleg): als Vertragsfrage Q1–Q3 in E2 ausgewiesen; die Umsetzung wählt keine Option vor dem Ownerentscheid.
- **R1a** Fail-open im Planner-Tick bei einem neuen Enumerationswert (nur Option B): durch die ausdrückliche Abbildung in P10 und einen eigenen Test abgedeckt (§4.1).
- **R6** V2/OE2 wird fälschlich als durch diesen Plan erledigt gelesen: ausgeschlossen, V2 bleibt ein offener separater Befund (§1).
- **R2** Zu enge Grenzen machen bestehende Trial-Sätze und Testfixtures ungültig: Wirkung auf die #32-Vorbereitung wird in S4 benannt; die Grenzen
  sind Ownerentscheid, nicht Agentenentscheid.
- **R3** Grenzen als Freigabe missverstanden: sie sind eine Untergrenze der Konfiguration, **keine** Aktor- oder Sicherheitsfreigabe; `G-P1`, `G-P2`,
  `G-T`, `G-C1`, `G-C2` und `ACTUATOR_RELEASE=NO` bleiben unberührt.
- **R4** Zahlen aus Plausibilität statt Ownerbegründung: ausgeschlossen (E1).
- **R5** Widerspruch zwischen Ownerzahlen und bestehenden Relationen (z. B. Kappe, Fenster): wird dem Owner vorgelegt (§3.2).
- **Grenzen:** Safety-Beurteilung, Sicherheitsbegründung der Zahlen und jede Hardware- oder Messbewertung liegen bei einer qualifizierten
  erwachsenen Fachperson. OTA nicht Release 1.

## 8. Freigabe und offene Punkte

| Nr. | Gegenstand | Wer |
|---|---|---|
| D0 | Freigabe der exakten Plan-SHA dieses Plans | Owner |
| E1 | Grenzwerte und Sicherheitsbegründung (OE1) | Owner |
| E2 | Vertragsfragen Q1–Q3 und Option A/B/C zu bereits gespeicherten Werten | Owner |
| F1 | Optional: Freigabe von Charakterisierungstests (nur falls gewünscht; kein Eingang für E2; getrennt davon für den Anwendungstest des V2-Watchdogs aus dem Befundbericht) | Owner |
| F2 | Branch-/PR-Ablauf: Diese Plan-Datei liegt vorbereitend auf dem Branch von PR #225. Die Umsetzung erfolgt in einem eigenen PR auf `main` **nach** dem Merge von PR #225 (der Befundbericht ist Eingangsdokument); ein gestapelter PR bräuchte ausdrückliche Freigabe. | Owner |

Nach dem Plan-Commit werden Planpfad, exakte Plan-SHA und diese offenen Entscheidungen im Draft-PR ausgewiesen; danach hält der Agent an.
