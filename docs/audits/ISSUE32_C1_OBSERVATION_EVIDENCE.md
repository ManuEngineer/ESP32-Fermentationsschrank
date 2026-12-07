# Issue #32 – C1: lesende Diagnose der berechneten Kettenergebnisse (Evidence)

Stand 2026-12-07. Freigegebener Plan: [Revision 2](../tasks/issue-32-c1-integrated-fan-chain-plan.md),
`APPROVED_PLAN_SHA=064c66fbe5cc2d6258efb79b0a3af0a48d7c28ea` (`PLAN_FIX_VERIFICATION=PASS`,
`OPEN_PLAN_BLOCKERS=0`, `D1=A`, `IMPLEMENTATION_GO=YES`). Umfang: ausschliesslich
hardwarefreie Software und digitale Nachweise. `C1=NOT_RUN`, `ACTUATOR_RELEASE=NO`; keine
Parameter, kein Flash, keine Gerätearbeit.

## Umsetzung (Schnitte A bis C)

| Schnitt | Inhalt |
|---|---|
| A (`15d59ba`, `0d1d251`, `dd259d9`) | `actuation_observation.hpp` (Wertetyp, `requestAcceptedByPlanner`, `sameSemanticState`), `FermentationApplication::actuationObservation()`, Schreiben am Ende von `tickControlChain()` (`recordActuationObservation`), Tests T32-01 bis -04 in `test_r1_control_chain_integration` |
| B (`6e6d6f7`, korrigiert in `a16439f`) | Formatierer `formatChainStateLine`/`formatChainDetailLine`, `StatusRaster`, `ChainLogMemory`, `StatusTrigger`, `ChainDiagnosisOutput` im Header des Trial-Profils, Ausgabe in `Harness::logStatus(StatusTrigger)`, Tests T32-05/-06 in `test_r1_trial_profile_and_commands` |
| C | diese Evidence, `ACCEPTANCE_TESTS.md` (`SIM-32-06`), `ROADMAP.md` |

**Aussagegrenze (unverändert zum Plan §4.1).** Die Diagnose zeigt die im letzten Tick
**berechneten** Ergebnisse. `ActuatorPlanSinkDriver::apply()` liefert `void`; es gibt keine neue
Treiberrückmeldung. Jede Ausgabe trägt `drv=unconfirmed`. Das Interlock-Urteil (`gate`) ist das vom
Interlock berechnete; ein vom Orchestrator weiter eingeschränktes Planner-Gate wird nicht
nachgebildet, sein sichtbarer Effekt ist der Plangrund (`why=SafetyGateUnresolved`).

## Umsetzungsklarstellungen innerhalb der freigegebenen Regeln

Der Plan wurde nicht geändert. Vier Konkretisierungen ergaben sich aus den Präzisierungen der
Freigabe und aus Messungen; sie ändern Scope und Architektur nicht:

1. **Speicherort.** Der Diagnosezustand liegt in `ControlChain::diagnosis` (heap-allokiert), nicht im
   Application-Objekt. Gemessen: das Application-Objekt ist ein `app_main`-Local (Stack); mit den
   Membern direkt in der Application wuchs `sizeof(FermentationApplication)` von 4088 B auf 4272 B
   (+184 B), bei einem dokumentierten Stack-Vergleichswert mit nur 104 B Abstand. Jetzt 4096 B
   (+8 B, Epochenzähler). Folge: eine neue Kette ist leer, eine zerstörte Kette hat keine
   Diagnose; ein Reset bei Aufbau und Abbau ist nicht nötig, nur der frühe Tick-Rücksprung löscht.
2. **Zwei Zeilen statt einer.** Mit allen Maximalwerten (64-Bit-Zähler, längste Namen) passen
   Zustand und Detail nicht in 256 Byte. `R1_TRIAL_CHAIN` (Identität, Zähler, Alter, Urteile, Plan,
   Lüfter) und `R1_TRIAL_CHAIN_DETAIL` (gleiche Identität, Nachlauf, Reglerauswertung, Anforderung,
   Sequenzen) entstehen beide ausschliesslich im **periodischen** Statusblock des bestehenden
   5-s-Rasters, je höchstens 256 Byte. Die manuelle Statusanfrage (`trial status`) antwortet wie
   bisher, aber ohne diese Zeilen (siehe Korrekturdelta).
3. **Obergrenze für Dauern.** Millisekundenwerte werden mit höchstens 10 Stellen (rund 115 Tage)
   ausgegeben, grössere mit `9999999999+`; die Zeitquote mit `%.3f` im Bereich ±1000, sonst `?`.
   Sequenznummern erscheinen vollständig (20 Stellen).
