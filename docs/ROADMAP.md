# Projekt-Roadmap

Stand: 2026-12-05 (PR #221 und zugehörige Issues live abgeglichen, `main` `124418a`)

Diese Datei ist die einzige aktuelle Status- und Taskuebersicht. Fachliche
Anforderungen, vollstaendige Issue-Inhalte und historische Begruendungen werden
nicht kopiert, sondern verlinkt. Die vollstaendige fruehere Statushistorie
(inklusive aller damaligen Evidence-Kennungen) steht unveraendert in
[`audits/ROADMAP_ARCHIVE_20261008.md`](audits/ROADMAP_ARCHIVE_20261008.md);
sie ist nicht normativ und kann veraltete Statusangaben enthalten.

Durchgaengig gilt: `ACTUATOR_RELEASE=NO`. Keine Zeile dieser Datei behauptet
eine Hardware-, Safety- oder Aktorfreigabe.

## Aktuelle Reihenfolge

```text
abgeschlossene Basis: #29 -> #90 -> #121 -> #124 -> #126 -> #25 -> #144 -> #152
                      -> #26 -> #31 -> #172 -> #164/#174 -> #178/#181 -> #27 (Foundation)
                      -> #30 (Software)
abgeschlossene R1-Software: lokaler Werksreset A/B (#191/#202 gemergt)
reale Hardware/Safety: #190 (DS18B20) -> #32 -> #33
                      -> erste real bedienbare Fermenter-Hardwareintegration
                      -> #34 -> #35 -> #106 produktiv
separater Hardwaregate: #192 (Werksreset-Evidence; Ergebnisse unveraendert)
                      -> #36 -> #37 (Abnahme-/Releasegates)
R1-Ressourcen/Abnahme: reale Web-/Touch-/Regellast, Heap/Stack/Flashreserven,
                      Commissioning, Powercut/Recovery und siebentaegiger Test
                      bleiben in den owning Issues und #36/#37 aktiv.
R2_VORGEMERKT:        #19 Backup/Import, Historie/Journal/Export; zusaetzliche
                      Weboberflaechen und weiterfuehrende Diagnosefunktionen.
                      #19 ist keine pauschale Voraussetzung fuer bestehende
                      R1-Diagnose in #28.
```

Nach dem Merge von PR #221 (Ownerentscheid 2026-12-05): zuerst #222 als
eigenstaendiger UI-Schnitt, danach die ausstehende Inbetriebnahme C1/C2 (#32–#35)
und die weitere Systemqualifikation (#36/#37) als separate Schritte
([Plan-Nachtrag](tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)).

Es entsteht keine separate Wegwerf-Testsoftware und kein zweiter temporaerer
Bedien- oder Diagnosevertrag. Schmale Low-Level-Nachweise bleiben zulaessig,
wenn sie fuer Treiber, Pegel, Boot-/Reset-Sicherheit oder Fehlersuche
notwendig sind.

## Offene Arbeit

| Issue | Status | Naechstes Gate |
|---|---|---|
| #19 – Journale, Aufbewahrung, Bereinigung, Backup, Import | `OPEN`; lokaler Werksreset A/B inkl. S1 softwareseitig gemergt ([#191](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/191), `df5a3dd`; [#202](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/202), `b903de8`); reale Hardwareevidence separat in #192, keine neue Qualifikation durch Scopebereinigung. **O-R3/K1=B am 2026-10-26 ausdruecklich genehmigt**; [Plan Rev. 2](tasks/issue-19-k1-journal-r1-boundary-plan.md), freigegebene SHA `346585a1c51814af7d7a41bef7d42d8a54c79822`, Normtexte in Draft-PR #211 synchronisiert. Journal, Lauf-/Messhistorie, Bereinigung/Archiv, Laufexport und portables Backup/Import `R2_VORGEMERKT`; B0/O-BI kein R1-Gate mehr, historisches 5/50 erneut zu pruefen. Verbindliche Releasegrenze: [SPECIFICATION_REVIEW](SPECIFICATION_REVIEW.md#r1r2-zuschnitt-nach-yagni). [K1-Evidence](audits/ISSUE19_K1_JOURNAL_R1_EVIDENCE_20261026.md): 487/487 gezielte Hosttests auf `adfbb34`, kein Nachweis eines verlaesslichen Journaldienstes oder realer Aktorfreigabe | Independent Diff Review von PR #211; notwendige echte Reset-/Hardware-/Safetygates bleiben offen nach #192 und den owning Issues; keine R2-Implementierungsfreigabe |
| #27 – Web-API, Weboberflaeche, Anmeldung | **OPEN**; gemergt: #170 (Foundation), #201 (Web-Bedienroute), #203 (Dashboard/F1/F4/Single-Flight), [#205](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/205) (kanonischer Mutationsheader), [#206](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/206) (Laufinformationen, Merge `45e7e63`), [#207](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/207) (Standbyinformationen, `43f0338`), [#208](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/208) (Sprachwahl, `086873a`) und [#209](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/209) (**MERGED** 2026-10-24, `70f4431`, PR-HEAD `f7d07b4`: R1-Web-Restumfang C0–C5 ohne Service, HTTPD-Stack 8 704 B, Browser-Follow-ups B-1/B-2); R1-Web-Vertrag insgesamt **nicht** als vollstaendig erklaert | **Stand nach #209:** Independent Full Review `PASS`, `OPEN_BLOCKERS=0`, `pre-ready/local=success` auf `f7d07b4`; `D9_REVIEW=GO_WITH_RUNNER_EXCEPTION`, ausgefuehrter D9-Lauf `PARTIAL` (Haupt-Runner `end=FAIL` wegen Cache-Auswertungsfehler, separate Cache-Gegenprobe `PASS`; Runner-FOLLOW-UP `net.slice(-6)` vor Wiederverwendung). **`C5_RESOURCE_GATE=ACCEPTED_PARTIAL_FOR_PR209`** ist **kein** vollstaendiges Ressourcen-/RAM-/Hardware-PASS: `HTTPD_FULL_CHAIN_STACK` und `HTTPD_STACK_RESERVE` `NOT_PROVEN`, `ESP32_HEAP_PEAK`/`ESP32_LARGEST_FREE_BLOCK` `PARTIAL`, `TARGET_OOM_BEHAVIOR=FAIL` (vorbestehend), Run-/Run-Store-/Checkpoint-/Maximalkatalogpfad `NOT_RUN`, Kontrollboot der Original-Firmware `NOT_RUN`, Web-JS-Asset 15 330 B (Reserve bis zum 1 024-B-Boden nur 30 B), `ACTUATOR_RELEASE=NO`. Offener R1-Web-/Folgescope gegen [WEB_UI](WEB_UI.md) getrennt zu beurteilen; volle Ressourcen-, Run-/Persistenz-, Sensor-/Regelungs- und Aktorqualifikation bleibt vor Inbetriebnahme verbindlich (#30/#190, #32/#33, #34/#35, #36/#37). Quellen: [Plan §15](tasks/issue-27-r1-web-remaining-scope-plan.md), [D9-Ergebnis](audits/PR209_Q4_D9_RESULT_20261024.md), [8 704-B-Evidence](audits/PR209_Q4_HTTPD_8704_HW_20261024.md), [Browser-Follow-ups](audits/PR209_Q4_BROWSER_FOLLOWUPS_20261024.md), [H-RAM-2](audits/PR209_Q4_HRAM2_RESULTS_20261024.md); **Owner-YAGNI-Zuschnitt freigegeben (PR #211, Plan `346585a`)**: zusaetzlicher Web-Programmeditor (D6) und Web-Manuelloberflaeche `R2_VORGEMERKT`; vorhandene sichere Slices/Commands, Auth/CSRF/Replay, Browserstatus, Sessions und DE/EN/ES erhalten | Independent Diff Review von PR #211; Runner-FOLLOW-UP sowie alle echten R1-Ressourcen-/Run-/Hardware-/Inbetriebnahmegates bleiben offen; Issue #27 bleibt OPEN |
| #28 – Diagnose, Diagramme, Serviceablauf, Exporte | `OPEN`; `PLANNED_SPEC_PENDING`; R1 benoetigt vorhandene Diagnose und konkrete Datenpfade aus #20/#22–#25; #19-Abhaengigkeit nur fuer spaetere Journal-/Historien-/Exportdaten; **erster hardwareunabhaengiger Schnitt D1 (lokale Touch-Diagnoseseite, nur lesend)**: Plan-SHA `81f1804` vom Owner freigegeben, D1 in PR #210 umgesetzt und am 2026-10-26 gemergt (`adfbb34`) (Host-Tests und beide Profile PASS, Self-Check PASS; Board-Smoke 2026-10-25 `PASS` (Touch 1–4/6 Owner, EN/ES ohne Fotos; Browser PASS; Restore hash-gleich `P0`, Kontrollboot der Original-Firmware `PASS`); [Plan](tasks/issue-28-readonly-diagnostics-first-slice-plan.md) §11); zusaetzliche vollstaendige Webdiagnose/Detail-APIs, Journalanbindung, Charts und Diagnose-/Serviceberichtsexporte `R2_VORGEMERKT`; Zusatz-Boot-Dashboard und gefuehrte Service-UI/Mocksequenz `R2_KANDIDAT` nur bei konkretem Nutzen; bestehende Boot-/Safety-Revalidierung und reale Pruefungen bleiben R1-Pflicht | Independent Diff Review von PR #211 (Plan-SHA `346585a` freigegeben, K1=B genehmigt); D1 ist kein Vollstaendigkeits-/Hardware-PASS. Fuer spaetere Webdiagnose neues Budget (D-28-2=A) |
| #30 – reale DS18B20-Sensoradapter | **`CLOSED / completed`** (2026-10-24); **Software C1–C4 gemergt** (PR #189, `9beb68f`; Plan Rev. 5 `64f0d9395fc91b309b3ca9f1ad9cee686de7708e`; Independent Review und Fix Verification `PASS / GO`); Sampling-Task war budget-gesperrt (`kApprovedDs18b20TaskBudget` leer); Produktbudget 4096/2/1 seither in #190 (C3) freigegeben und gesetzt; Hardware `NOT_RUN`; Kriterientransfer #30 -> #190 bestaetigt und in #30 und #190 dokumentiert | – (Hardwareabnahme H1–H7 in #190) |
| #192 – Hardwareverifikation lokaler Werksreset (Folge von #19) | `OPEN` (`HW-19-R01` `PASS` mit akzeptierter Abweichung nach P3c 2026-10-11; historisch P3 am 2026-10-10: Stack Overflow in task `main` und Bootloop, `FAIL`); neuer Draft-PR #200 auf aktuellem `main` (`21082de`, enthaelt PR #199); historische Evidence `df5a3dd` (2026-10-08, PR #194 geschlossen, nicht gemergt): Boot/Touchkalibrierung `PASS`, `HW-19-R01` `BLOCKED` (damals Service-Menue/PIN-Seite am Geraet nicht aufrufbar), `HW-19-R02` `NOT_RUN`, `HW-19-R03` `BLOCKED`; der damalige Zugangsblocker ist in `main` behoben (PR #199), die Ergebnisse werden nicht rueckwirkend geaendert; auf dem aktuellen `main` (Geraet `f859ef6`, quellgleich, kein Flash) am 2026-10-10: N1–N8 und P2b per Ownerbeobachtung belegt, **`HW-19-R01` damals `FAIL`** (G2 erteilt und verbraucht; voller Hold -> Stack Overflow in task `main`, danach Bootloop, Geraet blieb bis G5 unveraendert; Offline-Diagnose 2026-10-10 in Evidence 3b: Backtraces gegen das verifizierte `f859ef6`-ELF dekodiert, nur Erkennungsstelle im Kontextwechsel; Hypothese gemeinsames Stack-Budget-Problem, `prepareAuthorizedEpochHandoff` + `makeAuthorizedEpochHandoffTarget` = 29 680 B Frames > 24 576 B Main-Stack; Callsite und erreichter Persistenzzustand `NOT_RESOLVED`; Fix in PR #200 nach Plan-Freigabe umgesetzt: Heap-Scratch im autorisierten Handoff, Frames make 17 520 -> 5 680, prepare 12 160 -> 608, finalize 8 512 -> 656 B, Ketten K-HOLD/K-BOOT-P/K-BOOT-C statisch 15 568 / 12 352 / 12 400 B direkt benannt (Reserve >= 8 048 B, beide Profile; Evidence 3c), Host-Tests inkl. Golden-Bytes und Allokationsfehler gruen; G5 erteilt und ausgefuehrt am 2026-10-10: App-only-Flash `b9564e6` (SHA-256 `cc0f0fff...b38308`, `0x10000`, ohne Erase), Geraet bootet stabil, `application: ready`, `stack_hwm_bytes=11800`, kein Panic/WDT/Reset in ca. 150 s; Display normal und Einstellungen zurueckgestellt laut Ownerbeobachtung `PASS_OWNER_OBSERVED`; **G5/P3b `PASS`** = P3b-Recovery-Nachweis, interner Handoff-Pfad `NOT_RESOLVED`, Evidence 3d), `HW-19-R02` `NOT_RUN`, `HW-19-R03` `BLOCKED`; Evidence `docs/audits/ISSUE192_FACTORY_RESET_HW_20261010_EVIDENCE.md`; Plan `docs/tasks/issue-192-factory-reset-hardware-verification-plan.md` Revision 3 (Scope: Hardwareevidence plus begrenzter Stack-Fix im autorisierten Run-Epochen-Handoff, Software-Nachweise, Recovery G5 und Retest P3c ausgefuehrt, weiterer Retest nur nach neuem Gate; freigegebener Plan-Commit: `43a65d3`; Software-Fix C1–C4 umgesetzt und reviewt; Skript-Gate-Aufnahme und UI-Command-Stackpfad FOLLOW-UP), Evidence `docs/audits/ISSUE192_FACTORY_RESET_HW_20261008_EVIDENCE.md` (historisch); `ACTUATOR_RELEASE=NO` | Fixscope/-ort vom Owner entschieden (bestehender Draft-PR #200, kein neues Issue/PR); G2-R3/P3c ausgefuehrt am 2026-10-11 (Evidence 3e): Reset funktional ok, aber Stackreserve 5 432 B < 6 144 B und Heap-Minimum 4 084 B, Ownerentscheid 2026-10-11: Stackreserve als begruendete Abweichung akzeptiert, Heap-Minimum Messbefund ohne Fix, `HW-19-R01` `PASS` mit akzeptierter Abweichung; offen: unabhaengiger Review; G5, G2 und G2-R3 verbraucht, G3 vor Powercut-Cutpoints; R03 `BLOCKED`, solange kein sicherer `SAFE_BOOT`-/NoRuntime-Einstieg benannt ist |
| #190 – DS18B20-Hardwareverifikation (Folge von #30) | **`CLOSED / completed`** (2026-11-20); PR #220 gemergt (`124418acfbe61b364c416261d476e3b80b5f4840`); `C1=DONE`, `C2=PASS`, `G2=CONSUMED`, `FLASH=DONE` (einmalig, kein weiterer Flash freigegeben), `ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`; reale CRC-/Busfehler-Injektionen fuer #190 nicht erforderlich (D4); DS18B20-Stackreserve 2728–2792 B frei bei 4096 B; [Abschlussbericht](audits/ISSUE190_CLOSURE_REPORT.md), [Evidence](audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md) | Abgeschlossen; Offsets/Referenz #34, `Valid`/Regelfreigabe #35, Fehlerinjektion/Abnahme #36/#37 |
| #32 – Luefter, Summer, Onboard-MOSFET-Ausgaenge | `OPEN / BLOCKED_HARDWARE`; Diagnoseplan `docs/tasks/issue-32-mosfet-boot-diagnosis-plan.md` freigegeben auf `67f40f82b875fb4864247895971aee9fa1f4c180`; LOW=AUS fuer GPIO16/OUT1 und GPIO27/OUT4 funktional beobachtet; Luefter-EIN im gehaltenen Reset historisch `FAIL`, R1-Ownerentscheidung erlaubt Luefter-EIN beim Boot und gehaltenem EN-Reset am vorhandenen MOS-X4; elektrisches Restrisiko akzeptiert; OUT2 offen, Hardwareabnahme nicht nachgewiesen, GPIO27 produktiv Reserve; Plan-SHA `34527abf1eac59099e5072a752a9c6dcde4b9b17` freigegeben; GPIO16-SSOT `active_level: high` softwareseitig umgesetzt, `POST_BOOT_OUT1_OFF=NOT_RUN`; [Evidence](audits/ISSUE32_BOOT_DIAGNOSIS_EVIDENCE.md); eigener Hardware-/Adapterscope; #28/#35/#106 sind keine Abschlussvoraussetzung; Softwareplan `docs/tasks/issue-32-onboard-mosfet-outputs-plan.md` (Revision 1, freigegeben `2c1d32b`); S1–S3 softwareseitig in PR #195 gemergt (`92d6b823d566443226952917ec36c6b4f4125ef8`; Adapter, SSOT-Generator, Composition Root; damals ohne Planner-Anbindung, seit PR #219 im Code angebunden), Independent Software Review PASS / GO auf `515386b1cdee3d25ded1eacc9545fc96af2be18b`, `pre-ready/local=success` am PR-HEAD `1c15da6`; GPIO17/26-Polaritaet `Unconfirmed`, `ACTUATOR_RELEASE=NO`; **PR #214 (Plan `b21d563`, MERGED `29c9f51`):** alle vier PCB-Kanaele per Ownerentscheidung `active_level: high` (Rollen unveraendert OUT1/16 Innen, OUT2/17 Aussen, OUT3/26 Summer, OUT4/27 Reserve; Testlasten an OUT1/OUT4 temporaer), Reserve im Generator und beim Start AUS initialisiert, manueller Bring-up-only-HIGH=EIN-Test `HW-32-04` **PASS** fuer OUT1/GPIO16 und OUT4/GPIO27 (Owner-beobachtet, 2026-11-19; OUT2/OUT3 nicht einzeln getestet, Gleichheitsannahme), `POST_BOOT_OUT1_OFF=PASS` (PR #212); **Produktpfad (Code):** Fan-Sinks sind seit PR #219 ueber Driver/Planner in der Application-Kette verdrahtet; geregelter Betrieb bleibt bis #35 fail-closed (keine Parameter), Hardware-Nachweis der integrierten Kette `NOT_RUN`; **Restplan Rev. 2** `docs/tasks/issue-32-real-fan-verification-plan.md` (PR #216 **MERGED** `47fbe25`; Baseline `17c278a`, D1 vom Owner freigegeben auf Plan-SHA `f93afa4bd01f7856a0e654a5e3d766cfdeb07c5a`; C1 `pulse out2` im Bring-up-Harness umgesetzt, G1/G2/G3 durchgefuehrt: **`HW-32-05=PASS`** realer Aussenluefter OUT2/GPIO17 AUS→EIN→AUS Owner-beobachtet, 2026-11-19; Nachlauf/Dauerlauf-Hardware weiter offen, Board laeuft Bring-up-Image): realer OUT2-Aussenluefter, Nachlauf/Dauerlauf-Hardware nicht ohne die #35-Parameter nachweisbar, OUT3-Summer separater offener Punkt; **Summer entfaellt aus R1** (Ownerentscheid 2026-11-20 D7, `NOT_REQUIRED_R1`, kein `PASS`); fachlicher Abschluss nach nachgewiesener produktiver Luefterfunktion und Aussenluefter-Nachlauf im integrierten Regelversuch, siehe [Plan](tasks/r1-sensor-display-and-control-trial-plan.md) | Funktionale Hardwareverifikation ueber den produktionsnahen Adapter-/Treiberpfad; keine produktive `Allowed`-Freigabe. C1 aus PR #221 offen hier (`HW-R1-C1` `NOT_RUN`, [Plan-Nachtrag](tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)) |
| #33 – BTS7960, R_IS/L_IS, begrenzte Peltierpruefungen | `OPEN / BLOCKED_HARDWARE`; folgt auf #32; R_IS/L_IS fuer R1 bewusst unbeschaltet (`FUTURE_RELEASE`); Softwareplan `docs/tasks/issue-33-bts7960-hbridge-plan.md` (Revision 2, Plan-SHA `d55d2db` freigegeben); S1–S5 softwareseitig in PR #196 gemergt (`f33e8593c79920aca9084528547a220f284b9f42`; Port `bool`, Aussenluefter-Sperre, Bruecke, ESP-Adapter, Generator/Composition Root; damals ohne Planner-Anbindung, seit PR #219 im Code angebunden), Independent Review PASS (Ownerangabe), `pre-ready/local=success` am PR-HEAD `1a52521`; `REAL_PELTIER_TEST=NOT_RUN`, `ACTUATOR_RELEASE=NO`; **Leerlauf-Bring-up-Plan Rev. 1** `docs/tasks/issue-33-bts7960-idle-bringup-plan.md` (Baseline `47fbe25`, Plan-SHA `6d3b8c2f976bb80c543ec6968037e79a14fbceff` vom Owner freigegeben; C1 umgesetzt, Code-Review PASS; G1–G3 durchgefuehrt: `HW-33-06` **PASS** unbelasteter Leerlauf ±12 V Owner-gemessen, 2026-11-19, [Evidence](audits/ISSUE33_BRIDGE_IDLE_EVIDENCE.md); kein Peltier, `HW-33-01`–`-05` `NOT_RUN`): manueller UART-Testpfad `bridge forward|reverse|off` fuer die vorhandene Bruecke, kein Peltier, spaeterer Multimeter-Leerlauftest in getrennten Owner-Gates | H-Bruecken-Adapter-Safety und begrenzte sichere Serviceprüfung. C2 (BTS7960/Peltier) aus PR #221 offen hier (`HW-R1-C2` `NOT_RUN`, [Plan-Nachtrag](tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)) |
| #218 – R1-Regelungs- und Aktorkette integrieren | `CLOSED / completed` (digitaler Scope); PR #219 **MERGED** (`4b496b4274b33539f23b079e4035f79c55f0b785`), Plan Rev. 3 (`docs/tasks/issue-218-r1-control-chain-integration-plan.md`, D1–D3 vom Owner freigegeben auf SHA `4b5e3e03681a179ef46f385e0f9d7f7586985ca7`); C0–C4 digital umgesetzt (Kette privat in `FermentationApplication`, `attachActuationPorts`, `handoffCommitted`, Aktivierungs-Latch, Sensor-Evidenzproduzent), Host-/Regressionstests und beide ESP-IDF-Profile PASS, [Evidence](audits/ISSUE218_CONTROL_CHAIN_EVIDENCE.md); Produkt bleibt bis #35 fail-closed (keine Reglerparameter, keine Sensorqualitaetskonfiguration), kein Flash, kein Peltier, `ACTUATOR_RELEASE=NO` | Hardware-Baseline-Boot des integrierten Stands und Restnachweise in #190; Werte und thermische Freigabe in #34/#35. PR #213 wurde ohne Merge als ueberholt geschlossen |
| #106 – Aktorplaner Per-Run-Snapshot und Recovery-Bindung | `OPEN`; strukturell erledigt (PR #157, `2c010e8`); produktiver Abschluss an #35 gebunden | Produktive Werte nach #35 |
| #34 / #35 – Sensorvergleich, PI-/Luft-/Aktor-/Sicherheitsparameter | `OPEN / TBD_COMMISSIONING`; nach #30/#31/#32/#33. [Draft-PR #221](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/221): S1–S6 nach freigegebener Rev. 2 (`ae68a14`) umgesetzt, Fix-Verification R221-4 für C0 bestanden. C0 vom 2026-12-02 `NOT_PASS` ([Evidence](audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md)). [Plan Rev. 4 mit B1](tasks/r1-sensor-display-and-control-trial-plan.md) auf `42819f9` unter D8 freigegeben. S8a/S9 reviewt; C0-Wiederholung 2026-12-03 `NOT_PASS` (Whitescreen, [Gatepaket](audits/R1_C0_GATE_PACKAGE.md)). S10 nach Plan Rev. 5 mit B1 (`e3d030b`, D10) umgesetzt und digital geprüft. S10-Software-Review `PASS` (Owner-Auftrag 2026-12-05). S10-Gerätelauf 2026-12-05: `C0_TECHNICAL_EVIDENCE=PARTIAL`, `C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS` (Abnahme mit Abweichungen, kein vollständiger technischer C0-Nachweis; [Gatepaket §6](audits/R1_C0_GATE_PACKAGE.md#6-ergebnisprotokoll-s10)). `P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS`, P1-Nachweis `NOT_RUN` ([Ownerentscheid P1](audits/R1_C0_GATE_PACKAGE.md#ownerentscheid-p1-2026-12-05)); Evidence-Fix-Verification B1/B2 `PASS` auf `bbe16d9`. Historische Whitescreens `FOLLOW-UP`. Offen: NVS-Abweichung, [Hashänderung seit 2026-12-03](audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#offene-punkte-nach-dem-gerätelauf), Sensorbefund 112 °C, Web-Sitzungsbefund; Speicher unter Web-Last `FOLLOW-UP`, referenziert in #27. Home-Beschriftung: Follow-up #222. Abschließende Evidence-Fix-Verification `PASS`, keine offenen Software-/Dokumentationsblocker (laut Owner-Auftrag 2026-12-05). **Ownerentscheid 2026-12-05:** Abschluss von PR #221 nach S1–S10 und C0 mit akzeptierten Abweichungen; C1/C2 nicht Teil dieses Abschlusses, offen in #32–#35 ([Plan-Nachtrag](tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)). Nächster Schritt: vom Owner autorisierter Pre-Ready-Lauf (Ergebnis als Status `pre-ready/local` und im PR-Handover); Ready und Merge entscheidet der Owner. G-P1/G-C1 und G-P2/G-C2 bleiben eigene Gates vor den weiteren Stufen. |
| #36 / #37 – Hardwareabnahme, 7-Tage-Belastungstest | `OPEN`; verbindliche R1-Hardware-/Releasegates, keine Reduktion durch PR #211. #36 benoetigt vorhandene erforderliche Diagnose, keinen #28-R2-/Future-Ausbau; #37 prueft vorhandene verbindliche R1-Funktionen unter echter Web-/Touch-/WLAN-/Speicherlast | Nach Hardware/Commissioning; geschuetzter realer R1-Pruefpfad fuer erste Peltier-/Servicepulse bleibt Pflicht (#33/#36, ACCEPTANCE_TESTS Gate 2B; FOLLOW-UP aus Planreview #211). Sieben Tage, Powercut/Recovery, kritische Persistenz und RAM-/Stack-/Flashreserven bleiben Pflicht |
| #188 – A: Service (PIN) aus Einstellungen gesperrt; B: Doku SIM-26-21/65 | **`CLOSED / completed`** (2026-10-24; PR #200 gemergt `44121fc`, 2026-10-11); **A** erledigt: PR #199 gemergt (`21082de`; C1 `c7b6887`, C2 `876a33e`, C3 `f859ef6`, Hardware-Evidence `HW-188-A01` `4393d27`, `docs/audits/ISSUE_188_A_HW_G2_20261009_EVIDENCE.md`; regulaerer Zugang `Einstellungen -> Service (PIN) -> PIN-Seite -> PIN vergessen?` in `main`; Inaktivitaet auf Hardware `NOT_RUN`, Owner akzeptiert); **B** durch Ownerentscheid (2026-10-10) ohne zusaetzliche Tests oder Nachtests akzeptiert; die Korrektur der Trace-Referenzen `SIM-26-21`/`SIM-26-65` in `docs/ACCEPTANCE_TESTS.md` erfolgt im Zuge des #192-Doku-PRs #200 (kein separates Issue/PR); `ACTUATOR_RELEASE=NO` | – |
| #176 / #177 – Device-Platform-Architekturziel, Projektlizenz | `OPEN`; #176 Architekturziel; #177 Lizenz-/Distributions-Gate vor offizieller R1-Weitergabe, keine optionale Future-Funktion | Ownerentscheid; Gate bleibt trotz YAGNI-Zuschnitt erhalten |
| #222 – Home: nur Schrank und Produkt, beschriftet; Taste `Meldungen` vollständig | `OPEN`; Follow-up zu PR #221, Home-Abweichung vom UI-Vertrag seit `main`; laut Ownerentscheid 2026-12-05 kein C0-Blocker | Nächster eigenständiger UI-Schnitt nach dem Merge von PR #221: eigener Branch, Plan und Ownerfreigabe |
| #204 – Web-Favicon | `OPEN`; `FUTURE_BEI_BEDARF`, kein R1-Releaseblocker allein wegen des bekannten `GET /favicon.ico`-404. Enges kuenftiges Browserorakel in [ACCEPTANCE_TESTS](ACCEPTANCE_TESTS.md#browserabnahme-bekannte-nebenressource-und-funktionale-fehler); historische Stopps/FAIL/PARTIAL/NOT_RUN unveraendert | Independent Diff Review von PR #211; ein spaeterer Faviconfix benoetigt eigenen konkreten Scope, kein vorsorglicher LittleFS-/Brandingausbau |
| #114 / #163 – Future-Scope (Advanced Safety v2, Produkt-Enhancements) | `OPEN`; `FUTURE_SCOPE_REFERENCE_NON_NORMATIVE`, kein Release-1-Gate | Vollstaendige Neuplanung auf dann aktuellem Stand |

Epics bleiben offen, weil verbleibende Reste offen sind: **#4** (Rest: #19),
**#5** (Rest: produktives #106), **#6** (Rest: #27, #28), **#7** (Rest: #32,
#33, #190; #30 geschlossen), **#8** (E6-Commissioning und Abnahme). #16 ist
abgeschlossen (2026-10-08).

## Offene Akzeptanz-/Hardware-Gates aus abgeschlossenen Arbeiten

Diese Punkte sind nicht erledigt, auch wenn das zugehoerige Issue geschlossen
ist; Details stehen in den verlinkten Dokumenten.

- **#164 (WLAN, `CLOSED`)**: physische Akzeptanz (Browser-, Test-before-Commit-,
  Neustart-, Persistenz- und Reconnect-Tests) ist `DEFERRED` und `NOT_RUN`.
  Evidence: `docs/tasks/issue-164-owner-hardware-test-evidence-2026-09-29.md`.
- **#174/#27 (RAM)**: die einmalig beobachtete nicht-fatale Idle-Allokation
  (`HEAP_ALLOC_FAILED` 1696 B) bleibt als nicht blockierende Nachverfolgung
  offen und wurde nicht reproduziert; Evidence
  `docs/audits/R1_RAM_LVGL48_HW_EVIDENCE.md`, `docs/audits/PR170_HW_GATE_20261005/`.
  Endgueltige harte Systemgrenzen bleiben der finalen R1-Integrationsqualifikation
  vorbehalten.
- **#172 (Touch-UI, `CLOSED`)**: Hardware-Ownerabnahme S7-S10 inkl. Labels/
  Tastengroessen und Namenspersistenz am 2026-10-08 `PASS_OWNER_OBSERVED`
  (`docs/audits/PR187_HW_OWNER_RETEST_20261008_EVIDENCE.md`); D10-Commit-
  Ressourcen S3/S6/S10 gemessen, `PASS`
  (`docs/audits/PR187_D10_COMMIT_RESOURCES_20261008_EVIDENCE.md`). Offen:
  Pixelvermessung der Tasten nicht erfolgt. Die subjektiv langsamere Reaktion
  trat nur im Probe-Build auf (Exakt-Image: Owner „sehr smooth“).
- **#126 (Zeit, `CLOSED`)**: reale RTC-Hardware (`BLOCKED_OWNER_HARDWARE_PENDING`)
  und reale NTP-Netzwerklaeufe (`NOT_RUN`).
- **#29/#130 (Bring-up, GPIO-SSOT)**: elektrische Pegelmessung
  `NOT_REQUIRED_WAIVED`; GPIO-Matrix `PLANNED_NOT_CONFIRMED`; funktionale
  Hardwareverifikation `PENDING`.
- **Thermische Parameter und Releaseabnahme** bleiben bis zu den realen
  Messungen und Belastungstests blockiert (`docs/OPEN_POINTS.md`).
- **OTA** ist fuer ein spaeteres Release vorgesehen, kein Release-1-Scope.

## Abgeschlossen (Kurzliste, Merge-Commits verifiziert)

Details: Live-Issue/PR, freigegebener Plan in `docs/tasks/`, Audits in
`docs/audits/`, Detailhistorie im [Archiv](audits/ROADMAP_ARCHIVE_20261008.md).

| Arbeit | Ergebnis |
|---|---|
| #17 PR #84 (`8d65b50`), #18 PR #102 (`10ff98e`), #20 PR #95 (`306bda5`), #21 PR #99 (`082fb3f`), #22 PR #104 (`2986dca`), #23 PR #105 (`b8eae5f`), #24 PR #110 (`a802b1f`) | Laufpersistenz, Wiederanlauf, Sensorqualitaet, Regelsensorauswahl, PI-Regelung, Aktorplaner, Release-1-Fehler-/Interlock-Vertrag |
| #29 PR #129 (`1fc22d6`), #90 PR #128 (`c1f5fbb`), #121, #124 PR #125 (`5b8b86b`), #126 PR #127 (`18fb96b`) | Bring-up-Baseline, ESP-IDF-NVS-Adapter mit realen Power-Cuts, Lifecycle-/Safety-Vereinfachung, Stromausfall-Recovery, absolute Zeitplattform |
| #119 / PR #120 | `CLOSED/SUPERSEDED` (PR nicht gemergt) – fehlgeschlagener Zwischenansatz, ersetzt durch #121 |
| #130 PR #131 (`1fd8f6a`), #134 PR #135 (`86e5549`), #136 PR #137 (`c347875`), #148 PR #149 (`e84dfa8`) | GPIO-SSOT, Integrationscheckpoint nach `main`, Korrekturen, `main` wieder Entwicklungsbasis |
| #25 PR #142 (`87bd668`), #144 PR #147 (`0b8b4cc`), #152 PR #153 (`5d838f4`), #26 PR #143 (`253f613`) | Device-UI-Shell, Run-Identity, manueller Zeit-/Temperaturlauf, Fermentations-Workspace |
| #31 PR #156 (`b871375`), #172 PR #179/#183/#186/#187 (`d644a31`/`dc938b2`/`0718ef9`/`7b16dbe`), #168 PR #169 (`b8d963e`) | Display/Touch real, lokale Touch-UI vollstaendig, Runtime-Evidence-Projektion |
| #89 PR #158 (`c5aa9ca`), #164 PR #165 (`1f1755e`) / Plan-PR #171 (`cafacb2`), PR #174 (`8a734f6`, R1-RAM-Stabilisierung), #178 PR #180 (`9cfffdf`), #181 PR #182 (`2d9fc52`) | WLAN-Evaluation und -Integration, R1-RAM-Stabilisierung, lokale Zeit/IANA-Zeitzonen, SNTP-Trust-Bugfix |
| #27 PR #170 (`02b7523`) | Web-Foundation (Issue bleibt offen, siehe oben) |
| #30 PR #189 (`9beb68f`) | DS18B20-Software C1–C4 (Issue #30 geschlossen; Hardwareabnahme in #190) |
| #19 PR #191 (`df5a3dd`) | lokaler Werksreset Ablauf B inkl. S1 (Issue bleibt offen, siehe oben) |
| #19 PR #202 (`b903de8`) | lokaler Werksreset Ablauf A (PIN-geschuetzt, Issue bleibt offen, Hardware `NOT_RUN`) |
| #27 PR #201 (`93116d2`) | Web-Laufbedienung: Run-Mutationsroute, Shell-Aktionen, Programmliste (Issue bleibt offen, siehe oben) |
| #27 PR #205 (`79eb9b9`), PR #206 (`45e7e63`) | kanonischer Mutationsheader; Web-Laufinformationen (Programmname, Phase, Soll, Abschluss, phasenbezogene Zeit), H-RAM-1 nur Teilnachweis (Issue bleibt offen, siehe oben) |
| #27 PR #207 (`43f0338`) | Web-Standbyinformationen: Geraetename, Netzwerkmodus/-zustand, Lokalzeit; Shell-Limit 11264 B (Issue bleibt offen, siehe oben) |
| #27 PR #208 (`086873a`) | Web-Sprachwahl DE/EN/ES je Browser; Shell-Limit 11456 B ausgeschoepft (Issue bleibt offen, siehe oben) |
| #32 PR #195 (`92d6b82`) | Onboard-MOSFET-Ausgabeadapter, Software (Issue bleibt offen, Hardware `NOT_RUN`) |
| #33 PR #196 (`f33e859`) | BTS7960-Brueckenlogik und -Adapter, Software (Issue bleibt offen, Hardware `NOT_RUN`) |
| #106 PR #157 (`2c010e8`) | Per-Run-Producer-/Schema-/Snapshotmechanismus strukturell |
| #145 PR #146 (`f5aca94`), #150 PR #151 (`913f4c9`), #154 PR #155 (`54c80d2`), #184 PR #185 (`271b510`), #111 PR #113 (`bab3bcc`), PR #161 (`0f37004`) | Governance, Pre-Ready-Gates, lokaler `pre-ready/local`-Status als Merge-Gate, Plan Mode, CI-Beschleunigung |
| #159 PR #160 (`dc017f4`) | ESP-IDF 6.1 als Produktionsbasis |

## Pflege

Aktualisierung ist erforderlich:

- zu Beginn jedes neuen Pull Requests;
- nach jedem Merge;
- bei materieller Reihenfolgeaenderung;
- bei neuem Blocker oder Ownerentscheid.

Details bleiben in Live-Issue, Pull Request, freigegebenem Plan, ADR oder
Fachvertrag.
