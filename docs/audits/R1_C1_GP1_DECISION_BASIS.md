# R1 C1 – Entscheidungsgrundlage G-P1 (C1-Teilumfang, PR #224)

Status: **Entscheidungsgrundlage zur fachlichen Freigabe. Keine Werte vorgeschlagen, keine Freigabe erteilt.**
Alle Ownerfelder sind leer. Quelle der Zahlen: ausschliesslich Repository (Code, Dokumente, Image-Stand
aus [Gatepaket C1 §5](R1_C1_GATE_PACKAGE.md)). Es gilt der Ownerauftrag vom 2026-12-07: G-P1 ist hier ein
**begrenzter C1-Teilumfang** innerhalb von PR #224; die produktive Parametrierung bleibt **#35**.

```text
G-P1_C1=NOT_GRANTED     G-T=NOT_GRANTED     G-C1=NOT_GRANTED
C1=NOT_RUN              ACTUATOR_RELEASE=NO
PARAMETER_VALUES_PROPOSED_BY_AGENT=NONE
```

**Geltung der Werte.** Sie gelten nur für das gebundene Trial-Image (App-SHA-256 `ba804988…`) und den
C1-Lauf bei **physisch stromlosem Peltier-Leistungspfad**; sie sind keine C2-Werte und keine Produktwerte.
Ohne diese Werte bleibt das Gerät fail-closed (`thermal` `Unconfigured`, `planner` `absent`, Start verweigert).

## 1. Was der Owner entscheiden muss (Kurzliste)

| Nr. | Entscheidung | Wirkung | Neubau nötig? |
|---|---|---|---|
| E1 | Image-Werte (PI, Luftlimits, Übergangspolitik, Sensorqualität; [§5.1](R1_C1_GATE_PACKAGE.md)) für genau diesen Hash übernehmen **oder** ersetzen | compile-time | nur bei Ersatz (neuer Hash, `G-T` neu) |
| E2 | 10 Werte `planner set` (§2) | Laufzeit, **persistent** bis `planner clear` | nein |
| E3 | 12 Werte `thermal set` (§3) | Laufzeit, **flüchtig** (nach jedem Boot neu zu setzen) | nein |
| E4 | Programm und Sollwert für den C1-Lauf (§4) | Programmeditor | nein |

## 2. E2 – `planner set` (10 Felder)

Gültigkeit im Code (`classifyActuatorPlannerParameters`): alle Zeiten `> 0` ausser Innenlüfter-Nachlauf
(`0` = kein Nachlauf); Mindest-Ein ≤ Schaltfenster; Impulskappe ≥ Mindest-Ein; Quotenschwelle in `(0, 1]`;
Schaltfenster ≤ 2^53 ms. Eine weitere feste Ober- oder Untergrenze habe ich im Code nicht gefunden
(Suche nach firmwarefester Mindest-Totzeit ohne Treffer, obwohl [ACTUATOR_TIMING](../ACTUATOR_TIMING.md)
sie verlangt).

| # | Feld (Reihenfolge im Kommando) | Repo-Anker | Bezug zu C1 (Beobachtbarkeit) | Ownerwert |
|---|---|---|---|---|
| 1 | Schaltfenster [ms] | ACTUATOR_TIMING „gemeinsames Schaltfenster“; R1-Plan Anhang A: 30 s / 3 s als **Ausgangspunkt** (Beispiel, `TBD_COMMISSIONING`) | Länge eines Ein/Aus-Zyklus am Aussenlüfter und an der Bridge-Logik | |
| 2 | Mindest-Ein [ms] | ebd., Beispiel 3 s | Im Image gilt max. Quote 0,30: Ein-Zeit je Fenster ≤ 0,30 × Fenster; liegt Mindest-Ein darüber, entsteht ein Impuls erst über den Akkumulator (mehrere Fenster) | |
| 3 | Mindest-Aus [ms] | ACTUATOR_TIMING „Mindest-Auszeit“; kein Zahlenanker | Pause zwischen Impulsen | |
| 4 | Polaritäts-Totzeit [ms] | ACTUATOR_TIMING „Richtungswechsel“; kein Zahlenanker | in C1 nur relevant, wenn der Lauf einen Richtungswechsel zeigt; Wert muss trotzdem gültig sein | |
| 5 | Pulsakkumulator-Kappe [ms] | ACTUATOR_TIMING „Impulsakkumulator“; kein Zahlenanker | begrenzt gesammelte Ein-Zeit; ≥ Mindest-Ein | |
| 6 | Gegenrichtungs-Quotenschwelle `(0, 1]` | ACTUATOR_TIMING „bestätigter Richtungswechsel“; kein Zahlenanker | nur bei Richtungswechsel | |
| 7 | Gegenrichtungs-Dauer [ms] | ebd.; kein Zahlenanker | nur bei Richtungswechsel | |
| 8 | Request-Watchdog [ms] | ACTUATOR_TIMING „Aktualisierungs-Watchdog“: aus Reglerzyklus, Sensorzyklus und max. Software-Latenz abzuleiten; kein Zahlenanker. Bekannt: DS18B20-Wandlung 800 ms (`ds18b20_sampling_engine`); eine feste Regeltakt-Konstante habe ich nicht gefunden | zu kurz: Watchdog löst im Lauf aus (fail-closed, Abbruch); zu lang: spätere Erkennung einer veralteten Anforderung | |
| 9 | Aussenlüfter-Nachlauf [ms] `> 0` | ACTUATOR_TIMING „Aussenlüfter“: Nachlauf zwingend, Min/Max firmwarefest vorgesehen; kein Zahlenanker | **K5**: Beginn und Ende müssen für die Fachperson beobachtbar und aufzeichnbar sein | |
| 10 | Innenlüfter-Nachlauf [ms] (`0` = keiner) | ACTUATOR_TIMING „Innenlüfter“: konfigurierbar, nicht zwingend | **K3**: Innenlüfter-Ende nach Stop nur beobachtbar, wenn `> 0` | |