4. **Zusatzfeld `lifecycleAtTick`** (Lebenszyklus am Ende des Ticks) zur Darstellung nach einem
   Lebenszykluswechsel.

## Nachweise (Plan §5)

| ID | Ergebnis | Ort |
|---|---|---|
| T32-01 | `PASS`: Beobachtung gleicht dem berechneten Tick; `tickSequence` zählt je Tick um eins; `requestAcceptedByPlanner` nur über Sequenzgleichheit im selben Tick; STOP-Nachlauf wird gemeldet, nimmt ab und endet | `test_t32_01_positive_diagnosis_matches_the_computed_ticks` |
| T32-02 | `PASS`: (a) ohne Kette `nullopt`; (b) nach Abbau/`begin()`-Wiederholung `nullopt` bis zum ersten Tick, Epoche +1, Zähler neu, keine fremde Auswertung; (c) Tick ohne Laufzustand löscht; (d) Produkt-Default (angehängte, unkonfigurierte Kette): nach dem ersten Tick vorhanden, Plan `Unconfigured`/`NoCommissioning`, keine Anforderung, nicht `nullopt`; ohne Sensorqualitätskonfiguration keine Auswertung; (e) verweigerter Aussenlüfter: berechneter Lüfter an, Sink aus, Diagnose behauptet keinen Sinkzustand; (f) veraltete Evidenz: Auswertung behält ihren älteren Zeitpunkt, keine angenommene Anforderung, Interlock nicht `Allowed`; (h) Interlock-Urteil `Allowed` bei eingeschränktem Planner-Gate (`SafetyGateUnresolved`); (i) nach Lebenszykluswechsel (Trip → `ServiceRequired`) weiterhin genau der letzte berechnete Tick | `test_t32_02a` bis `_02i` |
| T32-03 | `PASS`: Abfragen ändern weder Ticks noch Sink-Aufrufe noch Wechselzähler (identische Läufe mit und ohne Abfrage); Getter unter `applicationCallSerializer_` und genau ein Schreibort, per Quellguard | `test_t32_03_the_query_is_read_only`, `test_t32_the_getter_is_serialized_and_the_value_has_few_writers` |
| T32-04 | `PASS`: 60 Ticks über 60 min ohne Wechsel; echte Zustandsänderung zählt; `sameSemanticState` ignoriert Zeiten, Sequenzen, Quoten, Fristen und Zähler und reagiert auf jedes semantische Feld einzeln | `test_t32_04_transitions_ignore_time_and_count_real_changes`, `test_t32_semantic_state_ignores_time_and_reacts_to_state` |
| T32-05 | `PASS`: `state=none` ohne Erfolgswort, in beiden Zeilen mit `e=? t=?` (unbekannte Identität, keine erfundene Epoche); Inhalt, Zähler über den vorzeichenlosen Überlauf und neue Epoche, Alter nie negativ, unbekannte Werte als `?N`; **beide Zeilen** eines bekannten Zustands tragen dieselbe Identität (`e`, `t`) aus derselben Kopie und `drv=unconfirmed`; Planausgabe (`pl`, `why`, `pdir`) getrennt von Reglerauswertung (`ctl`, `cdir`, `cage`) und Anforderung (`rq=Sequenz/Richtung/Quote`); `m=1` nur bei angenommener Sequenz im selben Tick; Quote für jeden `double` begrenzt (NaN, ±inf, Extremwerte → `?`); **maximale kombinierte Feldlänge** (alle längsten Namen, 64-Bit-Maxima, 10-Stellen-Obergrenze, breiteste Quote) beider Zeilen kleiner 256 Byte (Zustand 250 B, Detail 252 B, jeweils ohne abschliessendes NUL), alle Pflichtfelder vorhanden, der Harness-Pfad (`render`) liefert beide vollständig ohne Überlaufmarker; eine nicht passende Zeile wird nie abgeschnitten ausgegeben, sondern durch `state=overflow` ersetzt; **Ausgaberate auf beiden Aufrufpfaden**: über 120 s mit ständig wechselndem Zustand und manuellen Statusanfragen alle 250 ms genau 25 periodische Blöcke mit je zwei Zeilen, manuelle Anfragen erzeugen keine Zeile und lassen den Puffer unberührt; wiederholte manuelle Anfragen setzen die Deltazähler nicht zurück (`dt`/`dx` zählen ab dem letzten periodischen Block); zweiter Aufruf je Millisekunde feuert nie, grosse Zeitsprünge höchstens ein Block je Aufruf | `test_t32_chain_lines_*`, `test_t32_both_lines_*`, `test_t32_quote_*`, `test_t32_a_cut_off_line_*`, `test_t32_manual_status_requests_*`, `test_t32_request_match_*` |
| T32-06 | `PASS`: genau ein Renderaufruf (`chainOutput_.render`) in `logStatus()`, der die Zeilen nur druckt, wenn er einen periodischen Block meldet; `logStatus` hat genau zwei Aufrufer, den Rasterzweig (`StatusTrigger::Periodic`) und den Statusbefehl (`StatusTrigger::Manual`); der Harness formatiert, versiegelt und merkt nichts selbst und verwirft kein Formatierer-Ergebnis; nur `render` schreibt `ChainLogMemory` und nur bei `Periodic`; der Harness enthält keine Aktor- oder Planner-Schreibaufrufe und keinen eigenen Zeilentext; der Wertetyp enthält keine Parameter- oder Grenzwertfelder; die Bibliothek kennt den Formatierer nicht | `test_t32_the_harness_only_reads_and_prints_from_the_raster` |
| T32-07 | siehe unten | Build-Skripte |

