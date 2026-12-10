# #234 – R1: Entscheidungsvorlage C1/C2 für die Fachperson (Plan, Revision 2)

Auftrag: „R1 – Anschluss an PR #229 / Issue #35“. Basis: `main` `67b79516ad818e2fabb7d44adf816309fc0285ca` (nach PR #233). Anknüpfung (keine erneute Gesamtplanung, keine neue Kampagnenmatrix):
[Plan Rev. 2 #32/#33](issue-32-33-joint-commissioning-evidence-plan.md) (D-5, O-1 bis O-12), [Gatepaket C1 §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233),
[#35-Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md). Revision 2 setzt das Plankorrekturdelta Rev. 1 (Review-HEAD `b964b0602e43d45130ce5bae27af19fe737272b4`: B1, F-1, F-2, Präzisierung A.6) und den Nachtrag „Ownerentscheide zu Plan Rev. 1“ um; der Nachtrag ist keine Umsetzungs-, Parameter- oder Hardwarefreigabe. Dieser Plan-PR enthält den Roadmap-Sync nach #233 und die Entscheidungsvorlage (Anlage A); er ändert keine Anforderung.

```text
PLAN_APPROVED=NO   IMPLEMENTATION_GO=PENDING   VALUES_PROPOSED=NONE   CONTRACT_RELAXATION=NONE
V1_SCHNITT3=NOT_STARTED (blockiert: O-2 bis O-5, O-6)   W5_M4=SEPARATE_PLAN_REQUIRED
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   G-P1/G-T/G-C1/G-P2/G-C2=NOT_GRANTED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Ziel und Nicht-Ziele

**Ziel:** (1) Roadmap nach #233 synchronisieren, Abschlussstand #232 ausweisen, #230 mit offener Upgrade-Qualifikation und Vertragsabweichung offen führen. (2) Die noch erforderlichen fachlichen Entscheidungen
O-1, O-2 bis O-5, O-7, O-8, O-9 kompakt so vorlegen, dass eine qualifizierte erwachsene Fachperson sie unabhängig beurteilen kann (Anlage A). (3) V1-Schnitt 3 und W5/M4 sauber an ihre Voraussetzungen binden.

**Nicht-Ziele:** keine Werte, Vorschläge oder Empfehlungen zu Grenzen; keine Geräteaktion, keine Hardware-Testanleitung; keine Vertragslockerung, keine Freigabe, kein Wiederöffnen getroffener Entscheide; keine V1-/W5-/M4-Umsetzung;
keine Zielbindung; keine Behandlung der #230-Qualifikation (nur getrennt ausgewiesen); D-1 (`mdns`), #177, Produktcode.

## 2. Verifizierte Ausgangslage (Live, 2026-12-10)

- PR #233 gemergt (`67b7951`), Independent Review `PASS`, `pre-ready/local=success` auf `fcda2dc` (`NOT_REQUIRED_MARKDOWN_ONLY`). Issue #232 und #230 sind `OPEN` (Schliessen beim Owner).
- Plan Rev. 2 #32/#33 und Gatepaket §9 sind gemergt; `C1=NOT_RUN`, `C2=BLOCKED`, alle Gates `NOT_GRANTED`.
- Befund: O-1 verweist auf „Q-1/Q-2“; diese Kennungen sind im Repository nirgends ausgeführt (Volltextsuche). Sie gelten als **historische Referenzlücke** und werden nicht als neue Fragen rekonstruiert; Anlage A.1 stützt sich auf den tatsächlichen Wortlaut von O-1, D-5, Trial-Plan §8 und Abhängigkeitsplan §4 (Ownerentscheid F-2).

## 3. Übernommene Entscheide (nicht erneut geöffnet)

D-1 bis D-5 (Plan Rev. 2 §2), E2 = Option A, D0, F1 (keine zusätzlichen vorgelagerten Tests), F2, E-1 bis E-4 (aufgelöst), `HW-33-06` `PASS` (nicht wiederholen), `HW-32-04/-05` `PASS` (nicht wiederholen),
Q-3/Q-4 entfallen/entschieden, M3 digital geschlossen (#227), Ü5 ist kein Vorgänger von C1.

**Ownerentscheide zu Rev. 1 (Nachtrag, ausdrücklich genehmigt):** F-1 Vorlage im bestehenden Gatepaket C1 §10 ohne dauerhaft gepflegte Kopie; F-2 Anlage A.1 auf Basis von O-1, D-5 und den bestehenden Verträgen, Q-1/Q-2 als historische Referenzlücke; A.6 #230 organisatorisch in die gemeinsame C1/C2-Qualifikationskampagne eingeordnet, eigenständige Upgrade-Nachweise und bestehende Sicherheits- und Freigabebedingungen unverändert, keine vorweggenommene Anrechnung oder Zielbindung.

## 4. Umsetzung nach Freigabe der exakten Plan-SHA

| Schnitt | Inhalt | Nachweis |
|---|---|---|
| S1 | Anlage A als neuer §10 „Entscheidungsvorlage für die Fachperson“ im bestehenden [Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md) (F-1: kein neues Dokument, keine Matrixkopie, **keine zweite dauerhaft gepflegte Vorlage**). Beim Verschieben werden relative Links angepasst (Anlage liegt in `docs/tasks/`, Gatepaket in `docs/audits/`, daher Präfixe `../tasks/`, `../`), und die Anlage in diesem Plan wird durch einen Verweis auf §10 ersetzt, der die freigegebene Plan-SHA nennt (der freigegebene Wortlaut bleibt über diese SHA in der Git-Historie nachvollziehbar) | Wortlautvergleich freigegebene Anlage (Plan-SHA) ↔ §10 ausser Linkpräfixen, im PR-Nachweis; Linkprüfung |
| S2 | Je ein Verweis in Plan Rev. 2 §9 (Kopfzeile der Tabelle) und `docs/ROADMAP.md`; keine Statusänderung der O-Punkte | Linkprüfung |
| S3 | Anpassung der Roadmap nur, wenn der Owner Antworten liefert (dann Ownerentscheid-Eintrag, kein Agentenentscheid) | – |

Markdown-only: `git diff --check`, `scripts/check_secrets.py`, Linkprüfung. Kein Build, kein Gerät. Independent Review, dann Pre-Ready nur auf Owneranweisung (erwartet `NOT_REQUIRED_MARKDOWN_ONLY`).

## 5. Abgrenzung V1-Schnitt 3 und W5/M4 (keine Umsetzung in diesem PR)

- **V1-Schnitt 3** ([Plan Rev. 2](issue-35-schnitt3-v1-enforcement-plan.md)) bleibt ungestartet. Voraussetzungen: E1/OE1 (O-2, O-3, O-4, O-5) fachlich qualifiziert **und** ausdrückliche Umsetzungsfreigabe (O-6), eigener Draft-PR auf kanonischem `main`. V1 ist Vorgänger von `G-P2`/C2, nicht von C1.
- **W5/M4** bleibt ein eigener Planungsschnitt (O-7); sein Vorgängerstatus gegenüber `G-C2` ist weder belegt noch ausgeschlossen und wird nicht angenommen.
- **Bis dahin** nur dokumentarische Klärung. Die Antworten der Fachperson werden vom Owner übernommen und eingetragen; ohne Antwort bleibt der Punkt offen, es wird nichts angenommen.

## 6. Owner-Fragen und Risiken

| Nr. | Frage / Risiko | Zuständig |
|---|---|---|
| F-1 | **Entschieden (Owner):** Vorlage in Gatepaket C1 §10, ohne dauerhaft gepflegte Kopie (S1) | – |
| F-2 | **Entschieden (Owner):** Anlage A.1 auf Basis O-1/D-5/Verträge; Q-1/Q-2 historische Referenzlücke, nicht rekonstruiert | – |
| R-1 | Vorlage als Empfehlung oder Freigabe gelesen | Statuszeile, jede Zeile „keine Empfehlung“; Review-Fokus |
| R-2 | O-1 als neue Abhängigkeit missverstanden | Plan Rev. 2 §10: aus O-1 folgt keine Abhängigkeit; bestehende Stufenfolge gilt |
| R-3 | Organisatorische Einordnung von #230 als vorweggenommene Anrechnung, Zielbindung oder Gate-Erfüllung gelesen | A.6: eigenständige Gates, offene vertragsgebundene Abgrenzung |

Rückfall: Branch verwerfen, `main` unverändert.

---

## Anlage A – Entscheidungsvorlage für die unabhängige Fachperson (Stand 2026-12-10, nicht normativ)

**Rolle und Grenzen.** Die Vorlage benennt je Punkt Frage, bestehende Verträge und den heutigen Stand. **Sie enthält keinen Wert, keine Empfehlung, keine Freigabe und keine Geräte- oder Testanleitung.** Beurteilung, Zahlen und
Sicherheitsbegründung liefert ausschliesslich die Fachperson; der Owner übernimmt oder lehnt ab. Fehlt eine Antwort, bleibt der Punkt offen. Quellen sind verlinkt, nicht kopiert.

### A.0 Bereits entschieden (nicht erneut vorgelegt)

Siehe §3. Insbesondere gilt: gemeinsame Kampagne ist Ownerpräferenz, **keine Freigabe**; Anrechnung nur kriterienspezifisch; stromloser C1-Nachweis ersetzt keinen bestromten; keine Sicherheitsvoraussetzung entfällt;
Stufenfolge C1 vor C2 gilt unverändert, solange keine qualifiziert beurteilte Vertragsrevision vorliegt.

### A.1 O-1 – Vertragsfrage gemeinsame Kampagne (Gate-Relevanz: Stufenfolge, Anrechenbarkeit)

Basis: O-1, D-5 und die kanonischen Verträge. Die in O-1 genannten Kennungen „Q-1/Q-2“ sind eine **historische Referenzlücke** (im Repository nicht ausgeführt) und werden nicht als neue Fragen rekonstruiert.

| Teilfrage | Bestehender Vertrag / Stand | Zu beurteilen (Fachperson) |
|---|---|---|
| a) Ist eine Revision der **Stufenfolge** (C1 stromlos vor C2 bestromt) für eine gemeinsame Kampagne sicherheitstechnisch vertretbar, und unter welchen Bedingungen? | [Trial-Plan §8](r1-sensor-display-and-control-trial-plan.md) (C0→C1→C2, Gates je Stufe), [Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md) (Ü4 vor Ü6); gilt unverändert (D-5) | Ja/Nein mit Bedingungen oder „unverändert lassen“; Auswirkung auf C2-Vorbedingungen (a)–(d) |
| b) **Anrechenbarkeit bestromter Evidenz** aus einer gemeinsamen Kampagne auf #32 und #33 | kriterienspezifisch (D-1); Nachweise K5–K7 und `HW-33-04/-05` je Issue gegen dessen Kriterium ([Gatepaket §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233)) | ob und welche bestromten Nachweise überhaupt anrechenbar sind; Bedingungen |
| c) Folge für die Gates | `G-P2`/`G-C2` setzen Ü4 (C1) und V1 voraus; keine Gate-Änderung ohne Vertragsrevision | nur Aussage zur Verträglichkeit, kein Gate-Entscheid |

Ohne Revision: Status quo. Ein Antwortentwurf der Fachperson ist keine Vertragsänderung; erst der Owner setzt eine Revision per eigenem Plan um.

### A.2 O-2 bis O-5 – E1/OE1 für V1 (Gate-Relevanz: V1 ist Vorgänger von `G-P2`/C2, nicht von C1)

Quelle: [Schnitt-3-Plan Rev. 2](issue-35-schnitt3-v1-enforcement-plan.md) §3.1, Anlage A.1–A.3. Je Feld getrennt nach Untergrenze und Obergrenze; Eingabeformat nach A.3 (Grenze besteht ja/nein, Wert in ms, Begründung,
beurteilende Person und Datum, Verträglichkeit mit Mindest-Ein ≤ Schaltfenster, Kappe ≥ Mindest-Ein, 2^53).

| Nr. | Frage | Heutiger Vertrag | Offen für die Fachperson |
|---|---|---|---|
| O-2 | Zahlen und Sicherheitsbegründung für `polarityDeadTimeMillis` (Untergrenze verbindlich), `switchingWindowMillis` (Unter- und Obergrenze), `outerFanPostRunMillis` (Mindest- und Maximalgrenze), `minimumOnMillis`/`minimumOffMillis` | Existenz verbindlich („nur verschärft“), Zahlen `TBD_COMMISSIONING`, nie Laufzeitwert | Werte und Begründung; Messbasis (`HW-33-04` `NOT_RUN`) |
| O-3 | **Grenzart** der Mindest-Einschaltzeit (Unter-, Obergrenze oder beide); Bestätigung der Untergrenze für Mindest-Auszeit | `ACTUATOR_TIMING` nennt „innerhalb firmwarefester Grenzen“ ohne Richtung; „Beziehungen“ nennt für Mindest-Auszeit und Totzeit Untergrenzen, der Schnitt-3-Plan führt Mindest-Aus ohne Richtung (Dokumentationsbeobachtung) | Richtung je Feld; Quellenabgleich bestätigen oder Klarstellung an #35 |
| O-4 | Innenlüfter-Nachlauf: besteht eine **firmwarefeste Grenze** im Sinn von V1 (Obergrenze; Zulässigkeit von `0`)? | `0` zulässig; „zulässiger Einstellbereich“ `TBD_COMMISSIONING`, nicht „firmwarefest“ genannt; Fehlerstrategie Phase 8B/8C offen | ja/nein, Richtung, ggf. Wert und Begründung |
| O-5 | Impulsakkumulator-Kappe: Lesart **L1** (firmwarefeste Konstante, Parameter entfällt: Persistenz-/Parametervertrag ändert sich), **L2** (Serviceparameter mit firmwarefester Grenze, käme in §3.1), **L3** („fest“ = begrenzt; keine V1-Grenze) | „feste Obergrenze, nicht unbegrenzt wachsend“; Zahl `TBD_COMMISSIONING`; Vertrag #35, Safety-Anteil #36 | Lesart mit Begründung; bei L1/L2 Zahl |

**Nicht angefragt:** Zahlenvorschläge des Agenten. **Danach (nicht Teil dieses PR):** ausdrückliche Umsetzungsfreigabe O-6 durch den Owner; erst dann Schnitt 3 als eigener PR.

### A.3 O-7 – W5/M4 (unabhängige Überwachung; Gate-Relevanz: Vorgängerstatus gegenüber `G-C2` unbelegt)

Quellen: [Befundbericht §8.4](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md), Plan Rev. 2 §6, [`SYSTEM_SAFETY_AND_RECOVERY`](../SYSTEM_SAFETY_AND_RECOVERY.md) (Abschnitt „Software-Watchdogs und kein automatischer Neustart in #24-R1“).

**Heutiger Stand (digital, keine Eignungsaussage):** Aktor-Request-Watchdog vorhanden; Effektivkonfiguration beider Profile: Task-Watchdog 5 s mit Idle-Tasks, `CONFIG_ESP_TASK_WDT_PANIC` nicht gesetzt, Interrupt-Watchdog 300 ms,
Bootloader-Watchdog 9000 ms (ESP-IDF-Voreinstellung, nicht versioniert gesetzt). Abdeckung von W5 insgesamt nicht nachgewiesen; Reaktion bei blockierter Hauptschleife `NOT_RUN`.

| Teilfrage | Bestehender Vertrag | Zu beurteilen (Fachperson) |
|---|---|---|
| a) **Erfüllung, Eignung und Nachweise** je W5-Bereich. Die verbindliche Überwachung **aller sechs** Bereiche (Sensorerfassung, Regelaufgabe, Sicherheits-/Fehleraufgabe, Aktor-Watchdog, Persistenz, Hauptsystem/Task-Watchdog) steht **nicht** zur Auswahl; ihre Geltung ist durch Plan Rev. 2 #32/#33 §6 und `SYSTEM_SAFETY_AND_RECOVERY` festgelegt | W5 verbindlich für alle sechs Bereiche; Nachweisstand je Bereich siehe oben (Abdeckung insgesamt nicht nachgewiesen) | Beurteilung, wie und mit welchen Nachweisen jeder Bereich die bestehende Anforderung erfüllt und ob die Mechanismen dafür geeignet sind (Herstellerdokumentation); keine neue Anforderung, keine Lockerung, keine Konfiguration oder operative Anleitung |
| b) **Reaktionsvertrag:** definierter Reset oder kein automatischer Neustart als erste Reaktion | SYSTEM_SAFETY: „kein automatischer Neustart als erste Reaktion; Peltier sofort AUS zuerst“ | Reaktion und Reihenfolge; ob und wann Reset zulässig ist |
| c) **Ausgangszustand im Reset** | `HW-33-02` offen (`NOT_RUN`); historischer Reset-FAIL der Lüfter, Owner-akzeptierte Abweichung (kein PASS) | Beurteilung des Zustands, soweit für die Reaktion relevant |
| d) **Gate-Relevanz:** ist W5/M4 Vorgänger von `G-C2` (und von C1)? | weder belegt noch ausgeschlossen | Aussage mit Begründung; Entscheid beim Owner |

Folge: eigener #35-Plan (O-7); in diesem PR kein Entwurf, keine Konfiguration.

### A.4 O-8 – V2-Restnachweise (Gate-Relevanz: Vorgängerstatus gegenüber `G-P2` nicht belegt)

Quelle: Plan Rev. 2 §6 (V2-1 bis V2-10), [Befundbericht §9.3](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#93-stand-nach-merge-von-pr-227), [V2-Plan](issue-35-v2-contract-evidence-plan.md). Eine V2-Konformität insgesamt ist nicht belegt.

| Gruppe | Punkte | Zuständig | Für die Fachperson |
|---|---|---|---|
| digitale Nachweislücken | V2-1 bis V2-6 (u. a. F2 mit unveränderter laufender Basis, Integralsperre-Kette, Akkumulator integriert, Erreichbarkeit F3, Effektivkonfiguration je HEAD) | Builder/Reviewer, owning #35 (Softwaredelta nur mit eigener Freigabe) | nur Kenntnisnahme; **Frage:** welche dieser Lücken sind aus Sicht der Sicherheit Vorgänger von `G-P2` |
| teils real | V2-4 Boot nach Trip am Gerät (`NOT_RUN`) | Fachperson/extern | ob und wie nachzuweisen (ohne Testanleitung hier) |
| fachlich | V2-7 Latenz R-a (C3) und Einfluss auf W3, V2-9 DV3 Erkennungsdauer/Sensorzyklus (W4), V2-10 Fehlerstrategie Innenlüfter, Eignung der Reaktionen und des Peltier-Aus-Pfads, reale Brückenwirkung | Fachperson | Eignungsbeurteilung; Zahlen nur über den Owner-/E1-Pfad, keine angenommenen Werte |

### A.5 O-9 – B4 produktiver Rücksetzpfad (Gate-Relevanz: für C1 nicht Vorgänger belegt; für C2/Produktbetrieb unbelegt)

Quellen: Plan Rev. 2 §6, [Trial-Plan §7](r1-sensor-display-and-control-trial-plan.md), Abhängigkeitsplan B4. Stand: Reset nur explizit, kein stilles Löschen (#23); auf Planner-/Interlock-Ebene möglich („darf“, nicht „muss“), **kein produktiver Aufrufer**.

| Teilfrage | Zu beurteilen (Fachperson) |
|---|---|
| a) Unter welchen Bedingungen darf ein Rearm nach Watchdog-Latch oder Thermal-Trip im Produktbetrieb erfolgen (Auslöser, Berechtigung, Vorbedingungen)? | Anforderung, nicht Implementierung |
| b) **Vorgängerrolle** gegenüber C2 und Produktbetrieb; für C1 gilt nach Trial-Plan §7 Neustart plus erneutes `thermal set` | Aussage mit Begründung; Entscheid beim Owner (#35/#36) |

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
