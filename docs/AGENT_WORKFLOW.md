# Agent-Workflow

Dieses Dokument ist die kanonische Arbeitsweise fuer Planung, Umsetzung,
Review, Tests und Handover. Die unverhandelbaren Owner-Gates stehen zusaetzlich
in der Root-`AGENTS.md`.

## 1. Aufgabe und Live-Stand klaeren

Jeder Auftrag liegt als Markdown-Datei vor. Vor der Arbeit werden mindestens
geprueft:

- Repository, Branch, aktueller `HEAD` und Arbeitsbaum;
- Live-Issue, vorhandener Pull Request und Abhaengigkeiten;
- `docs/ROADMAP.md`;
- geltende Root- und lokale `AGENTS.md`;
- freigegebener Plan-Commit und neuester `SESSION HANDOVER`, sofern vorhanden;
- die laut Lesematrix und Aufgabe konkret betroffenen Fachquellen.

Abhaengige Folgearbeit startet grundsaetzlich auf dem aktuellen kanonischen
`main`, nachdem alle fuer ihre Baseline notwendigen vorgelagerten PRs gemergt
sind.

Ein Branch/PR darf nur dann bewusst auf einem noch ungemergten PR aufbauen,
wenn der Owner einen gestapelten PR ausdruecklich autorisiert hat. In diesem
Fall muessen Abhaengigkeit, Basis-PR und Rebase-/Neuaufbau-Gate sichtbar
dokumentiert sein.

Fehlt diese Freigabe oder ist ein notwendiger Vorgaenger noch ungemergt:
BASELINE_BLOCKED – keine Produktimplementierung fortsetzen.

Die Kontextpruefung folgt `ENGINEERING_PRINCIPLES.md`. Widersprueche,
fehlende Entscheidungen und Scopeabweichungen werden sichtbar gemacht.

## 2. Triviale Ausnahme

Ohne eigenen Plan-Commit darf nur eine ausdruecklich freigegebene triviale
Aenderung erfolgen. Sie muss lokal begrenzt, reversibel und frei von
Produktionslogik, Architektur-, API-, Schema-, Persistenz-, Safety-, Security-,
Hardware-, Bibliotheks-, Build- oder Toolchainwirkung sein.

Sobald eine dieser Grenzen beruehrt wird oder Zweifel bestehen, gilt der
Plan-first-Workflow.

## 3. Planungsphase

Fuer nicht triviale Arbeit werden ein Branch und ein Draft-PR erstellt. Bietet
der verwendete Agent einen nativen Planungsmodus, wird dieser fuer
Repositoryanalyse, Rueckfragen und Planerstellung bevorzugt verwendet. Der native Planungsmodus ist ein Arbeitsmodus und
kein eigenes Freigabeartefakt. Er ersetzt weder `docs/tasks/`, den Plan-Commit
noch das Owner-Gate.

Der Markdown-Auftrag muss die folgende Planstruktur nicht wiederholen. Ein
Verweis auf diesen Workflow genuegt, wenn Ziel, Scope und besondere
Owner-Gates des konkreten Auftrags eindeutig sind. Damit bleibt der Auftrag
kurz und der Planvertrag an genau einer kanonischen Stelle.

Vor dem Plan-Commit werden die Ergebnisse des nativen Planungsmodus in genau
eine vollstaendige, eigenstaendig ausfuehrbare Planfassung unter `docs/tasks/`
konsolidiert. Nur diese versionierte Markdown-Fassung ist der kanonische Plan.
Ein nur im Chat oder Plan Mode vorhandener Plan darf weder als freigegeben
gelten noch als zweite Planwahrheit parallel weitergefuehrt werden.

Der Plan ist proportional zu Umfang und Risiko der Aufgabe; KISS gilt auch fuer
die Planung. Er enthaelt in angemessener Tiefe mindestens:

