# R1 – Gatepaket C0 für Anzeige und Renderer, PR #221

**Stand 2026-12-05 (nach zwei Gerätesitzungen):** S10 (`ec686f4b…`) ist geschrieben und
verifiziert. `C0_TECHNICAL_EVIDENCE=PARTIAL`, `C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS`
(Ownerentscheide 2026-12-05, §6): Der Owner hat den Lauf mit Abweichungen abgenommen; ein
vollständiger technischer C0-Nachweis liegt nicht vor.
`P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS` ([Ownerentscheid P1](#ownerentscheid-p1-2026-12-05)),
der Nachweis P1 bleibt `NOT_RUN`. Historischer Whitescreen als `FOLLOW-UP`; NVS-Abweichung,
Hashänderung seit dem 03.12. und 112,125-°C-Rohwert bleiben offen.
`ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`.
[Gerätenachweis](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#s10c0--realer-gerätenachweis-2026-12-05),
[Artefaktprüfung vor dem Flash](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#s10c0--artefaktprüfung-und-abnahmestand-2026-12-05).

**Zuständigkeit.** Der vorhandene Aufbau ist integriert (Ownerangabe 2026-12-03:
nur mit 12 V betreibbar, Lüfter und BTS7960-Logik angeschlossen, Peltier-Leistung nicht
angeschlossen). Flash, Zugriffe am seriellen Port, physische Prüfungen und
Sicherheitsfreigaben liegen dort bei einer qualifizierten erwachsenen Fachperson. Ein
Agent flasht und prüft real nur an einem eigenständigen, sicheren USB-Displayprüfstand
ohne angeschlossene Leistungsaktoren.

**Abweichung in diesem Lauf (Ownerentscheid im Chat, 2026-12-05):** Der Owner erklärte,
selbst die Fachperson zu sein, und wies den Agenten an, den Test auszuführen. Flash,
serielle Aufnahme und ein lesender Web-Abruf liefen durch den Agenten am integrierten
Aufbau; Beobachtung, Touch und physische Eingriffe durch den Owner. Das weicht von der
Zuständigkeitsregel oben und den vorangegangenen Aufträgen ab und gilt nur für diesen Lauf.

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
| Evidence-Fix-Verification B1/B2 | `PASS` auf `bbe16d9e0390e2a53aa19332364fcfc03329db0b` (laut Owner-Mitteilung vom 2026-12-05) |
| Gerätevergleich S10 | 2026-12-05 durchgeführt, `C0_TECHNICAL_EVIDENCE=PARTIAL`, Bewertung in §6 |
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
Stand der Angaben für den Lauf vom 2026-12-05, einschließlich Lücken: §5 und §6 P1; die
abschließende Ownerentscheidung dazu steht unter [Ownerentscheid P1](#ownerentscheid-p1-2026-12-05).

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

Regel: Die Freigabe muss den Hash nennen und §4 bestätigen. Ohne sie: `FLASH=NO`.

Tatsächlich erfolgt: G-T/G-C0 für
`ec686f4b4bccfc897138a3901a607b2df811665dd65b3ab60e15580b0243cd6b` wurde am 2026-12-05
um 14:19 durch den Owner als Antwort auf eine Rückfrage im Chat erteilt (**`GRANTED`**), für
die an diesem Tag genannten Bedingungen; der Flash ist **verbraucht**. Den Freigabetext hat
der Agent in dessen Auftrag in das Skript eingetragen. Genannt und bestätigt: Peltier-Leistung
physisch nicht angeschlossen; nur 12 V; angeschlossen zwei kleine Lüfter, BTS7960 nur
Logikleitungen, Display, RTC, drei DS18B20; FT232 an USB; kein Programmstart.

Die §4-Bestätigung war beim Flash **nicht vollständig**:

- Punkt 3: drei DS18B20 angeschlossen bestätigt; „Bindung im `state_store` unverändert“
  nicht bestätigt. Der `state_store`-Hash vor dem Flash (`07f4d551…`) weicht vom zuletzt am
  2026-12-03 erfassten (`8c89180d…`) ab. Die Rollenzuordnung wurde erst im Lauf beobachtet (P9).
- Punkt 5: keine stromlose Whitescreen-Prüfung angegeben oder belegt.
- Punkt 6: vor dem Flash nicht abgefragt. Die Einordnung wurde dem Owner erst nach dem Lauf
  vorgelegt und ist Teil seiner Antwort in §6.

Eine nachträgliche Antwort ersetzt keine Bestätigung vor dem Flash. Die Abweichungen sind
durch den [Ownerentscheid P1](#ownerentscheid-p1-2026-12-05) akzeptiert.
Ein weiterer Flash ist nicht freigegeben.
C1 erfordert zusätzlich G-P1 (Parameter inkl. Thermal-Schutz) bei weiterhin stromlosem Peltier; C2 zusätzlich G-P2 und die bestätigte unabhängige Absicherung.

## 6. Ergebnisprotokoll S10

Funktion: Owner (Selbsterklärung als Fachperson). Datum: 2026-12-05. Aufbau: integriert,
Bedingungen nach §5. Ausgefüllt vom Agenten aus Logs, Fotos und Ownerangaben; vom Owner
am 2026-12-05 mit den unten zitierten Entscheiden mit Abweichungen abgenommen (P1 mit
eigenem Entscheid).

Ergebnis je Zeile: `PASS`, `FAIL` oder `NOT_RUN`. Fehlt ein Nachweis, bleibt es `NOT_RUN`.
Logs und Fotos: `../hw-evidence-pr221/s10/c0-real/`, `SHA256SUMS`
`SHA-256 95f2734f05c6b193d20702f41b8523164bd3b5d415353a02b013b7f212b5dc54`.
`F` = Flashlauf `20261205-141903-flash` (zwei ruhige Boots je 300 s), `S1` =
`20261205-144136-session`, `S2` = `20261205-165600-session` (je 900 s). Foto-Nummern in
`photos/`.

| Nr. | Prüfpunkt | Zeit | Beobachtung | Log/Foto | Ergebnis |
|---|---|---|---|---|---|
| P1 | §4 bestätigt, G-T/G-C0 mit S10-Hash | 14:19 | Hash-Freigabe tatsächlich erteilt (Rückfrage im Chat) und für den Flash verbraucht. Vollständiger §4-Nachweis fehlt: bei Punkt 3 ist „Bindung im `state_store` unverändert“ nicht belegt (funktionale Zuordnung bestätigt, P9), Punkt 5 nicht belegt, Punkt 6 erst nach dem Lauf (§5). `P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS` | F `authorization.txt` | `NOT_RUN` (vollständiger Nachweis; Abweichungen akzeptiert) |
| P2 | Partitionstabelle vorher gleich Build | 14:19 | byteweise gleich | F `pt.bin` | `PASS` |
| P3 | `nvs`/`state_store`-Hash vorher und nachher | 14:19–14:32 | Nur Flashlauf: vor dem Flash gleich nach Boot 2 (`aea77702…` / `07f4d551…`). Die Sitzungen mit Web-Anmeldungen sind davon nicht erfasst | F `persist-*.sha` | `PASS` (Flashlauf) |
| P4 | App-only-Flash und `verify-flash` | 14:19 | `0x10000`, ohne Erase, Digest gleich | F `write.log`, `verify.log` | `PASS` |
| P5 | Bootlog nach §3, `App version a9c594a` | 14:22 | erwartete Zeilen, nur bekannte Warnungen | F `boot1.log`, `boot2.log` | `PASS` |
| P6 | Home, alle Rollen, Werte und Kachelüberschrift | 14:24–17:04 | gültige Werte mit `Status`; Rollennamen fehlen auf Home (Bestand seit `main`, #222) | 01, 02, 08, 18 | `PASS` |
| P7 | Technical, alle Rollen | 17:07 | Schrankluft 22,1, Produkt 21,0, Kühlung 35,1, je `gueltig` | 22 | `PASS` |
| P8 | Diagnose: Roh, korrigiert, gefiltert, Alter, Qualität | 14:42, 16:57 | alle drei Rollen im Zustand gültig | 03, 10, 11 | `PASS` |
| P9 | Rollenzuordnung je Sonde einzeln | 14:45–14:55 | Owner am Gerät: links Schrank, Mitte Produkt, rechts Heatsink. UART: Produkt allein erwärmt; Heatsink erwärmt, während Schrank gleichzeitig von der Wärmequelle genommen wurde (gegenläufig); 14:55 Produkt und Schrank in der Hand. S2: Produkt allein getrennt. [Abgleich](#ownerentscheid-p1-2026-12-05) | S1, S2, 05–07 | `PASS` (Schrank/Heatsink beim Anwärmen gleichzeitig, gegenläufig) |
| P10 | `Valid` am Gerät | 14:24–17:09 | Home, Technik, Diagnose, Web | wie P6–P8 | `PASS` |
| P11 | `Stale` am Gerät | | Der kurze Zustand am Display wurde nicht erfasst; digital durch S10-Fixtures belegt (kein Geräteersatz). Owner verzichtet auf den Gerätenachweis | | `NOT_RUN` (akzeptiert) |
| P12 | `Failed` am Gerät | 17:03:58 | Produkt getrennt: Home `Fehler`, `--.- C`; Schrank und Heatsink bleiben gültig. UART `MissingSample`. Diagnose und Web im Fehlerzustand nicht beobachtet | S2, 17 | `PASS` (Home) |
| P13 | Wiedererkennung, Rolle unverändert, übrige Rollen stabil | 17:04:28 | Produkt wieder `Ok`, mittlere Kachel 21,0; übrige stabil | S2, 18 | `PASS` |
| P14 | Web-API Read-only-Antwort, zeitlich zu UART | 17:08:57–17:09:09 | Abruf vom PC mit Ownererlaubnis: ein Login, nur GET, Logout; alle Rollen `valid`, Werte passen zu UART/Technik; ohne Sitzung 401. Im Fehlerzustand nicht abgerufen | `api/read-*.log` | `PASS` (gültiger Zustand) |
| P15 | Browseranzeige inkl. Abrufalter | 14:52, 16:59–17:05 | Werte passen zu UART; DE und EN; ohne WLAN `Veraltet · Stand vor 89 s` (Alter des Abrufs, keine Sensorqualität). Nicht valider Sensorwert im Browser nicht beobachtet | 05–07, 13–16, 19–21 | `PASS` (gültiger Zustand, Abrufalter) |
| P16 | Touch-Reaktion | 14:42, 17:05 | Bewertung des Owners: „flüssig“, auch bei gleichzeitiger Web-Nutzung; keine Latenzmessung | Ownerangabe | `PASS` (Beobachtung) |
| P17 | Seitenwechsel und Diagnose-Pager | S1, S2 | Home, Status, Diagnose 4/9 und 7/9, Technik 1/3 | 03, 08–11, 22 | `PASS` |
| P18 | Displaystabilität, Whitescreen ja/nein | F, S1, S2 | kein Whitescreen gemeldet; aufgenommen 2 × 300 s und 2 × 900 s, dazwischen nicht beobachtet | Ownerangaben | `PASS` (diese Fenster) |
| P19 | UART: keine Panic/WDT, Rohwert-Ausreißer | F, S1, S2 | keine Panic/WDT, je ein Reset beim Start, kein Ausreißer. S2: eine `E`-Zeile `ds18b20 … reset bus error` bei 473,8 s, rund 5 s vor dem ersten `MissingSample` der absichtlichen Trennung; das Aufnahmeskript markiert sie als `abort`, die Aufnahme lief 900 s. Als erwartete Zeile bei Sensoreingriff gewertet, nicht als Abbruch nach §3 | S2, `session2-run.out` | `PASS` |
| P20 | Heartbeat Median/p95/Maximum (ms) | | Boot 1 1000/1010/1040, Boot 2 1000/1010/1050, S1 1000/1010/1320, S2 1000/1010/1310; keine Lücke über 3000, kein Abbruchkriterium verletzt; p95 vom Owner akzeptiert | F, S1, S2 | `PASS` (Ownerbewertung) |
| P21 | Heap frei/Tiefststand/größter Block (B) | | Tiefststand intern: Boots 22820/22844 (S8a 22532/21192); S1 10704; S2 8340. Größter Block an den Messpunkten mindestens 29696 (Boots), 26624 (S1, S2). Messwerte erfasst; vom Owner als Abweichung akzeptiert. Der §8.2-Vergleich unter Bedienung/Web-Last (keine Verschlechterung) ist nicht belegt | F, S1, S2 | `NOT_RUN` (§8.2-Vergleich, akzeptiert) |
| P22 | Main-Stack HWM (B) | | Boots 7376, S1 7200, S2 6592 (S8a-Bediensitzung 5600) | F, S1, S2 | `PASS` (Ownerbewertung) |
| P23 | LVGL-Pool, `ui_render`, `ui_skipped_low_memory` | | Pool-Peak 13844/14504/15052 (Boots/S1/S2), Frag 2–3 %; ruhig keine Vollaufbauten; **UI-Schritte ausgelassen: S1 37, S2 1** (Boots 0). Messwerte erfasst; vom Owner als Abweichung akzeptiert. Der §8.2-Vergleich unter Bedienung/Web-Last (keine Verschlechterung) ist nicht belegt | F, S1, S2 | `NOT_RUN` (§8.2-Vergleich, akzeptiert) |

Physische Fehlereingriffe (P11–P13) erfolgen nur nach Beurteilung der Fachperson. Die
Fehlerzustände dürfen zusätzlich durch die digitalen Fixtures belegt werden; diese
ersetzen keinen Gerätenachweis. C0 ist nur `PASS`, wenn die Abnahmekriterien aus §3 und
Plan §8.1–8.2 tatsächlich erfüllt sind und der Owner die Messwerte bewertet hat. Dieser
vollständige technische Nachweis liegt nicht vor. Die folgenden Ownerentscheide sind eine
Abnahme mit Abweichungen; sie ersetzen keinen Nachweis, und die betroffenen Punkte bleiben
`NOT_RUN`.

### Ownerentscheid 2026-12-05

Wortlaut nach dem Ergebnisbericht mit den Messwerten und offenen Punkten:

> 4. In 222
>
> Alles andere akzeptiere ich so. Ich benutze eh nie Web und display gleichzeitig. En und es habe ich auch schon getestet, einfach nicht in diesem Durchlauf.

### Akzeptierte Abweichungen von Plan §8.1–8.2

- `Stale` am Display (P11): am Gerät `NOT_RUN`; digitale Fixtures akzeptiert.
- Diagnose und Web während der Sensortrennung (§8.1): am Gerät `NOT_RUN`.
- Display-Sprachen: in diesem Lauf nur DE (Web DE und EN). Laut Owner wurden EN und ES
  früher getestet; das ist kein S10-Gerätenachweis dieses Laufs. Die S10-Überschriften in
  EN/ES sind digital belegt. `roh` kommt im Trial-Profil nicht vor.
- Ressourcenvergleich unter Bedienung und Web-Last (§8.2): S8a-Bediensitzung ohne Web und
  mit anderer Abfolge, **nicht vergleichbar**. Gleichartig sind nur die ruhigen Boots.
- RAM-Skip-Verhalten und Heap-Tiefststände (P21/P23): akzeptiert. Folge: Unter Web-Last
  können Anzeige und Touch kurz aussetzen. Speicher unter Web-Last: `FOLLOW-UP`,
  referenziert in [#27](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/27);
  die reale R1-Ressourcenqualifikation bleibt offen (#36/#37).

### Ownerentscheid P1 2026-12-05

Abschließende Entscheidung nach der Fix Verification B1/B2, Wortlaut:

> - P1.3: Die funktionale Zuordnung aller drei Sensoren wurde durch den Owner bestätigt. Gleiche die vorhandene technische Evidence damit ab. Die historische Hashabweichung bleibt separat offen.
> - P1.5: Der Owner bewertet den Whitescreen nicht als aktuellen Funktionsmangel. Wahrscheinliches Verkabelungsproblem, Ursache nicht abschliessend nachgewiesen. Als historischen Follow-up führen. Eine nicht dokumentierte Sicherheitsprüfung nicht nachträglich als bestanden ausweisen.
> - P1.6: Kenntnisnahme erfolgt. Abweichende zeitliche Reihenfolge dokumentieren.
>
> "P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS"
>
> "C0_TECHNICAL_EVIDENCE=PARTIAL"
> "C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS"
>
> "ACTUATOR_RELEASE=NO"

| §4 | Stand des Nachweises | Ownerentscheid / Einordnung |
|---|---|---|
| 3 Sensoren | Drei DS18B20 vor dem Flash als angeschlossen bestätigt. Funktionale Zuordnung vom Owner im und nach dem Lauf bestätigt, nicht vor dem Flash. „Bindung im `state_store` unverändert“ ist nicht belegt | Funktionale Zuordnung bestätigt (Abgleich unten). `PERSIST_HASH_CHANGE_SINCE_20261203=OPEN` bleibt separat |
| 5 Whitescreen | Keine stromlose Prüfung dokumentiert; **nicht nachgewiesen**, auch nicht nachträglich | Kein aktueller Funktionsmangel (Ownerbewertung); wahrscheinlich Verkabelungsproblem, Ursache nicht abschließend nachgewiesen. Historischer `FOLLOW-UP` |
| 6 Kenntnisnahme | Vor dem Flash nicht abgefragt; Kenntnisnahme erst nach dem Lauf | Kenntnisnahme erfolgt; abweichende zeitliche Reihenfolge akzeptiert |

**Abgleich zu Punkt 3** mit den vorhandenen UART-Aufnahmen S1/S2 (`touch.log`, keine neue
Messung). Die Angaben passen zur Ownerzuordnung (Home links Schrank, Mitte Produkt, rechts
Heatsink); ein Widerspruch zeigt sich nicht.

| Rolle | Technischer Anhaltspunkt | Trennschärfe |
|---|---|---|
| Produkt | 14:45:09–14:47:39: Produkt 20,7 → 40,1 °C, Luft und Kühlung innerhalb von rund 0,6 °C. S2 17:03:58–17:04:23: nur Produkt `MissingSample`, Home `Fehler`, danach mittlere Kachel 21,0 | allein angeregt und allein getrennt |
| Kühlkörper | 14:48:09–14:54:39: Kühlung 22,0 → 33,1 °C, während Luft von 38,3 auf 25,1 °C fällt; passt zur Ownerangabe zur Wärmequelle | gleichzeitig mit Schrank, gegenläufig |
| Schrankluft | Zu Beginn von S1 rund 37 °C (Ownerangabe: Schrank lag an der Wärmequelle und wurde später weggenommen); ab 14:48 fällt Luft von 38,3 auf 25,1 °C, während Kühlung steigt. Der Anstieg um 14:55 (Luft +1,8 K, Produkt +4,6 K; Owner: in der Hand) ist damit konsistent, aber nicht unabhängig, weil die Rückfrage die Rollen aus den UART-Daten nannte | gegenläufig zum Kühlkörper, nicht allein angeregt |

Der Abgleich betrifft die funktionale Zuordnung von Sonde, UART-Rolle und Anzeige am
2026-12-05. Er belegt keine unveränderte Bindung im `state_store` gegenüber dem 03.12.

### Getrennte Bewertung

| Bewertung | Grundlage | Stand 2026-12-05 |
|---|---|---|
| `S10_FUNCTION` (Anzeige, Qualitätszustände, Wiedererkennung, Web/Browser) | P6–P15 | `PASS` für die belegten Zustände (gültig, `Fehler` auf Home, Wiedererkennung, Web gültig, Abrufalter); P11 und Diagnose/Web im Fehlerzustand am Gerät `NOT_RUN` |
| `DISPLAY_STABILITY` | P18; Historie in §4 Punkt 5, [Ownerentscheid P1](#ownerentscheid-p1-2026-12-05) | kein Whitescreen in den S10-Fenstern; historische Whitescreens als `FOLLOW-UP`, Ursache nicht abschließend nachgewiesen |
| `NVS_DEVIATION` | Evidence 2026-12-03 (`nvs`-Änderung im Baseline-Lauf) | `OPEN` |
| `PERSIST_HASH_CHANGE_SINCE_20261203` | [Evidence](R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#offene-punkte-nach-dem-gerätelauf) | `OPEN`; getrennt von P3, das nur das S10-Flashfenster belegt |
| `RAW_SAMPLE_112C` | P19 und Evidence 2026-12-03 | `OPEN`; in den S10-Aufnahmen nicht aufgetreten, Ursache ungeklärt |
| `C0_TECHNICAL_EVIDENCE` | P1–P23, Kriterien aus §3 und Plan §8.1–8.2 | **`PARTIAL`**: P1 (vollständiger Nachweis), P11, P21 und P23 (§8.2-Vergleich) `NOT_RUN`; Diagnose und Web während der Sensortrennung `NOT_RUN`; Display-Sprachen nur DE; Ressourcenvergleich unter Bedienung/Web-Last nicht vergleichbar |
| `P1_OWNER_DECISION` | [Ownerentscheid P1](#ownerentscheid-p1-2026-12-05) | **`ACCEPTED_WITH_DEVIATIONS`**; P1 als Nachweis bleibt `NOT_RUN` |
| `C0_OWNER_ACCEPTANCE` | Ownerentscheide 2026-12-05 | **`ACCEPTED_WITH_DEVIATIONS`** (Abweichungsliste und P1); schliesst den `FOLLOW-UP` zu den historischen Whitescreens, `NVS_DEVIATION`, `PERSIST_HASH_CHANGE_SINCE_20261203` und `RAW_SAMPLE_112C` nicht |

Weitere Beobachtungen: Fehlende Rollenbeschriftung auf Home ist laut Ownerentscheid kein
C0-Blocker ([#222](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/222)).
Die untere Taste `Meldungen` ist auf Status und Technik abgeschnitten (Fotos 09, 22) und
laut Ownerentscheid in #222 aufgenommen; der
S10-Diff berührt weder Text noch Slotlayout, ein Gerätevergleich mit früheren Ständen
fehlt. Ein Direktaufruf von `/api/v1/temperatures` im Handybrowser ergab um 17:01
`session-required` trotz kurz zuvor angemeldeter Oberfläche (Foto 12); nicht reproduziert,
nicht untersucht.
