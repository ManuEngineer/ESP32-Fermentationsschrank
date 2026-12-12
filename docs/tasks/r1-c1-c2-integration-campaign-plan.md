# R1 – gemeinsame C1/C2-Integrationskampagne (Plan, Revision 1)

Auftrag: Ownerentscheid 2026-12-12 „Gemeinsame C1/C2-Integrationskampagne auf Basis des aktuellen Firmwarestands nach PR #240 vorbereiten“. Kein neues Grundsatzkonzept: dieser Plan setzt den Entscheid auf die bestehenden Verträge ab und nennt nur, was er ändert. Refs #32, #33, #35, #234.

```text
G-P1=NOT_GRANTED   G-T=NOT_GRANTED   G-C1=NOT_GRANTED   G-P2=NOT_GRANTED   G-C2=NOT_GRANTED
C1=NOT_RUN         C2=BLOCKED        FLASH=NO           ACTUATOR_RELEASE=NO
TARGET_IMAGE=CANDIDATE_BUILT_UNBOUND   PLAN_APPROVED=NO   IMPLEMENTATION_GO=PENDING
```

## 1. Entscheide (übernommen)

Keine separate C0-Kampagne; bereits erbrachte Nachweise werden übernommen, nicht wiederholt; offene C1-/C2-Kriterien gemeinsam geführt; bestehende Test- und Evidenzpakete wiederverwendet; C1- und C2-Sicherheitsvoraussetzungen getrennt ausgewiesen und durch eine qualifizierte erwachsene Fachperson bestätigt; keine zusätzliche Softwareentwicklung ohne konkreten Befund; C3 (thermische Systemidentifikation, Regleroptimierung) nachgelagert.

## 2. Integrationsbuild (bereits erstellt, nur Build, kein Flash)

