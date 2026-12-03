# R1 – Gatepaket C0 für Anzeige und Renderer, PR #221

**Status der Wiederholung**: `C0_RETEST=NOT_PASS` (2026-12-03: erneuter Whitescreen mit
S8a nach Abziehen des Produktfühlers; ruhige Ansicht gemessen). Vor einer weiteren
Runde stromlose Prüfung nach §3. `ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`.
[Ergebnisse, Abweichungen und offene Punkte](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#c0-gerätevergleich-nach-plan-8182).
D8 ist für [Plan Rev. 4 mit B1](../tasks/r1-sensor-display-and-control-trial-plan.md)
auf `42819f9aad6b84838c94ca4cd57c92abc172edc2` erteilt.
Der Lauf vom 2026-12-02 mit dem früheren Image bleibt historisch `NOT_PASS`.
Sein Hash und seine Logs stehen in der
[Evidence](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#c0-lauf-2026-12-02-not_pass-app-geflasht-anzeige-nicht-bestanden).
R221-4 wurde für den damaligen Stand unabhängig verifiziert. Für S8a/S9 sind
Independent Full Review und Fix Verification abgeschlossen (§1); die ausdrücklichen
Hash-Gates bleiben offen. Gerätearbeiten und deren Sicherheitsbeurteilung liegen bei
einer qualifizierten erwachsenen Fachperson.

## 1. Image und Nachweise zur Wiederholung

Die Angaben unten beschreiben den ausgeführten S8a-Lauf vom 2026-12-03. Das S10-Image
([Evidence](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#s10--kein-ungültiger-temperaturwert-ohne-warnung-2026-12-03))
ist nicht darin gebunden und braucht ein eigenes Gatepaket mit neuen G-T/G-C0.

| Feld | Wert |
|---|---|
| Source-HEAD | `e7077a4f72045eee3b7b3ca7d97cb2e9ecff734e` (sauber, `SOURCE_TREE_CLEAN=YES`) |
| Build | `python3 scripts/build_r1_control_trial.py --clean` (`esp32_bringup` mit `APP_R1_CONTROL_TRIAL`) |
| App-Datei | `../hw-evidence-pr221/s8a/esp32_fermentationsschrank.s8a-e7077a4.bin` (1 840 144 B) |
| SHA-256 App | `ad99beb53db645b92c24f13faf87d1732043701eedc3c4aed9e3e7d9c78af4f0` |
| SHA-256 Partitionstabelle | `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d` |
| Digitalprüfung | [Evidence](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md) |
| Independent Full Review | Review-HEAD `ea08938b129f02347615e2f0a7cd3f84939d0532`: `PASS`, `FIX_VERIFICATION=PASS`, `OPEN_BLOCKERS=0`, `KISS_REVIEW=PASS` (laut Owner-Auftrag vom 2026-12-03) |
| Artefaktprüfung und Messgrenzen | [Evidence](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#artefaktprüfung-vor-c0-2026-12-03-ohne-neuen-build) |
| Gerätevergleich | `NOT_PASS` (2026-12-03, siehe Evidence) |
| Instrumentierte Vergleichsbasis | Source `c626038ae5c598aa37bbfc156a3ae510df406ec9` auf Code `307c38281447243a1abed5a226cfa337bff3e9a3`. App `../hw-evidence-pr221/s8a/esp32_fermentationsschrank.baseline-c626038.bin` (1 835 168 B), SHA-256 `debe6e8fff9e4977ca7aa7f2d94c086a3fde3dcd8e1a24595411cac0083dd697`. Partitionstabelle bytegleich zum S8a-Image. `c626038` ist nur lokal vorhanden; Bindung über [Messpatch und Tree](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#baseline-source-bindung). G-T/G-C0 für diesen Vergleichshash am 2026-12-03 erteilt und ausgeführt. |

## 2. Ablauf C0 nach Freigabe (App-only, kein Erase)

1. Port `/dev/ttyUSB0` (FT232, Autoreset RTS→EN, DTR→IO0) fuer die Sitzung dauerhaft offen halten (Logger).
2. Read-only: installierte Partitionstabelle (`0x8000`, 3072 B) lesen; muss der Build-Tabelle entsprechen, sonst Abbruch ohne Flash.
3. Read-only: SHA-256 von `nvs` (24 KiB) und `state_store` (1 MiB) als Integritaetsvergleich (nur Hash, keine Sicherungskopie).
4. **Einmalig App-only:** `esptool write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x10000 <App-Datei>`, danach `verify-flash`
   (`Hash of data verified` + `digest matched`). Kein `erase_flash`, kein Bootloader-/Partitionstabellen-/NVS-/`state_store`-Schreiben.
5. Ein Reset, passiv beobachten (ca. 3 min); Display parallel beobachten.
6. Danach erneut `nvs`/`state_store`-Hash: unveraendert.

**Nicht Teil von C0:** Programmstart, Aktorfreigabe, `planner set`, `thermal set`, jede Parametrierung, Peltierbetrieb, Luefterregelung.
Erlaubt als rein lesend: `trial status`, `planner show`, `thermal show`. Kein anderer Befehl.

## 3. Erwartungen und Beobachtungen

**Bootlog:** `real actuators: initial_off; build policy flag only, not a physical inhibit …`; `peltier bridge: ready_initial_all_off
chain=attached_to_control_chain …`; `R1_TRIAL TRIAL_NOT_COMMISSIONED … control_chain_attached=YES initial_outputs=OFF
real_gpio_bts7960_outputs_possible=YES`; `R1_TRIAL peltier_power_path_must_be_physically_disconnected_for_C0_C1=EXTERNAL_PRECONDITION`;
`ds18b20 sampler: started`; `R1_TRIAL_UART_RX_READY result=PASS`; Ausgaenge `ready_inactive`; keine Panic/WDT/`E`-Zeilen ausser den bekannten
Warnungen (WiFi-Authmode, LCD-Callback).

**Sensorstatus (`R1_TRIAL_RAW`/`R1_TRIAL_STATUS`, alle 5 s):** je Rolle `status=Ok`, `age_ms` typisch unter ca. 2,5 s;
`R1_TRIAL_THERMAL status=unconfigured reason=not_configured`; `R1_TRIAL_PLANNER state=absent`; `run_active=0`; `fault_code=0x0000`.

**Anzeige und Rollen.** Die gespeicherten ROM-Bindungen für Schrankluft, Produkt
und Kühlkörper mit UART und einzelnem Anwärmen jeder Sonde am Gerät belegen.
Temperaturstatus und Diagnose zeigen bei qualifizierter Qualität `Valid` das
Label `gültig` (`valid` / `válido`). Frische unqualifizierte lokale Rohwerte
zeigen `roh` (`raw` / `crudo`). In der Diagnose die sichtbaren Roh-,
korrigierten und gefilterten Werte sowie das Alter prüfen.

**Fehlende Messwerte und Wiederkehr.** Bei physisch stromlosem
Peltier-Leistungspfad eine Sonde abziehen und den Verlauf für genau diese Rolle
über UART, Display und Web abgleichen. Die lokale Rohbasis läuft nach der
bestehenden 5000-ms-Frischegrenze ab. Bei qualifizierten Werten gelten die
vorhandenen `Stale`-/`Failed`-Übergänge. Ein lokal noch sichtbarer alter Wert
braucht das Warnlabel. Bei fehlendem Wert steht der jeweilige Platzhalter.
Nach Wiederanstecken Wert und Qualität der Rolle bis zur Erholung beobachten.

**Web (D9).** Die tatsächliche Browseranzeige und die aufgezeichnete
Read-only-Statusantwort mit dem Sensorstatus zeitlich abgleichen. Ein frischer
qualifizierter Wert erscheint numerisch. Für `Stale`/`Failed` zeigt die
Statusantwort `valid=false` und `valueCelsius=null`, der Browser `--` mit Grund.
Bei veraltetem Abruf darf der Browser die letzte Anzeige gedimmt mit Abrufalter
zeigen. Die Frische des Abrufs ist getrennt von der Sensorqualität nachzuweisen.
Die 5000-ms-Grenze betrifft die lokale Rohbasis.

**Teilupdates, Bedienung und RAM.** Die Vergleichsszenarien aus
[Plan §8.2](../tasks/r1-sensor-display-and-control-trial-plan.md#82-vergleich-der-renderer-ressourcen)
in gleichen Zeitfenstern erfassen. Screen-Projektionen, LVGL-Vollaufbauten,
Anlage/Löschung, Text-/Style-/QR-Updates und Touch-Feedback anhand von
`ui_render` und der sichtbaren Anzeige auswerten. `resources`,
`resources_lvgl` und `ui_render_memory` liefern Heap-, Stack-, Pool- und
Baukosten. Renderzeit aus den Stichproben und Heartbeat aus UART getrennt
bewerten (Median/p95). Der Zielwert des Heartbeat-Medians liegt bei ca.
1000 ms. Touch-Latenz und kritische RAM-Reserve gemeinsam mit der Baseline
bewerten. Für gleiche sichtbare Werte im stabilen Zeitfenster sind die
Zählerdifferenzen für Projektionen, Vollaufbauten und Widgetänderungen null.
Abweichungen und fehlende Messungen offen ausweisen.

**Abbruchkriterien.** Whitescreen, Panic/WDT/Abort/Backtrace, unerwartete
`E`-Zeilen oder Ausgangsaktivität, Abweichungen bei Partitionstabelle oder
Hash, der Sampler startet nicht, dauerhaft unplausibler Rohwert ohne
Sensoreingriff oder eine Heartbeat-Lücke über 3000 ms. Abbruch ohne Restore
nach dem bestehenden DEV-Verfahren. Bei erneutem Whitescreen bleibt C0
`NOT_PASS`. Vor einer Korrekturrunde Versorgung, GND, Display-Reset und
Lötstellen stromlos prüfen. Die Ursache des historischen Whitescreens ist offen.

## 4. Vom Owner am Geraet zu bestaetigen (nicht vermutet; Antworten stehen aus)

1. **Peltier-Leistungspfad physisch getrennt oder stromlos** (nicht Software, nicht `EN`/Reset, nicht das Buildflag): wie genau (Klemmen/Versorgung)?
2. **Versorgung/Lasten:** welche Quellen liegen an (ESP32/FT232, 12-V-Zweig?), welche Lasten sind angeschlossen (Luefter OUT1/OUT2; kein Summer in R1).
   Das Trial-Image haengt die Aktorkette an; ohne Programmstart und ohne gueltige Parameter gibt es keine Freigabe, das ersetzt aber keine physische Trennung.
3. **Sensoren:** alle drei DS18B20 wie bisher verdrahtet; Bindung im `state_store` unveraendert.
4. **Aufbau:** FT232 `/dev/ttyUSB0` verbunden und stabil.
5. **Kenntnisnahme:** C0 belegt die aktorlose Anzeige und die am Aufbau
   beobachteten Ressourcen und Bedienung. Release-, Regel- und Peltiernachweise
   haben eigene Gates.
6. **Review:** erledigt für S8a/S9 (§1); die Source-Bindung des unter §1
   vorgelegten Images ist in der Evidence geprüft.

## 5. Freigabe

G-T/G-C0 wird nur durch eine ausdrueckliche Ownerfreigabe erteilt, die den Image-Hash aus §1 nennt und §4 bestaetigt. Ohne sie: `FLASH=NO`.
C1 erfordert zusaetzlich G-P1 (Parameter inkl. Thermal-Schutz) bei weiterhin stromlosem Peltier; C2 zusaetzlich G-P2 und die bestaetigte unabhaengige Absicherung.