Kommandoform (nur Format): `planner set <window> <min_on> <min_off> <polarity_dead> <pulse_cap> <counter_quote> <counter_ms> <watchdog> <outer_postrun> <inner_postrun>`.
Die Zahlen in `test/test_r1_trial_profile_and_commands` (z. B. 30000 3000 2000 …) sind **Testeingaben, keine Vorschläge**.

## 3. E3 – `thermal set` (12 Felder)

Gültigkeit im Code (`validateThermalSafetyLimits`): je Band streng
`Not-unten < Eingriff-unten < Eingriff-oben < Not-oben`, alle endlich und innerhalb **−40 … 150 °C**
(`sensor_limits`); Anstieg `> 0` und ≤ 100 °C/min; Trendfenster 10 000 … 600 000 ms; Probenalter
1 000 … 60 000 ms; Invalid-Latch ≥ Probenalter und ≤ 600 000 ms. Der Schutz wertet **Rohproben von Luft
und Kühlkörper** aus, unabhängig von der Sensorqualitäts-Pipeline; Eingriffs- und Notgrenze verriegeln
beide (`Tripped`, kein Gegenrichtungsversuch, Fault `0x0601`); Peltier AUS, Aussenlüfter-Nachlauf bleibt.
R1-Plan Anhang A: **Grenzen ausschliesslich vom Owner, keine Zahl durch Review oder Agent.** Das Repo
enthält **keine** °C-Werte für Schrank, Peltier oder Kühlkörper; Auslösetemperatur der Temperatursicherung
ist `TBD_COMMISSIONING` ([HARDWARE](../HARDWARE.md)).

| # | Feld | Zusammenhang / Referenz im Repo | Ownerwert |
|---|---|---|---|
| 1–4 | Luft: Not-unten, Eingriff-unten, Eingriff-oben, Not-oben [°C] | Image-Luftlimits des Reglers: Sperre 5 / Reduktion 8 / Reduktion 38 / Sperre 42 °C; Sensorplausibilität Luft −20 … 60 °C. Die Schutzgrenzen sind davon getrennt und werden gegen die Rohwerte geprüft | |
| 5–8 | Kühlkörper: Not-unten, Eingriff-unten, Eingriff-oben, Not-oben [°C] | Sensorplausibilität Kühlkörper im Image −20 … 100 °C | |
| 9 | Kühlkörper max. Anstieg [°C/min] `(0, 100]` | Trend nur für den Kühlkörper; bei stromlosem Leistungspfad ohne eigene Erwärmung | |
| 10 | Trendfenster [ms] | 10 000 … 600 000 | |
| 11 | max. Probenalter [ms] | 1 000 … 60 000; Probe älter ⇒ Peltier gesperrt (`Blocked`) | |
| 12 | Invalid-Latch [ms] | ≥ Probenalter, ≤ 600 000; so lange ungültige Proben ⇒ `Tripped` | |

