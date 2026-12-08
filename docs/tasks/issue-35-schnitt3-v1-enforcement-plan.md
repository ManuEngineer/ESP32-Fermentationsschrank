# Issue #35 – Schnitt 3: Erzwingung der firmwarefesten Zeitgrenzen (V1) – Plan, Revision 1 (Vorbereitung)

Status: **Planentwurf zur Review und Ownerfreigabe der exakten Plan-SHA. Keine Implementierung.**
Auftrag: Owner-Anweisung 2026-12-08 „GO für die Vorbereitung von Schnitt 3“ nach Independent Review und Fix Verification von Schnitt 1 und 2
(PR #225). Übergeordneter Plan: `docs/tasks/issue-35-dependency-resolution-plan.md` Rev. 3 (freigegebene SHA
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
- Kein Softwaredelta zu V2 (Request-Watchdog): B2(3) ist an OE2 gebunden und steht nicht an. Der Watchdog erhält hier keine Grenze.
- Keine Änderung der Prioritätsordnung des Planners, des Interlocks, der Thermalschutzgrenzen oder der PI-Parameter.
- Kein produktiver Producer für PI-, Sensorqualitäts- und Thermalwerte (A3, #106), keine Aktorfreigabe, kein Flash, keine Gerätearbeit,
  keine Änderung am G-P1-Stand.
- Kein neues Persistenzformat, keine Schema-Migration, solange der Owner sie nicht ausdrücklich wählt (Entscheidung E2).

## 2. Verifizierte Ausgangslage

Quellen: Befundbericht `docs/audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md` (B1-F1 bis B1-F4), Code-Stand `lib/`, `main/`, `test/` identisch mit `main`
`964d3d3`.

- **SSOT-Anforderung:** `TEMPERATURE_CONTROL.md` („firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten werden“, Z. 155),
  `ACTUATOR_TIMING.md` (Mindesttotzeit Z. 165, Nachlauf innerhalb firmwarefester Mindest- und Maximalgrenzen Z. 240, Mindest-Ein/-Aus innerhalb
  firmwarefester Grenzen Z. 330), `SETTINGS_AND_STORAGE.md` (Z. 223, 231), `SPECIFICATION_REVIEW.md` (Z. 128: „nur verschärft“).
- **Code:** `classifyActuatorPlannerParameters` (`actuator_plan_types.hpp:157`) prüft ausschließlich Relationen und die Obergrenze 2^53 des
  Schaltfensters; es gibt keine Konstante für Mindesttotzeit, Mindest-Ein/-Aus oder Nachlauf-Min/-Max.
- **Genau ein Gültigkeitsstellvertreter:** Alle validierenden Pfade P1 und P3–P11 des Befundberichts (§2.1) führen über diese Funktion; P2 hat
  keine eigene Prüfung (Syntaxfehler erreichen den Writer nicht, `planner clear` ist ein gültiges Entfernen), P12 (Konstruktor) prüft erst beim
  Verbrauch. Der
  Thermalschutz zeigt das Vorbild im Repo: firmwarefeste Konstanten `kThermalSafetyMin…/Max…` in `thermal_safety_supervisor.hpp` mit Tests.
- **Persistierte Sätze:** Der Planner-Satz liegt in `ServiceConfiguration` (Konfigurationsdokument) und als Snapshot im aktiven Run-Checkpoint
  (Schema ≥ 6). `planner set` bleibt über Neustarts bestehen (G-P1-Entscheidungsgrundlage, „Lebensdauer der Werte“). Auf dem Gerät des Owners können daher
  Trial-Sätze (`PROPOSAL_NOT_APPROVED`) gespeichert sein; Produktionsimages tragen keinen Satz (Unconfigured).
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

### 3.1 Betroffene Felder (Zahlen: OE1, offen)

Der Owner legt je Zeile fest, ob eine Grenze besteht, welche Art sie hat und die Zahl samt Sicherheitsbegründung. Eine leere Zelle bedeutet:
keine Grenze **bis der Owner entscheidet**; der Agent füllt sie nicht.

| Feld (`ActuatorPlannerParameters`) | SSOT-Anknüpfung | Grenzart laut SSOT | Wert und Begründung |
|---|---|---|---|
| `polarityDeadTimeMillis` | Mindesttotzeit | Untergrenze, „durch keine Einstellung unterschritten“ | OE1 |
| `minimumOnMillis` | Mindest-Einschaltzeit | firmwarefeste Grenzen | OE1 |
| `minimumOffMillis` | Mindest-Auszeit | firmwarefeste Grenzen | OE1 |
| `outerFanPostRunMillis` | Nachlauf Außenlüfter | Mindest- **und** Maximalgrenze | OE1 |
| `innerFanPostRunMillis` | Nachlauf Innenlüfter | „konfigurierbar“, 0 = kein Nachlauf zulässig; ob und welche Grenze: Ownerentscheid | OE1 |
| übrige Felder (Fenster, Impulskappe, Gegenrichtung, Watchdog) | nicht Teil der V1-Anforderung | unverändert (nur Relationen) | keine Änderung |

Die SSOT-Formulierung „nur verschärft“ bedeutet: Konfiguration darf nur innerhalb der Grenzen liegen, nie darunter. Daraus folgt keine
zusätzliche Relation; sie ist die Untergrenze selbst.

### 3.2 Konstruktionsprinzip (KISS, Repository-first)

- Die Grenzen stehen als `inline constexpr`-Konstanten neben `classifyActuatorPlannerParameters` (Muster des Thermalschutzes); `classify`
  bleibt der **einzige** Gültigkeitsstellvertreter, es entsteht keine zweite Prüfung und keine zweite Parameterquelle.
- Konsistenz der Grenzen mit den bestehenden Relationen (z. B. Mindest-Ein ≤ Fenster, Kappe ≥ Mindest-Ein, 2^53) wird per `static_assert`
  beziehungsweise Test belegt; ein Widerspruch zwischen Owner-Zahlen und bestehenden Relationen wird dem Owner vorgelegt, nicht still aufgelöst.
- Keine Zahl erscheint in Konsolenhilfe, Dokumenten oder Tests ohne Bezug auf die Ownerangabe; `TBD_COMMISSIONING` ist nie ein Laufzeitwert.

## 4. Entscheidungen des Owners (vor der Umsetzung)

| Nr. | Entscheidung | Inhalt |
|---|---|---|
| E1 (= OE1) | Grenzwerte | Zahlen und Sicherheitsbegründung je Zeile aus §3.1, einschließlich der Frage zum Innenlüfter-Nachlauf. Ohne E1 keine Umsetzung. |
| E2 | Verhalten bereits gespeicherter Sätze | siehe §4.1 (entscheidbar auf Grundlage des Code-Lesens; S0 ist optional) |

### 4.1 E2 – bereits gespeicherte, unterhalb der neuen Grenzen liegende Sätze

Der Plan legt die Optionen sachlich vor; **empfohlen** wird B, die Entscheidung bleibt beim Owner (Plan R1 des übergeordneten Plans:
„Kompatibilität fail-closed, Migrationsentscheid beim Owner“).

| Option | Verhalten | Folge (Stand Code-Lesen) |
|---|---|---|
| A | `classify` wird überall strikt; Decoder (P4, P8) lehnen Sätze unter den Grenzen ab | Ein gespeicherter Trial-Satz würde beim Laden als `InvalidWireValue` behandelt; nach Code-Lesen (§2) gilt dann **die gesamte Konfiguration** (nicht nur der Planner-Satz) als `ConfigurationIntegrityFailure`, sofern auch der Fallback-Zweig den Satz trägt. Aktive Run-Checkpoints mit solchem Snapshot würden nicht wiederhergestellt. Per Test nicht belegt (S0 optional). |
| B | `classify` unterscheidet zusätzlich „strukturell gültig, aber unter den firmwarefesten Grenzen“ (ein zusätzlicher Wert der bestehenden Enumeration). Die strengen Pfade (P1, P5, P9, P10, P11) bleiben automatisch streng, weil sie `!= Valid` prüfen; **mit einer Ausnahme**: der Planner-Tick (P10, `actuator_planner.cpp:1094–1105`) prüft einzeln `== Unconfigured` und `== Invalid` und liefe bei einem neuen Enumerationswert **ohne Ablehnung weiter** (fail-open). P10 muss den neuen Wert daher ausdrücklich auf `InvalidConfiguration` abbilden (einzige Vergleichsstelle dieser Art im Repo, Suche `ActuatorPlannerParametersValidation::` in `lib/`, `main/`); S1/S2 enthalten dafür einen eigenen Test. Der All-Null-Test (`Unconfigured`) bleibt **vor** jeder Grenzprüfung, damit der Produkt-Default nicht zu „unter den Grenzen“ kippt. Geändert werden die **speichertreuen** Pfade (akzeptieren strukturell gültige Sätze): Serialisierung und Dekodierung (P3, P4, P6–P8): Die Konfigurationsserialisierung schreibt bei jeder anderen Änderung den gesamten `ServiceConfiguration`-Satz neu und würde sonst **jede unabhängige Konfigurationsänderung** blockieren, und der Run-Snapshot-Vertrag (P7) wird vom Checkpoint-Decoder (P8) mit aufgerufen | Der Satz wird geladen, aber nie verbraucht: Planner `InvalidConfiguration`, Startbereitschaft verweigert, Fresh-Start-Provenienz `InvalidSource`. Der Owner kann den Satz per `planner set` korrigieren oder per `planner clear` entfernen. Kein Schema- und kein Wireformat-Eingriff. Ein aktiver Run mit solchem Snapshot bindet den Planner nicht (`beginRun` scheitert, Planner bleibt Unconfigured, Aktoren aus). |
| C | Schemaversion erhöhen und gespeicherte Planner-Sätze bei der Migration verwerfen | Eindeutiges Ergebnis, aber Schema-/Migrationsarbeit, die nur bei bestätigter Feldverbreitung gerechtfertigt wäre. Nicht empfohlen ohne belegten Bedarf. |

Begründung der Empfehlung B: fail-closed ohne Seiteneffekt auf die übrige Konfiguration, keine Migration, kleinste Änderung. Die Empfehlung stützt
sich auf das Code-Lesen aus §2; ein Test für den Boot-Fall liegt nicht vor. Der Owner kann B oder eine andere Option unabhängig davon wählen.

## 5. Umsetzungsschnitte (nach Freigabe der Plan-SHA und E1/E2)

Eigener Branch und eigener Draft-PR auf kanonischem `main`; Folge-PRs gestapelt nur mit ausdrücklicher Ownerfreigabe (Voraussetzung: PR #225 gemergt,
siehe §8). Nach jedem Schnitt hält der Agent nur an, wenn die Freigabe es verlangt.

| Schnitt | Inhalt | Art |
|---|---|---|
| S0 | **Optional:** Bestätigung des Folgeverhaltens (Boot, Konfigurationsgraph, Checkpoint-Restore) bei einem strukturell gültigen, aber künftig unzulässigen Satz durch einen Charakterisierungstest; **nur mit ausdrücklicher Freigabe von Charakterisierungstests** (Plan §5 Schnitt 2). Ohne Freigabe bleibt es beim Code-Lesen aus §2; E2 hängt nicht daran. | Befund |
| S1 | Konstanten und Erweiterung von `classifyActuatorPlannerParameters` gemäß E1/E2; Konsistenz-`static_assert`; Einheitentests je Feld an den Grenzen (Grenze, Grenze ∓ 1, 0, Obergrenze) | Implementierung |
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

- **R1** Gespeicherte Trial-Sätze unter den Grenzen: durch E2 abgedeckt; Option A würde nach Code-Lesen die gesamte Konfiguration betreffen und wird ohne Testbestätigung (S0) nicht umgesetzt.
- **R1a** Fail-open im Planner-Tick bei einem neuen Enumerationswert (Option B): durch die ausdrückliche Abbildung in P10 und einen eigenen Test abgedeckt (§4.1).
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
| E2 | Verhalten gespeicherter Sätze (A/B/C) | Owner |
| F1 | Optional: Freigabe von Charakterisierungstests für S0 (und, getrennt davon, für den Anwendungstest des V2-Watchdogs aus dem Befundbericht) | Owner |
| F2 | Branch-/PR-Ablauf: Diese Plan-Datei liegt vorbereitend auf dem Branch von PR #225. Die Umsetzung erfolgt in einem eigenen PR auf `main` **nach** dem Merge von PR #225 (der Befundbericht ist Eingangsdokument); ein gestapelter PR bräuchte ausdrückliche Freigabe. | Owner |

Nach dem Plan-Commit werden Planpfad, exakte Plan-SHA und diese offenen Entscheidungen im Draft-PR ausgewiesen; danach hält der Agent an.