- Ziel und Nicht-Ziele;
- verifizierte Live-Ausgangslage, Kontextbaseline und relevante Quellen;
- betroffene Module, Vertraege, Abhaengigkeiten, Blocker und Owner-Gates;
- konkrete Umsetzungs- und Commit-Schnitte;
- gezielte Tests, Nachweise und Dokumentationswirkung;
- offene Entscheidungen und materielle Risiken;
- Safety-, Security-, Recovery- und Hardwaregrenzen nur soweit tatsaechlich
  betroffen.

Nicht betroffene Themen werden nicht als leere Pflichtkapitel erzeugt. Bei
Architektur-, API-, Schema-, Persistenz- oder Wireformatarbeit nennt der Plan
die dafuer notwendigen Daten-, Zustands-, Schnittstellen- und
Abhaengigkeitsvertraege explizit.

Jede freigegebene Planrevision ist ein vollstaendiges und eigenstaendig
ausfuehrbares Dokument. Historische Revisionen duerfen zur Nachvollziehbarkeit
referenziert werden, ersetzen aber keine fuer die Umsetzung notwendigen
Inhalte. Eine aktuelle Revision darf nicht voraussetzen, dass ein Agent
mehrere alte Revisionen zusammensetzt. Findet ein Agent einen nicht
konsolidierten Plan vor, rekonstruiert er ihn nicht aus den historischen
Revisionen, sondern meldet die fehlende Plan-Konsolidierung als Blocker.

Ein freigegebener Plan enthaelt eine nachvollziehbare Struktur fuer die
Abarbeitung. Dafuer genuegen je nach Umfang kleine Umsetzungs- und
Commit-Schnitte, nummerierte Schritte, eine Checkliste oder eine vergleichbare
Struktur. Eine zusaetzliche starre Taskliste ist nicht erforderlich, wenn die
bestehende Planstruktur eine eigenstaendige und nachvollziehbare Umsetzung
ermoeglicht.

In der Planungsphase werden ohne ausdrueckliche Ownerfreigabe keine
Produktionslogik, produktiven Tests, Abhaengigkeiten, ADRs, Build-, Toolchain-,
Hardware-, GPIO- oder Bibliotheksentscheidungen umgesetzt. Ein abgeschlossener
Plan Mode ist ausdruecklich keine Implementationserlaubnis.

Nach dem Plan-Commit werden Planpfad, exakte Plan-SHA und offene Entscheidungen
im Draft-PR ausgewiesen. Danach wird angehalten.

Ist kein nativer Planungsmodus verfuegbar, wird derselbe Planvertrag direkt
erfuellt; es wird kein tool-spezifischer Parallelprozess erfunden.

## 4. Planfreigabe

Umgesetzt wird nur nach ausdruecklicher Ownerfreigabe des exakten
Plan-Commits. Eine allgemeine Zustimmung oder eine Freigabe eines nur im Chat
beziehungsweise Plan Mode sichtbaren Plans ohne eindeutige Plan-SHA ersetzt
dieses Gate nicht.

Vor der Umsetzung werden Branch, `HEAD`, Plan-SHA und seit der Freigabe
eingegangene Aenderungen erneut geprueft. Bei veraenderter Grundlage wird der
Kontext inkrementell oder vollstaendig aktualisiert.

## 5. Umsetzung

Die Umsetzung folgt dem freigegebenen Plan in kleinen, pruefbaren Schnitten.

- Bestehende Modelle, APIs, Tests und ADRs werden wiederverwendet.
- Es werden keine Parallelvertraege oder vorsorglichen Erweiterungen erzeugt.
- Nach jedem Schnitt werden die gezielten Tests des betroffenen Bereichs
  ausgefuehrt.
- Bei gemeinsamen Vertraegen werden zusaetzlich die direkt betroffenen
  Konsumententests ausgefuehrt.
- Plan, PR-Beschreibung und `docs/ROADMAP.md` werden waehrend der Umsetzung nur
  bei tatsaechlicher Status- oder Scopewirkung aktualisiert; die Pflegeanlaesse
  in `AGENTS.md` und `docs/ROADMAP.md` („Pflege“) bleiben unberuehrt.
- Nicht ausgefuehrte Nachweise werden nicht als bestanden bezeichnet.