| Feld | Wert |
|---|---|
| Quellstand | `main` `e7fba6bb8376e5095e7334db1001a1cba91c09ea` (nach PR #240), sauberer Quellbaum (`SOURCE_TREE_CLEAN=YES`), ESP-IDF v6.1.1 |
| Verfahren | `scripts/build_r1_control_trial.py --clean` (`esp32_bringup` + `APP_R1_CONTROL_TRIAL`), Check `R1_CONTROL_TRIAL=INCLUDED_IN_BRINGUP_ONLY_TRIAL_NOT_COMMISSIONED` PASS |
| App-Image | 1 892 144 B, SHA-256 `b9d25752df225f80eecdd9e0229ca6fb7538ec3425afd4aad034ed34ef158a14` |
| ELF | SHA-256 `557e84ed9bd85d034741bf6a10c7515317ba12a002a6235cd7cab41547557457` |
| Partitionstabelle | SHA-256 `d7f180e4ea98d457222bf134454694937dc7d3ca31a80623765ad5d18d7ccd9d` (unverändert zu früheren Trial-Images) |
| Bootloader | SHA-256 `199fd9be870e8bf541cc686c937f878c15183a348ac38bb998334e46c2b56c4d` |
| Ablage | ausserhalb des Repositories `/var/lib/docker/data/ESP32-Projekte/evidence-r1-integration/` (Modus 700, `SHA256SUMS`) |

Der Hash ist wegen der eingebetteten Bauzeit nicht reproduzierbar; das archivierte Binary ist die massgebliche Bindung. Der Build ist ein **Kandidat**: `G-T` bleibt `NOT_GRANTED`, die Zielbindung [Gatepaket §1a](../audits/R1_C1_GATE_PACKAGE.md) wird nur durch den Owner mit Journalzeile gesetzt. Die Trial-Werte sind nicht inbetriebgenommen (`TRIAL_NOT_COMMISSIONED`).

## 3. Übernommene Nachweise (keine Wiederholung)

`HW-32-04/-05` PASS, `HW-33-06` PASS, #190 Sensorebene PASS, Host-/Mock-Evidenz SIM-R1-S2..S6, SIM-218-01/-02, SIM-35-05..07, V2-Tests F1/F3, PR-#239-/#240-Evidenz (Sensorverwaltung, UI-Ressourcen), I8 (Gatepaket §1a, Evidence #234). Quelle der Zuordnung je Kriterium: [Gatepaket §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233). Bei Abweichung gilt das Gatepaket.

## 4. Kampagnenstruktur (ein Dokument, ein Journal, ein Image-Hash)

Eine Kampagne führt K1–K8 (C1) und C2-Vorbedingungen (a)–(d) in **einem** Gatepaket und **einem** Auswertungsjournal (§8) gegen **einen** gebundenen Image-Hash. Die Stufenfolge C1 (stromlos) vor C2 (bestromt) bleibt unverändert, solange die Fachperson keine Revision beurteilt hat (Gatepaket A.1, D-5). „Gemeinsam“ heisst: gemeinsame Bindung, Planung und Auswertung, **nicht** gemeinsame Freigabe.

### 4.1 C1-Sicherheitsvoraussetzungen (getrennt ausgewiesen; Bestätigung durch Fachperson, bisher unbestätigt)

Aufbaustand und Peltier-Leistungspfad physisch stromlos (K8), BTS7960-Logik und Lüfter OUT1/OUT2 angeschlossen, Beobachtungs-/Trennmöglichkeit, Aussenlüfter zuvor funktionsgeprüft (`HW-32-05`), Angaben für **diesen** Hash neu (Gatepaket §4); Parameterstand (Gatepaket §5.1–§5.4, E1–E5), `G-P1`, `G-T`, `G-C1` durch den Owner.

### 4.2 C2-Sicherheitsvoraussetzungen (getrennt ausgewiesen)

(a) unabhängige Schutzebene (Sicherung, Temperatursicherung, Kühlkörper/Lüfter, Stromlosschalten), (b) Firmware-Cutoff S6 mit freigegebenen Grenzen, (c) manuelle Überwachung mit Messstelle/Trennmöglichkeit, (d) Aussenlüfter und Adapterinterlock; zusätzlich **V1 als Vorgänger von `G-P2`** ([Schnitt-3-Plan](issue-35-schnitt3-v1-enforcement-plan.md)), `G-P2`, `G-C2`, `HW-33-01..05`. Alle bleiben `NOT_VERIFIED` bis zur Bestätigung durch die Fachperson.

## 5. Umfang dieses PR (nach Planfreigabe)

1. [Gatepaket](../audits/R1_C1_GATE_PACKAGE.md): §1a trägt den Kandidaten (§2) als „gebaut, ungebunden“ ein (Status bleibt `UNBOUND`, `G-T` `NOT_GRANTED`); neuer Abschnitt mit den getrennten Bestätigungslisten §4.1/§4.2 im Rückmeldeformat der Fachperson (vorhandene Anlage A.7 wiederverwenden, nichts neu erfinden); Übernahme der Ownerentscheide (Architektur A/B, PI-Startpunkt, C3-Benennung, #240-Merge); Nachführung ROADMAP.
2. Keine Firmware-, Test- oder Parameteränderung. Wird bei der Arbeit ein konkreter Befund sichtbar, stoppe ich und lege ihn vor (Plan-Revision).
3. Prüfung: Markdown-only (`git diff --check`, `scripts/check_secrets.py`, Linkprüfung); Pre-Ready nur auf Owneranweisung.

## 6. Nicht Teil / Owner- und Fachpersonen-Gates

Kein Flash, keine Geräteaktion, keine Betriebsanleitung, keine Parameter- oder Grenzwertvorgabe, keine Aktorfreigabe, kein Setzen von `G-*`. Physischer Aufbau, Ausführung und Sicherheitsbeurteilung: ausschliesslich unabhängig qualifizierte erwachsene Fachperson (extern); Freigaben: Owner.

## 7. Offener Punkt für den Owner (nicht still aufgelöst)

Der Auftrag verlangt reale Integration C1 **und** C2. Nach geltendem Vertrag ist C2 durch V1 (Schnitt 3, blockiert durch O-2/O-6: Zahlen E1/OE1 und Umsetzungsfreigabe) sowie `G-P2` blockiert; V1 ist eine bestehende Voraussetzung, kein neuer Befund. Zwei Wege: (A) C1 wird zuerst real ausgeführt, C2 folgt nach V1 (bestehende Stufenfolge); (B) die Fachperson beurteilt Gatepaket A.1 und der Owner revidiert den Vertrag per eigener Planrevision. Dieser Plan setzt Weg A voraus, bis der Owner anders entscheidet.
