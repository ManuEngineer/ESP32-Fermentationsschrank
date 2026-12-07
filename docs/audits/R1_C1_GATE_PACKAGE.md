# R1 – Gatepaket C1 (integrierte Lüfter- und Regelkette), Issue #32, PR #224

**Stand 2026-12-07: Ownerentscheid „Scopeabschluss und Weiterplanung“ – der C1-Funktionsnachweis ist aus dem Abschlussumfang von PR #224 ausgegliedert und bleibt als offener Restumfang von #32 bestehen (kein PASS, keine akzeptierte technische Abnahme). Dieses Paket bleibt als wiederverwendbare Vorbereitung erhalten.** Scope Rev. 3 war freigegeben (`SCOPE_PLAN_SHA=ae8d9628dcc67bd33c17317bd988d7638eaf3229`); Software-Review und Fix Verification `PASS` (`fe05df7`). Es liegt keine externe C1-Evidence vor, nichts ausgewertet.** `C1=NOT_RUN` (`HW-R1-C1`), `G-P1`, `G-T`, `G-C1`
`NOT_GRANTED`, `FLASH=NOT_PERFORMED`, `ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`.
Dieses Paket definiert **keine** Kriterien, Werte oder Freigaben neu: es bindet das Image, sammelt
die externe Evidence und hält die Auswertung gegen die vorhandenen Akzeptanzkriterien fest.
Rahmen: [Plan Rev. 3 (Scopeergänzung)](../tasks/issue-32-c1-functional-evidence-scope-plan.md) (freigegeben `ae8d962`; Abschlussumfang durch den Ownerentscheid 2026-12-07 geändert, siehe Nachtrag im Plan),
[Plan Rev. 2](../tasks/issue-32-c1-integrated-fan-chain-plan.md) (`064c66f`, Diagnose),
[R1-Trial-Plan §7–§9](../tasks/r1-sensor-display-and-control-trial-plan.md), `HW-R1-C1` in
[ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md), [Gatepaket C0](R1_C0_GATE_PACKAGE.md) als Formvorbild.

**Zuständigkeit und Grenze.** Dieses Paket ist reine Dokumentation, Artefaktbindung und Auswertung
extern erhobener Evidence. Flash, Zugriffe am Gerät, physische Prüfungen, die physische Qualifikation und
die Sicherheitsbeurteilung sind ausschliesslich externe Aufgaben einer qualifizierten erwachsenen
Fachperson und werden hier weder angeleitet noch ausgeführt oder freigegeben. Der Auftrag legt keine
Parameterwerte fest.

**Verschiebung (Ownerentscheid 2026-12-07).** PR #224 schliesst mit dem unabhängig geprüften Softwareumfang A–C
(lesende Diagnose, digitale Nachweise). Dieses Paket, die Artefaktbindung und die
[Entscheidungsgrundlage G-P1](R1_C1_GP1_DECISION_BASIS.md) bleiben unverändert als Vorbereitung für den
späteren C1-Funktionsnachweis erhalten; es gibt keine erneute Implementierung und keinen parallelen
Parametervertrag. Werte und Grenzen gehören #35. Der physische Nachweis ist offener Restumfang von #32.
Weder diese Verschiebung noch der PR-Abschluss ist ein `PASS` oder eine technische Abnahme von `HW-R1-C1`;
offene Freigaben (`G-P1`, `G-T`, `G-C1`) bleiben offen. Ein späterer Flash braucht eine eigene
Hash-Bindung (`G-T`), falls sich das Image ändert oder der Owner das gebundene Image neu beurteilt.

## 1. Artefaktbindung (Builder-Nachweis, nicht geflasht)

