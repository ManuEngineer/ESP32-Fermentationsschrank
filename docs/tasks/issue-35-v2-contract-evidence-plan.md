# Issue #35 – V2: Plan des digitalen Vertragsnachweises zum Request-Watchdog (OE2) und Integrationsgrenze PR #226 – Plan, Revision 2

Status: **Rev. 2 vom Owner freigegeben für S0, S1, S2 und S4 (Plan-SHA `d3fde64f5ee918b4ee752c7ae2dd80c60e3ac78c`, `PLAN_FIX_VERIFICATION=PASS`, `OPEN_PLAN_BLOCKERS=0`). Umgesetzt: S0, S1, S2, S4 (Ergebnisse: Befundbericht Abschnitt 8). S3 und G2 bleiben gesondert freigabepflichtig; kein Produktcode geändert.**
Auftrag: „PR #226 – V2-Plan Rev. 1: Korrekturdelta“ (Review-HEAD `16ecde45411e0dfc5d09d1b6f3219b0ea5bb2198`, `PLAN_REVIEW=CHANGES_REQUIRED`,
`OPEN_PLAN_BLOCKERS=2`) und Nachtrag „Kritischer Pfad“. Revision 2 arbeitet beide in der Plandatei selbst ein; sie ist noch **nicht** re-reviewt. Der V1-Plan
(`docs/tasks/issue-35-schnitt3-v1-enforcement-plan.md`, Rev. 2 mit Anlage A) bleibt Referenz und wird weder neu geschrieben noch werden seine Entscheidungen geöffnet.
Der freigegebene Abhängigkeitsplan Rev. 3 (`2f71b6f705cc74f7894e7f36a9b093f8c059fc59`, §4/§5) bleibt die Struktur der Folgearbeit; dieser Plan ersetzt sie nicht.

```text
PLAN_ONLY=NO (S0/S1/S2/S4 umgesetzt)   IMPLEMENTATION_GO=NOT_REQUESTED (S3/G2, V1)
MACHINE_PARAMETER_VALUES_PROPOSED=NONE   OE1_VALUES=NOT_PROVIDED
V1_E1=OPEN   V1_E2=OPTION_A (entschieden)   V1_F1=NO_ADDITIONAL_PREPOSITIONED_TESTS (entschieden)
OE2_V2=BEFUND_KONKRETISIERT (Anlass für diesen Plan)   DV3=FACHLICH_OFFEN
PLAN_APPROVAL=GRANTED_FOR_S0_S1_S2_S4 (S3, G2 gesondert; keine C1-Freigabe)
ACTUATOR_RELEASE=NO                  C1=NOT_RUN   C2=BLOCKED
G-P1/G-P2/G-T/G-C1/G-C2=NOT_GRANTED
```

Dieser Plan enthält **keine Zahl**, keine Betriebs- oder Schutzwerte, keine Änderung der Schutzfunktion und keine Geräteaktion. Alle geplanten Nachweise sind digital und isoliert
(Host, keine realen Aktoren). Es entsteht keine neue Auditdatei; Ergebnisse werden in bestehende Dokumente eingearbeitet (§7).

## 1. Ziel und Nicht-Ziele

**Ziel:** Den digitalen **Erfüllungsnachweis** des Request-Watchdogs (V2) gegen die bestehenden Verträge abgrenzen und planen: #23/#24 (`ACTUATOR_TIMING.md`, „Aktualisierungs-Watchdog fuer
Regelanforderungen“, „Issue #24 Release-1-Grenze“), FaultCode-/Clear-/Diagnose-Matrix (`SAFETY_AND_FAULTS.md`), Software-Watchdogs (`SYSTEM_SAFETY_AND_RECOVERY.md`) und Akzeptanzmatrix
(`ACCEPTANCE_TESTS.md`). Geplant werden nur **tatsächlich fehlende** Nachweise und gegebenenfalls ein **gesondert freigegebenes, begründetes minimales** Delta.

**Nicht-Ziele:** keine neue Schutzarchitektur, keine zweite Fehlerwahrheit, keine Änderung von Gate, Planner-Priorität, Interlock, Lifecycle oder Resetvertrag; keine Zahlen, keine Vertragslockerung
(W1–W5 bleiben verbindlich, W6 betrifft nur Zeiten und Zählergrenzen); keine erneute grundsätzliche Untersuchung von Abschnitt 7 des Befundberichts; keine Wiederholung ausgeführter Tests;
keine Implementierung, Tests oder Gerätearbeit in diesem Auftrag; V1 (Schnitt 3) bleibt unberührt.

## 2. Ausgangsbasis und Fallunterscheidung

Quelle: `docs/audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md`, Abschnitt 7 und B2-F1 bis B2-F5 (nicht neu untersucht). Für die Nachweise werden **vier verschiedene Fälle** geführt; ein Fall ersetzt nie den Nachweis eines anderen.