## 6. Materielle Abweichung

Materiell sind insbesondere Aenderungen an Scope, Architektur, oeffentlichen
APIs, Modulgrenzen, Abhaengigkeiten, Persistenz oder Wireformat, Safety,
Security, Recovery, Hardware, Bibliotheksauswahl, Build/Toolchain,
Akzeptanzkriterien oder Teststrategie.

Bei einer materiellen Abweichung:

1. Umsetzung anhalten;
2. Befund und Auswirkung dokumentieren;
3. Plan aktualisieren und committen;
4. neue exakte Plan-SHA vorlegen;
5. erneute Ownerfreigabe abwarten.

Fuer die Planrevision darf erneut ein nativer Planungsmodus verwendet werden;
freigabefaehig ist wiederum nur die vollstaendige neue Markdown-Planrevision
mit exakter SHA.

Kleine redaktionelle oder rein mechanische Anpassungen innerhalb des
freigegebenen Vertrags werden im Plan-/PR-Nachweis dokumentiert, ohne einen
Parallelvertrag zu erzeugen.

## 7. Builder und unabhängiger Full Review

Der ausführende Repository-Agent ist der Builder. Zu
seinen Aufgaben gehören Planerstellung, Implementierung, gezielte Tests,
notwendige Diagnose, CI- und Evidence-Aufbereitung sowie die Aktualisierung
des PR.

Nach einer tatsächlichen Implementation und vor der Übergabe an den
abschliessenden Independent Full Review führt der Builder als Bestandteil seines
Implementation Self-Checks auf dem Implementierungs-`HEAD` den versionierten
Runner-Aufruf aus:

```bash
bash scripts/run_pre_ready_gates.sh self-check
```

Im Plan-only-Stand wird kein Implementation-Self-Check ausgeführt. Der Self-Check
ist ein gezielter Draft-Nachweis; er ersetzt weder gezielte Fach- oder
Konsumententests noch den unabhängigen Full Review oder den vollständigen
Pre-Ready-Lauf. Runner-Entscheidung und Umfang stehen in
`CI_AND_QUALITY_GATES.md` („Builder-Static-Analysis-Self-Check“). Danach hält
der Builder für den externen Owner-/Reviewer-Schritt an.

Ein vom Owner gewünschter Slice-/Zwischenreview einzelner Umsetzungsschnitte ist
eine gezielte Code-, Vertrags- und Evidence-Prüfung des jeweiligen Schnitts. Er
erzwingt weder den Builder-Self-Check noch automatisch einen neuen Full Review.
Der Self-Check bleibt der einmalige Pflichtnachweis vor der Übergabe an den
abschliessenden Independent Full Review und wird bei materiellen späteren
Änderungen nach den bestehenden Regeln (Fix Verification, Materialität)
wiederholt. Er enthält nicht das statische Stack-Gate; dieses gehört zur
`esp`-Phase des Pre-Ready-Laufs.

Bei laufend fortgeschriebenen Evidence-Dateien zeigt der allgemeine Statuskopf den
neuesten verifizierten Stand mit Datum beziehungsweise `HEAD`; Statusangaben in
Schnittabschnitten sind historische Schnittnachweise und bleiben als solche
erkennbar. Ein Gate-Status wird nur mit dem tatsächlich verifizierten Nachweis
(Runner-Ausgabe oder GitHub-Commit-Status) als `PASS` ausgewiesen; Einzelphasen
ohne eigenen Nachweis werden nicht einzeln als `PASS` geführt.

Der formale Independent Review erfolgt grundsätzlich unabhängig vom Builder.
Der formale Review erfolgt über einen vom Owner festgelegten Reviewkanal
ausserhalb der Builder-Sitzung (unabhängig vom Builder). Welcher Kanal und
welches Modell verwendet werden, ist eine operative Ownereinstellung und keine
dauerhafte Architekturabhängigkeit.

Der Independent Reviewer prüft den gesamten relevanten aktuellen PR gegen den
freigegebenen Plan und das Issue sowie gegen Anforderungen und relevante ADRs
und Fachverträge. Das vollständige Review umfasst mindestens:

