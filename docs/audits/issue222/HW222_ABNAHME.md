# HW-222-01 – Anzeigeabnahme #222: Ablauf, Checkliste und Protokoll

**Stand 2026-12-05: vorbereitet, am Gerät `NOT_RUN`.** `ACTUATOR_RELEASE=NO`.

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

## 3. Zuständigkeit und Vorbedingungen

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

## 4. Durchführung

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
Sonstige Abweichung ohne Verletzung der Akzeptanzkriterien: `FOLLOW-UP`. Eine durch den
Sprachwechsel geänderte Prüfsumme ist erwartet. Ohne Nachweis kein `PASS`.

## 8. Ergebnisprotokoll

| Nr. | Prüfpunkt | Nachweis | Ergebnis |
|---|---|---|---|
| P1 | Angaben nach §3 vor dem Flash | `authorization.txt` | `NOT_RUN` |
| P2 | Partitionstabelle, App-only-Flash, `verify-flash` | `pt.bin`, `write.log`, `verify.log` | `NOT_RUN` |
| P3 | Unberührte Boots, keine Abbruchkriterien, App-Version `9ac9fc8`, Prüfsummen unverändert | `boot1.log`, `boot2.log`, `persist-*.sha` | `NOT_RUN` |
| P4 | Home DE/EN/ES: zwei Kacheln, Rollen, leere Warnzeilen, kein Kühlkörperwert | Fotos | `NOT_RUN` |
| P5 | Zugängliche Seiten: Tasten vollständig und lesbar, beide Schriften, zweizeilige Tasten | Fotos, Urteil | `NOT_RUN` |
| P6 | Normale Touchbedienung | Beobachtung, `touch.log` | `NOT_RUN` |
| P7 | Ressourcen- und Render-Telemetrie | Logs, Auswertung | `NOT_RUN` |
| P8 | Veraltet/Fehler/Wiederkehr und Kühlkörperzeile am Gerät | nur bei gelieferter Beobachtung | `NOT_RUN` |
| P9 | Lauf- und Recovery-abhängige Seiten am Gerät | – | `NOT_RUN` |
