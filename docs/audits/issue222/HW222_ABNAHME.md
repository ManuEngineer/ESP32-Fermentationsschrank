# HW-222-01 – Anzeigeabnahme #222: Ablauf, Checkliste und Protokoll

**Stand 2026-12-06: Lauf 1 am Gerät durchgeführt (Image `9ac9fc8`); Ergebnis `FAIL`/offen:** abgeschnittene feste Texte ausserhalb der unteren Tasten, ausserdem zwei Abbruchkriterien des Ablaufs ausgelöst bzw. überschritten (§9). Nach der Planerweiterung (Rev. 3, noch nicht freigegeben) wird die Abnahme als Lauf 2 wiederholt. `ACTUATOR_RELEASE=NO`.

**Lesehinweis.** §1 bis §7 beschreiben den **geplanten Ablauf** (Stand 2026-12-05, unverändert
erhalten, deshalb stehen dort Aussagen wie „der Agent hat weder geflasht noch den Port
geöffnet“ im Zustand vor dem Lauf). Die **tatsächliche Durchführung** und ihre Abweichungen
stehen in §8 (Protokoll) und §9 (Ergebnis Lauf 1).

## 1. Bindung

| Gegenstand | Wert |
|---|---|
| Auftrag | „PR #223 / Issue #222 – Anzeigeabnahme“ (2026-12-05) |
| Review | `REVIEWED_HEAD=66e98f6b85c3b46f5635a012c4e24a1b057842a8`, `INDEPENDENT_FULL_REVIEW=PASS`, `OPEN_BLOCKERS=0` (laut Owner) |
| Plan | `APPROVED_PLAN_SHA=2e9b1a19962c4b05bbfa484b8558790e10cd6b7f` |
| Image | Trial-App, Build-Stand `9ac9fc8`, 1853904 B, SHA-256 `db7a1735ac6200963e59eb9111934c610e73dd1c5ab6557845d02b739aa77f9b` |
| Umfang | ausschliesslich dieses Image und die Anzeigeabnahme; keine Regelungsinbetriebnahme, kein C1/C2, keine neue C0-Abnahme |

## 2. Prüfung des vorhandenen Artefakts (ohne Gerätezugriff, kein Neubau)

- Datei und Grösse entsprechen der Bindung; Prüfsumme `PASS`.
- App-Deskriptor: Projekt `esp32_fermentationsschrank`, App-Version `9ac9fc8`, ELF-SHA-256
  `888332a0b6406ad8856581bff0e4110796727c779455624041a3500140f65965` (gleich der ELF-Datei),
  DIO, 40 MHz, 4 MB; Image-Prüfsumme gültig.
- Partitionstabelle des Builds `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d`,
  gleich der beim S10-Lauf installierten: App-only-Schreiben ist verträglich.
- Konfiguration enthält `CONFIG_LV_FONT_MONTSERRAT_12=y`.
- Zwischen `9ac9fc8` und `66e98f6` wurden nur Dateien unter `docs/` geändert.

Sicherung ausserhalb des Repositorys: `../hw-evidence-pr223/hw-222-01/` (App, ELF,
Partitionstabelle, `sdkconfig`, Skripte), `SHA256SUMS`
`d8374ad77da681a56a824e9c25d0c7f2289e3392c35e39007fe3ef916cc43318`.

## 3. Zuständigkeit und Vorbedingungen (geplanter Ablauf; Durchführung siehe §9)

Der zuletzt dokumentierte Aufbau ist der **integrierte** 12-V-Aufbau (Lüfter und
BTS7960-Logik angeschlossen, Peltier-Leistung nicht angeschlossen) und vom Owner als
unverändert gemeldet. Nach dem Auftrag liegen Flash, serieller Zugriff, Gerätearbeit und
Sicherheitsbeurteilung dort bei einer qualifizierten erwachsenen **Fachperson**. Der Agent
hat vorbereitet und wertet die bereitgestellten Nachweise aus; er hat weder geflasht noch
den Port geöffnet.

Vor dem Flash fragt das Skript ab und hält fest:

1. Name und Funktion.
2. Peltier-Leistungspfad physisch getrennt oder stromlos, und wie.
3. Versorgung und angeschlossene Lasten.
4. Drei DS18B20 angeschlossen; Fühlerzuordnung.
5. FT232 stabil; Zustand von Display und Verkabelung.
6. Stromlose Whitescreen-Prüfung mit Befund oder ausdrücklich „nicht durchgeführt“.
7. Kenntnisnahme: nur Anzeigeabnahme, keine Regelung, kein Programmstart.

