# R1 – Gatepaket C1 (integrierte Lüfter- und Regelkette), Issue #32, PR #224

**Stand 2026-12-07: vorbereitet, nichts ausgeführt.** `C1=NOT_RUN` (`HW-R1-C1`), `G-P1`, `G-T`, `G-C1`
`NOT_GRANTED`, `FLASH=NOT_PERFORMED`, `ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`.
Dieses Paket definiert **keine** Kriterien, Werte oder Freigaben neu: es bindet das Image, sammelt
die externe Evidence und hält die Auswertung gegen die vorhandenen Akzeptanzkriterien fest.
Rahmen: [Plan Rev. 3 (Scopeergänzung)](../tasks/issue-32-c1-functional-evidence-scope-plan.md) (noch nicht freigegeben),
[Plan Rev. 2](../tasks/issue-32-c1-integrated-fan-chain-plan.md) (`064c66f`, Diagnose),
[R1-Trial-Plan §7–§9](../tasks/r1-sensor-display-and-control-trial-plan.md), `HW-R1-C1` in
[ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md), [Gatepaket C0](R1_C0_GATE_PACKAGE.md) als Formvorbild.

**Zuständigkeit.** Flash, Zugriff am seriellen Port am integrierten Aufbau, physische Prüfungen und
Sicherheitsfreigaben liegen bei einer qualifizierten erwachsenen Fachperson. Eine Abweichung (der
Agent führt Teile aus) gilt nur, wenn der Owner sie für den **benannten Lauf** im Chat festlegt.
Dieses Paket enthält keine Verdrahtungs-, Last- oder Sicherheitsanleitung.

## 1. Image und Bindung (vorbereitet, nicht geflasht)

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
| Flash-Parameter (aus dem Build) | `esptool --chip esp32 … write-flash --flash-mode dio --flash-size 4MB --flash-freq 40m 0x10000 <App>` (App-only, siehe §2) |
| `G-T` für genau diesen App-Hash | `NOT_GRANTED` |

Trial-Werte im Image (Profil `main/r1_control_trial_profile.hpp`) bleiben `PROPOSAL_NOT_APPROVED`;
ein Boot mit ihnen aktiviert nichts, Regelung braucht expliziten Programmstart, gültige
PI-/Planner-/Schutzparameter und Admission G4. Eine Änderung der Software oder der compile-time
Werte erzeugt einen neuen Hash und macht diese Bindung ungültig.

## 2. Reihenfolge nach Freigabe (Rahmen, nur Verweise)

Nur nach `G-T` (dieser Hash), `G-P1` und `G-C1` und nur durch die Fachperson bzw. im vom Owner benannten
Lauf. Der Ablauf folgt dem vorhandenen App-only-Verfahren und den bestehenden Konsolen; er wird hier
nicht neu erfunden:

