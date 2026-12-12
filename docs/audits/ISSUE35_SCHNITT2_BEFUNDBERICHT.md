# Issue #35 – Schnitt 2: digitaler Befundbericht (B1(1), B2(1), B2(2a))

Stand: 2026-12-08. Plan: `docs/tasks/issue-35-dependency-resolution-plan.md`
Rev. 3 (freigegebene SHA `2f71b6f705cc74f7894e7f36a9b093f8c059fc59`),
Übergang Ü2, Eigentümer-Issue #35. Schnitt 1 ist reviewt
(`OPEN_BLOCKERS=0`, `SLICE_1_COMPLETE=YES` auf `c11d85f`).

Der Bericht stellt Befunde fest. Er ändert weder Code noch Tests noch Werte,
beurteilt keine Hardware und setzt keine Zahl fest.

## 1. Umfang und Abgrenzung

- **Enthalten:** Bestandsaufnahme der Schreib- und Ladepfade der
  `ActuatorPlannerParameters` gegen den einzigen vorhandenen
  Gültigkeitsstellvertreter (B1(1)); digitale Bestätigung der beiden Zeitbasen
  des Request-Watchdogs und des Publikationsrhythmus anhand von Code und
  vorhandenen Tests (B2(1)); Ableitungsregel ohne Zahl (B2(2a), siehe
  `ACTUATOR_TIMING.md`, „Ableitungsregel des Aktualisierungs-Watchdogs“).
- **Nicht enthalten:** Erzwingung von V1 (Schnitt 3, Zahlen nur vom Owner,
  OE1), Softwaredelta zu V2 (nur bei konkretem Befund, OE2), neue oder
  geänderte Tests (Charakterisierungstests nur mit ausdrücklicher Freigabe),
  Messung von Periode und Latenz (Klasse C3, Endstand Ü8), jede Geräte- oder
  Hardwareaktion. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`; `G-P1`,
  `G-P2`, `G-T`, `G-C1`, `G-C2` bleiben `NOT_GRANTED`.
- **Codestand:** Alle Stellenangaben beziehen sich auf den Branch-Stand
  `c11d85f`. `lib/`, `main/` und `test/` sind dort identisch mit `main`
  (`964d3d3`); die Branch-Änderungen sind reine Dokumentation.
- **Methode:** Lesen des Codes und Ausführen vorhandener Host-Tests
  (Abschnitt 4). Keine Messung, kein Gerät.

## 2. B1(1) – Schreib- und Ladepfade gegen den Gültigkeitsstellvertreter

Gültigkeitsstellvertreter ist ausschließlich `classifyActuatorPlannerParameters`
(`lib/fermentation_app/src/actuator_plan_types.hpp:157`). Er prüft Relationen
und die Obergrenze 2^53 des Schaltfensters; eine firmwarefeste Untergrenze für
Polaritäts-Totzeit, Mindest-Ein/-Aus oder Nachlauf enthält er nicht (siehe
Plan §2.3, V1; der Code ist seither unverändert).

### 2.1 Pfade

| Pfad | Art | Stelle | Prüfung | Verhalten bei ungültigem Satz |
|---|---|---|---|---|
| P1 Writer `applyActuatorPlannerParameters` | Schreiben | `fermentation_application.cpp:1367–1413` | `classify` vor dem Commit; zusätzlich abgelehnt bei aktivem Programm-/Manuallauf und ohne passende erwartete Revision | `InvalidCandidate` / `ConfigurationValidationFailure`, nichts committet |
| P2 Konsole `planner set` / `planner clear` | Schreiben (Trial) | Parser `r1_trial_commands.cpp:94–118`, Aufruf `main/r1_control_trial_harness.cpp:236–250` | **Zwei verschiedene Fälle:** (a) `planner set` mit Syntaxfehler: der Parser liefert `Rejected`, der Writer wird **nicht** erreicht, nichts wird geschrieben. (b) `planner set` mit syntaktisch gültigen, aber strukturell ungültigen Zahlen: Aufruf von P1, dort abgelehnt. (c) `planner clear`: explizites Entfernen des Satzes (`nullopt`), kein Ablehnungspfad, sondern ein gültiger Schreibvorgang über P1 (nur ohne aktiven Lauf und mit passender Revision) | (a) kein Schreiben; (b) `InvalidCandidate`; (c) Satz entfernt, Planner danach Unconfigured |
| P3 Serialisierung der Servicekonfiguration | Schreiben | `configuration_document_codec.cpp:895–911`; Aufrufer u. a. `configuration_service.cpp:214`, `configuration_graph_store.cpp:1536, 1697, 1951, 2216` | `classify` vor dem Schreiben der Bytes | `encode` scheitert, kein Dokument |
| P4 Dekodierung der Servicekonfiguration | Laden | `configuration_document_codec.cpp:968–988`; Aufrufer `configuration_graph_store.cpp:283, 557` | `classify` nach dem Lesen | `InvalidWireValue`; Schema 1 trägt keinen Planner-Satz (Payload muss leer sein) |
| P5 Fresh-Start-Provenienz | Lesen aus der Lease | `run_persistence_contract.cpp:283–298` (Aufruf `fermentation_application.cpp:854`) | `classify` auf dem Lease-Satz | `InvalidSource`, kein Snapshot |
| P6 Run-Snapshot schreiben | Schreiben | Koordinator `run_persistence_coordinator.cpp:2758–2762, 2821–2826` (nur aus P5), Codec `run_persistence_codec.cpp:144–162` | `classify` im Codec (und im Vertrag, P7) | Codec schreibt nicht |
| P7 Run-Snapshot-Vertrag | Prüfen | `run_persistence_contract.cpp:360–364` | `classify` | Snapshot ungültig |
| P8 Run-Checkpoint dekodieren | Laden | `run_persistence_codec.cpp:165–190`, Aufruf `:1426–1428` (Schema ≥ 6, nur aktive Läufe) | `classify` | `InvalidWireValue` |
| P9 Run-Start im Planner | Binden | `temperature_control_orchestrator.cpp:294–297` → `ActuatorPlanner::beginRun`, `actuator_planner.cpp:337–346` | `classify`; der Rückgabewert wird dort verworfen (`static_cast<void>`) | `beginRun` scheitert, der Planner behält Unconfigured-Werte und weist jeden Tick ab (P10) |
| P10 Planner-Tick | Verbrauchen | `actuator_planner.cpp:1094–1105` | `classify` in jedem Tick | `Unconfigured` → `NoCommissioning`, `Invalid` → `InvalidConfiguration`, jeweils Rückfall auf Idle |
| P11 Start-Bereitschaft und Evidenz | Verbrauchen | `fermentation_application.cpp:303–306`, `:2890–2891` | `classify` | Bereitschaft verweigert, `plannerEvidenceValidated=false` |
| P12 Konstruktor `ActuatorPlanner(ActuatorPlannerParameters)` (**kein validierender Schreibpfad**) | Direkte Belegung | `actuator_planner.cpp:334–335` (`testConfigured_`) | keine Prüfung im Konstruktor; die Prüfung erfolgt erst beim Verbrauch (P10) | im Produktionscode nur `main/issue_29_bringup_probe.cpp:349` mit Standardwerten (Unconfigured); sonst Tests |

Weitere Schreiber von `serviceConfiguration().actuatorPlannerParameters`
wurden nicht gefunden (Suche in `lib/` und `main/`). Der Werksreset entfernt
den Satz (Test `test_factory_reset_removes_the_stored_parameters`).

### 2.2 Befunde

- **B1-F1 (bestätigt, Plan V1):** Jeder gefundene Pfad führt über denselben
  Stellvertreter; kein Pfad umgeht ihn. Keiner erzwingt eine firmwarefeste
  Mindesttotzeit, ein Mindest-Ein/-Aus oder Nachlauf-Min/-Max. Ein
  strukturell gültiger Satz mit beliebig kleiner Polaritäts-Totzeit
  (ab 1 ms) wird in allen Pfaden geschrieben, geladen und verbraucht. Die
  SSOT-Anforderung bleibt damit ein offener Nachweis, kein erfüllter.
- **B1-F2 (Nachweislücke, kein Defekt):** Negativtests der strukturellen
  Ungültigkeit sind nicht für jeden Pfad vorhanden. Belegt sind Writer
  (`test_invalid_and_unconfigured_parameters_are_refused_without_a_slot`),
  Planner (`test_i2a_…`, `test_i2b_invalid_parameters_reject_immediately`),
  die Konfigurations-Serialisierung (`minimumOnMillis = 0`,
  `test_configuration_codecs.cpp:557`) und die Dekodierung eines nicht
  endlichen Schwellwerts. Ein eigener Negativtest des Run-Checkpoint-Decoders
  (P8) für einen strukturell ungültigen Planner-Satz wurde per Suche nach
  Nullwert-Zuweisungen und Testnamen nicht gefunden; Tests, die Bytes direkt
  manipulieren, erfasst diese Suche nicht. Der Nachweis ist damit **nicht
  belegt**, nicht widerlegt. Das ist Eingabe für Schnitt 3, nicht Teil dieses
  Schnitts.
- **B1-F3 (Hinweis):** Der verworfene Rückgabewert von `beginRun` (P9) ist
  fail-closed, weil der Planner dann unconfigured bleibt. Die
  Zusicherung liegt in P10, nicht im Aufrufer.
- **B1-F4 (Eingabe für Schnitt 3, Folgerung aus dem Code-Lesen, nicht
  getestet):** Eine spätere firmwarefeste Untergrenze würde in P4/P8 bereits
  persistierte, bisher gültige Sätze ablehnen; das Folgeverhalten dieser
  Ablehnungen (Konfigurationsgraph, Run-Wiederherstellung) ist in Schnitt 3
  zu planen. Dazu wird hier nichts entschieden.

## 3. B2(1) – Zeitbasen und Publikationsrhythmus

### 3.1 Beobachtungen im Code

| Nr. | Beobachtung | Stelle |
|---|---|---|
| Z1 | Die Hauptschleife ruft in jedem Durchlauf `publishControlSensorEvidence` und danach `application.update()` auf und gibt am Ende nur einen Scheduler-Tick ab (`kCooperativeYieldTicks = 1`). `CONFIG_FREERTOS_HZ` wird in `sdkconfig.defaults*` nicht gesetzt; die lokal erzeugte, nicht versionierte `sdkconfig` enthält 100, das entspräche 10 ms je Tick (für den Release-Build nicht gesondert geprüft). Die reale Durchlaufperiode hängt von der übrigen Schleifenarbeit ab und ist nicht bekannt. | `main/app_main.cpp:982–986, 1039`, `:115`; `sdkconfig.defaults*` |
| Z2 | `ControlSensorEvidenceProducer::sample` liefert bei jedem Aufruf (sofern konfiguriert) Evidenz mit `evaluationMonotonicMillis = jetzt`; jede Veröffentlichung erhöht den Zähler `runtimeEvidencePublications_`. Der **Publikationsrhythmus ist damit der Schleifenrhythmus**, nicht der nominale Messzyklus der Sensoren (SENSOR_TUNING_COMMISSIONING: ungefähr 2 s). | `control_sensor_evidence.cpp:31–50`; `fermentation_application.cpp:1678–1682, 2822–2824` |
| Z3 | Probenfrische führt nicht die Request-Zeit, sondern die Qualitätspipeline: identische Zeitstempel werden als Duplikat ignoriert; das Alter begrenzt `maxStaleAgeMs`. Die Request-Erzeugungszeit ist der Auswertezeitpunkt, nicht der Probenzeitpunkt. | `sensor_quality_pipeline.cpp:104–129, 238–278`; `fermentation_application.cpp:2838–2839` |
| Z4 | **Zeitbasis 1 (Ankunft):** Der Planner prüft `jetzt − createdAt ≥ requestWatchdogMillis` ⇒ `StaleOnArrivalWatchdog`. Nach Z2/Z3 misst sie die Latenz zwischen Auswertung und Ankunft im Planner, nicht das Probenalter. | `actuator_planner.cpp:1027–1029`; `temperature_control.cpp:373–374, 579–580` |
| Z5 | **Zeitbasis 2 (laufend):** `runningWatchdogTripped` vergleicht `jetzt` mit `lastNewRequestAcceptedAtMonotonicMillis` (ersatzweise Episodenstart) nur in der temperaturgeregelten Phase. Die Referenz wird bei **jeder angenommenen neuen Auswertung** auf die Tickzeit gesetzt, **einschließlich der lebenden, aber requestlosen Auswertung** (`NoValidRequest`). | `actuator_planner.cpp:932–944` (Prüfung), `:987–988` und `:1058` (Referenz); Episodenanker `:1232–1236` |
| Z6 | Der Planner wird je Anwendungstick einmal gerufen (auch ohne neue Auswertung); neue Auswertungen entstehen nur bei frischer Publikation. | `fermentation_application.cpp:2836`, `:2909–2910`; `temperature_control_orchestrator.cpp:417` |
| Z7 | Die Sensorevidenz des Interlocks ist nur im Tick mit frischer Publikation gültig (`sensorEvidenceValidated = freshPublication`). Eine Freigabe (`Allowed`) setzt in jedem Fall frische Sensorevidenz voraus; ohne sie bleibt die Erlaubnis `Unresolved` (bei laufgebundener Aktivierungsevidenz zusätzlich `SafetySensorUnavailable` im Interlock-Ergebnis; Auswertung in Abschnitt 7.2). | `fermentation_application.cpp:2892`; `actuation_interlock.cpp:61–68, 199–209, 429–431`; Standard `actuation_interlock.hpp:76` |
| Z10 | **Prioritätsordnung des Planners (#23-Vertrag):** Phase B prüft nacheinander I-1 (Struktur), I-2 (Parameter), **I-3 (externes Safety-Gate: `Unresolved` und `ImmediateStop` weisen auf Idle ab)**, I-4 (gelatchter Watchdog), **I-5 (laufender Watchdog)**, I-6 ff. Das Gate steht **vor** dem laufenden Watchdog; Phase A (Zulassung, setzt die Referenz der laufenden Basis) läuft vor Phase B. | `actuator_planner.cpp:1076–1135`; Tick-Reihenfolge `:1229–1243` |
| Z11 | Im Repo gibt es keinen Aufruf von `esp_task_wdt_*` in `main/` oder `lib/`. Die lokal erzeugte, nicht versionierte `sdkconfig` enthält `CONFIG_ESP_TASK_WDT_EN=y`, Zeitlimit 5 s, Idle-Task-Prüfung beider Kerne, `PANIC` nicht gesetzt; `sdkconfig.defaults*` setzen nichts davon. Ob und wie diese Konfiguration eine blockierte Hauptschleife erkennt oder beantwortet, ist hier nicht untersucht. | Suche in `main/`, `lib/`; `sdkconfig` (lokal) |
| Z8 | Der Regler hat **keinen eigenen Zyklus und unterdrückt keine Auswertung**: Jede Auswertung mit gültigen Eingaben erzeugt eine neue `ControlRequest` mit fortlaufender Sequenz (`nextRequestSequence_` wird bei jedem Request erhöht, auch bei Idle/Aus); die Zeitstempel kommen aus der Publikation. Eine zweite Auswertung vor dem Verbrauch durch den Planner wird als ungültig abgewiesen; im Anwendungstick folgt auf jede Auswertung derselbe Tick des Planners. | `temperature_control.cpp:373–384, 579–596`; `temperature_control_orchestrator.cpp:322–331, 391–417`; `fermentation_application.cpp:2836–2839, 2909–2910` |
| Z9 | Verwandte Größe, kein Watchdog: Überschreitet der Abstand zweier Auswertungszeitstempel `maximumIntegrationStepMillis` (PI-Parameter, Klasse C1), meldet der Regler `TimeInvalid`, löscht seinen Zustand und liefert keine Request. Eine Schleifenlücke wirkt damit zusätzlich auf die PI-Integration. Der Wert ist hier nicht Teil der Watchdog-Regel. | `temperature_control.cpp:258–277` |

### 3.2 Befunde

- **B2-F1 (bestätigt):** Es gibt zwei Zeitbasen mit den in Plan §2.3 genannten
  Stellen. Ihre reale Wirkung folgt dem **Schleifenrhythmus**, nicht dem
  2-s-Sensorzyklus (Z1–Z4).
- **B2-F2 (Planner-Ebene, bestätigt durch Code-Lesen und Planner-Tests):**
  Isoliert betrachtet wird die laufende Basis bei jeder angenommenen
  Auswertung zurückgesetzt, auch bei einer requestlosen (`NoValidRequest`,
  Test `test_watchdog_heartbeat_updates_only_for_new_valid_evaluations`). Jede
  Auswertung erhält eine neue Sequenz (Z8). Dieses isolierte Verhalten ist
  **nicht gleichbedeutend** mit dem integrierten Anwendungsverhalten (B2-F2a).
- **B2-F2a (integriertes Verhalten, aus der Code-Reihenfolge gelesen, nicht
  durch einen Integrationstest belegt):** Zu beachten sind gemeinsam die
  Prioritätsordnung des #23-Vertrags (Z10) und die Interlock-Evidenz der
  Anwendung (Z7):
  1. Ohne frische Publikation im Tick kann das Gate nicht `Allowed` sein; der
     Planner weist dann bereits bei I-3 auf Idle ab. Die laufende Basis (I-5)
     wird in diesem Tick **nicht ausgewertet** und ein Watchdog-Latch entsteht
     dadurch nicht. Der Ausfall der Publikation führt damit zur Sperrung über
     das Gate (Tests `test_sim_218_03_…`, `test_t32_02f_…`), **nicht** zu einem
     Watchdog-Fehler.
  2. Mit `Allowed` liegt im selben Tick eine frische Publikation und damit eine
     Auswertung vor, die der Planner in Phase A vor der Prüfung I-5 zulässt.
     Die laufende Basis kann im integrierten Betrieb daher nur bei einer in
     Phase A **nicht angenommenen** Auswertung (Wiederholung, strukturell
     fehlerhaft, bei Ankunft veraltet, Kontextabweichung) auslösen.
  3. **Fehlende Publikation und ausbleibende Hauptschleifenausführung sind
     verschiedene Fälle.** Bei fehlender Publikation läuft der
     Anwendungstick weiter und der Planner weist über das Gate ab (1.). Läuft
     die Hauptschleife nicht, werden weder Interlock noch Planner gerufen; der
     Request-Watchdog des Planners kann dann nichts erkennen, weil er in
     derselben Schleife ausgewertet wird. Eine davon unabhängige Überwachung der
     blockierten Hauptschleife ist im Repo-Stand **nicht nachgewiesen**
     (Z11; `SYSTEM_SAFETY_AND_RECOVERY.md` nennt Task-Watchdog und
     Aktoranforderungs-Watchdog als getrennt zu überwachen). Das Verhalten der
     Ausgänge bei einer blockierten Schleife ist nicht Gegenstand dieses
     Berichts; seine Bewertung liegt bei einer qualifizierten erwachsenen
     Fachperson.
  4. Der integrierte Watchdog-Fehlernachweis ist **nicht erbracht**: Kein
     Anwendungstest löst den Request-Watchdog über die Kette aus und prüft
     Latch, Interlock-Fehlercode und Folgen (B2-F4).
- **B2-F3 (Abweichung zur SSOT-Formulierung, dem Owner vorgelegt):** Die SSOT
  leitet den Zeitraum aus „Reglerzyklus, Sensorzyklus und maximaler
  Softwarelatenz“ ab. Im Code-Stand gehen Reglerzyklus (kein eigener Takt, Auswertung je Publikation, also
  Schleifenrhythmus, Z1/Z8) und Latenz (Z4) in die Zeitbasen ein; der Sensorzyklus wirkt über
  `maxStaleAgeMs` der Sensorqualität (Parameter C5), nicht über
  `requestWatchdogMillis`. Der Bericht löst das nicht still auf: Ob der
  Sensorzyklus in der Ableitungsregel als eigene Größe bleibt (konservativ),
  oder durch die getrennte Probenalter-Beziehung abgedeckt gilt, entscheidet
  der Owner (siehe Abschnitt 5).
- **B2-F4 (Nachweislücke, kein Defekt):** Das Auslösen und Latchen des
  Request-Watchdogs ist nur auf Planner- und Interlock-Ebene belegt
  (`test_actuator_planner`, `test_actuation_interlock`). Die
  Anwendungsfixtures setzen `requestWatchdogMillis = 60'000`; die Tests zu
  ausbleibender Evidenz (`test_sim_218_03_…`, `test_t32_02f_…`) laufen nur
  wenige Schritte und zeigen die Sperrung durch das Gate (B2-F2a, 1.), nicht
  den Watchdog-Latch. Ein Ende-zu-Ende-Nachweis auf Anwendungsebene
  fehlt; ein Charakterisierungstest dafür wäre nur mit ausdrücklicher
  Freigabe zulässig und ist hier **nicht** geschrieben.
