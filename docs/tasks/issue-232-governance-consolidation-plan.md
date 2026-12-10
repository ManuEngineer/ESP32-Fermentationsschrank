# #232 – Governance-Konsolidierung G-1/G-3 (Plan, Revision 2)

Auftrag: „Governance-Konsolidierung – Planungsauftrag“. Basis: `main` `5e286c2f0dc04384c0c5a181ce09ab279148a130` (nach PR #231). Grundlage: akzeptierte Befunde G-1 bis G-6 aus Anlage A von
[issue-230-esp-idf-v6-1-1-upgrade-plan.md](issue-230-esp-idf-v6-1-1-upgrade-plan.md). Revision 2 setzt die Plan-Korrektur Rev. 1 zu PR #233 um (Review-HEAD `7b6fa71`: B1 Regeläquivalenz, F-1 historischer INTEROP-Nachweis). Nur Planung und Roadmap-Statuspflege; die Konsolidierung der Regeldokumente beginnt erst nach Freigabe des exakten Plan-Commits.

```text
PLAN_APPROVED=NO   IMPLEMENTATION_GO=PENDING   SEMANTIC_GATE_CHANGE=NONE   NEW_RULES=NONE
ACTUATOR_RELEASE=NO   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Ziel und Nicht-Ziele

**Ziel:** (G-1) Pre-Ready-/Ready-/Merge-Regeln stehen einmal kanonisch im CI-Dokument; `AGENTS.md` behält die Ownerrechte kompakt; `AGENT_WORKFLOW` verweist eindeutig. (G-3) Konkrete Modellnamen und agentenspezifische operative
Einstellungen verschwinden aus der dauerhaften Governance oder werden neutral als Ownerkonfiguration formuliert. (G-2) Roadmap-Pflegeanlässe und statusabhängige Aktualisierung werden mit einem knappen Verweis harmonisiert. Roadmap-Sync nach #231.

**Erhalten bleiben:** Unabhängigkeit des Reviews, kosteneffizienter Builder-Default, Eskalationskriterien, alle Ownerrechte, Finding-Klassen, Fix-Verification-/Materialitätsregel, Gate-Reihenfolge und -Bedingungen (Wortlaut-äquivalent, nur an einer Stelle).

**Nicht-Ziele:** semantische Gate-Änderung, neue Regeln/Gates/Governance-Dateien, Änderung von Ownerrechten oder Safety-Regeln, neue Konfigurationsinfrastruktur, D-1 (`mdns`), Testinfrastruktur, Produktcode, Hardware, Lizenzarbeit, #35. G-4/G-5 sind umgesetzt, G-6 NO-ACTION.

## 2. Verifizierte Ausgangslage (Live, 2026-12-09)

- PR #231 **gemergt** (`5e286c2`, PR-HEAD `9c5e1c4`): `pre-ready/local=success` auf `9c5e1c4`; GitHub-CI `ESP-IDF + Native CI` (Firmware-Job) **success** auf `9c5e1c4` (der Draft-Lauf zuvor `skipped`, wie vorgesehen); kein Review-Kommentar offen.
- Issue **#230 `OPEN`**, keine Hardware-Smoke-Evidence in Issue, PR, Kommentaren oder Repository.
- Branch-Protection `main` (live gelesen): Required Status Check `pre-ready/local`, `strict=true`; die schwere CI ist kein Required Check.
- Das CI-Dokument (Abschnitt „Pre-Ready-Status und Merge-Gate“) verweist für `REQUIRED_STATUS_HEAD_MERGE_COMMIT_INTEROP=PASS` auf „Stand siehe `docs/ROADMAP.md`“; die aktuelle Roadmap enthält dazu keine Angabe (verwaister Verweis). Der Nachweis ist **historisch dokumentiert** in `docs/audits/ROADMAP_ARCHIVE_20261008.md` (Eintrag Issue #184 / PR #185: `REQUIRED_STATUS_HEAD_MERGE_COMMIT_INTEROP=PASS`, `PR185_HEAD_STATUS=pre-ready/local=success @ ffc0edc7a685743a3d61074a9232cb6fa11b81c5`, `PR185=MERGED @ 271b51015668af228066695349f5a21e163c2d37`, `BRANCH_PROTECTION_MIGRATION=DONE`). Gegenprobe heute: Commit `ffc0edc…` und Merge-Commit `271b510…` existieren; auf `ffc0edc…` liegt `pre-ready/local=success` (live gelesen). **Grenze:** Das PASS selbst (Head-Status gegenüber Checks auf dem Test-Merge-Commit massgebend) ist ein archivierter Owner-/Agentenbefund und wird hier weder neu ausgeführt noch neu behauptet; der aktuelle Branch-Protection-Befund (Required Check `pre-ready/local`, `strict=true`) ist davon getrennt und separat live gelesen. Ein erneuter Interop-Test ist ohne konkreten Befund nicht vorgesehen.

## 3. Kanonische Regelstellen (Zielzustand)

| Regelgruppe | kanonische Stelle | übrige Stellen |
|---|---|---|
| Ownerrechte und Verbote des Agenten (Ready/Draft/Merge/Auto-Merge/Force-Push/Branch löschen/Issue schliessen/`/clear`; Owner autorisiert Pre-Ready-Lauf; Owner entscheidet Rückstufung und Ready; `OPEN_BLOCKERS=0` allein erlaubt weder Lauf noch Ready) | `AGENTS.md` (kompakt) | `AGENT_WORKFLOW` §12 verweist |
| Gate-Reihenfolge Review → Pre-Ready → Status → Ready → Required Check → Merge-Gate, Bedingungen des vollständigen Laufs, Wrapper, `pre-ready/local`, `FOLLOW-UP`/`NO-ACTION` blockieren den Lauf nicht, GitHub-CI-Auslösung, Ergebnisstatus, „nicht ausgeführt ≠ bestanden“ | `CI_AND_QUALITY_GATES.md` (neuer Unterabschnitt „Gate-Reihenfolge“ vor „Pre-Ready-Status und Merge-Gate“; Inhalt wörtlich verschoben) | `AGENTS.md`, `AGENT_WORKFLOW` §8/§10: nur Verweis |
| Review-Prozess: Builder-Self-Check-Pflicht, unabhängiger Full Review, Finding-Klassen, Fix Verification, Materialität, Convergence-Definition | `AGENT_WORKFLOW` §7/§8 | `AGENTS.md` (ein Satz mit Verweis), `CI_AND_QUALITY_GATES.md`, `AGENT_WORKFLOW` §10: Verweis |
| Self-Check-Befehl und Runner-Semantik | `CI_AND_QUALITY_GATES.md` („Builder-Static-Analysis-Self-Check“) | `AGENT_WORKFLOW` §7: Pflicht und Befehl, Details per Verweis |
| Handover, Planvertrag, Planfreigabe | unverändert (`AGENT_WORKFLOW` §3/§4/§11) | – |

## 4. Zuordnung der Doppelungen (konkrete Änderungen)

Zeilenangaben beziehen sich auf `5e286c2`. „Verweis“ heißt: ein Satz, der auf die kanonische Stelle zeigt; der entfernte Text steht dort bereits oder wird dort wörtlich übernommen (Äquivalenzliste siehe §6).

| Nr. | Stelle | Inhalt heute | Aktion |
|---|---|---|---|
| D1 | `AGENTS.md` Z. 103–115 | Sequenzblock „Die verbindliche Reihenfolge vor einem Ready-Wechsel“ | durch Verweis auf `CI_AND_QUALITY_GATES.md`, „Gate-Reihenfolge“, ersetzen; die Ownerrechte (Owner autorisiert Lauf und setzt Ready) bleiben als kurzer Satz |
| D2 | `AGENTS.md` Z. 117–122 | Bedingungen des vollständigen Laufs; `OPEN_BLOCKERS=0` allein reicht nicht | Bedingungen → Verweis; der Satz „`OPEN_BLOCKERS=0` allein erlaubt weder den Lauf noch den Wechsel auf `Ready for review`“ bleibt als Ownerrecht (zusätzlich im CI-Dokument bereits vorhanden) |
| D3 | `AGENTS.md` Z. 123–133 | Wrapper, `pre-ready/local`, GitHub-CI-Kurzbeschreibung, Fix-Verification-Satz | entfernen (steht in CI-Dokument bzw. `AGENT_WORKFLOW` §7) bis auf Verweis |
| D4 | `AGENTS.md` Z. 134–137 | Nach CI-Fehler: Agent legt Befund vor, nur der Owner entscheidet über Rückstufung | bleibt (Ownerrecht), auf einen Satz gekürzt |
| D5 | `AGENT_WORKFLOW` §8 Z. 254–268 | derselbe Sequenzblock | durch Verweis ersetzen; Convergence-Definition (Review-GO ohne Pre-Ready) Z. 244–253 bleibt |
| D6 | `AGENT_WORKFLOW` §8 Z. 269–273 | `FOLLOW-UP`/`NO-ACTION` blockieren den Lauf nicht; Ready erst nach `pre-ready/local=success` | entfernen; steht in CI-Dokument („Vollständiger lokaler Lauf“, „Ergebnisstatus“) |
| D7 | `AGENT_WORKFLOW` §10 Z. 307–325 | Bedingungen des vollständigen Laufs, Wrapper, Draft-CI, Pfadfilter-Verhalten bei Pushes | durch Verweis auf das CI-Dokument („Vollständiger lokaler Lauf“, „GitHub-CI“) ersetzen |
| D8 | `AGENT_WORKFLOW` §10 Z. 326–341 und `CI_AND_QUALITY_GATES.md` „GitHub-CI“ Z. 216–232 | Fix-Verification-/Materialitätsregel nach Änderungen und nach CI-Korrektur (je zweimal wiederholt) | kanonisch nur `AGENT_WORKFLOW` §7 (Z. 231–243). **Vor dem Entfernen wird §7 um die bisher nur in §10 und im CI-Dokument stehende Ausnahme ergänzt (wörtlich übernommen, keine neue Regel):** „Nur rein redaktionelle Korrekturen ohne Bedeutungs-, Scope-, Vertrags- oder Akzeptanzwirkung dürfen den bisherigen Reviewnachweis behalten.“ Die übrigen Stellen verweisen auf §7; CI-spezifische Aussagen (Pfadliste, erneuter Lauf nach Push, Draft-Verhalten) bleiben im CI-Dokument |
| D9 | `AGENT_WORKFLOW` §7 Z. 171–179 | Erläuterung zu Runner-Entscheidung REQUIRED/NOT_REQUIRED und Self-Check-Grenzen | auf Pflicht und Befehl kürzen; Details bleiben im CI-Dokument („Builder-Static-Analysis-Self-Check“) |
| D10 | `AGENT_WORKFLOW` §10 Z. 296–306 | Draft-Phase-Tests, Self-Check-Abgrenzung | auf Verweis auf CI-Dokument („Draft-Umsetzung“) kürzen |
| D11 | `AGENT_WORKFLOW` §10 Z. 334–341 und §12 Z. 366–370 | „Nach CI-Fehlschlag: Rückstufung nur Owner“, „Agent setzt nicht Ready/Draft…“ | §12 bleibt kanonisch (Verweis auf `AGENTS.md`); §10-Dublette der Ownerrechte entfällt. **Die Pflicht „Nach einem CI-Fehlschlag dokumentiert der Agent Fehler, Auswirkung und gezielte Korrektur“ entfällt nicht:** sie wird (zusammen mit „Nach einer CI-Korrektur gilt dieselbe Fix-Verification-/Materialitätsregel“) wörtlich in §7 beim Fix-Verification-Absatz geführt; `AGENTS.md` D4 (Befund und Korrekturplan vorlegen, nur Owner entscheidet über Rückstufung und erneuten Ready-Wechsel) bleibt unverändert als Ownerrecht |
| D12 | `CI_AND_QUALITY_GATES.md` „Pre-Ready-Status und Merge-Gate“ Z. 181 | verwaister Verweis „Stand siehe `docs/ROADMAP.md`“ für `REQUIRED_STATUS_HEAD_MERGE_COMMIT_INTEROP=PASS` | nur der Verweis wird korrigiert: „Stand siehe `docs/audits/ROADMAP_ARCHIVE_20261008.md` (Issue #184 / PR #185, historischer Nachweis)“. Die Aktivierungsbedingung („gilt als aktiv erst nach der Owner-Umstellung und dem Nachweis …“) und der übrige Satz bleiben **wörtlich unverändert**; keine Abschwächung, keine neue Regel |

**Nicht angefasst (ausdrücklich, kein Auftragsbestandteil):** Handover-Regeln in `AGENTS.md` Z. 144–158 und `AGENT_WORKFLOW` §11 (ebenfalls doppelt; als Beobachtung vermerkt, nicht Teil von G-1), `ENGINEERING_PRINCIPLES.md`.

### G-3 – Modellnamen und agentenspezifische Einstellungen

| Nr. | Stelle | heute | neu |
|---|---|---|---|
| M1 | `AGENTS.md` Z. 69 und `AGENT_WORKFLOW` Z. 46–49 | „bei Codex ist Plan Mode der bevorzugte Planungsmodus“ | „hat der verwendete Agent einen nativen Planungsmodus, wird er bevorzugt“ (ohne Produktnamen); Aussage „Planungsmodus ersetzt weder Plan-Commit noch Ownerfreigabe“ unverändert |
| M2 | `AGENT_WORKFLOW` Z. 157 | „Codex beziehungsweise der ausführende Repository-Agent ist der Builder“ | „Der ausführende Repository-Agent ist der Builder“ |
| M3 | `AGENT_WORKFLOW` Z. 195–201 | Owner-Reviewkanal ausserhalb ChatGPT Work/Codex, aktuell „normales ChatGPT mit GPT-5.6 Sol“ | „Der formale Review erfolgt über einen vom Owner festgelegten Reviewkanal ausserhalb der Builder-Sitzung (unabhängig vom Builder). Welcher Kanal und welches Modell verwendet werden, ist eine operative Ownereinstellung und keine dauerhafte Architekturabhängigkeit.“ |
| M4 | `AGENT_WORKFLOW` §9 Z. 277–279 | „Standard-Builder ist die projektlokale Codex-Konfiguration; deutlich kostenintensiveres Modell, insbesondere Terra …“ | „Der Standard-Builder ist die vom Owner konfigurierte kosteneffiziente Builder-Konfiguration. Ein deutlich kostenintensiveres Modell ist kein normaler nächster Schritt und darf nicht vorsorglich verlangt werden.“ Eskalationskriterien (Z. 281–293) unverändert |

Die Überschrift „Modell-/Compute-Governance“ und die Eskalationsregel (Vorschlag an den Owner, kein eigenmächtiger Wechsel, Geltung nur für den konkreten Problemumfang) bleiben. Es entsteht keine Konfigurationsdatei.

### G-2 – Roadmap-Pflegeanlässe

`AGENT_WORKFLOW` §5 Z. 128–129 („… nur bei tatsächlicher Status- oder Scopewirkung aktualisiert“): Einschub „während der Umsetzung; die Pflegeanlässe in `AGENTS.md` und `docs/ROADMAP.md` („Pflege“) bleiben unberührt“. Kein materieller Widerspruch (Befund G-2); sonst keine Änderung.

## 5. Roadmap-Sync (verifizierte Angaben, Teil dieses Plan-PR)

Änderungen in `docs/ROADMAP.md`, jeweils mit Live-Beleg, historische Nachweise unangetastet:

1. Stand: 2026-12-09, PR #231 gemergt (`5e286c2`).
2. Absatz „Naechster Softwarearbeitsschritt“: #230 ist softwareseitig umgesetzt und gemergt: `pre-ready/local=success` auf `9c5e1c4`, GitHub-CI (Firmware-Job) `success` auf `9c5e1c4`, [Evidence](../audits/ISSUE230_ESP_IDF_6_1_1_UPGRADE_EVIDENCE.md); **#230 bleibt `OPEN`** (Schliessen beim Owner).
3. **Hardware-Smoke:** beide Profile `NOT_RUN`; separate Evidenz liegt nicht vor. Der Upgradevertrag verlangt die Smoke-Tests „vor Merge“; **PR #231 wurde ohne diese Evidenz gemergt – ausdrücklich ausgewiesene Abweichung vom Vertrag** (Bugfix-Gate 5). Ein Erlass oder eine Nachqualifikation ist in den Repository-Unterlagen nicht dokumentiert; der Smoke ist weder bestanden noch erlassen. Er bleibt offen (externe Durchführung durch eine qualifizierte erwachsene Fachperson, F-U1 bis F-U3, vollständige NVS-Qualifikation).
4. Nächste Schritte: #35 Schnitt 3 (V1), W5/M4-Plan, dieser Governance-Schnitt (#232), D-1 getrennt; veralteten Verweis „Draft-PR #231 / Independent Review ausstehend“ entfernen.
5. Zielbindung C1/C2 bleibt `UNBOUND_PENDING_SOFTWARE_WORK`; die G-P1-Entscheidungsgrundlage bleibt bis zur neuen Zielbindung historisch gebunden.
6. Branch-Protection: Live-Zustand (Required Check `pre-ready/local`, `strict`) als verifizierte Angabe; `REQUIRED_STATUS_HEAD_MERGE_COMMIT_INTEROP` wird in der Roadmap nicht neu als `PASS` geführt; sie verweist nur knapp auf den historischen Archivnachweis (Grenze siehe §2), getrennt vom aktuellen Branch-Protection-Befund.

## 6. Umsetzung, Nachweise, Tests

| Schnitt | Inhalt | Nachweis |
|---|---|---|
| K1 | CI-Dokument: Unterabschnitt „Gate-Reihenfolge“ (Sequenzblock wörtlich aus `AGENT_WORKFLOW` §8/`AGENTS.md`), D8-Anteil im CI-Dokument auf Verweis; D12 (Verweiskorrektur INTEROP) | Wortlaut-Vergleich |
| K2 | `AGENTS.md` (D1–D4, M1) und `AGENT_WORKFLOW` (D5–D11, M1–M4, G-2; zuerst §7-Ergänzung gemäß D8/D11, dann Entfernen der Dubletten) | Äquivalenzliste |
| K3 | Evidence (kurz): Äquivalenzliste „Regel → vorher (Stellen) → nachher (kanonisch)“ für jede der folgenden Regeln: Reihenfolge, Lauf nur nach Review+`OPEN_BLOCKERS=0`+Owner-Anweisung+finalem HEAD, `FOLLOW-UP`/`NO-ACTION` blockieren nicht, Ready erst nach `pre-ready/local=success`, Rückstufung und erneuter Ready-Wechsel nur Owner (`AGENTS.md`, unverändert), GitHub-CI-Pflicht bei Auslösung/Anordnung, Fix Verification/Materialität **einschließlich der Ausnahme für rein redaktionelle Korrekturen ohne Bedeutungs-, Scope-, Vertrags- oder Akzeptanzwirkung (vorher §10 und CI-Dokument, nachher §7)**, **Dokumentationspflicht nach CI-Fehlschlag (Fehler, Auswirkung, gezielte Korrektur; vorher §10 und CI-Dokument, nachher §7) und Fix Verification nach CI-Korrektur**, Review-Unabhängigkeit, Builder-Default und Eskalationskriterien, Ownerrechte, Aktivierungsbedingung des Required-Status-Sollzustands (D12, Wortlaut unverändert) | jede Regel in genau einer kanonischen Stelle auffindbar, keine Regel entfällt |

Tests: Markdown-only. `git diff --check`, `scripts/check_secrets.py`, Linkprüfung, Textsuche nach entfernten Begriffen (`Codex`, `GPT`, `Terra`, `ChatGPT` in den vier Governance-Dokumenten: erwartet 0 Treffer), Prüfung, dass `AGENTS.md` weiterhin per `CLAUDE.md`/Lesematrix konsistent ist. Pre-Ready erst auf Owneranweisung (erwartet `NOT_REQUIRED_MARKDOWN_ONLY`).
Review: unabhängiger Review der Konsolidierung mit Fokus „keine semantische Gate-Änderung“ (Äquivalenzliste als Prüfgrundlage).

## 7. Offene Fragen und Risiken

| Nr. | Frage / Risiko | Zuständig |
|---|---|---|
| F-1 | **Entschieden/umgesetzt in Rev. 2 (Plan-Korrektur Rev. 1):** verwaister Verweis wird durch Verweis auf den vorhandenen Archivnachweis ersetzt (D12); Aktivierungsbedingung nicht abgeschwächt; kein neuer Interop-Test, kein neues PASS. Verbleibende Grenze: PASS ist archivierte Evidenz (siehe §2) | – |
| R-1 | Regelverlust durch Konsolidierung | Äquivalenzliste K3, unabhängiger Review |
| R-2 | Verweisbrüche (Anker, Lesematrix) | Linkprüfung, Textsuche |
| R-3 | Missverständnis als Gate-Änderung | Statuszeile `SEMANTIC_GATE_CHANGE=NONE`; Review-Fokus |

Rückfall: Branch verwerfen, `main` unverändert.
