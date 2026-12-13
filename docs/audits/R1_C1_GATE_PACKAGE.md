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

**Zuordnung des Softwarestands nach PR #235 (Stand 2026-12-12, keine Bindung).** `main` `5202de563f9a88d12992eb447e4ad18f43d2d39c` (Merge von PR #235) hat denselben Git-Baum (`3a3795a27ebc900d4488223e348b480df1d45cfc`) wie der PR-HEAD `7ed73ce`; seit dem Quellstand der I8-Builds (`6d12ad2`) änderte sich ausserhalb von `docs/` nichts. Die Builder-Nachweise in [ISSUE234_R1_SOFTWARE_TARGET_STATE_EVIDENCE](ISSUE234_R1_SOFTWARE_TARGET_STATE_EVIDENCE.md) (beide ESP-IDF-v6.1.1-Profile, D-1-Bindung, Ressourcenvergleich) gelten daher unverändert für den gemergten Stand. Sie sind **keine** Zielbindung dieses Abschnitts: Es wurde kein Trial-Image (`build_r1_control_trial.py`) gebaut, die Binärdateien sind nicht archiviert (nur Hashes), und die Hashes sind wegen der eingebetteten Bauzeit nicht reproduzierbar. Ein konkreter Bedarf für einen Offline-Build ist derzeit nicht festgestellt: Der G-P1-/Zielstand ist noch nicht festgelegt, ein Zielimage ist nicht gewählt und `UNBOUND` bleibt. Daraus folgt keine Pflicht, produktive I3/I5 oder die endgültige #35-Parametrierung vor C1 abzuschliessen: Nach [Plan #35 §4](../tasks/issue-35-dependency-resolution-plan.md) setzt Ü3/Ü4 nicht Ü5 voraus, V1 ist Vorgänger von Ü6/G-P2; die Gate-Rolle der übrigen offenen Kriterien bleibt gemäss A.3, A.4 und A.5 offen. Es wird keine neue Vorgängerkante und keine Freigabe abgeleitet.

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