Keine Änderung an Verkabelung, Leistungspfad, Schutzparametern oder Aktorsteuerung, keine
Konsolenbefehle, keine Web-Anmeldung, keine physische Fehlerinjektion.

## 4. Durchführung (geplanter Ablauf; tatsächliche Durchführung siehe §9)

Voraussetzung: ESP-IDF-Python mit `esptool` und `pyserial`, FT232 `A05B06CL`.

```bash
cd /var/lib/docker/data/ESP32-Projekte/hw-evidence-pr223/hw-222-01
sha256sum -c SHA256SUMS
./run-hw222.sh flash      # ca. 12 Minuten: Angaben, Flash, 2 x 300 s ruhig
./run-hw222.sh session    # 900 s Bedienung nach der Checkliste in §5
```

Das Skript vergleicht die Partitionstabelle, erfasst die Prüfsummen von `nvs` und
`state_store` (keine Kopie), schreibt nur die App ab `0x10000` ohne Erase, verifiziert und
bricht ab, wenn sich die Prüfsummen während der unberührten Boots ändern.

**Abbruchkriterien:** Whitescreen, Panic/WDT/Abort/Backtrace, unerwartete `E`-Zeilen oder
Ausgangsaktivität, abweichende Partitionstabelle, Prüfsummenänderung ohne Bedienung,
Sampler startet nicht, dauerhaft unplausibler Rohwert ohne Eingriff, Heartbeat-Lücke über
3000 ms. Dann Versuch beenden und die Logs aufbewahren.

## 5. Checkliste für die Bediensitzung

### 5.1 Home in DE, EN und ES

Sprache vorher notieren; am Ende wiederherstellen. Der Sprachwechsel wird gespeichert und
ändert deshalb Prüfsummen und baut die Anzeige neu auf; beides ist erwartet.

| | Erwartung |
|---|---|
| Kacheln | genau zwei: „Schrank“ / „Produkt“, „Cabinet“ / „Product“, „Armario“ / „Producto“, je mit Temperatur |
| Rollen | Werte passen zur Seite Technik (Schrankluft, Produkt). Ob eine Sonde dafür kurz in die Hand genommen wird, entscheidet die Fachperson |
| Qualitätszeile | im Normalzustand leer. Kurz nach dem Boot kann bis zu den ersten gültigen Werten eine Warnzeile erscheinen |
| Kühlkörper | im Normalzustand keine Zeile unten; nirgends ein Kühlkörperwert auf Home |
| Untere Zeile | „Meldungen“ / Service / WLAN wie bisher |

Fotos: Home je Sprache.

### 5.2 Seiten ohne Programmstart oder destruktive Aktion

Auf jeder Seite: alle vier Tasten vollständig, nichts abgeschnitten, beide Schriftgrössen
lesbar, zweizeilige Tasten sauber, Tastendruck reagiert wie gewohnt. Die Tabelle nennt die
Tasten in kleiner Schrift (M12) oder in zwei Zeilen; alle übrigen sind einzeilig in der
normalen Schrift.

| Seite | DE | EN | ES |
|---|---|---|---|
| Home (Standby) | – | – | – |
| Programmliste (über „Start“) | – | – | – |
| Programmübersicht | „Bearbeiten“ (M12), „Bestaetigen“ (M12) | – | – |
| Werteingabe | „Abbrechen“ (M12) | – | – |
| Programmaktionen (über „Rezepte“) | „Bearbeiten“ (M12) | – | – |
| Programmeditor | – | – | „Restablecer“ (M12) |
| Löschen, Stufe 1 (nur ansehen) | „Bestaetigen“ (M12), „Abbrechen“ (M12) | – | – |
| Manuell, Auswahl | „Manuelles / Halten“, „Manueller / Zeitlauf“ (2 Z.) | „Manual / holding“, „Manual / timed“ (2 Z.) | „Mantener / manual“, „Tiempo / manual“ (2 Z.) |
| Manuell halten / Zeitlauf | „Abbrechen“ (M12), „Bestaetigen“ (M12) | – | – |
| Status | „Meldungen“ (M12) | „Diagnostics“ (M12) | „Diagnostico“ (M12) |
| Technik | „Meldungen“ (M12) | – | – |
| Meldungen, Diagnose, Einstellungen, Sprache, Uhrzeit | – | – | – |
| Service (gesperrt) | „Wieder- / herstellung“ (M12, 2 Z.) | – | „Recupe- / racion“ (2 Z.) |
| PIN (nur ansehen) | „Abbrechen“, „Bestaetigen“, „PIN / vergessen?“ (M12) | „PIN / forgotten?“ (M12, 2 Z.) | „PIN / olvidado?“ (2 Z.) |
| Texteingabe (Gerätename) | „Abbrechen“ (M12) | – | – |
| Netzwerk (nur ansehen) | – | „Home / WiFi“, „WiFi / setup“ (2 Z.) | – |
| Web-Setup (nur ansehen) | „Web- / Setup“ (2 Z.) | „Web / setup“ (2 Z.) | „Config. / web“ (2 Z.) |

