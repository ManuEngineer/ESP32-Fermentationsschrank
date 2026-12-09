# #32 / #33 – gemeinsame Inbetriebnahme-Evidenz (Plan, Revision 1)

Auftrag: „#32 / #33: gemeinsame Inbetriebnahme, Planungsdelta“ (ersetzt `Issue32_C1_Offline_Vorbereitung.md`).
Basis: `main` `ff35fd6337fb7a519d71b568e9369c236434ef99` (nach #227 und #228). Offline und dokumentarisch.

```text
G-P1=NOT_GRANTED   G-T=NOT_GRANTED   G-C1=NOT_GRANTED   G-P2=NOT_GRANTED   G-C2=NOT_GRANTED
C1=NOT_RUN         C2=BLOCKED        FLASH=NO           ACTUATOR_RELEASE=NO
PLAN_APPROVED=NO   IMPLEMENTATION_GO=PENDING
```

## 1. Ziel, Abgrenzung, Zuständigkeit

Ziel: eine gemeinsame Zuordnungsgrundlage für die offenen Hardwarenachweise von #32 und #33, damit
dieselbe externe Evidenz nicht doppelt gefordert wird und die fachliche Abnahme je Issue trotzdem
getrennt bewertbar bleibt. Es entstehen weder neue Kriterien noch neue Parameter, Grenzwerte, Gates
oder Verträge; die vorhandenen Dokumente bleiben SSOT und werden nur referenziert.

Nicht Teil: Firmwareänderung, Build, Flash, Gerätezugriff, Reset, Aktoraktivierung, operative
Anleitungen (Last, Verdrahtung, Fehlerinjektion, Schutzkonfiguration), Wiederholung bestandener
Einzeltests ohne Befund, Summer (`NOT_REQUIRED_R1`), Änderung bestehender Gates. #228 bleibt
unabhängig; keine Roadmap-Nachbereitung für #177. Durchführung, Sicherheitsbeurteilung, physische
Freigaben und die Beurteilung einer etwaigen Vertragsänderung liegen ausschliesslich bei einer
unabhängig qualifizierten erwachsenen Fachperson bzw. beim Owner.

Quellen: [#32](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/32) und
[#33](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/33) (Live-Stand),
[R1-Trial-Plan §8/§9](r1-sensor-display-and-control-trial-plan.md),
[Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md) (K1–K8),
[G-P1-Entscheidungsgrundlage](../audits/R1_C1_GP1_DECISION_BASIS.md),
[ACCEPTANCE_TESTS](../ACCEPTANCE_TESTS.md), [Abhängigkeitsplan #35](issue-35-dependency-resolution-plan.md),
[Befundbericht #35 §8/§9](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md), [ROADMAP](../ROADMAP.md).

## 2. Zuordnungsmatrix (Abgleich der Kriterien)

Spalten: **Vorhanden** = bereits belegt (digital/Host oder früherer realer Einzeltest, ohne Übertrag auf
andere Zustände); **Gemeinsam extern** = ein externer Nachweis, der nach heutiger Dokumentenlage für
beide Issues relevant sein *könnte* (Anrechnung und Eignung entscheidet die Fachperson/der Owner, nichts
ist hiermit angerechnet); **Restnachweis #32 / #33** = nur für das jeweilige Issue; **Sicherheitsvoraussetzung** =
Bedingung, die vor/bei jedem physischen Nachweis extern bestätigt sein muss. Alles unten ist `NOT_RUN`/offen,
sofern nicht ausdrücklich als vorhanden genannt.

### 2.1 C1-Funktionskriterien (Gatepaket C1 §3, Stufe C1 des Trial-Plans, `HW-R1-C1`)

| Nr. | Kriterium | Vorhanden | Gemeinsam extern | Restnachweis #32 | Restnachweis #33 |
|---|---|---|---|---|---|
| K1 | Programmstart mit C1-Parametern inkl. Thermalschutz; Admission G4 | SIM-R1-S2, SIM-R1-S3-S5 (digital) | tatsächlicher Parameterstand (`planner show`/`thermal show`) und Parameterprotokoll, soweit ein späterer Lauf dieselben Werte nutzt | extern bestätigter Parameterstand des C1-Laufs (Ebene c) | – (C2-Parameter sind `G-P2`, #35) |
| K2 | Echte `ControlRequest` erreicht Planner und Driver | SIM-218-01 (Host); Diagnosezeilen zeigen nur Berechnetes (`drv=unconfirmed`) | – (physischer Zustand nur über K3–K5) | Zuordnung zu K3–K5 | indirekt `HW-33-05` (Release-Kette) |
| K3 | Innenlüfter-Zustände im Regelablauf | SIM-218-01; `HW-32-04` (Einzelkanal, nicht wiederholt) | Beobachtung von Lüfterzuständen in einem integrierten Lauf | Beobachtung mit Zeitbezug (Ebene c) | `HW-33-04` nennt Lüfter als Teil der Servicepulse-Umgebung |
| K4 | Aussenlüfter-Zustände im Regelablauf | SIM-218-01; `HW-32-05` (Einzelkanal, nicht wiederholt) | wie K3 | wie K3 | `HW-33-03` verlangt funktionsgeprüften Aussenlüfter (Vorbedingung, bereits `HW-32-05`) |
| K5 | Aussenlüfter-Nachlauf bei Stop | SIM-218-01 (Host); Nachlauf aus `HW-32-03` offen | Nachlauf bei Stop/Abschaltung (auch `HW-33-04` „Abbruch, Nachlauf“) | **Abschlusskriterium #32**: Beginn/Ende des Nachlaufs extern beobachtet | `HW-33-04` (Nachlauf bei Sicherheitsabschaltung unter Last) |
| K6 | Fail-closed bei Sensorverlust | SIM-218-02, SIM-R1-S3-S5; #190-Evidenz (Sensorverlust, `MissingSample`) | Sensorverlust-Beobachtung (`HW-33-04` „Sensorentfernung“) | **verpflichtend**: extern beobachtet (Ebene c) | **verpflichtend** im C2-Rahmen (Sicherheitsabschaltung) |
| K7 | Fail-closed bei Trip (Firmware-Temperaturschutz S6) | SIM-R1-S6 (digital) | Trip-Beobachtung, Fault `0x0601` | **verpflichtend**: extern beobachtet | **verpflichtend**; Bezug zu `HW-33-03`/C2-Vorbedingung (b) |

### 2.2 K8 und weitere Sicherheitsvoraussetzungen (keine Funktionskriterien)

| Nr. | Gegenstand | Einordnung | Quelle | Status |
|---|---|---|---|---|
| K8 | Peltier-Leistungspfad stromlos | **Sicherheitsvoraussetzung des bisherigen C1-Scopes**, kein Funktionsnachweis; nur durch externe Bestätigung der Fachperson, nie aus `pdir`/`cdir` abgeleitet. Gilt nur, solange C1 bei stromlosem Pfad definiert ist | Gatepaket §3, Trial-Plan §8 | `NOT_RUN`, nicht streichbar |
| V1/V2 (Gatepaket §4/§5.3) | Aufbaustand bestätigt (Lüfter, BTS7960-Logik, Beobachtungs-/Trennmöglichkeit); Evidenzablage | Fachperson | Gatepaket §4 | unbestätigt |
| C2-(a) | unabhängige Schutzebene (7,5-A-Sicherung, abgesicherte Versorgung, Temperatursicherung geprüft/dokumentiert, Kühlkörper/Lüfter, sofortiges Stromlosschalten) | gilt für jeden bestromten Nachweis (#33, #34) | Trial-Plan §8 | `NOT_VERIFIED` → `C2=BLOCKED` |
| C2-(b) | Firmware-Cutoff S6 digital geprüft und mit freigegebenen Grenzen aktiv | | Trial-Plan §8 | digital belegt, Grenzen offen (`G-P2`) |
| C2-(c) | unabhängige manuelle Überwachung, Messstelle, Trennmöglichkeit konkret festgehalten (kein Ersatz für montierte Temperatursicherung) | | Trial-Plan §8 | offen |
| C2-(d) | Aussenlüfter funktionsgeprüft (`HW-32-05` PASS) und BTS7960-Adapterinterlock bestanden | teilweise vorhanden | Trial-Plan §8 | (d) Teil 1 vorhanden; Interlock-Evidenz auf Command-/GPIO-Ebene prüfen |
| G-Kette | `G-P1`, `G-T` (je Image-Hash), `G-C1`; für C2 `G-P2`, `G-C2` | Ownerfreigaben | Trial-Plan §11 | alle `NOT_GRANTED` |

### 2.3 Spezifische Restnachweise ohne Überschneidung

| Issue | Position | Vorhanden | Offen |
|---|---|---|---|
| #32 | `HW-32-01` Polarität je Kanal, `HW-32-02` Boot/Reset/Brownout mit sicherem Einzelverbraucher | – | `NOT_RUN`; im Trial-Plan §9 nicht als Abschlusskriterium geführt – **Einordnung offen (Q-3)** |
| #32 | `HW-32-03` Kanal-/Verbraucherzuordnung, Nachlauf | `HW-32-04/-05` für die Zuordnung der Einzelkanäle | Nachlauf über K5; Summer `NOT_REQUIRED_R1` |
| #33 | `HW-33-06` unbelasteter Richtungstest | `PASS` (nicht wiederholen) | keine Ableitung auf Last/Thermik/OFF-Sicherheit |
| #33 | `HW-33-01` Variante, 3,3-V-Logik, Enable, reale Polarität | – | `NOT_RUN`, indirekt in C2 |
| #33 | `HW-33-02` Boot/Reset/Brownout mit Richtungen/Enable aus | – | `NOT_RUN`, nicht von C0–C2 abgedeckt |
| #33 | `HW-33-03` Sicherung, Temperatursicherung, Kühlkörper, Pflichtsensoren | – | `NOT_RUN`, entspricht C2-Vorbedingung (a) |
| #33 | `HW-33-04/-05` begrenzte Servicepulse, Release-Kette | digitale Komposition (#218/#219) | `NOT_RUN`; „weitgehend von C1/C2 abgedeckt“ nach Trial-Plan §9, Zuordnung nicht entschieden |
| #33 | `REAL_PELTIER_TEST` | – | `NOT_RUN` |
| #34 | thermischer Sollwertnachweis | – | getrennt, hier nicht bewertet |

### 2.4 Offene fachliche Fragestellung: ausschliesslicher C2-Nachweis (Owner-Präferenz, nicht genehmigt)

Der Owner bevorzugt, möglichst nur einen C2-Nachweis zu führen. Das ist hier **keine Testumfangsentscheidung**.
Zur Beurteilung durch die Fachperson/den Owner sind die folgenden Punkte festzuhalten, ohne Empfehlung:

- Der dokumentierte C1-Vertrag definiert K1–K8 bei **stromlosem** Leistungspfad (`G-P1`/`G-C1`); K8 wäre unter bestromtem Pfad
  nicht erfüllbar. Ob und wie K3–K7 durch einen bestromten Lauf angerechnet werden könnten, wäre eine **Vertragsänderung**
  (Trial-Plan §8, §9, Nachtrag 2026-12-05) und wird hier nicht beurteilt.
- C2 setzt `G-P2`, `G-C2` und die Vorbedingungen (a)–(d) voraus; `G-P2` hängt laut Abhängigkeitsplan (Ü6) an Ü4 (C1) und Ü5 (V1).
  Eine Verschiebung dieser Reihenfolge ist Ownerentscheid mit fachlicher Beurteilung.
- K6/K7 bleiben unabhängig davon verpflichtend; keine Sicherheitsvoraussetzung wird gestrichen, abgeschwächt oder als erfüllt markiert.
- **Fragen:** Q-1 Wird die Vertragsänderung beurteilt, und durch wen? Q-2 Welche K-Kriterien wären unter welchen Bedingungen aus einem C2-Lauf anrechenbar?

## 3. Artefaktbindung: historisch (#224) gegen aktuellen `main`

| Gegenstand | Stand |
|---|---|
| Historische Bindung | Source `6f4da6443c73e230df070c95b52ef056e2b071e7`, App-SHA-256 `ba804988e57717964f2a580c3fd0648da179c7b3c2826e9d836cec93edda6e38`, lokal, ungeflasht, Dateien gegen `SHA256SUMS.txt` bei der Planung `OK` (Builder-Nachweis, unabhängig nicht verifiziert) |
| Aktueller `main` | `ff35fd6` (nach #227 und #228). Der im Auftrag genannte Stand `8f29a8b` ist **nicht mehr aktuell** (Vorfahr von `main`); seither nur Dokumentation (#35-Nachträge, #177/#228) |
| Produktcode seit `6f4da64` | genau eine Änderung: #227 (`bcdaa46`, `6b8f24a`), 16 Dateien in `lib/fermentation_app`, `main/`, ohne Build-/Partitions-/sdkconfig-Änderung |
| Diagnoseformat-Delta | `R1_TRIAL_CHAIN`: Feld `age=` heisst jetzt `a=`; neu Maske `f=%04X` (beobachtete FaultCode-Ursachen des Ticks, Wechselzähler berücksichtigt sie); die Semantik `drv=unconfirmed`, Gate vor Planner, `state=overflow` bleibt; der M3-Plan sieht vor, dass das historische Format und seine Logs ihre ursprüngliche Bedeutung behalten |
| Evidenzdelta | #227 ergänzt für das Anwendungsverhalten FaultCode-Anzeige und Ack (`SIM-35-05`–`-07`, Host) und V2-Integrationstests (`SIM-V2`); das gebundene Image enthält diese Änderung **nicht**; Geräteprüfung für M3 `NOT_RUN` |
| Wiederverwendbare Builder-Nachweise | Hash-/Manifestbindung und `esptool image_info` (Gatepaket §1); Ressourcenvergleich Trial `6f4da64`→`bcdaa46`: App +2 848 B, DRAM 94 015 B, IRAM 104 963 B unverändert, `app_main`-Rahmen 9 232→9 312 B, `Harness::logStatus` 688→704 B (Befundbericht §9.2, Rahmengrössen keine Stackreserve); Pre-Ready `esp32_bringup`/`esp32_release` PASS auf `6b8f24a` (#227) |
| Kein neuer Trial-Build | in diesem Auftrag ausgeschlossen; ein Build auf neuerem `main` hätte laut Gatepaket anderen Hash und erforderte neues `G-T` |

**Offene Eignungsfragen (Owner/Fachperson, keine Empfehlung):**

- E-1: Ob Evidenz mit dem alten Image für K6/K7 genügt, obwohl dort FaultCode-Anzeige/Ack (M3) und die Maske `f` fehlen, oder ob ein Image auf dem
  dann aktuellen `main` die Bezugsbasis sein soll (wäre ein neuer Build, neue Bindung, neues `G-T`).
- E-2: Auswertungsregeln für Logs des alten Formats (`age`, ohne `f`): Auswerteschlüssel nach Bindung, kein Mischen mit dem neuen Format.
- E-3: Ob der Ressourcenvergleich des Trial-Images (nur Builder, `NOT_RUN` am Gerät) für die Entscheidung ausreicht; Stackreserve am Gerät bleibt `NOT_RUN`.
- E-4: Ob die historische Bindung als „bewahrt, aber möglicherweise nicht mehr das Zielimage“ geführt wird; sie wird **nicht** geändert oder ungültig erklärt.

## 4. Offene fachliche Entscheidungen und Abhängigkeiten (konsolidiert)

Einordnung nach den Quellen; die Zuordnung „Nachweisblocker“ gilt je Stufe und ist durch den Owner/die Fachperson zu bestätigen.

| Punkt | Inhalt | Blocker für C1 (#32)? | Blocker für C2/#33? | Quelle |
|---|---|---|---|---|
| E1–E4 / G-P1 | Image-Werte, `planner set`, `thermal set`, Programm/Sollwert (Ownerwerte) | **ja** | – (C2-Werte `G-P2`) | G-P1-Grundlage |
| `G-T`, `G-C1`, Fachpersonen-Bestätigungen (K8, Aufbau) | Freigaben und externe Bestätigungen | **ja** | `G-C2` analog | Gatepaket §4/§5.3 |
| E5/E8 | Ablauf der Beobachtungsfälle K3–K7, wer ausführt | **ja** (extern) | analog | Gatepaket §5.3 |
| M3 | FaultCode-Anzeige/Ack | nein (digital gemergt; `f`-Feld nur Format-Delta, siehe E-1/E-2) | nein | Befundbericht §9 |
| M4 / W5 | unabhängige Überwachung (Task-Watchdog bei blockierter Hauptschleife) | nach Dokumentenlage nicht Vorgänger von C1 (Ü3/Ü4); **Eignung offen** | relevant für Schutzarchitektur bestromter Läufe: **Eignung offen** | V2-Plan, Befundbericht §7–§8 |
| V1 | firmwarefeste Zeitgrenzen (E1/OE1, Impulsgrenze, Innenlüfter-Nachlauf, Umsetzungsfreigabe Schnitt 3) | nach Abhängigkeitsplan nicht Vorgänger von Ü3/Ü4 | gilt für bestromten Betrieb; Ü6 setzt Ü5 voraus | Abhängigkeitsplan §4, G-P1 §5a |
| B4 | produktiver Fault-Reset/Rearm (Watchdog-Latch, Trip) | nicht als Blocker geführt; beeinflusst Wiederholbarkeit nach Trip (Neustart + erneutes `thermal set`) | offen (#35/#36) | Trial-Plan §7, Abhängigkeitsplan B4 |
| Watchdog-Vertragsfragen (V2) | Ableitung, Erkennungsdauer, offene Integrationslücken (Befundbericht §8.5/§9.3: Akkumulator, Integralsperre, Feedback `Rejected`, Latenz C3) | Eignungsbeurteilung durch Fachperson, **offen** | wie links | Befundbericht §8.5, §9.3 |
| #34 | thermischer Sollwertnachweis | nein (nachgelagert, teilt C2-Aufbau) | – | Trial-Plan §9, Nachtrag |
| #35 | produktive Parametrierung/Grenzen | nein für C1-Teilumfang (nur G-P1-Werte) | `G-P2`-Werte | Nachtrag |
| #106 | produktive Parameterquelle/Anbindung | nachgelagert | nachgelagert | Roadmap |
| #36 / #37 | Fehlerinjektionsmatrix, Dauerlauf | nachgelagert | nachgelagert (Restmatrix kann `HW-33-0x` zugeordnet werden, Zuordnung offen) | Trial-Plan §8 |

Keine Parameter, Grenzwerte oder Schutzkonfiguration werden festgelegt. Beurteilungen der Eignung (z. B. M4, Watchdog) liegen bei der Fachperson.

## 5. Dokumentationsdelta (Vorschlag, nach Planfreigabe)

Ziel: kleinstmöglicher Eingriff, keine parallele SSOT. Die Matrix wird **in das bestehende Gatepaket C1** (neuer Abschnitt „§9 Zuordnung #32/#33“)
übernommen; Quelldokumente bleiben massgebend, die Matrix verweist nur.

| Schnitt | Inhalt | Dateien |
|---|---|---|
| S1 | §2 dieses Plans als Abschnitt im Gatepaket C1 (Matrix, K8-Einordnung, offene Frage C2-only) | `docs/audits/R1_C1_GATE_PACKAGE.md` |
| S2 | §3 als kurzer Nachtrag zur Artefaktbindung (historische Bindung unverändert, Delta nach #227, Eignungsfragen E-1..E-4 offen) | `docs/audits/R1_C1_GATE_PACKAGE.md` §1/§9 |
| S3 | Bewertung je Issue und dokumentierte Abschlusskriterien (§6), Verweis in `HW-R1-C1`-Zeile; Roadmap-Verweis | `docs/ACCEPTANCE_TESTS.md` (nur Verweis), `docs/ROADMAP.md` |

Tests: keine (Markdown-only); `git diff --check`, `scripts/check_secrets.py`, Linkprüfung. Pre-Ready nur auf Owneranweisung
(erwartet `NOT_REQUIRED_MARKDOWN_ONLY`). Kein Produktcode, kein Build, kein Gerät.

## 6. Bewertung je Issue und dokumentierte Abschlusskriterien (ohne Freigabe oder Abschluss)

**#32 (Lüfter, OUT1/OUT2).** `HW-32-04/-05` `PASS` (übernommen), Summer `NOT_REQUIRED_R1`. Dokumentiertes Abschlusskriterium laut #32-Status, Trial-Plan §9 und
Nachtrag: fachlich abschliessbar nach **nachgewiesener produktiver Lüfterfunktion und Aussenlüfter-Nachlauf im integrierten Regelversuch** (K3–K5, Ebene c, gebunden
an ein benanntes Image). K1/K2 sind Voraussetzung der Auswertung. K6/K7 sind laut Auftrag verpflichtend und bleiben im Kriterienumfang; K8 ist
Sicherheitsvoraussetzung jedes C1-Laufs. `HW-32-01`/`-02`: Einordnung offen (Q-3). Heute: K1–K8 `NOT_RUN`, keine externe Evidenz, #32 **offen**.

**#33 (BTS7960/Peltier).** `HW-33-06` `PASS` bleibt. Laut Trial-Plan §9 offen bis das reale sichere C2-End-to-End-Mindestpaket belegt oder die #36-Restmatrix legitim
zugeordnet ist; zu beurteilen: `HW-33-01`–`-03` (nicht durch C0–C2 abgedeckt bzw. C2-Vorbedingung), `HW-33-04/-05` (weitgehend durch C1/C2), C2-Vorbedingungen (a)–(d),
`G-P2`/`G-C2`. Keine Umetikettierung elektrischer Fehler-/Boot-Reset-Belege. Heute: `REAL_PELTIER_TEST=NOT_RUN`, `C2=BLOCKED`, #33 **offen**.

Diese Aussagen beschreiben dokumentierte Kriterien, **keine Freigabe und keinen Abschluss**; Abschlussentscheide liegen beim Owner.

## 7. Offene Fragen an Owner/Fachperson

Q-1 Beurteilung der Vertragsänderung bei C2-only. Q-2 anrechenbare K-Kriterien. Q-3 Einordnung `HW-32-01/-02` für #32. Q-4 Anrechnung gemeinsamer externer
Beobachtungen auf #32 und #33 (Matrix-Spalte „Gemeinsam extern“). E-1…E-4 (Image-Eignung). Eignungsbeurteilung M4/Watchdog.

## 8. Entscheidungen, Gates, Risiken

Freigabe der exakten Plan-SHA (nur Umsetzung der Dokumentationsschnitte S1–S3). Risiken: Missdeutung als Freigabe (Gegenmassnahme: Statuszeilen in jedem
Abschnitt), Parallel-SSOT (nur Verweise), Format-Drift alt/neu (E-2), Scope-Drift in Parameter oder Anleitungen (ausgeschlossen).
Rückfall: Verwerfen des Branches, keine Wirkung auf Code oder Gates.