Gezielte Native-Läufe und vollständiger nativer Lauf auf `a16439f`: **1993/1993 `PASS`**
(`test_r1_control_chain_integration` 33, `test_r1_trial_profile_and_commands` 19,
`test_peltier_composition_guard` 9, `test_actuator_planner` 46, `test_actuator_plan_sink_driver` 9,
`test_thermal_safety_supervisor` 24, `test_temperature_control` 40, `test_actuation_interlock` 46,
`test_control_sensor_evidence` 4, `test_actuator_planner_writer` 9). Builder-Static-Analysis-Self-Check
(clang-format, clang-tidy 21) `PASS`; Architekturgrenzen und Geheimnisscan `PASS`.

## Builds und Ressourcen (T32-07)

Vergleichsbasis: Stand `d41624e` (Code identisch zu `main` `ba5835b`, dort nur Dokumentation und
Test-Fixtures geändert); Basis und Stand wurden mit demselben Skript, derselben ESP-IDF-Version
(v6.1) und sauberem Quellbaum gebaut (`scripts/build_r1_control_trial.py`, Basis in einem
temporären Worktree, Grössen aus `idf.py size --format json2`). Die Trial-Dateien
(`r1_control_trial_*`) werden nur im Trial-Build kompiliert; die Korrektur (`a16439f`) ändert die
Profile `esp32_bringup` und `esp32_release` nicht gegenüber `dd259d9`.

**Trial-Build (`esp32_bringup_r1_trial`), Messung auf dem Ziel-Build:**

| Grösse [B] | Basis `d41624e` | `a16439f` | Differenz |
|---|---:|---:|---:|
| App-Datei | 1854096 | 1859632 | +5536 |
| Flash gesamt (`total_size`) | 1853984 | 1859508 | +5524 |
| Flash Code (`.text`) | 1464410 | 1468558 | +4148 |
| Flash Data (`.rodata`) | 265596 | 266972 | +1376 |
| IRAM | 104963 | 104963 | 0 |
| DRAM gesamt | 93503 | 94015 | +512 |
| davon `.bss` | 74528 | 75040 | +512 |
| davon `.data` | 18975 | 18975 | 0 |

Die +512 B DRAM sind genau die beiden statischen Zeilenpuffer (`ChainLineBuffers`, 2 × 256 B,
`.bss`); `.data` und IRAM ändern sich nicht. Der frühere Vergleichswert der App-Datei (1854288)
stammt aus einem Build in einem anderen Verzeichnis; die Basis oben ist mit gleichem Verfahren neu
gemessen und ersetzt ihn.

**Profile `esp32_bringup` / `esp32_release`** (unverändert seit `dd259d9`, Basis `d41624e`):
App-Datei 1838160 → 1839328 (+1168) bzw. 1827344 → 1828464 (+1120); Flash gesamt +1168 bzw. +1112;
DRAM 93503 / 93495 unverändert; IRAM 101991 unverändert.

**Heap (`ControlChain`, eine Instanz, bei `buildControlChain()` allokiert).**
`ControlChain::Diagnosis` enthält den optionalen Momentanwert (128 B), die separate letzte
Auswertung (40 B) und zwei Zähler (8 B):

| `sizeof` [B] | Basis `d41624e` | `a16439f` | Differenz | Messart |
|---|---:|---:|---:|---|
| `ControlChain` | 1040 | 1216 | +176 | Ziel (xtensa-esp32, esp-clang 21, `-fsyntax-only`, ABI des Ziels) |
| `ControlChain` | 1064 | 1240 | +176 | Host (x86-64, GCC) |
| `ControlChain::Diagnosis` | – | 176 | +176 | Ziel und Host gleich |
| `std::optional<ActuationObservation>` | – | 128 | – | Ziel und Host gleich |
| `std::optional<ActuationObservationEvaluation>` | – | 40 | – | Ziel und Host gleich |