| Feld | Wert |
|---|---|
| Build | `python3 scripts/build_r1_control_trial.py` (`esp32_bringup` mit `APP_R1_CONTROL_TRIAL`, sauberer Quellbaum, ESP-IDF v6.1) |
| Source-HEAD des Builds | `6f4da6443c73e230df070c95b52ef056e2b071e7` (`SOURCE_TREE_CLEAN=YES`; gegenüber dem Software-Reviewstand `fe05df7` nur Dokumentation geändert) |
| Software-Reviewstand | Diagnose A–C + Korrekturdelta B1–B3, Fix Verification `PASS` auf `fe05df7` (Owner) |
| Freigegebener Plan der Software | Rev. 2, `064c66fbe5cc2d6258efb79b0a3af0a48d7c28ea` |
| Artefaktordner (nicht im Repo) | `../hw-evidence-pr224/c1/` (neben dem Repository, mit `SHA256SUMS.txt`; enthält App, ELF, Bootloader, Partitionstabelle, `flash_args`, `project_description.json`) |
| App-Datei, Grösse | `esp32_fermentationsschrank.c1-6f4da64.bin`, 1 859 632 B (Build vom 2026-12-07; ein Neubau derselben Quelle liefert wegen eingebetteter Bauzeit einen anderen Hash) |
| SHA-256 App | `ba804988e57717964f2a580c3fd0648da179c7b3c2826e9d836cec93edda6e38` |
| SHA-256 ELF | `d98c8d5505fd04758c4291eb39ec53154cb4d4aef0d21b7a48ea6d8d8675044e` |
| SHA-256 Partitionstabelle (Build) | `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d` (gleich der Partitionstabelle des S10-Images im C0-Paket) |
| SHA-256 Bootloader (Build) | `fcce935fe5d31d1ab4e86f05d11bf1ff120b9331d489d8b1958c3693efb2d8f4` |
| Verifikation | dokumentierter **Builder-Nachweis**, nicht unabhängig verifiziert; Hashes aus dem lokalen Build (`SHA256SUMS.txt`) |
| `G-T` für genau diesen App-Hash | `NOT_GRANTED` |

**Prüfung der Firmware und Bindung (Builder-Nachweis, 2026-12-07, ohne Gerätezugriff):**

| Prüfung | Ergebnis |
|---|---|
| `SHA256SUMS.txt` gegen die Dateien | alle sechs `OK` |
| `esptool image_info` der App | Prüfsumme und Validierungshash `valid`; Projekt `esp32_fermentationsschrank`; App-Version `6f4da64`; ESP-IDF v6.1; Flash DIO, 40 m, 4 MB |
| ELF-SHA-256 im App-Deskriptor | gleich der ELF-Datei (`d98c8d55…`) |
| Codeänderungen seit `6f4da64` an `main/`, `lib/`, `src/`, `include/`, `partitions/`, `sdkconfig.defaults*`, `CMakeLists.txt` | keine (0 Dateien); seither nur Dokumentation |
| Trial-/Diagnosetexte im Image | `R1_TRIAL TRIAL_NOT_COMMISSIONED … initial_outputs=OFF`, Warnung zum Peltier-Leistungspfad, Formate `R1_TRIAL_CHAIN` und `R1_TRIAL_CHAIN_DETAIL` mit `drv=unconfirmed` sowie die `state=overflow`-Marker vorhanden |
| Flashlayout laut `flash_args` | App-only-Adresse `0x10000`; Partitionstabelle gleich der des S10-Images; Bootloader unverändert gebaut |

Das ist kein Nachweis über das Gerät: der installierte Stand, die Partitionstabelle im Gerät und der
geflashte Hash werden nur von der Fachperson am Gerät gelesen (§7).

Trial-Werte im Image (Profil `main/r1_control_trial_profile.hpp`) bleiben `PROPOSAL_NOT_APPROVED`;
ein Boot mit ihnen aktiviert nichts, Regelung braucht expliziten Programmstart, gültige
PI-/Planner-/Schutzparameter und Admission G4. Eine Änderung der Software oder der compile-time
Werte erzeugt einen neuen Hash und macht diese Bindung ungültig.

## 2. Durchführung und Evidence-Quellen (nur Verweise)

