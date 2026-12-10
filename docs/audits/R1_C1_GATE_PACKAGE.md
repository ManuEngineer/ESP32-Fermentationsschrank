# R1 – Gatepaket C1 (integrierte Lüfter- und Regelkette), Issue #32, PR #224

**Stand 2026-12-07: Ownerentscheid „Scopeabschluss und Weiterplanung“ – der C1-Funktionsnachweis ist aus dem Abschlussumfang von PR #224 ausgegliedert und bleibt als offener Restumfang von #32 bestehen (kein PASS, keine akzeptierte technische Abnahme). Dieses Paket bleibt als wiederverwendbare Vorbereitung erhalten.** Scope Rev. 3 war freigegeben (`SCOPE_PLAN_SHA=ae8d9628dcc67bd33c17317bd988d7638eaf3229`); Software-Review und Fix Verification `PASS` (`fe05df7`). Es liegt keine externe C1-Evidence vor, nichts ausgewertet. `C1=NOT_RUN` (`HW-R1-C1`), `G-P1`, `G-T`, `G-C1`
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
offene Freigaben (`G-P1`, `G-T`, `G-C1`) bleiben offen. Jeder weitere Flash benötigt eine eigene
Hash-Bindung (`G-T`).

**Gemeinsame Evidenzreferenz #32/#33 und Bindungen (PR #229, Plan Rev. 2 freigegeben auf `949deefb0a1ec795cf2bd678f13ebaa9821bfb7e`).** Dieses Paket
bleibt das kanonische Dokument für K1–K8 und die extern erhobene Evidence und dient zusätzlich als gemeinsame Zuordnungsreferenz für #32 und #33 (§9); die normativen
Kriterien bleiben in ihren Quellen. Die Artefaktbindung ist zweigeteilt: **§1 ist die historische Bindung** (Image `6f4da64`, nur historische Evidenz, nicht Zielstand), **§1a ist die Zielbindung**
für künftige Evidenz und derzeit `UNBOUND`. Aktive Verweise auf „die Bindung“ meinen die jeweils gültige Zielbindung (§1a). Es erfolgt keine Bindung eines neuen Zielimages in #229.

## 1. Artefaktbindung (Builder-Nachweis, nicht geflasht)

**Historische Bindung.** Dieser Abschnitt hält unverändert das Image von PR #224 fest. Es ist historische Evidenz und **nicht der Zielstand** (Plan Rev. 2, D-2); die Bindung wird weder überschrieben noch
für ungültig erklärt. Die Zielreferenz für künftige Evidenz steht in §1a.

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

## 1a. Zielbindung (derzeit ungebunden)

Zielreferenz für **künftige** Evidence. Sie wird erst nach Abschluss der dafür erforderlichen Softwarearbeiten und durch den Owner gesetzt; bis dahin gibt es keine gültige Bindung für neue Evidence.
Das ESP-IDF-Upgrade auf v6.1.1 erfolgt in einem separaten PR nach Abschluss von PR #229 und wird hier nicht vorweggenommen. Historische Aussagen und Hashes aus §1 bleiben unverändert.

| Feld | Wert |
|---|---|
| Status | `UNBOUND` (`TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK`) |
| Source-Stand, Build, App-SHA-256, ELF-SHA-256, Partitionstabelle, Bootloader | – (nicht gesetzt) |
| Verifikation (Builder-Nachweis) | – |
| `G-T` für die Zielbindung | `NOT_GRANTED` |
| Logformat-Schlüssel | richtet sich nach dem Image-Hash der Zielbindung; Evidence zum historischen Image wird mit dem Schlüssel von §1 gelesen und nicht gemischt: `R1_TRIAL_CHAIN` Feld `age=` heisst im aktuellen Stand `a=` (gleiche Bedeutung), neu ist `f=%04X` (Maske der im Tick beobachteten Fehlerursachen; im alten Format „nicht erfasst“, nicht „keine Ursache“); übrige Felder und Semantik (`drv=unconfirmed`, Gate vor Planner, `state=overflow`) unverändert |
| Trennung der Belege | *digital/Builder:* Hashbindung, Ressourcenvergleich Trial `6f4da64`→`bcdaa46` ([Befundbericht #35 §9.2](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#92-gezielter-ressourcenvergleich), gilt für den damaligen Stand, nicht für die Zielbindung); *real, `NOT_RUN`:* Stackreserve am Gerät, Heap, Verhalten unter Last, jeder Gerätenachweis |

Setzen der Zielbindung: Eintrag der Felder durch den Owner mit Journalzeile (§8); ein neuer Hash bedeutet neues `G-T`.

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
die gültige Zielbindung, §1a; Evidence zum historischen Image aus §1 wird getrennt als historisch ausgewiesen). Abgeleitete Gesamtwerte: `C1_TECHNICAL_EVIDENCE` (`NOT_RUN`), `C1_OWNER_ACCEPTANCE` (offen).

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

**Entscheidung E1 (Owner):** diese Werte für das Image der gültigen Zielbindung (§1a) freigeben **oder** Austausch (dann Neubau,
neuer Hash, `G-T` neu, Zielbindung §1a neu; das historische §1 bleibt unverändert).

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
| E6 | `G-T`: Freigabe des App-only-Flashs für genau den Hash der gültigen Zielbindung (§1a, derzeit `UNBOUND`) | Owner | `NOT_GRANTED` |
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
Bindung an die gültige Zielbindung §1a); Ort und Zeitpunkt bestimmt der owning Pfad von #32 nach Ownerentscheid.