Der Heap-Zuwachs ist damit **+176 B einmalig je Kette**, ohne Wachstum zur Laufzeit; es gibt keine
Historie. `sizeof(ActuationObservation)` 120 B (Vertrag höchstens 192 B, `static_assert`),
`ActuationObservationEvaluation` 32 B. Eine Heap-Reserve oder einen Heap-Verlauf am Gerät behauptet
dieses Dokument nicht (keine Hardwaremessung).

**Stack.** `sizeof(FermentationApplication)` (Host, 64 Bit) 4088 → 4096 B (+8 B, Epochenzähler); der
Harness wächst um 16 B (`ChainDiagnosisOutput` mit `ChainLogMemory`; das Raster ersetzt den
bisherigen `uint64_t`); die beiden Ausgabepuffer sind statischer Speicher (siehe DRAM); in
`app_main` entsteht kein neuer Puffer. Eine Stack-Reserve wird hier **nicht** behauptet: sie ist
nur am Gerät messbar und bleibt offen; der dokumentierte Vergleichswert (#192) wurde nicht
verändert.

## Korrekturdelta nach Implementierungsreview (B1 bis B3)

Review-HEAD war `c00c047`; Korrektur ohne neue Planrevision, ohne Änderung an Regelung, Interlock,
Planner oder Treibern und ohne Parameter.

- **B1 (Ausgaberate auf allen Aufrufpfaden).** `Harness::processLine()` rief für `trial status`
  ebenfalls `logStatus()` auf; damit liefen die Diagnosezeilen auch ausserhalb des Rasters. Jetzt
  trägt `logStatus` einen `StatusTrigger`: nur `Periodic` (Rasterzweig in `update()`) rendert die
  Zeilen und schreibt das Delta-Gedächtnis; die manuelle Statusantwort bleibt (Rohwerte, Thermal,
  Planner, `R1_TRIAL_STATUS`), enthält aber keine Diagnosezeile. Keine neue Task, kein neues Raster.
- **B2 (Diagnosevertrag bei geteilter Ausgabe).** Beide Zeilen tragen `e` und `t` aus derselben
  Kopie; ohne Beobachtung `e=? t=?` statt einer erfundenen Epoche; beide bekannten Zeilen tragen
  `drv=unconfirmed`. Planausgabe (`pl`, `why`, `pdir`; vorher `dir`) ist von Reglerauswertung (`ctl`
  = Status/Grund/Luftgrenze, `cdir`, `cage`) und Anforderung (`rq` = Sequenz/Richtung/Quote)
  getrennt; `m` bleibt auf angenommene Sequenzen begrenzt. Eine nicht passende Zeile wird nicht
  abgeschnitten gedruckt, sondern durch `state=overflow` ersetzt. Das Maximum wurde über kompaktere
  Feldnamen/Grenzen eingehalten (10-Stellen-Dauern, Quote ±1000), nicht über einen grösseren Puffer.
- **B3 (Speicherzuwachs).** Siehe oben: `ControlChain` +176 B (Ziel und Host), Trial-DRAM +512 B
  (zwei statische Puffer), IRAM 0.

Feldübersicht: `e` Kettenepoche, `t` Tick, `dt`/`dx` Ticks und semantische Wechsel seit dem letzten
periodischen Block, `age` Alter des Ticks, `lc` Lebenszyklus am Tickende, `gate` Interlock-Urteil,
`th` Thermal, `pl`/`why`/`pdir` berechneter Plan, `adm` Zulassung, `o`/`i` berechnete Lüfter,
`orun`/`irun` offener Nachlauf, `ctl`/`cdir`/`cage` Reglerauswertung, `rq` Anforderung, `ac`
angenommene Sequenz, `m` Sequenzgleichheit im selben Tick, `drv=unconfirmed` fest.

## Nicht belegt und offen

- Kein physischer Nachweis: die Diagnose ist keine Bestätigung eines Ausgangs, keine Aussage über
  GPIO-Pegel, Lüfter oder Peltier und ersetzt weder Schutzebene noch die Beurteilung der Fachperson.
- Die Ausgabe ist eine Stichprobe im 5-s-Raster; Wechsel dazwischen werden nur gezählt. Keine
  lückenlose Ereigniserfassung.
- Offen: Independent Review des Schnitts, Pre-Ready nur auf Owneranweisung, `HW-R1-C1` `NOT_RUN`
  (G-P1, G-T, G-C1, physische Voraussetzungen und Werte aus #35 unverändert ausstehend),
  Stack-Reserve am Gerät.