**Nicht drücken:**

- „Bestaetigen“ / „Confirm“ / „Confirmar“ in der Programmübersicht (startet ein Programm);
- „Speichern“, „Reset“, „Kopieren“, „Neu“; bei Löschen nur Stufe 1 ansehen und mit
  „Abbrechen“ (Taste 3) verlassen, nie „Bestaetigen“;
- „PIN vergessen?“ (beginnt den Werksreset-Ablauf) und keine PIN eingeben;
- die Netzwerk-Modustasten und „Web-Setup“ auf der Web-Setup-Seite;
- in Werte- und Texteingabe nur mit „Abbrechen“ verlassen.

Fotos mit SSID, Passwort oder QR-Code bleiben lokal und werden nicht eingecheckt.

### 5.3 Rückmeldung

Zu notieren: Uhrzeit je Foto und Beobachtung; Urteil zur Lesbarkeit der kleinen Schrift und
der zweizeiligen Tasten in eigenen Worten; jede abgeschnittene, überlappende oder
unverständliche Beschriftung mit Seite und Sprache.

## 6. Am Gerät nicht Teil dieses Laufs

| Zustand | Nachweisstand |
|---|---|
| Veraltet, Fehler, Wiederkehr auf Home; sichtbare Kühlkörper-Warnzeile | digital (T222-02, -04, -10); am Gerät `NOT_RUN`, sofern die Fachperson keine Beobachtung liefert |
| Anzeige `roh` | im Trial-Image nicht erreichbar; digital |
| Zurücksetz-Taste der Programmübersicht (erscheint erst nach übernommenem Startwert) | digital; am Gerät `NOT_RUN` |
| STOP-Dialog, Laufdetails, Abschluss, Meldungsdetail, Recovery, Werksreset-Stufen, Löschen Stufe 2 | digital (T222-07, -08, -10); am Gerät `NOT_RUN` |

## 7. Auswertung

**Telemetrie.** Vergleichbar sind nur die unberührten Boots mit den S10-Boots aus C0 (gleiche
Art von Lauf): interner Heap-Tiefststand 22820 / 22844 B, grösster Block mindestens 29696 B,
Main-Stack-Reserve 7376 B, LVGL-Pool-Peak 13844 B (Fragmentierung 2 %), Heartbeat Median/p95
1000/1010 ms, Maximum 1040–1050 ms. Die Bediensitzung ist wegen anderer Abfolge nicht
vergleichbar; berichtet werden dort Tiefststände, LVGL-Peak, Heartbeat,
`ui_skipped_low_memory` und die Aufbauzähler. Host-Werte werden nicht mit Gerätewerten
gleichgesetzt. Auswertung mit `analyze.py` aus der Sicherung.

**Einordnung.** Am Gerät abgeschnittene oder unlesbare Aktionsbeschriftung: `BLOCKER`.
Sonstige Abweichung ohne Verletzung der Akzeptanzkriterien: `FOLLOW-UP`. Ownerentscheid
2026-12-06 (Lauf 1): abgeschnittene feste Texte ausserhalb der Tasten sind kein Follow-up,
sondern gehören in #222 (E7, Plan Rev. 3). Eine durch den
Sprachwechsel geänderte Prüfsumme von `state_store` war als Erwartung geplant, ist aber kein
Integritätsnachweis. Ohne Nachweis kein `PASS`.

## 8. Ergebnisprotokoll