- **B2-F5 (offen, Messgröße):** Die Lücke zwischen zwei angenommenen
  Auswertungen und die Softwarelatenz im realen Lauf sind nicht bekannt. Sie
  hängen von der übrigen Schleifenarbeit ab (Anzeige, Netzwerk, Web) und sind
  Messgrößen der Klasse C3 (Endstand Ü8).

### 3.3 Einordnung gegen B2(3)

Ein Softwaredelta setzt einen **konkreten Befund** voraus, etwa eine im
Normalbetrieb nicht ableitbare oder fehlerhaft auslösende Basis. Der Bericht
stellt fest:

- **Isoliert (Planner):** Beide Zeitbasen sind aus dem Code ableitbar; ein
  Fehlauslösen im Normalbetrieb ergibt sich weder aus Code noch aus den
  Planner-Tests.
- **Integriert (Anwendung):** Eine Aussage „kein konkreter Befund“ ist
  **nicht** getroffen. Der integrierte Nachweis ist nicht erbracht (B2-F4), und
  die Einordnung der Prioritätsordnung gegen den Vertragstext ist offen:
  `ACTUATOR_TIMING.md` verlangt, dass beim Ausbleiben einer neuen gültigen
  Regelanforderung innerhalb des Watchdog-Zeitraums der Aktorpfad sicher aus
  geht **und ein Fehler erzeugt und protokolliert wird**; im Code-Stand führt
  fehlende Publikation über das Gate zu Idle (B2-F2a, 1.), ohne dass dabei ein
  Watchdog-Latch entsteht. Ob das den Vertrag erfüllt, ist eine fachliche
  Vertragsbewertung (**OE2**) und liegt beim Owner; der Bericht nimmt sie
  nicht vorweg.
- **Nicht nachgewiesen:** eine von der Hauptschleife unabhängige Überwachung
  einer blockierten Hauptschleife (B2-F2a, 3.).

Offen bleiben B2-F3 (Wortlaut der SSOT), B2-F4 (Nachweis auf Anwendungsebene),
B2-F5 (Messgröße) und die Vertragsbewertung nach OE2. Ob einer davon ein
Softwaredelta begründet, entscheidet der Owner; hier wird weder ein Delta
geplant oder vorgeschlagen noch eines ausgeschlossen. Der Bericht schlägt
keine Schutzarchitektur und keine operative Änderung vor; die fachliche
Sicherheitsbewertung bleibt bei einer qualifizierten erwachsenen Fachperson.

## 4. Verwendete vorhandene Tests (Host, `pio test -e native`)

Ausgeführt am 2026-12-08 auf `c11d85f`, ohne Änderung an Tests oder Code:

| Lauf | Ergebnis |
|---|---|
| `test_actuator_planner`, `test_actuator_planner_writer`, `test_r1_control_chain_integration`, `test_actuation_interlock` | 134 von 134 bestanden |
| `test_configuration_codecs`, `test_run_checkpoint_codec`, `test_configuration_service`, `test_configuration_graph_store`, `test_run_persistence_coordinator`, `test_r1_trial_profile_and_commands` | 358 von 358 bestanden |

Das ist ein gezielter digitaler Lauf des betroffenen Bereichs (Draft), **kein**
Pre-Ready-Lauf und kein Gate-Nachweis. Er bestätigt die Verträge des
vorhandenen Codes, nicht ihre Eignung für den bestromten Betrieb.

## 5. Dem Owner vorzulegen (nicht entschieden)

1. **B2-F3:** Soll der Sensorzyklus in der Ableitungsregel des Watchdogs als
   eigene Größe geführt bleiben, oder gilt er durch die Probenalter-Beziehung
   (C5) als abgedeckt? Bis dahin führt `ACTUATOR_TIMING.md` die drei Größen der
   SSOT und vermerkt die Wirkung im Code-Stand.
2. **Erkennungsdauer:** Die SSOT legt keine fachliche Obergrenze fest,
   nach der ausbleibende angenommene Auswertungen erkannt sein müssen. Ohne
   sie ist der Wert nur nach unten (Publikationsabstand, Latenz) begründbar.
   Die Festlegung ist eine Ownerentscheidung; sie ist nicht in die
   Ableitungsregel eingeführt.
3. **B2-F4:** Soll ein Charakterisierungstest auf Anwendungsebene
   (Publikation bleibt aus ⇒ Watchdog-Latch) zugelassen werden? Ohne
   Freigabe bleibt es bei der dokumentierten Nachweislücke.
4. **Vertragsbewertung (OE2):** Genügt das integrierte Verhalten (fehlende
   Publikation ⇒ Gate/Idle ohne Watchdog-Latch; Hauptschleifenausfall ohne
   nachgewiesene unabhängige Überwachung) dem Vertragstext des
   Aktualisierungs-Watchdogs? Offen geführt, ohne Softwaredelta vorwegzunehmen. Eingrenzung des Entscheidungsbedarfs: Abschnitt 7.
5. **OE1/OE2 unverändert:** Zahlen der firmwarefesten Grenzen (V1) und ein
   etwaiges Softwaredelta (V2) nur durch den Owner.

## 6. Folgen

- Schnitt 2 ändert nur Dokumentation: dieser Bericht, die Ableitungsregel in
  `ACTUATOR_TIMING.md` und den Roadmap-Stand.
- Schnitt 3 (V1-Erzwingung) bleibt an OE1 und einen eigenen Plan gebunden;
  B1-F2 und B1-F4 sind seine Eingaben.
- Keine neue `ACCEPTANCE_TESTS`-Zeile: Neue IDs entstehen erst nach
  Festlegung (V1) beziehungsweise Befund (V2) (Plan B3).

## 7. Eingrenzung OE2/V2 (Nachtrag 2026-12-08, Korrektur nach Review von `59d5144`; Dokumentations- und Code-Leseebene)

Der Nachtrag grenzt die offene Vertragsbewertung ein. Er führt **keine neuen Tests** aus, wiederholt keine bereits ausgeführten Tests (Abschnitt 4),
nimmt **keine Schutzarchitektur** vorweg und schlägt weder ein Softwaredelta noch einen neuen Fehlerpfad noch eine Zahl vor. Er lockert keinen Vertrag und
keinen Scope. Die fachliche Sicherheitsbewertung liegt bei einer qualifizierten erwachsenen Fachperson.

### 7.1 Bestehende Anforderungen (verbindlich geführt)

