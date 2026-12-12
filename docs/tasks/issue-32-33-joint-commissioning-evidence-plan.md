# #32 / #33 – gemeinsame Inbetriebnahme-Evidenz (Plan, Revision 2)

Auftrag: „PR #229 – Planrevision: technische Klärung und gemeinsame Evidenzgrundlage“. Ausgangspunkt war Rev. 1 (reviewter HEAD
`963302d7101b88370eb39f14278906efd98f0155`; Live-Stand vor der Revision: PR-HEAD unverändert, `main` `ff35fd6337fb7a519d71b568e9369c236434ef99`).
Rev. 2 ersetzt die Inhalte von Rev. 1 vollständig (kanonisch umgeschrieben, keine Nachtragsschicht); das Korrekturdelta nach dem Review von `72252f7ec58a1ba894c72e257d40857f3c14eecf` (B1 Zielbindung, B2 V2-Restnachweise, F1 Abhängigkeitsformulierung) ist in §3, §6, §7, §9, §10 eingearbeitet. Offline und dokumentarisch.

```text
G-P1=NOT_GRANTED   G-T=NOT_GRANTED   G-C1=NOT_GRANTED   G-P2=NOT_GRANTED   G-C2=NOT_GRANTED
C1=NOT_RUN         C2=BLOCKED        FLASH=NO           ACTUATOR_RELEASE=NO
TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK   PLAN_APPROVED=NO   IMPLEMENTATION_GO=PENDING
```

## 1. Ziel, Abgrenzung, Zuständigkeit

Ziel: eine gemeinsame dokumentarische Evidenzgrundlage für #32 und #33 in einem **bestehenden** kanonischen Dokument; Nachweise dürfen bei tatsächlich erfüllten
Kriterien beiden Issues zugeordnet werden, die Abschlussbewertung bleibt je Issue getrennt. Keine neuen Kriterien, Parameter, Grenzwerte, Gates oder Verträge.

Nicht Teil: Firmware, Parameter, Hardware, Build, Flash, Gerätekommunikation, Aktoraktivierung, operative Anleitungen, V1-Implementierung, neue
Watchdog-Implementierung oder -Konfiguration, Wiederholung bestandener Einzeltests ohne Befund, Summer (`NOT_REQUIRED_R1`). Physische Sicherheitsqualifikation
und jede Änderung der Sicherheitsvoraussetzungen: ausschliesslich unabhängig qualifizierte erwachsene Fachperson; Freigaben: Owner.

## 2. Entschiedene Punkte (übernommen, nicht erneut geöffnet)

| Nr. | Entscheidung | Quelle |
|---|---|---|
| D-1 | Gemeinsame dokumentarische Evidenzgrundlage #32/#33; Anrechnung auf beide Issues nur bei tatsächlich erfüllten Kriterien (**kriterienspezifisch**, Q-4 entschieden); separate Abschlussbewertung je Issue | Auftrag PR #229 |
| D-2 | Ziel ist eine aktuelle, für den vorgesehenen Scope vollständig qualifizierte Firmwarebasis; das historische Image (`6f4da64`, `ba804988…`) und seine Hashbindung bleiben **historische Evidenz, nicht Zielstand**; kein neuer Build | Auftrag PR #229 |
| D-3 | Keine Wiederholung bestandener Einzeltests ohne Befund; K6/K7 verpflichtend; keine Änderung bestehender Sicherheitsvoraussetzungen oder Gates | Auftrag PR #229 |
| D-4 | V1: E2 = Option A, D0, F1, F2 gelten; nicht erneut geöffnet | [Schnitt-3-Plan Rev. 2](issue-35-schnitt3-v1-enforcement-plan.md) §4, §8 |
| D-5 | Ownerpräferenz einer gemeinsamen Kampagne ist dokumentiert; sie ist **keine Freigabe** und lässt keine Sicherheitsvoraussetzung entfallen; die Stufenfolge C1 vor C2 bleibt ohne separat fachlich qualifizierte Vertragsrevision unverändert | [Trial-Plan §8](r1-sensor-display-and-control-trial-plan.md), [Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md) |

## 3. Kanonisches Evidenzdokument und Dokumentationsdelta (S1–S3, revidiert)

