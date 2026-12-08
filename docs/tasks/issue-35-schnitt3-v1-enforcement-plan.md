# Issue #35 – Schnitt 3: Erzwingung der firmwarefesten Zeitgrenzen (V1) – Plan, Revision 2 (Planungsgrundlage, Abschlussstand PR #225)

Status: **Planungsgrundlage akzeptiert (D0), Entscheid E2 getroffen (Option A). Keine Umsetzungsfreigabe, keine Implementierung; E1/OE1 offen.**
Auftrag: Owner-Anweisung 2026-12-08 „GO für die Vorbereitung von Schnitt 3“ nach Independent Review und Fix Verification von Schnitt 1 und 2
(PR #225); Revision 2 arbeitet das Korrekturdelta „PR #225 – Schnitt 3, Plan Rev. 1“ (Review-HEAD `711638008172fa4a75e678a105a667dce1a9af6e`) in der
Plandatei selbst ein. Abschlussstand: Owner-Auftrag „PR #225 – Abschluss und Pre-Ready“ (2026-12-08) auf der akzeptierten Planrevision 2
(`aa1197e412ac6659e07156a5d34e98813b88de4f`, `PLAN_FIX_VERIFICATION=PASS`, `OPEN_PLAN_BLOCKERS=0`); das Delta dokumentiert nur die Ownerentscheide D0, E2, F1, F2
und den offenen Stand von E1/OE1, OE2/V2 und der Impulsgrenze. Übergeordneter Plan: `docs/tasks/issue-35-dependency-resolution-plan.md` Rev. 3 (freigegebene SHA
`2f71b6f705cc74f7894e7f36a9b093f8c059fc59`), Schnitt 3 laut §5, Übergang Ü5.

```text
PLAN_ONLY=YES                        IMPLEMENTATION_GO=NOT_REQUESTED
OE1_VALUES=NOT_PROVIDED              MACHINE_PARAMETER_VALUES_PROPOSED=NONE
D0=ACCEPTED_AS_PLANNING_BASIS        E2=OPTION_A (Q1-Q3 geschlossen)
E1_OE1=OPEN                          F1=NO_ADDITIONAL_PREPOSITIONED_TESTS
OE2_V2=OPEN_SEPARATE                 PULSE_ACCUMULATOR_CAP_FINDING=OPEN
ACTUATOR_RELEASE=NO                  C1=NOT_RUN   C2=BLOCKED
G-P1/G-P2/G-T/G-C1/G-C2=NOT_GRANTED
```

Dieser Plan enthält **keine Zahl**. Die Zahlen der firmwarefesten Grenzen und ihre Sicherheitsbegründung legt ausschließlich der Owner fest (OE1).
Ohne diese Eingabe ist der Plan nicht ausführbar; die Umsetzung beginnt erst nach OE1/E1 **und** einer ausdrücklichen Umsetzungsfreigabe. D0 ist
ausschließlich die Akzeptanz als Planungsgrundlage und keine Umsetzungsfreigabe.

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
- Kein neues Persistenzformat, keine Schema-Migration und keine zusätzliche Legacy-Kompatibilitätsklassifikation aufgrund hypothetischer Altbestände (Entscheid E2 = Option A).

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
`pulseAccumulatorCapMillis` (`ACTUATOR_TIMING.md` Zeile 89 nennt „eine feste Obergrenze“ des Akkumulators, Zeile 367 führt die konkrete Impulsakkumulatorgrenze
als `TBD_COMMISSIONING`; Zeile 186 betrifft die davon getrennte Carry-Grenze des Integralanteils und gehört nicht dazu); ob das eine firmwarefeste Grenze im Sinne von V1 ist, ist nicht entschieden). Übrige Felder (Gegenrichtung: Quote und Dauer,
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
| E1 (= OE1) | Grenzwerte | **Offen.** Zahlen und Sicherheitsbegründung je Zeile aus §3.1, einschließlich der Frage zum Innenlüfter-Nachlauf und der Zuordnung der Impulsgrenze, sind fachlich qualifiziert vom Owner zu liefern und nicht Bestandteil des Abschlusses von PR #225; es werden keine Werte ergänzt oder freigegeben. Die **Existenz** der Grenzen ist verbindlich und steht nicht zur Auswahl. Ohne E1 keine Umsetzung. |
| E2 | Vertragsfrage zu bereits gespeicherten Werten | **Entschieden: Option A** (Owner 2026-12-08), siehe §4.1 |

### 4.1 E2 – Werte unterhalb oder oberhalb der neuen Grenzen in gespeicherten Daten (entschieden: Option A)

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

**Ownerentscheid E2 (2026-12-08): Option A.** Der bestehende strikte Validierungs- und Persistenzvertrag bleibt unverändert. Auch beim Laden gelten die
verbindlichen Validierungsanforderungen; die bestehenden Integritäts-, Fallback- und Recoveryverträge bleiben maßgebend. Eine gegebenenfalls fehlende
Wiederherstellbarkeit unzulässiger Altbestände wird als mögliche Folge akzeptiert. Es gibt keine zusätzliche Legacy-Kompatibilitätsklassifikation und keine
Schema-Migration aufgrund hypothetischer Altbestände. Die vorgesehenen Nachweise zur Kompatibilität bleiben Aufgabe des Folge-PRs (S2).

Damit sind die zuvor offenen Vertragsfragen geschlossen:

| Nr. | Frage | Entscheid |
|---|---|---|
| Q1 | Gilt „nur innerhalb firmwarefester Bereiche speicherbar“ auch rückwirkend für bereits gespeicherte Datensätze oder nur für neue Schreibvorgänge? | Die Validierungsanforderungen gelten auch beim Laden. |
| Q2 | Darf ein einzelner Planner-Satz außerhalb der Grenzen die gesamte Konfiguration betreffen (`ConfigurationIntegrityFailure`) oder soll er auf den Planner-Satz begrenzt bleiben? | Es gelten die bestehenden Integritäts-, Fallback- und Recoveryverträge (Folge laut Option A in der Tabelle unten); keine Sonderbehandlung des Planner-Satzes. |
| Q3 | Darf der unveränderliche, „vollständig validierte“ Run-Snapshot nach einer Grenzverschärfung abgelehnt oder nur nicht verbraucht werden? | Der #106-Vertrag bleibt strikt (Option A); eine fehlende Wiederherstellbarkeit eines unzulässigen Altbestands wird als mögliche Folge akzeptiert. |

**Optionen** (Entscheidungsgrundlage; gewählt ist A):

| Option | Verhalten | Vertragswirkung und Komplexität (Stand Code-Lesen, §2) | Entscheid |
|---|---|---|---|
| A | `classify` überall strikt, einschließlich Decoder (P4, P8); kein neuer Zustand | Kleinste Codeänderung, entspricht dem Wortlaut von „nur innerhalb speicherbar“ und „vollständig validiert“. Folge: Ein unzulässiger Satz im Konfigurationsdokument verwirft den Zweig; scheitert auch der Fallback-Zweig, gilt die **gesamte** Konfiguration als `ConfigurationIntegrityFailure` (Q2). Ein aktiver Run-Snapshot außerhalb der Grenzen wird nicht dekodiert (Q3). Gilt nur, wenn ein solcher Datensatz existiert; der Bedarf ist hypothetisch. | **gewählt** |
| B | zusätzlicher Wert der Enumeration „strukturell gültig, aber außerhalb der firmwarefesten Grenzen“; strenge Pfade P1, P5, P9, P10, P11, speichertreue Pfade P3, P4, P6–P8 | Größere Änderung (neuer Zustand, geänderte Semantik in sieben Pfaden), **schwächt** die Lesart von „nur innerhalb speicherbar“ und „vollständig validiert“ (Q1, Q3), begrenzt aber den Schaden auf den Planner-Satz. Fail-open-Falle: der Planner-Tick (P10, `actuator_planner.cpp:1094–1105`) prüft einzeln `== Unconfigured`/`== Invalid` und ließe einen neuen Wert ungeprüft durch; P10 müsste ihn ausdrücklich auf `InvalidConfiguration` abbilden und einen eigenen Test erhalten. Der All-Null-Test (`Unconfigured`) bliebe vor jeder Grenzprüfung. Die Serialisierung (P3) müsste speichertreu bleiben, weil sie bei jeder Konfigurationsänderung den ganzen `ServiceConfiguration`-Satz neu schreibt. | nicht gewählt |
| C | Schemaversion erhöhen und gespeicherte Planner-Sätze bei der Migration verwerfen | Eindeutiges Ergebnis, aber Schema-/Migrationsarbeit und Eingriff in Persistenzverträge; ohne belegten Bedarf nicht begründet. | nicht gewählt |

**Evidenz der Entscheidungsgrundlage (digital, ohne neue Tests):** Code-Lesen mit Stellenangaben in §2 und die **bereits vorhandenen** Tests der beteiligten
Mechanismen (Graph-Scan mit ungültigem aktivem Zweig und Promotion des Fallbacks, `test_invalid_active_branch_promotes_complete_fallback`; Abbildung auf
`ConfigurationIntegrityFailure` im Recovery-Dienst, `test_configuration_recovery_service`; Run-Checkpoint-Matrix von Current und Fallback,
`test_load_fallback_orphan_and_schema_epoch_matrix`, `test_current_fallback_snapshot_identity_contract`). Es gibt keinen Test für genau den Fall eines
unzulässigen Planner-Satzes. F1 ist entschieden: keine zusätzlichen vorgelagerten Charakterisierungstests; die regulären geplanten Tests des Folge-PRs
(§5, §6) bleiben bestehen, und E2 hängt nicht von zusätzlichen Tests ab.

## 5. Umsetzungsschnitte (nach E1/OE1 und ausdrücklicher Umsetzungsfreigabe; E2 entschieden)

Eigener Branch und eigener Draft-PR auf kanonischem `main`; Folge-PRs gestapelt nur mit ausdrücklicher Ownerfreigabe (Voraussetzung: PR #225 gemergt,
siehe §8). Nach jedem Schnitt hält der Agent nur an, wenn die Freigabe es verlangt.

| Schnitt | Inhalt | Art |
|---|---|---|
| S0 | Entfällt. F1 ist entschieden: keine zusätzlichen vorgelagerten Charakterisierungstests; das Folgeverhalten ist durch E2 = Option A festgelegt. | – |
| S1 | Konstanten (Unter- und Obergrenzen je Feld getrennt) und Erweiterung von `classifyActuatorPlannerParameters` gemäß E1 und E2 = Option A (kein neuer Zustand); Konsistenz-`static_assert`; Einheitentests je Feld an den Grenzen (Grenze, Grenze ∓ 1, 0, Obergrenze) | Implementierung |
| S2 | Negativ- und Konsistenztests je Pfad P1–P11 des Befundberichts, einschließlich der bisher fehlenden Prüfung des Run-Checkpoint-Decoders (P8); Kompatibilitätsnachweise gemäß E2 = Option A (Maßstab: bestehende Integritäts-, Fallback- und Recoveryverträge; gespeicherter Satz außerhalb der Grenzen: Konfiguration, Fresh-Start, aktiver Run, `planner set`/`clear`) | Tests |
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

- **R1** Gespeicherte Daten außerhalb der Grenzen (hypothetisch, kein Repository-Beleg): durch E2 = Option A entschieden; eine fehlende Wiederherstellbarkeit unzulässiger Altbestände ist als mögliche Folge akzeptiert, ohne Legacy-Klassifikation und ohne Migration.
- **R1a** Fail-open im Planner-Tick bei einem neuen Enumerationswert: entfällt, da dieses Risiko nur Option B betraf (nicht gewählt, kein neuer Zustand).
- **R6** V2/OE2 wird fälschlich als durch diesen Plan erledigt gelesen: ausgeschlossen, V2 bleibt ein offener separater Befund (§1).
- **R2** Zu enge Grenzen machen bestehende Trial-Sätze und Testfixtures ungültig: Wirkung auf die #32-Vorbereitung wird in S4 benannt; die Grenzen
  sind Ownerentscheid, nicht Agentenentscheid.
- **R3** Grenzen als Freigabe missverstanden: sie sind eine Untergrenze der Konfiguration, **keine** Aktor- oder Sicherheitsfreigabe; `G-P1`, `G-P2`,
  `G-T`, `G-C1`, `G-C2` und `ACTUATOR_RELEASE=NO` bleiben unberührt.
- **R4** Zahlen aus Plausibilität statt Ownerbegründung: ausgeschlossen (E1).
- **R5** Widerspruch zwischen Ownerzahlen und bestehenden Relationen (z. B. Kappe, Fenster): wird dem Owner vorgelegt (§3.2).
- **Grenzen:** Safety-Beurteilung, Sicherheitsbegründung der Zahlen und jede Hardware- oder Messbewertung liegen bei einer qualifizierten
  erwachsenen Fachperson. OTA nicht Release 1.

## 8. Entscheide und offene Punkte (Stand Abschluss PR #225, Owner 2026-12-08)

| Nr. | Gegenstand | Stand |
|---|---|---|
| D0 | Plan Rev. 2 auf `aa1197e412ac6659e07156a5d34e98813b88de4f` | **Akzeptiert als Planungsgrundlage.** Keine Umsetzungsfreigabe. |
| E1 (= OE1) | Grenzwerte und Sicherheitsbegründung | **Offen** (Owner, fachlich qualifiziert); keine Werte ergänzt oder freigegeben. |
| E2 | Vertragsfragen Q1–Q3 | **Entschieden: Option A** (§4.1). |
| F1 | Zusätzliche Charakterisierungstests | **Entschieden: keine** zusätzlichen vorgelagerten Tests; reguläre Tests des Folge-PRs bleiben; keine Vorwegnahme eines V2-Anwendungstests. |
| F2 | Branch-/PR-Ablauf | **Entschieden:** PR #225 schließt mit den Schnitten 1 und 2 und diesem vorbereiteten Plan dokumentarisch ab. Schnitt 3 wird erst in einem separaten PR auf kanonischem `main` nach Merge von #225 und Erfüllung der offenen Voraussetzungen (E1/OE1, Umsetzungsfreigabe) weitergeführt; ein gestapelter PR bräuchte ausdrückliche Freigabe. #35 bleibt offen. |
| OE2/V2 | Integrierte Vertragsbewertung des Request-Watchdogs | **Offen**, separater Befund (§1). |
| Impulsgrenze | `pulseAccumulatorCapMillis` (§3.1) | **Offen**, abgegrenzter Vertragsbefund. |

`IMPLEMENTATION_GO=NOT_REQUESTED`, `ACTUATOR_RELEASE=NO` und alle offenen Hardwaregates (`G-P1`, `G-P2`, `G-T`, `G-C1`, `G-C2`) bleiben unverändert.

## Anlage A – Entscheidungsgrundlage für E1/OE1 (Stand 2026-12-08, nicht normativ)

Zweck: Dem Owner und einer qualifizierten erwachsenen Fachperson die fehlenden Eingaben für E1 kompakt benennen. Die Anlage ändert §1–§8 nicht, enthält
**keine Zahl, keinen Vorschlag und keine Freigabe** und verweist nur auf bestehende Dokumente (keine neue Auditkampagne, kein neues Parameterdokument).
Zahlen, Richtung der Grenzen und Sicherheitsbegründung liefert ausschließlich die Fachperson beziehungsweise der Owner.

### A.1 Je Feld: Anker, vorhandene Nachweise, fehlende Nachweise, offene Zuordnung

Abkürzungen: AT = `ACTUATOR_TIMING.md`, SS = `SETTINGS_AND_STORAGE.md`, TC = `TEMPERATURE_CONTROL.md`, SR = `SPECIFICATION_REVIEW.md`,
AC = `ACCEPTANCE_TESTS.md`, OP = `OPEN_POINTS.md`, GP1 = `audits/R1_C1_GP1_DECISION_BASIS.md`. „Struktur“ meint `classifyActuatorPlannerParameters`.

| Feld | Anker der Anforderung | Vorhandene Nachweise (digital) | Fehlende Nachweise | Offene Zuordnung (Owner) |
|---|---|---|---|---|
| `polarityDeadTimeMillis` | AT „Richtungswechsel“ („firmwarefeste Mindesttotzeit … niemals unterschritten“); SS „Firmwarefeste Grenzen“; TC; SR („nur verschärft“) | Struktur: `> 0` (`test_i2b_invalid_parameters_reject_immediately`); Durchsetzung gegen den **konfigurierten** Wert im Planner (Arming, `test_next_pulse_blocked_before_and_allowed_at_and_after_minimum_off_end`) | Zahl der Untergrenze und ihre Begründung; reale Totzeit-/Mindestauszeit-Messung (`HW-33-04` `NOT_RUN`); OP „Richtungswechselhysterese und Totzeit validieren“ offen | keine; Untergrenze ist verbindlich |
| `minimumOnMillis`, `minimumOffMillis` | AT „Mindest-Ein- und Mindest-Auszeit“ („innerhalb firmwarefester Grenzen“) | Struktur: `> 0`, Mindest-Ein ≤ Schaltfenster, Kappe ≥ Mindest-Ein; Planner-Durchsetzung (Tests wie oben, `test_late_first_tick_matrix_never_undercuts_minimum_on`) | Zahlen; `HW-33-04` `NOT_RUN`; OP „Mindest-Ein- und Mindest-Auszeit festlegen“ offen | **Richtung** der Grenze (Untergrenze, Obergrenze oder beide): die SSOT nennt nur „firmwarefeste Grenzen“ |
| `switchingWindowMillis` | AT „Gemeinsames zeitproportionales Schaltfenster“ (freigegebener Bereich; kein hochfrequentes Peltier-PWM) | Struktur: `> 0`, Relationen, Obergrenze nur die Arithmetikschranke 2^53 | Zahlen für Unter- **und** Obergrenze; OP „Schaltfenster und Verhalten kleiner Impulse festlegen“ offen; Beispiele in GP1 und R1-Plan sind ausdrücklich keine Werte | keine zur Existenz; Aufnahme in die Inventur ist in §3.1 vermerkt |
| `outerFanPostRunMillis` | AT „Betrieb und Nachlauf“ (zwingend; „innerhalb firmwarefester Mindest- und Maximalgrenzen“; Abfuhr vorhandener Wärme) | Struktur: `> 0`; Planner-Verhalten (`test_outer_fan_postrun_starts_for_every_physical_deactivation_trigger`, `test_repulse_during_outer_fan_postrun_holds_fan_without_restart`, `test_force_stop_creates_and_honors_inner_fan_deadline` für die Fristlogik beider Lüfter); `HW-32-05` `PASS` belegt nur AUS→EIN→AUS des realen Außenlüfters | Zahlen für Mindest- und Maximalgrenze samt thermischer Begründung der Restwärmeabfuhr; Nachlauf auf realer Hardware (`HW-32-03` `NOT_RUN`; OP „Nachlaufverhalten auf realer Hardware prüfen“ offen) | keine; Unter- und Obergrenze sind verbindlich |
| `innerFanPostRunMillis` | AT „Innenlüfter und Nachlauf“ („konfigurierbar“; „zulässiger Einstellbereich“ PIN-geschützt, `TBD_COMMISSIONING`); `SAFETY_AND_FAULTS.md` (Innenlüfter je Ursache weiterlaufen, nachlaufen oder aus; Matrix Phase 8B/8C) | Struktur: `0` (kein Nachlauf) ist zulässig; Fristlogik wie oben | Zahlen, falls eine Grenze besteht; fehlerursachenabhängiges Verhalten (Matrix Phase 8B/8C) nicht entschieden | **Ob** der „zulässige Einstellbereich“ eine firmwarefeste Grenze im Sinn von V1 ist und welche Richtung (Obergrenze; Zulässigkeit von `0`) er hat; die SSOT nennt ihn, beziffert ihn aber nicht und nennt ihn nicht „firmwarefest“. GP1 (K3) verlangt `> 0` nur für die Beobachtbarkeit des C1-Laufs, nicht als Grenze |
| `pulseAccumulatorCapMillis` (nicht im Umfang, abgegrenzter Befund) | AT „Impulsakkumulator“ („feste Obergrenze, darf nicht unbegrenzt wachsen“); AT „Noch offen“ („konkrete Impulsakkumulatorgrenze“) | Struktur: Kappe ≥ Mindest-Ein (`test_i2b_…`); Deckelung im Planner (`creditAccumulator`); Verwerfen bei Fehler und Stop (`SAFETY_AND_FAULTS.md`); Verhalten bei gesperrtem Mindestimpuls (`test_accumulated_minimum_pulse_blocked_at_arming_gate_is_deferred_not_replayed`) | Zahl; Antwort auf die Zuordnungsfrage | siehe A.2 |

### A.2 Offene Zuordnung der Impulsgrenze (Vertragsfrage, keine Empfehlung)

Der Wortlaut „Der Akkumulator besitzt eine feste Obergrenze“ (AT) lässt mindestens drei Lesarten zu, die verschiedene Verträge ergeben:

| Lesart | Folge für Vertrag und Umfang |
|---|---|
| L1 | Die Kappe ist selbst eine firmware**feste** Konstante; der Parameter `pulseAccumulatorCapMillis` wäre dann nicht Serviceeinstellung. Das änderte den Parameter- und Persistenzvertrag (Planner-Satz, Schema) und liegt außerhalb von Schnitt 3 und E2 = Option A. |
| L2 | Die Kappe bleibt Serviceparameter, besitzt aber eine firmwarefeste Obergrenze (und gegebenenfalls Untergrenze) wie die anderen Felder; sie käme in die Tabelle §3.1. |
| L3 | „fest“ meint nur „begrenzt“ im Sinn von „nicht unbegrenzt wachsend“; die vorhandene Relation Kappe ≥ Mindest-Ein und die Kappe selbst genügen, eine firmwarefeste Grenze im Sinn von V1 entsteht nicht. |

Zuständigkeit: Vertrag #35, Safety-Anteil #36, Entscheid Owner (§3.1). Die Zahl ist in jeder Lesart nur durch die Fachperson festzulegen.

### A.3 Was E1 konkret braucht (Eingabeformat, ohne Werte)

Je Feld aus A.1, getrennt nach Untergrenze und Obergrenze: (1) ob die Grenze besteht (verbindlich oder Ownerfrage laut A.1); (2) der Wert in Millisekunden;
(3) die Sicherheits- beziehungsweise Betriebsbegründung; (4) die beurteilende Fachperson und das Datum; (5) Verträglichkeit mit den bestehenden Relationen
(Mindest-Ein ≤ Schaltfenster, Kappe ≥ Mindest-Ein, 2^53), sonst Rückgabe an den Owner (§3.2). Zusätzlich: Entscheid zu A.2 und zur Frage des Innenlüfter-Nachlaufs.

### A.4 Übergreifend fehlend

- Messgestützte Parameterrevision (#34, Klasse C3) und Hardwarenachweise (`HW-33-04`, `HW-32-03`, `HW-R1-C1` `NOT_RUN`); `G-P1`, `G-P2`, `G-T`, `G-C1`, `G-C2` `NOT_GRANTED`.
- Sicherheitsbeurteilung und Festlegung der Zahlen: qualifizierte erwachsene Fachperson (nicht Agent).
- Bis E1 und einer ausdrücklichen Umsetzungsfreigabe bleibt Schnitt 3 ungestartet; `IMPLEMENTATION_GO=NOT_REQUESTED`.