- Architektur, Correctness und Fehlerfälle;
- Safety, Security und Recovery, soweit betroffen;
- Tests und Evidence;
- SOLID, DRY und KISS;
- Ressourcen-, Hardware- und Lizenzwirkung, soweit betroffen;
- Dokumentationskonsistenz;
- unbeabsichtigte Dateien, Secrets und lokale Pfade.

Der Review endet nicht beim ersten oder auffälligsten Befund.

Für den unabhängigen Review gelten verbindlich drei Finding-Klassen:

- `BLOCKER`: Ein Finding sperrt den aktuellen PR nur, wenn ein Acceptance
  Criterion nicht erfüllt ist, nachweislich falsches Verhalten oder eine
  Regression vorliegt, ein Safety-, Security- oder Datenintegritätsproblem
  besteht, ein verbindlicher Architektur-, ADR-, API-, Persistenz-, Wireformat-
  oder sonstiger Vertragsverstoss vorliegt, ein erforderlicher Test oder
  Nachweis fehlt, ein Pflicht-Build, CI- oder Quality Gate fehlschlägt oder der
  genehmigte Scope nicht korrekt umgesetzt ist.
- `FOLLOW-UP`: Reale technische Schuld, konkreter zukünftiger Nutzen, ein
  bekanntes Risiko oder eine absehbare Anforderung, die den aktuellen PR nicht
  als Blocker sperrt.
- `NO-ACTION`: Rein theoretische Verbesserungen, Stilpräferenzen und
  hypothetische Zukunftserweiterungen. Sie erzeugen kein neues Issue.

Nach lokal begrenzten Korrekturen erfolgt grundsätzlich Fix Verification:

1. Verifikation aller zuvor offenen Blocker;
2. Review des Korrekturdiffs;
3. Prüfung direkt betroffener Verträge und Regressionen;
4. Bewertung, ob die Korrektur materiell über den bisherigen Reviewumfang
   hinausgeht.

Ein neuer Full Review ist nur erforderlich, wenn die Korrektur Scope,
Architektur, öffentliche Verträge, Persistenz/Wireformat,
Safety/Security/Recovery oder Laufzeitverhalten materiell verändert oder einen
breiten neuen Diff erzeugt. Nur rein redaktionelle Korrekturen ohne Bedeutungs-,
Scope-, Vertrags- oder Akzeptanzwirkung dürfen den bisherigen Reviewnachweis
behalten.

Die gleiche Regel gilt nach einer CI-Korrektur. Nach einem CI-Fehlschlag
dokumentiert der Agent Fehler, Auswirkung und gezielte Korrektur; nach der
Korrektur werden die zuvor offenen Blocker, der Korrekturdiff sowie direkt
betroffene Verträge und Regressionen per Fix Verification geprüft. Die
Rückstufung auf Draft und den erneuten Wechsel auf `Ready for review` führt nur
der Owner aus (`AGENTS.md`).

## 8. Convergence Gate

Ein Independent Review erhält aus Review-Sicht `GO`, sobald der Review den
Scope, die Implementation und die fuer die Draft-/Reviewphase erforderlichen
gezielten Tests und Nachweise bewertet hat, alle dabei relevanten Acceptance
Criteria erfuellt sind und `OPEN_BLOCKERS=0` gilt. Der vollstaendige
Pre-Ready-Lauf ist kein Bestandteil dieses Review-GO und keine Voraussetzung
fuer `INDEPENDENT_REVIEW=PASS`; er ist das naechste, separat autorisierte
Owner-Gate.

Das ist noch keine Freigabe fuer `Ready for review`. Die verbindliche
Gate-Reihenfolge, die Bedingungen des vollstaendigen lokalen Laufs und die
Ergebnisstatus stehen in `CI_AND_QUALITY_GATES.md` („Gate-Reihenfolge“). Das
bestehende Owner-Gate für Ready, Merge und Issue-Abschluss bleibt unverändert
(`AGENTS.md`).

## 9. Modell-/Compute-Governance