| Nr. | Prüfpunkt | Nachweis | Ergebnis |
|---|---|---|---|
| P1 | Angaben nach §3 vor dem Flash | `authorization.txt` | `DONE_WITH_DEVIATION` (Agent flasht auf Ownerwunsch, nur dieser Lauf; Whitescreen-Prüfung nicht als bestanden gewertet) |
| P2 | Partitionstabelle, App-only-Flash, `verify-flash` | `write.log`, `verify.log` | `PASS` (Digest stimmt, 1853904 B ab 0x10000) |
| P3 | Unberührte Boots, keine Abbruchkriterien, App-Version `9ac9fc8`, Prüfsummen unverändert | `boot1.log`, `boot2.log`, `persist-*.sha` | `NOT_MET`: in den Boot-Logs keine `E`-Zeilen und keine Panic, App-Version `9ac9fc8`; aber `PERSIST_CHANGED` (`nvs`) ausgelöst, Fortsetzung nur auf Ownerentscheid (siehe §9) |
| P4 | Home DE/EN/ES: zwei Kacheln, Rollen, leere Warnzeilen, kein Kühlkörperwert | Fotos (lokal, nicht im Repository) | `PASS (Owner-Beobachtung, Fotos unvollständig)`: „alles passt, nichts Falsches gefunden“ |
| P5 | Zugängliche Seiten: Tasten vollständig und lesbar, beide Schriften, zweizeilige Tasten | Fotos, Urteil | `PASS (Owner-Beobachtung)` für die unteren Tasten; `FAIL` für feste Texte ausserhalb der Tasten (WLAN-Seite DE, siehe §9) |
| P6 | Normale Touchbedienung | Beobachtung, `touch.log` | `PASS (Owner-Beobachtung)` nur zur Bedienbarkeit; sagt nichts über die Abbruchkriterien |
| P6a | Abbruchkriterium Heartbeat-Lücke über 3000 ms (§4) | `touch.log`, `analyze.py` | `NOT_MET`: 3980 ms in der Sitzung bei 216–220 s; erst bei der nachträglichen Auswertung festgestellt, Sitzung lief zu Ende; Ursache offen |
| P7 | Ressourcen- und Render-Telemetrie | Logs, Auswertung | `DONE` (Messwerte siehe §9; keine Bewertung gegen S10 für die Sitzung) |
| P8 | Veraltet/Fehler/Wiederkehr und Kühlkörperzeile am Gerät | nur bei gelieferter Beobachtung | `NOT_RUN` |
| P9 | Lauf- und Recovery-abhängige Seiten am Gerät | – | `NOT_RUN` |

## 9. Ergebnis Lauf 1 (2026-12-06, Image `9ac9fc8`)

Sicherung ausserhalb des Repositorys: `hw-evidence-pr223/hw-222-01/` (Flash `20261206-103049-flash`,
Sitzung `20261206-111141-session`, je mit `SHA256SUMS`).

**Durchführung (tatsächlich).** Owner bedient und beobachtet, Agent flasht und schreibt mit
(Abweichung von §3, ausdrücklich nur für diesen Lauf; der Owner trat dabei an die Stelle der
Fachperson). Beobachtungsreihenfolge laut Owner:
zuerst Produkt erhitzt, dann Kühlkörper abkühlen lassen, dann Schrank erhitzt. Nicht von allem
wurden Fotos gemacht.

**Urteil des Owners (wörtlich).** „Ich habe nicht von allem Fotos gemacht aber alles passt. Ich
habe nichts falsches gefunden. Nur bei WLAN auf deutsch bräuchte es wohl noch einen
Zeilenumbruch.“