**Gemeinsame Referenz** ist das bestehende [Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md) (K1–K8, Ebenen (a)/(b)/(c), §7 Ergebnis, §8 Journal; Evidence-Eigentum
laut [Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md): `HW-R1-C1` #32, `HW-R1-C2` #33). Begründung: es ist das einzige bestehende Dokument, das externe
Evidenz je Kriterium bindet und auswertet; `ACTUATOR_TIMING`/`ACCEPTANCE_TESTS`/Trial-Plan bleiben die normativen Quellen. Es entsteht **keine Matrixkopie** und kein neues
Dokument; der neue Abschnitt enthält je Zeile nur Kennung, Verweis auf die normative Quelle und die fünf Zuordnungsfelder (Herkunft, Status, tatsächliche Abdeckung, verbleibende Lücke,
owning Issue mit Mit-Konsument).

| Schnitt | Inhalt (nach Planfreigabe) | Datei |
|---|---|---|
| S1 | Neuer Abschnitt „§9 Gemeinsame Evidenzzuordnung #32/#33“ mit den Zeilen aus §4 dieses Plans; Kopfzeile des Gatepakets nennt die gemeinsame Rolle; kein Kriterientext wird kopiert; K8 bleibt Sicherheitsvoraussetzung des C1-Vertrags | `docs/audits/R1_C1_GATE_PACKAGE.md` |
| S2 | Artefaktbindung im Gatepaket zweiteilig (Regeln in §7 dieses Plans): **§1 bleibt unverändert als historische Bindung** (Source `6f4da64`, App-SHA `ba804988…`, Builder-Nachweis, Prüfungen, `G-T` für diesen Hash `NOT_GRANTED`); ein neuer, klar getrennter **§1a „Zielbindung“** führt die Zielreferenz für künftige Evidenz, zunächst `UNBOUND` (kein Hash, kein Source-Stand, `G-T` für die Zielbindung `NOT_GRANTED`). Die aktiven Verweise werden auf „die jeweils gültige Zielbindung (§1a)“ umgestellt: §5.3 **E6**, die Bindungsregel im Kopf von §3 (`NOT_BOUND`), §5.1/E1 (Wertersatz bedeutet neue Zielbindung), §7 Ergebnisfeld „Übereinstimmung mit §1“ (neu: „mit der gültigen Zielbindung §1a; Evidence zum historischen Image getrennt unter §1 geführt“), §8 (Journalregel `NOT_BOUND`). Historische Aussagen (Kopf, §1-Tabelle, §7-Sichtung, J0–J2) und alle Hashes bleiben wörtlich erhalten. Kein neues Dokument, kein Build, keine Gateänderung | dieselbe Datei |
| S3 | Je ein Verweis in den Zeilen `HW-R1-C1`/`HW-R1-C2` (Zeilenstatus unverändert); Roadmap-Verweis | `docs/ACCEPTANCE_TESTS.md`, `docs/ROADMAP.md` |

Prüfung: Markdown-only (`git diff --check`, `scripts/check_secrets.py`, Linkprüfung); Pre-Ready nur auf Owneranweisung (erwartet `NOT_REQUIRED_MARKDOWN_ONLY`).

## 4. Zuordnung je Kriterium (Inhalt von S1)

Status ist der heutige Stand; alle realen Nachweise sind `NOT_RUN`, wenn nicht anders vermerkt. „Abdeckung“ nennt nur das tatsächlich Belegte (Ebene a berechnet, b digital/Host, c real extern).
Eine Mit-Konsumierung ist nur dort eingetragen, wo ein Kriterium **beider** Issues inhaltlich enthält; ob ein künftiger Nachweis sie erfüllt, entscheidet seine Auswertung, nicht diese Tabelle.

### 4.1 C1-Kriterien (Quelle: Gatepaket §3, Trial-Plan §8, `HW-R1-C1`)

| ID | Herkunft | Status / tatsächliche Abdeckung | Verbleibende Lücke | owning (Mit-Konsument) |
|---|---|---|---|---|
| K1 | Trial-Plan §6/§8 | b: SIM-R1-S2, SIM-R1-S3-S5 | c: tatsächlicher Parameterstand und Parameterprotokoll | #32 (#35 bestätigt G-P1-Stand) |
| K2 | Trial-Plan §8 | b: SIM-218-01; a nur `drv=unconfirmed` | c nur über K3–K5 | #32 (#33 über `HW-33-05`) |
| K3 | Trial-Plan §8 | b: SIM-218-01; real nur Einzelkanal `HW-32-04` (`PASS`, nicht wiederholen) | c: Innenlüfter im Regelablauf | #32 |
| K4 | Trial-Plan §8 | b: SIM-218-01; real nur Einzelkanal `HW-32-05` (`PASS`, nicht wiederholen) | c: Außenlüfter im Regelablauf | #32 |
| K5 | Trial-Plan §8/§9 | b: SIM-218-01; V2-Integrationstests F1/F3 (`test_v2_p1`, `test_v2_p3`, Befundbericht §8.3; Host/Mock) | c: Beginn/Ende des Nachlaufs bei Stop; **Abschlusskriterium #32** | #32 (#33: Nachlauf bei Sicherheitsabschaltung `HW-33-04`) |
| K6 | Trial-Plan §8 (**verpflichtend**) | b: SIM-218-02, SIM-R1-S3-S5; #190-Sensorverlust `PASS` auf Sensorebene | c: fail-closed bei Sensorverlust im Regelablauf | #32 (#33: „Sensorentfernung“ in `HW-33-04`) |
| K7 | Trial-Plan §7/§8 (**verpflichtend**) | b: SIM-R1-S6; M3-Anzeige/Ack digital (SIM-35-05..07) | c: Trip, Fault `0x0601`, Verhalten nach Trip | #32 (#33: Sicherheitsabschaltung, C2-Vorbedingung (b)) |
| K8 | Gatepaket §3 | **Sicherheitsvoraussetzung** des C1-Vertrags (Leistungspfad stromlos), kein Funktionskriterium; keine Anrechnung als erfüllt | c: ausschliesslich externe Bestätigung der Fachperson | #32 |

### 4.2 C2-Vorbedingungen und Gates (Quelle: Trial-Plan §8)

| ID | Status / Abdeckung | Verbleibende Lücke | owning |
|---|---|---|---|
| (a) unabhängige Schutzebene | `NOT_VERIFIED` | Sicherung, Temperatursicherung, Kühlkörper/Lüfter, Stromlosschalten: externe Bestätigung | #33 (#34) |
| (b) Firmware-Cutoff S6 | b: SIM-R1-S6; Grenzen nicht freigegeben | Grenzen (`G-P2`, #35) | #35 (#33) |
| (c) manuelle Überwachung | offen | konkrete Messstelle/Trennmöglichkeit | #33 |
| (d) Außenlüfter + Adapterinterlock | Teil 1: `HW-32-05` `PASS`; Adapterinterlock auf Command-/GPIO-Ebene: Host (SIM-33-01/-02) | Nachweis des Interlocks nach Trial-Plan §8 prüfen | #33 (#32) |
| G-Kette | `G-P1`, `G-T`, `G-C1`, `G-P2`, `G-C2` `NOT_GRANTED` | Ownerfreigaben, je Image-Hash | Owner |

### 4.3 `HW-32-01/-02/-03` (Q-3 geprüft gegen `ACCEPTANCE_TESTS`, [Boot-Diagnose-Evidence](../audits/ISSUE32_BOOT_DIAGNOSIS_EVIDENCE.md), Trial-Plan §9)

Die Zeilen sind nicht mit der Wiederholung von `HW-32-04/-05` zu verwechseln; Trial-Plan §9 und der #32-Status führen für den fachlichen Abschluss nur Lüfterfunktion und
Außenlüfter-Nachlauf (C1) als Kriterium.

| ID | Kanonischer Zeileninhalt | Tatsächliche Abdeckung | Verbleibende Lücke / Einordnung |
|---|---|---|---|
| `HW-32-01` | Polaritätsbestimmung je Kanal, sichere Last; `NOT_RUN` | SSOT `ActiveHigh` für GPIO16 auf Ownerfreigabe (`34527abf…`); `HW-32-04` (OUT1, OUT4) und `HW-32-05` (OUT2) beobachten AUS→EIN→AUS; OUT3 Summer `NOT_REQUIRED_R1`; keine elektrische Pegelmessung | Zeilenstatus bleibt `NOT_RUN`: materiell für die in R1 genutzten Kanäle OUT1/OUT2 funktional belegt, formal je Kanal inkl. OUT3/OUT4-Zeilenvertrag nicht geschlossen; **kein Abschlusskriterium nach §9, bei der Abschlussbewertung #32 mit Status auszuweisen**, keine Umetikettierung |
| `HW-32-02` | Boot/Reset/Brownout vor und nach `app_main`; `NOT_RUN` (abhängig von `external_bias`, `TBD_BOARD_CIRCUIT`) | historischer Befund: Lüfter liefen bei gehaltenem EN-Reset (**FAIL, historisch**); Owner akzeptiert für R1 am vorhandenen MOS-X4 das Restrisiko (`OWNER_ACCEPTED_DEVIATION`, kein PASS, kein Konformitätsnachweis) | bleibt `NOT_RUN`/historisch FAIL mit akzeptierter Abweichung; kein Abschlusskriterium nach §9; Ausweis bei Abschlussbewertung #32 |
| `HW-32-03` | Kanal-/Verbraucherzuordnung, Außenlüfter-Nachlauf bei Sicherheitsabschaltung; `NOT_RUN` | Zuordnung Innen-/Außenlüfter: Ownerbeobachtung `HW-32-04/-05`; Summerumfang `NOT_REQUIRED_R1` | Nachlauf bei Abschaltung über K5 (und K6/K7); owning #32 |

### 4.4 `HW-33-01` bis `-06` (einzeln; Quellen: `ACCEPTANCE_TESTS`, [#33-Plan](issue-33-bts7960-hbridge-plan.md) H1–H6, [Idle-Evidence](../audits/ISSUE33_BRIDGE_IDLE_EVIDENCE.md), Trial-Plan §9)

| ID | Inhalt | Tatsächliche Abdeckung | Offener Nachweis / Zuordnung |
|---|---|---|---|
| `HW-33-01` | Variante, 3,3-V-Logik, gemeinsame Masse, Enable, reale Polarität, reale Pulldowns | `NOT_RUN`. Funktionsindiz aus `HW-33-06` (Befehl → ±12 V) wird nicht angerechnet; Pegelmessung ist als `NOT_REQUIRED_WAIVED` geführt (#33), Variantenidentifikation und reale Pulldowns damit nicht erledigt | offen, #33; laut Trial-Plan §9 nur indirekt in C2 |
| `HW-33-02` | Boot/Reset/Brownout/Bootloader mit Richtungen und Enable aus | `NOT_RUN`. Ein Power-On-Boot im `HW-33-06`-Lauf ohne automatische Richtung; ≈ 0 V im hochohmigen Zustand ist kein Abschaltnachweis | offen, #33; **nicht** durch C0–C2 abgedeckt, kein legitim zugeordneter Restumfang |
| `HW-33-03` | Sicherung, Temperatursicherung, Kühlkörper, Pflichtsensoren, funktionsgeprüfter Außenlüfter | `NOT_RUN`. Teile: Außenlüfter `HW-32-05` `PASS`; Pflichtsensoren auf Sensorebene #190 | Sicherung/Temperatursicherung/Kühlkörper offen = C2-Vorbedingung (a); #33 |
| `HW-33-04` | begrenzte Servicepulse, Abbruch, Nachlauf, Mindest-Auszeit/Totzeit, Sensorentfernung | `NOT_RUN`; digital Planner-Logik (Host) | bestromt (C2) nötig; C1 (stromlos) deckt nur Anforderungs-/Lüfterebene (K5/K6); #33 (#32 Mit-Konsument für Nachlauf/Sensorverlust) |
| `HW-33-05` | Release-Kette: Aktor-Gate `Allowed`, Komposition, Lüfterfehler nach oben | `NOT_RUN`; digital: Komposition #218/#219, M3 (FaultCode-Anzeige) | real: C1 für Lüfter-/Kettenebene teilweise, Peltier-Gate nur C2; **Zuordnung an die #36-Restmatrix ist bisher nicht erfolgt**; #33 |
| `HW-33-06` | unbelasteter Richtungstest | `PASS` (nicht wiederholen); keine Ableitung auf Last/Thermik/Abschalt-Sicherheit | – |

Nichts davon ist `PASS` oder entbehrlich markiert. `REAL_PELTIER_TEST=NOT_RUN`.

## 5. V1 als verbindliche C2-Abhängigkeit (gegen Abhängigkeitsplan Ü5/Ü6 und Schnitt-3-Plan Rev. 2)

**Abgleich:** Die V1-Anforderung der SSOT gilt für den bestromten Betrieb und ist bis zum Abschluss von Ü5 nicht erfüllt; **Ü6 (G-P2) setzt Ü5 für V1 voraus** ([Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md)). Ü5 ist
**kein** Vorgänger von Ü3/Ü4 (C1 stromlos). Rev. 1 führte V1 bei C2 nur als „gilt für bestromten Betrieb“; korrekt ist: **V1 ist verbindlicher Vorgänger von `G-P2`/C2**, nicht von C1.

| Gegenstand | bereits normativ entschieden | Vertragsentscheidung erforderlich | fachliche Sicherheitsbeurteilung (Fachperson) |
|---|---|---|---|
| Existenz firmwarefester Grenzen | **ja**: verbindliche SSOT-Anforderung, „nur verschärfbar“ ([SPECIFICATION_REVIEW](../SPECIFICATION_REVIEW.md), [ACTUATOR_TIMING](../ACTUATOR_TIMING.md)); Lockerung nur als eigener Ownerentscheid | nein | – |
| Umgang mit gespeicherten Werten | **ja**: E2 = Option A (strikt auch beim Laden, keine Legacy-Klassifikation, keine Migration) | nein | – |
| Polaritäts-Totzeit | **Untergrenze** (SSOT-Wortlaut) | nein | Zahl und Begründung (E1/OE1) |
| Mindest-Auszeit | ACTUATOR_TIMING „Beziehungen“ nennt für Mindest-Auszeit und Totzeit gemeinsam firmwarefeste **Untergrenzen**; der Schnitt-3-Plan führt Mindest-Aus ohne Richtung. **Dokumentationsbeobachtung an #35 (Abgleich der Anlage A.1), keine Wiederöffnung** | bei Abweichung zwischen beiden Quellen: Klarstellung durch #35 | Zahl (E1/OE1) |
| Mindest-Einschaltzeit | nur „innerhalb firmwarefester Grenzen“, keine Richtung | **Grenzart** (Unter-/Obergrenze/beide) | Zahl (E1/OE1) |
| Schaltfenster | Unter- **und** Obergrenze (kein hochfrequentes PWM, freigegebener Bereich); in den Umfang aufgenommen (Schnitt-3-Plan §3.1) | nein | Zahlen (E1/OE1) |
| Außenlüfter-Nachlauf | Mindest- **und** Maximalgrenze verbindlich | nein | Zahlen und thermische Begründung |
| Innenlüfter-Nachlauf | `0` zulässig; „zulässiger Einstellbereich … `TBD_COMMISSIONING`“, nicht als „firmwarefest“ bezeichnet | **ob** der Einstellbereich eine firmwarefeste Grenze im Sinn von V1 ist (Obergrenze; Zulässigkeit von `0`) | Zahl, falls Grenze besteht |
| Impulsakkumulator | „feste Obergrenze, nicht unbegrenzt wachsend“; Zahl `TBD_COMMISSIONING` | **Lesart** L1/L2/L3 ([Anlage A.2](issue-35-schnitt3-v1-enforcement-plan.md)); Vertrag #35, Safety-Anteil #36 | Zahl |
| Zahlenwerte E1/OE1 | – (Owner, fachlich qualifiziert) | – | Zahlen und Sicherheitsbegründung |
| Umsetzung (Schnitt 3) | Plan Rev. 2 als Planungsgrundlage (D0) | **Umsetzungsfreigabe** nach E1/OE1 | – |

Keine Zahl, kein Grenzwert, keine Schutzkonfiguration, keine V1-Implementierung in #229.

## 6. M4/W5, V2 und B4

Quellen: [Befundbericht §7–§9](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md), [V2-Plan](issue-35-v2-contract-evidence-plan.md), [`SYSTEM_SAFETY_AND_RECOVERY`](../SYSTEM_SAFETY_AND_RECOVERY.md).
Alle genannten Punkte sind **offene Sicherheitsbefunde mit Gate-Relevanz**, keine optionalen Verbesserungen.

| Gegenstand | verbindliche Anforderung | nachgewiesene Erfüllung | offener Nachweis | tatsächlicher Vorgänger |
|---|---|---|---|---|
| W1–W4 / V2 (Request-Watchdog, Fehlerweitergabe) | W1–W5 verbindlich (W6 nur Zeiten/Zähler) | Host/Mock (Befundbericht §8.3, §9): Peltier AUS, Brücke AUS, Außenlüfter-Nachlauf in F1/F3, Latch/Reset auf Planner-/Interlock-Ebene; Anzeige, Ack je Code und Nachvollziehbarkeit digital geschlossen (#227, SIM-35-05..07) | **die Restnachweise stehen einzeln in der folgenden Tabelle** (keine Verkürzung, keine Erledigtmeldung) | Ü5 nennt V2 „nur bei konkretem Befund“; Ü6 nennt nur V1; die Lücken sind in G-P1 §5a bei der Gate-Entscheidung offen auszuweisen; Vorgängerstatus der V2-Restlücken gegenüber `G-P2` **nicht belegt** |
| M4 / W5 (unabhängige Überwachung) | W5 verbindlich: getrennte Überwachung von Sensorerfassung, Regelaufgabe, Sicherheits-/Fehleraufgabe, Aktor-Watchdog, Persistenz, Hauptsystem/Task-Watchdog | Aktor-Watchdog vorhanden; Effektivkonfiguration (Befundbericht §8.4): Task-Watchdog 5 s mit Idle-Tasks, `CONFIG_ESP_TASK_WDT_PANIC` unset, Interrupt-Watchdog 300 ms, Bootloader-Watchdog 9000 ms (ESP-IDF-Voreinstellung, nicht versioniert gesetzt) | Abdeckung von W5 insgesamt nicht nachgewiesen; Reaktion bei blockierter Hauptschleife `NOT_RUN` | **weder als Vorgänger von C1/C2 belegt noch ausgeschlossen**; Entscheidung, ob W5 vor `G-C2` erfüllt sein muss: Owner mit Fachperson |
| B4 (produktiver Fault-Reset/Rearm) | SSOT: Reset nur explizit (#23), kein stilles Löschen | Planner-/Interlock-Ebene (`darf`, nicht `muss`); **kein produktiver Aufrufer** | produktiver Rücksetzpfad | **nicht** als Vorgänger von C1 belegt (K7 verlangt nach Trial-Plan §7 Neustart plus erneutes `thermal set`); für C2/Produktbetrieb Vorgängerstatus **unbelegt**; geführt in #35/#36, nicht als Nachfolger erklärt |

**V2-Restnachweise nach Befundreferenz** (Stand [Befundbericht §9.3](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#93-stand-nach-merge-von-pr-227) auf §8.3/§8.5; [V2-Plan Rev. 2](issue-35-v2-contract-evidence-plan.md) §3–§4; keine neue Vollmatrix, keine neuen Kriterien):

| Nr. | Restnachweis | Befundreferenz | Art | Zuständig |
|---|---|---|---|---|
| V2-1 | **F2:** Feedback `Rejected` **und** unveränderte laufende Basis in der integrierten Kette (Planner-Ebene belegt, Kette nicht) | §9.3; V2-Plan §5 P2 (bedingt machbar) | digitale Nachweislücke | Builder/Reviewer, owning #35 |
| V2-2 | Kette Planner-Feedback → Integralsperre im Watchdog-Fall (Reglerebene belegt) | §8.3 W1, §9.3 | digitale Nachweislücke | Builder/Reviewer, #35 |
| V2-3 | Akkumulator verwerfen im integrierten Aufbau (Planner-Ebene belegt) | §8.3 W1, §9.3 | digitale Nachweislücke | Builder/Reviewer, #35 |
| V2-4 | **Erneuter Boot nach Trip: nur teilweise belegt** (Host-Neuaufbau startet fail-closed, SIM-35-06); Boot am Gerät `NOT_RUN` | §9.3 | digital teilweise; real offen | Builder/Reviewer (digital), Fachperson/extern (real) |
| V2-5 | Auslösbarkeit/Erreichbarkeit von F3 im Produktpfad (Auslöserouten R-a bis R-c; sonst Befund zur Erreichbarkeit, Mechanismustest als Grenze) | V2-Plan §5, Befundbericht §8.2 | digitale Nachweislücke/Befund | Builder/Reviewer, #35 |
| V2-6 | Effektivkonfiguration je Profil aus einem an den jeweiligen HEAD gebundenen Build | V2-Plan „Offene Folgearbeit“, §8.4 (gebunden an #226-HEAD) | digitale Nachweislücke | Builder, #35 |
| V2-7 | Latenzgröße R-a (Klasse C3) und Einfluss langsamer Schleifenarbeit auf W3 | §8.3 W3, §9.3 | Messgröße, Endrevision Ü8 | #35/#34; Eignung Fachperson |
| V2-8 | Reset-Aufrufer fehlt produktiv (T4) | §8.3 „W2 Reset nur explizit“ | Beobachtung → B4 | #35/#36 (siehe B4) |
| V2-9 | **DV3:** Erkennungsdauer, Rolle des Sensorzyklus (W4); „der Zeitraum erkennt rechtzeitig“ | V2-Plan §4, §8.3 W4 | fachlich offen | Fachperson (Zahlen nur über Owner/E1-Pfad, keine angenommenen Werte) |
| V2-10 | **Offene Fehlerstrategie** Innenlüfter (Phase 8B/8C), Eignung der Reaktionen und des Peltier-Aus-Pfads, reale Brückenwirkung, Eignung der unabhängigen Überwachung | §8.3 W1, §8.5 „Fachperson“ | fachliche Sicherheitsbeurteilung | qualifizierte erwachsene Fachperson |

Digitale Vertrags- und Nachweislücken (V2-1 bis V2-6) bewerten Builder/Reviewer des owning Issues #35; V2-7 bis V2-10 und jede Eignungs- und Sicherheitsbeurteilung liegen bei der Fachperson. Eine V2-Konformität insgesamt ist nicht belegt.

**M4 auf Dokumentationsebene** (Herstellerdokumentation [ESP-IDF v6.1 „Watchdogs“](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32/api-reference/system/wdts.html), in #229 nur gelesen; kein Entwurf):

| Mechanismus (laut Herstellerdokumentation) | kann grundsätzlich adressieren | Nachweis-/Vertragslücke im Projekt |
|---|---|---|
| Task-Watchdog: überwacht standardmässig die Idle-Tasks; weitere Tasks sind per Abonnement überwachbar; Voreinstellung bei Timeout: Warnung und Backtrace, Panic/Reset nur per `CONFIG_ESP_TASK_WDT_PANIC` | Hängen/Blockade einzelner Tasks (Sensor-, Regelaufgabe) sofern abonniert | im Repo keine Abonnements und kein versioniert gesetzter Modus (Befundbericht Z11/§8.4); Reaktion der Voreinstellung (nur Log) ist keine Sicherheitsreaktion |
| Interrupt-Watchdog (Panic, zweite Stufe Hard-Reset) | lang gesperrte Interrupts/Scheduler | erkennt keine logische Blockade der Regelschleife bei laufendem Scheduler |
| RTC-/Bootloader-Watchdog (Boot bis zur Hauptfunktion) | Hänger vor `app_main` | keine Aussage zur Laufzeit der Regelung |
| Reset als Reaktion | definierter Neustart, fail-closed Boot | **Vertragsfrage:** SYSTEM_SAFETY („kein automatischer Neustart als erste Reaktion; Peltier sofort AUS zuerst“) gegen reset-basierte Reaktion; **Ausgangszustand während des Resets**: Herstellerdokumentation enthält dazu keine Aussage; im Projekt `HW-33-02` offen und historischer Reset-FAIL der Lüfter (Owner-Abweichung) |

Es wird keine Konfiguration oder Implementierung entworfen. Ob und wie W5 erfüllt wird, ist ein eigener #35-Schnitt mit eigenem Plan; diese Planrevision referenziert ihn nur.

## 7. Artefakt- und Evidenzfragen (E-1 bis E-4)

| Nr. | Auflösung |
|---|---|
| E-1/E-4 | **Aufgelöst durch D-2.** Zwei getrennte Bindungen im Gatepaket: **§1 historische Bindung** (`6f4da64`/`ba804988…`; Evidenz mit diesem Hash bleibt als historische Evidenz lesbar, wird weder überschrieben noch für ungültig erklärt, ist aber **nicht** Zielstand) und **§1a Zielbindung** (zunächst `UNBOUND`, `TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK`). Die Zielbindung wird erst nach Abschluss der dafür erforderlichen Softwarearbeiten durch den Owner gesetzt (Source-Stand, App-SHA-256, Builder-Nachweis); bis dahin gibt es **keine** gültige Bindung für neue Evidenz, und aktive Verweise (E6, `NOT_BOUND`, Ergebnisfeld „Übereinstimmung“) zeigen auf §1a, nicht auf §1. Evidenz, die an keine gültige Zielbindung gebunden ist, wird `NOT_BOUND` geführt; Evidenz zum historischen Image wird getrennt als historisch ausgewiesen. Ein neuer Hash bedeutet neues `G-T`; das historische `G-T` bleibt `NOT_GRANTED`. |
| E-2 | **Technische Zuordnung** (nach Code-Diff `6f4da64..main`): `R1_TRIAL_CHAIN` Feld `age=` ist seither `a=` (gleiche Größe: Alter der Beobachtung); neu `f=%04X` (Maske der im Tick beobachteten Fehlerursachen; ihr Fehlen im alten Format heisst „nicht erfasst“, nicht „keine Ursache“). Übrige Felder und Semantik (`drv=unconfirmed`, Gate vor Planner, `state=overflow`) unverändert. Regel: Logs werden mit dem Schlüssel ihres Image-Hashs gelesen; kein Mischen. Eintrag in S2. |
| E-3 | **Trennung:** *digital/Builder:* Hashbindung `6f4da64`, Ressourcenvergleich Trial `6f4da64`→`bcdaa46` (App +2 848 B, DRAM/IRAM unverändert, `app_main`-Frame 9 232→9 312 B, Befundbericht §9.2), Pre-Ready PASS auf `6b8f24a`. *Offen/real (`NOT_RUN`):* Stackreserve am Gerät, Heap, Verhalten unter Last, jeder Gerätenachweis. Die Builderwerte gelten für den damaligen Stand, nicht für den künftigen Zielstand. |

## 8. Abschlussbewertung je Issue (dokumentierte Kriterien, keine Freigabe, kein Abschluss)

- **#32.** Dokumentiertes Abschlusskriterium (Issue-Status, Trial-Plan §9): nachgewiesene produktive Lüfterfunktion und Außenlüfter-Nachlauf im integrierten Regelversuch (K3–K5, Ebene c); Voraussetzungen K1/K2; K6/K7 verpflichtend; K8 Sicherheitsvoraussetzung. `HW-32-04/-05` übernommen, `HW-32-01/-02` mit Status auszuweisen (§4.3), Summer `NOT_REQUIRED_R1`. Heute alles `NOT_RUN`, #32 offen.
- **#33.** `HW-33-06` `PASS` bleibt; offen bis das reale sichere C2-Mindestpaket belegt oder der Restumfang legitim der #36-Restmatrix zugeordnet ist (§4.4); dazu `HW-33-01..05`, C2-Vorbedingungen (a)–(d), `G-P2`/`G-C2`, **V1 als Vorgänger von `G-P2`** (§5). Heute `C2=BLOCKED`, #33 offen.
- **Gemeinsam nur kriterienspezifisch:** wo ein Nachweis beide Issues betrifft (K5, K6, K7; `HW-33-04/-05`), wird er je Issue gegen dessen Kriterium bewertet; ein Nachweis aus stromlosem C1 ersetzt keinen bestromten Nachweis.

## 9. Abschliessende Liste tatsächlich offener Entscheidungen und Nachweise

Entscheidungsvorlage für die unabhängige Fachperson (O-1, O-2 bis O-5, O-7 bis O-9; unbeantwortet, keine Statusänderung der Punkte): [Gatepaket C1 §10](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a).

| Nr. | Offen (Entscheidung oder fehlender Nachweis) | Zuständig | Kanonische Quelle |
|---|---|---|---|
| O-1 | **Ausschliesslich** eine mögliche Vertragsrevision (gemeinsame Kampagne, Stufenfolge, Anrechenbarkeit bestromter Evidenz; Q-1/Q-2, externe Vertrags-/Sicherheitsbeurteilung); aus der offenen Frage folgt keine neue Abhängigkeit | unabhängig qualifizierte Fachperson, dann Owner | Trial-Plan §8, Abhängigkeitsplan §4 |
| O-2 | E1/OE1: Zahlen und Sicherheitsbegründung der V1-Grenzen | Owner, fachlich qualifiziert | Schnitt-3-Plan §4, Anlage A.3 |
| O-3 | Grenzart der Mindest-Einschaltzeit; Bestätigung der Untergrenze bei Mindest-Auszeit (Quellenabgleich) | Owner / #35 | ACTUATOR_TIMING, Schnitt-3-Plan §3.1 |
| O-4 | Innenlüfter-Nachlauf: firmwarefeste Grenze ja/nein | Owner / #35 | ACTUATOR_TIMING „Innenlüfter und Nachlauf“, Anlage A.1 |
| O-5 | Impulsakkumulator: Lesart L1/L2/L3 | Owner / #35 (#36) | Anlage A.2 |
| O-6 | Umsetzungsfreigabe Schnitt 3 (V1); eigener PR auf `main` | Owner | Schnitt-3-Plan §8 |
| O-7 | W5/M4: Erfüllungsplan, Reaktionsvertrag (Reset vs. kein automatischer Neustart), Ausgangszustand im Reset, Vorgängerstatus gegenüber `G-C2` | Owner mit Fachperson, eigener #35-Plan | SYSTEM_SAFETY, Befundbericht §7–§8.4 |
| O-8 | V2-Restnachweise V2-1 bis V2-10 (§6): digitale Lücken V2-1 bis V2-6 (u. a. F2 mit unveränderter laufender Basis, teilweiser Neustart nach Trip) | Builder/Reviewer, owning #35; V2-7 bis V2-10 (Latenz C3, DV3, Fehlerstrategie, Eignung) Fachperson | Befundbericht §8.3–§8.5, §9.3; V2-Plan §3–§4 |
| O-9 | B4: produktiver Rücksetzpfad und seine Vorgängerrolle | Owner / #35, #36 | Trial-Plan §7, Abhängigkeitsplan B4 |
| O-10 | Bestimmung des Zielimages nach Abschluss der Softwarearbeiten | Owner | D-2, §7 |
| O-11 | Werte E1–E4 (G-P1), `G-T` je Hash, `G-C1`, `G-P2`, `G-C2`, externe Bestätigungen (K8, Aufbau, C2 (a)–(d)) | Owner / Fachperson | G-P1-Grundlage, Gatepaket §4/§5.3, Trial-Plan §8 |
| O-12 | Externe Nachweise K1–K7, `HW-33-01..05`, `REAL_PELTIER_TEST` | Fachperson (extern) | §4 |

**Entfallen als Ownerfragen:** Q-3 (§4.3 aufgelöst), Q-4 (entschieden), E-1/E-4 (§7), E-2 (§7, technische Zuordnung), E-3 (§7).

## 10. Nächster Softwarekandidat

Nach gültigem Vertrag ([Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md): Ü5 ist Vorgänger von Ü6; Ü5 ist **kein** Vorgänger von Ü3/Ü4; vgl. §5 dieses Plans) ist
**#35 Schnitt 3 (V1)** nach [Plan Rev. 2](issue-35-schnitt3-v1-enforcement-plan.md) der nächste Softwarekandidat als **Vorgänger von `G-P2`/C2**, nicht von C1; er ist blockiert durch O-2 und O-6.
Für W5/M4 ist ein **eigener #35-Plan** erforderlich (O-7); sein Vorgängerstatus gegenüber `G-C2` ist nicht belegt und wird nicht angenommen. Beides eigene PRs auf `main`, nicht in #229.
Aus O-1 wird keine Abhängigkeit abgeleitet; solange keine Vertragsrevision erfolgt ist, gilt die bestehende Stufenfolge.

## 11. Risiken

Missdeutung als Freigabe (Statuszeilen in jedem Schnitt, Zuordnung nie als `PASS`); Parallel-SSOT (nur Verweise im Gatepaket); Format-Drift alt/neu (§7, Schlüssel je Hash);
Scope-Drift in Parameter, Watchdog-Design oder Anleitungen (ausgeschlossen); Quellwiderspruch Mindest-Auszeit-Richtung (als Beobachtung an #35, nicht still aufgelöst).
Rückfall: Branch verwerfen, keine Wirkung auf Code oder Gates.
