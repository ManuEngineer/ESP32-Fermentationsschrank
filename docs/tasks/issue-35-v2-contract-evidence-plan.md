# Issue #35 – V2: Plan des digitalen Vertragsnachweises zum Request-Watchdog (OE2) und Integrationsgrenze PR #226 – Plan, Revision 1

Status: **Plan zur Review und Ownerfreigabe der exakten Plan-SHA. Keine Implementierung, keine neuen Tests, keine Codeänderung.**
Auftrag: „PR #226 – Weiterarbeit bis zum digitalen Integrationsstand“ (Owner-Auftrag nach `FIX_VERIFICATION=PASS`, `OPEN_REVIEW_BLOCKERS=0` auf
`36cc284f711799f2a9f4754bbcbe7677d0f66058`). Der Plan erweitert den Dokumentationsscope von PR #226 um die **Planung** des digitalen V2-Vertragsnachweises
und eines gegebenenfalls erforderlichen minimalen Softwaredeltas (B2(3) des übergeordneten Plans). Der V1-Plan
(`docs/tasks/issue-35-schnitt3-v1-enforcement-plan.md`, Rev. 2 mit Anlage A) ist Referenz und wird weder neu geschrieben noch werden seine Entscheidungen geöffnet.

```text
PLAN_ONLY=YES                        IMPLEMENTATION_GO=NOT_REQUESTED
MACHINE_PARAMETER_VALUES_PROPOSED=NONE   OE1_VALUES=NOT_PROVIDED
V1_E1=OPEN   V1_E2=OPTION_A (entschieden)   V1_F1=NO_ADDITIONAL_PREPOSITIONED_TESTS (entschieden)
OE2_V2=BEFUND_KONKRETISIERT (Anlass für diesen Plan; Vertragserfüllung offen)
ACTUATOR_RELEASE=NO                  C1=NOT_RUN   C2=BLOCKED
G-P1/G-P2/G-T/G-C1/G-C2=NOT_GRANTED
```

Dieser Plan enthält **keine Zahl**, keine Betriebs- oder Schutzwerte, keine Änderung der Schutzfunktion und keine Geräteaktion. Alle geplanten Nachweise sind
digital und isoliert (Host, keine realen Aktoren). Es entsteht keine neue Auditdatei; Ergebnisse werden in die bestehenden Dokumente eingearbeitet (§7).

## 1. Ziel und Nicht-Ziele

