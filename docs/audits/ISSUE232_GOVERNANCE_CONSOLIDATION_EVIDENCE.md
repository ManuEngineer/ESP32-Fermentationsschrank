# #232 – Governance-Konsolidierung: Evidence (K3 Regeläquivalenz)

Plan: [issue-232-governance-consolidation-plan.md](../tasks/issue-232-governance-consolidation-plan.md) Rev. 2, freigegeben auf `385bd759e4736a33b369cabc48e28030cd4bd5a9`. Vorher-Stand: `main` `5e286c2`. Nur Markdown; kein Build, kein Gerät.

```text
SEMANTIC_GATE_CHANGE=NONE   NEW_RULES=NONE   BUILDER_SELF_CHECK=NOT_REQUIRED_MARKDOWN_ONLY
INDEPENDENT_REVIEW=PENDING  PRE_READY_LOCAL_GATES=NOT_RUN  ACTUATOR_RELEASE=NO
```

Abkürzungen: AG = `AGENTS.md`, WF = `docs/AGENT_WORKFLOW.md`, CI = `docs/CI_AND_QUALITY_GATES.md`.

## Regeläquivalenz (Regel → vorher → nachher kanonisch)

| Regel | vorher | nachher (einzige kanonische Stelle) |
|---|---|---|
| Gate-Reihenfolge (Review → `OPEN_BLOCKERS=0` → Owner-Autorisierung → Pre-Ready → `pre-ready/local=success` → Ready → Required Check → Merge-Gate) | AG (Block), WF §8 (Block) | CI „Gate-Reihenfolge“ (Block **wörtlich identisch**, maschinell gegen den AG-Block geprüft); AG/WF verweisen |
| Lauf nur nach Review + `OPEN_BLOCKERS=0` + finalem HEAD + ausdrücklicher Owner-Anweisung | AG, WF §10, CI | CI „Vollständiger lokaler Lauf“ (unverändert) |
| `FOLLOW-UP`/`NO-ACTION` blockieren den Lauf nicht | AG, WF §8, WF §10, CI | CI „Vollständiger lokaler Lauf“ |
| Wrapper, `pre-ready/local`, Klassen PASS/`NOT_REQUIRED_MARKDOWN_ONLY` | AG, WF §10, CI | CI „Pre-Ready-Status und Merge-Gate“ (unverändert) |
| Ready erst nach erfülltem Pre-Ready-Gate + `pre-ready/local=success` auf finalem HEAD; `OPEN_BLOCKERS=0`/`INDEPENDENT_REVIEW=PASS` allein reicht nicht | AG, WF §8, WF §10, CI | Ownerrecht kompakt in AG (`OPEN_BLOCKERS=0` allein …); Bedingung in CI „Ergebnisstatus“ (unverändert) |
| Owner autorisiert Lauf und setzt Ready | AG, WF §12 | AG |
| Verbote des Agenten (Ready/Draft, Merge, Auto-Merge, Force-Push, Branch löschen, Issue schließen, `/clear`) | AG, WF §12 | AG (WF §12 verweist) |
| Rückstufung auf Draft und erneuter Ready-Wechsel nur Owner; Agent legt nach CI-Fehler Befund und Korrekturplan vor | AG, WF §10, CI | AG (Satz unverändert); WF §7 und CI verweisen |
| GitHub-CI: Auslösung, Pfadfilter, kein Draft-Lauf, Pflicht bei Auslösung/Anordnung | AG, WF §10, CI | CI „GitHub-CI“ und „Ergebnisstatus“ (unverändert); AG/WF verweisen |
| Draft-Phase: nur gezielte Tests | AG, WF §10, CI | CI „Draft-Umsetzung“ (AG-Satz unverändert; WF §10 verweist) |
| Fix Verification (4 Schritte) und Materialität (Full Review nur bei materieller Änderung/breitem Diff) | AG (Satz), WF §7, WF §10, CI | WF §7 (unverändert); AG-Satz bleibt als Verweis; WF §10 und CI verweisen |
| **Ausnahme: rein redaktionelle Korrekturen ohne Bedeutungs-, Scope-, Vertrags- oder Akzeptanzwirkung dürfen den bisherigen Reviewnachweis behalten** | WF §10 und CI (nicht in §7) | **WF §7** (wörtlich übernommen, vor Entfernen der Dubletten); CI verweist |
| **Dokumentationspflicht nach CI-Fehlschlag (Fehler, Auswirkung, gezielte Korrektur) und Fix Verification nach CI-Korrektur** | WF §10 und CI | **WF §7** (Inhalt übernommen); CI verweist |
| Self-Check: Pflicht, Befehl, gezielter Draft-Nachweis, ersetzt weder Fach-/Konsumententests noch Full Review/Pre-Ready, Halt danach | WF §7, WF §10, CI | WF §7 (gekürzt); Runner-Entscheidung REQUIRED/NOT_REQUIRED, keine Vorselektion und Umfang: CI „Draft-Umsetzung“/„Builder-Static-Analysis-Self-Check“ (unverändert) |
| Convergence-Definition (Review-GO ohne Pre-Ready) | WF §8 | WF §8 (unverändert) |
| Review-Unabhängigkeit vom Builder | AG, WF §7 | AG und WF §7 (Aussage erhalten; konkreter Kanal/Modell neutral als Ownereinstellung, D-M3) |
| Builder-Default kosteneffizient; Eskalationskriterien, Vorschlag an Owner, kein eigenmächtiger Wechsel, Geltung nur für den Problemumfang | WF §9 | WF §9 (Kriterien unverändert; Modellnamen entfernt, M4) |
| Nativer Planungsmodus bevorzugt, ersetzt weder Plan-Commit noch Ownerfreigabe | AG, WF §3 | AG, WF §3 (ohne Produktname, M1) |
| Roadmap-Pflegeanlässe | AG, WF §5, ROADMAP „Pflege“ | AG und ROADMAP „Pflege“ unverändert; WF §5 präzisiert nur „während der Umsetzung“ mit Verweis (G-2) |
| Aktivierungsbedingung Required-Status-Sollzustand | CI | CI, **Wortlaut unverändert**; nur der verwaiste Verweis (D12) zeigt jetzt auf `docs/audits/ROADMAP_ARCHIVE_20261008.md` (Issue #184 / PR #185, historischer Nachweis) |

Bewusst entfallen: nur wörtliche Wiederholungen derselben Regel (Sequenzblock in AG und WF §8, Bedingungen/Wrapper/CI-Beschreibung in AG und WF §10, doppelte Fix-Verification-/Materialitätsabsätze in WF §10 und CI, Ownerrechte-Dublette in WF §10/§12).

## Mapping Plan → Umsetzung

D1–D4 (AG), D5–D6 (WF §8), D7/D10 (WF §10), D8/D11 (WF §7 zuerst ergänzt, dann Dubletten in WF §10 und CI entfernt; WF §12 verweist auf AG), D9 (WF §7 gekürzt), D12 (CI-Verweis), M1 (AG, WF §3), M2/M3 (WF §7), M4 (WF §9), G-2 (WF §5), neuer CI-Unterabschnitt „Gate-Reihenfolge“ (K1). Roadmap: knapper Verweis auf den historischen INTEROP-Nachweis. Nicht angefasst: Handover-Regeln, `ENGINEERING_PRINCIPLES.md`, D-1, Produktcode.

## INTEROP-Grenze

`REQUIRED_STATUS_HEAD_MERGE_COMMIT_INTEROP=PASS` ist archivierte Evidenz (Issue #184 / PR #185); kein neuer Test, kein neues PASS behauptet. Der aktuelle Branch-Protection-Befund (Required Check `pre-ready/local`, `strict`) ist davon getrennt live gelesen.

## Prüfungen (Markdown-only)

| Prüfung | Ergebnis |
|---|---|
| `git diff --check` | PASS |
| `python3 scripts/check_secrets.py` | PASS |
| Linkprüfung der geänderten Dokumente | PASS (keine defekten relativen Links) |
| Textsuche `Codex`, `GPT`, `Terra`, `ChatGPT` in AG, WF, CI, `ENGINEERING_PRINCIPLES.md` | 0 Treffer |
| Sequenzblock CI vs. alter AG-/WF-Block | wörtlich identisch |
| Umfang | AG 173→149, WF 372→330, CI 469→480 Zeilen (netto −55) |

Nicht ausgeführt: Builds, Pre-Ready-Lauf (nur auf Owner-Anweisung nach Independent Review; erwartet `NOT_REQUIRED_MARKDOWN_ONLY`), Hardware. Offene Qualifikationsnachweise aus #230 (Hardware-Smoke, F-U1–F-U3, externe NVS-Qualifikation) bleiben offen.
