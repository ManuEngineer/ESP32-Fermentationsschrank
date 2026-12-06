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
| B (`6e6d6f7`) | Formatierer `formatChainStateLine`/`formatChainDetailLine`, `StatusRaster`, `ChainLogMemory` im Header des Trial-Profils, Ausgabe in `Harness::logStatus()`, Tests T32-05/-06 in `test_r1_trial_profile_and_commands` |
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
   Lüfter) und `R1_TRIAL_CHAIN_DETAIL` (Nachlauf, Reglerauswertung, Sequenzen) entstehen beide
   ausschliesslich in `logStatus()` im bestehenden 5-s-Raster, je höchstens 256 Byte.
3. **Obergrenze für Dauern.** Millisekundenwerte werden mit höchstens 12 Stellen ausgegeben, grössere
   mit `999999999999+`. Sequenznummern erscheinen vollständig (20 Stellen).
4. **Zusatzfeld `lifecycleAtTick`** (Lebenszyklus am Ende des Ticks) zur Darstellung nach einem
   Lebenszykluswechsel.

## Nachweise (Plan §5)

| ID | Ergebnis | Ort |
|---|---|---|
| T32-01 | `PASS`: Beobachtung gleicht dem berechneten Tick; `tickSequence` zählt je Tick um eins; `requestAcceptedByPlanner` nur über Sequenzgleichheit im selben Tick; STOP-Nachlauf wird gemeldet, nimmt ab und endet | `test_t32_01_positive_diagnosis_matches_the_computed_ticks` |
| T32-02 | `PASS`: (a) ohne Kette `nullopt`; (b) nach Abbau/`begin()`-Wiederholung `nullopt` bis zum ersten Tick, Epoche +1, Zähler neu, keine fremde Auswertung; (c) Tick ohne Laufzustand löscht; (d) Produkt-Default (angehängte, unkonfigurierte Kette): nach dem ersten Tick vorhanden, Plan `Unconfigured`/`NoCommissioning`, keine Anforderung, nicht `nullopt`; ohne Sensorqualitätskonfiguration keine Auswertung; (e) verweigerter Aussenlüfter: berechneter Lüfter an, Sink aus, Diagnose behauptet keinen Sinkzustand; (f) veraltete Evidenz: Auswertung behält ihren älteren Zeitpunkt, keine angenommene Anforderung, Interlock nicht `Allowed`; (h) Interlock-Urteil `Allowed` bei eingeschränktem Planner-Gate (`SafetyGateUnresolved`); (i) nach Lebenszykluswechsel (Trip → `ServiceRequired`) weiterhin genau der letzte berechnete Tick | `test_t32_02a` bis `_02i` |
| T32-03 | `PASS`: Abfragen ändern weder Ticks noch Sink-Aufrufe noch Wechselzähler (identische Läufe mit und ohne Abfrage); Getter unter `applicationCallSerializer_` und genau ein Schreibort, per Quellguard | `test_t32_03_the_query_is_read_only`, `test_t32_the_getter_is_serialized_and_the_value_has_few_writers` |
| T32-04 | `PASS`: 60 Ticks über 60 min ohne Wechsel; echte Zustandsänderung zählt; `sameSemanticState` ignoriert Zeiten, Sequenzen, Quoten, Fristen und Zähler und reagiert auf jedes semantische Feld einzeln | `test_t32_04_transitions_ignore_time_and_count_real_changes`, `test_t32_semantic_state_ignores_time_and_reacts_to_state` |
| T32-05 | `PASS`: `state=none` ohne Erfolgswort; Inhalt, Zähler über den vorzeichenlosen Überlauf und neue Epoche, Alter nie negativ, unbekannte Werte als `?N`; **maximale kombinierte Feldlänge** (alle längsten Namen, 64-Bit-Maxima, 12-Stellen-Obergrenze) beider Zeilen kleiner 256 Byte, alle Pflichtfelder vorhanden, zu kleiner Puffer wird erkannt; **Ausgaberate**: über 120 s mit sich ständig änderndem Zustand genau 25 Blöcke mit je zwei Zeilen, zweiter Aufruf je Millisekunde feuert nie, grosse Zeitsprünge höchstens ein Block je Aufruf | `test_t32_chain_lines_*`, `test_t32_request_match_*`, `test_t32_chain_lines_follow_the_status_raster_only` |
| T32-06 | `PASS`: die Zeilen entstehen an genau einer Stelle in `logStatus()`; der Harness enthält keine Aktor- oder Planner-Schreibaufrufe; der Wertetyp enthält keine Parameter- oder Grenzwertfelder; die Bibliothek kennt den Formatierer nicht | `test_t32_the_harness_only_reads_and_prints_from_the_raster` |
| T32-07 | siehe unten | Build-Skripte |