**Entscheidungsrelevant für K6/K7 (Fail-closed bei Sensorverlust/Trip), Ablauf = E5:** Bei stromlosem
Leistungspfad erwärmt oder kühlt sich nichts selbst. Ein Trip (K7) entsteht daher nur, wenn die Fachperson
einen Rohwert extern über eine Eingriffsgrenze bringt oder den Sensor ausfallen lässt; ob das mit einem
unkritischen Eingriff möglich ist, hängt von der Lage der Bänder zur Umgebungstemperatur ab. Das ist eine
Ownerentscheidung, keine abgeleitete Zahl. Nach einem Trip verlangt der Rearm Neustart **und** erneutes
`thermal set`; ein produktiver Fault-Reset existiert nicht (#35/#36).
Kommandoform: `thermal set <air_emerg_lo> <air_int_lo> <air_int_up> <air_emerg_up> <cool_emerg_lo> <cool_int_lo> <cool_int_up> <cool_emerg_up> <rise_c_per_min> <trend_ms> <max_age_ms> <invalid_latch_ms>`
(Testeingabe `-10 0 40 50 -20 -10 60 70 6 60000 5000 20000` ist **kein Vorschlag**).

## 4. E4 – Programm und Sollwert

Quelle: R1-Plan §6.3 (kurzes Benutzerprogramm aus dem vorhandenen Editor, kein Manual-Hold), Programmmodell
Release 1 ([PROGRAMS](../PROGRAMS.md), `program_limits.hpp`): genau eine Fermentationsphase,
Fermentationstemperatur **4,0 … 45,0 °C**, Dauer **1 … 20 160 min**, Qualifikationsband 0,1 … 2,0 °C,
Produkt-Wartezeit 1 … 1 440 min, Kühlziel 4 … 25 °C. Die genauen Pflichtfelder eines startbaren Programms
ergeben sich aus dem Editor (`Runnable`-Validierung); offene `TBD_COMMISSIONING`-Felder lassen den Start
nicht zu.

| Punkt | Entscheidung des Owners | Hintergrund aus dem Repo | Ownerwert |
|---|---|---|---|
| Sollwert [°C] | Wert und damit **Richtung** (Heizen oder Kühlen relativ zur Ist-Temperatur) | Im Image Neutralband 0,5 °C: eine Anforderung entsteht erst bei Abweichung ausserhalb; bei stromlosem Pfad ändert sich die Temperatur nicht, die Anforderung bleibt bestehen (Quote begrenzt auf 0,30) | |
| Richtungen im Lauf | eine Richtung oder beide nacheinander | Richtungswechsel unter Last gehört zu C2/#33; in C1 nur Anforderungsebene | |
| Dauer [min] | Laufdauer bis zum manuellen Stop | muss K3–K5 (Lauf, Stop, Nachlauf) abdecken | |
| Regelsensor | luft- oder produktgeführt | PROGRAMS „Auswahl beim Programmstart“; Image hat PI-Sätze für beide | |
| Stop-Art | normaler Stop (K5) und gegebenenfalls Abbruch | Aussenlüfter-Nachlauf gilt nach normalem Stop | |

## 5. Querbezüge, die der Owner bei der Wahl beachtet (Prüfliste, keine Werte)

1. **Image ↔ Laufzeitwerte:** Planner-Zeiten und die im Image fixierte max. Quote 0,30 bestimmen, ob Impulse
   direkt oder erst über den Akkumulator entstehen (§2, Feld 2). Eine Änderung der Quote ist E1 (Neubau).
2. **Watchdog ↔ Sensor-/Reglerzyklus** (§2, Feld 8) und **Probenalter ↔ Sensorzyklus** (§3, Feld 11).
3. **Nachlaufzeiten ↔ Beobachtbarkeit** (K3, K5): Zeit für Fachperson und Aufzeichnung.
4. **Thermalbänder ↔ Erreichbarkeit von K7** und Ownerentscheid zum Auslösen (E5).
5. **Lebensdauer der Werte:** `planner set` bleibt über Neustarts bestehen und erfordert am Ende
   `planner clear` samt semantischer Prüfung `planner show` = `absent` (R1-Plan §6.2); `thermal set` ist
   flüchtig und nach jedem Boot und nach jedem Trip neu zu setzen (R1-Plan §7); Änderungen im laufenden
   Lauf werden verweigert.
6. **Reihenfolge laut Stand des Images:** erst `thermal set`/`planner set`, dann Programmstart; Start-Admission
   G4 verweigert sonst. Jeder gesetzte Wert gehört ins Parameterprotokoll
   ([Gatepaket §5.4](R1_C1_GATE_PACKAGE.md)) mit Freigabe und Zeitpunkt.

## 5a. Fachliche Voraussetzungen: dokumentiert und offen (nur Verweise, Stand 2026-12-08)

Der Abhängigkeitsplan Rev. 3 ([§4](../tasks/issue-35-dependency-resolution-plan.md)) verlangt, dass die fachlichen Voraussetzungen des G-P1-Stands bei der Gate-Entscheidung
getrennt ausgewiesen werden. Dieser Abschnitt verweist nur auf Vorhandenes; er enthält keine Werte, keine Bewertung der Eignung und **keine Freigabe**. Die fachliche
Gate-Beurteilung der Fachperson ist zwingend und wird hier nicht ersetzt; die tatsächliche C1-Freigabe (`G-P1`, `G-T`, `G-C1`) bleibt offen. Festgestellt wird nur, dass der
Abhängigkeitsplan Ü5 (V1; V2 bei Befund) **nicht** als Vorgänger von Ü3/Ü4 führt (Ü5 ist Vorgänger von Ü6).

| Gegenstand | Dokumentiert (Verweis) | Offen (Nachweis oder fachliche Beurteilung) |
|---|---|---|
| Request-Watchdog (Feld 8): Ableitung | Ableitungsregel ohne Zahl: Reglerzyklus = Rhythmus der Hauptschleife, maximale Softwarelatenz, Sensorzyklus über das Probenalter ([ACTUATOR_TIMING](../ACTUATOR_TIMING.md), „Ableitungsregel des Aktualisierungs-Watchdogs“; [Befundbericht](ISSUE35_SCHNITT2_BEFUNDBERICHT.md) Abschnitte 5, 8.2) | fachliche Erkennungsdauer, Rolle des Sensorzyklus, messgestützte Revision (Ü8); Beurteilung durch die Fachperson |
| Request-Watchdog: Vertragsbewertung (V2) | Stand: [Befundbericht](ISSUE35_SCHNITT2_BEFUNDBERICHT.md) Abschnitte 7, 8 und [V2-Plan](../tasks/issue-35-v2-contract-evidence-plan.md) | verbleibende Nachweislücken und die festgestellte Abweichung bei Anzeige/Ack/Nachvollziehbarkeit (8.3, 8.5); unabhängige Überwachung (W5) und ihre Eignung |
| Firmwarefeste Zeitgrenzen (V1) | Existenz der Grenzen ist SSOT-Anforderung; im Code nur strukturelle Prüfung, eine feste Unter-/Obergrenze gibt es nicht ([Schnitt-3-Plan, Anlage A](../tasks/issue-35-schnitt3-v1-enforcement-plan.md)) | Grenzwerte (E1/OE1) für Schaltfenster, Mindest-Ein/-Aus, Totzeit (Felder 1–4) und Außenlüfter-Nachlauf (Feld 9); **Zuordnung offen und nicht entschieden:** Impulsgrenze (Feld 5) und Innenlüfter-Nachlauf (Feld 10), siehe Anlage A.1/A.2 |
| Relationen der Aktorplaner-Werte (A2) | ohne Zahlen ([ACTUATOR_TIMING](../ACTUATOR_TIMING.md), „Beziehungen der offenen Werte“) | fachliche Beurteilung der gewählten Werte |
| Aufbau- und Datenblattbeurteilung | – | Fachperson ([Gatepaket C1](R1_C1_GATE_PACKAGE.md) §4) |

Bei einer Wertwahl in den Feldern 1–5 und 8–10 gilt zusätzlich: Ein später gemergtes Code-Delta (V1, V2) ändert das Image und erfordert für das neue Image eine neue
Hash-Bindung und `G-T` ([V2-Plan §8](../tasks/issue-35-v2-contract-evidence-plan.md)); ein dann noch gespeicherter `planner set`-Satz außerhalb späterer Grenzen würde
laut E2 = Option A strikt abgelehnt, daher ist `planner clear` samt `planner show` = `absent` am C1-Ende (Punkt 5 der Prüfliste) Voraussetzung für den Übergang.

## 6. Rückmeldeformular (vom Owner auszufüllen; Eintrag ins Parameterprotokoll durch den Agenten)

```text
E1  Image-Werte:            ÜBERNOMMEN | ERSETZEN (Neubau)        freigegeben von/am: ______
E2  planner set:            ______ ______ ______ ______ ______ ______ ______ ______ ______ ______
E3  thermal set:            ______ ______ ______ ______ ______ ______ ______ ______ ______ ______ ______ ______
E4  Programm:               Sollwert ______ °C   Dauer ______ min   Regelsensor ______   Stop ______
```

Grenzen dieses Dokuments: keine Wertvorschläge, keine Bewertung der Eignung am Aufbau (Fachperson),
keine Freigabe von `G-T`/`G-C1`, keine Geräteanweisung, keine C2-Grenzen (`G-P2`), keine Änderung am Image.