Die Durchführung des C1-Nachweises ist eine externe Aufgabe und folgt den **bestehenden Fachverträgen**,
die hier nicht neu definiert werden: [R1-Trial-Plan §7–§9](../tasks/r1-sensor-display-and-control-trial-plan.md)
(Stufe C1, Beobachtungskriterien, Parameter-/Thermalstufen, Abschlusszuordnung),
[Gatepaket C0](R1_C0_GATE_PACKAGE.md) (App-only-Verfahren, Integritätsvergleich, Bootlog-Erwartungen),
[Plan reale Lüfterprüfung](../tasks/issue-32-real-fan-verification-plan.md). Dieses Paket enthält keine
Gerätebefehle, keine Verdrahtungs- oder Lastanweisung und keine Freigabe.

Als Evidence-Quelle der Firmware dienen die bestehenden Diagnosezeilen: alle 5 s `R1_TRIAL_CHAIN` und
`R1_TRIAL_CHAIN_DETAIL` (nur im periodischen Block), zusammen mit den bestehenden `R1_TRIAL_*`-Statuszeilen.
Sie zeigen berechnete Ergebnisse, immer `drv=unconfirmed`; Feldübersicht in der
[Evidence](ISSUE32_C1_OBSERVATION_EVIDENCE.md#korrekturdelta-nach-implementierungsreview-b1-bis-b3).
Wechsel zwischen zwei Blöcken werden nur gezählt (`dx`), nicht einzeln gezeigt. Keine neue Instrumentierung.

## 3. Kriterien und Evidence (alle offen)

Kriterien stammen unverändert aus R1-Trial-Plan §8 (Stufe C1) und `HW-R1-C1`; es werden keine
Kriterien geändert oder ergänzt. Jede Zeile trennt die **Aussageebenen**: (a) Regleranforderung bzw.
Planner-Annahme (berechnet), (b) digital belegte Treiberanbindung (SIM-/Hostnachweise), (c) extern
bestätigter physischer Zustand. `m=1` bedeutet nur Sequenzgleichheit im selben Tick, `drv=unconfirmed` ist
fest und beides **keine Treiberrückmeldung**. Eine Diagnosespalte allein erhält nie `PASS` für einen
physischen Zustand.

| Nr. | Kriterium | (a) berechnet (Diagnose) | (b) digital belegt | (c) extern bestätigt | Status |
|---|---|---|---|---|---|
| K1 | Programmstart mit C1-Parametern inkl. Thermalschutzkonfiguration; Admission G4 | **Admission-Nachweis:** `gate`, `lc`, `th`, `adm` und Startannahme im Log zeigen die berechnete Zulassung | SIM-R1-S2 (Admission), SIM-R1-S3-S5 | **tatsächlicher Parameterstand:** `planner show`/`thermal show` des Laufs und Parameterprotokoll §5.4 mit Ownerfreigabe; die Admission belegt nicht, *welche* Werte gelten | `NOT_RUN` |
| K2 | Echte `ControlRequest` des Reglers erreicht Planner und Driver | **Regleranforderung/Planner-Annahme:** `ctl`, `rq`, `ac`, `m=1` im selben Tick (nur Annahme der Sequenz im Plan) | **Treiberanbindung:** SIM-218-01 (Planner→Driver→Sink-Aufrufe im Host) | **physischer Zustand:** nur über K3–K5; `m=1` und `drv=unconfirmed` sind keine Treiberrückmeldung | `NOT_RUN` |
| K3 | Innenlüfter-Zustände im Regelablauf | `i`, `pl`, `pdir` (berechnet) | SIM-218-01, `HW-32-04` (Einzelkanal) | Beobachtung der Fachperson mit Zeitbezug | `NOT_RUN` |
| K4 | Aussenlüfter-Zustände im Regelablauf | `o`, `pl`, `pdir` (berechnet) | SIM-218-01, `HW-32-05` (Einzelkanal) | Beobachtung der Fachperson mit Zeitbezug | `NOT_RUN` |
| K5 | Aussenlüfter-Nachlauf bei Stop | `orun`, `o` (berechnet, Frist) | SIM-218-01 (Nachlauf im Host) | Beobachtung der Fachperson (Beginn/Ende) | `NOT_RUN` |
| K6 | Fail-closed bei Sensorverlust | `gate`, `why`, `ctl`, `cage` (berechnet) | SIM-218-02, SIM-R1-S3-S5 | Beobachtung der Fachperson, Aufzeichnung | `NOT_RUN` |
| K7 | Fail-closed bei Trip (Firmware-Temperaturschutz S6) | `lc`, `th`, `why` (berechnet) | SIM-R1-S6 | Beobachtung der Fachperson, Fault `0x0601` | `NOT_RUN` |
| K8 | Peltier-Leistungspfad stromlos | – (keine Aussage der Diagnose über den Leistungszustand; eine berechnete Richtung ist **kein** Beleg) | – | **ausschliesslich externe Bestätigung der Fachperson** (Leistungszustand), nicht aus `pdir`/`cdir` abgeleitet | `NOT_RUN` |

Bewertungsstufen je Zeile: `PASS`, `PARTIAL`, `FAIL`, `NOT_RUN`, `NOT_BOUND` (Evidence ohne Bindung an
den Hash aus §1). Abgeleitete Gesamtwerte: `C1_TECHNICAL_EVIDENCE` (`NOT_RUN`), `C1_OWNER_ACCEPTANCE` (offen).

## 4. Von der Fachperson am Gerät zu bestätigen (offen, nicht vermutet)

Aufbaustand und Peltier-Leistungspfad physisch stromlos, BTS7960-Logik angeschlossen, Lüfter OUT1/OUT2
angeschlossen, Beobachtungs- und Trennmöglichkeit, Aussenlüfter zuvor funktionsgeprüft
(`HW-32-05`): **Angaben der Fachperson, bisher nicht bestätigt**. Angaben aus früheren Sitzungen gelten
nicht für dieses Image. Die Sicherheitsbeurteilung liegt ausschliesslich dort.

## 5. G-P1: Voraussetzungen und offene Entscheidungen (Übersicht)

Zusammenstellung des Ist-Stands aus Code und Plänen. Es werden **keine Werte vorgeschlagen oder
bewertet**; Zahlen in 5.1 sind der heutige Inhalt des Images (`PROPOSAL_NOT_APPROVED`), keine Empfehlung.
Alle Entscheidungen liegen beim Owner, die Eignung beim Aufbau bei der Fachperson.

Die kompakte Entscheidungsgrundlage für E1–E4 mit Repo-Ankern, Gültigkeitsgrenzen und leerem
Rückmeldeformular steht in [R1_C1_GP1_DECISION_BASIS.md](R1_C1_GP1_DECISION_BASIS.md)
(C1-Teilumfang von G-P1 in PR #224; produktive Parametrierung bleibt #35).

### 5.1 Im Image fest eingebaut (compile-time, `trialControlChainParameters()` / `trialSensorQualityConfigs()`)

Der Header verlangt Ownerfreigabe dieser Werte **vor dem ersten Flash** eines Trial-Images; ein anderer
Wert erfordert Neubau, neuen Hash und neues `G-T`.

| Gruppe | Inhalt im Image (heutiger Stand) |
|---|---|
| PI Luft Heizen/Kühlen (je Satz: Kp / Ki / Neutralband / max. Quote) | 0,10 / 0,002 / 0,5 / 0,30 (beide Richtungen gleich) |
| PI Produkt Heizen/Kühlen | 0,05 / 0,001 / 0,5 / 0,30 (beide Richtungen gleich) |
| max. Integrationsschritt | 10 000 ms |
| Luftlimits (untere Sperre / untere Reduktion / obere Reduktion / obere Sperre) | 5,0 / 8,0 / 38,0 / 42,0 °C |
| Integrator-Übergangspolitik | Richtungs-, Rollen-, Zielwechsel: `Reset`; maximale Übernahmequote 0,2 |
| Sensorqualität Luft und Produkt | Median 3, Tiefpass-τ 5,0 s, plausibel −20…60 °C, max. Änderungsrate 20 °C/s, max. Alter 10 000 ms, max. 3 ungültige in Folge, 2 gültige zur Erholung, Erholungsstabilität 2 000 ms |
| Sensorqualität Kühlkörper | wie oben, plausibel −20…100 °C |

**Entscheidung E1 (Owner):** diese Werte für genau diesen Hash freigeben **oder** Austausch (dann Neubau,
neuer Hash, `G-T` neu, Artefaktbindung §1 neu).

### 5.2 Zur Laufzeit über die bestehenden Konsolen (Ownerwerte, nicht im Image)

Ein Boot ohne diese Werte bleibt fail-closed: `thermal` `Unconfigured`, `planner` `absent`, Startadmission
verweigert. Die Konsolen prüfen mit den bestehenden Validierungen; die Tabellen nennen nur Feldreihenfolge
und die im Code vorhandenen Gültigkeitsbedingungen.

| Konsole | Felder in Reihenfolge | Gültigkeitsbedingungen im Code |
|---|---|---|
| `planner set` (10) | Schaltfenster [ms], Mindest-Ein [ms], Mindest-Aus [ms], Polaritäts-Totzeit [ms], Pulsakkumulator-Kappe [ms], Gegenrichtungs-Quotenschwelle, Gegenrichtungs-Dauer [ms], Request-Watchdog [ms], Aussenlüfter-Nachlauf [ms], Innenlüfter-Nachlauf [ms] | alle Zeiten `> 0` ausser Innenlüfter-Nachlauf (`0` = kein Nachlauf); Mindest-Ein ≤ Schaltfenster; Kappe ≥ Mindest-Ein; Quotenschwelle `> 0` und ≤ 1; Aussenlüfter-Nachlauf `> 0` |
| `thermal set` (12) | Luft Not-unten, Luft Eingriff-unten, Luft Eingriff-oben, Luft Not-oben, Kühlkörper Not-unten, Eingriff-unten, Eingriff-oben, Not-oben [°C], Kühlkörper max. Anstieg [°C/min], Trendfenster [ms], max. Probenalter [ms], Invalid-Latch [ms] | je Band streng geordnet Not-unten < Eingriff-unten < Eingriff-oben < Not-oben, alle innerhalb des Sensormessbereichs (laut `orderedBand`); Anstieg `> 0` und ≤ 100 °C/min; Trendfenster 10 000…600 000 ms; Probenalter 1 000…60 000 ms; Invalid-Latch ≥ Probenalter und ≤ 600 000 ms |

**Entscheidungen E2/E3 (Owner):** Werte für `planner set` (E2) und `thermal set` (E3); Thermalgrenzen
ausschliesslich vom Owner (R1-Trial-Plan Anhang A), C1-Stufe mit stromlosem Peltier-Leistungspfad.

### 5.3 Weitere offene Entscheidungen und Voraussetzungen für den Lauf

| Nr. | Punkt | Entscheider / Bestätiger | Status |
|---|---|---|---|
| E4 | Programm für den C1-Lauf: kurzes Benutzerprogramm aus dem vorhandenen Editor (R1-Trial-Plan §6.3), Sollwert/Dauer als Ownerangabe | Owner | offen |
| E5 | Ablauf der Beobachtungsfälle K3–K7 und wie Sensorverlust (K6) und Trip (K7) herbeigeführt werden | Fachperson / Owner | offen |
| E6 | `G-T`: Freigabe des App-only-Flashs für genau den Hash aus §1 | Owner | `NOT_GRANTED` |
| E7 | `G-C1`: physische Freigabe | Owner / Fachperson | `NOT_GRANTED` |
| E8 | Wer die einzelnen Schritte am Gerät ausführt und aufzeichnet (extern) | Owner / Fachperson | offen |
| V1 | Bestätigung Aufbaustand und Leistungspfad stromlos (§4) | Fachperson | unbestätigt |
| V2 | Ablage der Evidence (Aufzeichnung, Fotos, Protokolle) und Hashbindung (§8) | Fachperson | offen |

### 5.4 Parameterprotokoll (vom Owner auszufüllen; leer)

| Gruppe | Entscheidung | Freigegeben durch / am | Wert-/Kommandostand |
|---|---|---|---|
| E1 compile-time im Image (§5.1) | offen | – | – |
| E2 `planner set` | offen | – | – |
| E3 `thermal set` | offen | – | – |
| E4 Programm / Sollwert | offen | – | – |

## 6. Abbruch und Befund (nur Verweis)

Es gelten die **bestehenden** Abbruchkriterien und das DEV-Verfahren aus
[R1-Trial-Plan §8](../tasks/r1-sensor-display-and-control-trial-plan.md) und dem
[Gatepaket C0 §3](R1_C0_GATE_PACKAGE.md); hier werden keine neuen Kriterien oder Grenzwerte
definiert. Befunde werden in §7 festgehalten; ein Befund führt zu Befundbericht und lokalem
Korrekturplan, nicht zu einer stillen Wiederholung (Plan Rev. 3 §3).

## 7. Ergebnis und Verknüpfung (wird nach externer Evidence ausgefüllt)

**Sichtung der vorliegenden Evidence (Schnitt E), Stand 2026-12-07:** Im Artefaktordner liegen ausschliesslich
die gebauten Artefakte aus §1 (Integrität geprüft: alle sechs Dateien gleich `SHA256SUMS.txt`); es liegen
**keine** Aufzeichnung, kein Foto, kein Protokoll, kein Parameterprotokoll und keine Bestätigung der
Fachperson vor, auch keine Mitteilung dazu am PR oder Issue. Es gibt daher nichts gegen K1–K8
auszuwerten; alle Zeilen, `C1_TECHNICAL_EVIDENCE` und `C1_OWNER_ACCEPTANCE` bleiben unverändert offen.
Es wurden keine Nachweise aus dem digitalen Stand, aus Plausibilität oder aus früheren Sitzungen ergänzt.
Dieser Eintrag ist die Aussage „keine externe Evidence vorhanden“, kein Ergebnis eines Gerätelaufs.

**Abschlussbewertung (Schnitt F, Stand Ownerentscheid 2026-12-07):** `C1_FUNCTIONAL_EVIDENCE=DEFERRED_OPEN_REMAINDER_OF_#32`
(kein `PASS`, keine akzeptierte technische Abnahme). Der Abschlussumfang von PR #224 umfasst den Softwareumfang A–C
und die dokumentierte Vorbereitung; der physische Nachweis ist ausgegliedert. #32 bleibt offen (fachlicher Abschluss
erst nach nachgewiesener produktiver Lüfterfunktion und Aussenlüfter-Nachlauf im integrierten Regelversuch, Plan Rev. 3
§3 Regel 7). Bei Vorliegen externer Evidence wird sie in diesem Paket je Kriterium eingetragen (Ebenen (a)/(b)/(c),
Bindung an §1); Ort und Zeitpunkt bestimmt der owning Pfad von #32 nach Ownerentscheid.

Bestehender Abschlussvertrag: [R1-Trial-Plan §8 (Beobachtungskriterien), §9 und Nachtrag 2026-12-05](../tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)
(Zuordnung des offenen Umfangs). Es werden keine zusätzlichen Grenzwerte, Prüfverfahren oder
Messkampagnen eingeführt; Felder ohne vorliegenden externen Nachweis bleiben offen (`NOT_RUN`/leer).

**Bindung und Sitzung**

| Feld | Wert |
|---|---|
| Sitzung(en), Datum, ausführende Person (extern) | – |
| geflashter App-Hash (extern gelesen) | – |
| Übereinstimmung mit §1 | – |
| Aufzeichnung/Fotos/Protokolle (Ablage, SHA-256) | – |

**Kriterien:** K1–K8 gemäss §3, Ebenen (a)/(b)/(c) getrennt; alle `NOT_RUN`. `C1_TECHNICAL_EVIDENCE` `NOT_RUN`.

**Ressourcen und Stabilität** (vorhandene Nachweise des Laufs; keine neue Messkampagne)

| Feld | Wert |
|---|---|
| Stack-Reserve im Betrieb (offen; Vergleichswert #192, in dieser Software nicht verändert, Diagnose-Evidence „nicht belegt“) | – (`NOT_RUN`) |
| Heap-/Ressourcenzeilen der Sitzung (`resources` o. ä. aus der vorhandenen Ausgabe) | – |
| Boot-/Stabilitätsbefund (Panic/WDT/Neustarts, Heartbeat) | – |

**Konfigurations- und Persistenzbefunde**

| Feld | Wert |
|---|---|
| Parameterstand tatsächlich (`planner show`/`thermal show`) und Bezug zu §5.4 | – |
| Integritätsvergleich `nvs`/`state_store` vor/nach der Sitzung (bestehendes C0-Verfahren) | – |
| Abweichungen/offene Persistenzbefunde (z. B. die offene NVS-Abweichung aus dem C0-Paket) | – |

**Bestätigter Abschlusszustand** (extern, durch die Fachperson)

| Feld | Wert |
|---|---|
| Leistungspfad und Ausgänge am Sitzungsende | – |
| Zustand des Aufbaus/Images nach der Sitzung | – |
| Rückbau/DEV-Zustand nach bestehendem Verfahren | – |

**Abweichungen, Befunde, Empfehlung**

| Feld | Wert |
|---|---|
| Abweichungen und Befunde | – |
| Empfehlung für PR #224 / #32 | offen (erst nach Auswertung; Entscheid beim Owner) |

## 8. Auswertungsjournal (fortlaufend)

Eintrag je Eingang externer Evidence oder Entscheidung; keine Vorabeinträge. Ebenen: (a) berechnet,
(b) digital, (c) extern. Evidence ohne Bindung an den Hash aus §1 wird `NOT_BOUND` geführt.

| Nr. | Datum/Zeit | Eingang oder Entscheidung | Quelle / Ablage, SHA-256 | Kriterium, Ebene | Bewertung / Anmerkung |
|---|---|---|---|---|---|
| J0 | 2026-12-07 | Prüfung der Firmware, Bindung und G-P1-Übersicht (§1, §5); keine externe Evidence | lokaler Build, `SHA256SUMS.txt` | – | Voraussetzungen offen; Flash und Test erst auf Meldung des Owners „bereit“ |
| J1 | 2026-12-07 | Owner meldet „bereit“, bedient selbst und gibt alles frei und bestätigt; Auftrag: nur Entscheidungsgrundlage für die fehlenden C1-Parameter (G-P1 als C1-Teilumfang in PR #224, #35 bleibt für die Produktparametrierung); Prüfstand lesend: FT232 A05B06CL an `/dev/ttyUSB0`, Artefakt-Hashes OK | [R1_C1_GP1_DECISION_BASIS.md](R1_C1_GP1_DECISION_BASIS.md) | – | Werte E1–E4 weiter offen, `G-T`/`G-C1` weiter `NOT_GRANTED`, kein Flash, keine Parametrierung, `C1=NOT_RUN` |
| J2 | 2026-12-07 | Ownerentscheid „PR #224 – Scopeabschluss und Weiterplanung #35“: C1-Funktionsnachweis aus dem PR-Abschluss ausgegliedert, offener Restumfang von #32; Paket, Diagnose, digitale Nachweise und G-P1-Entscheidungsgrundlage bleiben als Vorbereitung erhalten | Owner-Auftragsdatei | – | `C1=NOT_RUN`, `ACTUATOR_RELEASE=NO`, `G-P1`/`G-T`/`G-C1` weiter `NOT_GRANTED`; kein Flash, keine Parametrierung, kein neuer Build |