**Stand 11.12.2026:** [Plan Rev. 6, konsolidiert (§9)](../tasks/issue-234-r1-c1c2-decision-package-plan.md#9-rev-6--workshopentscheide-und-vertragsvorschläge-10122026) führt alle Richtungsentscheide. Der unabhängige Delta-Review der Rev. 6 (`2c589ff563293db622b3b2a1285c46e4959c426e`) ergab `PASS` als Entscheidungsgrundlage. Der Owner hat die konsolidierte Fassung auf `4170096ee38c13a6aabd2232be1250c22b98696e` als Entscheidungsgrundlage freigegeben; die Planungsphase ist abgeschlossen. Beides ist keine Vertrags- oder Umsetzungsfreigabe. Entschiedenes steht in A.0; A.2–A.5 enthalten nur noch fehlende Eingaben und Freigaben. Digitale Befunde: [Befundbericht §12.7](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#127-gezielte-restnachweise-nach-rev-5) und [§12.8](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#128-digitale-restuntersuchungen-nach-workshop-2-plan-rev-6).

**Rolle und Grenzen.** Je offener Frage stehen der vorhandene Beleg, die fehlende fachliche Aussage, die Auswirkung auf den geltenden Vertrag und die noch nötige Ownerfreigabe. Die Vorlage enthält **keinen Wert, keine Empfehlung, keine Freigabe und keine Geräte- oder Testanleitung**. Beurteilung, Zahlen und
Sicherheitsbegründung liefert ausschliesslich die qualifizierte erwachsene Fachperson; der Owner übernimmt oder lehnt ab. Eine fehlende fachliche Aussage wird weder durch einen Ownerentscheid noch durch einen Herstellerdefault ersetzt; ohne Antwort bleibt der Punkt offen.

### A.0 Bereits entschieden (nicht erneut vorgelegt)

Siehe Plan #234 §3 (Übernommene Entscheide). Insbesondere gilt: gemeinsame Kampagne ist Ownerpräferenz, **keine Freigabe**; Anrechnung nur kriterienspezifisch; stromloser C1-Nachweis ersetzt keinen bestromten; keine Sicherheitsvoraussetzung entfällt;
Stufenfolge C1 vor C2 gilt unverändert, solange keine qualifiziert beurteilte Vertragsrevision vorliegt.

**Owner (10.12.2026), entschieden und nicht erneut vorgelegt:**

| Entscheid | Inhalt | Grenze der Wirkung |
|---|---|---|
| Richtungen je Parameter | [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas), darunter O-5 = L3 und Innenlüfter ohne feste Grenzen bei unveränderter Parameterarchitektur | Ziele; geltende Pflichten bestehen bis zu Bestätigung und Vertragsfreigabe |
| K0 | kein separater optionaler Schaltfenster-Höchstwert; der bestehende Serviceparameter bleibt; K1/K2 nicht weiterverfolgt | kein Feld, kein Schemawechsel; die Pflicht zur festen Obergrenze ist davon getrennt (A.2) |
| Schutzparameter-Vorgehen A | offene Schutzparameterfragen gebündelt, mit minimal nötigem Qualifikationsaufwand | A.2 |
| O-6 = B | Planung, Code-Lesen, begrenzte Host-Nachweise | keine Umsetzung |
| O-7 a–d | M′ bevorzugter Untersuchungskandidat; Reaktion B, A als Rückfalloption; Gate-Zuordnung je Kriterium | M′, B und A sind nicht qualifiziert |
| O-8 = B | keine separate V2-Kampagne | Kriterien bleiben eigenständig |
| O-9 = A | kein neuer Resetpfad (`DECIDED_NO_NEW_PATH`) | Eignung `QUALIFICATION_OPEN` |
| Q-A | begriffliche Klarstellung, nachgeführt in [`SAFETY_AND_FAULTS` „Grundsaetze“](../SAFETY_AND_FAULTS.md#grundsaetze) | Resetverhalten und Freigabebedingungen unverändert; reale Eignung offen |
| Q-B | #35 ist zuständig für die verbleibende Watchdog-Integration; die Anforderung stammt aus #24 | kein neues Issue, keine Wiedereröffnung von #24 deswegen |
| Q-C = A | Vertragsziel: funktionale Abdeckung aller sechs Bereiche statt vorgeschriebener Anzahl getrennter Mechanismen ([Plan §9.2](../tasks/issue-234-r1-c1c2-decision-package-plan.md#92-i5--abdeckung-und-minimaler-prüfpfad)) | gemeinsame Ausfallabhängigkeiten und sichere Reaktion bleiben nachzuweisen; Wortlaut gilt bis zur fachlichen Bestätigung und Vertragsfreigabe; kein Eignungsnachweis für M′ |

### A.1 O-1 – Vertragsfrage gemeinsame Kampagne (Gate-Relevanz: Stufenfolge, Anrechenbarkeit)

Basis: O-1, D-5 und die kanonischen Verträge. Die in O-1 genannten Kennungen „Q-1/Q-2“ sind eine **historische Referenzlücke** (im Repository nicht ausgeführt) und werden nicht als neue Fragen rekonstruiert.

| Teilfrage | Bestehender Vertrag / Stand | Zu beurteilen (Fachperson) |
|---|---|---|
| a) Ist eine Revision der **Stufenfolge** (C1 stromlos vor C2 bestromt) für eine gemeinsame Kampagne sicherheitstechnisch vertretbar, und unter welchen Bedingungen? | [Trial-Plan §8](../tasks/r1-sensor-display-and-control-trial-plan.md) (C0→C1→C2, Gates je Stufe), [Abhängigkeitsplan §4](../tasks/issue-35-dependency-resolution-plan.md) (Ü4 vor Ü6); gilt unverändert (D-5) | Ja/Nein mit Bedingungen oder „unverändert lassen“; Auswirkung auf C2-Vorbedingungen (a)–(d) |
| b) **Anrechenbarkeit bestromter Evidenz** aus einer gemeinsamen Kampagne auf #32 und #33 | kriterienspezifisch (D-1); Nachweise K5–K7 und `HW-33-04/-05` je Issue gegen dessen Kriterium ([Gatepaket §9](#9-gemeinsame-evidenzzuordnung-3233)) | ob und welche bestromten Nachweise überhaupt anrechenbar sind; Bedingungen |
| c) Folge für die Gates | `G-P2`/`G-C2` setzen Ü4 (C1) und V1 voraus; keine Gate-Änderung ohne Vertragsrevision | nur Aussage zur Verträglichkeit, kein Gate-Entscheid |

Ohne Revision: Status quo. Ein Antwortentwurf der Fachperson ist keine Vertragsänderung; erst der Owner setzt eine Revision per eigenem Plan um.

### A.2 Schutzparameter – ein Paket (O-2 bis O-5)

**Gate-Bezug des Pakets:** V1 ist Vorgänger von `G-P2`/C2, nicht von C1 ([Abhängigkeitsplan §4](../tasks/issue-35-dependency-resolution-plan.md), Ü6 setzt Ü5 voraus). Ü6 verlangt einen begründeten konservativen Rahmen aus Datenblättern und Aufbau, keinen Endwert; die bestromte Messung `HW-33-04` liegt danach. Ownerziel und geltende Pflicht je Parameter: [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas); digitale Nachweise je Feld: [Schnitt-3-Plan, Anlage A.1](../tasks/issue-35-schnitt3-v1-enforcement-plan.md).

**Owner-Vorgaben vom 11.12.2026:** Die folgenden Zahlen sind protokollierte Wunschwerte, keine qualifizierten Betriebs- oder Schutzwerte. Vertragsstellen und Modellbefunde siehe [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas). `0` bei einer zusätzlichen Firmware-Grenze bedeutet keine zusätzliche Untergrenze, **nicht** einen gültigen Null-Servicewert.

| Parameter | Gewünschte zusätzliche Firmware-Grenze / Richtung | Gewünschter Service-Startwert |
|---|---|---|
| Polaritäts-Totzeit | Untergrenze 50 ms | 500 ms |
| Mindest-Einschaltzeit | keine zusätzliche Untergrenze (Owner: 0 ms) | 2'000 ms |
| Mindest-Auszeit | keine zusätzliche Untergrenze | 2'000 ms |
| Schaltfenster | keine zusätzliche Untergrenze (Owner: 0 ms); K0 unverändert | 10'000 ms |
| Akkumulator | keine zusätzliche feste Schutzkappe angestrebt; konfigurierte Begrenzung bleibt | Kappen-Delta 1'000 ms |
| Gegenrichtungsschwelle / -Bestätigungsdauer | bestehende Strukturvalidierung | 50 % / 10'000 ms |
| Aussenlüfter-Nachlauf | nur Serviceparameter gewünscht; Wärmeabfuhr bleibt Schutzziel | 15'000 ms |
| Innenlüfter | drei Normalbetriebsmodi; Fehler-/Schutzreaktionen vorrangig | Immer EIN; Auto-Nachlauf-Entwurfsstandard 0 ms |
| Request-Watchdog | Ableitung und Nachweis offen | 20'000 ms (Owner-Vorschlag); 5'000 ms war allein ein Software-Testkandidat |

**Weitere Owneranforderungen 12.12.2026:** 80 °C Schrankluft und 95 °C Kühlkörper sind absolute Maximalanforderungen, keine qualifizierten Schutzwerte. Eingriffs- und Notgrenzen, Trend sowie Zeitbudgets sind weiterhin durch Messung und Fachperson zu begründen; die bestehende Trial-Luftbegrenzung bleibt unverändert. Die Wertrunde ist abgeschlossen.

**Materielle Deltas und fachliche Prüfung:** Das fehlende Fenster-Schutzminimum ist ein neues Vertragsdelta gegenüber Rev. 6; die geltende Pflicht gegen hochfrequentes PWM, positive Strukturvalidierung und die übrigen Grenzpflichten bleiben bestehen. `Immer AUS` widerspricht dem geforderten Innenlüfter-Dauerbetrieb während temperaturgeregelter Phasen; `Immer EIN` im Standby widerspricht dem dortigen normalen AUS. Eignung für Luftzirkulation, Sensorik, Thermalschutz, Fault und Recovery und der Vorrang von Schutzreaktionen sind zu qualifizieren. Kappen-Delta ändert die Darstellung/Bediensemantik; die konfigurierte Kappe wird weder entfernt noch ohne Fachprüfung aufgeweitet. Vorliegende synthetische Modelltests ersetzen keine Schutz- oder Hardwareprüfung. Die Wertrunde ist abgeschlossen; Watchdog-Ableitung und physische Eignung dieses Schutzparameterpakets bleiben offen. Planfreigabe Rev. 6 ist keine Freigabe dieser Vertrags- oder Implementierungsdeltas.

**Vorbereitungsstand (Ownerauftrag nach `53efe9c`):** Reine Kappen-Umrechnung/-Vorschau mit Overflow- und Aufweitungsanzeige und ein isolierter typisierter Innenlüfterentwurf sind softwareseitig vorbereitet; sie ändern weder Service-Commit noch Schema, Planner, Boot, Snapshot oder Aktor. Der existierende Initialisierungs-/Reset-Producer bleibt bei absent; bestehende Werte bleiben bestehen. Auto-Nachlauf-Entwurfsstandard ist seit dem Ownerentscheid 0 ms; Schutzqualifikation, Vertragsfreigaben und I3/I5-Umsetzung sind weiterhin offen. Details und gezielte Hostnachweise: [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas).

**Historischer Integrationsstand nach Ownerauftrag (PR #235):** Die bestehende `ServiceConfiguration` stellt die absolute Kappe lesend als Delta dar. Im Native-Pfad wurden Service-Preview, Codec und Graph Store mit unveränderten bzw. ungültigen Kandidaten und Abbruch geprüft; der komplette Owner-Wunschsatz einschliesslich Auto `0 ms` ist nur eine nicht installierte Testfixture. Die bestehende Auto-Dauer wurde testweise zwischen Preview und Entwurf übertragen; ein neuer Lüftermodus ist nicht im Service-Schema integriert und nicht wirksam. Ein Schema-/Lifecycle- und Schutzvertragsentscheid sowie Integration bleiben offen. Keine erneute Wertrunde; siehe [Plan §9.1](../tasks/issue-234-r1-c1c2-decision-package-plan.md#91-i3--prüfung-und-vorgeschlagene-vertragsdeltas).

**Konfigurationsintegration PR #242:** Service-Schema 4 ergänzt einen optionalen, ausdrücklich validierten Innenlüftermodus. Legacy 1–3 bleibt ohne erfundenen Modus; die bestehende Planner-Nachlaufdauer bleibt die einzige gespeicherte Dauer. Run-Schema 7 bindet den Modus beim Fresh Start zusammen mit dem bisherigen Planner-Snapshot; Recovery übernimmt den gespeicherten Stand. Der Modus steuert keinen Lüfter an. Der bestehende Initialisierungs-/Resetproducer verwendet für synthetische Sätze eine ausschliesslich im Native-Build vorhandene Testinjektion; der Gerätepfad bleibt absent. Kein Werkssatz, keine fachliche Schutzfreigabe und keine materielle I3-/I5-Freigabe folgen daraus. Die Kappenbearbeitung bleibt ein nicht bestätigter Native-Preview, kein neuer produktiver Service- oder UI-Eingabepfad. Die fachlich freigegebenen Lüftermodi, der qualifizierte Werkssatz im Geräteproducer und deren wirksame Integration bleiben offen. Ältere Firmware kennt die neuen Service-/Run-Schemata nicht; ein Rückweg muss deren fail-closed Verhalten und die bestehenden Recoverybedingungen beachten.

**Gemeinsame Unterlagen:**

- **Vorhanden:** [BTS7960-Datenblatt](../../references/datasheets/bts7960-infineon.pdf): der Treiberbaustein erzeugt selbst eine Totzeit zwischen seinen beiden MOSFETs, an die Flankensteilheit angepasst (§4.4.2), Schaltverzögerungen im µs-Bereich, PWM-fähig bis 25 kHz. Das betrifft den Querstrom in der Brücke, **nicht** die Beanspruchung des Peltier-Elements beim Richtungswechsel oder Takten; 25 kHz ist eine Fähigkeit der Brücke und keine Fenstergrenze. Die Brückensoftware erzwingt nur die Reihenfolge, die Zeitsperre liegt im Planner ([#33-Plan](../tasks/issue-33-bts7960-hbridge-plan.md)). Ob das verbaute Modul diesem Datenblatt entspricht, ist nicht identifiziert (`HW-33-01` `NOT_RUN`).
- **Fehlt:** Herstellerunterlagen zu Peltier-Element, Kühlkörper und Lüftern. [`HARDWARE.md`](../HARDWARE.md) nennt nur „etwa 12 V / 60 W, ungefähr 5 A“ ohne Typbezeichnung. Diese Unterlagen sind die naheliegende gemeinsame Eingabe für alle Zeilen unten; ob sie genügen, beurteilt die Fachperson.

| Offene Frage | Vorhandener Beleg | Fehlende fachliche Aussage | Auswirkung auf den geltenden Vertrag | Noch nötige Ownerfreigabe |
|---|---|---|---|---|
| Polaritäts-Totzeit: Wert der Untergrenze (Ziel bestätigt) | strukturell nur `> 0`; Planner hält die Sperre ein (Host); `HW-33-04` `NOT_RUN` | begründeter Mindestwert für den Richtungswechsel am Peltier | Pflicht gilt, ist heute nicht durchgesetzt | Übernahme des Werts |
| Schaltfenster: Untergrenze (Owner wünscht keine zusätzliche; neues Delta) | strukturell `> 0` und `≥` Mindest-Ein; Vertrag untersagt faktisch hochfrequentes PWM | Schutzwirkung des Wegfalls prüfen; andernfalls begründeter Mindestwert | Pflicht gilt unverändert | ausdrücklicher Vertragsentscheid bzw. Übernahme eines qualifizierten Werts |
| Schaltfenster: braucht es eine feste Obergrenze? (Ziel: nein) | eine verringerte Anforderung gleicher Richtung wirkt erst im nächsten Fenster; Aus, Luftblockade, Gegenrichtung und Gate wirken früher ([§12.8.2](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1282-optionaler-höchstwert-für-das-schaltfenster)) | ob ein langes Fenster einen eigenständigen Schutzzweck berührt | Pflicht gilt fort | Vertragsänderung bei bestätigtem Nichtbedarf, sonst Übernahme eines Werts |
| Mindest-Einschaltzeit: braucht es eine feste Grenze? (Ziel: nur bei Schutzbedarf) | zulässig jeder Wert `> 0` bis zur Fensterlänge; Planner unterschreitet den Wert nicht (Host) | ob sehr kurze Impulse schutzrelevant sind; falls ja Richtung und Wert | Pflicht „innerhalb firmwarefester Grenzen“ gilt fort | wie oben |
| Mindest-Auszeit: braucht es eine feste Untergrenze? (Ziel: nein) | die Totzeit wirkt nur beim Richtungswechsel; in gleicher Richtung sperrt allein dieser Wert (strukturell `> 0`) | ob eine sehr kurze Pause vor dem Wiedereinschalten schutzrelevant ist | firmwarefeste Untergrenze gilt fort | wie oben |
| Aussenlüfter-Nachlauf: braucht es ein festes Minimum? (Ziel: nein) | strukturell `> 0`; Nachlauf nach jedem Abschalten (Host); `HW-32-05` `PASS` belegt nur AUS→EIN→AUS, der reale Nachlauf ist offen (K5) | ob die Restwärmeabfuhr ohne festes Minimum gewährleistet ist | **Restwärmeabfuhr bleibt verbindliches Schutzziel**; Mindestgrenze gilt fort | wie oben |
| Aussenlüfter-Nachlauf: braucht es ein festes Maximum? (Ziel: nein) | strukturell keine Obergrenze | ob ein langer Nachlauf einen eigenständigen Schutzzweck berührt | Maximalgrenze gilt fort | wie oben |
| Akkumulator-Kappe (L3): braucht es zusätzlich eine feste Grenze? (Ziel: nur bei Schutzbedarf) | Guthaben nach Herleitung immer unter der Mindest-Einschaltzeit; die Kappe wirkt nur auf den Rest ([§12.8.1](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1281-akkumulator-lebenszyklus-schranke-und-kappung)) | ob ein Schutzbedarf für eine zusätzliche feste Grenze besteht | „feste Obergrenze“ gilt; Lesart L3 nicht freigegeben. Vorgängerrolle für `G-P2` nicht belegt (im [Schnitt-3-Plan](../tasks/issue-35-schnitt3-v1-enforcement-plan.md) abgegrenzter Befund) | Freigabe der Lesart, sonst Übernahme eines Werts |

Nach den Antworten braucht ein an die neuen Wünsche angepasstes I3-Delta eine ausdrückliche Umsetzungsfreigabe; [Plan §9.5](../tasks/issue-234-r1-c1c2-decision-package-plan.md#95-vorgeschlagenes-umsetzungsdelta-i3i5-nicht-freigegeben) dokumentiert den früheren Stand. Die Fehlerstrategie des Innenlüfters steht getrennt unter V2-10 (A.4).

### A.3 O-7 – W5/M4

M′ ist bevorzugter Untersuchungskandidat, keine qualifizierte Lösung. Weder die Wiederherstellung B noch die Rückfalloption A ist qualifiziert; ein blosser Halt ist keine nachgewiesene sichere Fehlerreaktion. Ein Dauertest belegt Betriebsstabilität und ersetzt keine Fehlerfallnachweise.

| Offene Frage | Vorhandener Beleg | Fehlende fachliche Aussage | Auswirkung auf den geltenden Vertrag | Noch nötige Ownerfreigabe |
|---|---|---|---|---|
| a) Abdeckung der sechs Bereiche | Zuordnung [§12.8.4](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1284-funktionale-zuordnung-der-sechs-überwachungsbereiche); eingefrorener Probenzeitstempel (Host, [§12.7](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#127-gezielte-restnachweise-nach-rev-5)); kein regulärer Pfad ohne Planner-Tick ([§12.8.3](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1283-durchlauf-ohne-planner-tick-reguläre-erreichbarkeit)) | Eignung je Bereich einschliesslich gemeinsamer Ausfallabhängigkeiten (Hauptschleife, Serializer); ob die Restunterschiede zu M (Hänger der Sampler-Task, während noch Proben erscheinen) und F (Zuordnung bzw. ausgelassener Schritt) funktional relevant sind | „getrennt überwacht“ gilt fort und ist mit M′ nicht nachgewiesen; Ziel nach Q-C = A angenommen | Vertragsfreigabe nach fachlicher Bestätigung; I5-Umsetzungsfreigabe |
| a) laufkritische Persistenz | im Lauf nur befehls- und übergangsgetriebene Schreibvorgänge unter dem Serializer; gemeldeter Fehler sperrt; hängender Schreibvorgang nur indirekt über die Hauptschleife erkennbar | welche Vorgänge laufkritisch sind und ob die indirekte Erkennung genügt | „soweit für den Lauf kritisch“ ist nicht näher bestimmt | Übernahme der Einordnung |
| b) Reaktion und Zeit | Neustart durch Panic führt die vorgeschriebene Reihenfolge nicht aus; Halt schaltet Ausgänge nicht ab ([§12.8.5](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#1285-fakten-zu-den-reaktionsoptionen-quellenlesen-esp-idf-v611-esp32)); TWDT-Warnung ist keine Reaktion; Schleifendauer nicht gemessen | erforderliche Reaktion je Fehlerfall, zulässige Erkennungs- und Reaktionsdauer, Verträglichkeit mit langsamer Anzeige und Web | „Erste Reaktion“ gilt unverändert; [Vorschlag §9.3](../tasks/issue-234-r1-c1c2-decision-package-plan.md#93-i5--reaktionsvertrag-als-vorschlag) nicht freigegeben | Vertragsfreigabe, falls abgewichen werden soll |
| c) Zustand bei Reset, Boot und Halt; Wärmeabfuhr (mit V2-4 und A.5) | `HW-33-02` `NOT_RUN`; `HW-32-02` historisch FAIL mit akzeptierter Abweichung; offener Lüfternachlauf wird nach Neustart nicht fortgesetzt; Neuaufbau startet im Host fail-closed | realer Ausgangszustand und ob die Wärmeabfuhr dabei genügt | keine Änderung; Voraussetzung jeder Eignungsaussage zu b) und A.5 | keine; externer Nachweis |

**d) Gate-Zuordnung:** Für a) bis c) ist eine Vorgängerrolle für C1, `G-P2` oder `G-C2` weder belegt noch ausgeschlossen: **offen**. `HW-33-02` (Grundlage für c) ist laut [§9.4](#94-hw-33-01-bis--06) durch C0–C2 **nicht** abgedeckt und keinem Restumfang zugeordnet. Keine neue Vorgängerkante und keine pauschale Verschiebung; die Fachperson begründet je Kriterium, der Owner entscheidet.

### A.4 O-8 – V2-Restnachweise

Digital erledigt und mit Aussagegrenzen (Host, Mocks) angerechnet: V2-1 bis V2-3 ([§10.1](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#101-v2-digital-in-der-kette-i1)) und V2-5 (R-a strukturell erreichbar, reale Latenz unter V2-7; R-b kein Produktpfad gefunden, nicht testbelegt; R-c getestet). V2-6 ist Teil von I8 (Plan Rev. 7: im reduzierten PR-Umfang erhebt I8 die Effektivkonfiguration nur als Beobachtung; V2-6 bleibt offen). V2-8 ist mit O-9 = A ohne neuen Pfad entschieden (Eignung A.5). Offen sind nur ([Kriterienliste](../tasks/issue-32-33-joint-commissioning-evidence-plan.md)):

| Kriterium | Vorhandener Beleg | Fehlende fachliche Aussage | Vertrag und Freigabe | Gate-Bezug |
|---|---|---|---|---|
| V2-4: Boot/Reset nach Trip | Neuaufbau fail-closed (Host, SIM-35-06) | reales Verhalten, beantwortet mit A.3 c | keine Änderung; keine Freigabe nötig | offen; ein Bezug zu K7 („Verhalten nach Trip“) ist möglich, eine Anrechnung nicht belegt |
| V2-7: reale R-a-Latenz | strukturell erreichbar, Mechanismustest | Grösse der Latenz und Einfluss langsamer Schleifenarbeit, mit A.3 b | keine Änderung | Messung gehört zur Endrevision (Ü8); `G-P1`/`G-P2` setzen keine Messung voraus ([ACTUATOR_TIMING](../ACTUATOR_TIMING.md)) |
| V2-9: Erkennungsdauer (DV3) | Ableitungsregel ohne Zahl | zulässige Erkennungsdauer und Rolle des Sensorzyklus, mit A.3 b | Ableitungsnachweis bleibt verlangt; Owner übernimmt begründete Werte | bei `G-P1`/`G-P2` als offene Voraussetzung auszuweisen; Endwert Ü8 |
| V2-10: Innenlüfter-Fehlerstrategie, Eignung der Reaktionen, reale Brückenwirkung | Innenlüfter bleibt bei geschlossenem Gate an (Host, kein Vertragssatz); Peltier AUS nur am Mock belegt | Verhalten des Innenlüfters je Fehlerursache; reale Wirkung; Überwachung unter A.3 | Phase 8B/8C offen; Übernahme der Strategie durch Owner | offen; bestromte Wirkung erst mit C2 beobachtbar (`HW-33-04`) |

Eine V2-Konformität insgesamt ist nicht belegt.

### A.5 O-9 – B4 produktiver Rücksetzpfad

Entschieden: O-9 = A (`DECIDED_NO_NEW_PATH`), keine zusätzliche Resetfunktion, UI, API oder Persistenz; Q-A ist nachgeführt.

| Offene Frage | Vorhandener Beleg | Fehlende fachliche Aussage | Auswirkung auf den geltenden Vertrag | Noch nötige Ownerfreigabe |
|---|---|---|---|---|
| Eignung des vorhandenen Rücksetzverhaltens (`QUALIFICATION_OPEN`) | [§11](ISSUE35_SCHNITT2_BEFUNDBERICHT.md#11-b4-entscheidungsgrundlage-zum-produktiven-rücksetzpfad-i6-beobachtungen-nichts-ausgeführt); Latch- und Neuaufbau-Tests ([Plan §8.2](../tasks/issue-234-r1-c1c2-decision-package-plan.md#82-i7--b4-nichtbedarf-eines-neuen-produktiven-rücksetzpfads-o-9--a)) | ob der Neustart als einziger Rücksetzweg für C1, C2 und Betrieb genügt, mit Auslösern und Vorbedingungen; reale Nachweise gemeinsam mit A.3 c (V2-4). Gate-Rolle offen | keine; Verhalten bleibt | Übernahme der fachlichen Beurteilung |

### A.6 Getrennt auszuweisen: offene Nachweise aus #230

**Einordnung (Owner):** #230 ist eine **eigenständige offene Upgradequalifikation**; sie wird organisatorisch gemeinsam mit der C1/C2-Qualifikationskampagne geführt. Die eigenständigen Upgrade-Nachweise und die bestehenden Sicherheits- und Freigabebedingungen bleiben unverändert. Die gemeinsame Einordnung nimmt **keine Anrechenbarkeit, keine Zielbindung und keine Erfüllung der bestehenden Upgradegates** vorweg.

| Nr. | Gegenstand | Stand |
|---|---|---|
| Q-230-1 | Hardware-Smoke beider Profile (Bugfix-Gate 5 des [Upgradevertrags](../ESP_IDF_UPGRADE_CONTRACT.md)) | `NOT_RUN`; PR #231 ohne ihn gemergt: **ausgewiesene Abweichung vom Upgradevertrag**; kein Erlass dokumentiert |
| F-U1, F-U2 | Wi-Fi-/Roaming-/Bootloader-Eignung am realen Aufbau; Bootloader-Kompatibilität beim App-only-Flash | offen, Fachperson/Owner |
| F-U3 | Anmeldung/Credential-Prüfung am realen ESP32 (Hardwarepfade, die der Linux-Hosttest nicht abdeckt) | offen, Fachperson |
| NVS | vollständige externe NVS-Qualifikation | offen |
| Versionswechsel während unterbrochenem Reset | Initialisierungszielbytes und autorisierter Run-Epoch-Handoff hängen von den Schreibschemata ab. Die vorhandenen Native-Nachweise belegen keine erfolgreiche Wiederaufnahme über diesen Versionswechsel; bestehender Fail-closed-Pfad bleibt unverändert. | Upgrade-/Recovery-Evidenz offen; keine Migration in PR #242 |

**Abgrenzung (offen, vertragsgebunden):** Diese Punkte sind weder bestanden noch erlassen und werden hier nicht zur Beurteilung für C1/C2 angefordert. Ob und wie sie sich auf die Bindung eines Zielimages auswirken, folgt aus dem Upgradevertrag und der künftigen Zielbindung durch den Owner (D-2, O-10); sie wird hier weder bejaht noch ausgeschlossen. Bis dahin gilt: kein Nachweis aus #230 wird für C1/C2 angerechnet, und kein C1/C2-Nachweis erfüllt ein Upgradegate.

### A.7 Rückmeldeformat

Je Nummer: Antwort, Begründung, Annahmen, beurteilende Person (qualifizierte erwachsene Fachperson), Datum, ob eine Vertragsrevision oder ein Softwaredelta nötig wäre. Nichts davon wird vom Agenten ergänzt oder als Entscheid
gewertet, bevor der Owner es ausdrücklich übernimmt.