**Ziel:** Für den Request-Watchdog (V2) den digitalen **Erfüllungsnachweis** gegen die bestehenden Verträge abgrenzen und planen: #23/#24-Watchdog-Vertrag
(`ACTUATOR_TIMING.md`, „Aktualisierungs-Watchdog fuer Regelanforderungen“ und „Issue #24 Release-1-Grenze“), FaultCode-/Diagnoseverträge
(`SAFETY_AND_FAULTS.md`, „Verbindliche R1-FaultCode- und Lifecycle-Matrix“), Software-Watchdog-Vertrag (`SYSTEM_SAFETY_AND_RECOVERY.md`) und die vorhandene
Akzeptanzmatrix (`ACCEPTANCE_TESTS.md`). Nur **tatsächlich fehlende** Nachweise und gegebenenfalls ein **begründetes minimales** Softwaredelta werden geplant.

**Nicht-Ziele:**
- Keine neue Schutzarchitektur, keine zweite Fehlerwahrheit, keine Änderung von Gate, Planner-Priorität, Interlock-Semantik oder Lifecycle.
- Keine Festlegung, Ableitung oder Annahme von Zahlen (Watchdog-Zeitraum, Erkennungsdauer); keine Vertragslockerung (W1–W5 bleiben verbindlich, W6 betrifft nur Zeiten und Zählergrenzen).
- Keine erneute grundsätzliche Untersuchung der Befunde aus Abschnitt 7 des Befundberichts; keine Wiederholung bereits ausgeführter Tests.
- Keine Implementierung, keine Tests, keine Gerätearbeit in diesem Auftrag; V1 (Schnitt 3) bleibt unberührt.

## 2. Ausgangsbasis (Verweise, kein neues Audit)

Quelle: `docs/audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md`, Abschnitt 7 (W1–W6, Codeeigenschaften, nicht geprüfte Evidenz) und B2-F1 bis B2-F5. Zusammengefasst, nicht neu untersucht:

- Planner-Ebene belegt (Latch, `ImmediateStop`, Heartbeat nur bei angenommenen Auswertungen); integriert gilt Gate vor laufendem Watchdog; fehlende Publikation führt über das
  Gate zu Idle ohne Latch; `tickControlChain()` übernimmt nur `permission`, nicht den Interlock-`faultCode`; kein Aufruf von `esp_task_wdt_*`.
- Zwei Beobachtungen dieses Plans, aus Suche ohne Vertiefung (im Schritt S2 zu belegen, nicht als Nachweis zu lesen): (a) `ActuationInterlock::resetRequestWatchdog` und
  `ActuatorPlanner::applyExternalWatchdogFaultReset` haben in `lib/` und `main/` keinen produktiven Aufrufer außer ihren Definitionen; die Tests nutzen sie, und
  ein Composition-Guard in `test_r1_trial_profile_and_commands` verbietet den Reset-Aufruf im R1-Trial-Harness. (b) Keine der versionierten `sdkconfig.defaults*` setzt Task-Watchdog-Optionen;
  die lokal erzeugte `sdkconfig` ist nicht versioniert (Befundbericht Z11).

## 3. Einordnung: Abweichung, fehlende Evidenz, fachliche Bewertung

| Klasse | Inhalt | Behandlung |
|---|---|---|
| **A – belegte Codetatsachen mit offener Vertragswertung** | (1) **W5-Teil „Hauptsystem beziehungsweise Task-Watchdog“:** Das versionierte Repo enthält weder eine Konfiguration noch einen Aufruf dafür (Suche, Befundbericht Z11); nach W5 ist die Überwachung verbindlich, Umsetzung und Nachweis sind offen. (2) **Verwurf des Interlock-`faultCode` in `tickControlChain()`:** nur `permission` wird übernommen (Befundbericht 7.2; belegt aus dem Code, **keine** Evidenzlücke). Vertragsanker: „Aktive Ursachen bleiben in einer endlichen, festen FaultCode-Maske nachvollziehbar“ (`SAFETY_AND_FAULTS.md`) und „Fehler erzeugen und protokollieren“ (`ACTUATOR_TIMING.md`). Ob (2) den Vertrag erfüllt oder verfehlt, ist DV1; der Befund wird dadurch **nicht** herabgestuft | (1) P5 und DV2; (2) P4 und DV1 |
| **B – fehlende Integrationsevidenz (nicht als bestanden behandelt)** | Verhalten bei Publikationsausfall und bei integrierter Watchdog-Auslösung (W1-Teilschritte, W2 Sticky, Rückweg) in der Kette; ob die ESP-IDF-Standardüberwachung des Effektivbuilds W5 ganz, teilweise oder nicht abdeckt (Effektivkonfiguration nicht erhoben); Abdeckung der Akzeptanzzeilen durch die Kette | P1–P3, P5, P6 |
| **C – fachliche Sicherheitsbewertung (qualifizierte erwachsene Fachperson)** | Eignung der unabhängigen Überwachung (W5) und ihres Verhaltens bei blockierter Hauptschleife; Sicherheitsangemessenheit des Peltier-Aus-Pfads bei Publikationsausfall; Erkennungsdauer und Rolle des Sensorzyklus; Innenlüfter-Fehlerstrategie | bleibt **ausdrücklich offener Punkt**; kein digitaler Nachweis ersetzt sie |

Die unabhängige Überwachung und ihre Eignung bleiben offen, bis der fachliche Nachweis vorliegt.

## 4. Entscheidungen und Weichen

| Nr. | Gegenstand | Wer | Wirkung |
|---|---|---|---|
| D0-V2 | Freigabe der exakten Plan-SHA dieses V2-Plans. **Die Freigabe schließt die Zulassung des in B2-F4 genannten Charakterisierungstests auf Anwendungsebene (P1, P2) ein**; V1-F1 (keine vorgelagerten V1-Tests) bleibt davon unberührt | Owner | Umsetzung S1 ff. |
| DV1 | **Erfüllungsbewertung des Ist-Pfads** gegen die Vertragssätze „Fehler erzeugen und protokollieren“ (`ACTUATOR_TIMING.md`), „Aktive Ursachen bleiben in der FaultCode-Maske nachvollziehbar“ und „Journal ist Future“ (`SAFETY_AND_FAULTS.md`): Wird im Ist-Pfad (Interlock-Code wird im Anwendungstick nicht gehalten, Beobachtung zeigt Permission, Grund und `watchdogFaultActive`) die Ursache im Sinn dieser Sätze nachvollziehbar erzeugt und festgehalten? Dazu auch: ob W1 für den Pfad „Publikationsausfall über das Gate“ überhaupt gilt. Keine Vertragslockerung; eine Vertragsänderung wäre ein gesonderter, begründeter Entscheid | Owner (mit Fachperson) | wählt zwischen M0 und M2 (§6); verlangt DV1 eine Weitergabe auf Lifecycle-Ebene, ist M3 ausgegrenzt und die Abweichung bleibt als offener Klasse-A-Punkt übergeben |
| DV2 | W5: Zeitpunkt und Schnitt von Umsetzung und Nachweis der unabhängigen Überwachung; Eignung | Owner, Fachperson | M4 (§6) erst danach, eigener Plan |
| DV3 | Sensorzyklus und Erkennungsdauer (B2-F3, Befundbericht Abschnitt 5): **kein** Ersatz durch angenommene Zahlen oder Lockerung | Owner, Fachperson | blockiert nur die in §5 markierten Teile |
| DV4 | Integrationsgrenze von PR #226 (§8) | Owner | Abschluss |

### Unabhängig bearbeitbar von DV3

P1–P4 und P6 benötigen **keine** Entscheidung zu Sensorzyklus und Erkennungsdauer: Sie prüfen Verhalten und Weitergabe mit Testeingaben der vorhandenen Fixtures (etwa dem
Fixturewert des Watchdogs in `test_r1_control_chain_integration`), die ausdrücklich **Testeingaben, keine Vorschläge** sind und so gekennzeichnet bleiben. Blockiert durch DV3
sind: die endgültige Ableitung und Messrevision des Werts (Klasse C3, Endstand Ü8), eine Aussage „der Zeitraum erkennt rechtzeitig“ und jede Abnahme der Erkennungsdauer.

## 5. Geplanter digitaler Nachweisumfang (nicht ausgeführt)

Mechanismen werden bevorzugt wiederverwendet: das Fixture `Chain` mit `VirtualTimeSource` in `test_r1_control_chain_integration` (Ausgangsfall `test_sim_218_03_stale_evidence_locks_peltier`),
die Planner-/Interlock-Tests (`test_watchdog_heartbeat_updates_only_for_new_valid_evaluations`, `test_watchdog_fault_is_sticky_until_explicit_reset`,
`test_watchdog_fault_survives_safe_boot_clear_until_explicit_reset`, `test_watchdog_reset_requires_fresh_evidence_and_is_ram_only` u. a.) und die vorhandene Diagnosebeobachtung
(`ActuationObservation`). Nur die Lücken werden gefüllt. **Methodik:** Für jede Aussage wird die Quelle der Erwartung festgelegt. (i) *Vertragssatz mit Quelle:* Die Aussage ist eine Assertion; ein Fehlschlag ist ein **Befund** und führt zum Stopp (§7), die Erwartung wird nicht angepasst. (ii) *Kein Vertragssatz:* Das Verhalten wird nur **festgehalten** (Beobachtung ohne PASS-Wertung) und in 7.2-Stil als Codeeigenschaft dokumentiert. Ein grüner Lauf heißt bei (i) „Vertragssatz im integrierten Aufbau gezeigt“, bei (ii) lediglich „so beobachtet“.

| Nr. | Gegenstand (Vertrag) | Aussage, die geprüft würde | Stand heute | Abhängigkeit |
|---|---|---|---|---|
| P1 | Publikationsausfall im aktivierten Lauf | (i) Peltier AUS (Anforderungen „sicher AUS“ und Gate); „kein stilles Wiederaufnehmen“ und Akkumulatorregeln aus `ACTUATOR_TIMING.md` („bei Verlassen der Regelphase, Stop, Fehler oder ungültigem Sensorzustand verworfen“, „nach längerer Sperrung neu berechnet, nicht blind ausgeführt“) für den Wiederanlauf nach der Lücke; Planner-Grund `SafetyGateUnresolved` und kein Watchdog-Latch (Prioritätsordnung, #23-Vertrag). (ii) Inhalt der Diagnosebeobachtung, Lüfterfristen, Integralzustand (`maximumIntegrationStepMillis`) nur **festgehalten**. Die W1-Sequenz wird für diesen Pfad **nicht** als Erwartung angesetzt (ihre Geltung ist DV1) | nur „Peltier bleibt AUS“ belegt (`test_sim_218_03_…`) | keine |
| P2 | Integrierte Watchdog-Auslösung (W1, W2, B2-F4) | Zuerst **Machbarkeit**: Stand Code-Lesen bewertet die Sensorfrische bei der Publikation, die Ankunftsprüfung des Planners beim Tick (gleicher Anwendungstick, B2-F2a). Eine Auslösung durch Zeitvorlauf zwischen Publikation und Tick mit einem als **Testeingabe** gekennzeichneten kleinen Watchdog-Wert erscheint im Fixture ohne Produktionscodeänderung möglich und ist in S1 zu bestätigen (sonst Befund und Stopp). Danach (i) Latch, `ImmediateStop`, Peltier AUS, Außenlüfter-Nachlauf, kein automatischer Neustart (W1/W2-Sätze); (ii) Interlock-Code `ActuatorRequestWatchdog` und `watchdogFaultActive` in der Beobachtung festgehalten | nur auf Planner-/Interlock-Ebene | Machbarkeit; sonst Befund |
| P3 | Sticky und Rückweg (W2) | (i) Nach Auslösung löschen weder neue Auswertungen noch Ack den Latch in der integrierten Kette (Vertragssatz W2); Reboot bleibt aktorfrei (Matrixzeile „Watchdog-Trip und erneuter Boot“). (ii) Dass im selben Boot kein produktiver Rücksetzpfad besteht (Bestätigung der Suche aus §2), ist eine **Beobachtung, keine Abweichung**: der Vertrag sagt, der Reset „darf“ nur über diesen Pfad erfolgen, und verlangt keinen produktiven Aufrufer | Planner-/Interlock-Tests vorhanden, Kette nicht | keine |
| P4 | Fehlerweitergabe und Diagnose (W1/W2, DV1) | Nur (ii): Was Anwendungstick und Diagnosebeobachtung bei P1 und P2 tatsächlich zeigen (Permission, Grund, `watchdogFaultActive`) und wo der Interlock-Code nicht ankommt; festgehalten ohne PASS-Wertung. Die Wertung gegen die Vertragssätze ist DV1 | Code-Lesen (Befundbericht 7.2) | DV1 für die **Wertung**, nicht für die Feststellung |
| P5 | W5 digital (Klasse A) | Read-only: (a) Effektivkonfiguration der Release-Profile aus dem Build (Task-Watchdog-Optionen; erhebt, ob die Standardüberwachung W5 ganz, teilweise oder nicht abdeckt), (b) vollständige Suche nach Aufrufen, (c) Tabelle der sechs W5-Objekte (Sensorerfassung, Regelaufgabe, Sicherheits-/Fehleraufgabe, Aktoranforderungs-Watchdog, Persistenzaufgabe, Hauptsystem/Task-Watchdog) mit „vorhandener Mechanismus / fehlt / nicht nachgewiesen“. **Keine Aussage zum Zielverhalten**: Reaktion und Ausgangsverhalten bei blockierter Hauptschleife bleiben `NOT_RUN` und Klasse C | nicht vorhanden | DV2 (Eignung) |
| P6 | Matrix-Abgleich | Welche Zeilen von `ACCEPTANCE_TESTS.md` zu Watchdog und #23/#24 (u. a. die Zeilen zu „Watchdog: neue Request und Ack loeschen nicht“, „Mindestzeiten, Totzeit und Watchdog“, „Watchdog-Trip und erneuter Boot“, #24-Testgrenze) durch P1–P5 und vorhandene Tests gedeckt sind; neue `SIM-`-Zeilen erst **nach** ausgeführten Tests (B3), Status ausschließlich aus Ausführung | offen | keine |

## 6. Softwaredelta (bedingt, minimal)

Ein Delta wird nur geplant, wenn ein Nachweis aus §5 einen **konkreten** Befund ergibt **und** DV1 beziehungsweise DV2 es verlangt. Vorab ist keines freigegeben.

| Variante | Inhalt | Status |
|---|---|---|
| M0 | Kein Codedelta; Ergebnis der Nachweise und Auslegung (DV1) werden in `ACTUATOR_TIMING.md` und im Befundbericht dokumentiert; Tests bleiben als Regression | Standardfall, wenn P1–P4 den Vertrag nach DV1-Auslegung bestätigen |
| M2 | Lesende Projektion des bereits berechneten Interlock-`faultCode` in die **vorhandene** Diagnosebeobachtung (Vorbild: PR #224, lesende Diagnose der berechneten Kettenergebnisse). Keine Änderung von Gate, Planner, Lifecycle, Präsentation oder Latch; der Code ist dieselbe Interlock-Aussage, keine zweite Fehlerwahrheit | nur bei DV1 = „sichtbare Ursache nötig“ **und** P4-Lücke; eigene Review des Diffs, kein Eingriff in die Schutzfunktion |
| M3 | Weitergabe der Ursache in Lifecycle/Präsentation (`requireService`) | **nicht Teil dieses Plans**: ändert die Schutzfunktion und das Zusammenspiel mit dem Servicezustand; nur als gesonderter, begründeter Ownerentscheid mit Fachperson |
| M4 | Unabhängige Überwachung (Task-Watchdog, Reaktion bei blockierter Hauptschleife) | **nicht Teil dieses Plans**: Schutzarchitektur und Hardwareverhalten; eigener Plan nach DV2 und fachlichem Nachweis |

Empfehlung: Es besteht **kein** Anlass, vor den Nachweisen ein Delta zu wählen. M2 ist die einzige Variante, die innerhalb des Auftrags (minimal, ohne Änderung der Schutzfunktion) planbar ist.

## 7. Schnitte, Stopps und Dokumentation (nach Freigabe der Plan-SHA)

Gleicher Branch und PR #226. Pro Schnitt ein Commit; ein Freigabe-Stopp ist nur dort vorgesehen, wo unten genannt.

| Schnitt | Inhalt | Art | Stopp |
|---|---|---|---|
| S1 | P1–P4: Machbarkeitsprüfung und Charakterisierungstests; gezielte lokale Läufe der betroffenen Testgruppen; Ergebnis je Test (PASS oder Befund) | Tests | **Stopp bei jedem Befund** (Test schlägt fehl, Auslösung nicht ohne Produktionscodeänderung möglich, oder Vertragsabweichung sichtbar) und Vorlage an den Owner; kein stilles Anpassen der Erwartung |
| S2 | P5 und P6: Effektivkonfiguration, Suchbelege, W5-Tabelle, Matrix-Abgleich | Dokumentation/Read-only | – |
| S3 | Nur bei Auslöser aus §6: M2 mit Tests; sonst entfällt | Implementierung | Plan-Aktualisierung und erneute Freigabe bei materieller Abweichung |
| S4 | Dokumentation: Befundbericht (Ergebnisabschnitt statt neuer Datei), `ACTUATOR_TIMING.md` (Ableitungsregel, integrierte Einordnung), `ACCEPTANCE_TESTS.md` (neue `SIM-`-Zeilen nur für tatsächlich ausgeführte Tests), `ROADMAP.md` | Dokumentation | – |

Nachweise: gezielte lokale Tests der geänderten Bereiche und ihrer direkten Konsumenten (voraussichtlich `test_r1_control_chain_integration`, `test_actuator_planner`, `test_actuation_interlock`, bei M2 auch die
Konsumenten der Beobachtung); der Builder-Self-Check nach `docs/AGENT_WORKFLOW.md`. **Sobald Tests oder Code Teil des PR sind, ist der Diff nicht mehr Markdown-only**: ein späterer Pre-Ready-Lauf wäre der vollständige
Lauf und erfolgt nur auf ausdrückliche Owneranweisung nach Independent Review mit `OPEN_BLOCKERS=0`.

## 8. Integrationsgrenze von PR #226 (zur Ownerentscheidung DV4)

Der Auftrag wünscht zusammenhängende Integrationseinheiten statt eines PR pro Slice, ohne Merge allein wegen eines bestandenen Slice-Reviews.

| Option | Umfang von #226 | Wirkung |
|---|---|---|
| **G1 (vorgeschlagen)** | Bereits geprüfte Dokumentation (Nachbereitung, Anlage A, Abschnitt 7) **plus** der digitale V2-Abschluss S1–S4 (Nachweise P1–P6 und gegebenenfalls M2). **V1 nicht enthalten.** Offen und ausdrücklich übergeben: E1/OE1 mit V1, Impulsgrenze, Innenlüfter-Nachlauf, W5-Umsetzung und Eignung (DV2), Erkennungsdauer/Sensorzyklus (DV3) | Ein zusammenhängender digitaler Integrationsabschluss ohne künstliche Abhängigkeit des V2-Plans von E1; kein längerer fachlicher Blocker im Abschluss |
| G2 | G1 **plus** V1-Implementierung (Schnitt 3) | Nur falls E1 (Zahlen und Sicherheitsbegründung durch die Fachperson) **innerhalb** dieses Integrationsschritts vorliegt **und** die Scope-Erweiterung ausdrücklich freigegeben ist; sonst blockiert E1 den Abschluss von #226 |

Begründung für G1: V1 hängt allein an fachlicher Eingabe (E1) und ausdrücklicher Umsetzungsfreigabe, V2 digital nicht; G1 verhindert, dass #226 an einem längerfristigen Blocker offen bleibt.
Abschlusskriterium von #226 unter G1: alle P-Nachweise ausgeführt und dokumentiert (Assertion PASS, Befund mit Ownerentscheid oder Beobachtung), Dokumente konsistent, offene Punkte benannt, Independent Review mit `OPEN_BLOCKERS=0`. Verlangt DV1 eine Weitergabe auf Lifecycle-Ebene (M3, ausgegrenzt), bleibt die Abweichung als **offener Klasse-A-Punkt** übergeben und blockiert den G1-Abschluss nicht.
Verhindert ein längerfristiger fachlicher Blocker einen sinnvollen Abschluss (etwa ein Befund aus S1, der DV1 oder DV2 verlangt), wird der **konkrete Integrationsschnitt zur Ownerentscheidung** vorgelegt;
der Agent eröffnet nicht eigenmächtig einen weiteren PR.

## 9. Risiken und Grenzen

- **R1** Ein grüner Lauf wird als Vertragserfüllung gelesen, obwohl die Erwartung aus dem Code statt aus einem Vertragssatz stammt: durch die Methodik in §5 ausgeschlossen (Erwartungsquelle je Aussage; Beobachtungen ohne PASS-Wertung); die Wertung bleibt DV1 und Klasse C.
- **R2** P2 ist ohne Produktionscodeänderung oder Testschnittstelle nicht auslösbar: wird Befund und Stopp, keine stille Ergänzung eines Seams im Produktionscode.
- **R3** Testeingaben (Watchdog, Zeiten) werden als Betriebswerte gelesen: Fixturewerte bleiben als Testeingaben gekennzeichnet, keine Zahl in Doku oder Konsolenhilfe.
- **R4** M2 wird zur zweiten Fehlerwahrheit oder zum Eingriff in die Schutzfunktion: durch Beschränkung auf die lesende Projektion derselben Interlock-Aussage und die Ausgrenzung von M3 begrenzt.
- **R5** P5 wird als bestandene Überwachungsprüfung gelesen: ausgeschlossen; Klasse A bleibt offen, bis die Fachperson die Eignung bewertet hat.
- **R6** Scope-Drift in V1 oder Schutzarchitektur: V1 nur nach E1 und ausdrücklicher Freigabe (G2); M3/M4 sind ausgegrenzt.
- **Grenzen:** Sicherheitsbeurteilung, Eignung der Überwachung, Erkennungsdauer und jede Hardware- oder Messbewertung liegen bei einer qualifizierten erwachsenen Fachperson. `ACTUATOR_RELEASE=NO`; alle `G-*`-Gates, `C1=NOT_RUN`, `C2=BLOCKED` unverändert; kein Flash, keine Gerätearbeit. #35 bleibt offen. OTA nicht Release 1.

## 10. Freigabe und offene Punkte

| Nr. | Gegenstand | Wer |
|---|---|---|
| D0-V2 | Freigabe der exakten Plan-SHA (schließt die Zulassung des Anwendungstests aus B2-F4 für P1/P2 ein) | Owner |
| DV1 | Auslegung W1/W2 (M0 oder M2; M3 ausgegrenzt) | Owner, Fachperson |
| DV2 | W5: Umsetzungsschnitt, Nachweis, Eignung | Owner, Fachperson |
| DV3 | Sensorzyklus und Erkennungsdauer | Owner, Fachperson |
| DV4 | Integrationsgrenze von #226 (G1 oder G2) | Owner |
| V1 | E1/OE1, Impulsgrenze, Innenlüfter-Nachlauf, Umsetzungsfreigabe Schnitt 3 (unverändert offen; E2 und F1 entschieden) | Owner, Fachperson |

Nach dem Plan-Commit werden Planpfad, exakte Plan-SHA, verbleibende Entscheidungen, geplanter Nachweisumfang und Integrationsgrenze im Draft-PR ausgewiesen; danach hält der Agent an.