| Fall | Beschreibung | Code-Anker (Vorbefund, in S1 zu bestätigen) | Vertrag / Clear-Regel |
|---|---|---|---|
| **F1** Publikationsausfall / Sensorfehler | Im Tick liegt keine frische Publikation vor beziehungsweise die Sensorevidenz ist ungültig; das Gate ist nicht `Allowed` | `tickControlChain()` (`sensorEvidenceValidated = freshPublication`); Interlock liefert `Unresolved`; Planner I-3 → `rejectToIdle`, Grund `SafetyGateUnresolved`; **kein** Latch | `SafetySensorUnavailable`: Clear durch frische gültige Sensor-/Auswahlevidenz, „kein Sensor-Latch“ (`SAFETY_AND_FAULTS.md`). **Sticky wird für F1 nicht vorausgesetzt** |
| **F2** Ankunftsablehnung | Eine neue Auswertung kommt zu alt (`StaleOnArrivalWatchdog`) oder mit abweichendem Kontext an und wird in Phase A abgewiesen | `actuator_planner.cpp` Phase A (Ankunftsprüfung): Admission-Ergebnis, Feedback `Rejected`, laufende Basis wird **nicht** zurückgesetzt; **setzt allein keinen Latch** | #23-Vertrag (zwei Zeitbasen, Befundbericht B2-F1) |
| **F3** Laufender Watchdog-Trip | Phase B, I-5: Die laufende Basis ist abgelaufen, das Gate ist `Allowed` | `runningWatchdogTripped` → `latchedWatchdogFault`, Grund `StaleRequestWatchdog`, `rejectToIdle` | `ACTUATOR_TIMING.md`, Watchdog-Abschnitt (W1) |
| **F4** Bestehender Latch | Nach F3 bleibt der Latch im Planner-Zustand und in `watchdogFaultActive` sichtbar; der Planner-Grund I-4 `RequestWatchdogFaultLatched` erscheint nur, wenn I-3 (Gate) nicht vorher greift | Interlock beobachtet `ActuatorRequestWatchdog` und schließt das Gate | Clear „nur expliziter #23-Reset mit frischer Evidenz und aktivem Latch“, „Ack/Request löschen nicht; Reboot verliert nur den RAM-Latch“ (W2) |

Ein laufender Watchdog-Trip (F3) wird **nicht** aus einer Ankunftsablehnung (F2) abgeleitet: F2 allein lässt die Basis unverändert; ein Trip entsteht erst, wenn zusätzlich bei offenem Gate die laufende Basis abgelaufen ist.

