# #35 – R1-FaultCodes anzeigen und quittieren (Plan, Revision 1)

Stand 2026-12-08. Draft [#227](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/227)
zur Prüfung und ausdrücklichen Ownerfreigabe der exakten Plan-SHA.
`ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`. #32–#35 bleiben offen.

## 1. Ausgangslage und Ziel

Basis ist kanonisches `main` auf `78ba2e0ef52da250cadfdd684cba0c78c5eaf945`.
Der Owner hat [#226](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/226)
am 2026-12-08 gemergt. Review `PASS` laut Owner-Handover und
`pre-ready/local=success` beziehen sich auf den geprüften PR-HEAD
`898e228f27a262019ffe9c23892472ab037a79e5`. Der damalige Plan
`d3fde64f5ee918b4ee752c7ae2dd80c60e3ac78c` deckte V2 S0/S1/S2/S4 ab.
[Befundbericht §8.4](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#84-w5-digital-p6-read-only)
referenziert die damalige lokale Profil-Evidenz. Der neue Draft-Stand ist eine
Dokumentations- und Planrevision.

Ziel ist die belegte Abweichung aus
[Befundbericht §8.3](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#83-technische-vertragsbewertung)
für `SafetySensorUnavailable` (`0x0301`) und `ActuatorRequestWatchdog`
(`0x0401`): aktive Ursachen getrennt sichtbar und in der vorhandenen
Kettendiagnose nachvollziehbar machen, jeden dieser beiden Codes einzeln und
ausschliesslich für die Darstellung quittieren. Erwartungsquellen sind die
[R1-FaultCode-Matrix](../SAFETY_AND_FAULTS.md#verbindliche-r1-faultcode--und-lifecycle-matrix),
[ACTUATOR_TIMING](../ACTUATOR_TIMING.md#aktualisierungs-watchdog-fuer-regelanforderungen),
der [lokale Quittiervertrag](../LOCAL_RUNTIME_UI.md#quittieren-und-stummschalten)
und die bestehenden [Akzeptanznachweise](../ACCEPTANCE_TESTS.md)
(`SIM-32-06`, `SIM-35-01` bis `SIM-35-04`). Architekturgrenze ist
[ADR-013](../ADR-013_REUSABLE_DEVICE_PLATFORM.md). Die Bestandsbefunde
aus V2 werden als Ausgangspunkt übernommen.

## 2. #32 – administrative Bestandsaufnahme

Für den [offenen C1-Restumfang](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/32)
gelten weiterhin die [G-P1-Entscheidungsgrundlage](../audits/R1_C1_GP1_DECISION_BASIS.md)
und das [C1-Gatepaket](../audits/R1_C1_GATE_PACKAGE.md), beide unverändert.
Der Umfang des [Owner-Scopeabschlusses in #224](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/224)
und das Abschlusskriterium `HW-R1-C1` bleiben die Referenz.

| Vorhandene Grundlage | Fehlender Eingang bzw. Referenz |
|---|---|
| Entscheidungsgrundlage §§1–6 und Gatepaket §§4–5 | Fachlich begründete C1-Entscheide E1–E4 des Owners mit zugeordnetem Freigabe- und Parameterprotokoll. Offen sind insbesondere die Beurteilung der Watchdog-Ableitung und zeitlichen Relationen, die Eignung des gebundenen Image-Stands und der Schutzkonfiguration sowie die Bestätigung des Aufbaus. §5a hält dazu auch die offenen V1-Fachfragen fest. |
| Gatepaket §1, vorhandenes lokales Manifest und Trial-Image | Die referenzierten sechs Dateien liegen vor und stimmen mit `SHA256SUMS.txt` überein. Der App-Hash `ba804988e57717964f2a580c3fd0648da179c7b3c2826e9d836cec93edda6e38` gehört zum Source-Stand `6f4da6443c73e230df070c95b52ef056e2b071e7`. Das bleibt die bestehende Build-Bindung. Offen sind die Ownerentscheidung für genau dieses Image (`G-T`) und später der extern belegte installierte App-Hash. |
| Gatepaket §§3–5, bestehende Kriterien K1–K8 | Externe Zuständigkeit und fachliche Entscheidungen über die vorgesehenen Beobachtungsfälle, Aufbaubestätigung einschliesslich K8 (extern bestätigter stromloser Peltier-Leistungspfad) sowie fachliche Gate-Beurteilung. `G-P1`, `G-T`, `G-C1` bleiben `NOT_GRANTED`. |
| Gatepaket §§7–8, Ergebnisfelder und Journal | Externes Sitzungsprotokoll mit Zuordnung zu K1–K8, Parameterstand, Stabilitäts-/Persistenzbefunden, bestätigtem Abschlusszustand und externen Belegreferenzen (Ablage, SHA-256, Sitzung, App-Hash). Derzeit liegen am referenzierten Ablageort und im Live-Kontext von #32/#224 keine solchen Belege vor. `C1_TECHNICAL_EVIDENCE=NOT_RUN`, Owner-Abnahme offen. |

Die fachlich qualifizierte C1-Vorbereitung kann den bestehenden
Abhängigkeitspfad weiterverfolgen. Die FaultCode-Planung ist kein Vorgänger von
Ü3/Ü4 und liefert keine C1-Evidenz. Die Konfigurationsnachweise aus #226 betreffen
andere Binaries. Eine spätere Codeänderung oder Entscheidung zum Ersatz der
Image-Werte (C1 E1) hat bei Verwendung eines neuen Images eine neue
Artefaktbindung und eine eigene `G-T`-Entscheidung zur Folge. Die bestehende
Bindung bleibt für genau das in §1 des Gatepakets referenzierte Image gültig.
Der Auftrag enthält keine Gerätearbeit, keine Parametrierung und keine
Durchführungsanweisungen.

## 3. Geplanter Integrationsschnitt und Grenzen

**Machbarkeit.** Die beiden Codes lassen sich mit einer Ausgabe der bereits
berechneten Ursachen und einer reinen Präsentationsquittierung integrieren.
`tickControlChain()` verwendet heute nur `ActuationEvaluation::permission`.
`ActuationInterlock::evaluate()` hat bereits `observedFaults`, die Bitzuordnung
und eine feste Primärreihenfolge. `requireService()` ändert dagegen den
Lifecycle, beendet die lokale Service-Lease und schreibt den bestehenden
Servicecode in `PresentationState::faultCode`. Diese konkrete Abhängigkeit
bleibt ausserhalb des Plans. Der vorhandene `AcknowledgeMessage`-Pfad würde
`RunCommandState` und Meldungsrevisionen verändern. FaultCode-Ack bleibt im
Präsentationszustand und läuft über die vorhandene typisierte lokale
Touch-Dispatch-Grenze. Die Web-/Run-Command- und Servicepfade behalten ihre
bisherige Semantik.

1. **Ursachen publizieren.** Das bestehende Ergebnis `ActuationEvaluation`
   um die bereits berechnete feste Maske ergänzen. Die vorhandene Bitzuordnung
   und Primärreihenfolge wiederverwenden. `tickControlChain()` übergibt
   unverändert dieselbe Permission zum selben Zeitpunkt an den Planner und
   publiziert danach die Ursachen im vorhandenen `ActuationObservation`-Wert
   unter dem Application-Serializer. Falls der Planner in diesem Tick erst
   nach der Interlock-Auswertung den Latch setzt (F3), fliesst das bereits
   vorliegende `plan.watchdogFaultActive` mit der kanonischen Bitzuordnung in
   die Beobachtung desselben Ticks ein. Damit bleiben das Interlock-Urteil
   vor dem Planner und die beobachteten Ursachen am Tickende fachlich
   unterscheidbar. Ein bloßes `StaleOnArrivalWatchdog` (F2) erzeugt keinen
   angezeigten Watchdog. Es gibt keine zweite Gate-Auswertung.
2. **Darstellen und quittieren.** Aus der gültigen Beobachtung im bestehenden
   `uiSnapshot()`-Pfad die beiden aktiven FaultCodes in `PresentationState`
   projizieren, zusätzlich zum bisherigen Servicecode und Resetgrund. Auf
   der vorhandenen Seite **Status** je Ursache eine kompakte Zeile mit
   stabilem Code, lokalisiertem Grund und explizitem `Quittieren` bzw.
   `Quittiert` rendern. Beide aktiven Zeilen sind gleichzeitig sichtbar.
   Bestehende Status-/Navigationspunkte, insbesondere Diagnose, bleiben
   erreichbar. Die beiden Aktionen verwenden feste Code-Ziele im vorhandenen
   ContentCell-/Workspace-Dispatch. Die Application prüft unter dem
   Serializer, dass der Code noch aktiv ist und zur im Snapshot adressierten
   aktiven Episode gehört. Dazu genügt die bestehende Kettenepoche plus
   Eintrittstick pro Code. Wiederholtes Ack ist idempotent. Die RAM-Markierung
   pro Code gilt bis zum Wegfall der Ursache, zum Ausfall der Beobachtung oder
   zum Kettenneuaufbau. Ein Wiederauftreten erscheint unquittiert. Ack lässt
   die Zeile sichtbar und ändert weder die Beobachtung der Ursache noch
   Permission, Planner-Latch, Prozesszustand, Persistenz oder Ausgänge.
3. **Diagnose und Anzeige am Host absichern.** Die vorhandene lokale
   Diagnoseseite zeigt zur bisherigen Fehleranzeige die aktiven Codes dieses
   Schnitts samt Quittierstatus. Die periodische `R1_TRIAL_CHAIN`-Zeile
   übernimmt die beobachtete Maske als kompaktes Hexfeld `fm=0xNNNN`, ohne
   das historisch dokumentierte Image oder dessen Logs umzudeuten. `gate`
   bleibt das vor dem Planner berechnete Urteil, `drv=unconfirmed` bleibt
   bestehen. Die Maske ist eine berechnete Beobachtung, auch bei mehreren
   Ursachen. Die bestehende fehlende Beobachtung bleibt `state=none`.
   Vorhandene Zeitraster-, Größen- und Overflow-Verträge aus `SIM-32-06`
   gelten weiter. Maskenänderungen fliessen in den semantischen Wechselzähler
   ein, UI-Ack nicht. Im UI müssen Masken-/Ack-Änderungen die bestehende
   Snapshot-Equality und damit den Render-Key aktualisieren. Stabile
   UI-Felder erzeugen keinen zusätzlichen Refresh.

Die Umsetzung kann in zwei prüfbare Commits geteilt werden: (1) Ergebnis und
vorhandene Diagnose mit gezielten Host-Nachweisen, (2) Präsentation, typisiertes
Ack und alle Schnitt-Nachweise. Die Commits gehören zum selben Delta. Eine
reine M2-Diagnose ist kein abnahmefähiger Ersatz für Schritt 2. Bei Umsetzung
werden die neuen SIM-Referenzen in `ACCEPTANCE_TESTS.md` und die Ergebnisse
im vorhandenen Befundbericht eingetragen. Die R1-Matrix bleibt die fachliche
Quelle. Es gibt keine neue Fehlerhierarchie, keine Journaling-Persistenz und
keinen neuen Web-Endpunkt. Die übrigen Ursachen bleiben in der bestehenden
Maske erhalten und erhalten hier keine neuen Bedienpfade.

## 4. Gezielte Host-Abnahme nach Planfreigabe

`pio test -e native --filter <Suite>` je betroffener Suite nach
[CI_AND_QUALITY_GATES](../CI_AND_QUALITY_GATES.md#gezielte-lokale-pruefungen).
Die bestehenden V2-Fixtures bleiben synthetische Mechanismusprüfungen. Die
Erwartungen an Safety-Ausgaben verwenden die vorhandenen Sinks und
Referenzassertionen der F-Fälle.

| Suite | Nachweis |
|---|---|
| `test_actuation_interlock`, `test_r1_control_chain_integration` | Primärpriorität und Permission behalten die bisherigen Ergebnisse, gleichzeitig gesetzte Bits bleiben erhalten. F1 zeigt `0x0301`, quittiert pro Code, löscht die Darstellung durch frische gültige Evidenz und beginnt beim Wiederauftreten unquittiert. F2 erzeugt kein `0x0401` allein durch Ankunftsablehnung. F3 zeigt `0x0401` ab dem Latch-Tick mit unverändertem Gate vor Planner und bisheriger Peltier-/Brückenabschaltung und Aussenlüfter-Nachlauf. F4 bleibt nach Ack, frischen Requests und Stop verriegelt. Synthetischer Überlappungsfall mit beiden Ursachen und einem höher priorisierten Code prüft unabhängige Quittierung und Erhalt der übrigen Bits. Vergleiche vor und nach Ack prüfen Lifecycle, laufbezogenen Zustand, Persistenzzugriffe und Sink-Aufrufe; gleiche Folge-Evidenz ergibt dieselbe Permission und denselben Plan. |
| `test_r1_control_chain_integration` | Neuer Application-/Planner-Stand im Host bildet die bestehende Bootsemantik ab (kein alter RAM-Latch, kein altes Ack, fail-closed, keine automatische Aktivierung). Fehlender Tick, Neuaufbau und veraltete Ack-Intents zeigen weder alte Ursachen noch quittieren sie eine neue Episode. |
| `test_fermentation_ui_models`, `test_local_touch_ui`, `test_renderer_boundary`, `test_ui_steady_state_allocations` | Beide aktiven Ursachen sichtbar und mit korrektem Ziel über das produktive Touch-Routing quittierbar; der Status unterscheidet aktiv/quittiert, die Diagnose bleibt lesbar, bestehender Service-/Thermalcode und Resetgrund bleiben sichtbar. Aktualisierung bei Ursache-/Ack-Wechsel, kein Redraw oder Allokation im stabilen Steady State. DE/EN/ES prüfen, insbesondere Text- und Touchgrenzen der neuen Zeilen. Für die tatsächliche Schrift-/Layoutprüfung das bestehende Host-LVGL-Rezept aus `docs/audits/issue222` mit den neuen Statuszeilen verwenden. |
| `test_r1_trial_profile_and_commands`, `test_web_application_routes` | Maximalzeilen passen weiterhin in den bestehenden 256-B-Puffer und bleiben periodisch mit gemeinsamer Tick-Identität. Unbekannt/fehlend und Overflow bleiben explizit. Der unveränderte Web-Vertrag akzeptiert keinen lokalen FaultCode-Ack als Run- oder Reset-Aktion. |

Für den späteren Builder gelten gezielte Fach-/Konsumententests und der
vorgeschriebene Self-Check vor dem unabhängigen Review. Dieser Planstand enthält
keine ausgeführten Host-/Firmwaretests oder neue Build-Evidenz.

## 5. Offene Grenzen und Owner-Gate

Schutzfunktion, Lifecycle/Service-Eintritt, Gate, Aktorlogik, Parameter,
Reset/Rearm, M4, B4, V1 und die fachliche Eignungsbeurteilung sind
ausserhalb des Schnitts. Benötigt ein Teilziel doch eine dieser Abhängigkeiten,
bleibt dieser Teil offen. Der Builder dokumentiert dann den konkreten Aufrufer,
betroffenen Zustands-/Schutzeffekt und das offene Akzeptanzkriterium und legt
eine materielle Planabweichung nach dem
[Agent-Workflow](../AGENT_WORKFLOW.md#6-materielle-abweichung) vor. Insbesondere
wird `requireService()` für die beiden Codes nicht aufgerufen. Der Review
entscheidet über die vorgeschlagene, nicht betätigende Präsentationsintegration
einschliesslich der codebezogenen Touch-Quittierung. Vor ausdrücklicher
Ownerfreigabe der exakten Plan-SHA bleibt die Umsetzung gesperrt. C1-Evidenz und
deren Freigaben laufen separat im owning Pfad von #32.
