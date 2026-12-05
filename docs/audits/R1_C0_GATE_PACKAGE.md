# R1 – Gatepaket C0 für Anzeige und Renderer, PR #221

**Stand 2026-12-05:** Paket auf S10 gebunden. `S10_DEVICE_ACCEPTANCE=NOT_RUN`,
`FLASH(ec686f4b…)=NOT_RUN`, G-T/G-C0 für diesen Hash `NOT_GRANTED`, `C0=NOT_PASS`,
`ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`. Auf dem Gerät ist zuletzt S8a
(`ad99beb5…`) geschrieben worden.
[Artefaktprüfung und Bewertung nach Kriterien](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#s10c0--artefaktprüfung-und-abnahmestand-2026-12-05).

**Zuständigkeit.** Der vorhandene Aufbau ist integriert (Ownerangabe 2026-12-03:
nur mit 12 V betreibbar, Lüfter und BTS7960-Logik angeschlossen, Peltier-Leistung nicht
angeschlossen). Flash, Zugriffe am seriellen Port, physische Prüfungen und
Sicherheitsfreigaben liegen dort bei einer qualifizierten erwachsenen Fachperson. Ein
Agent flasht und prüft real nur an einem eigenständigen, sicheren USB-Displayprüfstand
ohne angeschlossene Leistungsaktoren.

**Bereitschaft:** Der Owner meldet am 2026-12-05 Anwesenheit und Bereitschaft des
Aufbaus. Das ist weder G-T/G-C0 für den S10-Hash noch eine Bestätigung der Punkte in §4.
Abnahmegegenstand ist der integrierte Aufbau; ein zusätzlicher Prüfstand ist keine
Voraussetzung (Ergänzungsauftrag 2026-12-05).

Frühere Läufe: 2026-12-02 (`bbaaa764…`) `NOT_PASS`, 2026-12-03 (S8a) `NOT_PASS`
(Whitescreen). [Evidence](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#c0-gerätevergleich-nach-plan-8182).

## 1. Image und Nachweise (S10)

| Feld | Wert |
|---|---|
| Source-HEAD | `a9c594a78e69c16de161407ec9237981c4c26179` (`SOURCE_TREE_CLEAN=YES`) |
| Freigegebener Plan | Rev. 5 mit B1, D10: `e3d030bb407db09242cb6faf5adc76073134f135` |
| Build | `python3 scripts/build_r1_control_trial.py --clean` (`esp32_bringup` mit `APP_R1_CONTROL_TRIAL`) |
| App-Datei | `../hw-evidence-pr221/s10/esp32_fermentationsschrank.s10-a9c594a.bin` (1 840 240 B) |
| SHA-256 App | `ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b` |
| SHA-256 ELF (gleich Wert im App-Deskriptor) | `3a48e893924b15c2e78aaa0c9873b974b4c0a1ae4f72dbd4809af44ad352f2f1` |
| SHA-256 Partitionstabelle (Build) | `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d` |
| Software-Review S10 | `PASS`, keine offenen Software-Blocker (laut Owner-Auftrag vom 2026-12-05, Review-HEAD `7e708a80535371028b8e3c7431158ac57977fe2d`) |
| Gerätevergleich S10 | `NOT_RUN` |
| Referenzmessungen (nicht S10) | S8a `ad99beb53db645b92c24f13faf87d1732043701eedc3c4aed9e3e7d9c78af4f0`, instrumentierte Baseline `debe6e8fff9e4977ca7aa7f2d94c086a3fde3dcd8e1a24595411cac0083dd697`; [Messwerte](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#messwerte-je-boot-1--boot-2). Allein wegen S10 wird die Baseline nicht erneut geflasht. |

## 2. Ablauf C0 nach Freigabe (App-only, kein Erase)

Ausführung beim integrierten Aufbau durch die Fachperson.

1. Port `/dev/ttyUSB0` (FT232, Autoreset RTS→EN, DTR→IO0) fuer die Sitzung dauerhaft offen halten (Logger).
2. Read-only: installierte Partitionstabelle (`0x8000`, 3072 B) lesen; muss der Build-Tabelle entsprechen, sonst Abbruch ohne Flash.
3. Read-only: SHA-256 von `nvs` (24 KiB) und `state_store` (1 MiB) als Integritaetsvergleich (nur Hash, keine Sicherungskopie).
4. **Einmalig App-only:** `esptool write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x10000 <App-Datei>`, danach `verify-flash`
   (`Hash of data verified` + `digest matched`). Kein `erase_flash`, kein Bootloader-/Partitionstabellen-/NVS-/`state_store`-Schreiben.
5. Ein Reset, passiv beobachten (ca. 3 min); Display parallel beobachten.
6. Danach erneut `nvs`/`state_store`-Hash: unveraendert. Eine Abweichung wird mit den
   zugehoerigen Bootzeilen festgehalten und gilt nicht als bestanden. Die `nvs`-Abweichung
   vom 2026-12-03 ist nicht belegt erklaert.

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

**S10, Home und Technical.** Je Rolle gilt:

| Zustand | Home/Technical: Wert | Home-Kachelüberschrift |
|---|---|---|
| qualifiziert `Valid` | gefiltert, sonst korrigiert | `Status` |
| qualifiziert `Stale` mit Filter- oder Korrekturwert | letzter gültiger Wert | `veraltet`, Warnton |
| qualifiziert `Stale` ohne diese Werte | `--.- C` | `veraltet`, Warnton |
| qualifiziert `Failed` | `--.- C` | `Fehler`, Warnton |
| Rolle ohne Qualitäts-Pipeline, frischer Rohwert | Rohwert | `roh`, Warnton |

Ein Rohwert erscheint bei qualifizierter Rolle auf Home und Technical nie. Die Diagnose
zeigt Rohdaten weiterhin mit Label bzw. Alter.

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

## 4. Von der Fachperson am Gerät zu bestätigen (nicht vermutet; offen)

Die Angaben vom 2026-12-03 galten für `debe6e8f…`/`ad99beb5…` und werden nicht übernommen.

1. **Peltier-Leistungspfad physisch getrennt oder stromlos** (nicht Software, nicht `EN`/Reset, nicht das Buildflag): wie genau (Klemmen/Versorgung)?
2. **Versorgung/Lasten:** welche Quellen liegen an, welche Lasten sind angeschlossen (Lüfter OUT1/OUT2; kein Summer in R1).
   Das Trial-Image hängt die Aktorkette an; ohne Programmstart und ohne gültige Parameter gibt es keine Freigabe, das ersetzt keine physische Trennung.
3. **Sensoren:** alle drei DS18B20 verdrahtet; Bindung im `state_store` unverändert.
4. **Serieller Zugang:** FT232 verbunden und stabil. Nach dem Spannungszyklus am 2026-12-03 startete das Board erst nach EN-Reset (Ursache nicht untersucht).
5. **Whitescreen:** Der Owner hält ein Kabel- bzw. Kontaktproblem für wahrscheinlich (Hypothese, nicht belegt). Eine durchgeführte
   stromlose Prüfung (§3) mit Befund festhalten. Eine allgemeine Ursachenanalyse ist keine Voraussetzung für die Bewertung von S10.
   Die Sicherheitsbeurteilung des Aufbaus bleibt bei der Fachperson; das Abbruchkriterium in §3 gilt unverändert.
6. **Kenntnisnahme:** C0 belegt die aktorlose Anzeige und die beobachteten Ressourcen und Bedienung. Release-, Regel- und Peltiernachweise haben eigene Gates.

## 5. Freigabe

G-T/G-C0 für `ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b`: **`NOT_GRANTED`**.
Die Freigabe muss diesen Hash nennen und §4 bestätigen. Ohne sie: `FLASH=NO`.
C1 erfordert zusätzlich G-P1 (Parameter inkl. Thermal-Schutz) bei weiterhin stromlosem Peltier; C2 zusätzlich G-P2 und die bestätigte unabhängige Absicherung.

## 6. Ergebnisprotokoll S10 (von der Fachperson auszufüllen)

Name/Funktion: ______  Datum: ______  Aufbau: ______
Ergebnis je Zeile: `PASS`, `FAIL` oder `NOT_RUN`. Fehlt ein Nachweis, bleibt es `NOT_RUN`.

| Nr. | Prüfpunkt | Zeit | Beobachtung | Log/Foto | Ergebnis |
|---|---|---|---|---|---|
| P1 | §4 bestätigt, G-T/G-C0 mit S10-Hash | | Owner meldet 2026-12-05 Anwesenheit/Bereitschaft; keine Bestätigung der Fachperson, G-T/G-C0 `NOT_GRANTED` | | `NOT_RUN` |
| P2 | Partitionstabelle vorher gleich Build | | | | `NOT_RUN` |
| P3 | `nvs`/`state_store`-Hash vorher und nachher | | | | `NOT_RUN` |
| P4 | App-only-Flash und `verify-flash` | | | | `NOT_RUN` |
| P5 | Bootlog nach §3, `App version a9c594a` | | | | `NOT_RUN` |
| P6 | Home, alle Rollen, Werte und Kachelüberschrift | | | | `NOT_RUN` |
| P7 | Technical, alle Rollen | | | | `NOT_RUN` |
| P8 | Diagnose: Roh, korrigiert, gefiltert, Alter, Qualität | | | | `NOT_RUN` |
| P9 | Rollenzuordnung je Sonde einzeln (Schrankluft, Produkt, Kühlkörper) | | | | `NOT_RUN` |
| P10 | `Valid` am Gerät | | | | `NOT_RUN` |
| P11 | `Stale` am Gerät (sonst Verweis auf Fixtures) | | | | `NOT_RUN` |
| P12 | `Failed` am Gerät (sonst Verweis auf Fixtures) | | | | `NOT_RUN` |
| P13 | Wiedererkennung, Rolle unverändert, übrige Rollen stabil | | | | `NOT_RUN` |
| P14 | Web-API Read-only-Antwort, zeitlich zu UART | | | | `NOT_RUN` |
| P15 | Browseranzeige inkl. Abrufalter | | | | `NOT_RUN` |
| P16 | Touch-Reaktion | | | | `NOT_RUN` |
| P17 | Seitenwechsel und Diagnose-Pager | | | | `NOT_RUN` |
| P18 | Displaystabilität, Beobachtungsdauer, Whitescreen ja/nein | | | | `NOT_RUN` |
| P19 | UART: keine Panic/WDT, Rohwert-Ausreißer notieren | | | | `NOT_RUN` |
| P20 | Heartbeat Median/p95/Maximum | | | | `NOT_RUN` |
| P21 | Heap frei/Tiefststand/größter Block | | | | `NOT_RUN` |
| P22 | Main-Stack HWM | | | | `NOT_RUN` |
| P23 | LVGL-Pool, `ui_render`, `ui_skipped_low_memory` | | | | `NOT_RUN` |

Physische Fehlereingriffe (P11–P13) erfolgen nur nach Beurteilung der Fachperson. Die
Fehlerzustände dürfen zusätzlich durch die digitalen Fixtures belegt werden; diese
ersetzen keinen Gerätenachweis. C0 ist nur `PASS`, wenn die Abnahmekriterien aus §3 und
Plan §8.1–8.2 tatsächlich erfüllt sind und der Owner die Messwerte bewertet hat.

### Getrennte Bewertung

| Bewertung | Grundlage | Stand 2026-12-05 |
|---|---|---|
| `S10_FUNCTION` (Anzeige, Qualitätszustände, Wiedererkennung, Web/Browser) | P6–P15 | `NOT_RUN` |
| `DISPLAY_STABILITY` | P18; Historie und Hypothese in §4 Punkt 5 | `NOT_RUN` für S10; historische Whitescreens offen |
| `NVS_DEVIATION` | P3 und Evidence 2026-12-03 | `OPEN` |
| `RAW_SAMPLE_112C` | P19 und Evidence 2026-12-03 | `OPEN` |
| `C0` gesamt | P1–P23, Kriterien aus §3 und Plan §8.1–8.2, Ownerbewertung der Messwerte | `NOT_PASS` |

`S10_FUNCTION` kann bei belegten Punkten `PASS` sein, während ein Whitescreen
`DISPLAY_STABILITY` verletzt und C0 `NOT_PASS` bleibt. Nur belegte Zustände werden
bewertet; Beobachtungen auf S8a zählen nicht für S10.