Beobachtungen aus Suche (in S1 zu belegen, kein Nachweis): (a) `ActuationInterlock::resetRequestWatchdog` und `ActuatorPlanner::applyExternalWatchdogFaultReset` haben in `lib/` und `main/` keinen produktiven Aufrufer; ein
Composition-Guard in `test_r1_trial_profile_and_commands` verbietet den Aufruf im R1-Trial-Harness. Der Vertrag sagt, der Reset *darf* nur über diesen Pfad erfolgen; ein produktiver Rücksetzpfad ist das bereits
offene B4-Thema (#35/#36, Abhängigkeitsplan §3). (b) Keine versionierte `sdkconfig.defaults*` setzt Task-Watchdog-Optionen; die lokal erzeugte `sdkconfig` ist nicht versioniert (Befundbericht Z11).

## 3. Trennung: Nachweislücke, festgestellte Vertragsabweichung, fachliche Beurteilung

Drei Ergebnisarten werden getrennt ausgewiesen; keine gilt als bestanden, solange ihr Nachweis fehlt.

| Ergebnisart | Wer bewertet | Inhalt |
|---|---|---|
| **Nachweislücke** | Builder (Nachweis), Reviewer | Das Verhalten ist aus Code oder Tests nicht belegt (zum Beispiel integrierte Auslösung F3) |
| **Festgestellte Vertragsabweichung** | **Builder und Reviewer** (technische Vertragsbewertung, keine vorgelagerte Ownerentscheidung) | Das belegte Verhalten widerspricht einem benannten Vertragssatz; die Schlussfolgerung wird mit Vertrags- und Codeankern begründet. Bestehende Anforderungen gelten unverändert; Auslegung ist keine Lockerung |
| **Fachliche Sicherheitsbeurteilung** | qualifizierte erwachsene Fachperson | Eignung der unabhängigen Überwachung, Sicherheitsangemessenheit des Peltier-Aus-Pfads und der Reaktionen, Erkennungsdauer, Innenlüfter-Fehlerstrategie |

Bereits belegte oder zu bewertende technische Punkte (Ergebnis in S2, nicht hier vorweggenommen; die Einordnungen sind Arbeitshypothesen):

| Nr. | Punkt | Anker | Behandlung |
|---|---|---|---|
| T1 | Interlock-`faultCode` (`SafetySensorUnavailable`, `ActuatorRequestWatchdog`) wird in `tickControlChain()` verworfen; übernommen wird nur `permission`. **Belegte Codeeigenschaft**, kein neuer Stoppauslöser | `fermentation_application.cpp:2908`; Vertragssätze „Fehler erzeugen und protokollieren“ (W1), „Aktive Ursachen bleiben in einer endlichen, festen FaultCode-Maske nachvollziehbar“, „Journal ist Future“ (`SAFETY_AND_FAULTS.md`) | Bewertung durch Builder/Reviewer: Lücke, Abweichung oder erfüllt |
| T2 | Matrix nennt für `SafetySensorUnavailable` und `ActuatorRequestWatchdog` die Disposition `BlockedImmediateStop`; `evaluate()` liefert für jeden Fehlercode `Unresolved`, der Gate-Status `ImmediateStop` entsteht dort nicht. Beide führen im Planner zu `rejectToIdle`; nur der Grund unterscheidet sich (`SafetyGateUnresolved` / `ExternalSafetyOverride`) | `actuation_interlock.cpp` (`evaluate`), `actuator_planner.cpp` I-3 | **neuer Prüfpunkt**, kein Befund; Abbildung der Disposition auf den Gate-Status ist technisch zu bewerten |
| T3 | W5: kein versionierter Task-Watchdog-Mechanismus; ob die ESP-IDF-Standardüberwachung des Effektivbuilds W5 ganz, teilweise oder nicht abdeckt, ist nicht erhoben | Befundbericht Z11, 7.3 | digitale Erhebung (P6); Eignung Fachperson |
| T4 | Fehlender produktiver Reset-Aufrufer | §2(a) | Beobachtung; **kein Erledigt- oder Konformitätsnachweis** aus dem isolierten Reset-Test; Resetvertrag und B4 unverändert |

## 4. Entscheidungen (reduziert)

| Nr. | Gegenstand | Stand |
|---|---|---|
| D0-V2 | Freigabe der exakten Plan-SHA `d3fde64f5ee918b4ee752c7ae2dd80c60e3ac78c` (Rev. 2) für S0, S1, S2 und S4; schließt die Zulassung der Charakterisierungs- und Vertragstests auf Anwendungsebene (B2-F4) ein | **erteilt (Owner), ausgeführt**; keine C1-Freigabe, keine Umsetzungsfreigabe für S3, G2 oder V1 |
| Delta-Freigabe | Jedes Softwaredelta (§6) benötigt eine eigene, begründete Freigabe; die Plan-SHA enthält keine | offen, nur bei Bedarf |
| DV3 | Sensorzyklus und Erkennungsdauer (B2-F3): **fachlich offen**; keine angenommenen Zahlen, keine Lockerung | offen |
| G2 | Aufnahme von V1 in #226 | nur bei erfüllten E1-Voraussetzungen und ausdrücklicher Scopefreigabe |

Entfallen als Ownerfragen (laut Owner-Zustimmung): Geltung von W1/W2/W5 (sie gelten); die technische Vertragsbewertung des Ist-Pfads (Builder/Reviewer, §3); die digitale Bestandsaufnahme W5 (P6, ohne vorgelagerte Entscheidung); die Wahl der Integrationsgrenze
(G1 ist der Basisumfang, §9).

**Unabhängig bearbeitbar von DV3:** P1–P7 und die technische Vertragsbewertung (S1, S2) verwenden Testeingaben der vorhandenen Fixtures (ausdrücklich keine Vorschläge). Blockiert durch DV3 sind nur die endgültige Ableitung und
Messrevision des Werts (Klasse C3, Eingabe von Ü8, nicht Voraussetzung früherer Stände), eine Aussage „der Zeitraum erkennt rechtzeitig“ und jede Abnahme der Erkennungsdauer.

## 5. Geplanter digitaler Nachweisumfang (nicht ausgeführt, kein PASS)

Ein zusammenhängendes Arbeitspaket (S1). Wiederverwendet werden: das Fixture `Chain` mit `VirtualTimeSource` und die vorhandenen Testzugriffe in `test_r1_control_chain_integration` (Ausgangsfall `test_sim_218_03_stale_evidence_locks_peltier`),
die Planner-/Interlock-Tests (`test_stale_on_arrival_watchdog_b_closes_episode_a_never_resurrects`, `test_watchdog_heartbeat_updates_only_for_new_valid_evaluations`, `test_watchdog_fault_is_sticky_until_explicit_reset`,
`test_watchdog_fault_survives_safe_boot_clear_until_explicit_reset`, `test_watchdog_reset_requires_fresh_evidence_and_is_ram_only`) und die vorhandene Diagnosebeobachtung. **Erwartungsquelle je Aussage:** (i) *Vertragssatz mit Quelle* → Assertion, ein
Fehlschlag ist ein Befund; (ii) *nicht spezifizierte Eigenschaft* → nur festgehalten (Beobachtung, keine PASS-Wertung). Ein grüner Lauf heißt bei (i) „Vertragssatz im integrierten Aufbau gezeigt“, bei (ii) „so beobachtet“. Geplante Tests sind **nicht
ausgeführt** und nirgends als PASS ausgewiesen.

| Nr. | Fall | Geplante Aussage und Erwartungsquelle | Stand heute | Machbarkeit (transparent) |
|---|---|---|---|---|
| P1 | F1 | (i) Peltier AUS, Gate nicht `Allowed`, Planner-Grund `SafetyGateUnresolved`, **kein** Latch; Wiederaufnahme nur über frische Evidenz (Clear-Regel von `SafetySensorUnavailable`), **ohne** Sticky-Forderung und ohne Nachholen des Akkumulators (`ACTUATOR_TIMING.md`: „nach längerer Sperrung neu berechnet“); (ii) Inhalt der Diagnosebeobachtung, Lüfterfristen, Integralzustand | nur „Peltier bleibt AUS“ belegt | gegeben (vorhandenes Fixture) |
| P2 | F2 | (i) abgewiesene Auswertung: Feedback `Rejected`, laufende Basis nicht zurückgesetzt, **kein** Latch durch die Abweisung allein; im integrierten Aufbau (ii) nur festgehalten | Planner-Ebene belegt | bedingt: Zeitvorlauf zwischen Publikation und Tick; Parameterwechselwirkung mit Thermalschutz-Probenalter und Sensorqualität in S1 zu klären |
| P3 | F3 | (i) bei offenem Gate, abgelaufener Basis und abgewiesener Auswertung: Latch, Grund `StaleRequestWatchdog`, Idle, Peltier AUS; (ii) Interlock-Code und `watchdogFaultActive` festgehalten | nur Planner-/Interlock-Ebene | **offen, zweistufig:** (1) *Im Fixture auslösbar?* Nur wenn eine Parameterkombination aus Watchdog-Testeingabe, Thermalschutz-Probenalter, `maximumIntegrationStepMillis` und Sensorqualität das Gate bei Ankunft offen hält; mit den **vorhandenen** Testzugriffen, sonst Restnachweis offen, keine neue Produktionsschnittstelle. (2) *Im Produktpfad erreichbar?* siehe Routentabelle unten; ein Test über eine im Produkt nicht erreichbare Route ist ein **Mechanismustest** und zählt **nicht** als Nachweis von W1 im integrierten Produkt |
| P4 | F4 | (i) neue Auswertungen und Ack löschen den Latch nicht; Reboot bleibt aktorfrei (Matrixzeile „Watchdog-Trip und erneuter Boot“); (ii) fehlender produktiver Rücksetzaufrufer als Beobachtung (T4) | Planner-/Interlock-Ebene belegt | abhängig von P3; sonst Planner-/Interlock-Nachweis als Teilstand ausgewiesen |
| P5 | T1, T2 | (i) Vertragskriterien prüfen, soweit eindeutig: Disposition und Gate je Fehlercode laut Matrix, „Ack löscht nicht“, Latch-Clear-Regel, FaultCode-Maske als nachvollziehbare Ursache; (ii) nur nicht spezifizierte Eigenschaften (Darstellung, Journal) als Beobachtung | Codeeigenschaft T1 belegt | gegeben (Lesen plus vorhandene Beobachtung) |
| P6 | T3 | Read-only: Effektivkonfiguration der Release-Profile (Task-Watchdog-Optionen), vollständige Suche nach Aufrufen, Tabelle der sechs W5-Objekte (Sensorerfassung, Regelaufgabe, Sicherheits-/Fehleraufgabe, Aktoranforderungs-Watchdog, Persistenzaufgabe, Hauptsystem/Task-Watchdog) mit „vorhanden / fehlt / nicht nachgewiesen“. Keine Aussage zum Zielverhalten (`NOT_RUN`) | nicht vorhanden | gegeben; **keine vorgelagerte Entscheidung nötig** |
| P7 | W1 | Inventar der W1-Teilschritte je Fall (siehe Tabelle), Abgleich mit `ACCEPTANCE_TESTS.md` (Zeilen zu „Watchdog: neue Request und Ack loeschen nicht“, „Mindestzeiten, Totzeit und Watchdog“, „Watchdog-Trip und erneuter Boot“, #24-Testgrenze). Neue `SIM-`-Zeilen erst nach ausgeführten Tests | offen | gegeben |

**Auslöserouten für F2/F3** (je Route in S1 aus dem Code zu belegen, ob sie im **Produktpfad** erreichbar ist; Vorbefund, kein Nachweis):

| Route | Mechanismus | Vorbefund zur Erreichbarkeit im Produktpfad |
|---|---|---|
| R-a Ankunftslatenz | Zeit zwischen Publikationszeitstempel (`control_sensor_evidence.cpp:44`) und Tick größer als der Watchdog-Zeitraum | In `main/app_main.cpp` (Hauptschleife) folgt `application.update()` unmittelbar auf `publishControlSensorEvidence()`; die Latenz liegt im Normalbetrieb nahe null. Der Fixture-Weg „Zeit zwischen Publikation und Tick einschieben“ bildet das Produkt nur ab, wenn die Schleife dazwischen tatsächlich blockieren kann (zu belegen) |
| R-b Kontextabweichung | `contextsMatch` schlägt bei Ankunft fehl (Phase A, `StaleOnArrivalContext`) | Auswertung und Tick im selben Anwendungstick; Erreichbarkeit im Produkt zu belegen |
| R-c Gate offen, aber kein Kandidat an den Planner | zum Beispiel nach `TimeInvalid` bei großer Schleifenlücke (`maximumIntegrationStepMillis`) | Phase A nimmt auch `NoValidRequest` an und setzt die Basis (Befundbericht Z6/Z10); die Route löst vermutlich **nicht** aus (zu bestätigen) |

Sind R-a bis R-c im Produkt nicht erreichbar, ist das ein **dokumentierter Befund zur Erreichbarkeit** (der Watchdog-Trip F3 entsteht im Produktpfad dann praktisch nicht; ausbleibende Anforderungen laufen über F1), keine Vertragswertung, und der Watchdog-Nachweis bleibt auf den Mechanismustest begrenzt.

**P7: W1-Teilschritte** (Zuordnung zu einem belegten Vertragstest oder konkreter Restnachweis; Vorbefund aus Code-Lesen, Zuordnung in S1):

| W1-Teilschritt | Code-Anker (Vorbefund) | Belegter Vertragstest | Restnachweis |
|---|---|---|---|
| Peltier sicher AUS | `rejectToIdle` → `setPhysicalDirection(Idle)` (gemeinsam für F1 und F3) | F1 integriert: `test_sim_218_03_…`; F3: keiner | F3 integriert (P3) |
| H-Brücke deaktivieren | Wirkung von Idle über Driver/Sink | Zuordnung offen (S1; vermutet `test_sim_218_01_…`) | Zuordnung, sonst F1/F3-Nachweis |
| Außenlüfter-Nachlauf | Fristlogik nach physischer Deaktivierung | Planner-Ebene: `test_outer_fan_postrun_starts_for_every_physical_deactivation_trigger` | F1/F3 integriert |
| Innenlüfter nach Fehlerstrategie | Strategie (Phase 8B/8C) nicht festgelegt | keiner möglich | keine prüfbare Erwartung; Fachperson |
| Akkumulator verwerfen | `clearPlanningState()` über `rejectToIdle` | Zuordnung offen (S1) | F1/F3 integriert |
| Integralanteil sperren | Feedback `Rejected` (`mergeFeedback`) und Regler (#22) | Zuordnung offen (S1) | F1/F3 integriert |
| Fehler erzeugen und protokollieren | T1, T2 | keiner | technische Vertragsbewertung (S2) |

## 6. Softwaredelta (nur gesondert freigegeben, begründet, minimal)

Ein Delta wird nur vorgelegt, wenn S1/S2 eine festgestellte Vertragsabweichung oder Nachweislücke begründen, die ohne Codeänderung nicht schließbar ist. Es braucht eine **eigene** Freigabe (§4).

| Variante | Inhalt | Bedingung und Grenze |
|---|---|---|
| M0 | Kein Codedelta; Ergebnis dokumentiert | **nur** bei nachgewiesener Erfüllung des abgegrenzten Umfangs (alle Fälle F1–F4 und die Vertragskriterien aus P5 belegt); eine nicht erreichbare Auslösung (P3) oder ein offener W1-Teilschritt ist **keine** nachgewiesene Erfüllung |
| M2 | Lesende Projektion des bereits berechneten Interlock-`faultCode` in die **vorhandene** Diagnosebeobachtung (Vorbild PR #224). Keine Änderung von Gate, Planner, Lifecycle, Präsentation, Latch oder Reset; keine zweite Fehlerwahrheit | schließt nur die Sichtbarkeit; **gilt nicht als vollständige Vertragserfüllung**, solange weitergehende Anforderungen (zum Beispiel W1-Sequenz in F3, Lifecycle-Wirkung) offen bleiben; ändert das Image (Hash, `G-T`, siehe §8) |
| M3 | Weitergabe in Lifecycle/Präsentation (`requireService`) | **außerhalb der aktuellen Umsetzungsfreigabe**: ändert die Schutzfunktion; gesonderter begründeter Entscheid mit Fachperson |
| M4 | Unabhängige Überwachung (Task-Watchdog, Reaktion bei blockierter Hauptschleife) | **außerhalb der aktuellen Umsetzungsfreigabe**: Schutzarchitektur und Hardwareverhalten; eigener Plan und fachlicher Nachweis |

## 7. Schnitte, Stopps und Dokumentation (S1–S4 nach Freigabe der Plan-SHA; S0 entkoppelt)

Gleicher Branch und PR #226; ein zusammenhängendes Arbeitspaket wird zur Review vorgelegt, nicht je Schnitt. Ein Stopp erfolgt **nur bei einem neuen materiellen Befund** (nicht schon dokumentiert in diesem Plan oder in Abschnitt 7 des Befundberichts) und bei
jeder Vertrags- oder Scope-Änderung; dann wird dem Owner vorgelegt und nichts eigenmächtig geändert. **Bekannte Befunde sind keine Stoppauslöser** (T1–T4, bekannte Machbarkeitsgrenze P3).

| Schnitt | Inhalt | Art |
|---|---|---|
| S0 | **Ü3-/#32-Pfad (Schnitt 4 des Abhängigkeitsplans), nicht Teil des V2-Nachweises:** kompakter Verweisblock in `docs/audits/R1_C1_GP1_DECISION_BASIS.md`, nur Verweise auf Vorhandenes, keine Werte. **Hängt nicht von V2-Ergebnissen ab**; vom Owner auf demselben PR #226 freigegeben und ausgeführt (§5a der Entscheidungsgrundlage) | Dokumentation |
| S1 | P1–P7 als zusammenhängendes Arbeitspaket; gezielte lokale Läufe der betroffenen Testgruppen; Ergebnis je Aussage getrennt nach (i) Assertion und (ii) Beobachtung | Tests |
| S2 | Technische Vertragsbewertung durch Builder/Reviewer im bestehenden Befundbericht (Ergebnisabschnitt): je Punkt Nachweislücke / festgestellte Vertragsabweichung / Verweis auf fachliche Beurteilung, begründet mit Vertrags- und Codeankern | Dokumentation |
| S3 | Nur bei gesondert freigegebenem Delta (§6); sonst entfällt | Implementierung |
| S4 | Dokumentation: Befundbericht, `ACTUATOR_TIMING.md` (integrierte Einordnung), `ACCEPTANCE_TESTS.md` (`SIM-`-Zeilen nur für ausgeführte Tests), `ROADMAP.md` | Dokumentation |

Nachweise: gezielte lokale Tests der geänderten Bereiche und ihrer direkten Konsumenten (voraussichtlich `test_r1_control_chain_integration`, `test_actuator_planner`, `test_actuation_interlock`; bei M2 auch die Konsumenten der Beobachtung) und der Builder-Self-Check nach
`docs/AGENT_WORKFLOW.md`. Sobald Tests oder Code Teil des PR sind, ist der Diff nicht mehr Markdown-only; ein späterer Pre-Ready-Lauf ist dann der vollständige Lauf und erfolgt nur auf ausdrückliche Owneranweisung nach Independent Review mit `OPEN_BLOCKERS=0`.

## 8. Kritischer Pfad (kompakt)

Der Abhängigkeitsplan Rev. 3 (§4/§5) bleibt unverändert: **Ü3** (G-P1-Stand, Schnitt 4) setzt nur Ü1 voraus, **Ü4** (externe C1-Evidenz, #32) setzt Ü3 voraus; **Ü5** (V1, V2 bei Befund) setzt Ü2 voraus und ist Vorgänger von **Ü6**
(für V1), **nicht** von Ü3/Ü4. Ü6 setzt Ü4 und Ü5 (für V1) voraus, Ü8 konsumiert die Evidenz aus Ü7. Fehlende finale Messdaten aus #34 bleiben Eingabe von Ü8, keine Voraussetzung der früheren dokumentarischen Vorbereitung. Dieser Plan führt
keine neue pauschale Abhängigkeit ein und leitet **aus der Abwesenheit einer Abhängigkeit keine Freigabe ab**.

**Prüfung, ob ein konkreter offener V1/V2-Befund Ü3 oder Ü4 tatsächlich blockiert:** Nein, unter drei Bedingungen und mit folgenden Ankern.

| Befund | Anforderung | Wirkung auf Ü3/Ü4 |
|---|---|---|
| V1: firmwarefeste Zeitgrenzen nicht erzwungen | SSOT: „firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten werden“ (`ACTUATOR_TIMING.md`, `SETTINGS_AND_STORAGE.md`); Abhängigkeitsplan §4: „gilt für den bestromten Betrieb … Ü6 setzt Ü5 für V1 voraus“ | blockiert Ü6, nicht Ü3/Ü4: C1 läuft bei **physisch stromlosem** Leistungspfad (K8), die G-P1-Werte gelten nur für das gebundene Trial-Image und C1 (Geltungsabschnitt der Entscheidungsgrundlage) |
| V2: Request-Watchdog (T1–T4) | `ACTUATOR_TIMING.md` Watchdog-Abschnitt, `SAFETY_AND_FAULTS.md` | C1-Kriterien K6 (`gate`, `why`, `ctl`, `cage`) und K7 (`lc`, `th`, `why`, Fault `0x0601`) nutzen Gate-Permission, Grund und den über `requireService` weitergegebenen Thermalfehler, **nicht** den verworfenen Interlock-Code; K5 betrifft den Stop-Nachlauf, nicht den Watchdog (Gatepaket C1 §3) |

**Drei Bedingungen der Unabhängigkeit:** (1) K8 bleibt ausschließlich extern bestätigt (kein Ersatz durch Diagnose); (2) die G-P1-Werte werden nicht als Betriebs- oder C2-Werte gelesen; (3) die offen ausgewiesenen fachlichen Voraussetzungen
(V1, V2, Ableitungsregel) stehen bei der Gate-Entscheidung als **offen** da, nicht als erfüllt.

**Zwei tatsächliche Folgeabhängigkeiten** (keine Blocker von Ü3/Ü4, aber echte Wechselwirkungen mit späterer V1-/V2-Arbeit):
1. *Image-Hash:* C1-Evidenz ist an den Image-Hash gebunden (`G-T` je Image, Gatepaket C1 §1); ein später gemergtes Delta (M2, V1) erfordert für das neue Image eine neue Hash-Bindung und `G-T`. Die Reihenfolge (C1 auf dem aktuellen Image oder erst nach den Deltas)
   ist beim Start von Ü4 zu entscheiden, nicht heute.
2. *Gespeicherter `planner set`-Satz:* Der Satz bleibt über Neustarts bestehen (Entscheidungsgrundlage §5 Punkt 5). Mit E2 = Option A (strikt, keine Legacy-Klassifikation) würde ein später geflashtes V1-Image einen noch gespeicherten Satz außerhalb der neuen Grenzen
   ablehnen, bis zur `ConfigurationIntegrityFailure` der gesamten Konfiguration (V1-Plan §4.1). Das bereits vorgesehene `planner clear` samt `planner show` = `absent` am C1-Ende (R1-Plan §6.2) wird damit zur **Bedingung für den Übergang zu V1**; die Folge ist als akzeptiert entschieden, nicht neu geöffnet.

**Fehlender dokumentarischer Input für Ü3** (Vorhandenes wird referenziert, nicht neu erarbeitet):
- *Dokumentarisch, vom Agenten geliefert (S0, §5a der Entscheidungsgrundlage, unabhängig von den V2-Ergebnissen):* Die G-P1-Entscheidungsgrundlage führte die laut Abhängigkeitsplan §4 „offen auszuweisenden fachlichen Voraussetzungen“ nicht (Stand vor S0): Verweis auf die Ableitungsregel des Watchdogs (B2(2a),
  `ACTUATOR_TIMING.md`; heute steht in Feld 8 nur „eine feste Regeltakt-Konstante nicht gefunden“), auf den Status V1 (nicht erzwungen, Anlage A des V1-Plans) und V2 (Befundbericht Abschnitt 7, dieser Plan) sowie auf die Relationen aus A2. Das ist ein kompakter Verweisblock, keine Werte.
- *Nicht dokumentarisch, nur Owner/Fachperson:* die Ownerwerte E1–E4 im Rückmeldeformular (§6 der Entscheidungsgrundlage), die Bestätigung des Aufbaus (K8), die Aufbau- und Datenblattbeurteilung.

**Getrennter minimaler Entscheidungsbedarf** (in den vorhandenen Dokumenten und im Handover ausgewiesen):
- *C1-Restumfang von #32 (Ü3/Ü4):* Ownerwerte E1–E4 und fachliche Qualifikation; externe Aufbaubestätigung und Evidenz durch die Fachperson; später die Reihenfolge gegenüber V1/V2-Deltas (Image-Hash, siehe oben). Der V2-Plan verlangt dafür nichts.
- *V1/V2-Zweig:* gesonderte Delta-Freigabe nur bei Bedarf, DV3 fachlich, E1/OE1, Impulsgrenze und Innenlüfter-Nachlauf (V1-Plan, Anlage A); M3/M4 außerhalb.

## 9. Integrationsgrenze von PR #226

**G1 (Basisumfang, vom Review empfohlen und vom Owner als Basisumfang bestätigt; keine erteilte Plan- oder Umsetzungsfreigabe):** bereits geprüfte Dokumentation, S0, die realisierbaren digitalen V2-Nachweise (S1, S2, S4) und nur gesondert freigegebene, begründete Deltas (S3). **V1 nicht enthalten.** Es gibt keine künstliche Abhängigkeit des V2-Plans von E1.
Offen und übergeben: E1/OE1 mit V1, Impulsgrenze, Innenlüfter-Nachlauf, DV3, M3/M4, die Eignungsbeurteilung der unabhängigen Überwachung (W5), das Thema B4.
**G2** (G1 plus V1) nur bei erfüllten E1-Voraussetzungen und ausdrücklicher Scopefreigabe.
PR #226 bleibt offen; es gibt keinen Merge allein wegen eines bestandenen Slice-Reviews. Abschlusskriterium unter G1: alle P-Nachweise ausgeführt und dokumentiert (Assertion PASS, Befund, Nachweislücke mit Restnachweis oder Beobachtung), Dokumente konsistent, offene Punkte benannt,
Independent Review mit `OPEN_BLOCKERS=0`. Verhindert ein längerfristiger fachlicher Blocker einen sinnvollen Abschluss, wird der **konkrete Integrationsschnitt zur Ownerentscheidung** vorgelegt; der Agent eröffnet keinen weiteren PR.

## 10. Risiken und Grenzen

- **R1** Grüner Lauf wird als Vertragserfüllung gelesen: durch die Erwartungsquelle je Aussage (§5) und durch M0-Bedingungen (§6) ausgeschlossen.
- **R2** F3 wird aus F2 abgeleitet oder P1 setzt Sticky voraus: durch die Fallunterscheidung (§2) ausgeschlossen; F1 hat eine Clear-Regel ohne Latch, F4 den expliziten Reset.
- **R3** Testeingaben werden als Betriebswerte gelesen: Fixturewerte bleiben als Testeingaben gekennzeichnet, keine Zahl in Doku oder Konsolenhilfe.
- **R4** M2 gilt als vollständige Vertragserfüllung oder wird zur zweiten Fehlerwahrheit: durch §6 begrenzt.
- **R5** P6 wird als bestandene Überwachungsprüfung gelesen: ausgeschlossen; Eignung und Zielverhalten bleiben bei der Fachperson (`NOT_RUN`).
- **R6** Der isolierte Reset-Test wird als Reset-Konformität gelesen: ausgeschlossen (T4, B4).
- **R7** Scope-Drift in V1 oder Schutzarchitektur: V1 nur nach G2, M3/M4 ausgegrenzt.
- **R8** Ein Codedelta ändert das Image und entwertet C1-Evidenz: als tatsächliche Abhängigkeit in §8 benannt, Entscheid beim Start von Ü4.
- **Grenzen:** Sicherheitsbeurteilung, Eignung der Überwachung, Erkennungsdauer und jede Hardware- oder Messbewertung liegen bei einer qualifizierten erwachsenen Fachperson. `ACTUATOR_RELEASE=NO`; alle `G-*`-Gates, `C1=NOT_RUN`, `C2=BLOCKED` unverändert;
  kein Flash, keine Gerätearbeit, keine Werte. #32–#35 bleiben offen. OTA nicht Release 1.

## 11. Freigabe und offene Punkte

| Nr. | Gegenstand | Wer | Stand |
|---|---|---|---|
| D0-V2 | Freigabe der exakten Plan-SHA `d3fde64` für S0/S1/S2/S4 | Owner | **erteilt, ausgeführt** |
| Delta-Freigabe | M2 oder anderes Delta, nur bei Bedarf und mit eigener Begründung | Owner | offen, bedingt |
| DV3 | Sensorzyklus und Erkennungsdauer | Owner, Fachperson | fachlich offen |
| V1 | E1/OE1, Impulsgrenze, Innenlüfter-Nachlauf, Umsetzungsfreigabe Schnitt 3 (E2 = Option A, F1 entschieden) | Owner, Fachperson | offen |
| G2 | Aufnahme von V1 in #226 | Owner | nur bei erfüllten Voraussetzungen und ausdrücklicher Scopefreigabe |
| Ü3/Ü4 | Ownerwerte E1–E4, K8, externe Evidenz | Owner, Fachperson | offen, eigener Scope (#32) |

**Offene Folgearbeit (keine Umsetzungsfreigabe daraus):** M3 (Anzeige/Ack/Weitergabe der FaultCodes, Befundbericht 8.3) und M4 (unabhängige Überwachung, W5) als eigene Entscheide mit Fachperson; B4 (produktiver Rücksetzpfad, #35/#36); V1 (E1/OE1, Impulsgrenze, Innenlüfter-Nachlauf, Umsetzungsfreigabe Schnitt 3); verbleibende V2-Nachweislücken (Befundbericht 8.5): integrierte Feedback-/Basisprüfung F2, integrierter Ack-Nachweis, integrierter Neustartnachweis, Akkumulator integriert, Integralsperre im Watchdog-Fall, Latenzgröße (C3), Effektivkonfiguration je Profil aus einem an den HEAD gebundenen Build; DV3 fachlich.