1. Port-/Partitions-/Hashprüfung und **einmaliger App-only-Flash** mit `verify-flash` nach dem
   [Verfahren des C0-Gatepakets §2](R1_C0_GATE_PACKAGE.md#2-ablauf-c0-nach-freigabe-app-only-kein-erase)
   (Schritte 1–4, kein Erase, kein Bootloader-/Partitionstabellen-/NVS-/`state_store`-Schreiben),
   anschliessend `nvs`/`state_store`-Hash unverändert.
2. Dauerhafte UART-Aufzeichnung der ganzen Sitzung (Zeitstempel je Zeile).
3. Lesend: `trial status`, `planner show`, `thermal show`. Erwartung vor der Parametrierung:
   `R1_TRIAL_THERMAL status=unconfigured`, `R1_TRIAL_PLANNER state=absent`, `run_active=0`.
4. Parametrierung **ausschliesslich mit den Ownerwerten aus G-P1** (Protokoll §5) über die bestehenden
   Konsolen (`planner set`, `thermal set`); der Agent legt keinen Wert fest.
5. Programmstart über den Produktpfad (kein UART-Aktorbefehl), Beobachtung nach §3, Stop und
   Nachlauf, Sensorverlust/Trip nach den bestehenden Plänen (S6, §8 C1), jeweils mit
   Fachpersonenbeobachtung und Diagnosezeilen.
6. Sitzungsende nach DEV-Verfahren (Leistungspfad bleibt stromlos); Hashe und Aufzeichnung ablegen.

Diagnosezeilen: alle 5 s `R1_TRIAL_CHAIN` und `R1_TRIAL_CHAIN_DETAIL` (nur im periodischen Block;
`trial status` liefert sie nicht). Sie zeigen berechnete Ergebnisse, immer `drv=unconfirmed`;
Feldübersicht in der [Evidence](ISSUE32_C1_OBSERVATION_EVIDENCE.md#korrekturdelta-nach-implementierungsreview-b1-bis-b3).
Wechsel zwischen zwei Blöcken werden nur gezählt (`dx`), nicht einzeln gezeigt.

## 3. Kriterien und Evidence (alle offen)

Kriterien stammen unverändert aus R1-Trial-Plan §8 (Stufe C1) und `HW-R1-C1`; Spalte „Quelle der
Aussage“ gilt nach Regel 2 des Plans: die Diagnose ersetzt die physische Beobachtung nicht.

| Nr. | Kriterium | physische Evidence (extern) | Diagnose als Zuordnung (berechnet) | Status |
|---|---|---|---|---|
| K1 | Programmstart mit C1-Parametern inkl. Thermalschutzkonfiguration; Admission G4 | Parameterprotokoll §5, Konsolen-/UART-Log | `gate`, `lc`, `th`, `adm` | `NOT_RUN` |
| K2 | Echte `ControlRequest` des Reglers erreicht Planner und Driver | – (digital) | `ctl`, `rq`, `ac`, `m=1` im selben Tick | `NOT_RUN` |
| K3 | Innenlüfter-Zustände im Regelablauf | Beobachtung Fachperson (Zeit, Zustand) | `i`, `pl`, `pdir` | `NOT_RUN` |
| K4 | Aussenlüfter-Zustände im Regelablauf | Beobachtung Fachperson | `o`, `pl`, `pdir` | `NOT_RUN` |
| K5 | Aussenlüfter-Nachlauf bei Stop | Beobachtung Fachperson (Beginn/Ende) | `orun`, `o` | `NOT_RUN` |
| K6 | Fail-closed bei Sensorverlust | Beobachtung Fachperson, Aufzeichnung | `gate`, `why`, `ctl`, `cage` | `NOT_RUN` |
| K7 | Fail-closed bei Trip (Firmware-Temperaturschutz S6) | Beobachtung Fachperson, Fault `0x0601` | `lc=ServiceRequired`, `th`, `why` | `NOT_RUN` |
| K8 | Leistungspfad stromlos, keine Peltierausgabe | Bestätigung Fachperson (extern, §4) | `pdir` nicht aus Kühl-/Heizanforderung abgeleitet | `NOT_RUN` |

Bewertungsstufen je Zeile: `PASS`, `PARTIAL`, `FAIL`, `NOT_RUN`, `NOT_BOUND` (Evidence ohne Bindung an
den Hash aus §1). Eine Diagnosespalte allein erhält nie `PASS` für einen Ausgangszustand.
Abgeleitete Gesamtwerte: `C1_TECHNICAL_EVIDENCE` (`NOT_RUN`), `C1_OWNER_ACCEPTANCE` (offen).

## 4. Von der Fachperson am Gerät zu bestätigen (offen, nicht vermutet)

Aufbaustand und Peltier-Leistungspfad physisch stromlos, BTS7960-Logik angeschlossen, Lüfter OUT1/OUT2
angeschlossen, Beobachtungs- und Trennmöglichkeit, Aussenlüfter zuvor funktionsgeprüft
(`HW-32-05`): **Angaben der Fachperson, bisher nicht bestätigt**. Angaben aus früheren Sitzungen gelten
nicht für dieses Image.

## 5. Parameterprotokoll G-P1 (vom Owner auszufüllen, keine Vorschläge)

| Gruppe | Quelle der Werte | Freigegeben durch / am | Wert-/Kommandostand |
|---|---|---|---|
| Sensorqualität, PI (compile-time im Image) | `PROPOSAL_NOT_APPROVED`, Entscheid offen | – | – |
| Planner (`planner set`, 10 Felder) | – | – | – |
| Thermalschutz C1 (`thermal set`, 12 Felder) | – | – | – |

Werte, die ein neues Image erfordern, machen §1 ungültig (neuer Hash, neues `G-T`).

## 6. Abbruchkriterien

Panic/WDT/Abort/Backtrace, unerwartete `E`-Zeilen oder Ausgangsaktivität ausserhalb der freigegebenen
Stufe, Abweichung bei Partitionstabelle oder Hash, Heartbeat-Lücke über 3000 ms, Abweichung zwischen
Diagnose und physischer Beobachtung ohne Erklärung, jede Unklarheit der Fachperson zur
Sicherheit. Abbruch: Test beenden, Leistungspfad stromlos, dokumentieren; kein Restore nach DEV-Verfahren.

## 7. Ergebnis und Verknüpfung (wird nach externer Evidence ausgefüllt)

| Feld | Wert |
|---|---|
| Sitzung(en), Datum, ausführende Person | – |
| geflashter App-Hash (nach Flash gelesen) | – |
| Übereinstimmung mit §1 | – |
| Aufzeichnung/Fotos/Protokolle (Ablage, SHA-256) | – |
| Kriterien K1–K8 | alle `NOT_RUN` |
| `C1_TECHNICAL_EVIDENCE` | `NOT_RUN` |
| Abweichungen und Befunde | – |
| Empfehlung für PR #224 / #32 | offen (erst nach Auswertung) |
