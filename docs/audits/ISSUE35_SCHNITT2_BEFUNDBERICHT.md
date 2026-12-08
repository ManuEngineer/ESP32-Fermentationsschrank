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
| P2 Konsole `planner set` / `planner clear` | Schreiben (Trial) | Parser `r1_trial_commands.cpp:94–118`, Aufruf `main/r1_control_trial_harness.cpp:244` | keine eigene Gültigkeitsprüfung; der Parser prüft nur die Syntax und führt über P1. Bei Parsefehler bleibt der Satz alles Null (Unconfigured) | über P1 abgelehnt |
| P3 Serialisierung der Servicekonfiguration | Schreiben | `configuration_document_codec.cpp:895–911`; Aufrufer u. a. `configuration_service.cpp:214`, `configuration_graph_store.cpp:1536, 1697, 1951, 2216` | `classify` vor dem Schreiben der Bytes | `encode` scheitert, kein Dokument |
| P4 Dekodierung der Servicekonfiguration | Laden | `configuration_document_codec.cpp:968–988`; Aufrufer `configuration_graph_store.cpp:283, 557` | `classify` nach dem Lesen | `InvalidWireValue`; Schema 1 trägt keinen Planner-Satz (Payload muss leer sein) |
| P5 Fresh-Start-Provenienz | Lesen aus der Lease | `run_persistence_contract.cpp:283–298` (Aufruf `fermentation_application.cpp:854`) | `classify` auf dem Lease-Satz | `InvalidSource`, kein Snapshot |
| P6 Run-Snapshot schreiben | Schreiben | Koordinator `run_persistence_coordinator.cpp:2758–2762, 2821–2826` (nur aus P5), Codec `run_persistence_codec.cpp:144–162` | `classify` im Codec (und im Vertrag, P7) | Codec schreibt nicht |
| P7 Run-Snapshot-Vertrag | Prüfen | `run_persistence_contract.cpp:360–364` | `classify` | Snapshot ungültig |
| P8 Run-Checkpoint dekodieren | Laden | `run_persistence_codec.cpp:165–190`, Aufruf `:1426–1428` (Schema ≥ 6, nur aktive Läufe) | `classify` | `InvalidWireValue` |
| P9 Run-Start im Planner | Binden | `temperature_control_orchestrator.cpp:294–297` → `ActuatorPlanner::beginRun`, `actuator_planner.cpp:337–346` | `classify`; der Rückgabewert wird dort verworfen (`static_cast<void>`) | `beginRun` scheitert, der Planner behält Unconfigured-Werte und weist jeden Tick ab (P10) |
| P10 Planner-Tick | Verbrauchen | `actuator_planner.cpp:1094–1105` | `classify` in jedem Tick | `Unconfigured` → `NoCommissioning`, `Invalid` → `InvalidConfiguration`, jeweils Rückfall auf Idle |
| P11 Start-Bereitschaft und Evidenz | Verbrauchen | `fermentation_application.cpp:303–306`, `:2890–2891` | `classify` | Bereitschaft verweigert, `plannerEvidenceValidated=false` |
| P12 Kein-Pfad: Konstruktor `ActuatorPlanner(ActuatorPlannerParameters)` | Direkte Belegung | `actuator_planner.cpp:334–335` (`testConfigured_`) | keine Prüfung im Konstruktor; P10 prüft jedoch jeden Tick | im Produktionscode nur `main/issue_29_bringup_probe.cpp:349` mit Standardwerten (Unconfigured); sonst Tests |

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
| Z7 | Fehlt die Publikation, ist die Sensorevidenz im Tick sofort ungültig (`sensorEvidenceValidated = freshPublication`); die Sperrung erfolgt damit über die Evidenz, **unabhängig vom Watchdog**. | `fermentation_application.cpp:2892` |
| Z8 | Der Regler hat **keinen eigenen Zyklus und unterdrückt keine Auswertung**: Jede Auswertung mit gültigen Eingaben erzeugt eine neue `ControlRequest` mit fortlaufender Sequenz (`nextRequestSequence_` wird bei jedem Request erhöht, auch bei Idle/Aus); die Zeitstempel kommen aus der Publikation. Eine zweite Auswertung vor dem Verbrauch durch den Planner wird als ungültig abgewiesen; im Anwendungstick folgt auf jede Auswertung derselbe Tick des Planners. | `temperature_control.cpp:373–384, 579–596`; `temperature_control_orchestrator.cpp:313–321, 391–417`; `fermentation_application.cpp:2836–2839, 2909–2910` |
| Z9 | Verwandte Größe, kein Watchdog: Überschreitet der Abstand zweier Auswertungszeitstempel `maximumIntegrationStepMillis` (PI-Parameter, Klasse C1), meldet der Regler `TimeInvalid`, löscht seinen Zustand und liefert keine Request. Eine Schleifenlücke wirkt damit zusätzlich auf die PI-Integration. Der Wert ist hier nicht Teil der Watchdog-Regel. | `temperature_control.cpp:258–277` |

### 3.2 Befunde

