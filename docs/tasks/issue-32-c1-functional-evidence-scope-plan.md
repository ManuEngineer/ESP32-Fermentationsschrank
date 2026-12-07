# Issue #32 – Stufe C1: Scopeergänzung Funktionsnachweis (Plan, Revision 3)

Status: **Planrevision zur Review und Ownerfreigabe der exakten Plan-SHA.** Sie ergänzt den
freigegebenen [Plan Revision 2](issue-32-c1-integrated-fan-chain-plan.md)
(`APPROVED_PLAN_SHA=064c66fbe5cc2d6258efb79b0a3af0a48d7c28ea`, unverändert und nicht Teil dieses
Diffs) um die Auswertung und Dokumentation des C1-Funktionsnachweises in PR #224. Auftrag:
„PR #224 – Scopeergänzung C1-Funktionsnachweis“ (Owner-Auftragsdatei) und Chatanweisung vom
2026-12-07, alles bis auf den Flash vorzubereiten.

```text
C1=NOT_RUN
ACTUATOR_RELEASE=NO
IMPLEMENTATION_GO=PENDING_PLAN_REVIEW_AND_APPROVAL   (nur dieser Scope; Software-Delta A–C bleibt wie reviewt)
FLASH=NOT_PERFORMED
```

## 0. Kontextbaseline

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: ba5835b2b12d0d89c44048c4fab823a014e39e74
CONTEXT_HEAD_SHA: fe05df7b8e95871e2f5175e5b0db08d327875311   (Review-HEAD der Scopeergänzung)
CONTEXT_PLAN_SHA: 064c66fbe5cc2d6258efb79b0a3af0a48d7c28ea   (Plan Rev. 2, Diagnose A–C)
SOFTWARE_FIX_VERIFICATION: PASS (Owner, für fe05df7)
CONTEXT_REFRESH_MODE: INCREMENTAL
SOURCE_OF_TRUTH_CONFLICT: NONE
```

Quellen, nur referenziert und nicht neu definiert: [R1-Trial-Plan §7, §8 (Stufe C1) und §9](r1-sensor-display-and-control-trial-plan.md),
`HW-R1-C1` in [ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md), [Evidence der Diagnose](../audits/ISSUE32_C1_OBSERVATION_EVIDENCE.md),
[Gatepaket C0](../audits/R1_C0_GATE_PACKAGE.md) als Formvorbild, [Plan reale Lüfterprüfung](issue-32-real-fan-verification-plan.md)
(`HW-32-04/-05`).

## 1. Ziel und Abgrenzung

Der geplante unmittelbare Abschluss von PR #224 wird zugunsten eines zusammenhängenden
C1-Nachweises zurückgestellt. PR #224 bleibt Draft und trägt zusätzlich:

1. die **Vorbereitung** des C1-Funktionsnachweises (dieser Plan, [Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md),
   gebundenes Trial-Image ohne Flash);
2. nach Vorliegen **externer** Evidence deren **Auswertung gegen die vorhandenen Akzeptanzkriterien**
   (`HW-R1-C1`, R1-Trial-Plan §8 C1, Issue-#32-Abschlusskriterium) und die nachvollziehbare
   Verknüpfung mit dem geprüften Softwarestand;
3. erst danach die **Abschlussbewertung** für PR #224 und gegebenenfalls #32.

Nicht Teil: Gerätearbeit, Flash, Aktoraktivierung, Parameterfestlegung durch den Agenten, Verdrahtungs-
oder Sicherheitsanleitungen, Wiederholung bestandener Einzelkanalnachweise (`HW-32-04/-05`) ohne
konkreten Befund, Pre-Ready-Lauf vor Abschluss des erweiterten Scopes.

| Grenze | Zuordnung |
|---|---|
| Werte und Grenzen für C1 (Sensorqualität, PI, Planner, Thermalschutz) | **#35 / G-P1**: Ownerentscheid; Trial-Werte im Image bleiben `PROPOSAL_NOT_APPROVED`; dieser Plan legt, bewertet und ersetzt keinen Wert |
| Peltier-Leistung, BTS7960-Leistungspfad, Richtungswechsel unter Last | **C2 / #33 (#34, #35)**; Leistungspfad bleibt für C1 physisch stromlos (externe Voraussetzung) |
| Fehlerinjektionskatalog, Boot-/Reset-/Brownout-Matrix, Dauerlauf | #36 / #37 |
| Aktorplaner-Produktivwerte und Recovery-Bindung | #106 / #35 |
| Summer | `NOT_REQUIRED_R1`, kein `PASS` |

## 2. Offene Voraussetzungen (nicht vorausgesetzt, keine Werte)

| Voraussetzung | Status | Verantwortung |
|---|---|---|
| `G-P1` C1-Parameter inkl. Thermalschutzkonfiguration | `NOT_GRANTED` | Owner (#35) |
| `G-T` App-only-Flash des hash-gebundenen Trial-Images | `NOT_GRANTED` | Owner |
| `G-C1` physische Freigabe | `NOT_GRANTED` | Owner / qualifizierte erwachsene Fachperson |
| Peltier-Leistungspfad physisch nachweislich stromlos, BTS7960-Logik angeschlossen | extern, unbestätigt | Fachperson |
| physische Beobachtung von Innen-/Aussenlüfter, Aussenlüfter-Nachlauf, Sensorverlust/Trip | extern, `NOT_RUN` | Fachperson |

Jede Änderung am Image (Software oder Werte, die ein neues Image erfordern) erzeugt einen neuen
Hash und braucht ein neues `G-T`. Der Agent flasht nicht und führt keine physische Handlung aus,
solange der Owner für die jeweilige Sitzung nichts anderes im Chat festlegt (Vorbild: Abweichung im
[Gatepaket C0](../audits/R1_C0_GATE_PACKAGE.md), gilt nur für den benannten Lauf).

## 3. Auswertungsregeln für die externe Evidence

1. **Quelle trennen.** Physische Beobachtung (Fachperson, Foto, Messgerät, Protokoll) und
   Firmware-Diagnose (`R1_TRIAL_CHAIN`/`_DETAIL`, `drv=unconfirmed`) werden getrennt erfasst.
2. **Berechnet ist nicht bestätigt.** Die Diagnose belegt höchstens die berechnete Kette
   (Anforderung, Plan, Lüfterfreigaben, Nachlauf-Fristen, Gate, Lebenszyklus). Ein Lüfter- oder
   Ausgangszustand gilt nur durch die unabhängige physische Beobachtung als belegt; die Diagnose
   dient der zeitlichen Zuordnung.
3. **Bindung an den Softwarestand.** Jede Evidence nennt App-SHA-256, Source-HEAD, Plan-SHA, Konsolen-
   und Parameterstand; Evidence ohne Bindung an das gebundene Image wird als `NOT_BOUND` geführt und
   nicht als Nachweis gezählt.
4. **Kriterien nicht neu definieren.** Bewertet wird je Kriterium aus R1-Trial-Plan §8 C1
   (echte `ControlRequest`, Planner→Driver-Signale, Innen-/Aussenlüfterzustände, Aussenlüfter-
   Nachlauf bei Stop, Fail-closed bei Sensorverlust/Trip, Admission G4) mit `PASS`, `PARTIAL`, `FAIL`,
   `NOT_RUN` oder `NOT_BOUND`. Fehlende Nachweise bleiben offen; nichts wird aus Plausibilität oder
   digitalem Nachweis (SIM-218-*, SIM-R1-*) ergänzt.
5. **Befund statt Wiederholung.** Bereits bestandene Einzelkanalnachweise (`HW-32-04/-05`) werden
   nur bei einem konkreten Befund wiederholt. Ein Befund führt zu Befundbericht und lokalem
   Korrekturplan; eine Softwareänderung läuft über Fix Verification und neues Image (neues `G-T`).
6. **Abbruch** nach den bestehenden Abbruchkriterien; keine Wiederherstellungspflicht (DEV).
7. **Abschlussbewertung.** PR #224 ist erst nach Auswertung bewertbar. #32 gilt weiter erst nach
   nachgewiesener produktiver Lüfterfunktion und Aussenlüfter-Nachlauf im integrierten Regelversuch
   als fachlich abschliessbar (§6 von Rev. 2); bleibt ein Kriterium offen, bleibt #32 offen und der
   Rest wird namentlich festgehalten. Die Entscheidung zu #32 trifft der Owner.

## 4. Schnitte und Nachweise

| Schnitt | Inhalt | Zeitpunkt |
|---|---|---|
| D | Plan Rev. 3 (dieses Dokument), [Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md) mit Image-Bindung, Kriterien-/Evidencetabelle und leeren Ergebnisfeldern, Roadmap | jetzt (Vorbereitung, docs-only, kein Flash) |
| E | Auswertung der externen Evidence im Gatepaket, Verknüpfung mit Softwarestand, Roadmap/Akzeptanzstatus | nach Vorliegen der Evidence, Plan-Freigabe vorausgesetzt |
| F | Abschlussbewertung PR #224/#32, Independent Review der Auswertung, Pre-Ready nur auf Owneranweisung | nach E |

Die Diagnoseimplementierung (Schnitte A–C) bleibt unverändert, sofern kein konkreter Befund eine
Korrektur erfordert. `HW-R1-C1` bleibt `NOT_RUN`, bis Evidence ausgewertet ist; `ACCEPTANCE_TESTS.md`
wird erst in Schnitt E angepasst.

## 5. Risiken und Entscheidungen

- **R1** Die Diagnose wird als Hardware- oder Safety-Nachweis missverstanden: Regel 2.
- **R2** G-P1-Werte ändern das Image: neues Image, neue Hash-Bindung, `G-T` neu (§2).
- **R3** Der Nachweis bleibt `PARTIAL`: wird offen ausgewiesen, kein stilles Schliessen.
- **Ownerentscheidungen, die dieser Plan nicht vorwegnimmt:** Freigabe der exakten Plan-SHA; Quelle und
  Freigabe der C1-Werte (`G-P1`, #35); `G-T`/`G-C1` je Sitzung; ob und für welchen Lauf der Agent
  Aufgaben am Gerät übernimmt.
- **Gates danach:** Fix Verification dieser Revision, Freigabe der Plan-SHA, Schnitte E/F, Independent
  Review, Pre-Ready nur auf Owneranweisung. `ACTUATOR_RELEASE=NO`.
