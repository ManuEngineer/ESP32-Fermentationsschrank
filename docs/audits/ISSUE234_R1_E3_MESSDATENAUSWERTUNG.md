# #234 / PR #242 – E3-Messdatenauswertung (vorhandene UART-Protokolle)

Auftrag: Auswertung der vorhandenen Mess- und UART-Protokolle für E3 (`thermal set`, 12 Felder). Keine neue Datenerhebung, keine Schutzwerte, keine Aktivierung. Software-Stand: `bdc20b0` (PR #242) plus ein Testdelta (§5). `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`.

## 1. Quellen und Verfahren

Ausgewertet wurden alle Protokolle mit `R1_TRIAL_RAW`-Zeilen (Evidence ausserhalb des Repositories unter `/var/lib/docker/data/ESP32-Projekte/`): `hw-evidence-pr221/{c0,c0-retest,s10}`, `hw-evidence-pr223/{hw-222-01,hw-222-02}`, `evidence-r1-integration/run` (`e7fba6b`) und `evidence-r1-integration/pr242-bdc20b0/run` (`bdc20b0`, Image `fc32a85c…`). Werkzeuge im selben Ordner `pr242-bdc20b0/`: `e3an.py` (SHA-256 `fec6e454…`, Perioden, Jitter, Rauschen, Trend, Heartbeat, Kettenalter) und `dyn.py` (SHA-256 `60675808…`, Änderungsraten über 10/30/60/120/300 s). Zeitstempel- und Bytelücken der UART-Mitschnitte (eingefügte Aufnahmezeitstempel) wurden nur über vollständig parsbare Zeilen ausgewertet.

Grenzen: Die Protokolle stammen von unterschiedlichen Images und Aufbauständen; **in keinem war der Peltier-Leistungspfad bestromt** (C2 `BLOCKED`). Die Ursache der beobachteten Temperaturänderungen (z. B. Handwärme, externe Wärmequelle) ist den Protokollen nicht zu entnehmen. Es sind Beobachtungen, keine Qualifikation.

## 2. Zeitverhalten (quantitativ)

| Grösse | Beobachtung | Quelle |
|---|---|---|
| Sensorzyklus | 2000 ms fest (`kCyclePeriodMs`), Konvertierungswartezeit 800 ms | `ds18b20_sampling_engine.hpp` |
| Jitter der Sample-Zeitstempel (Abweichung vom 2000-ms-Raster) | ruhige Läufe (`bdc20b0`, PR #223): Standardabweichung 0–25 ms, Maximum 1–220 ms; ältere Images und Sitzungen unter Last: 78–164 ms, Maximum 240–760 ms | `e3an.py` |
| Probenalter beim Loggen (`age_ms`) | typisch 30–2000 ms; Maximum 2185 ms (`bdc20b0`); einmal 4489 ms (`hw-evidence-pr221/s10/c0-real/…144136-session`) | `e3an.py` |
| Steuerungs-Tick | mittlere Periode 10,26 ms (Median 10,18, Maximum 14,0) | `R1_TRIAL_CHAIN` `t=` gegen Logzeit |
| Beobachtungsalter im Tick (`a=`) | Median 3 ms, 95 % ≤ 6 ms, Maximum 196 ms (Sitzung) bzw. 418 ms (Boot) | `R1_TRIAL_CHAIN` |
| Heartbeat der Hauptschleife | Nenn 1000 ms; ruhig ≤ 1,32 s; ältere Images bis 1,5 s; **einmalig 3978 ms** (`hw-222-01`, Standby, zusammenfallend mit `touch press dispatch: outcome=2`, vermutlich synchrone Hauptschleifenarbeit, Ursache nicht belegt) | `e3an.py` |

Software-Erkennungslatenz (Schätzgrösse): ein Sensorwert wird frühestens 2,0 s (Zyklus) nach dem vorigen aktualisiert, kommt mit Alter von rund 0–0,2 s im Tick an und wird im 10-ms-Tick bewertet; dazu kommt die Hauptschleifenblockade (bis 3,98 s beobachtet, nur im Standby belegt). Das ist **keine Zeit am Gerät bis zum Abschalten der Leistung** (Hardwareweg nicht gemessen).

## 3. Temperaturverhalten

Ruhelage (alle ruhigen Läufe, `bdc20b0`): Luft 21,94–22,06 °C, Kühlkörper 21,69–21,75 °C, Produkt 21,75–21,88 °C; Standardabweichung 0,00–0,05 K, Drift ≤ 0,01 K/min, **Auflösung 0,0625 K** (12 Bit) mit ±1 LSB Rauschen; grösste Änderung im 10–60-s-Fenster 0,0625–0,125 K.

Dynamik der Sitzungen mit Temperaturänderung (Peltier stromlos; Ursache unbekannt), Änderungsrate in K/min je Fenster:

| Sitzung / Kanal | 10 s | 60 s | 120 s | 300 s |
|---|---|---|---|---|
| `pr221 s10 …144136`, Kühlkörper steigend | +7,12 | +5,06 | +3,88 | +2,19 |
| `pr221 s10 …144136`, Kühlkörper fallend | −0,38 | −0,25 | −0,19 | +0,02 |
| `pr223 hw-222-01`, Luft steigend | +27,74 | +9,81 | +5,25 | +2,10 |
| `pr223 hw-222-01`, Kühlkörper fallend | −4,12 | −3,56 | −2,99 | −2,01 |

Beobachtete Wertebereiche (nur Beobachtung): Luft 21,6–40,3 °C, Kühlkörper 21,1–35,9 °C, Produkt 20,3–40,8 °C. Ausreisser: `hw-evidence-pr221/c0-retest/s8a/touch.log`, Produkt `112,125 °C` mit Status `Ok` bei Zeitstempel 240871 ms (Änderung +514 K/min über 10 s); Ursache nicht ableitbar.

Auflösungsgrenze des Trendschutzes: eine Stufe von 0,0625 K entspricht über ein Fenster `W` einer Rate von 0,0625·60 s/`W`. Für `W` = 10 s sind das 0,375 K/min, für 60 s 0,0625 K/min, für 600 s 0,00625 K/min; bei ±1 LSB Rauschen verdoppelt sich die scheinbare Rate.

## 4. Zuordnung der zwölf E3-Felder

`—` = keine Aussage aus vorhandenen Daten möglich. Die Owner-Maxima (80 °C Luft, 95 °C Kühlkörper) sind laut Kommentar 7660164486 absolute Anforderungen, **keine** Schutzwerte.

| # | Feld | Vorhandene Nachweise | Software-Randbedingung (fest) | Fehlt |
|---|---|---|---|---|
| 1 | Luft Not-unten | nur Ruhelage ≥ 21,6 °C; keine Daten unterhalb | streng geordnet, im DS18B20-Messbereich | Messung/Beurteilung kalte Seite |
| 2 | Luft Eingriff-unten | wie 1 | `Not-unten < Eingriff-unten` | wie 1 |
| 3 | Luft Eingriff-oben | beobachtet bis 40,3 °C; Owner-Maximum 80 °C | `Eingriff-oben < Not-oben` | Schutzbedingung, Abstand zu Prozess (Joghurt 43 °C) und zu 80 °C |
| 4 | Luft Not-oben | Owner-Maximum 80 °C (kein Schutzwert) | im Messbereich | Schutzbedingung |
| 5 | Kühlkörper Not-unten | nur ≥ 21,1 °C beobachtet | wie 1 | wie 1 |
| 6 | Kühlkörper Eingriff-unten | wie 5 | wie 2 | wie 5 |
| 7 | Kühlkörper Eingriff-oben | beobachtet bis 35,9 °C; Owner-Maximum 95 °C | wie 3 | Peltier-/Kühlkörper-Grenze (Herstellerangaben nicht verfügbar) |
| 8 | Kühlkörper Not-oben | Owner-Maximum 95 °C (kein Schutzwert) | im Messbereich | wie 7 |
| 9 | Kühlkörper max. Anstieg (K/min) | ruhig ≤ 0,01; unbestromte Anstiege bis 5,06 (60 s) / 7,12 (10 s) | `0 <` Wert `≤ 100` | Anstieg **unter Peltier-Leistung**; Soll-Reaktion |
| 10 | Trendfenster (ms) | Auflösungsgrenze §3; Zyklus 2 s | 10 000 … 600 000 ms | Wahl aus gemessener Anstiegsdynamik und Erkennungsanforderung |
| 11 | max. Probenalter (ms) | normales Alter ≤ 2,2 s, einmal 4,5 s; Zyklus 2 s | 1 000 … 60 000 ms; Werte unter ca. 2,3 s erzeugen im Normalbetrieb Dauer-`Blocked` | Reaktionsanforderung; Latenz am Gerät |
| 12 | Invalid-Latch (ms) | Hauptschleifenstillstand 3,98 s (Standby), Alter 4,5 s einmalig | `≥` max. Probenalter, `≤ 600 000` ms | Fehlerreaktion bei Sensorausfall im Lauf |

## 5. Host-Nachweis mit synthetischen Sätzen

Bestehender Pfad `test_thermal_safety_supervisor` (24 Tests, synthetischer Satz `testLimits()`): Validierung jeder fehlerhaften Variante, Trip und Latch je Stufe, Notstufe vor Eingriffsstufe, Invalid-Zeitgeber, Trend bei 2-s-Takt und unregelmässigen Intervallen, Lücke bricht Beobachtung, Konfiguration bei Latch verweigert. Dazu `test_r1_control_chain_integration` (S6-Trip sperrt Peltier, Aussenlüfter-Nachlauf bleibt, unkonfigurierter Thermalschutz gibt nie frei) und `test_r1_trial_profile_and_commands` (`thermal set` mit zwölf Feldern). Vorher zusammen **89/89 PASS**.

Neu (Testdelta, nur Fixtures, keine Produktwerte): `test_measured_cadence_noise_and_stalls_never_trip_and_recover` (900 s mit 2-s-Takt, gemessenem Jitter und ±1-LSB-Rauschen bei enger synthetischer Anstiegsgrenze 1 K/min: kein Trip, Ok innerhalb 40 s und danach stabil) und `test_main_loop_stalls_degrade_to_blocked_never_to_a_false_ok_or_trip` (Stillstand von 3978 ms bleibt bewertbar, ein längerer Stillstand ergibt `Blocked`, nie Ok aus veralteter Historie und nie Trip bei konstanten Werten, danach Erholung). Mutationsprobe: bei Anstiegsgrenze 0,01 K/min schlägt der erste Test erwartungsgemäss fehl. Ergebnis `test_thermal_safety_supervisor` **26/26 PASS**. Kein Produktcode geändert.

## 6. Nach Auswertung tatsächlich fehlend

Physikalische Messgrössen (extern, qualifizierte Fachperson):
1. Kühlkörper- und Lufttemperaturverlauf unter bestromtem Peltier (Anstiegsrate, Zeit bis Eingriff/Notgrenze, mit und ohne Lüfter) – bestimmt Felder 7–10.
2. Untere Temperaturbereiche (Luft, Kühlkörper) im Betrieb – Felder 1, 2, 5, 6.
3. Thermische Trägheit/Messverzug des Kühlkörpersensors an der Montagestelle.
4. Zeit von Auslösung bis tatsächlich stromlosem Leistungspfad (Hardwareweg und Lüfternachlauf).
5. Grenztemperaturen von Peltier und Kühlkörper (Herstellerunterlagen sind laut Owner nicht verfügbar; Beurteilung durch die Fachperson).

Fachlich festzulegende Schutzbedingungen (nicht aus Daten ableitbar, nicht erfunden):
1. Eingriffs- und Notgrenzen oben/unten je Sensor mit begründetem Abstand zu den Absolutmaxima und zum Prozess.
2. Zulässige Reaktionszeit und daraus Trendfenster, Probenalter und Invalid-Latch.
3. Soll-Reaktion bei Sensorausfall im Lauf und bei Hauptschleifenblockade.
4. Ob Hauptschleifenblockaden im Lauf überhaupt zulässig sind (im Standby 3,98 s beobachtet, im Lauf nicht gemessen).

Nicht Teil: Aktivierung, `thermal set` am Gerät, Änderung von Schutzfunktionen oder Parametern.