Gezielte Native-Läufe und vollständiger nativer Lauf auf `dd259d9`: **1989/1989 `PASS`**
(`test_r1_control_chain_integration` 33, `test_r1_trial_profile_and_commands` 15,
`test_peltier_composition_guard` 9, `test_actuator_planner` 46, `test_actuator_plan_sink_driver` 9,
`test_thermal_safety_supervisor` 24, `test_temperature_control` 40, `test_actuation_interlock` 46,
`test_control_sensor_evidence` 4, `test_actuator_planner_writer` 9). Builder-Static-Analysis-Self-Check
(clang-format, clang-tidy 21) `PASS`; Architekturgrenzen und Geheimnisscan `PASS`.

## Builds und Ressourcen (T32-07)

Vergleichsbasis: der Stand der Builds auf `d41624e` (Code identisch zu `main` `ba5835b`, dort nur
Dokumentation und Test-Fixtures geändert). Build-Commit `dd259d9`, ESP-IDF v6.1.

| Grösse [B] | Basis | `dd259d9` | Differenz |
|---|---:|---:|---:|
| `esp32_bringup` App-Datei | 1838160 | 1839328 | +1168 |
| `esp32_bringup` Flash gesamt | 1838044 | 1839212 | +1168 |
| `esp32_release` App-Datei | 1827344 | 1828464 | +1120 |
| `esp32_release` Flash gesamt | 1827228 | 1828340 | +1112 |
| Trial-Build App-Datei | 1854288 | 1859184 | +4896 |
| DRAM statisch (bringup / release) | 93503 / 93495 | 93503 / 93495 | 0 |
| IRAM (beide Profile) | 101991 | 101991 | 0 |

Strukturgrössen (Host, 64 Bit; `alignof(uint64_t)` ist auf dem Ziel gleich): `ActuationObservation`
120 B (Vertrag höchstens 192 B, `static_assert`), `ActuationObservationEvaluation` 32 B,
`ChainLogMemory` 16 B, `StatusRaster` 8 B. **Stack:** `sizeof(FermentationApplication)` 4088 → 4096 B
(+8 B); der Harness wächst um 16 B (`ChainLogMemory`, Vertrag höchstens 32 B; das Raster ersetzt den
bisherigen `uint64_t`); die beiden Ausgabepuffer sind statischer Speicher; in `app_main` entsteht kein
neuer Puffer. Eine Stack-Reserve wird hier **nicht** behauptet: sie ist nur am Gerät messbar und
bleibt offen; der dokumentierte Vergleichswert (#192) wurde nicht verändert.

## Nicht belegt und offen

- Kein physischer Nachweis: die Diagnose ist keine Bestätigung eines Ausgangs, keine Aussage über
  GPIO-Pegel, Lüfter oder Peltier und ersetzt weder Schutzebene noch die Beurteilung der Fachperson.
- Die Ausgabe ist eine Stichprobe im 5-s-Raster; Wechsel dazwischen werden nur gezählt. Keine
  lückenlose Ereigniserfassung.
- Offen: Independent Review des Schnitts, Pre-Ready nur auf Owneranweisung, `HW-R1-C1` `NOT_RUN`
  (G-P1, G-T, G-C1, physische Voraussetzungen und Werte aus #35 unverändert ausstehend),
  Stack-Reserve am Gerät.
