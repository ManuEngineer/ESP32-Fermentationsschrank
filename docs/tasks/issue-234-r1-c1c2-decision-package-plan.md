# #234 – R1: Entscheidungsvorlage C1/C2 für die Fachperson (Plan, Revision 2)

Auftrag: „R1 – Anschluss an PR #229 / Issue #35“. Basis: `main` `67b79516ad818e2fabb7d44adf816309fc0285ca` (nach PR #233). Anknüpfung (keine erneute Gesamtplanung, keine neue Kampagnenmatrix):
[Plan Rev. 2 #32/#33](issue-32-33-joint-commissioning-evidence-plan.md) (D-5, O-1 bis O-12), [Gatepaket C1 §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233),
[#35-Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md). Revision 2 setzt das Plankorrekturdelta Rev. 1 (Review-HEAD `b964b0602e43d45130ce5bae27af19fe737272b4`: B1, F-1, F-2, Präzisierung A.6) und den Nachtrag „Ownerentscheide zu Plan Rev. 1“ um; der Nachtrag ist keine Umsetzungs-, Parameter- oder Hardwarefreigabe. Dieser Plan-PR enthält den Roadmap-Sync nach #233 und die Entscheidungsvorlage (Anlage A); er ändert keine Anforderung.

```text
PLAN_APPROVED=YES (Rev. 2, 5f0fefeb15861a802fad6934b030bb909e0d840b)   IMPLEMENTATION=S1_S2_DONE (S3 nur bei übernommenen Antworten)   VALUES_PROPOSED=NONE   CONTRACT_RELAXATION=NONE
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

## Anlage A – Entscheidungsvorlage für die Fachperson

Die Anlage ist mit der Umsetzung (S1) in [Gatepaket C1 §10](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a) übernommen; dort steht die einzige gepflegte Fassung. Der freigegebene Wortlaut bleibt über die Plan-SHA `5f0fefeb15861a802fad6934b030bb909e0d840b` (Plan Rev. 2) in der Git-Historie nachvollziehbar (`git show 5f0fefeb15861a802fad6934b030bb909e0d840b:docs/tasks/issue-234-r1-c1c2-decision-package-plan.md`); es gibt keine dauerhafte Kopie.