**Befund (`BLOCKER` für die Abnahme, Ownerentscheidung 2026-12-06: gehört in #222).** Feste
Texte ausserhalb der unteren Tasten werden in einzelnen Sprachen abgeschnitten, z. B.
`network-access-unavailable` auf der WLAN-Seite (DE). Die Planung (Rev. 2) deckte nur die
unteren Tasten ab. Die Erweiterung steht in Plan Rev. 3; erst danach wird am Gerät erneut
geprüft (Lauf 2).

**Abbruchkriterien aus §4, Bewertung Lauf 1** (nur, was in den vorhandenen Logs und Protokollen
belegt ist; keine rückwirkende Erfüllung):

| Kriterium | Lauf 1 |
|---|---|
| Whitescreen | Vorprüfung nicht als bestanden gewertet (Ownerangabe in `authorization.txt`); im Lauf vom Owner als „Display bisher normal“ gemeldet (Chat, nicht protokolliert) |
| Panic/WDT/Abort/Backtrace | in Boot- und Sitzungslogs nicht gefunden (`analyze.py`) |
| unerwartete `E`-Zeilen | in Boot- und Sitzungslogs nicht gefunden |
| Ausgangsaktivität, Plausibilität der Rohwerte | nicht gesondert ausgewertet (Sampler lief, `fault=0x0000`, `run_active=0`) |
| Partitionstabelle | Vergleich im Skript, kein Abbruch |
| Prüfsummenänderung ohne Bedienung | **ausgelöst**: `PERSIST_CHANGED` beim ersten Boot (`nvs`); das Skript brach ab, der Owner entschied nach der Prüfung, mit der Sitzung fortzufahren (separate Ownerentscheidung, kein `PASS` des Kriteriums) |
| Heartbeat-Lücke über 3000 ms | **überschritten**: 3980 ms in der Sitzung (nur dort; Boots maximal 1050 ms); die Sitzung wurde nicht abgebrochen, weil die Lücke erst nachträglich auffiel; Ursache offen |

**Telemetrie (`analyze.py`; die Spalte „Max“ der Auswertung ist der grösste Abstand).**

| Messpunkt | Wert |
|---|---|
| Boot 1 (unberührt, 299 s) | Heap-Tiefststand 22720 B, grösster Block 29696 B, Stack-Reserve 7376 B, LVGL-Peak 14028 B (S10: 13844 B), Heartbeat Median/p95/Max 1000/1010/1050 ms |
| Sitzung (899 s, 444 Projektionen, 89 Widget-Rebuilds, 0 Wurzel-Invalidierungen) | Heap-Tiefststand 17116 B, grösster Block 20480 B, Stack-Reserve 5600 B, LVGL-Peak 16504 B (29 %, Fragmentierung 15 %), Heartbeat Median/p95 1000/1010 ms |
| Fehler | 0 `E`-Zeilen, 0 Panic, `ui_skipped_low_memory` 0 |
| Heartbeat-Lücke | 3980 ms bei 216–220 s (Uptime 215997 → 219975 ms), weitere neun von 1110 bis 1240 ms. Aus dem Log nicht unterscheidbar, ob die Heartbeat-Aufgabe verzögert war oder Zeilen im Mitschnitt fehlen (bei 1000-ms-Takt fehlen drei Zeilen); der nächste Tastendruck liegt erst bei 221,2 s; ein Zusammenhang mit einer Seite ist nicht belegt. Zuordnung in Lauf 2 über ein Bedienprotokoll (Plan T222-14) |

Die Sitzungswerte sind wegen der Bedienung nicht mit S10 vergleichbar und werden nicht mit
Hostwerten gleichgesetzt. Die Stack-Reserve 5600 B liegt über den in #192 vom Owner
akzeptierten 5432 B.

**Persistenz.** Prüfsummen vor dem Flash `nvs` `9dc78001…`, `state_store` `f6d3bc9a…`; nach den
beiden unberührten Boots `nvs` `3c3707c8…`, `state_store` unverändert; nach der Sitzung `nvs`
unverändert, `state_store` `1c788223…`. Der Boot-Log zeigt beim ersten Boot
„phy_init: Saving new calibration data …“ (`boot1.log`, im zweiten Boot nicht mehr); das ist mit
der `nvs`-Änderung vereinbar, der Inhalt wurde aber nicht dekodiert, die Ursache bleibt daher
eine plausible Erklärung. Die `state_store`-Änderung fällt in die Bediensitzung (Owner
wechselte laut Chat die Sprache); ein Logeintrag dazu liegt nicht vor, der Inhalt wurde nicht
dekodiert, die Ursache ist ebenfalls nur plausibel. Geänderte Prüfsummen sind kein
Integritätsnachweis; der Zustand des Geräts vor und nach dem Lauf wurde nicht anderweitig
belegt.

**Gesamtergebnis Lauf 1:** `FAIL`/offen. Gründe: abgeschnittene feste Texte (Befund oben),
ausgelöstes `PERSIST_CHANGED`, überschrittene Heartbeat-Grenze. Eine Wiederholung als Lauf 2
folgt auf das Image nach C4 mit eigener Freigabe.

**Nicht geprüft am Gerät (`NOT_RUN`).** Veraltet/Fehler/Wiederkehr, sichtbare Kühlkörper-Warnzeile,
Lauf- und Recovery-abhängige Seiten, STOP-Dialog, Rohwert-Seiten, Programmstart.

**Beobachtung ohne Bezug zu #222.** Das Trial-Harness meldet unverändert
`real_outputs_possible=1` (feste Zeichenkette, auch in den S10-Läufen); der Peltier-Leistungspfad
war laut Owner nicht angeschlossen, `ACTUATOR_RELEASE=NO`.
