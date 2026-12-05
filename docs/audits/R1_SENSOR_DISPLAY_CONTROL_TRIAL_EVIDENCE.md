# R1 – Temperaturanzeige, Firmware-Temperaturschutz, Regelbereitschaft, Trial-Profil: Evidence (S1–S6, S8a/S9)

Plan: `docs/tasks/r1-sensor-display-and-control-trial-plan.md`, PR #221.

**Statusstand 2026-12-05** (Gerätelauf auf Repository-HEAD `135cf2b`, Build-Source `a9c594a`).

| Gegenstand | Stand |
|---|---|
| Plan | Revision 5 mit B1, D10 auf `e3d030bb407db09242cb6faf5adc76073134f135`; frühere Freigaben: D8 (Rev. 4 mit B1) `42819f9aad6b84838c94ca4cd57c92abc172edc2`, D1 (S1–S6, Rev. 2) `ae68a14ef611cf69b3765a2438b90ab0840107c5` |
| Umsetzung / Build-Source | S10 `a9c594a78e69c16de161407ec9237981c4c26179` (S8a: `e7077a4f72045eee3b7b3ca7d97cb2e9ecff734e`) |
| Gerät | S10 `ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b` am 2026-12-05 App-only geschrieben und verifiziert |
| C0 technischer Nachweis | `C0_TECHNICAL_EVIDENCE=PARTIAL`: Funktionsnachweis im belegten Umfang (gültige Werte, `Fehler` auf Home, Wiedererkennung, Rollen, Web im gültigen Zustand, Abrufalter); kein vollständiger technischer C0-Nachweis. [Gerätenachweis](#s10c0--realer-gerätenachweis-2026-12-05), [Gatepaket §6](R1_C0_GATE_PACKAGE.md#6-ergebnisprotokoll-s10) |
| C0 Ownerabnahme | `C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS` ([Ownerentscheid 2026-12-05](R1_C0_GATE_PACKAGE.md#ownerentscheid-2026-12-05)); `P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS` ([Ownerentscheid P1](R1_C0_GATE_PACKAGE.md#ownerentscheid-p1-2026-12-05)) |
| Evidence-Fix-Verification | B1/B2 `PASS` auf `bbe16d9e0390e2a53aa19332364fcfc03329db0b`; abschließend `PASS`, keine offenen Software- oder Dokumentationsblocker (laut Owner-Auftrag vom 2026-12-05, Ausgangs-HEAD `fe6d58dabce9dea991592acdc026e39f0b02b8aa`) |
| Scopeabschluss PR #221 | Abschluss nach S1–S10 und C0 mit akzeptierten Abweichungen; C1/C2 offen weitergeführt in #32–#35, #36/#37 offen ([Plan-Nachtrag](../tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)) |
| Historische C0-Läufe | 2026-12-02 (`bbaaa764…`) `NOT_PASS`; 2026-12-03 (`debe6e8f…`, `ad99beb5…`) `C0_RETEST=NOT_PASS` mit Whitescreen |
| Software-Review S10 | `PASS` auf `7e708a80535371028b8e3c7431158ac57977fe2d` (laut Owner-Auftrag vom 2026-12-05); seit `a9c594a` nur Änderungen unter `docs/` |
| Parameter und weitere Gates | Trial-Werte im Profil `PROPOSAL_NOT_APPROVED`; `G-P1`, `G-P2`, `G-C1`, `G-C2` `NOT_GRANTED` |
| Review S8a/S9 | Review-HEAD `ea08938b129f02347615e2f0a7cd3f84939d0532`: `INDEPENDENT_FULL_REVIEW=PASS`, `FIX_VERIFICATION=PASS`, `OPEN_BLOCKERS=0`, `KISS_REVIEW=PASS` (Quelle: Owner-Auftrag vom 2026-12-03; auf GitHub kein eigener Review-Eintrag zu diesem HEAD) |
| Software-Review S8a-Folgestand (2026-12-03, vor S10) | Review-HEAD `305ab3fc119f60c1ddda4c028869f72dba280883`: Software-Review `PASS`, keine offenen Software-Blocker (laut Owner-Auftrag) |
| Offen | am Gerät bzw. als Nachweis `NOT_RUN`: P1 (Abweichungen vom Owner akzeptiert), `Stale` am Display, Diagnose und Web während der Sensortrennung; Ressourcen unter Web-Last; historische Whitescreens (`FOLLOW-UP`); `nvs`-Abweichung; Hashänderung seit 2026-12-03; Rohprobe 112,125 °C; sporadischer Web-Sitzungsbefund ([Nachverfolgung](#offene-punkte-nach-dem-gerätelauf)). `C1=NOT_RUN`, `C2=BLOCKED`, `ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`. Pre-Ready: vom Owner autorisiert; Ergebnis wird als Commit-Status `pre-ready/local` am finalen HEAD und im PR-Handover geführt |

Die datierten Abschnitte unten sind historische Schnittnachweise und geben den Stand ihres
jeweiligen Zeitpunkts wieder (einschließlich damaliger Angaben zu Flash, Gates, `NOT_PASS`,
`NOT_RUN` und Trial-Werten). Den aktuellen Stand nennen dieser Kopf und
[„S10/C0 – Realer Gerätenachweis 2026-12-05“](#s10c0--realer-gerätenachweis-2026-12-05).

## Umgesetzte Schnitte

| Schnitt | Inhalt | Wichtigste Dateien |
|---|---|---|
| S1 Anzeige | Rohwerte je Rolle (`RawTemperatureSamples`) aus denselben Quellen; `publishRawTemperatureSamples`; Anzeige nur bei `status==Ok` und Alter ≤ `kRawDisplayMaxAgeMs` (5000 ms, bewertet zur Anzeigezeit); `TemperatureValueBasis {Qualified, RawUnqualified}`; Label `quality-unqualified` (roh/raw/crudo); Qualitaet nie `Valid`; Web unveraendert (`valid=false`, `valueCelsius=null`) | `raw_temperature_samples.hpp`, `fermentation_application.cpp`, `fermentation_ui_*`, `main/fermentation_ui_renderer.cpp` |
| S6 Temperaturschutz | `ThermalSafetySupervisor` (rohwertbasiert, Kuehlkoerper + Luft, je zwei Ebenen Eingriffs-/Notgrenze, Trend, ungueltige Daten → `Blocked`, nach firmwarefester Dauer Latch `Tripped`); neues Feld `ActuationEvidence.thermalSafety` (Default `Unconfigured`), `FaultCode::TemperatureSafetyLimit` (`0x0601`, `kFaultCount` 9); Trip ruft `requireService(...)`; fluechtiger Latch, Rearm = Neustart + erneutes Setzen der Grenzen | `thermal_safety_supervisor.*`, `actuation_interlock.*`, `fermentation_application.cpp` |
| S2 Regelbereitschaft | `controlReadyForStart()`: Kette vorhanden, PI `Valid`, Planner-Parameter (Lease) `Valid`, `thermalSafety == Ok` auf frischer Auswertung; in `prepareStartProgram` **vor** `allocateForApplication()` und in `revalidatePreparedRequest` (Confirm); nur fuer Kompositionen, die `attachActuationPorts` aufrufen | `fermentation_application.cpp` |
| S3 Producer je Rolle | `ControlSensorQualityConfigs` (Luft/Kuehlkoerper/Produkt getrennt); Luft + Kuehlkoerper Pflicht, Produkt optional; bisheriger Konstruktor unveraendert | `control_sensor_evidence.*` |
| S4 Planner-Writer | `applyActuatorPlannerParameters(optional, revision)` + `actuatorPlannerParameters()`: nur `Valid` oder `nullopt` (Clear), Revisionsvertrag, nicht bei aktivem Lauf; Provenance bleibt der kanonische Lesepfad | `fermentation_application.*` |
| S5 Trial-Profil | `APP_R1_CONTROL_TRIAL` (nur `esp32_bringup`, gegenseitig ausgeschlossen mit allen Harnesses); `main/r1_control_trial_profile.hpp` (PI `Ki>0`, Qualitaet je Rolle); strikter Konsolenparser `r1_trial_commands.*` (`planner show/set/clear`, `thermal show/set/clear`, `trial status`); Harness mit Boot-Warnung und 5-s-Status; Buildskript `scripts/build_r1_control_trial.py` (nur Build) | `main/r1_control_trial_*`, `main/CMakeLists.txt`, `main/app_main.cpp`, `lib/.../r1_trial_commands.*` |

## Abweichungen und Befunde (offen benannt)

1. **Planner-/Thermalwerte zur Laufzeit statt compile-time:** Der Plan nannte fuer den Writer `planner set|show|clear`; die Werte
   kommen als Zahlen ueber die Konsole (kein Zahlenwert im Code), damit der Owner sie erst an G-P1/G-P2 festlegt. Compile-time
   bleiben nur PI und Sensorqualitaet (Injektionspunkte). Ein `matches_trial_profile`-Status entfaellt deshalb; stattdessen zeigt
   `planner show` die gespeicherten Werte (`present`/`absent`).
2. **Fail-closed-Default mit Testfolgen:** `ActuationEvidence.thermalSafety` ist standardmaessig `Unconfigured`; alle Fixtures, die
   `Allowed` erwarten, setzen explizit `Ok` (Interlock-, Coordinator-, Oracle-Tests). Die FaultCode-Switches in Oracle- und
   NVS-Hosttest wurden um die neue ID ergaenzt.
3. **G10 (`thermalCompatibility`):** bleibt `Unavailable` (kein Produzent). Wirkung gemaess Code (`sensor_selection.cpp`): nur die
   *automatische validierte Rueckkehr zum Produktfuehler* nach Ausfall bleibt aus (fail-closed); Start und Regelung im Luftmodus
   sind nicht betroffen. Keine Codeaenderung.
4. **Kein produktiver Rearm-Pfad:** Nach einem Trip gibt es nur Neustart + erneutes Setzen der RAM-Grenzen (Trial-Konsole). Ein
   Service-PIN-Reset mit Stabilitaetspruefung gemaess `SAFETY_COMPONENT_FAULTS.md` existiert nicht (→ #35/#36).
5. **Kein Hardware-unabhaengiger Schutz:** S6 faellt bei MCU-Haenger/Treiberdefekt aus; die unabhaengige Absicherung (7,5-A-Sicherung,
   einmalige Temperatursicherung) bleibt eigene Voraussetzung vor C2.
6. **Nur Programmstart:** `kManualRunLimitsOwnerAvailable` bleibt `false` (D4); die S2-Pruefung wirkt auf Programm- und (Confirm)
   manuelle Starts.

## Digitale Tests (alle PASS)

Vollstaendige native Suite auf Code-HEAD `3fd1fd3`: **1930 Testfaelle, alle bestanden**. (Ein frueherer Lauf auf `3a02ea5`
scheiterte nur an einem Compile-Fehler in `test_issue90_product_recovery_oracle`: nicht behandelter neuer `FaultCode`-Wert,
`-Werror=switch`; behoben in `3fd1fd3`, dort und im NVS-Hosttest.) Neue/erweiterte Suiten:

| Suite | Inhalt |
|---|---|
| `test_raw_temperature_display` (7) | Anzeige leer ohne Publikation; frisch → `RawUnqualified`, nie `Valid`; Fehler/fehlend nicht angezeigt; Ablauf nach 5 s ohne neue Probe; Wiederkehr; Isolation (kein Evidenz-/Start-Einfluss); Web `null` |
| `test_renderer_boundary` (+1) | eigenes Label `roh/raw/crudo`, nicht `stale/valid` |
| `test_thermal_safety_supervisor` (15) | Unconfigured; Limitvalidierung (11 Fehlerfaelle); alle 8 Grenzen (Latch haelt); Notgrenze vor Eingriff; ungueltige Daten → `Blocked`, Latch nach Frist; Zeit rueckwaerts; Limit trotz ungueltigem Zweitsensor; Trend (laenger/kurz/langsam); Idempotenz; Latch verweigert Konfiguration |
| `test_actuation_interlock` (+5) | `thermalSafety` Pflicht fuer jede Freigabe, Default fail-closed, Trip ohne Aktivierung beobachtet, `0x0601`/`kFaultCount 9`, Watchdog-Reset verlangt `Ok` |
| `test_r1_control_chain_integration` (+7, gesamt 17) | Trip sperrt Peltier, sichtbar (`ServiceRequired`, `FaultCode 0x0601`), Latch haelt, Aussenluefter-Nachlauf endet planmaessig (nicht dauerhaft an, nicht abgeschnitten); Stale blockiert ohne Latch; Admission-Matrix (Planner fehlt, PI unkonfiguriert, Thermal unkonfiguriert/blockiert/tripped); Zustandssprung Prepare→Confirm (Trip/Stale/Fault); Programmstart vor Command-Identitaet verweigert (High-Water unveraendert) |
| `test_actuator_planner_writer` (9) | Default absent; gueltig speichern/lesen; ungueltig/unkonfiguriert abgelehnt ohne Slot; fehlende/veraltete Revision; Clear mit fortgeschrittener Revision; nicht bei aktivem Lauf; nicht gestartet; Persistenz ueber Neustart inkl. Clear; Werksreset entfernt Slot |
| `test_control_sensor_evidence` (4) | Kuehlkoerper weiterer Bereich; Luft + Kuehlkoerper Pflicht; Produkt ohne Config nie `Valid`; alter Konstruktor unveraendert |
| `test_r1_trial_profile_and_commands` (7) | Trial-PI `Valid` mit `Ki>0` in allen vier Saetzen (Produkt-Default bleibt `Unconfigured`); Qualitaet je Rolle; strikter Parser (10/12 Felder, keine Hex/Exponent/NaN/Inf/negative ms) |
| `test_peltier_composition_guard` (+3) | Trial-Harness nur unter seinem Flag und ohne Aktor/Treiber/Interlock/Regler; keine Lib kennt das Profil; CMake-Block nur bring-up und exklusiv; `app_main` erreicht den Trial nur im Flag-Zweig |

## Builds und Static Analysis

| Pruefung (Code-HEAD `3fd1fd3`, Arbeitsbaum sauber) | Ergebnis |
|---|---|
| `scripts/run_pre_ready_gates.sh self-check` | `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` (clang-format, clang-tidy `PASS`) |
| `build_esp_idf_profiles.py all --require-clean-source-tree` | PASS; Release 1 807 616 B, Bring-up 1 818 192 B; `strings` in **beiden**: 0 Treffer fuer `TRIAL_NOT_COMMISSIONED`, `R1_TRIAL`, `thermal set`, `planner set`, `r1_control_trial` |
| `scripts/build_r1_control_trial.py --clean` (Source-HEAD `67c7f0829f1bc408c615e300285580fad522a9f3`, sauber; `lib/`, `main/`, `scripts/` identisch zum Code-HEAD `3fd1fd3`) | PASS; `build/esp32_bringup_r1_trial/esp32_fermentationsschrank.bin` 1 831 696 B, **SHA-256 `86bf7eba8fc05d8286e61ce9de8898c9018f35464602a5eee62a738e10fbcdce`**; Partitionstabelle SHA-256 `d7f180e4…ccd9d` (`nvs 0x9000/24K`, `phy_init 0xf000/4K`, `factory 0x10000/3008K`, `state_store 0x300000/1M`); enthaelt `TRIAL_NOT_COMMISSIONED`, `R1_TRIAL_READY`, `thermal set`, `planner set`; Kopie `../hw-evidence-pr221/trial-image/` (Modus 700); **kein Flash** (Hash gilt nur fuer eine Review-Vorlage; jedes Gate bindet einen eigenen Hash) |

**Nicht ausgefuehrt:** esp-clang-Static-Analysis der ESP-IDF-Profile und voller Pre-Ready-Lauf (nicht angeordnet);
`pre-ready/local` nicht gesetzt (kein PASS behauptet). Das Trial-Image ist kein Hardwarenachweis; sein Hash gilt nicht fuer ein
Gate (Neubau auf dem final freigegebenen Stand).

## Zuordnung

C0/C1/C2-Hardwarenachweise sind `NOT_RUN` (gestufte Gates, siehe Plan §8). Ergebnisse spaeter: #32 (Luefter/Nachlauf C1),
#33 (Peltier C2, `HW-33-01/-02/-03` weiter offen), #34/#35 (Parameter), #36 (Fehlerinjektion/Abnahme), #37 (Dauerlauf).
Summer: entfaellt aus R1 (Ownerentscheid D7).

## Review-Korrektur (Independent Code Review `5995028654`, reviewter HEAD `0ccb3ac`, Fix-Code-HEAD `81c0afcb390b3ef1e01eb7e0224c9c4669d9924a`)

**R221-1 Trendueberwachung.** Der 64-Punkte-Ring (~126 s bei 2-s-Takt) machte zulaessige Fenster bis 600 s unauswertbar; der
Anstiegsalarm konnte nie ausloesen. Neu: zeitgruppierte Historie (`ThermalSafetySupervisor`, 32 Slots × 24 B = 768 B, Bucketbreite
`ceil(Fenster/30)`, je Bucket die erste Messung), Worst-Case-Anstieg ueber jede Baseline zwischen einem halben und einem ganzen
Fenster. Variable Abtastintervalle sind unkritisch (zeitbasiert). **Kein `Ok` ohne Beobachtung:** bis mindestens die Haelfte des Fensters
durchgehend beobachtet ist, liefert der Supervisor `Blocked` mit `TrendObservationPending`; eine Luecke groesser als das
Sample-Alter-Limit verwirft die Historie und die Beobachtung beginnt neu. Folge: nach Boot, Konfiguration oder Datenluecke ist der
Peltier fuer die Haelfte des Fensters gesperrt (kurzes Fenster = kurze Wartezeit; Fenster 10 s → 5 s, 600 s → 300 s).

**R221-2 Konfigurationssperre.** `configureThermalSafety()` verweigert bei aktivem Programm-/manuellem Lauf oder unbekanntem
Run-Zustand mit `RunActiveOrUnknown` (gleiches Praedikat wie der Planner-Writer) und veraendert dann weder Grenzen noch Zustand, Latch,
Trendhistorie oder Invalid-Episode. `clearThermalSafetyConfiguration()` stoesst die Regelschleife sofort an: der Peltier ist ohne weitere
Schleifeniteration gesperrt, der Aussenluefter-Nachlauf bleibt erhalten, ein stiller Wiederanlauf ist ausgeschlossen (Neukonfiguration
waehrend des Laufs verweigert; nach dem Lauf braucht es Konfiguration und neuen Start).

**R221-3 Aktorstatus im Bootlog.** `real actuators: disabled` und `ready_all_off_not_connected_to_planner` waren seit #219 falsch.
Jetzt: `real actuators: initial_off; build policy flag only, not a physical inhibit; real GPIO/BTS7960 outputs are possible on an
explicit run when permitted; disconnect the Peltier power path physically if it must stay dead` und `peltier bridge:
ready_initial_all_off chain=attached_to_control_chain|not_attached_manual_harness`. Trial-Banner/Status: `control_chain_attached=YES
initial_outputs=OFF real_gpio_bts7960_outputs_possible=YES (explicit run + permission only)` und `peltier_power_path_must_be_physically_
disconnected_for_C0_C1=EXTERNAL_PRECONDITION`. Keine Sicherheitsfreigabe wurde veraendert. Das Legacy-#90-Runnerskript erkennt die neue
Markierung zusaetzlich.

| Neue/geaenderte Tests | Inhalt |
|---|---|
| `test_thermal_safety_supervisor` (21) | laengstes Fenster (600 s) bei 2-s-Samples: gefaehrlicher Anstieg loest aus; langsame Erwaermung (1200 s, +2 K/min) bleibt `Ok` ab halbem Fenster, davor `Blocked/Pending`; unregelmaessige Intervalle (1–4 s) loesen aus; spaeter schneller Anstieg gegen junge Baseline; Luecke → Pending; Idempotenz; Speichergroesse < 1600 B |
| `test_r1_control_chain_integration` (22) | `thermal set` bei aktivem Lauf verweigert (Limits unveraendert, engere Grenze greift weiter); verweigerte Konfiguration setzt weder Invalid-Episode noch Trendhistorie zurueck; `thermal clear` im Lauf sperrt den Peltier sofort, Nachlauf bleibt, kein stiller Wiederanlauf; ohne Run-Zustand verweigert |
| `test_peltier_composition_guard` (9) | Bootlog-Wortlaute (`initial_off`, `not a physical inhibit`, Kettenstatus), Trial-Banner (`EXTERNAL_PRECONDITION` …), alte falsche Texte nicht mehr vorhanden |

| Pruefung (Fix-Code-HEAD `81c0afc`, Arbeitsbaum sauber) | Ergebnis |
|---|---|
| native Suite | **1942 Testfaelle, alle bestanden** |
| `run_pre_ready_gates.sh self-check` | `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` (clang-format, clang-tidy) |
| `build_esp_idf_profiles.py all --require-clean-source-tree` | PASS; Release 1 808 224 B, Bring-up 1 818 784 B; in beiden 0 Treffer fuer Trial-Strings, `not_connected_to_planner`, `real actuators: disabled`; Release enthaelt `real actuators: initial_off` |
| Trial-Image `scripts/build_r1_control_trial.py --clean` | PASS, Source-HEAD `81c0afcb390b3ef1e01eb7e0224c9c4669d9924a` (sauber), `esp32_bringup` + `APP_R1_CONTROL_TRIAL`; `esp32_fermentationsschrank.bin` 1 832 912 B, **SHA-256 `1b0be67fcc25ab11392d1b9debb5e126d8364fbedc29e085b1130c07b91d7e08`**; Partitionstabelle SHA-256 `d7f180e4…ccd9d` (unveraendert); enthaelt `TRIAL_NOT_COMMISSIONED`, `EXTERNAL_PRECONDITION`, `real_gpio_bts7960_outputs_possible=YES`, `thermal set`, `trend_observation_pending`; Kopie `../hw-evidence-pr221/trial-image/esp32_fermentationsschrank.r221-corrected.bin`; **nicht geflasht** |

Das fruehere Trial-Image (`86bf7eba…`, Source `67c7f08`) ist **ersetzt** und darf nicht geflasht werden. Der Bootloader des Builds wird bei
einem App-only-Flash nicht geschrieben (sein Hash ist build-abhaengig: `38f987bc…`).

**Verbleibende Einschraenkungen:** esp-clang-Static-Analysis der ESP-IDF-Profile und voller Pre-Ready-Lauf nicht ausgefuehrt; kein produktiver
Rearm-Pfad nach einem Trip (Neustart + erneutes Setzen); der Firmware-Schutz ersetzt keine unabhaengige Absicherung; nach Boot/Konfiguration
ist der Peltier fuer die Haelfte des Trendfensters gesperrt (Absicht, fail-closed); C1/C2 brauchen die genannten Owner-Gates.

## Review-Korrektur R221-4 (Fix Review auf `a14478a`, Fix-Code-HEAD `09c4b944ef8be1afbdaf5f6ffbb7d04510e9ec02`)

**Befund:** `judgeTrend()` konnte `Within` (damit `Ok`) liefern, ohne dass eine Vergleichsmessung im Trendfenster existierte (z. B.
Fenster 10 s, max. Probenalter 60 s, zwei Messungen 55 s auseinander: Beobachtungsspanne ≥ halbes Fenster, aber keine Baseline im Fenster).
**Korrektur:** `Within` nur mit mindestens einer gueltigen Baseline mit Spanne zwischen halbem und ganzem Fenster; sonst
`TrendObservationPending` (Peltier gesperrt). Rueckwaerts laufende oder ungeordnet eintreffende Messzeitstempel (aelter als die neueste
erfasste Messung) verwerfen die Historie und starten die Beobachtung neu (fail-closed, kein `Ok` bis zur neuen Beobachtung); gleicher Zeitstempel
bleibt idempotent.

| Tests (`test_thermal_safety_supervisor`, 23) | Inhalt |
|---|---|
| `test_two_readings_further_apart_than_the_window_never_yield_an_ok` | Fenster 10 s, Probenalter 60 s, 55 s Abstand → `Blocked/TrendObservationPending`; dauerhaft zu seltene Proben nie `Ok`; regulaere Proben danach `Ok` |
| `test_backwards_or_unordered_timestamps_are_fail_closed` | Zeitstempel rueckwaerts bzw. ungeordnet → Pending; `Ok` erst nach neuer ausreichender Beobachtung |
| unveraendert PASS | 600-s-Fenster (Anstieg loest aus / langsame Erwaermung bleibt `Ok`), unregelmaessige Intervalle (1–4 s), spaeter schneller Anstieg, Luecke, Idempotenz, Speichergroesse |

| Pruefung (Code-HEAD `09c4b94`, Arbeitsbaum sauber) | Ergebnis |
|---|---|
| native Suite | **1944 Testfaelle, alle bestanden** |
| `run_pre_ready_gates.sh self-check` | `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` |
| `build_esp_idf_profiles.py all --require-clean-source-tree` | PASS; Release 1 808 256 B, Bring-up 1 818 832 B; in beiden 0 Trial-Strings |
| Trial-Image `build_r1_control_trial.py --clean`, Source-HEAD `09c4b944ef8be1afbdaf5f6ffbb7d04510e9ec02` (sauber), `esp32_bringup` + `APP_R1_CONTROL_TRIAL` | PASS; `esp32_fermentationsschrank.bin` 1 832 944 B, **SHA-256 `fdd0bf305c11487a8f85a2a3c2ca82378035d44ce1fa3af2a464d8605475d23e`**; Partitionstabelle SHA-256 `d7f180e4…ccd9d` (unveraendert); Kopie `../hw-evidence-pr221/trial-image/esp32_fermentationsschrank.r221-4.bin`; **nicht geflasht** |

Dieses Image **ersetzt** `1b0be67f…` (Source `81c0afc`) und `86bf7eba…` (Source `67c7f08`); nur der hier genannte Hash gilt als Review-Vorlage fuer das
Flash-Gate G-T. Verbleibende Einschraenkungen unveraendert (esp-clang/Pre-Ready nicht ausgefuehrt; kein produktiver Rearm-Pfad; Firmware-Schutz ersetzt keine
unabhaengige Absicherung; Peltier nach Boot/Konfiguration/Datenluecke fuer das halbe Trendfenster gesperrt).

## Finaler Stand fuer das Fix-Review R221-4 (Code-HEAD `307c38281447243a1abed5a226cfa337bff3e9a3`)

Der Fix R221-4 steckt in `09c4b94` (siehe oben); `307c382` ergaenzt den exakten Auftragsfall (Fenster 10 s, `maxSampleAgeMillis=60000`,
`invalidLatchMillis=60000`, 20 °C bei 1 s und 30 °C bei 56 s → `Blocked/TrendObservationPending`). Firmware-Quellen unveraendert gegenueber `09c4b94`.
Rueckwaerts laufende Zeitstempel: Historie verworfen (kein Integer-Underflow, da nur `newest - ts` mit `ts < newest` gerechnet wird); gefaehrlicher
Anstieg loest weiter `Tripped/CoolingRiseRate` aus; 600-s-Fenster und unregelmaessige Intervalle bleiben PASS.

| Pruefung (Code-HEAD `307c382`, Arbeitsbaum sauber) | Ergebnis |
|---|---|
| native Suite | **1945 Testfaelle, alle bestanden** (`test_thermal_safety_supervisor`: 24) |
| Builder-Self-Check | `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` |
| `esp32_bringup` / `esp32_release` | PASS; 1 818 832 B / 1 808 256 B; 0 Treffer fuer `TRIAL_NOT_COMMISSIONED`, `R1_TRIAL`, `thermal set`, `planner set`, `r1_control_trial` |
| Trial-Image (`build_r1_control_trial.py --clean`, Source-HEAD `307c38281447243a1abed5a226cfa337bff3e9a3`) | PASS; `esp32_fermentationsschrank.bin` 1 832 944 B, **SHA-256 `bbaaa7643fc60786eeeb9b44daa3ffddcae8643d6bf88b06dd5c844f86004cec`**; Partitionstabelle SHA-256 `d7f180e4…ccd9d`: `nvs 0x9000/24K`, `phy_init 0xf000/4K`, `factory 0x10000/3008K`, `state_store 0x300000/1M`; Kopie `../hw-evidence-pr221/trial-image/esp32_fermentationsschrank.r221-4-final.bin`; **nicht geflasht** |

**Dieses Image (`bbaaa764…`) ersetzt `fdd0bf30…`, `1b0be67f…` und `86bf7eba…`; nur sein Hash gilt als Review-Vorlage fuer das Flash-Gate.**

## C0-Versuch 2026-11-21: BLOCKED, kein Flash (Adapterdefekt vermutet)

Gate G-T/G-C0 wurde vom Owner fuer App-Image SHA-256 `bbaaa7643fc60786eeeb9b44daa3ffddcae8643d6bf88b06dd5c844f86004cec` erteilt; die fuenf Aufbaupunkte des
Gatepakets §4 hat der Owner bestaetigt (Peltier-Leistungspfad getrennt: Ownerangabe, Details nicht erfragt). Image-Datei, Groesse (1 832 944 B) und SHA-256
wurden vor dem Versuch lokal gegen den Kandidaten geprueft: identisch.

| Pruefung | Ergebnis |
|---|---|
| `esptool read-flash` (0x8000), `--before default-reset`, `chip-id`, `no-reset`, `usb-reset`, bis 15 Verbindungsversuche, mehrfach auch nach Neustecken aller Kabel | immer `No serial data received` |
| passiver Mitschnitt nach reinem EN-Reset (115200, 74880, 921600 Baud, je 6–10 s) | 0 Bytes |
| Owner beobachtet bei Portzugriffen Wechsel Bootloader/Normalstart | DTR/RTS-Leitungen wirken |
| Loopback TXD–RXD am FT232 (`/dev/ttyUSB0`, `0403:6001`, Serie `A5069RR4`): pyserial und `stty`/`cat`, 9600–460800 Baud | 0 Bytes zurueck; Treiber `ftdi_sio` geladen, Port oeffnet, Schreiben ohne Fehler |

Befund: Datenstrecke des FT232-Adapters empfaengt nicht; Defekt des Adapters wahrscheinlich (Owner: Adapter war am Vortag ungewoehnlich warm). Es gibt keinen
weiteren Adapter, der Test wurde vom Owner abgebrochen.

Nicht ausgefuehrt: Partitionstabelle lesen, Vorher-/Nachher-Hashes, `write-flash`, `verify-flash`, Bootbeobachtung, Display-/Sensorpruefung.
**`FLASH=NOT_RUN`, `C0=BLOCKED` (Hardware/Adapter), C1=NOT_RUN, C2=BLOCKED.** Auf dem Geraet wurde nichts geschrieben. Hashgebundene Freigabe fuer
`bbaaa764…` bleibt bestehen, solange Image und Aufbau unveraendert sind; nach Adapterersatz zuerst Loopback, dann Verbindung zum ESP32, dann Ablauf aus dem Gatepaket.

## C0-Lauf 2026-12-02: NOT_PASS (App geflasht, Anzeige nicht bestanden)

Image `bbaaa7643fc60786eeeb9b44daa3ffddcae8643d6bf88b06dd5c844f86004cec` (Source `307c382`), G-T/G-C0 wie am 2026-11-21 erteilt; Owner bestätigte am
2026-12-02 erneut den getrennten Peltier-Leistungspfad. Fix-Review R221-4 ist im PR dokumentiert (`FIX_VERIFICATION=PASS`, `CODE_REVIEW=PASS_FOR_C0`);
der Statuskopf von `R1_C0_GATE_PACKAGE.md` ist veraltet. Neuer FT232 (Serie `A05B06CL`, ersetzt `A5069RR4`).

| Prüfung | Ergebnis |
|---|---|
| Partitionstabelle vorher | `d7f180e4…ccd9d`, entspricht Build |
| App-only `write-flash` 0x10000, `verify-flash` | `Hash of data verified`, `digest matched` |
| `nvs` vorher/nachher | `700c4391244be19e812c5f07389f3c84796e8ba86ad00144ec7a1a6802e81486`, unverändert |
| `state_store` vorher/nachher | `8c89180d3358d9f0d049818eb02d5b3a5c57e18b3ac3822df5b8a8549e47a772`, unverändert |
| Boot 1 (730 s) und Boot 2 (420 s) | Banner, Sampler, UART-RX PASS; keine Panic/WDT/`E`-Zeile; Ausgänge inaktiv, `run_active=0`, `fault_code=0x0000`; max. Heartbeat-Lücke 2510 ms |
| Produktfühler abgezogen (Owner) | UART `MissingSample` nur für Produkt, nach Wiederanstecken `Ok`; `--` am Display nicht berichtet |
| Rollenzuordnung durch Einzelerwärmen | NOT_RUN (nicht berichtet) |

Befunde:

1. **Anzeige `gueltig` statt `roh`** (Ownerfotos): `selectedSensorQualityConfigs()` lädt im Trial-Build Qualitätsgrenzen je Rolle, damit nimmt
   `addTemperature()` den Pfad `Qualified`. Widerspruch zu Gatepaket §3; Ownerentscheid offen. Home-Kacheln zeigen nur `Status`.
2. **Whitescreen** ca. 30 s nach Abziehen des Produktfühlers (Ownerangabe), Firmware lief laut UART weiter. Rund 26 s vor dem Abziehen
   Zeichensalat auf UART und die 2510-ms-Lücke. Nach Neustart (Zeitpunkt der Rückkehr bzw. zusätzliches Stromtrennen nicht erfasst) Anzeige wieder da
   (Foto 18:52). Ursache nicht belegt.
3. **Bedienung/Touch sehr träge** (Owner). Heartbeat-Median 1200/1180 ms, p95 1420/1430 ms; frühere Firmwarestände (Logs PR #203/#206/#209):
   Median 1000 ms, p95 meist 1010 ms. Hypothese, nicht gemessen: `lastAcceptedSampleAgeMs` ändert sich je Schleife und geht in den Vergleich
   `fermentation_ui_models.cpp:67` ein, wodurch laufend neu gezeichnet würde.
4. Schrankluft 36,6–39 °C bei ca. 21 °C der anderen Fühler: laut Owner liegt der Fühler beim Router und misst deshalb mehr. Ein `state_store`-Lesevorgang brach einmal mit
   `serial noise or corruption` ab; Wiederholung bei 115200 Baud erfolgreich.

Native Bestätigung zu Befund 1 und 3 (2026-12-02, temporärer Test auf Basis der Fixtures von `test_raw_temperature_display`, nicht committet):
40 Schleifen à 100 ms, Werte unverändert, neue Probe alle 20 Schleifen; in den letzten 20 Schleifen 20/20 neue `refreshRevision`, sowohl ohne
Qualitätskonfiguration (Basis `RawUnqualified`, wie im Produktimage) als auch mit Trial-Konfiguration (`Qualified`, Qualität `Valid`). Damit
betrifft das ständige Neuzeichnen den generischen S1-Pfad ohne Build-Schalter, voraussichtlich auch `esp32_release` (am Gerät nicht gemessen).
Ob dies Whitescreen oder die gemessene Verzögerung verursacht, ist am Gerät nicht belegt. Die Home-Kachelüberschrift `Status` bestand bereits
auf `main` `124418a` (FOLLOW-UP).

Ownerentscheid 2026-12-02 zu Befund 1: Bei nicht freigegebenen Trial-Grenzwerten soll das Display `roh` zeigen (wie Gatepaket §3); Korrektur noch
zu planen.

Abweichungen vom Ablauf: Verbindungs-/Partitionstabellenlesen statt Loopback; Port zwischen esptool und Logger neu geöffnet; zweiter Neustart für den
Nachher-Vergleich. Logs und Fotos lokal: `../hw-evidence-pr221/c0/`. **`C0=NOT_PASS`, C1=NOT_RUN, C2=BLOCKED, `ACTUATOR_RELEASE=NO`.**

## S8a/S9 – Umsetzung und Gerätevorlage 2026-12-03

D8 erteilt für `42819f9aad6b84838c94ca4cd57c92abc172edc2` (Rev. 4 mit B1), Umsetzung
`c16e3c3c20829303fb6da96bb132b481a6fd795b`. Plan und aktuelles
[C0-Gatepaket](R1_C0_GATE_PACKAGE.md) binden die Wiederholung an eigene Hash-Gates.

**Einordnung des historischen Labelbefunds.** Der Owner hat nach dem C0-Lauf
die damalige Pflicht zu `roh` bei qualifizierter Qualität `Valid` aufgehoben.
Der beobachtete Text `gültig` entspricht dem bestehenden qualifizierten
Anzeigevertrag. `roh` bezeichnet die lokale Rohbasis. D9 bestätigt den
qualifizierten Web-Vertrag. Der C0-Lauf vom 2026-12-02 bleibt `NOT_PASS`.
Rollenprüfung, Fehleranzeige, Touch und Stabilität werden wiederholt.
Die Ursache des Whitescreens ist offen.

### Digitale Nachweise

| Prüfung | Ergebnis |
|---|---|
| Gezielte Native-Tests | 361/361 PASS. Modell, Rendergrenze, RAM-S4-Schleife, Touch/Retry, Rohwerte, Web-Routen und Regelketten-Konsumenten. Wiederholte intern unterschiedliche Proben mit gleicher Anzeige erreichen nach Warm-up den Renderpfad nullmal, mit null gezählten C++-Heap-Allokationen. Unsichtbare Diagnosefelder und Sensorwerte auf Seiten ohne Temperaturfelder sind abgedeckt. |
| Web-Regression | 95/95 PASS mit dem vorhandenen Polling-Runner und simuliertem Netzwerk. |
| LVGL 9.6.0~1 am Host | 7/7 Checks PASS mit dem produktiven `ActiveWidgets`-Code und echten LVGL-Objekten in einem Display ohne Paneltransfer. 100 identische Frames behalten Objektidentität und lösen weder Textsetter noch Vollaufbauten aus. Wert und Ton aktualisieren gezielt. Das Overlay erhält beim Drücken, Verschieben und Loslassen den Basisbaum. Struktur und Seite bauen neu auf. Ein injizierter Fehltext nach dem echten LVGL-Setter leert den unvollständigen Baum und der Retry stellt den Ausgangsinhalt wieder her. QR-Identität, IP-Änderung, Fallback, Wiederholungsfehler und Rückkehr geprüft. Host-SHA-256 über OpenSSL. |
| Formatter-Parität am Host | 320 052 Werte mit Vergleich zur bisherigen Implementierung plus fehlende/nicht endliche Werte und Altersgrenzen. Diagnoseformat einschließlich Rundungs- und Überlaufgrenzen bleibt erhalten. |
| Builder-Prüfungen | `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` auf geprüftem Build-HEAD. Architekturgrenzen und Diff geprüft. |

Der Host-LVGL-Test verwendet weder ESP-LVGL-Port noch Touchcontroller, Panel,
DMA oder die Speichergrenzen des ESP32. Er belegt Objektverhalten mit gezielt
erkennbarem Fehler, keine generelle Recovery nach internen LVGL-Allocator-
Assertions oder Fehlern im asynchronen Paneltransfer.

### Builds und statische Größen

Toolchain ESP-IDF v6.1 am vom Repository gepinnten Commit. Build-Source
`e7077a4f72045eee3b7b3ca7d97cb2e9ecff734e` war sauber. Die Trial-Isolation ist grün.
In den normalen Profilen fehlen Trial- und Messlog-Marker.

| Build | App-Größe [B] | SHA-256 App |
|---|---:|---|
| `esp32_bringup` | 1824000 | `15709eb976a0205c52805c3fe7155398a25078080f0e88f7c00e5b37e6c4de37` |
| `esp32_release` | 1813264 | `be00a50717a84927bbeb909014fd3b59842236282abb866c7552efbbc30c835d` |
| Trial S8a | 1840144 | `ad99beb53db645b92c24f13faf87d1732043701eedc3c4aed9e3e7d9c78af4f0` |
| Instrumentierte Baseline (Code `307c382`, Source `c626038ae5c598aa37bbfc156a3ae510df406ec9`) | 1835168 | `debe6e8fff9e4977ca7aa7f2d94c086a3fde3dcd8e1a24595411cac0083dd697` |

Partitionstabelle bei Baseline und S8a SHA-256 `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d`.
Der Testpatch für die Baseline liegt als
[`baseline-measurement.patch`](pr221-s8a/baseline-measurement.patch)
(SHA-256 `bdfb3cb850ad19b6ffcad68976df0b3a033936b34512ec7ab336404bd2e58efc`)
im Repository; Bindung siehe „Nachweise für den unabhängigen Review“.
Er behält den alten Render-Trigger und Vollaufbau bei und ergänzt dieselben
Messgrößen wie der S8a-Trial. Logdaten, Apps und Prüfsummendatei liegen nur
lokal in `../hw-evidence-pr221/s8a/` und sind nicht in Git.

Die Xtensa-ELFs weisen 104 × 10 B = 1040 B für die Strukturzuordnung aus.
Der aktive Widgetzustand ohne Messung belegt 1084 B im Renderer-Heap.
Der Render-Key wächst von 88 auf 200 B. Die beiden Schlüssel erhöhen
die Größe des Gates im Main-Stack von 944 auf 1168 B (+224 B).
Die Messung belegt in beiden Trial-Images 320 B. Die gesamte
Renderer-Implementierung ist in der instrumentierten Baseline 488 B und im
S8a-Trial 1576 B groß. Die Laufzeitreserve wird in C0 am Gerät ermittelt.

### Nachweise für den unabhängigen Review

Die drei Dateien unter [`pr221-s8a/`](pr221-s8a/) sind bytegleiche Kopien der beim
Builder-Lauf am 2026-12-03 erzeugten lokalen Artefakte. Für diese Evidence-Korrektur
wurde kein Test und kein Build wiederholt.

| Datei | SHA-256 |
|---|---|
| `baseline-measurement.patch` | `bdfb3cb850ad19b6ffcad68976df0b3a033936b34512ec7ab336404bd2e58efc` |
| `replay-host-lvgl.py` | `fecf4e26f0af31655f1fb83ba94dbd9b719d18e9d9b3c47f51f96aa39278e5a4` |
| `replay-format.py` | `dfa4533db14a7ed8af333e1eeee25d49e34c445036433b530ae80dca05706b59` |

#### Baseline-Source-Bindung

Der Commit `c626038ae5c598aa37bbfc156a3ae510df406ec9` existiert nur lokal und ist über
GitHub nicht abrufbar. Sein Parent ist `307c38281447243a1abed5a226cfa337bff3e9a3`
(im PR-Branch enthalten). Der Patch auf diesem Parent ergibt exakt denselben Git-Tree:

```bash
export GIT_INDEX_FILE="$(mktemp -u)"
git read-tree 307c38281447243a1abed5a226cfa337bff3e9a3
git apply --cached docs/audits/pr221-s8a/baseline-measurement.patch
git write-tree   # 1dfb8ca3f08c57847c5776f16357f2ff65d1788e
unset GIT_INDEX_FILE
```

Am 2026-12-03 lokal geprüft: `c626038^{tree}` ist
`1dfb8ca3f08c57847c5776f16357f2ff65d1788e`. Das Baseline-Build-Log (lokal,
SHA-256 `340bf1f9341db41d8fdf9e45e1408dc1cfbde3f8ac859093f0a1df60f95737bd`) nennt
`App version: c626038`; zugehörige App siehe Tabelle „Builds und statische Größen“.
Ein neu erzeugter Commit mit gleichem Tree hat eine andere SHA; eine bytegleiche App
ist daraus nicht zugesichert. Der Patch-Dateihash ist nicht mit dem Hash einer
`git diff`-Ausgabe vergleichbar (abweichendes Textformat); maßgeblich ist der Tree.

#### Host-LVGL (7 Checks) und Formatter-Parität

Voraussetzungen: Repository-Root als Arbeitsverzeichnis; LVGL 9.6.0~1 in
`managed_components/lvgl__lvgl` (nicht in Git, über den Component Manager bezogen);
g++ 14.2.0, CMake 4.0.3, OpenSSL-Entwicklungspaket. Die Skripte schreiben fest nach
`/tmp/pr221-lvgl-headless`; die Kopien im Repository entsprechen den dort als `run.py`
und `check-format.py` ausgeführten Dateien.

Verwendete Aufrufe (`cmake` = CMake 4.0.3 aus den ESP-IDF-Tools):

```bash
mkdir -p /tmp/pr221-lvgl-headless
cmake -S managed_components/lvgl__lvgl -B /tmp/pr221-lvgl-headless/build \
  -DLV_CONF_SKIP=ON -DCONFIG_LV_BUILD_DEMOS=OFF -DCONFIG_LV_BUILD_EXAMPLES=OFF \
  -DCONFIG_LV_USE_THORVG=OFF -DCMAKE_C_FLAGS='-DLV_USE_QRCODE=1' \
  -DCMAKE_CXX_FLAGS='-DLV_USE_QRCODE=1'
cmake --build /tmp/pr221-lvgl-headless/build -j 8

cp docs/audits/pr221-s8a/replay-host-lvgl.py /tmp/pr221-lvgl-headless/run.py
python3 /tmp/pr221-lvgl-headless/run.py

cp docs/audits/pr221-s8a/replay-format.py /tmp/pr221-lvgl-headless/check-format.py
python3 /tmp/pr221-lvgl-headless/check-format.py
```

Source-Bindung als Inhaltsidentität (die Skripte lesen den Arbeitsbaum): Der in die
erzeugte `widgets.cpp` übernommene Abschnitt von `main/fermentation_ui_lvgl_renderer.cpp`
und der in `format.cpp` übernommene neue Formatter-Abschnitt von
`main/fermentation_ui_renderer.cpp` sind textgleich in `c16e3c3`, `e7077a4` und
`6266286`; zwischen `c16e3c3` und `6266286` sind `main/` und `lib/` unverändert. Den
Vergleichsstand des alten Formatters liest das Skript aus `42819f9`.

Ergebnis Host-LVGL (Log-SHA-256 `d2cbc56bbe02ef72892f19f02112be11652348ded1e4f3dd907e5f5d9f470db4`):

```text
PASS: 100 repeated frames preserve widget identity and skip setters and rebuilds
PASS: value and tone update only the affected widget
PASS: press, moved overlay and release preserve underlying widgets and z-order
PASS: wrap change and page switch rebuild incompatible structures
PASS: real setter followed by injected mismatch cleans partial frame and retry restores A
PASS: QR identity, IP-only no-op, local fallback, repeated failure and recovery
PASS: disappearing QR removes its slot
```

Ergebnis Formatter-Parität (Log-SHA-256 `a66cbd0b336a991f5fc2cfbd9e8adccde56ea467d7b7e0a4f571e014eba74f04`):

```text
PASS: shared formatting matches original numerics across 320052 values plus missing, non-finite and age boundaries
```

Grenze: LVGL wurde mit `LV_CONF_SKIP` (LVGL-Defaults plus QR-Code) gebaut, nicht mit der
ESP-IDF-Konfiguration des Projekts. Weitere Grenzen siehe „Digitale Nachweise“.

### Artefaktprüfung vor C0 (2026-12-03, ohne neuen Build)

| Prüfung | Baseline | S8a |
|---|---|---|
| App-SHA-256 (lokale Datei und Build-Verzeichnis) | `debe6e8fff9e4977ca7aa7f2d94c086a3fde3dcd8e1a24595411cac0083dd697` | `ad99beb53db645b92c24f13faf87d1732043701eedc3c4aed9e3e7d9c78af4f0` |
| App-Größe [B] | 1835168 | 1840144 |
| App-Deskriptor: Version / IDF | `c626038` / `v6.1` | `e7077a4` / `v6.1` |
| Angehängter Image-Hash | gültig | gültig |
| ELF-SHA-256, gleich dem Wert im Deskriptor | `ea8712d9e9025ede6df4a565d50aceebbb421ed8da63855151104095b8bf7037` | `ab4b60dad50986297142111a0f7bff32ee7f4cb14695fe59bbde9fba4927fbba` |
| `sdkconfig` SHA-256 | `0b06aa5dab0ad26e2a3d97568ec83cda9654373c9c7cf0801880e19868ab7d1a` | identisch |
| Partitionstabelle SHA-256 | `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d` | bytegleich |
| Build-Log | `SOURCE_TREE_CLEAN=YES` | `SOURCE_TREE_CLEAN=YES` |
| `ui_render`-Formatstring | in beiden Images gleich | in beiden Images gleich |

Die lokale `SHA256SUMS` (SHA-256 `3513aae58da5897203842d2528cf3618ffad192bb472ed1a948f52ed0867e486`)
prüft mit 19/19 Einträgen `OK`. Baseline-Source-Bindung siehe „Baseline-Source-Bindung“.
S8a-Source-Bindung: Zwischen `e7077a4` und dem Review-HEAD `ea08938` gibt es keine
Änderung unter `main`, `lib`, `scripts`, `include`, `src`, `CMakeLists.txt`,
`platformio.ini`, `sdkconfig.defaults*`, `partitions`, `dependencies.lock`.
Beide ELF-Dateien und die `sdkconfig` sind zusätzlich lokal unter
`../hw-evidence-pr221/s8a/local-debug/` gesichert (nicht in Git).

### C0-Gerätevergleich nach Plan §8.1–8.2

**Stand 2026-12-03: `C0_RETEST=NOT_PASS`.** UART-Vergleich der stabilen Ansicht ausgeführt;
in der anschließenden Bediensitzung auf S8a trat erneut ein Whitescreen auf
(Abbruchkriterium Gatepaket §3).

#### Freigabe und Aufbau

Der Owner hatte Flash und Test zunächst für einen USB-versorgten Displayprüfstand ohne
Leistungsaktoren freigegeben. Auf Rückfrage (mit Nennung beider App-Hashes, App-only,
FT232 `A05B06CL`) antwortete er am 2026-12-03 gegen 18:28 (+01:00) wörtlich:

> Der ESP32 kann nur noch mit 12 Volt betrieben werden. Alles andere ist technisch unmöglich, so wie der Aufbau ist. Die Sensoren, Temperatursensoren sind angeschlossen. Die beiden kleinen Lüfter sind auch angeschlossen. Und das BTS-Element ist auch angeschlossen, aber dieses ist ohne Leistung angeschlossen, sondern nur über die kleinen Kabel auf das Board. Das heißt, es ist alles freigegeben. Die Leistung am Peltier ist nicht angeschlossen, alles andere ist fixfertig verkabelt von der RTC zum Display, zu den Temperaturfühlern, zu den beiden Lüftern, alles fixfertig verkabelt und ich gebe ausdrücklich die Software und die Hardware so frei zum Testen.

Damit gelten G-T/G-C0 für `debe6e8f…` und `ad99beb5…` auf dem integrierten 12-V-Aufbau
mit nicht angeschlossener Peltier-Leistung. **Abweichung** vom zuerst beschriebenen
Prüfstand. Ergänzend: Owner anwesend, aber nur wenige Minuten verfügbar. G-P1, G-P2,
G-C1, G-C2 `NOT_GRANTED`; `ACTUATOR_RELEASE=NO`.

#### Ablauf

Je Variante (Baseline zuerst): Partitionstabelle gelesen und gleich der Build-Tabelle;
`nvs`/`state_store` nur gehasht (keine Kopie behalten); App-only `write-flash` 0x10000,
`Hash of data verified`, `verify-flash` erfolgreich; zwei Boots zu je 300 s ohne
Konsolenbefehl und ohne protokollierten Touch; Nachher-Hashes; 20 s Neustart. Kein
Programmstart; alle Statuszeilen der Messboots `run_active=0`, `fault_code=0x0000`.
Keine Panic-/WDT-/`E`-Zeile, kein Abbruchkriterium im UART. Laut Log
`App version` `c626038` bzw. `e7077a4`.

| Persistenz | Baseline-Lauf vorher → nachher | S8a-Lauf vorher → nachher |
|---|---|---|
| `nvs` | `b3bb889483b9cad6…` → `b17f76df505a9f26…` **geändert** | `b17f76df505a9f26…` → gleich |
| `state_store` | `8c89180d3358d9f0…` → gleich | `8c89180d3358d9f0…` → gleich |

**Abweichung `nvs` (Gatepaket §2 Schritt 6 für den Baseline-Lauf nicht erfüllt):** Im
ersten Baseline-Boot steht `phy_init: Saving new calibration data due to checksum
failure or outdated calibration data`; das Default-NVS dient laut Bootlog den
PHY-Systemdaten. Das ist die naheliegende, nicht bewiesene Erklärung. Im S8a-Lauf trat
weder die Zeile noch eine Änderung auf; sie ist also nicht zwingend an jeden Flash
gebunden. Dieselbe Zeile steht im historischen `c0_reset2.log`.

#### Messwerte (je Boot 1 / Boot 2)

Zählfenster: Differenz `periodic_30s` → `idle_120s`, ca. 90 s ohne Touch. Heartbeat:
gesamter Boot, Gerätetick. Die Spalte „historischer Bezug“ ist der Lauf vom 2026-12-02
mit dem nicht instrumentierten `bbaaa764…` und keine Baseline im Sinn von §8.2.

| Kenngröße | Historischer Bezug | Baseline `debe6e8f…` | S8a `ad99beb5…` |
|---|---|---|---|
| Screen-Projektionen im Fenster | nicht instrumentiert | 257 / 258 | 9 / 3 |
| Widget-Vollaufbauten im Fenster | nicht instrumentiert | 257 / 258 | 0 / 0 |
| Widgets angelegt / gelöscht im Fenster | nicht instrumentiert | 7196/7196 und 7224/7224 | 0/0 und 0/0 |
| Text-Updates / Farb-Updates im Fenster | nicht instrumentiert | 4626/11822 und 4644/11868 | 9/0 und 3/0 |
| Renderdauer Median / p95 bei `idle_120s` [ms] | nicht instrumentiert | 155 / 348 und 141 / 360 (je letzte 64) | 17,5 / 18,9 (9) und 16,2 / 18,2 (3) |
| Heartbeat Median / p95 / Maximum [ms] | 1200/1420/2510 und 1180/1430/1590 | 1190/1440/1550 und 1140/1430/1570 | 1000/1010/1040 und 1000/1010/1040 |
| Interner Heap frei, letzter Punkt [B] | 31632 / 31608 | 31260 / 31280 | 30152 / 30152 |
| Interner Heap Tiefststand [B] | 15408 / 19348 | 20520 / 17032 | 22532 / 21192 |
| Kleinster protokollierter größter Block [B] | 23552 / 30720 | 30720 / 29696 | 29696 / 29696 |
| Main-Stack HWM, kleinster Wert [B] | 7248 / 7600 | 7600 / 7600 | 7376 / 7376 |
| LVGL-Pool frei / größter Block, kleinste Werte [B] | 33632/33264 und 33596/33228 | 33596/33228 (beide) | 33692/33328 (beide) |
| LVGL-Pool Peak [B] / belegt [%] / Fragmentierung [%] | 13940 / 29 / 2 | 13940 / 29 / 2 | 13844 / 28 / 2 |
| RAM-Gate-Skips (`ui_skipped_low_memory`) | keine Zeile | keine Zeile | keine Zeile |
| Zuordnung laut `ui_render_memory` [B] | – | Key 88, Gate 944, Messung 320 | Widgets 1408, Shape 10, Key 200, Gate 1168, Messung 320 |
| Touch-Reaktion | „sehr träge“ (Owner) | `NOT_RUN` | Owner: wie gewohnt flüssig, leichte Verzögerung wie früher |
| Anzeige/Qualität, Rollen, Fehlerdarstellung, Web | siehe Lauf 2026-12-02 | `NOT_RUN` | teilweise, siehe Bediensitzung; Web `NOT_RUN` |
| Displaystabilität / Whitescreen | Whitescreen einmal; `C0=NOT_PASS` | nicht beobachtet (`NOT_RUN`) | **Whitescreen in der Bediensitzung** |

Sensorrohwerte: je Rolle und Boot genau eine `MissingSample`-Zeile bei ca. 2,8 s (beide
Varianten), danach `Ok`. Schrankluft 36,8–39,4 °C, Kühlkörper 21,1–21,2 °C, Produkt
20,4–20,6 °C. Die Rollenzuordnung ist damit nicht geprüft.

#### Bewertung und Grenzen

- Belegt für die stabile Home-Ansicht: Die instrumentierte Baseline baut den Bildschirm
  rund 2,9-mal je Sekunde vollständig neu auf und zeigt den erhöhten Heartbeat. S8a
  baut im Fenster nichts neu auf, ändert nur Texte, und der Heartbeat liegt bei
  1000/1010 ms.
- RAM: LVGL-Pool leicht besser; interner Tiefststand in beiden S8a-Boots höher als in
  beiden Baseline-Boots; freier Heap ca. 1,1 kB und Main-Stack-Reserve 224 B niedriger;
  größter Block im Bereich der Baseline-Streuung. Die Bewertung der Reserve liegt beim Owner.
- Grenzen: nur zwei Boots je Variante; Temperaturschwankungen nicht kontrolliert;
  Rohwerte werden nur alle 5 s protokolliert, daher kein Abgleich jeder Projektion mit
  einer sichtbaren Änderung; Renderdauer-Stichproben sehr unterschiedlich groß; keine
  Panelbeobachtung. Seitenwechsel, Diagnose-Pager und Touch sind nicht gemessen.
- Die Ursache des Whitescreens bleibt offen.

#### Bediensitzung S8a, 2026-12-03 ab 19:08:27 (360 s UART, Board beim Start zurückgesetzt)

Owner-Mitteilungen: „Wiederum whitescreen nach abhängen des produktfühler nach etwas
30s“ und zur Anzeige „Aus dem display: Links schrank Mitte produkt Rechts heatsink“.

- **Whitescreen:** zum zweiten Mal nach dem Abziehen des Produktfühlers, laut Owner
  jeweils nach etwa 30 s: 2026-12-02 mit dem alten Renderer, jetzt mit S8a, das im
  Ruhefenster keinen Vollaufbau ausführt. Die Annahme, das Dauer-Neuzeichnen verursache
  den Whitescreen, wird dadurch nicht gestützt. Ursache offen.
- **Firmware lief weiter:** kein erneuter Reset, keine Panic/WDT bis Ende der Aufnahme;
  Heartbeat Median 1000, p95 1020, Maximum 1310 ms; alle 72 Statuszeilen `run_active=0`,
  `fault_code=0x0000`.
- **Zeitbezug (abgeleitet):** erster `ds18b20 … reset bus error` bei 240,2 s (ca. 19:12:27),
  weitere Bus-Fehlerzeilen bis 266,2 s; Produkt `MissingSample` ab 248,4 s bis Ende, übrige
  Rollen `Ok`. 30 s nach dem Abziehen entsprechen ca. 270 s. Letzte `ui_render`-Ausgabe
  bei 266,4 s (`idle_120s`); das Rendern danach ist nicht protokolliert. Zwischen 236 und
  300 s stehen außer Sensor-/Bus-, Status- und Heartbeatzeilen nur die `idle_120s`-Ausgaben.
  Die `E`-Zeilen sind beim absichtlichen Abziehen erwartet; die Kennzeichnung
  `abort=fatal/E line` am Logende stammt vom Skriptdetektor, nicht von der Firmware.
- **Anzeige:** Fotos 19:08 und 19:11 Home vollständig; Diagnoseseiten 3/9, 5/9, 6/9
  (19:09) zeigen Schrankluft, Produkt und Kühlung mit `gueltig` samt Roh-, korrigiertem
  und gefiltertem Wert (Luft, Produkt). Die Home-Kacheln zeigen weiterhin nur `Status`.
  Zum Ausfall siehe die Owner-Nachmeldung unten.
- **Owner-Nachmeldung (wörtlich):** „Der ist immer noch weiss. Da hat sich nichts mehr
  geändert / Auf der startseite blieb die Temperatur, aber in Diagnose Stand ungültig oder
  fehler und -- bei den werten / Die Bedienung war wieder wie gewohnt flüssig, nur leichte
  Verzögerung so wie immer / früher“. Kein Foto dieser Zustände; der genaue Zeitpunkt
  relativ zum Abziehen ist nicht erfasst. Der Bildschirm blieb weiß; der Port wurde
  danach nicht mehr geöffnet.
- **Touch-Reaktion S8a:** laut Owner wie gewohnt flüssig mit der früher üblichen leichten
  Verzögerung (Urteil, nicht gemessen; Baseline-Touch `NOT_RUN`).
- **Rollen:** Produkt: UART 20,6 → 27,1 °C beim Anwärmen, Foto 19:11 mittlere Kachel
  25,3 °C, danach `MissingSample` beim Abziehen des Produktfühlers. Kühlkörper (rechts):
  21,2 → 22,4 °C. Schrankluft (links) nur durch Ausschluss; ein eindeutiges Anwärmen ist
  nicht belegt.
- **Bedienung:** Seitenwechsel inklusive WLAN-Seite mit Wechseln `HOME_WIFI`/`AP_ONLY`,
  Ende `HOME_WIFI`/verbunden. Persistenz-Hashes nach dieser Sitzung nicht gelesen.
- **Ressourcen dieser Sitzung** (nicht mit den Ruhefenstern vergleichbar): interner
  Tiefststand 14384 B, kleinster protokollierter größter Block 17408 B, Main-Stack HWM
  5600 B, LVGL-Pool Peak 15816 B, kein `ui_skipped_low_memory`. Die Rückgänge fallen mit
  den Seiten-/Netzmodus-Wechseln vor 144 s zusammen.

**Neuer Sensorbefund (zur Reviewentscheidung, nicht behoben):** Bei 243,4 s, während des
Abziehens und nach `reset bus error`, meldet `R1_TRIAL_RAW role=product status=Ok
celsius=112.125` (Probe `timestamp_ms=240871`). Gelesen, nicht getestet: Der Treiber
`espressif__ds18b20` prüft die Scratchpad-CRC8; der Wert wurde dennoch als `Ok`
übernommen. Der Qualitätspfad weist Werte oberhalb `maxPlausible` als `OutOfRange` ab
(Trial-Profil Produkt 60 °C); sein Verhalten und die Anzeige in diesem Moment sind nicht
belegt. S6 wertet Rohwerte von Luft und Kühlkörper aus; ob ein gleichartiger Wert dort
C1/C2 berührt, ist im Review zu entscheiden. S8a hat den DS18B20-Pfad nicht geändert.

**Zweite Owner-Nachmeldung 2026-12-03 (nach 12-V-Aus/Ein, ohne UART-Mitschnitt), wörtlich:**
„Ich habe ih nun 12v aus und wieder ein, er blieb im Boot oder downloadmodusund musste en
en reset machen jetzt steht beim Produkt - -. - af dem start display / Und wurde bisher
nicht weiss. Ich glaube nicht das es die Kabel sind da es zwei mal nach abziehen des
fühler geschehen ist. / Ich habe ihn im laufenden Betrieb wieder eingesteckt
(schraubkkemmen) und er wurde korrekt erkannt“.

- Nach dem Spannungszyklus kein normaler Start (vom Owner als Boot-/Downloadmodus
  eingeordnet), erst nach EN-Reset. Ursache nicht untersucht; ob der angeschlossene FT232
  dabei beteiligt war, ist offen.
- Start mit abgezogenem Produktfühler: Startseite zeigt `--.-`, bis zur Meldung kein
  Whitescreen (Beobachtungsdauer nicht erfasst).
- Wiederanstecken im laufenden Betrieb: Fühler laut Owner korrekt erkannt.
- Owner-Einschätzung: Verkabelung eher nicht die Ursache, da der Whitescreen beide Male
  nach dem Abziehen auftrat. Belegt ist nur diese zeitliche Folge; ob ein elektrischer
  Effekt beim Abziehen oder eine Softwarereaktion auf den Fühlerverlust wirkt, ist offen.

**Dritte Trennung des Produktfühlers, 2026-12-03 ab 20:10 (ohne UART-Mitschnitt), Owner wörtlich:**
„Temperatur ist immer noch stabil angezeigt. (20:10) / Fühler erneut getrennt um 20:10 /
20:12: wett immer noch da, auch ohne Fühler. Navigieren nun zu Diagnose. / 2014 fühler wieder
verbunden. / Alles funktioniert! Doch ein Kabel gewesen?“

- **Kein Whitescreen** von der Trennung bis nach dem Wiederanstecken (ca. 4 min).
- **Home ohne Fühler:** um 20:12 laut Owner weiterhin ein Wert („wett“, als „Wert“
  gelesen); kein Foto der Startseite.
- **Diagnose 20:12 (Foto):** Produkt `Fehler`, Alter 147 s, `R21.3`, `K--.-`, `F--.-`;
  Kühlung `gueltig`.
- **Wiederkehr 20:14 (Foto):** Produkt `gueltig`, 1 s, `R21.2 K21.2 F21.2`.
- Stand Whitescreen: bei zwei von drei dokumentierten Trennungen aufgetreten
  (2026-12-02 und 2026-12-03 gegen 19:12), bei der dritten nach Spannungszyklus nicht.
  Eine Ursache (Kabel, elektrisch, Software) ist damit weder belegt noch ausgeschlossen;
  der Befund bleibt offen und intermittierend.

Fotos: `SHA256SUMS-unplug3` (SHA-256 `3c17f56344abfec2e61706590316a98a28b1c758ba8c69f7d5de65a340fa7112`), lokal.

**Befund Home-Kachel (zur Reviewentscheidung, nicht behoben):** Laut Owner blieb auf der
Startseite die Temperatur stehen, während die Diagnose den Ausfall anzeigte. Im Code
gelesen, nicht getestet: `valueOf` in `fermentation_application.cpp` fällt von gefiltert
über korrigiert auf `rawCelsius` zurück; `SensorQualityPipeline` setzt `rawCelsius_` bei
jeder Probe mit Status `Ok` (vor der Plausibilitätsprüfung) und gibt ihn auch bei
`Failed` weiter. Die Home-Kacheln zeigen kein Qualitätslabel. Damit kann dort ein alter,
auch unplausibler Rohwert ohne Warnung stehen; das widerspricht Plan §5 („ein alter Wert
erscheint nie ohne Warnung/Alter als live“). Derselbe `valueOf`-Rückfall besteht bereits
auf `main` `124418a`. Bei der dritten Trennung ist das Verhalten am Gerät gestützt: Home laut Owner weiter mit
Wert, Diagnose bei `Fehler` mit erhaltenem `R21.3` und entfallenem `K`/`F` (Foto). Der
Zahlenwert der Home-Kachel ist nicht fotografiert.

**Nachweis Home-Befund (2026-12-03, nativ, temporärer Test, kein Produktcode geändert):**
Mit den Trial-Qualitätsgrenzen zeigt Home für Produkt nach Ausfall (`quality-failed`,
korrigiert/gefiltert leer) `Status` / `21.3 C`; nach einer Probe 112,125 °C mit `Ok` und
Ausfall `Status` / `112.1 C`. Auch eine unplausible erste Probe (`Stale` ohne Filterwert) ergibt `Status` / `112.1 C`.
Alle drei Testfälle schlagen gegen die Erwartung `--.- C` fehl.
Das passt zur Diagnose am Gerät (`Fehler`, `R21.3`, `K`/`F` leer).
[Testquelle](pr221-s10/home_stale_repro.cpp.txt) (zum Ausführen als
`test/test_zz_home_stale_repro/test_zz_home_stale_repro.cpp` ablegen,
`pio test -e native -f test_zz_home_stale_repro -v`),
[Ergebnis](pr221-s10/home_stale_repro.result.txt). Korrekturvorschlag: Plan Rev. 5, §5.2.

**Nächster Schritt laut Gatepaket:** Versorgung, GND, Display-Reset und Lötstellen
stromlos prüfen (zusätzlich naheliegend: Steckverbindung des Produktfühlers).

Prüfsummen der Sitzung: `../hw-evidence-pr221/c0-retest/s8a/SHA256SUMS-touch`
(SHA-256 `dbf00db2dd641cea868553513c5902c42ff1e03ca1800a9bddf7c8b7b7769181`); `touch.log` `72edc49cbd1306a274a7743eb0d8af3fea625c04bffff7e967b7cb95cc4a4ba9`.

Lokale Logs: `../hw-evidence-pr221/c0-retest/` mit `SHA256SUMS`
(SHA-256 `76b1fd7040a8cb1413f8acd9635cd091df569cb8a5aab13028d25a8e4ab9c246`). Messboots: Baseline
`bccfc26d95893e876d494134dcd153853998b706da2405cb785c1b2bfbea367b`, `07bd874de37578993e4a58fb0334949a12dc4f6de2d720c2d12d4f1acb5fe152`; S8a
`9c16ccbcc059a6b06135e6f918eb300539e016b7ff5ec044aaa4da3bee8c5a37`, `a2bf199c81eb79613fac6f140157192a317a33c66f3131ed6ebd884dd4ea5bd9`.

### Freigaben

G-T/G-C0 wurden für die beiden genannten Hashes erteilt und ausgeführt. `G-P1`, `G-P2`,
`G-C1`, `G-C2` `NOT_GRANTED`, `C1=NOT_RUN`, `C2=BLOCKED`, `ACTUATOR_RELEASE=NO`,
`REAL_PELTIER_TEST=NOT_RUN`. Pre-Ready bleibt `NOT_RUN`.

## S10 – Kein ungültiger Temperaturwert ohne Warnung (2026-12-03)

D10 (Owner) auf Plan-SHA `e3d030bb407db09242cb6faf5adc76073134f135`
(`PLAN_FIX_VERIFICATION=PASS`, `OPEN_PLAN_BLOCKERS=0`, laut Owner). Umsetzung
`a9c594a78e69c16de161407ec9237981c4c26179`.

Geändert: `SensorQualitySnapshot::fromQualityPipeline` (nur
`SensorQualityPipeline::snapshot()` setzt `true`); die Projektion wählt die Basis allein
danach und zeigt für bewertete Rollen den gefilterten, sonst korrigierten Wert, nie den
Rohwert; Home zeigt ausser bei `Valid` das Qualitätslabel im Warnton, auch im
Home-Render-Key. `SENSOR_TUNING_COMMISSIONING` ergänzt. Diagnose, Web, Qualitätsbewertung,
Regelung und Schutzpfad unverändert; Renderer-Architektur aus S8a unverändert.

| Prüfung (sauberer Source `a9c594a`) | Ergebnis |
|---|---|
| Native Gesamtsuite | 1960/1960 PASS auf sauberem Baum (HEAD `c0b868f`, `lib/`, `main/`, `test/` gleich `a9c594a`); Log `native-clean.log` (SHA-256 `1ffedf2d86712e188471a17caf4ca9b89253e4fa01585502578accc4645d1310`, Prüfsummendatei `SHA256SUMS-native-clean`) |
| Neue Regressionstests | `test_temperature_display_validity` (T1–T8, Labels DE/EN/ES) über Producer → Application → Screenmodell Home und Technical; Pipeline-Herkunft; Home-Render-Key bei gleichem Wert mit Labelwechsel, 0 Allokationen bei unveränderter Anzeige |
| Gegenprobe ohne Änderung in Projektion/Renderer (vor dem Commit, Arbeitsbaum) | 9 der neuen Tests schlagen fehl; T7 (spätere gültige Werte) besteht erwartungsgemäss |
| Handgebaute qualifizierte Evidenz in 9 Testdateien | Herkunftsmerkmal gesetzt |
| Web-Polling-Runner | 95/95 PASS (simuliertes Netz) |
| `esp32_bringup`, `esp32_release` (`--require-clean-source-tree`), Trial-Build | PASS; Trial- und Messmarker fehlen in beiden Normalprofilen |
| `run_pre_ready_gates.sh self-check` | `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS` |
| Architekturgrenzen, Secrets | PASS |
| ELF-Strukturgrößen Trial, S8a → S10 | `SensorQualitySnapshot` 144 → 144 B, `CrossRolePlausibilityContext` 488 → 488 B, `ScreenRenderKey` 200 → 200 B, `UiRenderGate` 1168 → 1168 B |

| Build | App-Größe [B] | SHA-256 App |
|---|---:|---|
| `esp32_bringup` | 1824080 | `2a5d54097ed34c606bccf03b855c5d0976deeed085016bf4017373f314124b93` |
| `esp32_release` | 1813328 | `31b734cc819116bf9059ba39d1de42cb79219e915b4e44d1e4daafdf280ba9a1` |
| Trial S10 (nicht geflasht, keine Gates) | 1840240 | `ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b` |

Partitionstabelle `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d` (unverändert). Lokale Kopien und Logs:
`../hw-evidence-pr221/s10/`, `SHA256SUMS` (SHA-256 `caae81383a6163cabd71d3b3a809a2f0d90025d393af6ed4aade73ab35e035e6`).

Nicht ausgeführt: Gerätenachweis, esp-clang-Analyse aus dem Pre-Ready-Lauf, Pre-Ready.
**Weiter offen:** Whitescreen, `nvs`-Hashabweichung, Geräte- und Webnachweise,
`status=Ok` mit 112,125 °C am Treiber-/Samplingpfad und dessen Wirkung auf S6.
`C0=NOT_PASS`, `ACTUATOR_RELEASE=NO`. Auf dem Gerät ist weiterhin S8a (`ad99beb5…`).

## S10/C0 – Artefaktprüfung und Abnahmestand 2026-12-05

Auftrag „PR #221 – S10/C0: Geräteabnahme der Anzeige“. Review-HEAD
`7e708a80535371028b8e3c7431158ac57977fe2d`; S10-Software-Review `PASS` ohne offene
Software-Blocker laut Auftrag (auf GitHub kein eigener Review-Eintrag zu diesem HEAD).
Der Owner meldet Anwesenheit und Bereitschaft des Aufbaus. Dadurch ist keine
Voraussetzung aus Gatepaket §4 verifiziert und kein Gate erteilt.

**Kein Gerätezugriff durch den Agenten:** Der bekannte Aufbau ist integriert. Kein
Flash, kein Lesen vom Gerät, kein Öffnen des seriellen Ports.

### Artefakte (ohne Rebuild der Images)

| Prüfung | Ergebnis |
|---|---|
| `s10/SHA256SUMS` (SHA-256 `caae81383a6163cabd71d3b3a809a2f0d90025d393af6ed4aade73ab35e035e6`) und `SHA256SUMS-native-clean` | alle Einträge `OK` |
| App SHA-256 / Größe | `ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b` / 1840240 B |
| `esptool` 5.3.1 `image-info` (offline) | Version `a9c594a`, ESP-IDF `v6.1`, Build 2026-12-03 21:52:01, Checksumme und angehängter Hash gültig |
| ELF-SHA-256 im Deskriptor gleich lokaler ELF | `3a48e893924b15c2e78aaa0c9873b974b4c0a1ae4f72dbd4809af44ad352f2f1`, gleich |
| Partitionstabelle (Build-Kopie) | `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d`; installierte Tabelle nicht gelesen |
| Source-Bindung `a9c594a..7e708a8` | keine Änderung unter `main`, `lib`, `scripts`, `include`, `src`, `CMakeLists.txt`, `platformio.ini`, `sdkconfig.defaults*`, `partitions`, `dependencies.lock`, `test`; nur drei Dateien unter `docs/` |

Nicht geprüft: Gleichheit mit dem aktuellen Build-Verzeichnis, `sdkconfig`-Hash des S10-Builds.

### Digitale Läufe am 2026-12-05 (HEAD `7e708a8`, sauberer Baum)

| Lauf | Ergebnis | Log-SHA-256 |
|---|---|---|
| 15 gezielte native Suiten (Anzeigegültigkeit, Rohanzeige, Qualität, Identität, Commissioning, Evidenz, DS18B20-Sampling, UI-Modelle, Touch-UI, Press-Dispatcher, Renderergrenze, Allokationen, Web-Routen, Raw-Touch, Regelkette) | 550/550 PASS | `14c44431254620792b9e1f718f8aa514b90616257be9ff192f0e6c48de5f5e2f` |
| Web-Polling-Runner (simuliertes Netz, keine Browser-Hardware) | 95/95 PASS | `d3ecc529637d7c2c3a6108fe32c993ead9377693b60e9d35a55192d19256d912` |
| Host-LVGL-Replay (Rezept aus S8a, nur Zielverzeichnis angepasst; LVGL 9.6.0~1 mit `LV_CONF_SKIP`) | 7/7 PASS | `d2cbc56bbe02ef72892f19f02112be11652348ded1e4f3dd907e5f5d9f470db4` |

Logs: `../hw-evidence-pr221/s10/c0-2026-12-05/`, `SHA256SUMS`
(`3dd91abcb5752c9d601447ed0c9e02d537314a5c63cfa5823434035bf7562d21`). Der Replay prüft
die Widget-Schicht, nicht Panel, Treiber oder ESP-IDF-Konfiguration. Die Gesamtsuite
1960/1960 vom S10-Stand wurde nicht wiederholt.

### Bewertung gegen den C0-Vertrag

„S8a“ ist ein Gerätenachweis eines anderen Images und kein S10-Nachweis. S10 ändert
Projektion und Home-Darstellung; frühere Beobachtungen dazu werden nicht übertragen.

| Kriterium | Digital (S10) | Gerät (Referenz S8a, 2026-12-03) | S10 am Gerät | Offen / Messgrenze |
|---|---|---|---|---|
| Home | PASS (T1–T8, DE/EN/ES) | Home vollständig; alter Wert ohne Warnung bei Ausfall (durch S10 adressiert) | `NOT_RUN` | Label, Warnton und `--.- C` am Panel |
| Technical | PASS (Screenmodell T1–T8) | nicht eigens belegt | `NOT_RUN` | |
| Diagnose | PASS (UI-Modelle; von S10 unverändert) | Seiten 3/9, 5/9, 6/9; `Fehler` und Wiederkehr fotografiert | `NOT_RUN` | |
| `Valid` / `Stale` / `Failed` | PASS (Fixtures) | `gueltig` und `Fehler` gesehen; `Stale` nicht belegt | `NOT_RUN` | |
| Wiedererkennung | PASS (Fixtures T4, T7, Sensoridentität) | Produkt nach Wiederanstecken `Ok`/`gueltig` | `NOT_RUN` | |
| Rollenzuordnung | Bindungslogik PASS (Commissioning-/Identitätstests) | Produkt und Kühlkörper durch Anwärmen; Schrankluft nur durch Ausschluss | `NOT_RUN` | eindeutiger Schrankluft-Nachweis |
| Web-API | PASS (`stale`/`failed`: `valid=false`, `valueCelsius=null`) | `NOT_RUN` | `NOT_RUN` | Antwort mit UART-Zeitbezug |
| Browseranzeige | simuliert 95/95 | `NOT_RUN` | `NOT_RUN` | reale Browseranzeige |
| Touch | Fixtures PASS | Ownerurteil: flüssig, leichte Verzögerung wie früher | `NOT_RUN` | keine Zeitmessung; Baseline-Touch `NOT_RUN` |
| Seitenwechsel | Replay PASS | bedient, nicht gemessen | `NOT_RUN` | Vergleich nach Plan §8.2, Diagnose-Pager |
| Displaystabilität | nicht digital belegbar | **Whitescreen** | `NOT_RUN` | siehe unten |
| UART / Heartbeat | – | ruhig 1000/1010/1040 ms; Bediensitzung 1000/1020/1310 ms | `NOT_RUN` | |
| Heap | – | ruhig Tiefststand 22532/21192 B; Bediensitzung 14384 B | `NOT_RUN` | Reservebewertung durch Owner offen |
| Stack | ELF-Strukturgrößen S8a→S10 unverändert (statisch) | Main-HWM ruhig 7376 B; Bediensitzung 5600 B | `NOT_RUN` | statisches Indiz, keine Messung |
| LVGL | Replay und 0-Allokations-Test PASS | ruhig 0 Vollaufbauten; Pool-Peak 13844 B, Bediensitzung 15816 B; kein RAM-Skip | `NOT_RUN` | |

Die S8a-Referenz und die Baseline `debe6e8f…` werden weiterverwendet.

### Offene Befunde (unverändert)

- **Whitescreen:** intermittierend, bei zwei von drei dokumentierten Trennungen des
  Produktfühlers; Ursache offen. Die dritte Trennung ohne Auftreten schließt ihn nicht.
- **112,125 °C mit `status=Ok`:** S10 verhindert den Wert auf Home und Technical
  (T2/T3, digital). Treiber-/Samplingpfad und Wirkung auf S6 bleiben offen.
- **`nvs`-Abweichung** im Baseline-Lauf: `phy_init`-Erklärung nicht bewiesen.
- Startverhalten nach 12-V-Aus/Ein (erst nach EN-Reset): nicht untersucht.

In den digitalen Läufen dieses Tages ist kein neuer Softwarefehler aufgetreten; kein
Code geändert.

**Ergebnis:** `S10_ARTIFACT_VERIFICATION=PASS`, `S10_DIGITAL_CHECKS=PASS` (im oben
genannten Umfang), `S10_DEVICE_ACCEPTANCE=NOT_RUN`, **`C0=NOT_PASS`**. Nächster Schritt:
Fachperson nach [Gatepaket](R1_C0_GATE_PACKAGE.md) §4–§6. `C1=NOT_RUN`, `C2=BLOCKED`,
`ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`, `PRE_READY_LOCAL_GATES=NOT_RUN`.

### Nachtrag 2026-12-05 – reale S10-Abnahme angefordert

Aufträge „Realer S10-Gerätenachweis (C0)“ und „Ergänzungsauftrag zur realen
S10-Abnahme“. Abnahmegegenstand ist der integrierte Aufbau. Der Owner hat Anwesenheit
und Bereitschaft gemeldet; Freigabe und Firmwarewechsel dort liegen bei der
qualifizierten erwachsenen Fachperson. G-T/G-C0 für `ec686f4b…` `NOT_GRANTED`.

Geprüft (lesend): kein neuer PR-Kommentar seit dem Handover, keine neuen Dateien unter
`../hw-evidence-pr221/`, keine Gerätenachweise unter den Uploads. Ein bereitgestellter
S10-Stand ist nicht belegt. Kein Gerätezugriff, kein Build, kein digitaler Lauf, keine
Codeänderung. P1–P23 stehen im [Protokoll](R1_C0_GATE_PACKAGE.md#6-ergebnisprotokoll-s10)
auf `NOT_RUN`.

**Whitescreen – Ownereinschätzung (Hypothese):** wahrscheinlich Kabel- bzw.
Kontaktproblem. Frühere Aussagen vom 2026-12-03: zuerst eher nicht die Verkabelung, weil
der Ausfall zweimal nach dem Abziehen des Fühlers kam; nach der dritten Trennung ohne
Ausfall die Frage, ob es doch ein Kabel war. Weder belegt noch ausgeschlossen. Kein
Renderer-Umbau.

**Stand:** `S10_FUNCTION=NOT_RUN`, `DISPLAY_STABILITY=NOT_RUN` (S10), NVS-Abweichung und
Rohprobe 112,125 °C `OPEN`, `C0=NOT_PASS`, `ACTUATOR_RELEASE=NO`.

## S10/C0 – Realer Gerätenachweis 2026-12-05

Image S10 `ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b` (Source
`a9c594a`), Repository-HEAD beim Lauf `135cf2b` (nach S10 nur Dokumentation). Freigabe,
Rollenverteilung (Agent führt aus, Owner beobachtet und bedient) und Punkt-für-Punkt-Ergebnis:
[Gatepaket §5/§6](R1_C0_GATE_PACKAGE.md#5-freigabe). Logs, Fotos, Ownerangaben und Skripte:
`../hw-evidence-pr221/s10/c0-real/`, `SHA256SUMS`
`95f2734f05c6b193d20702f41b8523164bd3b5d415353a02b013b7f212b5dc54`. Ersetzt den Stand
„S10 am Gerät `NOT_RUN`“ der Abschnitte davor.

### Messwerte

| Messwert | S8a Boot 1/2 | S10 Boot 1/2 | S8a Bedienung (ohne Web) | S10 Sitzung 1 | S10 Sitzung 2 |
|---|---|---|---|---|---|
| Heartbeat Median/p95/max (ms) | 1000/1010/1040 beide | 1000/1010/1040, 1000/1010/1050 | 1000/1020/1310 | 1000/1010/1320 | 1000/1010/1310 |
| Interner Heap Tiefststand (B) | 22532/21192 | 22820/22844 | 14384 | 10704 | 8340 |
| Main-Stack HWM (B) | 7376 | 7376 | 5600 | 7200 | 6592 |
| LVGL-Pool Peak (B) | 13844 | 13844 | 15816 | 14504 | 15052 |
| `ui_skipped_low_memory` (kumuliert) | 0 | 0 | 0 | 37 | 1 |

Ruhige Boots S10, 90-s-Fenster: Projektionen 14/6, Vollaufbauten, Anlage und Löschung 0
(S8a Projektionen 9/3). Renderzeit Median/p95 18099/21100 und 18082/21202 µs (S8a
17493/18919 und 16215/18207).

Sitzung 2, `ui_render`-Fenster mit Seitenwechseln: Median 17,5–18,1 ms, p95 235–345 ms.
S8a-Fenster mit Navigation: p95 233–324 ms. Abfolge und Anzahl sind verschieden.
Angelegte minus gelöschte Widgets am Ende 28, wie nach dem UI-Aufbau.

### RAM-Befund unter Bedienung und Web

- Das RAM-Gate lässt den UI-Schritt (Darstellung und Touch) aus, wenn der größte freie
  interne Block unter die Schwelle fällt. S1: Zähler 1, 3, 33, 37 bei 68,8 / 106,5 / 119,1 /
  656,2 s; S2: 1 bei 390,4 s (17:02:30). Zeitlich überwiegend neben Web-Nutzung; Ursache
  nicht belegt. Das Gate stammt aus PR #203 und ist im S10-Diff unverändert.
- Heap-Tiefststand S2 fortschreitend 22800 (5 s), 21128 (33 s), 14796 (245 s), 10048 (522 s),
  8340 (787 s). Das letzte Fenster enthält den Login des Agenten vom PC um 17:08:57
  einschließlich Schlüsselableitung und zugleich weitere Bedienung; eine Zuordnung ist nicht belegt.
- Frühere Messung mit anderem Image und anderer Last, nur als Anhaltspunkt: PR #209,
  Browser-Phase `internal_min` 17104 B, größter Block 18432 B
  ([PR209-Evidence](PR209_Q4_HTTPD_8704_HW_20261024.md)).
- Der Owner meldete flüssige Bedienung von Web und Display.

### Sensortrennung und Web

Produkt `MissingSample` von 478,8 bis 503,8 s, ab 508,8 s `Ok` (5-s-Raster). Davor bei
473,8 s `E ds18b20: ds18b20_get_temperature(170): reset bus error` beim Eingriff. Sensorwerte
S2: Luft 22,00–22,19, Kühlung 35,00–35,19, Produkt 20,94–21,06 °C; `run_active=0`,
`fault_code=0x0000` in S1 und S2. Zwei `httpd_sock_err … recv : 104` in S2 (581,0 und
637,0 s), drei in S1.

### Ergebnis

`S10_FUNCTION=PASS` für die belegten Zustände; `Stale` am Display sowie Diagnose und Web im
Fehlerzustand `NOT_RUN`. `DISPLAY_STABILITY`: kein Whitescreen in den aufgenommenen
Fenstern, historische Whitescreens als `FOLLOW-UP`. `NVS_DEVIATION=OPEN`,
`RAW_SAMPLE_112C=OPEN`.

`C0_TECHNICAL_EVIDENCE=PARTIAL`: Ein vollständiger technischer C0-Nachweis liegt nicht vor.
P1 (vollständige §4-Bestätigung vor dem Flash), P11 sowie P21 und P23 (§8.2-Vergleich unter
Bedienung/Web-Last) sind `NOT_RUN`.

`C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS` (Ownerentscheid 2026-12-05): P20 und P22 vom
Owner bewertet, P21 und P23 als Abweichung akzeptiert, auf die dort genannten
Gerätenachweise verzichtet. Wortlaut und Abweichungsliste:
[Gatepaket §6](R1_C0_GATE_PACKAGE.md#ownerentscheid-2026-12-05).
`P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS`: funktionale Zuordnung der drei Sensoren
bestätigt und mit den S1/S2-Aufnahmen abgeglichen, Whitescreen-Bewertung und nachträgliche
Kenntnisnahme; P1 als Nachweis bleibt `NOT_RUN`.
[Ownerentscheid P1 und Abgleich](R1_C0_GATE_PACKAGE.md#ownerentscheid-p1-2026-12-05).
`ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`; kein Programmstart, keine Parameter,
kein Produktcode geändert. C1, C2 und die finale R1-Qualifikation bleiben eigene offene Gates.

### Offene Punkte nach dem Gerätelauf

- **P1, Gate-Evidence:** §4 war beim Flash nicht vollständig bestätigt
  ([Gatepaket §5](R1_C0_GATE_PACKAGE.md#5-freigabe)). Abweichungen laut
  [Ownerentscheid P1](R1_C0_GATE_PACKAGE.md#ownerentscheid-p1-2026-12-05) akzeptiert; nicht
  nachgewiesen bleiben die unveränderte `state_store`-Bindung, eine stromlose
  Whitescreen-Prüfung und die Kenntnisnahme vor dem Flash.
- **Speicher unter Web-Last** (`FOLLOW-UP`, referenziert in
  [#27](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/27)): Heap-Tiefststand
  10704 / 8340 B, 37 / 1 ausgelassene UI-Schritte, Lastprofile nicht vergleichbar. Die reale
  R1-Ressourcenqualifikation bleibt offen (#36/#37); kein Optimierungsauftrag.
- **`PERSIST_HASH_CHANGE_SINCE_20261203=OPEN`:** Vor dem S10-Flash am 2026-12-05 erfasst:
  `nvs` `aea77702e030725a66f3fca7e0bbfd92044669bc9a3afb29763e993cc99bcf3a`, `state_store`
  `07f4d551df87cbebab624e97ffd1702f6c6b1958b51cf7d79a59f5d07e9fbdb4`. Zuletzt am 2026-12-03
  erfasst: `nvs` `b17f76df505a9f26bce5699b2c2a8e2b2c1061e30cc20e776dd2e187fbff5949`,
  `state_store` `8c89180d3358d9f0d049818eb02d5b3a5c57e18b3ac3822df5b8a8549e47a772`. Zeitpunkt,
  Ursache und Wirkung sind nicht festgestellt. Davon getrennt: Die Integritätsprüfung des
  S10-Flashfensters (P3) ist bestanden (vorher gleich nach Boot 2). Nach den beiden
  Bediensitzungen wurden die Hashes nicht gelesen. Für eine spätere Integritätsbewertung
  (#36) zu berücksichtigen.
- **`NVS_DEVIATION=OPEN`:** `nvs`-Änderung im Baseline-Lauf vom 2026-12-03.
- **Historische Whitescreens** (`FOLLOW-UP`, historisch): laut Owner kein aktueller
  Funktionsmangel, wahrscheinlich Verkabelungsproblem; Ursache nicht abschließend
  nachgewiesen, keine stromlose Prüfung dokumentiert. In den S10-Aufnahmen nicht aufgetreten.
  Das Abbruchkriterium im [Gatepaket §3](R1_C0_GATE_PACKAGE.md#3-erwartungen-und-beobachtungen)
  bleibt unverändert.
- **Rohprobe 112,125 °C `status=Ok`:** offen; in den S10-Aufnahmen nicht aufgetreten,
  Ursache nicht belegt.
- **Web-Sitzung, sporadisch:** Direktaufruf der Temperatur-API im Handybrowser 2026-12-05
  17:01 `session-required` trotz kurz zuvor angemeldeter Oberfläche; nicht reproduziert,
  nicht untersucht.
- **[#222](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/222):** eigenständiger
  Follow-up (Home-Kacheln, Taste `Meldungen`).