Bestehender Abschlussvertrag: [R1-Trial-Plan §8 (Beobachtungskriterien), §9 und Nachtrag 2026-12-05](../tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)
(Zuordnung des offenen Umfangs). Es werden keine zusätzlichen Grenzwerte, Prüfverfahren oder
Messkampagnen eingeführt; Felder ohne vorliegenden externen Nachweis bleiben offen (`NOT_RUN`/leer).

**Bindung und Sitzung**

| Feld | Wert |
|---|---|
| Sitzung(en), Datum, ausführende Person (extern) | – |
| geflashter App-Hash (extern gelesen) | – |
| Übereinstimmung mit der gültigen Zielbindung (§1a; derzeit `UNBOUND`); Evidence zum historischen Image (§1) getrennt geführt | – |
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
(b) digital, (c) extern. Evidence ohne Bindung an die gültige Zielbindung (§1a) wird `NOT_BOUND` geführt; Evidence zum historischen Image (§1) wird als historisch ausgewiesen.

| Nr. | Datum/Zeit | Eingang oder Entscheidung | Quelle / Ablage, SHA-256 | Kriterium, Ebene | Bewertung / Anmerkung |
|---|---|---|---|---|---|
| J0 | 2026-12-07 | Prüfung der Firmware, Bindung und G-P1-Übersicht (§1, §5); keine externe Evidence | lokaler Build, `SHA256SUMS.txt` | – | Voraussetzungen offen; Flash und Test erst auf Meldung des Owners „bereit“ |
| J1 | 2026-12-07 | Owner meldet „bereit“, bedient selbst und gibt alles frei und bestätigt; Auftrag: nur Entscheidungsgrundlage für die fehlenden C1-Parameter (G-P1 als C1-Teilumfang in PR #224, #35 bleibt für die Produktparametrierung); Prüfstand lesend: FT232 A05B06CL an `/dev/ttyUSB0`, Artefakt-Hashes OK | [R1_C1_GP1_DECISION_BASIS.md](R1_C1_GP1_DECISION_BASIS.md) | – | Werte E1–E4 weiter offen, `G-T`/`G-C1` weiter `NOT_GRANTED`, kein Flash, keine Parametrierung, `C1=NOT_RUN` |
| J2 | 2026-12-07 | Ownerentscheid „PR #224 – Scopeabschluss und Weiterplanung #35“: C1-Funktionsnachweis aus dem PR-Abschluss ausgegliedert, offener Restumfang von #32; Paket, Diagnose, digitale Nachweise und G-P1-Entscheidungsgrundlage bleiben als Vorbereitung erhalten | Owner-Auftragsdatei | – | `C1=NOT_RUN`, `ACTUATOR_RELEASE=NO`, `G-P1`/`G-T`/`G-C1` weiter `NOT_GRANTED`; kein Flash, keine Parametrierung, kein neuer Build |

## 9. Gemeinsame Evidenzzuordnung #32/#33

Gemeinsame Referenz für die offenen Hardwarenachweise von #32 und #33 (PR #229, [Plan Rev. 2](../tasks/issue-32-33-joint-commissioning-evidence-plan.md) §3–§4, §8). Dieser Abschnitt enthält **keine
Kriterientexte**, nur Kennung, Quellverweis und Zuordnung; die normativen Quellen bleiben [R1-Trial-Plan §7–§9](../tasks/r1-sensor-display-and-control-trial-plan.md), [ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md),
[#33-Plan](../tasks/issue-33-bts7960-hbridge-plan.md). Anrechnung ist **kriterienspezifisch**: ein Nachweis, der beide Issues betrifft, wird je Issue gegen dessen Kriterium bewertet; ein stromloser C1-Nachweis
ersetzt keinen bestromten Nachweis. Nichts hier ist `PASS`, angerechnet oder freigegeben; `G-P1`, `G-T`, `G-C1`, `G-P2`, `G-C2` `NOT_GRANTED`, `C1=NOT_RUN`, `C2=BLOCKED`, `ACTUATOR_RELEASE=NO`.
Ebenen: (a) berechnet, (b) digital/Host, (c) real extern.

### 9.1 C1-Kriterien

| ID | Herkunft | Status / tatsächliche Abdeckung | Verbleibende Lücke | owning (Mit-Konsument) |
|---|---|---|---|---|
| K1 | Trial-Plan §6/§8 | (b) SIM-R1-S2, SIM-R1-S3-S5 | (c) tatsächlicher Parameterstand, Parameterprotokoll §5.4 | #32 (#35 bestätigt G-P1-Stand) |
| K2 | Trial-Plan §8 | (b) SIM-218-01; (a) nur `drv=unconfirmed` | (c) nur über K3–K5 | #32 (#33 über `HW-33-05`) |
| K3 | Trial-Plan §8 | (b) SIM-218-01; real nur Einzelkanal `HW-32-04` (`PASS`, nicht wiederholen) | (c) Innenlüfter im Regelablauf | #32 |
| K4 | Trial-Plan §8 | (b) SIM-218-01; real nur Einzelkanal `HW-32-05` (`PASS`, nicht wiederholen) | (c) Außenlüfter im Regelablauf | #32 |
| K5 | Trial-Plan §8/§9 | (b) SIM-218-01; V2-Integrationstests F1/F3 (`test_v2_p1`, `test_v2_p3`; Host/Mock) | (c) Beginn/Ende des Nachlaufs bei Stop; **Abschlusskriterium #32** | #32 (#33: Nachlauf bei Sicherheitsabschaltung, `HW-33-04`) |
| K6 | Trial-Plan §8, **verpflichtend** | (b) SIM-218-02, SIM-R1-S3-S5; #190-Sensorverlust auf Sensorebene | (c) fail-closed bei Sensorverlust im Regelablauf | #32 (#33: „Sensorentfernung“ in `HW-33-04`) |
| K7 | Trial-Plan §7/§8, **verpflichtend** | (b) SIM-R1-S6; FaultCode-Anzeige/Ack digital (SIM-35-05..07) | (c) Trip, Fault `0x0601`, Verhalten nach Trip | #32 (#33: Sicherheitsabschaltung, C2-Vorbedingung (b)) |
| K8 | §3 | **Sicherheitsvoraussetzung** des C1-Vertrags (Leistungspfad stromlos), kein Funktionskriterium; keine Anrechnung als erfüllt | (c) ausschliesslich externe Bestätigung der Fachperson | #32 |

### 9.2 C2-Vorbedingungen und Gates (Trial-Plan §8)

| ID | Status / Abdeckung | Verbleibende Lücke | owning |
|---|---|---|---|
| (a) unabhängige Schutzebene | `NOT_VERIFIED` | Sicherung, Temperatursicherung, Kühlkörper/Lüfter, Stromlosschalten: externe Bestätigung | #33 (#34) |
| (b) Firmware-Cutoff S6 | (b) SIM-R1-S6; Grenzen nicht freigegeben | Grenzen (`G-P2`, #35) | #35 (#33) |
| (c) manuelle Überwachung | offen | konkrete Messstelle/Trennmöglichkeit | #33 |
| (d) Außenlüfter + Adapterinterlock | Teil 1: `HW-32-05` `PASS`; Adapterinterlock Host (SIM-33-01/-02) | Interlock-Nachweis nach Trial-Plan §8 prüfen | #33 (#32) |
| Gates | `G-P1`, `G-T`, `G-C1`, `G-P2`, `G-C2` `NOT_GRANTED` | Ownerfreigaben, je Zielbindung | Owner |

### 9.3 `HW-32-01/-02/-03` (nicht zu verwechseln mit der Wiederholung von `HW-32-04/-05`)

| ID | Tatsächliche Abdeckung | Verbleibende Lücke / Einordnung | owning |
|---|---|---|---|
| `HW-32-01` | SSOT `ActiveHigh` für GPIO16 auf Ownerfreigabe; `HW-32-04` (OUT1, OUT4) und `HW-32-05` (OUT2) beobachten AUS→EIN→AUS; OUT3 `NOT_REQUIRED_R1`; keine Pegelmessung | Zeilenstatus bleibt `NOT_RUN`; materiell für OUT1/OUT2 funktional belegt, formal je Kanal nicht geschlossen; kein Abschlusskriterium nach Trial-Plan §9, bei der Abschlussbewertung #32 mit Status auszuweisen | #32 |
| `HW-32-02` | historisch: Lüfter liefen bei gehaltenem EN-Reset (**FAIL**); Owner akzeptiert für R1 das Restrisiko (`OWNER_ACCEPTED_DEVIATION`, kein PASS, kein Konformitätsnachweis) ([Evidence](ISSUE32_BOOT_DIAGNOSIS_EVIDENCE.md)) | bleibt `NOT_RUN`/historisch FAIL mit akzeptierter Abweichung; kein Abschlusskriterium nach §9; Ausweis bei Abschlussbewertung #32 | #32 |
| `HW-32-03` | Zuordnung Innen-/Außenlüfter: Ownerbeobachtung `HW-32-04/-05`; Summer `NOT_REQUIRED_R1` | Nachlauf bei Abschaltung über K5 (und K6/K7) | #32 |

### 9.4 `HW-33-01` bis `-06`

| ID | Tatsächliche Abdeckung | Offener Nachweis / Zuordnung | owning (Mit-Konsument) |
|---|---|---|---|
| `HW-33-01` | `NOT_RUN`; Funktionsindiz aus `HW-33-06` wird nicht angerechnet; Pegelmessung `NOT_REQUIRED_WAIVED`, Variantenidentifikation und reale Pulldowns damit nicht erledigt | offen; laut Trial-Plan §9 nur indirekt in C2 | #33 |
| `HW-33-02` | `NOT_RUN`; ein Power-On-Boot im `HW-33-06`-Lauf ohne automatische Richtung; ≈ 0 V im hochohmigen Zustand ist kein Abschaltnachweis | offen; **nicht** durch C0–C2 abgedeckt, kein legitim zugeordneter Restumfang | #33 |
| `HW-33-03` | `NOT_RUN`; Teile: Außenlüfter `HW-32-05` `PASS`, Pflichtsensoren auf Sensorebene #190 | Sicherung/Temperatursicherung/Kühlkörper offen = C2-Vorbedingung (a) | #33 |
| `HW-33-04` | `NOT_RUN`; digital Planner-Logik (Host) | bestromt (C2) nötig; C1 stromlos deckt nur Anforderungs-/Lüfterebene (K5/K6) | #33 (#32 für Nachlauf/Sensorverlust) |
| `HW-33-05` | `NOT_RUN`; digital: Komposition #218/#219, FaultCode-Anzeige (#227) | real: C1 für Lüfter-/Kettenebene teilweise, Peltier-Gate nur C2; Zuordnung an die #36-Restmatrix bisher **nicht erfolgt** | #33 |
| `HW-33-06` | `PASS` (nicht wiederholen); keine Ableitung auf Last/Thermik/Abschaltsicherheit | – | #33 |

`REAL_PELTIER_TEST=NOT_RUN`. Keine Umetikettierung elektrischer Fehler-/Boot-Reset-Belege.

### 9.5 Abschlussbewertung je Issue (dokumentierte Kriterien, keine Freigabe, kein Abschluss)

- **#32:** Abschlusskriterium laut Trial-Plan §9: nachgewiesene produktive Lüfterfunktion und Außenlüfter-Nachlauf im integrierten Regelversuch (K3–K5, Ebene (c), an die gültige Zielbindung gebunden); K1/K2 sind Voraussetzung der
  Auswertung, K6/K7 verpflichtend, K8 Sicherheitsvoraussetzung; `HW-32-04/-05` übernommen, `HW-32-01/-02` mit Status auszuweisen (§9.3), Summer `NOT_REQUIRED_R1`. Heute alles `NOT_RUN`, #32 offen.
- **#33:** `HW-33-06` `PASS`; offen bis das reale sichere C2-Mindestpaket belegt oder der Restumfang legitim der #36-Restmatrix zugeordnet ist (§9.4), dazu `HW-33-01..05`, C2-Vorbedingungen (a)–(d), `G-P2`/`G-C2` und **V1 als Vorgänger
  von `G-P2`/C2** (nicht von C1; [Abhängigkeitsplan §4](../tasks/issue-35-dependency-resolution-plan.md)). Heute `C2=BLOCKED`, #33 offen.
- Die abschliessende Liste der offenen Entscheidungen und Nachweise (O-1 bis O-12, mit Zuständigkeit und Quelle) steht im [Plan §9](../tasks/issue-32-33-joint-commissioning-evidence-plan.md).

## 10. Entscheidungsvorlage für die Fachperson (Plan #234, Anlage A)

*Verschoben aus Anlage A des freigegebenen Plans #234 (Plan Rev. 2, Commit `5f0fefeb15861a802fad6934b030bb909e0d840b`, Branch `agent/issue-234-r1-c1c2-decision-package`); dieser Abschnitt ist die einzige gepflegte Fassung. Bei der Übernahme wurden relative Linkpräfixe und zwei Ortsbezüge angepasst (A.0 „Plan #234 §3“, A.2 „Schnitt-3-Plan Anlage A.3“). Nach Rev. 2 wurden A.2/A.3 an den gemeinsamen PR #235 und dessen bedingte Slices I3/I5 angepasst sowie in A.3 die Persistenzpflicht und der historische Konfigurationsstand präzisiert; siehe [Plan Rev. 3 §7](../tasks/issue-234-r1-c1c2-decision-package-plan.md). Die Vorlage ist unbeantwortet; Antworten gelten erst, wenn sie fachlich qualifiziert vorliegen und der Owner sie ausdrücklich übernommen hat.*

**Workshopstand 10.12.2026:** Die Richtungsentscheide beider Workshops und die zur Prüfung vorgeschlagenen Vertragsdeltas stehen in [Plan Rev. 6 §9](../tasks/issue-234-r1-c1c2-decision-package-plan.md#9-rev-6--workshopentscheide-und-vertragsvorschläge-10122026) (zur Prüfung; Rev. 5 war auf `44075ddadc76ffc526dbce64942faf3fe38666bf` als Entscheidungsgrundlage freigegeben). Materielle Vertragsänderungen und Umsetzung sind nicht freigegeben. A.2–A.5 enthalten die **verbleibende** Entscheidungsliste; digitale Befunde stehen in [Befundbericht §12.7](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#127-gezielte-restnachweise-nach-rev-5) und [§12.8](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#128-digitale-restuntersuchungen-nach-workshop-2-plan-rev-6).

**Rolle und Grenzen.** Je offenem Punkt stehen die fehlende Grundlage, die Minimalvariante bzw. der Konflikt und die noch nötige Freigabe. „Minimalvariante“ ist der kleinste Weg zur Ownerrichtung aus Softwaresicht, **keine Sicherheits- oder Eignungsempfehlung**. Die Vorlage enthält keinen Wert, keine Freigabe und keine Geräte- oder Testanleitung. Beurteilung, Zahlen und
Sicherheitsbegründung liefert ausschliesslich die Fachperson; der Owner übernimmt oder lehnt ab. Fehlt eine Antwort, bleibt der Punkt offen. Quellen sind verlinkt, nicht kopiert.

### A.0 Bereits entschieden (nicht erneut vorgelegt)

Siehe Plan #234 §3 (Übernommene Entscheide). Insbesondere gilt: gemeinsame Kampagne ist Ownerpräferenz, **keine Freigabe**; Anrechnung nur kriterienspezifisch; stromloser C1-Nachweis ersetzt keinen bestromten; keine Sicherheitsvoraussetzung entfällt;
Stufenfolge C1 vor C2 gilt unverändert, solange keine qualifiziert beurteilte Vertragsrevision vorliegt.

**Workshop 2 (10.12.2026), nicht erneut vorgelegt:** O-6 = B (Planungsdelta, Code-Lesen, begrenzte Host-Nachweise; keine Umsetzung); Parameterrichtungen laut [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas), darunter O-5 = L3 als angestrebte Richtung; O-7 a: M′ bevorzugter Untersuchungskandidat; O-7 b/c: B, A als Rückfalloption; O-7 d: B (kriterienspezifisch); O-8 = B (keine separate V2-Kampagne); O-9 = A. Keine dieser Richtungen ist eine Vertrags-, Umsetzungs-, Sicherheits- oder Gate-Freigabe.

### A.1 O-1 – Vertragsfrage gemeinsame Kampagne (Gate-Relevanz: Stufenfolge, Anrechenbarkeit)

Basis: O-1, D-5 und die kanonischen Verträge. Die in O-1 genannten Kennungen „Q-1/Q-2“ sind eine **historische Referenzlücke** (im Repository nicht ausgeführt) und werden nicht als neue Fragen rekonstruiert.

| Teilfrage | Bestehender Vertrag / Stand | Zu beurteilen (Fachperson) |
|---|---|---|
| a) Ist eine Revision der **Stufenfolge** (C1 stromlos vor C2 bestromt) für eine gemeinsame Kampagne sicherheitstechnisch vertretbar, und unter welchen Bedingungen? | [Trial-Plan §8](../tasks/r1-sensor-display-and-control-trial-plan.md) (C0→C1→C2, Gates je Stufe), [Abhängigkeitsplan §4](../tasks/issue-35-dependency-resolution-plan.md) (Ü4 vor Ü6); gilt unverändert (D-5) | Ja/Nein mit Bedingungen oder „unverändert lassen“; Auswirkung auf C2-Vorbedingungen (a)–(d) |
| b) **Anrechenbarkeit bestromter Evidenz** aus einer gemeinsamen Kampagne auf #32 und #33 | kriterienspezifisch (D-1); Nachweise K5–K7 und `HW-33-04/-05` je Issue gegen dessen Kriterium ([Gatepaket §9](#9-gemeinsame-evidenzzuordnung-3233)) | ob und welche bestromten Nachweise überhaupt anrechenbar sind; Bedingungen |
| c) Folge für die Gates | `G-P2`/`G-C2` setzen Ü4 (C1) und V1 voraus; keine Gate-Änderung ohne Vertragsrevision | nur Aussage zur Verträglichkeit, kein Gate-Entscheid |

Ohne Revision: Status quo. Ein Antwortentwurf der Fachperson ist keine Vertragsänderung; erst der Owner setzt eine Revision per eigenem Plan um.

### A.2 O-2 bis O-6 – V1 und Freigabe

Ownerrichtung und geltender Vertrag je Parameter: [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas). Der geltende Vertrag bleibt bis zu einer gesonderten qualifizierten Ownerentscheidung unverändert; heute prüft die Software nur strukturelle Beziehungen. V1 ist Vorgänger von `G-P2`/C2, nicht von C1.

| Offener Punkt | Fehlende Grundlage | Minimalvariante bzw. Konflikt | Noch nötige Freigabe |
|---|---|---|---|
| O-2: Polaritäts-Totzeit, Untergrenze (Ziel bestätigt) | begründeter Wert aus Bauteilen, realem Aufbau, ggf. Messung `HW-33-04` (`NOT_RUN`) | eine feste Konstante in der bestehenden Prüfung | Wert durch Fachperson, Übernahme und Umsetzungsfreigabe durch Owner |
| O-2: Schaltfenster, Untergrenze (Ziel bestätigt) | begründeter Wert, ab dem kein faktisch hochfrequentes PWM entsteht | wie oben | wie oben |
| O-2: Schaltfenster, keine feste Obergrenze | Aussage, ob ein grosses Fenster schutzrelevant ist: eine verringerte Anforderung gleicher Richtung wirkt erst im nächsten Fenster; Aus, Luftblockade, Gegenrichtung und Gate wirken früher ([§12.8.2](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1282-optionaler-höchstwert-für-das-schaltfenster)) | Vertragsänderung ohne Code | fachliche Bestätigung, Vertragsfreigabe |
| Neu: optionaler Service-Höchstwert (`0` = keiner) | welcher Fehlerfall verhindert werden soll (Höchstwert und Fenster werden über denselben Serviceweg geschrieben) | K0 ohne Feld oder K1 (kleinstes Feld); **Konflikt:** K1 ist ein neues Persistenzformat, nicht schema-kompatibel ([§12.8.2](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1282-optionaler-höchstwert-für-das-schaltfenster)) | Ownerentscheid K0/K1; bei K1 eigene Planfreigabe |
| O-2: Aussenlüfter-Nachlauf ohne feste Mindestgrenze | Nachweis, dass die Restwärmeabfuhr ohne feste Mindestgrenze gewährleistet ist; strukturell ist heute jeder Wert `> 0` zulässig | **Konflikt** mit dem verbindlichen Schutzzweck; ohne Nachweis bleibt die Mindestgrenze Pflicht und braucht einen Wert | qualifizierte Bestätigung, dann Vertragsfreigabe |
| O-2: Aussenlüfter-Nachlauf ohne feste Maximalgrenze | Bestätigung, dass ein langer Nachlauf nicht schutzrelevant ist | Vertragsänderung ohne Code, kein neuer Parameter | fachliche Bestätigung, Vertragsfreigabe |
| O-3: Mindest-Auszeit ohne feste Grenze | Aussage, ob eine sehr kurze Pause vor dem Wiedereinschalten **in gleicher Richtung** schutzrelevant ist (die Totzeit wirkt nur beim Richtungswechsel) | Vertragsänderung ohne Code; Parameter und Funktion bleiben | fachliche Bestätigung, Vertragsfreigabe |
| O-3: Mindest-Einschaltzeit, feste Grenze nur bei Schutzbedarf | Aussage zu sehr kurzen Impulsen (zulässig ist heute jeder Wert `> 0` bis zur Fensterlänge) | ohne Schutzbedarf Vertragsänderung ohne Code; sonst Richtung und Wert | wie oben |
| O-4: Innenlüfter ohne feste Grenzen (Richtung bestätigt) | Bestätigung gegen die Fehlerstrategie Phase 8B/8C | kein Code | fachliche Bestätigung |
| O-5: Kappe als Regelungsparameter (L3) | ob die konfigurierte Kappe die Forderung „feste Obergrenze“ erfüllt und ob ein Schutzbedarf für eine zusätzliche feste Schranke besteht. Digital: Guthaben immer unter der Mindest-Einschaltzeit, unabhängig von der Kappe ([§12.8.1](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1281-akkumulator-lebenszyklus-schranke-und-kappung)) | kein Code, kein Umbau des Akkumulators | fachliche Aussage zum Schutzbedarf; Ownerfreigabe der Lesart bzw. Vertragsänderung |
| O-6: Umsetzung I3 | die Grundlagen der Zeilen oben, soweit sie das Delta betreffen | Delta laut [Plan §9.5](../tasks/issue-234-r1-c1c2-decision-package-plan.md#95-vorgeschlagenes-umsetzungsdelta-i3i5-nicht-freigegeben) | ausdrückliche I3-Umsetzungsfreigabe (nicht Teil von O-6 = B) |

### A.3 O-7 – W5/M4

Geltend sind die sechs Bereiche aus [`SYSTEM_SAFETY_AND_RECOVERY`](../SYSTEM_SAFETY_AND_RECOVERY.md), Persistenz soweit laufkritisch. Bevorzugter Untersuchungskandidat ist M′; M und F werden nur bei konkret belegter verbleibender Lücke weiterverfolgt. Software-Zuordnung je Bereich und Blockaden: [§12.8.4](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1284-funktionale-zuordnung-der-sechs-überwachungsbereiche); Fakten zu den Reaktionsoptionen: [§12.8.5](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1285-fakten-zu-den-reaktionsoptionen-quellenlesen-esp-idf-v611-esp32). Der Fehlfall „Durchlauf ohne Planner-Tick“ ist nach Codeprüfung nicht regulär erreichbar ([§12.8.3](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1283-durchlauf-ohne-planner-tick-reguläre-erreichbarkeit)). Ein Dauertest ist ein gemeinsamer Nachweis der Betriebsstabilität und ersetzt keine gezielten Fehlerfallnachweise.

| Offener Punkt | Fehlende Grundlage | Minimalvariante bzw. Konflikt | Noch nötige Freigabe |
|---|---|---|---|
| a) Abdeckung | Beurteilung je Bereich, ob M′ mit Probenfrische und Request-Watchdog die relevanten Ausfälle abdeckt; welche Persistenzvorgänge laufkritisch sind | M′. **Konflikt:** die geltende **getrennte** Überwachung ist mit M′ nicht nachgewiesen (Q-C) | fachliche Beurteilung; Vertragsrevision ([Plan §9.2](../tasks/issue-234-r1-c1c2-decision-package-plan.md#92-i5--abdeckung-und-minimaler-prüfpfad)) durch Owner; Zuordnung Q-B; I5-Umsetzungsfreigabe |
| b) Reaktion und Zeit (B, Rückfall A) | zulässige Erkennungs- und Reaktionsdauer (extern); längste legitime Schleifendauer unter Anzeige-, Web- und Serializer-Last (nicht gemessen) | **B** (Neustart durch Panic) führt die vorgeschriebene Reihenfolge nicht aus; **A** (Halt bis zum manuellen Neustart) schaltet Ausgänge nicht ab und ist allein nicht fail-closed. Keine der beiden ist qualifiziert | fachliche Beurteilung der Reaktion; Vertragsvorschlag [Plan §9.3](../tasks/issue-234-r1-c1c2-decision-package-plan.md#93-i5--reaktionsvertrag-als-vorschlag) durch Owner |
| c) Zustand im Reset und Wärmeabfuhr | tatsächlicher Ausgangszustand während Reset bzw. Halt (`HW-33-02` `NOT_RUN`, historischer Lüfter-Reset-FAIL ohne neuen PASS); erforderliche Wärmeabfuhr, wenn der Nachlauf nach einem Neustart nicht fortgesetzt wird | gemeinsam mit V2-4 und O-9 zu prüfen; Wiederfreigabebedingungen bleiben unverändert | qualifizierte Prüfung |
| d) Gate-Zuordnung (kriterienspezifisch) | Vorgängerrolle von W5/M4 für C1, `G-P2` und `G-C2` ist weder belegt noch ausgeschlossen. Aus den Quellen belegbar sind nur: V1 → `G-P2`/C2 (nicht C1); eine Reset-Reaktion ist ohne `HW-33-02` nicht beurteilbar; die Eignung von M′ braucht Effektivkonfiguration (I8) und Zeitbudget; jede Codeänderung erzeugt ein neues Image mit eigener Bindung (`G-T`) | keine pauschale neue Vorgängerkante, keine pauschale Verschiebung von W5/M4 | Fachperson begründet je Kriterium und Prüfbedingung, Owner entscheidet |

Konkretes I5-Delta erst nach den erforderlichen fachlichen Entscheidungen und ausdrücklicher Ownerfreigabe. Keine Gerätemassnahme oder Konfiguration durch diese Vorlage.

### A.4 O-8 – V2-Restnachweise

Keine separate V2-Kampagne (O-8 = B). Erbrachte digitale Nachweise werden mit ihren Aussagegrenzen (Host, Mocks, keine reale Zeit oder Hardware) angerechnet; jedes Kriterium bleibt eigenständig ([Kriterienliste](../tasks/issue-32-33-joint-commissioning-evidence-plan.md)). Die Gate-Relevanz je Restkriterium ist nicht pauschal entschieden.

| Kriterium | Angerechneter Stand | Fehlende Grundlage; geführt mit | Noch nötige Freigabe |
|---|---|---|---|
| V2-1 bis V2-3 | digital in der Kette belegt ([§10.1](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#101-v2-digital-in-der-kette-i1)) | keine weitere digitale Arbeit | Gate-Relevanz je Kriterium |
| V2-4 | Host-Neuaufbau nach Trip fail-closed | reales Boot-/Resetverhalten (`NOT_RUN`); mit A.3 b/c und A.5 | qualifizierte Prüfung |
| V2-5 | R-a strukturell erreichbar; R-b im Produktpfad kein Weg gefunden, nicht testbelegt; R-c getestet | keine konkrete verbleibende digitale Lücke; reale Latenz unter V2-7 | Gate-Relevanz |
| V2-6 | offen | Effektivkonfiguration des finalen Stands, unverändert in I8 | – |
| V2-7 | offen | reale R-a-Latenz; mit der Schleifendauer aus A.3 b | Eignung durch Fachperson |
| V2-8 | Beobachtung: kein produktiver Reset-Aufrufer | durch O-9 = A ohne neuen Pfad; Eignung mit A.5 | wie A.5 |
| V2-9 | offen | Sensorzyklus und Erkennungsdauer (DV3); mit dem Zeitbudget aus A.3 b | Fachperson; Owner übernimmt begründete Werte |
| V2-10 | offen | Innenlüfter-Fehlerstrategie, Eignung der Reaktionen, reale Brückenwirkung, Überwachung; mit A.2 O-4 und A.3 | qualifizierte Fachperson |

Eine V2-Konformität insgesamt ist nicht belegt.

### A.5 O-9 – B4 produktiver Rücksetzpfad

O-9 = A bestätigt (`DECIDED_NO_NEW_PATH`): kein neuer Resetpfad, keine UI, API, Persistenz oder Recovery-Mechanik; interner Resetpfad und Bootverhalten unverändert. I7 bleibt `QUALIFICATION_OPEN`.

| Offener Punkt | Fehlende Grundlage | Minimalvariante bzw. Konflikt | Noch nötige Freigabe |
|---|---|---|---|
| Eignung des bestehenden Rücksetzwegs | begründet für C1, C2 und Betrieb samt Auslösern und Vorbedingungen; reales Boot-/Resetverhalten (V2-4) | kein Code | fachliche Bestätigung |
| Q-A: „Ein Neustart ist kein Fehlerreset“ | Der Satz steht neben einem flüchtigen RAM-Latch, der beim Neustart verloren geht | Klarstellungssatz ohne neue Funktion ([Plan §9.4](../tasks/issue-234-r1-c1c2-decision-package-plan.md#94-abhängigkeiten-v2-i7-und-q-a)) | fachliche Prüfung, Ownerfreigabe der Änderung in `SAFETY_AND_FAULTS` |

### A.6 Getrennt auszuweisen: offene Nachweise aus #230

**Einordnung (Owner):** #230 ist eine **eigenständige offene Upgradequalifikation**; sie wird organisatorisch gemeinsam mit der C1/C2-Qualifikationskampagne geführt. Die eigenständigen Upgrade-Nachweise und die bestehenden Sicherheits- und Freigabebedingungen bleiben unverändert. Die gemeinsame Einordnung nimmt **keine Anrechenbarkeit, keine Zielbindung und keine Erfüllung der bestehenden Upgradegates** vorweg.

| Nr. | Gegenstand | Stand |
|---|---|---|
| Q-230-1 | Hardware-Smoke beider Profile (Bugfix-Gate 5 des [Upgradevertrags](../ESP_IDF_UPGRADE_CONTRACT.md)) | `NOT_RUN`; PR #231 ohne ihn gemergt: **ausgewiesene Abweichung vom Upgradevertrag**; kein Erlass dokumentiert |
| F-U1, F-U2 | Wi-Fi-/Roaming-/Bootloader-Eignung am realen Aufbau; Bootloader-Kompatibilität beim App-only-Flash | offen, Fachperson/Owner |
| F-U3 | Anmeldung/Credential-Prüfung am realen ESP32 (Hardwarepfade, die der Linux-Hosttest nicht abdeckt) | offen, Fachperson |
| NVS | vollständige externe NVS-Qualifikation | offen |

**Abgrenzung (offen, vertragsgebunden):** Diese Punkte sind weder bestanden noch erlassen und werden hier nicht zur Beurteilung für C1/C2 angefordert. Ob und wie sie sich auf die Bindung eines Zielimages auswirken, folgt aus dem Upgradevertrag und der künftigen Zielbindung durch den Owner (D-2, O-10); sie wird hier weder bejaht noch ausgeschlossen. Bis dahin gilt: kein Nachweis aus #230 wird für C1/C2 angerechnet, und kein C1/C2-Nachweis erfüllt ein Upgradegate.

### A.7 Rückmeldeformat

Je Nummer: Antwort, Begründung, Annahmen, beurteilende Person (qualifizierte erwachsene Fachperson), Datum, ob eine Vertragsrevision oder ein Softwaredelta nötig wäre. Nichts davon wird vom Agenten ergänzt oder als Entscheid
gewertet, bevor der Owner es ausdrücklich übernimmt.