Der Standard-Builder ist die vom Owner konfigurierte kosteneffiziente
Builder-Konfiguration. Ein deutlich kostenintensiveres Modell ist kein normaler
nächster Schritt und darf nicht vorsorglich verlangt werden.

Eine Eskalation darf dem Owner vorgeschlagen werden, wenn der Standard-Builder
wiederholt am gleichen klar abgegrenzten technischen Problem scheitert, ein
reproduzierbarer Fehler trotz geeigneter Diagnose ungeklärt bleibt, eine
aussergewöhnlich schwierige und weitreichende technische Entscheidung ansteht
oder ein kritisches Safety-, Security-, Concurrency- oder Recovery-Problem
zusätzliche Modellleistung rechtfertigt.

Vor einer Eskalation ist zu prüfen, ob bessere Eingrenzung, bessere Evidence
oder ein präziserer Auftrag ausreichen. Der Agent wechselt das
kostenintensivere Modell nicht eigenmächtig, sondern legt dem Owner den
Eskalationsgrund vor. Eine genehmigte Eskalation gilt nur für den konkreten
Problemumfang; danach gilt wieder der Standard-Builder.

## 10. Tests und GitHub-CI

Waehrend der Draft-Phase werden nur passende gezielte lokale Tests ausgefuehrt
(siehe `CI_AND_QUALITY_GATES.md`, „Draft-Umsetzung“). Der Independent Review
bewertet Scope, Implementation und diese gezielten Nachweise. Die
vollstaendigen ausfuehrbaren Gatebefehle und die clang-tidy-Dateiliste stehen
ausschliesslich im dort referenzierten `scripts/run_pre_ready_gates.sh`.

Gate-Reihenfolge, Bedingungen des vollstaendigen lokalen Pre-Ready-Laufs,
Wrapper, Status `pre-ready/local`, Voraussetzungen fuer `Ready for review` sowie
Ausloesung und Pflichtcharakter der schweren GitHub-CI stehen ausschliesslich in
`CI_AND_QUALITY_GATES.md` („Gate-Reihenfolge“, „Vollstaendiger lokaler Lauf“,
„Pre-Ready-Status und Merge-Gate“, „GitHub-CI“). Der Reviewnachweis nach
Korrekturen, einschliesslich CI-Korrekturen, folgt Abschnitt 7.

## 11. Handover

Vor Sessionende, Kontextreset oder Agentenwechsel wird bei offenem PR genau ein
kanonischer `SESSION HANDOVER`-Kommentar gepflegt und danach angehalten. Der
Kommentar beginnt mit dem stabilen Marker
`<!-- SESSION_HANDOVER_CANONICAL -->`.

Der Handover nennt kompakt:

- Branch, aktuellen `HEAD` und freigegebenen Plan-Commit;
- erledigte und geaenderte Bereiche;
- ausgefuehrte Tests mit Ergebnis;
- offene Befunde, Risiken und Gates;
- naechsten konkreten Schritt.

Existiert bereits ein Top-Level-PR-Kommentar mit dem kanonischen Marker, wird
dieser Kommentar vollstaendig aktualisiert. Nur wenn noch keiner existiert,
wird einmalig ein neuer Kommentar erstellt. Der kanonische Handover enthaelt
nur den aktuellen Stand; fruehere Inhalte werden beim Update ersetzt. Diffs,
Plaene und Logs werden referenziert, nicht kopiert. Ist kein PR-Kommentar
moeglich, wird der fertige Text im Chat als nicht veroeffentlicht ausgegeben.

## 12. Abschluss und Ownerrechte

Der Agent aktualisiert Nachweise und haelt fuer das Ownerreview an. Die
Ownerrechte und die Verbote fuer den Agenten (Ready/Draft, Merge, Auto-Merge,
Force-Push, Branch loeschen, Issue schliessen) stehen in `AGENTS.md`.

Nach einem Owner-Merge wird `docs/ROADMAP.md` auf dem naechsten passenden Branch
aktualisiert, bevor neue Arbeit gestartet wird.