- **B2-F1 (bestätigt):** Es gibt zwei Zeitbasen mit den in Plan §2.3 genannten
  Stellen. Ihre reale Wirkung folgt dem **Schleifenrhythmus**, nicht dem
  2-s-Sensorzyklus (Z1–Z4).
- **B2-F2 (bestätigt durch Code-Lesen und Tests auf Planner-Ebene, Normalbetrieb):** Solange die
  Schleife Auswertungen liefert, wird die laufende Basis in jedem Takt
  zurückgesetzt (jede Auswertung erhält eine neue Sequenz, Z8; ein Replay
  derselben Sequenz träte im Normalbetrieb nicht auf), auch bei ungültigen Sensoren (`NoValidRequest`, Test
  `test_watchdog_heartbeat_updates_only_for_new_valid_evaluations`). Ungültige
  Sensoren werden nicht über den Watchdog, sondern über Sensorqualität,
  Interlock und `NoValidRequest` fail-closed behandelt (Tests
  `test_sim_218_02_…`, `test_sim_218_03_…`; Letztere zeigen die Sperrung, nicht den Watchdog-Latch, siehe B2-F4). Der Watchdog ist die Sicherung
  gegen **ausbleibende angenommene Auswertungen** (angehaltene Schleife oder
  Publikation, Wiederholung, strukturell fehlerhafte oder bei Ankunft
  veraltete Auswertung).
- **B2-F3 (Abweichung zur SSOT-Formulierung, dem Owner vorgelegt):** Die SSOT
  leitet den Zeitraum aus „Reglerzyklus, Sensorzyklus und maximaler
  Softwarelatenz“ ab. Im Code-Stand gehen Reglerzyklus (kein eigener Takt, Auswertung je Publikation, also
  Schleifenrhythmus, Z1/Z8) und Latenz (Z4) in die Zeitbasen ein; der Sensorzyklus wirkt über
  `maxStaleAgeMs` der Sensorqualität (Parameter C5), nicht über
  `requestWatchdogMillis`. Der Bericht löst das nicht still auf: Ob der
  Sensorzyklus in der Ableitungsregel als eigene Größe bleibt (konservativ),
  oder durch die getrennte Probenalter-Beziehung abgedeckt gilt, entscheidet
  der Owner (siehe Abschnitt 5).
- **B2-F4 (Nachweislücke, kein Defekt):** Das Verhalten „Publikation bleibt
  aus, bis der laufende Watchdog im Anwendungstick auslöst und latcht“ ist nur
  auf Planner-Ebene belegt (`test_actuator_planner`, `test_actuation_interlock`).
  Die Anwendungsfixtures setzen `requestWatchdogMillis = 60'000`; die dortigen
  Tests zu ausbleibender Evidenz (`test_sim_218_03_…`,
  `test_t32_02f_…`) laufen nur wenige Schritte und zeigen die Sperrung durch
  die Evidenz (Z7), nicht den Watchdog-Latch. Ein Ende-zu-Ende-Nachweis
  auf Anwendungsebene fehlt; ein Charakterisierungstest dafür wäre nur mit
  ausdrücklicher Freigabe zulässig und ist hier **nicht** geschrieben.
- **B2-F5 (offen, Messgröße):** Die Lücke zwischen zwei angenommenen
  Auswertungen und die Softwarelatenz im realen Lauf sind nicht bekannt. Sie
  hängen von der übrigen Schleifenarbeit ab (Anzeige, Netzwerk, Web) und sind
  Messgrößen der Klasse C3 (Endstand Ü8).

### 3.3 Einordnung gegen B2(3)

Ein Softwaredelta setzt einen **konkreten Befund** voraus, etwa eine im
Normalbetrieb nicht ableitbare oder fehlerhaft auslösende Basis. Aus dem
digitalen Befund folgt **kein solcher Befund**: Beide Basen sind aus dem Code
ableitbar, ein Fehlauslösen im Normalbetrieb ergibt sich weder aus Code noch
aus den vorhandenen Tests. Offen bleiben B2-F3 (Wortlaut der SSOT), B2-F4
(Nachweis auf Anwendungsebene) und B2-F5 (Messgröße). Ob einer davon ein
Softwaredelta begründet, ist OE2 und liegt beim Owner; hier wird weder ein
Delta geplant noch eines ausgeschlossen.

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
4. **OE1/OE2 unverändert:** Zahlen der firmwarefesten Grenzen (V1) und ein
   etwaiges Softwaredelta (V2) nur durch den Owner.

## 6. Folgen

- Schnitt 2 ändert nur Dokumentation: dieser Bericht, die Ableitungsregel in
  `ACTUATOR_TIMING.md` und den Roadmap-Stand.
- Schnitt 3 (V1-Erzwingung) bleibt an OE1 und einen eigenen Plan gebunden;
  B1-F2 und B1-F4 sind seine Eingaben.
- Keine neue `ACCEPTANCE_TESTS`-Zeile: Neue IDs entstehen erst nach
  Festlegung (V1) beziehungsweise Befund (V2) (Plan B3).