| Nr. | Anforderung | Quelle |
|---|---|---|
| W1 | Bleibt innerhalb des Watchdog-Zeitraums eine neue gültige Regelanforderung aus: Peltier sicher aus, Brücke deaktivieren, Außenlüfter-Nachlauf, Innenlüfter nach Fehlerstrategie, Akkumulator verwerfen, Integralanteil sperren, **Fehler erzeugen und protokollieren** | `ACTUATOR_TIMING.md`, „Aktualisierungs-Watchdog fuer Regelanforderungen“ |
| W2 | Die letzte Anforderung ist keine dauerhafte Ersatzanforderung; kein automatischer Neustart als erste Reaktion; eine neue Anforderung löscht den Fehler nicht still (nur expliziter #23-Reset mit frischer Evidenz). Diagnose und Reset: `ActuatorRequestWatchdog` → `BlockedImmediateStop`, Ack löscht nicht, Reboot verliert nur den RAM-Latch; aktive Ursachen bleiben in der endlichen FaultCode-Maske nachvollziehbar; persistentes Journal ist Future und kein Gate | `ACTUATOR_TIMING.md` (ebd.); `SAFETY_AND_FAULTS.md` („Verbindliche R1-FaultCode- und Lifecycle-Matrix“ und Eingangsabschnitt) |
| W3 | Der Watchdog wird in einer von der PI-Berechnung getrennten Aktorlogik ausgewertet; ein blockierter Webserver oder fehlendes WLAN löst ihn nicht aus, solange die lokale Regelaufgabe arbeitet | `ACTUATOR_TIMING.md` (ebd.) |
| W4 | Der Zeitraum wird aus Reglerzyklus, Sensorzyklus und maximaler Softwarelatenz abgeleitet | `ACTUATOR_TIMING.md` (ebd.), Ableitungsregel (ohne Zahl) dort |
| W5 | **Verbindlich:** Mindestens getrennt überwacht werden Sensorerfassung, Regelaufgabe, Sicherheits-/Fehleraufgabe, Aktoranforderungs-Watchdog, Persistenzaufgabe (soweit lauf-kritisch) und Hauptsystem beziehungsweise Task-Watchdog | `SYSTEM_SAFETY_AND_RECOVERY.md`, Abschnitt „Software-Watchdogs und kein automatischer Neustart in #24-R1“, „Getrennte Ueberwachung“ |
| W6 | Der Future-Eintrag E5 betrifft **konkrete Watchdog-Zeiten und Neustartzählergrenzen** für spätere Hardware-/Betriebsverträge, nicht die Überwachung selbst und nicht automatisch deren Pflicht oder Nachweis | `SYSTEM_SAFETY_AND_RECOVERY.md`, Liste „Noch offen“ |

W5 bleibt damit eine bestehende, verbindliche Anforderung. W6 nimmt sie weder aus Release 1 noch lockert sie; Umsetzung und Nachweis der Überwachung sind offen (7.3).

### 7.2 Nachgewiesene Codeeigenschaften und nicht geprüfte Integrationsevidenz

**Aus dem Code gelesen (`FermentationApplication::tickControlChain()`, `fermentation_application.cpp:2806–2909`, und `ActuationInterlock::evaluate`, `actuation_interlock.cpp:199–224`):**

- `sensorEvidenceValidated` ist je Tick gleich „frische Publikation in diesem Tick“. Die Aktivierungsevidenz ist **nicht** eine einzelne Benutzeraktion, sondern **laufgebunden**: `explicitActivationRequested` ist `activationLive`, das heißt eine beim Fresh-Start-Handoff gesetzte Aktivierung (`:371–375`), die an die aktive Run-Id und einen temperaturgeregelten Prozesszustand gebunden ist und beim Verlassen dieses Zustands in jedem Tick zurückgesetzt wird (`:2828–2834`). Sie bleibt also während des gesamten laufenden Fresh-Start-Laufs wahr, nicht nur im Moment des Startbefehls.
- Daraus folgt für einen laufenden Fresh-Start-Lauf ohne frische Publikation im Tick: `hasFreshSensorEvidence` ist falsch, der Interlock beobachtet `SafetySensorUnavailable`, und die Permission bleibt `Unresolved`; der Planner weist über das Gate auf Idle ab (B2-F2a, 1.). Für einen Lauf **ohne** laufgebundene Aktivierungsevidenz (zum Beispiel nach Recovery ohne neue Aktivierung) ist `gateNeedsSensorEvidence` falsch; `SafetySensorUnavailable` entsteht dort nur über `sensorPointerIsInvalid`, die Permission ist ohnehin nicht `Allowed`.
- **Der Interlock-`faultCode` wird im Anwendungstick nicht weitergegeben:** `tickControlChain` übernimmt nur `evaluate(evidence).permission` (`:2908`). Weder `SafetySensorUnavailable` noch `ActuatorRequestWatchdog` aus dem Interlock-Ergebnis erreichen dort `requireService`/Präsentationszustand; dorthin führt in diesem Tick nur `TemperatureSafetyLimit` bei gelatchtem Thermalschutz (`:2900–2905`). Beobachtbar bleiben Gate-Permission, Planner-Status und Grund sowie `watchdogFaultActive` in der Diagnosebeobachtung (`recordActuationObservation`, `:2910–2932`) und der Latch im Planner (`latchedWatchdogFault`), den der Interlock bei der nächsten Auswertung als `ActuatorRequestWatchdog` beobachtet.
- Planner-Ebene: Watchdog-Latch (`ImmediateStop`), explizit zu löschen, Heartbeat nur bei angenommenen Auswertungen (B2-F1, B2-F2). Latch und Reset sind auf Planner- und Interlock-Ebene durch vorhandene Tests belegt (B2-F4).

**Nicht geprüft (keine Integrationsevidenz, keine zusätzliche Testkampagne):**

- Die einzelnen Teilschritte von W1 (Nachlauf, Akkumulator, Integralanteil) gegen eine **Watchdog-Auslösung in der integrierten Kette**; kein Anwendungstest löst den Watchdog aus (B2-F4).
- Ob der Fehler im integrierten Pfad **protokolliert** im Sinn von W1/W2 ist: Der Vertrag führt die FaultCode-Maske als nachvollziehbare Ursache und das Journal als Future (W2). Wie die Anwendung die Interlock-Maske sichtbar hält, ist hier nur insoweit gelesen, wie oben beschrieben; eine Bewertung gegen den Vertrag ist nicht vorgenommen.
- Das Verhalten der Hauptschleife selbst bei Blockade und jede Task-Überwachung (Z11).

### 7.3 Anforderung gegen Evidenz

| Nr. | Stand |
|---|---|
| W1 | Latch auf Planner-Ebene belegt, Teilschritte nicht einzeln geprüft. Integrierte Kette für den Watchdog-Auslöser nicht belegt (B2-F4). Bei ausbleibender Publikation entsteht der Peltier-Aus-Zustand über Gate/Idle mit dem Interlock-Code `SafetySensorUnavailable` (Anwendungstick verwirft den Code, 7.2), nicht über den Watchdog |
| W2 | Latch, Reset und kein stilles Löschen auf Planner-/Interlock-Ebene belegt; Weitergabe des Interlock-Codes im Anwendungstick siehe 7.2 |
| W3 | Auswertung getrennt von der PI-Berechnung (Planner) belegt; Einfluss langsamer Schleifenarbeit (Anzeige, Netzwerk, Web) auf die Zeitbasen unbekannt (B2-F5, Messgröße C3) |
| W4 | Ableitungsregel dokumentiert; Rolle des Sensorzyklus offen (B2-F3); fachliche Erkennungsdauer nicht festgelegt |
| W5 | Aktoranforderungs-Watchdog vorhanden. Für Hauptsystem/Task-Watchdog im Repo kein Aufruf (Z11); lokal erzeugte `sdkconfig` nicht versioniert und nicht untersucht. **Umsetzung und Nachweis offen**, die Anforderung gilt |
| W6 | Betrifft nur Zeiten und Zählergrenzen; keine Aussage zu W5 |

### 7.4 Verbleibender Entscheidungsbedarf (Owner, keine Empfehlung)

Die **Existenz** der Anforderungen W1, W2 und W5 steht nicht zur Entscheidung. Offen ist ihre **Erfüllung** durch den integrierten Pfad:

1. **W1/W2 – Vertragserfüllung des integrierten Pfads:** Genügt der beschriebene Pfad (Gate/Idle mit `SafetySensorUnavailable` als Interlock-Code bei ausbleibender Publikation; `ActuatorRequestWatchdog` als Planner-Latch und Interlock-Code bei nicht angenommenen Auswertungen; Weitergabe nur von Permission und Beobachtung im Anwendungstick) den Verträgen „Fehler erzeugen und protokollieren“, FaultCode-Matrix, Ack/Reset und „Journal ist Future“? Welche Bedeutung der unterschiedliche Fehlercode im Vertrag hat, ist eine fachliche Vertragsbewertung (OE2). Eine Festlegung auf einen neuen Fehlerpfad oder eine Schutzarchitektur erfolgt hier nicht; eine Vertragsänderung wäre ein gesonderter, begründeter Ownerentscheid.
2. **W5 – Umsetzung und Nachweis der unabhängigen Überwachung** (Hauptsystem/Task-Watchdog): Wann und in welchem Schnitt Umsetzung und Nachweis erfolgen, ist offen; die Anforderung gilt unverändert.
3. **Erkennungsdauer, Rolle des Sensorzyklus, Anwendungstest:** unverändert Abschnitt 5, Punkte 1–3. Die Entscheidung F1 aus PR #225 nimmt keinen V2-Anwendungstest vorweg.

Verbleibende Nachweislücken (B2-F4, B2-F5, Z11) bleiben unverändert; V2 bleibt ein separater, offener Befund.

## 8. Ergebnis der digitalen Nachweise und technische Vertragsbewertung (S1/S2 des V2-Plans, Stand 2026-12-08)

Grundlage: [V2-Plan Rev. 2](../tasks/issue-35-v2-contract-evidence-plan.md) (Plan-SHA `d3fde64f5ee918b4ee752c7ae2dd80c60e3ac78c`, vom Owner für S0/S1/S2/S4 freigegeben). Es wurden **nur Tests und Dokumente**
geändert; Produktcode, Schutzfunktion, Betriebs- und Schutzwerte und Geräte sind unberührt. Alle Zahlen in den Tests sind **Testeingaben, keine Vorschläge**. Die Schlussfolgerungen sind die
technische Bewertung durch den Builder; sie sind **nicht** die fachliche Sicherheitsbeurteilung (qualifizierte erwachsene Fachperson) und lockern keinen Vertrag.

### 8.1 Ausgeführte Nachweise

Ausgeführt am 2026-12-08 mit `pio test -e native` auf den Test-Commits `beea8c8` und `d48eef9`; das ist ein gezielter Host-Lauf, **kein** Pre-Ready-Lauf und kein Gate-Nachweis.
Der Builder-Self-Check (`scripts/run_pre_ready_gates.sh self-check`, esp-clang 21) ergab `CLANG_FORMAT=PASS`, `CLANG_TIDY=NOT_REQUIRED`, `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS`.

| Gruppe | Ergebnis |
|---|---|
| `test_r1_control_chain_integration` | 38 von 38 bestanden (5 neu) |
| `test_actuator_planner` | 48 von 48 bestanden (2 neu) |
| `test_actuation_interlock` | 46 von 46 bestanden (unverändert, Konsument) |

| Test (neu) | Fall | Art | Aussage |
|---|---|---|---|
| `test_v2_p1_f1_publication_outage_gates_without_latch_and_reopens` | F1 | (i) | Peltier AUS, Planner-Grund `SafetyGateUnresolved`, kein Latch; Außenlüfter-Nachlauf nach veralteter Anforderung läuft und endet („Der Nachlauf gilt auch nach … veralteter Regelanforderung“); Gate öffnet bei frischer Evidenz wieder, kein Sticky |
| `test_v2_p2_f2_arrival_rejection_with_closed_gate_sets_no_latch` | F2 | (i) | Ankunftsablehnung (`StaleOnArrivalWatchdog`) bei geschlossenem Gate: kein Latch |
| `test_v2_p3_f3_running_watchdog_trip_through_the_chain_and_f4_latch_persists` | F3, F4 | (i), Mechanismustest | bei offenem Gate und abgelaufener Basis: Latch, `StaleRequestWatchdog`, Idle, Peltier AUS, Außenlüfter-Nachlauf; frische Publikationen und Stop löschen den Latch nicht (W2) |
| `test_v2_obs_f1_lifecycle_inner_fan_and_recovery_are_unchanged_by_the_outage` | F1 | (ii) | Lifecycle unverändert, Innenlüfter bleibt an, Peltier kehrt nach Wiedereröffnung zurück |
| `test_v2_obs_f3_verdict_lifecycle_and_latch_across_run_end` | F3 | (ii) | Interlock-Urteil des Auslösetick noch `Allowed` (vor dem Latch), danach `Unresolved`; Lifecycle unverändert; Latch überdauert das Laufende |
| `test_v2_w1_unresolved_gate_discards_the_accumulated_request_without_latch` | F1, Planner | (i) | „… ungültigem Sensorzustand … wird die angesammelte Anforderung verworfen“ (nicht leer: Vorbedingung `accumulatedMillis > 0` geprüft) |
| `test_v2_w1_running_watchdog_trip_discards_the_accumulated_request` | F3, Planner | (i) | dieselbe Regel beim laufenden Trip |

Art (i): Assertion eines Vertragssatzes; (ii): nur festgehalten, **kein** Erfüllungsnachweis; die (ii)-Werte sind gepinnt, damit eine Änderung sichtbar wird.

Erwartungsquellen der (i)-Aussagen: **F1/F2:** Prioritätsordnung des #23-Vertrags (externes Gate I-3 vor gelatchtem und laufendem Watchdog, Befundbericht Z10, `ACTUATOR_TIMING.md` „Issue #24 Release-1-Grenze“) und Clear-Regel „frische gültige kanonische Sensor-/Auswahlevidenz“, „kein Sensor-Latch“ (`SAFETY_AND_FAULTS.md`, Matrix); Außenlüfter-Nachlauf „auch nach … veralteter Regelanforderung“ (`ACTUATOR_TIMING.md`, „Betrieb und Nachlauf“); **F3/F4:** Watchdog-Abschnitt (W1), „neue Request und Ack löschen nicht“ (W2) und Matrix `ActuatorRequestWatchdog`; **Akkumulator:** „Bei Verlassen der temperaturgeregelten Phase, Stop, Fehler oder ungültigem Sensorzustand wird die angesammelte Anforderung verworfen“ (`ACTUATOR_TIMING.md`, „Impulsakkumulator“). Die F2-Aussage „kein Latch durch die Abweisung allein“ folgt aus der Prioritätsordnung (Latch nur bei I-5 nach I-3).

**Evidenz je Ebene (P2, P4):** Die neuen Anwendungstests belegen weder eine Ack-Ausführung noch einen erneuten Boot. Aus der fehlenden Ack-Funktion für diese Codes (8.3) wird **nicht** auf eine integrierte Ack-Konformität geschlossen.

| Aussage | Planner-Ebene (vorhanden) | Interlock-Ebene (vorhanden) | Anwendungsebene (neue Tests) | Restnachweis integriert |
|---|---|---|---|---|
| P2 / F2: Ankunftsablehnung schreibt Feedback `Rejected`; laufende Basis wird nicht zurückgesetzt | `test_stale_on_arrival_watchdog_b_closes_episode_a_never_resurrects`, `test_stale_on_arrival_context_b_closes_episode_a_never_resurrects`: Feedback `Rejected`, die laufende Basis löst nicht aus; die Basis selbst wird nicht direkt gelesen | – | `test_v2_p2`: Admission-Ergebnis `StaleOnArrivalWatchdog`, Gate geschlossen, kein Latch; **Feedback und Basis nicht geprüft** | Feedback `Rejected` und unveränderte laufende Basis in der Kette |
| P4 / F4: neue Auswertungen löschen den Latch nicht | – | `test_watchdog_fault_is_sticky_until_explicit_reset` (konstruierte Evidenz) | `test_v2_p3`: frische Publikationen und Stop löschen den Latch nicht | – |
| P4: Ack löscht weder Fehlercode noch Gate | – | `test_acknowledgement_is_presentation_only`, `test_stale_sensor_blocks_and_ack_is_presentation_only` (konstruierter `PresentationState`, kein Anwendungs-Ack) | **keine Ack-Ausführung** (kein Ack-Pfad für diese Codes) | Ack in der Anwendung: erst nach Umsetzung der Ack-Semantik (M3) prüfbar |
| P4: erneuter Boot (RAM-Latch weg, all-off, revalidiert) | – | `test_watchdog_fault_survives_safe_boot_clear_until_explicit_reset` (SAFE_BOOT-Disposition mit konstruierter Evidenz, kein Neustart), `test_watchdog_reset_requires_fresh_evidence_and_is_ram_only` (Reset-Voraussetzungen, kein Neustart) | **kein erneuter Boot** | Neustart nach Trip integriert; Zuordnung zur Matrixzeile „Watchdog-Trip und erneuter Boot“ nicht erfolgt |

### 8.2 Auslöserouten im Produktpfad (Code-Lesen)

| Route | Befund |
|---|---|
| R-a Ankunftslatenz | **Strukturell erreichbar.** Der Zeitstempel entsteht in `ControlSensorEvidenceProducer::sample()` (`control_sensor_evidence.cpp:44`); danach folgen zwei Eintritte in den Anwendungs-Serializer (`publishOwningRuntimeEvidence`, `update()`) und in `update()` der Netzwerk-Poll sowie `reevaluateWaitingForTrustedTime()` vor `tickControlChain()` (`fermentation_application.cpp:2792–2803`). Wartezeit auf den Serializer (zum Beispiel durch Web-Zugriffe anderer Tasks) und diese Arbeit gehen als Latenz in die Ankunftsprüfung ein. **Größe unbekannt** (Messgröße C3), keine Zahl |
| R-b Kontextabweichung | Kein Produktpfad gefunden: `evaluateTemperatureControl` hat in `lib/` genau einen Aufrufer (`tickControlChain`), Auswertung und Planner-Tick verwenden im selben Aufruf denselben `RunCommandState`. Nicht über einen Test belegt |
| R-c Gate offen, kein Kandidat | löst nicht aus: Phase A nimmt auch eine `NoValidRequest`-Auswertung an und setzt die Basis (`actuator_planner.cpp`, Phase A); ohne frische Publikation ist das Gate geschlossen (F1) |

Folge für die Auslegung: Ausbleibende Anforderungen laufen im Produkt über F1 (Gate), nicht über den Watchdog. Der laufende Watchdog (F3) entsteht nur über R-a. Ob eine Verzögerung dort als **Latch (F3)** oder als **geschlossenes Gate ohne Latch (F2)**
endet, entscheidet die Relation zwischen dem Watchdog-Zeitraum und dem Alter der Rohprobe im Thermalschutz beim Tick. Dieses Alter ist das Alter bei der Publikation (bestimmt durch den Sensorzyklus; der Sampler stempelt die Messzeit) **plus** die Verzögerung; im Test stempelt die Quelle beim Lesen, daher dort nur die Verzögerung (Testwerte: Watchdog kleiner als Probenalter, eine Verzögerung dazwischen ergibt F3, eine längere F2). Das ist eine Wirkung im Code-Stand, **keine neue Anforderung**. Beide Werte sind `TBD_COMMISSIONING`; die Relation gehört zur fachlichen Festlegung (DV3) und ist hier nicht entschieden.

### 8.3 Technische Vertragsbewertung

Spalten: **L** = Nachweislücke, **A** = festgestellte Vertragsabweichung, **F** = fachliche Beurteilung (Fachperson). Ein Eintrag „belegt“ gilt nur für den genannten Umfang (Host, Sink-Mock, keine reale Hardware).

| Vertragssatz / Punkt | Befund | L / A / F |
|---|---|---|
| W1 Peltier sicher AUS | F1 (`test_sim_218_03`, `test_v2_p1`) und F3 (`test_v2_p3`) im integrierten Aufbau belegt | belegt; reale Wirkung: F |
| W1 H-Brücke deaktivieren | über den Sink-Mock belegt (beide Richtungen AUS, nie gleichzeitig); reale Brücke nicht | belegt (Mock); reale Wirkung: F |
| W1 Außenlüfter-Nachlauf | F1 und F3 integriert belegt (`test_v2_p1`, `test_v2_p3`) | belegt; Eignung der Dauer: F |
| W1 Innenlüfter „nach Fehlerstrategie“ | Fehlerstrategie nicht festgelegt (Phase 8B/8C); beobachtet: Innenlüfter bleibt in F1 an (ii) | keine prüfbare Erwartung; F |
| W1 Akkumulator verwerfen | Planner-Ebene für Gate und Trip belegt; im integrierten Aufbau nicht prüfbar (Vorbedingung im Fixture nicht erreicht) | belegt (Planner), **L** (integriert) |
| W1 Integralanteil sperren | Reglerebene belegt (`test_feedback_disposition_freezes_integrator_and_missing_feedback_is_safe`); Kette Planner-Feedback → Regler im Watchdog-Fall nicht belegt | **L** (Restnachweis) |
| W1/W2 Fehler erzeugen und protokollieren; Matrix „nur Anzeige“, „Ack löscht nicht“, „Ursachen in der FaultCode-Maske nachvollziehbar“ | **Erzeugen:** Latch im Planner, `watchdogFaultActive` in der Beobachtung (F3 belegt). Der Interlock bildet Code und Maske vertragsgemäß (getestet). **Im Anwendungspfad:** `tickControlChain()` verwirft den Interlock-Code (`fermentation_application.cpp:2908`); `presentationState_.faultCode` wird nur über `requireService` mit Konfigurations-, Persistenz- und Thermalcodes gesetzt (`:3348–3356`, Aufrufer geprüft), `acknowledged` hat im Anwendungscode keinen Schreiber. Für `SafetySensorUnavailable` und `ActuatorRequestWatchdog` gibt es damit keinen Weg in Präsentation oder Diagnosebeobachtung und keinen Ack-Pfad; in F1 ist die Ursache nur indirekt (Grund, Permission) sichtbar, Lifecycle bleibt unverändert (ii). Ein Journal ist laut Vertrag Future und kein Gate; sein Fehlen ist keine Abweichung | **A (festgestellt):** Die Anzeige-, Ack- und Nachvollziehbarkeitssemantik der verbindlichen Matrix (Zeilen `SafetySensorUnavailable`, `ActuatorRequestWatchdog`; Eingangsabschnitt „Ack ist in R1 Anzeige“, „Aktive Ursachen bleiben … nachvollziehbar“, `SAFETY_AND_FAULTS.md`) ist für diese beiden Codes im Anwendungspfad **nicht umgesetzt**. Nicht festgestellt: Abweichung bei „Fehler erzeugen“, beim Gate- und beim Peltier-AUS-Verhalten. Eine Lesart, die Anzeige für diese Codes nicht verlangt, wäre eine Vertragslockerung und wird nicht angesetzt. Schließen: M2 (nur Beobachtung) schließt das **nicht** vollständig; Anzeige und Ack wären M3 (ausgegrenzt): offener Klasse-A-Punkt, der G1-Abschluss bleibt unblockiert. Eignung der Reaktion: **F** |
| W2 Latch bleibt, kein stilles Löschen | Anwendungsebene: frische Publikationen und Stop löschen den Latch nicht (`test_v2_p3`, nach Laufende (ii)); Interlock-Ebene `test_watchdog_fault_is_sticky_until_explicit_reset` | belegt für „neue Auswertung löscht nicht“ |
| W2 Ack löscht nicht; erneuter Boot | nur Interlock-Ebene mit konstruierter Evidenz (siehe „Evidenz je Ebene“); in der Anwendung keine Ack-Ausführung und kein Neustart | **L** (integriert nicht belegt) |
| W2 Reset nur explizit | Planner-/Interlock-Ebene belegt; **kein produktiver Aufrufer**; der Vertrag sagt „darf“, nicht „muss“ | Beobachtung; produktiver Rücksetzpfad bleibt B4 (#35/#36); **kein** Konformitätsnachweis aus dem isolierten Test |
| Clear-Regel `SafetySensorUnavailable` (F1) | frische Evidenz öffnet das Gate wieder, kein Sticky, kein Latch | belegt |
| Disposition `BlockedImmediateStop` ↔ Gate-Status (T2) | `evaluate()` liefert für jeden Fehlercode `Unresolved`; der Planner behandelt `Unresolved` und `ImmediateStop` gleich (`rejectToIdle`), nur der Grund unterscheidet sich. Das Verhalten (Idle, Peltier AUS) entspricht der Disposition; die Bezeichnung des Gate-Status nicht | **keine Abweichung im Verhalten**; Abbildung der Benennung dokumentiert |
| W3 getrennte Aktorlogik, Web/WLAN | Auswertung getrennt von der PI-Berechnung (Planner); Einfluss von Web-Zugriffen auf die Latenz über den Serializer (R-a) strukturell möglich, Größe unbekannt | **L** (Messgröße C3); F |
| W4 Ableitung | Regel dokumentiert, Rolle des Sensorzyklus (B2-F3) und fachliche Erkennungsdauer offen; Relation Watchdog zu Thermal-Probenalter (8.2) bestimmt F2/F3 | DV3, F |

### 8.4 W5 digital (P6, read-only)

**Effektivkonfiguration je Profil.** Der Abschnitt «Nachweise» von
[PR #226](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/226)
dokumentiert die lokale Build-Evidenz für den geprüften Source-HEAD
`898e228f27a262019ffe9c23892472ab037a79e5` (`pre-ready/local=success`). Der
Runner-Log nennt die Projekt-`sdkconfig` je Profil in der CMake-Zeile
`Project sdkconfig file`. Die dort referenzierten Artefakte sind:

| Profil / Profilflag | Projekt-`sdkconfig` / SHA-256 | App-Binary / SHA-256 |
|---|---|---|
| `esp32_release` / `CONFIG_APP_PROFILE_ESP32_RELEASE=y` | `build/esp32_release/sdkconfig` / `966960ddcbc55fcaee33574b27df9a1fe414b2babae1ec0b5e6aed9707b54c6c` | `build/esp32_release/esp32_fermentationsschrank.bin` (1 828 464 B) / `9c38e18cc8448cad7cc7730d2e82bdf5a11849ccbef889a57a0a0a5b2225f233` |
| `esp32_bringup` / `CONFIG_APP_PROFILE_ESP32_BRINGUP=y` | `build/esp32_bringup/sdkconfig` / `153e63b0699359772b632cffc8b9314efe8a4558de9858fb6b2fc904b15c2af5` | `build/esp32_bringup/esp32_fermentationsschrank.bin` (1 839 328 B) / `82077acdf7755a80b7b9f181fbc98a14e17a063260d15f1b51a78aeb11142b8b` |

Beide Profile zeigen den aktiven Task-Watchdog (`CONFIG_ESP_TASK_WDT_INIT=y`)
mit 5 s und beiden Idle-Tasks, `CONFIG_ESP_TASK_WDT_PANIC` unset, den aktiven
Interrupt-Watchdog (300 ms) und den aktiven Bootloader-Watchdog (9000 ms).
ESP-IDF behält bei unveränderter Konfiguration den Zeitstempel der
`sdkconfig` vom 2026-12-05. Die Source-Bindung stammt aus dem Buildlauf.
Die Evidenz gilt für den geprüften PR-HEAD und beruht auf lokalen,
unversionierten Dateien. GitHub-CI war für #226 nicht ausgelöst. Für
diesen Nachtrag wurde kein neuer Build ausgeführt. Die ESP-IDF-Voreinstellung
erklärt die Werte. Die versionierten `sdkconfig.defaults` und
`sdkconfig.defaults.release` setzen keine Watchdog-Option.

| W5-Objekt | Vorhandener Mechanismus (Repo, digital) | Stand |
|---|---|---|
| Sensorerfassung (DS18B20-Task) | eigene Task (`ds18b20_sampler_task.cpp`); Frische über das Probenalter der Sensorqualität und des Thermalschutzes; kein Task-Watchdog-Eintrag | Frische belegt, Task-Überwachung nicht nachgewiesen |
| Regelaufgabe (Hauptschleife `app_main`) | läuft in der Hauptschleife; kein Task-Watchdog-Eintrag; der Request-Watchdog erkennt nur bei laufender Schleife (Befundbericht B2-F2a, 3.) | unabhängige Überwachung nicht nachgewiesen |
| Sicherheits-/Fehleraufgabe | keine eigene Task; läuft im Anwendungsaufruf (Interlock, Thermalschutz) | unabhängige Überwachung nicht nachgewiesen |
| Aktoranforderungs-Watchdog | Planner (F3/F4 belegt, 8.1) | vorhanden |
| Persistenzaufgabe (soweit lauf-kritisch) | keine eigene Task; Coordinator-Zustände im Anwendungsaufruf | Task-Überwachung nicht nachgewiesen |
| Hauptsystem / Task-Watchdog | nur ESP-IDF-Voreinstellung (Idle-Tasks, kein Panic), versionsseitig nicht konfiguriert | **Abdeckung von W5 nicht nachgewiesen**; ob die Voreinstellung eine blockierte oder festhängende Hauptschleife erkennt und wie das Ausgangsverhalten ist: nicht untersucht, `NOT_RUN`, **F** |

Das ist eine digitale Bestandsaufnahme. Sie sagt nichts über Eignung oder Zielverhalten; die unabhängige Überwachung bleibt ein ausdrücklich offener Punkt (W5 gilt unverändert; Umsetzung und Nachweis offen).

### 8.5 Verbleibend zum Abschluss von PR #226

Dieser Abschnitt dokumentiert den damaligen Stand. Die digitale Umsetzung
des Anzeige- und Ack-Befunds für beide Codes steht in §9.

- **Nachweislücken / Restnachweise:** Akkumulator im integrierten Aufbau; Kette Planner-Feedback → Integralsperre im Watchdog-Fall; Feedback `Rejected` und unveränderte laufende Basis bei F2 in der Kette; Ack in der Anwendung (erst nach Umsetzung der Ack-Semantik prüfbar) und erneuter Boot nach Trip integriert; Nachvollziehbarkeit der Ursache im Anwendungspfad (F1 und F3); Latenzgröße R-a (C3); W5 (Task-Überwachung; profilgebundene Effektivkonfiguration für PR #226 in §8.4 referenziert).
- **Festgestellte Vertragsabweichung:** eine, siehe 8.3 (Anzeige-, Ack- und Nachvollziehbarkeitssemantik der FaultCode-Matrix für `SafetySensorUnavailable` und `ActuatorRequestWatchdog` im Anwendungspfad nicht umgesetzt). Keine Abweichung bei Gate, Peltier AUS, Außenlüfter-Nachlauf und Latch/Reset-Verhalten im gezeigten Umfang. Eine Änderung eines Vertrags oder Fehlerpfads wäre ein gesonderter, begründeter Entscheid; es wird keiner vorweggenommen.
- **Delta:** keines beantragt. Die im V2-Plan vorgesehene minimale Variante M2 (lesende Projektion des bereits berechneten Interlock-Codes in die vorhandene Diagnosebeobachtung) würde die Beobachtbarkeit schließen, bräuchte eine gesonderte Freigabe, änderte das Image (Hash, `G-T`) und gälte **nicht** als vollständige Vertragserfüllung (Anzeige/Ack bleiben offen). Anzeige und Ack sind M3, M4 die unabhängige Überwachung; beide sind ausgegrenzt und bleiben offene Klasse-A-Punkte.
- **Fachperson:** Eignung der unabhängigen Überwachung, Sicherheitsangemessenheit der Reaktionen, Erkennungsdauer, Innenlüfter-Fehlerstrategie, reale Brückenwirkung.


## 9. M3 – digitale FaultCode-Integration

[PR #227](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/227),
Ownerfreigabe des [Plans Rev. 2](../tasks/issue-35-r1-faultcode-presentation-plan.md)
auf `0404c789c1c46f114deaaf977ebb9fc9a1a7c404`. Der Owner hat PR #227 am
2026-12-08 auf `8f29a8bcd8e4d019d7468823e19456f7f7ce5923` gemergt. Den
Stand nach dem Merge zeigt [§9.3](#93-stand-nach-merge-von-pr-227).

- **Ursachen:** Der Interlock gibt seine bereits berechnete Maske an die
  Anwendung weiter. Die Beobachtung ergänzt im Auslösetick das Watchdog-Bit
  aus dem bereits gesetzten Planner-Latch. Das Gate-Feld bleibt das Urteil
  vor dem Planner. Die lokale Statusseite zeigt beide aktiven Codes separat.
  In der Diagnoseseite bleiben ihre Ursachen und Ack-Zustände nachvollziehbar.
- **Quittierung:** Nur die aktive, am getroffenen Ziel erfolgreich
  dargestellte Episode kann quittiert werden. Der bestehende Render-Key
  bestätigt das Ziel. Die Anwendung prüft die Episode erneut unter dem
  Serializer. Die Episoden und der Ack-Zustand werden in festen RAM-Feldern
  geführt. Beobachteter Wegfall oder fehlende Beobachtung beenden die Episode,
  auch zwischen zwei UI-Refreshs. Lifecycle, Gate, Planner-Latch und
  Persistenz bleiben durch Ack unberührt.
- **Trial-Diagnose des neuen Softwarestands:** `a` trägt das bisherige
  Alter in Millisekunden, `f` ist die vierstellige Hex-Maske
  (`0x0020` Sensor, `0x0040` Watchdog). Die beiden 256-B-Puffer nehmen
  auch die Maximalzeilen mit NUL vollständig auf (Zustand 255 B und Detail
  252 B ohne NUL). Das historische C1-Image und seine Zeilen behalten ihre
  eigene Artefaktbindung und das damalige Format.

### 9.1 Gezielte Nachweise

Geprüfter Produkt- und Teststand `bcdaa46d98ca105766a0af47a5f26348b7814c22`.
Die [Akzeptanzzeilen SIM-35-05 bis SIM-35-07](../ACCEPTANCE_TESTS.md)
verknüpfen den Nachweis mit den produktiven Pfaden.

- **Host, 509/509 Fälle in neun Suiten.** `pio test -e native` mit
  den Filtern `test_actuation_interlock`, `test_r1_control_chain_integration`,
  `test_fermentation_ui_models`, `test_local_touch_ui`,
  `test_renderer_boundary`, `test_ui_steady_state_allocations`,
  `test_r1_trial_profile_and_commands`, `test_web_application_routes`
  und `test_press_dispatcher`. Die Host-Kette weist F1–F4,
  gleichzeitige Ursachen, getrenntes Ack, unveränderte Persistenz- und
  Sink-Aufrufe durch Ack sowie einen fail-closed Host-Neustart nach.
  Im produktiven Touch-Pfad scheitert der Quittierungsversuch bei neuer
  Episode im Snapshot bis zur erfolgreichen Darstellung und neuen
  Druckkante. Zwei aktive Zeilen haben im stabilen UI-Schritt null
  Allokationen und keinen Redraw.
- **Layout:** Versioniertes Host-LVGL-Replay aus
  [#222](issue222/EVIDENCE.md) mit dem erweiterten Textinventar:
  1872 feste Texte, darunter die neuen Status- und Diagnosezeilen in
  DE/EN/ES, sowie die bestehenden Raster-, Renderfehler- und
  Steady-State-Prüfungen bestanden.

### 9.2 Gezielter Ressourcenvergleich

Lokale ESP-IDF-v6.1-Builds auf Produktstand `bcdaa46` mit
`scripts/build_esp_idf_profiles.py release` und `scripts/build_r1_control_trial.py`.
Vergleich mit dem #226-Release aus §8.4 und mit dem gebundenen
[#224-Trial-Artefakt](R1_C1_GATE_PACKAGE.md#1-artefaktbindung-builder-nachweis-nicht-geflasht).
Die effektive `sdkconfig` stimmt je Vergleichspaar bytegleich überein.
Flash, DRAM und IRAM stammen aus `esp_idf_size --format json2` auf den Map-Dateien.
Die neuen lokalen Builds dienen dem Ressourcenvergleich.

| Größe in B | Release Basis → M3 | Trial Basis → M3 |
|---|---:|---:|
| App-Datei | 1 828 464 → 1 831 216 (+2 752) | 1 859 632 → 1 862 480 (+2 848) |
| Flash gesamt | 1 828 340 → 1 831 096 (+2 756) | 1 859 508 → 1 862 360 (+2 852) |
| DRAM statisch | 93 495 → 93 495 | 94 015 → 94 015 |
| IRAM | 101 991 → 101 991 | 104 963 → 104 963 |

DWARF-Zielgrößen beider Profile: `ActuationObservation` 120 → 120 B
(Vertrag ≤ 192 B), `ControlChain::Diagnosis` 176 → 176 B und
`ControlChain` 1216 → 1216 B (einmal je Kette im Heap).
Die statischen Trial-Zeilenpuffer bleiben bei zweimal 256 B.
`PresentationState` wächst von 6 auf 20 B. `FermentationApplication`
wächst von 3680 auf 3728 B, `ScreenRenderKey` von 200 auf 208 B und
`UiRenderGate` von 1168 auf 1200 B. Application und Render-Gate liegen
im `app_main`-Stackrahmen.

Die Xtensa-`entry`-Rahmen aus dem ELF ergeben für `app_main` 8992 → 9072 B
(Release) und 9232 → 9312 B (Trial), für `processWorkspaceTouch` in
beiden Profilen 2576 → 2592 B und für `updateProductUi` 848 → 848 B.
Die Trial-Funktion `Harness::logStatus` wächst von 688 auf 704 B.
Die Rahmenwerte sind Einzelgrößen, keine gemessene Stackreserve.
Ressourcenverhalten am Gerät, C1 und Pre-Ready sind `NOT_RUN`.
`ACTUATOR_RELEASE=NO`, `C2=BLOCKED`. M4, B4, V1 und die fachliche
Eignungsbeurteilung bleiben offen.

### 9.3 Stand nach Merge von PR #227

Merge `8f29a8bcd8e4d019d7468823e19456f7f7ce5923`, geprüfter PR-HEAD
`6b8f24aefb9e7e9f8cfe8ecb546cd218fdb53666`. Der Independent Full Review
endete mit `OPEN_BLOCKERS=0`. Der kanonische Pre-Ready-Lauf auf diesem HEAD
ergab `PRE_READY_HOST_GATES=PASS` (2.005/2.005 native Tests),
`PRE_READY_ESP_GATES=PASS` (`esp32_bringup`, `esp32_release`) und
`pre-ready/local=success`. GitHub-CI war für #227 nicht ausgelöst. Für diesen
Nachtrag wurde kein neuer Build und keine Geräteprüfung ausgeführt.

Abgleich mit den Restnachweisen aus [§8.5](#85-verbleibend-zum-abschluss-von-pr-226).
§8.5 bleibt als damaliger Stand unverändert.

| Punkt aus §8.5 | Stand nach #227 | Beleg |
|---|---|---|
| Festgestellte Vertragsabweichung: Anzeige-, Ack- und Nachvollziehbarkeitssemantik für `SafetySensorUnavailable` und `ActuatorRequestWatchdog` im Anwendungspfad | digital/Host geschlossen; Geräteprüfung `NOT_RUN` | §9, §9.1; `SIM-35-05` bis `SIM-35-07` |
| Ack in der Anwendung | digital/Host geschlossen: Ack je Code nur für die erfolgreich dargestellte, aktive Episode; ohne Wirkung auf Gate, Lifecycle, Persistenz und Sink | `SIM-35-06` |
| Erneuter Boot nach Trip, integriert | teilweise: Host-Neuaufbau der Anwendung nach Trip startet fail-closed (kein Watchdog-Latch, Watchdog-Code weder aktiv noch quittiert, Interlock nicht `Allowed`, Peltier aus); Boot am Gerät `NOT_RUN` | `SIM-35-06` (`test_m3_ack_is_independent_and_watchdog_survives_until_rebuild`) |
| Nachvollziehbarkeit der Ursache im Anwendungspfad (F1, F3) | digital/Host geschlossen: F1 zeigt den Sensorfehler, F3 den Latch im Auslösetick; Maske in der periodischen Kettendiagnose | `SIM-35-05`, `SIM-35-07` |
| Akkumulator im integrierten Aufbau | offen | – |
| Kette Planner-Feedback → Integralsperre im Watchdog-Fall | offen | – |
| Feedback `Rejected` und unveränderte laufende Basis bei F2 in der Kette | offen | – |
| Latenzgröße R-a (C3) | offen | – |
| W5 (Task-Überwachung) und M4 (unabhängige Überwachung) | offen | – |

Weiter offen bleiben B4 (produktiver Rücksetzpfad), V1 (E1/OE1,
Impulsgrenze, Innenlüfter-Nachlauf, Umsetzungsfreigabe Schnitt 3) und die
fachliche Eignungsbeurteilung. Eine V2-Konformität insgesamt ist damit nicht
belegt. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`.
Die C1-Basisdokumente und die gebundene C1-App-Datei bleiben unverändert.


## 10. Plan #234 (PR #235): digitale Nachweise V2/V1-vorbereitend und W5/M4-Entscheidungsgrundlage

Grundlage: [Plan #234 Rev. 3](../tasks/issue-234-r1-c1c2-decision-package-plan.md) (freigegebene SHA `30abcc3779db7f2cd9a24d31e65fe73ed9ac371f`), Slices I1, I2, I4. Es wurden **nur Tests und
Dokumente** geändert; Produktcode, Schutzfunktion, Werte und Geräte sind unberührt. Alle Zahlen in den Tests sind **Testeingaben, keine Vorschläge**. Die Aussagen sind die technische
Bewertung durch den Builder, **nicht** die fachliche Sicherheitsbeurteilung, und lockern keinen Vertrag. Ausführung: gezielte Host-Läufe `pio test -e native` je Testgruppe (kein
Pre-Ready, kein Gate-Nachweis); Gerät und Build `NOT_RUN`.

### 10.1 V2-digital in der Kette (I1)

Tests in `test_r1_control_chain_integration` (Kette Regler → Planner → Treiber → Mocks, Testzugriff liest Planner- und Reglerzustand; keine Produktionsschnittstelle):

| Nr. | Test | Art | Aussage |
|---|---|---|---|
| V2-1 | `test_v2_i1_f2_arrival_rejection_writes_rejected_feedback_and_keeps_base` | (i) | Ankunftsablehnung (`StaleOnArrivalWatchdog`) schreibt das Planner-Feedback `Rejected` (Vorbedingung: vorher nicht `Rejected`); die laufende Basis `lastNewRequestAcceptedAtMonotonicMillis` ist unverändert; kein Latch |
| V2-2 | `test_v2_i1_trip_discards_the_accumulator_and_locks_the_integral` | (i); „gehalten, nicht zurückgesetzt“ (ii) | für F2 (Gate zu) und F3 (Watchdog-Trip, Latch): `Rejected` erreicht den Regler; der Integralanteil wächst in den Folgeticks nicht (Vorbedingung: positiv, Regelabweichung bleibt positiv); er bleibt auf dem Wert vor dem Ereignis stehen (gepinnt, kein Vertragssatz) |
| V2-3 | derselbe Test | (i) | der Akkumulator ist nach dem Ereignis 0 (Vorbedingung: vor dem Ereignis > 0) und bleibt es |
| V2-5 / R-c | `test_v2_i1_r_c_open_gate_without_demand_never_trips_the_watchdog` | (i) | offenes Gate und Auswertung mit Request-Richtung `Idle`, Quote 0 und Planner-Grund `NeutralIdle` (kein Bedarf): über viele Watchdog-Perioden kein Latch, die Basis rückt fort. `acceptedCommand` ist in diesem Zustand leer und die Bedarfsklasse `NoValidRequest` nicht beobachtbar; sie wird nicht behauptet. Der Befund ersetzt die Formulierung „Phase A nimmt auch eine `NoValidRequest`-Auswertung an“ aus §8.2 nicht, belegt aber nur den beobachteten Zustand |

Ergebnis des gezielten Laufs: `test_r1_control_chain_integration` vollständig bestanden. **Gegenprobe (V2-2):** mit vorübergehend entferntem Sperrzweig im Regler
(`allowPositiveIntegration` bei vorhandenem Feedback stets wahr; nicht committet, Quelle wiederhergestellt) schlägt der Test fehl. V2-1, V2-3 und die Latch-Aussagen stützen sich auf Planner-Verhalten,
das bereits auf Planner-Ebene belegt ist; der Mehrwert ist die Bestätigung in der integrierten Kette.

**Erreichbarkeit (V2-5, Befund):** R-a (Ankunftslatenz) ist im Produktpfad strukturell erreichbar (Code-Lesen §8.2; Mechanismustest `test_v2_p3_…`); die **Größe** der Latenz im Produkt ist
unbekannt (Messgröße C3) und nur am Gerät messbar (`NOT_RUN`, V2-7). R-b (Kontextabweichung): im Produktpfad kein Weg gefunden (§8.2, Code-Lesen), nicht durch einen Test belegt, weil keine
Erzeugungsmöglichkeit besteht; es entsteht deshalb **kein** Produktionscode. R-c löst nicht aus (Test oben). Damit bleibt: F3 ist im Produkt über R-a erreichbar, ob und wie oft, ist offen.
Eine Vertragsabweichung wurde in I1 **nicht** festgestellt.

Weiter offen (nicht Teil von I1): V2-4 (Ack/Boot am Gerät), V2-6 (Effektivkonfiguration je HEAD, wird in I8 erhoben; Plan Rev. 7: im reduzierten PR-Umfang nur als Beobachtung, V2-6 bleibt offen), V2-7, V2-9, V2-10 und die Frage, welche V2-Lücken Vorgänger von `G-P2` sind (Fachperson, O-8).
Eine V2-Konformität insgesamt ist nicht belegt.

### 10.2 V1-vorbereitend: Run-Checkpoint-Decoder (I2, B1-F2)

`test_checkpoint_decoder_rejects_structurally_invalid_planner_snapshot` in `test_run_checkpoint_codec` manipuliert die Nutzlast direkt (Layout-Vorbedingungen und Positivkontrolle geprüft) und
belegt für P8: ein Planner-Satz mit `minimumOnMillis = 0` und einer mit nicht endlichem Schwellwert werden mit `InvalidWireValue` und ohne Snapshot abgelehnt; der Writer (P6) schreibt den Satz nicht.
**Befund zur Struktur:** die Ablehnung im Decoder ist zweistufig (`readOptionalActuatorPlannerParameters` und die Snapshot-Validierung `run_persistence_contract.cpp`, beide über
`classifyActuatorPlannerParameters`). Fällt die Lesestufe allein weg, bleibt der Test grün (Gegenprobe); fallen beide Stufen weg, schlägt er fehl (Gegenprobe; Quellen jeweils wiederhergestellt, nicht committet). Der Fall „nur Snapshot-Validierung entfernt“ wurde nicht einzeln geprüft. Der Test belegt daher
das beobachtbare Verhalten des Decoder-Pfads, nicht jede Stufe einzeln. Ergebnis: `test_run_checkpoint_codec` 39 von 39 bestanden. Es werden keine Zahlen gesetzt; eine neue Pfadinventur P1–P11 wurde in I2 nicht
durchgeführt; über B1-F2 hinaus ist keine weitere belegte Testlücke aufgenommen. B1-F1 (keine firmwarefeste Grenze) bleibt offen und ist Gegenstand von I3.

### 10.3 W5/M4: Entscheidungsgrundlage (I4; Beobachtungen, keine Eignungsaussage, nichts ausgeführt)

Quellen: Code (Stand dieses Branches), `components/esp_system/include/esp_task_wdt.h`, `Kconfig` und `docs/en/api-reference/system/wdts.rst` im Checkout ESP-IDF `v6.1.1`, `SYSTEM_SAFETY_AND_RECOVERY`.
W5 gilt unverändert (§7.1); es steht **nicht** die Geltung zur Auswahl.

| W5-Bereich | Code-Anker | Heutiger Mechanismus | Nachweisstand |
|---|---|---|---|
| Sensorerfassung | `lib/device_platform_esp_idf/src/ds18b20_sampler_task.cpp` (eigene Task, `xTaskCreatePinnedToCore`, Schleife mit `vTaskDelay`) | Frische über Probenalter; nicht im TWDT abonniert | Frische belegt; Task-Überwachung nicht nachgewiesen |
| Regel- und Sicherheits-/Fehleraufgabe | kein eigener Task: `application.update()` in der `for (;;)`-Hauptschleife von `main/app_main.cpp` (Task „main“), je Durchlauf `vTaskDelay(kCooperativeYieldTicks)` | keine Task-Überwachung | nicht nachgewiesen |
| Persistenzaufgabe („soweit für den Lauf kritisch“) | kein eigener Task; Persistenzkoordination im Anwendungsaufruf derselben Hauptschleife | keine Task-Überwachung | Einordnung, was laufkritisch ist, ist fachlich (O-7 a), nicht vorgenommen |
| Aktoranforderungs-Watchdog | Planner (#23) | vorhanden | F3/F4 belegt (§8.1, §10.1) |
| Hauptsystem | historisch §8.4 (Source-HEAD `898e228`, v6.1): TWDT 5 s mit Idle-Tasks, `CONFIG_ESP_TASK_WDT_PANIC` nicht gesetzt, IWDT 300 ms, Bootloader-WDT 9000 ms; **aktuell** nur belegt, dass die versionierten `sdkconfig.defaults*` keine Watchdog-Option setzen (Suche in `main`, `lib`, `sdkconfig.defaults*`, `CMakeLists.txt`, `platformio.ini`: kein `esp_task_wdt_*`-Aufruf, keine `TASK_WDT`/`INT_WDT`-Option); die Projekt-`sdkconfig` ist git-ignoriert und kein Nachweis | ESP-IDF-Voreinstellung | historisch belegt, **aktuell erst in I8** am Build zu erheben |

Weitere Beobachtung: `EspResetCauseSource` bildet die Reset-Ursachen (u. a. `ESP_RST_TASK_WDT`, `ESP_RST_INT_WDT`, `ESP_RST_PANIC`) ab; ausgewertet werden sie im Anwendungscode nach Suche
nur für Anzeigetext (`fermentation_ui_text.cpp`). Eine Reaktion der Sicherheitslogik auf die Reset-Ursache wurde nicht gefunden.

**Herstellerfakten (v6.1.1, im Checkout gelesen):** Der TWDT abonniert beim Start die Idle-Tasks (je Kern, `CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0/1`); weitere Tasks per
`esp_task_wdt_add`, beliebige Nutzer per `esp_task_wdt_add_user`/`esp_task_wdt_reset_user`; abonnierte Tasks müssen `esp_task_wdt_reset` aufrufen. Bei Timeout wird standardmäßig nur eine
Warnung mit Backtrace ausgegeben; ein Panic samt Reset folgt nur mit `CONFIG_ESP_TASK_WDT_PANIC` (Voreinstellung `n`).

**Herleitung (nicht getestet, `NOT_RUN`):** Die Hauptschleife yieldet in jedem Durchlauf. Eine logische Blockade innerhalb eines weiter yieldenden Durchlaufs erkennen die Idle-Task-Abonnements
nicht; eine nicht yieldende Schleife erzeugte nur Warnung und Backtrace, also keine Sicherheitsreaktion im Sinn von `SYSTEM_SAFETY` („Peltier sofort AUS, dann Lüfterreaktion“). Daraus folgt keine
Eignungsaussage und keine Konfigurationsempfehlung. Die Voreinstellung zu belassen ist **keine** Erfüllung von W5, sondern der heutige Lückenstand.

**Optionenübersicht ohne Empfehlung (Gegenstand O-7 a bis d; keine Werte):**

| Option | Wirkung (aus Herstellerfakten) | Gegenstand der Beurteilung |
|---|---|---|
| (1) Zustand belassen | Warnung/Backtrace bei Nicht-Yield; keine Überwachung der Aufgaben | wäre die ausdrücklich zu entscheidende Nichterfüllung; Lücke bliebe |
| (2) Aufgaben im TWDT abonnieren (`esp_task_wdt_add` / `_add_user`) mit Reset an definierten Stellen | Aufgabenbezogene Erkennung | welcher Bereich, welcher Fortschrittsnachweis „gesund“ ist, ist fachlich (O-7 a) |
| (3) Timeout mit Panic/Reset (`CONFIG_ESP_TASK_WDT_PANIC` oder `trigger_panic`) | Reset statt Warnung | Verhältnis zu „kein automatischer Neustart als erste Reaktion“ (O-7 b); unbekannter Ausgangszustand im Reset `HW-33-02` (O-7 c) |
| (4) andere Gestaltung durch die Fachperson | – | O-7 d (Gate-Relevanz) |

Die Umsetzung (I5) wird erst nach den Eingaben O-7 a bis d als Plan-Delta geplant. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`.


## 11. B4: Entscheidungsgrundlage zum produktiven Rücksetzpfad (I6; Beobachtungen, nichts ausgeführt)

Grundlage: [Plan #234 Rev. 3](../tasks/issue-234-r1-c1c2-decision-package-plan.md) §7.4 (freigegebene SHA `30abcc3779db7f2cd9a24d31e65fe73ed9ac371f`). Dokumentation; weder Code noch Test noch
Vertrag wird geändert, keine Anforderung für einen neuen Pfad wird festgelegt.

### 11.1 Drei Ebenen (getrennt geführt)

| Ebene | Inhalt (Quelle) | Status |
|---|---|---|
| **A. Geltende #24-R1-Verträge** | `SAFETY_AND_FAULTS` (verbindlicher #24-R1-KISS-Interlockvertrag): in #24 kein generischer persistenter Safety-Latch, kein Restart-Zähler, kein Resetzeitfenster, **keine Service-PIN-Pflicht**, keine automatische `SAFETY_RECOVERY`-Gegenrichtung; Ack ist Anzeige und löscht weder Ursache noch Gate; jeder Boot validiert neu. `ACTUATOR_TIMING` („Issue #24 Release-1-Grenze“): Watchdog-Latch ist RAM-Latch je Boot; Reset im selben Boot nur über `applyExternalWatchdogFaultReset()` mit frischer Evidenz und explizitem Pfad; neue Request oder Ack löschen nicht; Reboot startet erneut all-off. `SYSTEM_SAFETY_AND_RECOVERY` (`SAFE_BOOT`): „Service-PIN ist kein #24-R1-Vertrag“ | geltend, unverändert; die drei Stellen sind untereinander **konsistent**; die Lesart des Satzes „Ein Neustart ist kein Fehlerreset“ (`SAFETY_AND_FAULTS`, „Grundsaetze“) ist offen ([Plan #234 §8.9](../tasks/issue-234-r1-c1c2-decision-package-plan.md), Q-A) |
| **B. Trial-Semantik** | Trial-Plan §7: Thermal-Latch flüchtig; Rearm = Neustart plus erneutes `thermal set`; Parameter nie persistent; ein produktiver Service-PIN-Reset mit Stabilitätsprüfung ist nicht Teil des Trials | geltend für den Trial, unverändert |
| **C. Historische Legacy-Regeln** | `SAFETY_AND_FAULTS` „C2-Legacy/Future – historische Vierklassenbeschreibung, nicht #24-R1“: unter anderem Fehler zurücksetzen mit mehreren Bedingungen und Service-PIN-Berechtigung, persistente Latches, automatische Wiederfreigaben; „kein #24-R1-Vertrag“ | historisch, nur referenzierbar, **kein** R1-Vertrag |

### 11.2 Vorhandene Mechanik (Code-Lesen)

- `ActuatorPlanner::applyExternalWatchdogFaultReset` wird im Code ausschließlich intern von `ActuationInterlock::resetRequestWatchdog` aufgerufen; der **produktive Einstieg** in den
  Interlock-Reset fehlt (kein Aufrufer außer Tests).
- `ActuationInterlock::resetRequestWatchdog` (`actuation_interlock.cpp:252–276`) löscht den Watchdog-Latch im selben Boot nur, wenn der Planner passt, ein Latch besteht, die explizite
  Aktivierung vorliegt und Bootvalidierung, Planner-Evidenz, frische Konfigurations- und Sensorevidenz, Thermalschutz `Ok`, validierte Persistenz mit bekanntem, nicht-SAFE_BOOT-Ladestatus und
  vertrauenswürdigem Koordinatorzustand gegeben sind und eine frische Auswertung genau `ActuatorRequestWatchdog` liefert; danach `applyExternalWatchdogFaultReset`.
- **Produktive Aufrufer:** keine. In `lib/` und `main/` besteht kein Aufruf von `resetRequestWatchdog` außerhalb seiner Definition, und `applyExternalWatchdogFaultReset` wird nur von ihm aufgerufen;
  Aufrufer sind Tests (`test_actuation_interlock`, `test_actuator_planner`, `test_r1_trial_profile_and_commands`).
- **Thermal-Latch:** `ThermalSafetySupervisor` (`thermal_safety.hpp`): „latched: the latch is cleared only by a restart (volatile)“; es gibt keinen produktiven Rücksetzpfad.
- **Neustart:** In `main/` und `lib/` wurde `esp_restart` nur in `main/issue_90_slice7_harness.cpp:621` gefunden (ob dieses Harness in einem Profilbuild gelinkt wird, wurde nicht geprüft). Der
  Neustart als Rücksetzen ist damit durch Strom-/Hardware-Reset oder externe Auslösung gegeben, nicht durch einen Produktpfad.
- Nachgewiesene Reset-Eigenschaften: Latch bleibt bis zum expliziten Reset, neue Auswertungen löschen ihn nicht (§8.1, `test_v2_p3_…`); Reset-Voraussetzungen und RAM-Natur auf Interlock-Ebene
  (`test_watchdog_reset_requires_fresh_evidence_and_is_ram_only`); Neuaufbau der Anwendung nach Trip startet fail-closed (§9.3, `SIM-35-06`). Neustart am Gerät: `NOT_RUN`.

### 11.3 Befund

Der fehlende Aufrufer und der fehlende Thermal-Rücksetzpfad sind mit Ebene A und B vereinbar: Rücksetzen geschieht per Neustart; für den Watchdog-Latch besteht im selben Boot zusätzlich der
explizite Planner-Pfad (Ebene A) ohne produktiven Aufrufer. Es ist **kein** Defekt und **keine** Vertragsabweichung festgestellt.

### 11.4 Offene Anforderung (getrennt, Gegenstand O-9 a/b)

Ob ein **neuer** produktiver #35-Rücksetzpfad in R1 benötigt wird und welche Anforderung (Auslöser, Berechtigung, Vorbedingungen, Vorgängerrolle gegenüber C2/Produktbetrieb) er erfüllen müsste,
ist **nicht definiert**. Dieser Abschnitt schafft keinen Rücksetzvertrag und keine Implementierung; die Ebenen A bis C werden nicht vermischt.

**Optionen (nicht gewählt, nicht empfohlen):** (1) kein neuer produktiver Pfad; Rücksetzen bleibt der Neustart gemäß Ebene A/B; ein Nichtbedarf müsste vom Owner ausdrücklich entschieden werden
(F-3), Software nur Dokumentation und Nachweis des Neustartverhaltens. (2) Ein neuer Pfad mit einer erst festzulegenden Anforderung (Plan-Delta I7). (3) Andere Gestaltung durch die Fachperson.
`ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`.


## 12. Entscheidungsgrundlage I3/I5 aus Software- und Regelungssicht

**Zeitstand:** §§12.1–12.5 sind die Entscheidungsgrundlage vor dem Owner-Workshop vom 10.12.2026. Die danach entschiedenen Richtungen und nicht freigegebenen Vertragsvorschläge stehen in [Plan Rev. 6 §9](../tasks/issue-234-r1-c1c2-decision-package-plan.md#9-rev-6--workshopentscheide-und-vertragsvorschläge-10122026); aktuelle gezielte Restnachweise stehen in §12.7 und §12.8; offene fachliche Nachweise bleiben offen.

Grundlage: [Plan #234 Rev. 4](../tasks/issue-234-r1-c1c2-decision-package-plan.md) (freigegebene SHA `fde9d44a6485d8428cd5076435079fea23a8e2aa`) §7.5, §8.3, §8.4. Code-Lesen und Herstellerdokumentation (ESP-IDF v6.1.1);
nichts ausgeführt, kein Code geändert. „Software-Präferenz“ bezeichnet die technische Einschätzung des Builders; sie ist **keine** Sicherheits- oder Eignungsbeurteilung und ändert keine Anforderung.
Es werden keine Zahlen vorgeschlagen.

### 12.1 I3: Einordnung der Planner-Parameter

| Parameter | Heute strukturell (`classify`) | Firmwarefeste Grenze laut SSOT | Einordnung (Zweck laut SSOT) | Eigene Zahl nötig |
|---|---|---|---|---|
| Polaritäts-Totzeit | > 0 | Untergrenze, ausdrücklich | **Schutz** („darf durch keine Einstellung unterschritten werden“) | Untergrenze |
| Schaltfenster | > 0, ≤ 2^53 | „innerhalb firmwarefester Grenzen“ | Untergrenze **Schutz** („nicht … faktisch zu hochfrequentem Peltier-PWM“); Obergrenze Regelung („freigegebener Bereich“) | Unter- und Obergrenze |
| Mindest-Aus | > 0 | „innerhalb firmwarefester Grenzen“; Phase 7B nennt Untergrenzen | **Schutz-nah**; ein Zweck ist nicht ausdrücklich genannt | Untergrenze (Lesart, zu bestätigen) |
| Außenlüfter-Nachlauf | > 0 | Mindest- und Maximalgrenze, ausdrücklich | **Schutz** (Minimum: „Abfuhr vorhandener Wärme“) | Mindest- und Maximalgrenze |
| Mindest-Ein | > 0, ≤ Schaltfenster | „innerhalb firmwarefester Grenzen“, ohne Richtung | **Regelung** (keine extrem kurzen Impulse) | Untergrenze, falls diese Richtung bestätigt wird |
| Akkumulator-Kappe (L2) | ≥ Mindest-Ein | „feste Obergrenze, nicht unbegrenzt wachsend“ | **Regelung** | keine eigene (12.2) |
| Gegenrichtung (Quote, Dauer) | (0, 1] bzw. > 0 | keine | **Regelung** | keine |
| Request-Watchdog-Zeit | > 0 | keine | Überwachungsparameter, aus Zyklus und Latenz abgeleitet (W4) | keine in I3 (Hinweis unten) |
| Innenlüfter-Nachlauf | keine (0 zulässig) | keine genannt | **Prozess/Komfort** | keine (O-4 zu bestätigen) |

Hinweis außerhalb von I3: eine beliebig große Request-Watchdog-Zeit ist strukturell zulässig und macht dessen Erkennung praktisch wirkungslos. Der Vertrag verlangt dort keine firmwarefeste Grenze; das bleibt bei
der offenen Erkennungsdauer (V2-9, Fachperson) und wird nicht als neue Anforderung eingeführt.

### 12.2 I3: Was die Software ohne neue Zahlen abdeckt

- **Folgegrenzen aus bestehenden Relationen** (gelten nur, wenn die jeweilige Ausgangsgrenze existiert): Schaltfenster-Obergrenze begrenzt Mindest-Ein nach oben; Mindest-Ein-Untergrenze begrenzt die Kappe nach unten.
- **Algorithmische Beobachtung zum Akkumulator (Code-Lesart, Induktion; kein Vertragsnachweis):** es gibt genau eine Gutschriftstelle (`startFreshWindow`), und sie wird nur bei einer Anforderung **unter** Mindest-Ein erreicht; bei Erreichen von Mindest-Ein
  wird genau ein Mindest-Ein abgezogen; alle übrigen Zugriffe setzen zurück. Damit gilt nach jedem Fenster Akkumulator < Mindest-Ein, zwischenzeitlich < 2 × Mindest-Ein, unabhängig vom Kappenwert. Zum damaligen Stand fehlte ein eigener Test; neue gezielte Tests und die Korrektur der Annahmen stehen in §12.7. Die Beobachtung ersetzt die
  Vertragsanforderung „feste Obergrenze“ nicht.
- **Vertragslesart zur Kappe unter L2 (noch zu bestätigen):** als firmwarefeste Begrenzung käme die Relation **Kappe ≤ Schaltfenster** statt einer eigenen Konstante in Betracht. Sie erbt die numerische Obergrenze des Schaltfensters, ist mit `Kappe ≥ Mindest-Ein` verträglich und
  braucht keine zusätzliche Zahl. Ob sie die Vertragsanforderung erfüllt, ist offen (E-3, L2-Qualifikation).
- **Mechanismus:** das vorhandene Muster `kThermalSafetyMin…/Max…` (`thermal_safety.hpp`, `constexpr` plus Prüfung) in `classifyActuatorPlannerParameters`. Kein neuer Zustand, kein Schema, 0 B DRAM, 0 B Heap, kein zusätzlicher Stackbedarf
  erwartet (Vergleich in I8).

Wird diese Lesart bestätigt, bleiben **bis zu sieben Zahlen**: Totzeit-Untergrenze, Schaltfenster-Unter- und -Obergrenze, Mindest-Aus-Untergrenze, Mindest-Ein-Untergrenze, Außenlüfter-Nachlauf-Minimum und -Maximum.

### 12.3 I5: technische Abdeckung je W5-Bereich

Maßstab ist `SYSTEM_SAFETY_AND_RECOVERY`, „Getrennte Ueberwachung“. Ein gemeinsam überwachter Schleifenfortschritt ist **nicht** schon eine getrennte Überwachung der einzelnen Verantwortlichkeiten, und frische Proben sind **nicht** schon ein
Nachweis des Fortschritts der Sensoraufgabe. Hier steht nur die technische Abdeckung; die fachliche Eignung ist eine eigene Frage.

| W5-Bereich | Heute erkannter Ausfall | Nicht erkannter Ausfall | Wovon die Erkennung abhängt | Vorhandener Nachweis |
|---|---|---|---|---|
| Sensorerfassung | ausbleibende neue Proben (Sampler oder Bus steht): der Erfassungszeitstempel bleibt stehen, bei Überschreitung von `maxStaleAgeMs` wird die Rolle `Failed` (Korrektur/Hostnachweis §12.7) (zusätzlich Probenalter des Thermalschutzes), Gate zu, Peltier aus | Zustand der Sampler-Task selbst (z. B. Teilfunktionen hängen, während Proben weiter erscheinen); Ausfall einer für die aktuelle Regelart nicht benötigten Rolle | laufende Hauptschleife (die Auswertung findet dort statt), konfigurierte Sensorqualität, Rolle ist für das Gate erforderlich | Code-Lesen; Pipeline-Duplikattest; ausbleibende Publikation in der Kette (`test_v2_p1_…`). Host-Kettentest mit eingefrorenem Probenzeitstempel: §12.7 |
| Regelaufgabe | bei laufendem Planner-Tick: ausbleibende angenommene Auswertungen (Request-Watchdog) | hängende Hauptschleife; Durchlauf ohne Planner-Tick (`tickControlChain()` kehrt ohne Laufzustand oder Zeitquelle früh zurück, ohne die Ausgänge anzusteuern; Fehlerinjektion mit eingeschaltetem Mock-Ausgang reproduziert, §12.7; nach Codeprüfung kein regulärer Produktpfad, §12.8.3) | derselbe Task und derselbe Aufruf, den er überwacht | Host-Tests des Request-Watchdogs; für Hänger keiner |
| Sicherheits-/Fehleraufgabe | keine eigene Erkennung | hängende Schleife; nicht ausgeführte Bewertung bei weiterlaufender Schleife | – | keiner |
| Aktoranforderungs-Watchdog | veraltete oder fehlende Regelanforderung bei offenem Gate | alles, was den Planner-Tick selbst verhindert | laufender Planner-Tick | Host-Tests (§8.1, §10.1) |
| Persistenz (soweit laufkritisch) | gemeldete Persistenzfehler (Peltier aus) | blockierender oder nie ausgeführter Persistenzaufruf | Aufruf kehrt zurück; derselbe Task | Fehlerpfade host-getestet; Fortschritt: keiner |
| Hauptsystem | blockierte Interrupts (Interrupt-Watchdog: laut Herstellerdokumentation standardmäßig Panic, Hardware-Reset als zweite Stufe); ausgehungerte Idle-Task (TWDT: nur Warnung) | wartende oder verklemmte Task bei laufender Idle-Task | Voreinstellung; aktuelle Effektivkonfiguration erst in I8 | historisch (§8.4) |

**Gemeinsame Hauptschleife und blockierte Anzeige oder Webzugriffe:** dieselbe Schleife führt Plattform-, Zeit-, UI-/Anzeige-, Netzwerk- und Diagnosearbeit aus, und `update()` wartet auf den Anwendungs-Serializer, den auch Web-Zugriffe anderer Tasks
nutzen. Ein TWDT-Abonnement dieser Schleife würde also auch dann ansprechen, wenn eine langsame Anzeige oder ein Webzugriff sie länger als die Zeitgrenze aufhält. Der Vertrag verlangt, dass „ein blockierter Webserver, fehlendes WLAN oder eine
langsame Anzeige“ den sicher laufenden Regler nicht unnötig neu startet. Die Verträglichkeit ist **nicht belegt**: dagegen spricht nur, dass der Regler während einer solchen Blockade nicht tickt; die Dauer der Schleifenschritte ist nicht vermessen. **Offene Lücke.**

**Vergleich der Varianten nach tatsächlicher Abdeckung** (Variante S mit eigener Task wird nicht vorgeschlagen; keine zusätzliche Task oder Abstraktion nur wegen der Anzahl der Einträge):

| Variante | Erkennt zusätzlich | Bleibt unerkannt | Getrennte Überwachung belegt | Kosten (Heap, einmalig) |
|---|---|---|---|---|
| **M′** ein Abonnement der Hauptschleife | hängende Schleife | Durchlauf ohne Regel-/Sicherheitsausführung; Sampler-Zustand nur indirekt über Frische | **nein**: Regel, Sicherheit und Persistenz gemeinsam; Sensor nur über Probenalter | 1 × 16 B + Overhead |
| **M** zusätzlich Sampler abonniert | Hängen der Sampler-Task unabhängig von der Hauptschleife; ihre Kadenz koppelt an die Zeitgrenze | wie M′ im Übrigen | **nur** Sensorerfassung | 2 × 16 B + Overhead |
| **F** M plus Nutzer-Einträge je Schleifenschritt | ein ausgelassener Schritt, sofern der Reset an die tatsächliche Ausführung gebunden wird; Zuordnung des Hängers | nicht unabhängig: ein Hänger blockiert alle folgenden Einträge | **nicht belegt** (Auslegung Q-C) | je Eintrag 16 B + Overhead |

M′ ist der kleinste Ansatz für die größte Lücke (hängende Schleife mit eingeschalteten Ausgängen), **erfüllt die getrennte Überwachung aber nicht nachweislich**. Ob M′, M oder F den Vertrag erfüllt, ist offen; würde nur eine Auslegung genügen, die vom
Wortlaut abweicht, wäre das eine Vertragsentscheidung des Owners und keine bloße Eignungsbestätigung.

### 12.4 I5: Reaktion bei hängender Hauptschleife

Verbindliche Reihenfolge (`SYSTEM_SAFETY_AND_RECOVERY`, „Erste Reaktion“): Peltier sofort AUS → beide Richtungen deaktivieren → sichere Lüfterreaktion ausführen → diagnostisch melden, soweit möglich → **bei Bedarf** normal fail-closed booten.
Dazu `ACTUATOR_TIMING`: ein Fehler darf den Außenlüfter nicht automatisch mit dem Peltier abschalten, wenn für die Abfuhr vorhandener Wärme ein Nachlauf erforderlich ist. #24-R1: „kontrollierter automatischer Restart“ ist nicht Teil des Produktpfads.

| Option | Was sie technisch tut | Gegen den Vertrag |
|---|---|---|
| **A** TWDT-Panic (`CONFIG_ESP_TASK_WDT_PANIC`), eine Konfigurationszeile | Neustart ohne vorherige Ausgangs- oder Lüfterreaktion durch die Software; Ausgänge werden nur durch den Reset-Zustand inaktiv (`HW-33-02`, offen); Boot ist all-off | Die Reihenfolge wird **nicht** ausgeführt; der Lüfternachlauf entfällt; der Neustart erfolgt automatisch. **Ohne Vertragsänderung ist nicht belegt, dass A zulässig ist** |
| **B** eigener ISR-Hook (`esp_task_wdt_isr_user_handler`) | könnte vor einem Neustart oder statt dessen Ausgänge setzen | **nicht als geeignet nachgewiesen.** Voraussetzungen offen: Ausgangszugriff im Interruptkontext (IRAM-Eignung, Zugriff auf den Brückenadapter), Lüfter-Einschalten, Verriegelung gegen Wiedereinschalten bei wieder anlaufender Schleife, Meldung, Verhalten ohne funktionierende Interrupts, jeder Nachweis. Eigenentwicklung |
| **C** nur Warnung (heute) | keine Reaktion | Anforderung nicht erfüllt |

**Versorgungsausfall und Software-Neustart sind nicht gleichwertig:** beim Ausfall fehlt die Versorgung von Peltier und Lüftern; beim Neustart liegt sie weiter an, der Zustand der Leistungsstufe hängt von den Pegeln im Reset ab, und die Lüfter
stehen trotz vorhandener Restwärme. Aus dem Netzausfall folgt keine Vertragskonformität eines Neustarts.

**Ergebnis:** Ob der Reaktionsvertrag ohne Änderung erfüllbar ist, ist **offen**. Weder A noch B ist dafür belegt. Wäre eine Revision nötig (etwa Neustart ohne vorherige Lüfterreaktion), ist das ein **separater Ownerentscheid** mit fachlicher
Begründung; dieses Dokument lockert nichts. Nach dem Aufwand allein wäre A der kleinste Weg; das ist keine Empfehlung zur Zulässigkeit.

**Zeitgrenze:** Die 5 s sind die **Herstellervoreinstellung** (aktuelle Effektivkonfiguration erst in I8), **kein** begründetes Zeitbudget. Ein Budget müsste aus zulässiger Erkennungsdauer (fachlich) und längster legitimer Schleifendauer (technisch,
nicht vermessen) folgen. Die in #222 einmal beobachtete Heartbeat-Lücke von 3980 ms (Ursache ungeklärt) ist weder ein nachgewiesener Worst Case noch ein Nachweis ausreichender Reserve. Es wird kein Wert festgelegt.

**Fehlgeschlagenes Abonnement (Software-Präferenz):** dann keine Aktor-Ports anbinden (vorhandener fail-closed-Zustand), statt eines Abbruchs mit Neustartschleife.

### 12.5 Reihenfolge gegenüber C1/C2

Der Softwareabschluss **vor** der gemeinsamen C1/C2-Kampagne setzt voraus, dass die firmwarefesten Grenzen (12.2) **ohne** deren Messungen festgelegt werden, also aus Bauteildaten und fachlichem Urteil; die messgestützte Wahl der
Betriebswerte innerhalb der Grenzen folgt in der Kampagne. Die Messbasis der Totzeit (`HW-33-04`) ist `NOT_RUN`. Kann die Fachperson ohne Messung keine Grenze begründen, ist I3 vor der Kampagne nicht abschließbar; `TBD` ist nie ein
gültiger Laufzeitwert. I5 braucht für seine Zeitbegründung die längste legitime Schleifendauer (12.4), die nicht vermessen ist.

### 12.6 Aktuelle Entscheidungen und noch offene Fachfragen

Die Richtungsentscheide beider Workshops und der Abschlusskonsolidierung (K0, Q-A, Q-B, Q-C = A, Schutzparameter-Vorgehen A) stehen in [Plan Rev. 6 §9](../tasks/issue-234-r1-c1c2-decision-package-plan.md#9-rev-6--workshopentscheide-und-vertragsvorschläge-10122026); die frühere Fragenliste ist historisch im Commit `44075ddadc76ffc526dbce64942faf3fe38666bf` einsehbar. Die verbleibenden Fragen mit vorhandenem Beleg, fehlender fachlicher Aussage, Vertragswirkung und nötiger Freigabe stehen ausschliesslich in [C1 §10 A.2–A.5](R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a). Kein Entscheid erteilt eine I3-/I5-Umsetzungsfreigabe. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`.

### 12.7 Gezielte Restnachweise nach Rev. 5

**Grundlage und Umfang:** Freigabe des Plans `44075ddadc76ffc526dbce64942faf3fe38666bf` als Entscheidungsgrundlage und separater Ownerauftrag für gezielte Host-Tests; Testwerte sind synthetisch. Keine Produktcode-, Kappen-, Grenzwert-, Vertrags- oder Gateänderung. `pio test -e native --filter test_actuator_planner`: **51/51**, `pio test -e native --filter test_r1_control_chain_integration`: **45/45**. Ein erster Kettentest erwartete fälschlich `Stale`, scheiterte und wurde nach Codeprüfung auf das tatsächlich implementierte `Failed` korrigiert; der Wiederholungslauf bestand.

**I3 – Akkumulator:** `test_i3_accumulator_bound_for_synthetic_window_sequences` prüft 90 Fenster je Richtung und je Kappe (an Mindest-Ein, Fenstergrösse und darüber), kleine Impulse, exakte Schwelle, grössere Anforderung, akkumulierte Pulse und Gate-Abbruch. `test_i3_accumulator_bound_at_double_precision_boundary` prüft nahe `2^53` und sehr grosser Kappe drei Fenster; `test_i3_direct_pulse_retains_previous_credit` prüft das nachfolgende Gegenbeispiel. In diesen synthetischen Tests gilt nach jedem öffentlichen Tick `0 ≤ Guthaben < Mindest-Ein`; der Test beweist keinen vollständigen Zustandsraum. Codeprüfung: Start bei 0, einzige positive Gutschrift in `startFreshWindow` bei `0 < quote × Fenster < Mindest-Ein`, Begrenzung durch `min`, bei Schwellenüberschreitung genau ein Abzug von Mindest-Ein; Richtungs-/Fehler-/Lifecycle-Zweige verwerfen Guthaben. **Korrektur zu §12.2:** Eine direkt ausreichend grosse Anforderung und eine Nullanforderung können vorhandenes Guthaben unverändert lassen, sie setzen nicht alle übrigen Zugriffe zurück. Unter gültigen Parametern, unverändertem Mindest-Ein und regulär erzeugtem Anfangszustand ergibt die Induktion in reeller Arithmetik vor dem Abzug `< 2 × Mindest-Ein` und nach dem Fenster `< Mindest-Ein`; binäre Rundung ist hier nur durch Stichproben geprüft; die Begründung für alle gültigen Eingaben steht in §12.8.1. Die private Zwischenvariable ist nicht direkt getestet. Kein Gegenbeispiel in diesen Testfällen; ohne gültigen Anfangszustand, konstante Parameter und endliche gültige Anforderungen ist die Induktion nicht übertragbar. **Gegenbeispiel zur stärkeren Aussage „jedes Fenster leert den Akkumulator“:** kleines Guthaben bleibt bei anschliessender ausreichend grosser gleichgerichteter Anforderung erhalten. Die Beobachtung ersetzt weder die geltende feste Obergrenze noch die fachliche Qualifikation von L2 oder der vorgeschlagenen Relation Kappe ≤ Fenster.

**I5 – eingefrorener Probenzeitstempel:** `test_i5_frozen_sample_timestamp_closes_gate_despite_publications` friert nach laufender Heizung den Erfassungszeitstempel der Luftprobe ein, während reale portable Qualitätspipeline und Anwendung weiter neue Auswertungen publizieren und ticken. Der Thermalschutz schliesst das Gate beim synthetisch überalterten Rohwert; über der Qualitäts-Altersgrenze liefert die Pipeline **`Failed`**, nicht wie zuvor in §12.3 behauptet `Stale`. Mit geschlossenem Gate sind beide Mock-Peltierrichtungen aus. Der Test belegt diesen Pfad, nicht den Zustand oder vollständigen Fortschritt der Sampler-Task, keine reale Zeit und keine physische Ausgangswirkung.

**I5 – Durchlauf ohne Planner-Tick:** `tickControlChain` kehrt bei fehlender Kette, fehlendem Laufzustand oder fehlender Zeitquelle vor Planner-/Sink-Ansteuerung zurück; Diagnose wird gelöscht. `test_i5_missing_runtime_state_skips_planner_with_active_mock_output` entfernt den Laufzustand nach aktiver Heizung über den vorhandenen Test-Friend: trotz Zeitfortschritt bleibt der Mock-Ausgang an, das Sink-Journal und die letzte Planner-Watchdog-Basis unverändert. Dies ist ein **bestätigter Mechanismusbefund bei künstlich erzeugtem inkonsistentem Zustand**, kein Nachweis normaler Produkterreichbarkeit. Codeprüfung: `beginPersistent` setzt Laufzustand zurück und baut danach die alte Kette mit `teardownControlChain` ab; Factory-Reset ersetzt die Kette vor dem Zurücksetzen; `begin` ohne Persistenz baut sie ebenfalls ab. `test_sim_218_07_rebegin_tears_down_and_never_reactivates` belegt diesen Rebegin-Pfad mit zuvor aktivem Mock-Ausgang. Die Erreichbarkeit über alle realen Schreibstellen, einschliesslich `resumeFallback` und Zeitquelle, ist in §12.8.3 geprüft. Aus der Fehlerinjektion folgt keine Aussage zur physischen Wirkung. Keine Produktionskorrektur.

**Weiter offen:** Eignung von M′/M/F und Absicherung der sechs Bereiche, UI-/Web-Blockade und echte maximale Latenz, Reaktionsstrategie/Resetzustand/Lüfternachlauf, fachlich begründete Grenzen und Gate-Zuordnung; I8 nur auf dem endgültigen Softwarestand. Kein Hardware-, ESP-IDF-Profil-, Pre-Ready- oder CI-Nachweis aus diesen Host-Tests.

### 12.8 Digitale Restuntersuchungen nach Workshop 2 (Plan Rev. 6)

**Grundlage und Umfang:** O-6 = B. Code-Lesen auf `6905e6d259cf8b0b17e43fb8ac01685ba74d76ea`, ESP-IDF-Quellen des Checkouts v6.1.1 und genau ein neuer Host-Test (Commit `9d8d0bbc7ab4d188efa0d2e29c52563083995b00`). `pio test -e native --filter test_r1_control_chain_integration`: **46/46**. Keine Produktcode-, Konfigurations- oder Vertragsänderung; kein Build, kein Gerät. Vorhandene Nachweise (§10.1, §12.7) werden referenziert, nicht wiederholt.

#### 12.8.1 Akkumulator: Lebenszyklus, Schranke und Kappung

**Lebenszyklusannahmen der Restmengenschranke:**

| Annahme | Beleg (Code-Lesen; Test, wo genannt) |
|---|---|
| Initialisierung | Der Planner entsteht mit jeder `ControlChain` neu (`{Idle, 0.0}`). Das Guthaben wird weder im Run- noch im Konfigurationscodec gespeichert |
| Parameterbindung | Nur `beginRun()` bindet Parameter und verweigert bei gebundenem Lauf; einziger Produktaufrufer ist `handoffCommitted()` im Orchestrator |
| Laufwechsel | Dort in fester Reihenfolge `forceStop()` (verwirft Planungszustand samt Guthaben) → `endRun()` → `beginRun(Snapshot des Laufs)`. `endRun()` allein verwirft das Guthaben **nicht**; die Reihenfolge ist tragend |
| Änderung während eines Laufs | `applyActuatorPlannerParameters()` verweigert bei aktivem Lauf und ändert nur die ServiceConfiguration; der Lauf behält seinen Snapshot |
| Zustandsrücksetzung | Geschlossenes Gate, Watchdog-Trip, Richtungswechsel, Luftbegrenzungs-Übergänge und Teardown verwerfen das Guthaben (vorhandene Tests, §10.1, §12.7) |

Bisher war der Laufwechsel nicht durch einen Test belegt. `test_i3_run_change_discards_credit_before_rebinding_parameters` baut in Lauf A Guthaben auf, stoppt (Guthaben 0) und startet Lauf B mit einer Mindest-Einschaltzeit **unterhalb** des Restguthabens von A: nach dem Start ist das Guthaben 0 und bleibt in zehn Schritten unter der Mindest-Einschaltzeit von B (synthetische Werte).

**Mathematische Begrenztheit** (Herleitung aus Code-Lesen, nicht maschinell geprüft; durch die Tests in §12.7 an Stichproben gestützt). `M` = Mindest-Einschaltzeit, `G` = Guthaben, `q` = Gutschrift. Behauptung: `0 ≤ G < M` nach jeder Fensterbildung. Am Anfang ist `G = 0`. Gutgeschrieben wird nur bei `0 < q < M`: `s = G + q`, `v = min(s, Kappe)` mit `Kappe ≥ M`; bei `v ≥ M` wird `G = v − M`, sonst `G = v`. In binary64: `M` ist exakt darstellbar (`M ≤ Fenster ≤ 2^53`), `G` und `q` sind höchstens der grösste Wert `M⁻` unterhalb von `M`. Wegen der Monotonie der Rundung ist `s ≤ 2·M⁻ < 2M`; die ebenfalls monotone Umwandlung der Kappe nach `double` ergibt mindestens `M`. Für `M ≤ v < 2M` ist die Subtraktion `v − M` exakt (Sterbenz) und kleiner als `M`. Nach dieser Herleitung gilt die Schranke für alle gültigen Parameter und endlichen Anforderungen. Voraussetzungen: IEEE-754-Arithmetik ohne erweiterte Zwischengenauigkeit und die Lebenszyklusannahmen oben.

**Kappungswirkung.** Wegen `s < 2M` kann die Kappe nur greifen, wenn `Kappe < 2M` ist. Sie verkleinert dann das übertragene Restguthaben (bei `Kappe = M` bleibt nach einem Impuls nie ein Rest). Sie ändert weder die Länge des Akkumulatorimpulses (genau `M`) noch verlängert sie eine Einschaltzeit. Ab `Kappe ≥ 2M` ist sie wirkungslos. Die Kappe selbst hat strukturell keine Obergrenze.

**Fachlicher Schutzbedarf** ist davon getrennt: Die Schranke ist relativ zu `M`, und `M` ist heute nur durch `M ≤ Fenster ≤ 2^53` begrenzt. „Nicht unbegrenzt wachsend“ ist durch die Konstruktion erfüllt. Ob die konfigurierte Kappe die Vertragsforderung „feste Obergrenze“ erfüllt und ob eine zusätzliche feste Schranke zum Schutz nötig ist, ist keine mathematische Frage (A.2, O-5).

#### 12.8.2 Optionaler Höchstwert für das Schaltfenster

**Ownerentscheid K0:** kein separater Höchstwert; K1/K2 werden nicht weiterverfolgt, kein Feld und kein Schemawechsel. Die folgende Analyse ist die Entscheidungsgrundlage. K0 entscheidet **nur** über das zusätzliche Feld; die in der K0-Zeile genannte Vertragsänderung zur festen Obergrenze ist davon getrennt und offen ([C1 §10 A.2](R1_C1_GATE_PACKAGE.md#a2-schutzparameter--ein-paket-o-2-bis-o-5)).

**Ist-Vertrag:** `ACTUATOR_TIMING` verlangt das Schaltfenster als PIN-geschützte Serviceeinstellung „innerhalb firmwarefester Grenzen“. **Ist-Code:** `classifyActuatorPlannerParameters` prüft nur `> 0`, `≥` Mindest-Einschaltzeit und die Darstellbarkeit `≤ 2^53`; eine fachliche Obergrenze wird nicht durchgesetzt. Einziger Schreibweg der Planner-Parameter ausserhalb der Tests ist `applyActuatorPlannerParameters()`, aufgerufen nur von der Trial-Konsole (`planner set`); es gibt keine Web- oder Touch-Eingabe.

**Wirkung eines grossen Fensters (Code-Lesen):** Die Zeitquote wird einmal beim Fensterstart in eine Einschaltdauer übersetzt. Eine kleinere Anforderung gleicher Richtung, auch `AirLimitReducedDemand`, wirkt erst im nächsten Fenster (Fensterbesitz belegt in `test_window_ownership_and_variant_b_feedback_are_separate`). Früher wirken: keine Anforderung bzw. Luftblockade und bestätigte Gegenrichtung (nach der Mindest-Einschaltzeit) sowie geschlossenes Gate und Fehler (sofort).

**Betroffene Verträge bei einem neuen Feld:** `ActuatorPlannerParameters` (zehn Felder, Gleichheit, Klassifikation); ServiceConfiguration Schema 3 mit strikter Länge (zusätzliche Bytes werden abgelehnt) und fester Grössenkonstante; Run-Snapshot Schema 6 (ältere Schemata müssen lesbar bleiben, Current und Fallback byte-identisch); Trial-Befehl `planner set` mit genau zehn Werten.

| Variante | Inhalt | Persistenzwirkung | Aufwand | Konflikt |
|---|---|---|---|---|
| **K0** | kein neues Feld; keine feste Obergrenze, der Service wählt das Fenster direkt | keine | nur Dokumentation (Vertragsänderung) | liefert den gewünschten optionalen Höchstwert nicht |
| **K1** (kleinste Variante mit Feld) | Höchstwert nur in der ServiceConfiguration; beim Schreiben/Validieren gilt `Höchstwert == 0` oder `Fenster ≤ Höchstwert`; Planner und Run-Snapshot unverändert | ServiceConfiguration Schema 4 | Struktur, Codec, Grössenkonstante, Validierung, Schreibweg, Wireformat-Tests, zwei Dokumente | neues Persistenzformat |
| **K2** | Feld in `ActuatorPlannerParameters` | ServiceConfiguration Schema 4 **und** Run-Snapshot Schema 7 | zusätzlich Run-Codec, `planner set`, Fixtures, Parameterprotokoll | Mehraufwand ohne zusätzliche Wirkung gegenüber K1 |

**Vereinbarkeit:** In die bestehende zentrale Parameterarchitektur passt K1. **Nicht** schema-kompatibel sind K1 und K2. Der V1-Schnitt schliesst bisher ein neues Persistenzformat und eine Schema-Migration aus ([Schnitt-3-Plan](../tasks/issue-35-schnitt3-v1-enforcement-plan.md), §1 und E2 = A; E2 entschied über gespeicherte Werte ausserhalb neuer Grenzen, nicht über neue Felder). Ein Präzedenzfall besteht: Der Decoder liest Schema 2 weiterhin und behandelt den dort fehlenden Sensorabschnitt als nicht vorhanden. Für vorhandene Schema-3-Dokumente wäre zu entscheiden: lesbar halten und das fehlende Feld als `0` lesen (entspricht dem heutigen Verhalten; ob das mit „keine erfundenen Defaults“ in [CONFIGURATION_PERSISTENCE](../CONFIGURATION_PERSISTENCE.md) vereinbar ist, ist zu bestätigen) oder ablehnen (betrifft die gesamte ServiceConfiguration einschliesslich der Sensorzuordnung). Die Darstellbarkeitsgrenze `2^53` bleibt in jeder Variante.

**Sachfrage (mit K0 gegenstandslos):** Höchstwert und Fenster würden über denselben Serviceweg geschrieben. Der Höchstwert schützt daher vor einer widersprüchlichen Eingabe, nicht vor einem bewusst geänderten Höchstwert. Welcher Fehlerfall verhindert werden soll, ist nicht benannt.

#### 12.8.3 Durchlauf ohne Planner-Tick: reguläre Erreichbarkeit

`tickControlChain()` hat genau einen Rücksprung vor dem Planner: Kette, Laufzustand oder Zeitquelle fehlt. Danach folgen Thermalschutz, Interlock, Planner und Sink im selben Aufruf ohne weiteren Rücksprung. Geprüft wurden alle Stellen in `fermentation_application.cpp`, die einen der drei Zeiger leeren können:

| Schreibstelle | Zustand von Kette und Ausgängen dabei |
|---|---|
| `beginPersistent()`: Laufzustand wird geleert, Zeitquelle neu gesetzt (auch ohne Zeitquelle möglich) | unmittelbar danach `teardownControlChain()` (Ausgänge aus, Kette entfernt); eine neu gebaute Kette hat noch nie einen Ausgang angesteuert |
| `begin()` ohne Persistenz: Zeitquelle = null | `teardownControlChain()` im selben Aufruf |
| Werksreset: Laufzustand wird geleert | vorher `replaceRunPersistenceCoordinator()` (alte Kette abgebaut, neue nie getickt); Werksreset nur ohne aktiven Lauf |
| `resumeFallback()`: Allokation des neuen Laufzustands schlägt fehl | einzige Stelle ohne Kettenabbau. Vorbedingung ist ein wartender Fallback; er entsteht nur in der Boot- bzw. Reset-Klassifikation, die keinen Laufzustand veröffentlicht. Die Kette hat also nie mit einem Lauf getickt und keinen Ausgang angesteuert |
| Kette = null (`teardownControlChain()`, `buildControlChain()`) | Abbau schaltet vorher alle Ausgänge aus; `buildControlChain()` verwirft eine Kette ohne Abschaltung, wird aber nur nach erfolgtem Abbau aufgerufen |

Alle übrigen Zuweisungen an den Laufzustand setzen einen vorhandenen Zustand. Die Stellen laufen im Boot vor der Hauptschleife oder unter dem Anwendungs-Serializer, also nicht verschränkt mit `update()`.

**Ergebnis, nach Ebenen getrennt:**

- **Mock-Befund:** bestätigt (§12.7) – bei künstlich entferntem Laufzustand bleibt ein aktiver Ausgang unbedient.
- **Produkt-Erreichbarkeit:** kein regulärer Softwarepfad zu diesem Zustand gefunden. Das stützt sich auf die Reihenfolge der Schreibstellen (Code-Lesen), ist nicht durch einen Test und nicht strukturell erzwungen; eine neue Schreibstelle müsste dieselbe Reihenfolge einhalten.
- **Physische Wirkung:** nicht untersucht.

Eine belegte Lücke liegt damit nicht vor; es wird kein Änderungsdelta vorgeschlagen.

#### 12.8.4 Funktionale Zuordnung der sechs Überwachungsbereiche

Ergänzt §12.3 um die Zuordnung unter M′ (Hauptschleife am TWDT). „Erkannt“ heisst hier nur erkannt: Mit der Voreinstellung warnt der TWDT, eine Reaktion folgt daraus nicht.

| Bereich | Ausführung im Produkt | Erkennung heute | Zusätzlich mit M′ | Gemeinsame Abhängigkeit / offen |
|---|---|---|---|---|
| Sensorerfassung | eigene Sampler-Task, Auswertung in der Hauptschleife | ausbleibende oder eingefrorene Proben schliessen das Gate (`test_v2_p1_…`, `test_i5_frozen_…`) | nichts Eigenes | Auswertung braucht die laufende Hauptschleife, die M′ überwacht |
| Regelaufgabe | `tickControlChain()` in der Hauptschleife | Request-Watchdog bei laufendem Tick | hängende Schleife | Hauptschleife, Serializer |
| Sicherheits-/Fehleraufgabe | Thermalschutz und Interlock im selben Aufruf, unmittelbar vor dem Planner | keine eigene | hängende Schleife | kein Weg, den Planner ohne diese Bewertung zu erreichen (§12.8.3) |
| Aktoranforderungs-Watchdog | im Planner | veraltete oder fehlende Anforderung | Ausbleiben des Ticks durch hängende Schleife | wirkt nie ohne Tick |
| Persistenz, soweit laufkritisch | keine eigene Task; im Lauf nur befehls- und übergangsgetriebene Schreibvorgänge, synchron im aufrufenden Task unter dem Serializer. Periodische Checkpoints haben keinen Produktaufrufer (bereits dokumentiert, [ISSUE218-Evidence](ISSUE218_CONTROL_CHAIN_EVIDENCE.md)) | gemeldeter Fehler sperrt (Vertrag „Kritischer Persistenzfehler“) | nie zurückkehrender Schreibvorgang: aus dem Main-Task direkt, aus dem HTTP-Task weil `update()` auf den Serializer wartet | Serializer und Speicher; welche Vorgänge „laufkritisch“ sind, ist fachlich zu bestätigen |
| Hauptsystem | Interrupt- und Task-Watchdog | Voreinstellung (historisch, §8.4) | Abonnement der Hauptschleife | Effektivkonfiguration erst in I8 |

**UI-, Web- und Serializer-Blockaden:** Anzeige, Touch, Netzwerk-Poll und lokale Befehle laufen im Main-Task und verlängern den Durchlauf. Web-Befehle und -Lesezugriffe laufen im HTTP-Task und halten den Serializer, auf den `update()` wartet. Die langsame Passwortableitung läuft bewusst ausserhalb des Serializers. Die realen Dauern sind nicht gemessen. Solange der TWDT nur warnt, führt eine lange Blockade zu keinem Neustart; jede Reset-Reaktion müsste den Vertragssatz zu blockiertem Webserver und langsamer Anzeige erfüllen.

**Folge für M und F:** Eine konkrete Lücke, die jetzt eine Erweiterung auf M oder F begründet, ist nicht belegt. Ob die verbleibenden Unterschiede (§12.3) funktional relevant sind – M erkennt einen Hänger der Sampler-Task auch dann, wenn noch Proben erscheinen; F ordnet einen Hänger bzw. ausgelassenen Schritt zu – ist **nicht abschliessend geklärt** (Review-Follow-up). Keine vorsorgliche Erweiterung und keine Aussage vollständiger Abdeckung. Eine **getrennte** Überwachung ist mit M′ nicht nachgewiesen; das funktionale Abdeckungsziel ist angenommen (Q-C = A, Plan §9.2), der Wortlaut gilt bis zur Vertragsfreigabe.

#### 12.8.5 Fakten zu den Reaktionsoptionen (Quellenlesen ESP-IDF v6.1.1, ESP32)

| Option | Herstellermechanismus | Verhalten laut Quelltext bzw. Code | Nicht bestimmt |
|---|---|---|---|
| **B** automatische Wiederherstellung | `CONFIG_ESP_TASK_WDT_PANIC` (Voreinstellung aus) → Panic-Handler, Voreinstellung „print and reboot“ | Neustart ohne vorherige Ausgangs- oder Lüfterreaktion. Nach dem Boot ist der Planner neu: ein offener Aussenlüfter-Nachlauf wird **nicht** fortgesetzt. Wiederfreigabe nur über die bestehenden Bedingungen (Boot all-off, neue Validierung, frische Aktivierungsevidenz) | Ausgangspegel während Reset und Boot (`HW-33-02`) |
| **A** manueller Neustart | `CONFIG_ESP_SYSTEM_PANIC_PRINT_HALT` | `panic.c`: alle Watchdogs aus, Rücksetzen ausgewählter Peripherie (`system_internal.c`: Funk, Timer, SPI, UART, PWM, I2S, Krypto; **GPIO nicht darunter**), dann Endlosschleife. Peltier-Brücke (Enable und beide Richtungen) und Lüfter werden ausschliesslich als GPIO-Pegel geschaltet (`esp_idf_shared_enable_bridge.cpp`, `esp_idf_binary_output_sink.cpp`; kein MCPWM/LEDC): dieser Pfad deaktiviert einen zuvor gesetzten Pegel also nicht. Die Option gilt zudem für jede Panic | tatsächliche Pegel und Leistungsstufe (`HW-33-02`) |

Ein Halt allein ist damit nach Quelltextlage **nicht** fail-closed. Zusätzlich beendet der endgültige Kettenabbau (erneutes `begin()`, Werksreset) einen offenen Lüfternachlauf (`test_sim_218_08_final_teardown_ends_open_fan_run_on`, bestehendes #218-Verhalten); das gehört zur Beurteilung der Restwärmeabfuhr.
