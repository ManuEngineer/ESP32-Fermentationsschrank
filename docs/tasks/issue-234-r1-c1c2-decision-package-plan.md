# #234 – R1: Gemeinsamer Software-Integrations-PR zu #35 (V1, V2, W5/M4, B4) und Entscheidungsvorlage C1/C2 (Plan, Revision 7: reduzierter Abschlussumfang nach Ownerentscheid Variante B; Rev. 6 konsolidiert)

**Rev. 6, konsolidiert:** Planungsdelta nach Owner-Fachworkshop 2 (O-6 = B), ergänzt um die Abschlusskonsolidierung nach dem Review (Ownerentscheide K0, Q-A, Q-B, Q-C = A, Schutzparameter-Vorgehen A). Drei Dinge sind getrennt: (1) der **unabhängige Delta-Review** der Rev. 6 auf `2c589ff563293db622b3b2a1285c46e4959c426e` ergab `PASS` als Entscheidungsgrundlage und deckt das Konsolidierungsdelta nicht ab; (2) die **Ownerfreigabe** der konsolidierten Rev. 6 liegt auf `4170096ee38c13a6aabd2232be1250c22b98696e` als Entscheidungsgrundlage vor (`PLAN_REVIEW_GO=YES`, `OPEN_PLAN_BLOCKERS=0`); die Planungsphase ist damit abgeschlossen, ohne weitere allgemeine Planrevision; (3) materielle **Vertrags- und Umsetzungsfreigaben** stehen aus. §9 ist in place fortgeschrieben (Abgrenzung zu Rev. 5 in §9.0, Umsetzungsdelta in §9.5). Rev. 5 ist auf `44075ddadc76ffc526dbce64942faf3fe38666bf` als Entscheidungsgrundlage freigegeben. Bei Abweichungen gilt §9 vor §§1–8. **Rev. 7 (§10):** Der Owner hat den Abschlussumfang dieses PR ausdrücklich reduziert (Variante B); §10 geht hinsichtlich des Abschlussumfangs, der Statusführung und des I8-Bezugs §§1–9 vor, ändert aber weder Verträge noch Schutzanforderungen noch die Entscheidungsgrundlage Rev. 6. Bis zu gesonderter Vertragsfreigabe gelten die kanonischen Verträge unverändert.

Auftrag: „R1 – Anschluss an PR #229 / Issue #35“. Basis: `main` `67b79516ad818e2fabb7d44adf816309fc0285ca` (nach PR #233). Anknüpfung (keine erneute Gesamtplanung, keine neue Kampagnenmatrix):
[Plan Rev. 2 #32/#33](issue-32-33-joint-commissioning-evidence-plan.md) (D-5, O-1 bis O-12), [Gatepaket C1 §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233),
[#35-Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md). **Revision 4, korrigiert** (gemäß „PR #235 – Gezielte Plankorrektur Rev. 4“ und Nachtrag „R1-Anforderungsherkunft“, Review-Basis `dcbda93dbbb55317b83e19ca16ea79e6ec3f33ee`: W5-Vertragsabdeckung §8.3, Ressourcenbasis, Herkunft §8.9). **Revision 4** (Planungsdelta §8 gemäß „PR #235 – Workshop-Entscheide und nächstes Planungsdelta (I3/I5/I7)“, Basis reviewter HEAD `66024bae8722e614a9939b385b06e11388a7ec98`) konsolidiert die Owner-Entscheide zu I3/I5/I7 in §7.2, §7.5 und §8. **Revision 3** (Korrekturstand gemäß „PR #235 – Gezielte Plankorrektur Rev. 3“, Review-Basis `ab56f9f68170d188ea4092d9be995f3becc29810`: F-3, B4-Abgrenzung, W5-Präzisierung) erweitert den Plan auf demselben Branch gemäß „PR #235 – Gemeinsamer R1-Software-Integrationsauftrag“ (Ausgangsstand `219f4eae39331024b0e7877533da17c82c2edaa2`) um den gemeinsamen Software-Integrationsumfang (§7); §1–§6 und Anlage A gelten fort, soweit §7 sie nicht ausdrücklich ändert. Revision 2 setzte das Plankorrekturdelta Rev. 1 (Review-HEAD `b964b0602e43d45130ce5bae27af19fe737272b4`: B1, F-1, F-2, Präzisierung A.6) und den Nachtrag „Ownerentscheide zu Plan Rev. 1“ um; der Nachtrag ist keine Umsetzungs-, Parameter- oder Hardwarefreigabe. Dieser Plan-PR enthält den Roadmap-Sync nach #233 und die Entscheidungsvorlage (Anlage A); er ändert keine Anforderung.

```text
PLAN_REV2=APPROVED (5f0fefeb15861a802fad6934b030bb909e0d840b; S1_S2_DONE, nur Dokumentation)
PLAN_REV3=APPROVED (30abcc3779db7f2cd9a24d31e65fe73ed9ac371f; I1/I2/I4/I6 umgesetzt, Zwischenreview PASS auf 66024bae8722e614a9939b385b06e11388a7ec98)
PLAN_REV4=APPROVED (fde9d44a6485d8428cd5076435079fea23a8e2aa)
PLAN_REV5=APPROVED_AS_DECISION_BASIS (44075ddadc76ffc526dbce64942faf3fe38666bf)
PLAN_REV6=APPROVED_AS_DECISION_BASIS (4170096ee38c13a6aabd2232be1250c22b98696e)   REV6_INDEPENDENT_DELTA_REVIEW=PASS (2c589ff)
PLAN_REVIEW_GO=YES   OPEN_PLAN_BLOCKERS=0   PLANNING_PHASE=CLOSED
CONTRACT_CHANGES=NOT_APPROVED (nur begriffliche Klarstellung Q-A nachgeführt)   IMPLEMENTATION_GO_I3_I5=PENDING   VALUES_PROPOSED=NONE
K0=DECIDED   Q-A=ACCEPTED_CLARIFICATION   Q-B=ACCEPTED(#35)   Q-C=A (Vertragsziel; Vertragsfreigabe offen)   PROTECTION_PARAMETERS=BUNDLED(A)
INDEPENDENT_SLICES=I1,I2,I4,I6 (DONE)   CONDITIONAL_SLICES=I3,I5,I7 (Richtungen §9: O-5=L3 angestrebt, O-7a=M′ bevorzugt, O-7b/c=B mit Rückfall A, O-7d=B, O-8=B, O-9=A; Umsetzung nur nach Plan-, Vertrags- und Umsetzungsfreigabe; Rev. 7: aus dem Abschlussumfang dieses PR herausgenommen und offen, §10.3)
FINAL_EVIDENCE=I8 (Rev. 7: auf dem endgültigen reduzierten PR-Softwarestand nach §10; kein Gesamtkonformitätsnachweis; §§7.2, 7.3, 7.6)
F-3=DECIDED (kein automatischer Teilabschluss; Reduktion des Abschlussumfangs nur per separatem Ownerentscheid – dieser liegt mit Variante B vor, §10)
PLAN_REV7=APPROVED (6d12ad25883312a077857b9a66b1970ec6a4553d; Abschlussumfang Variante B, §10)   PLAN_REVIEW_GO=YES   OPEN_PLAN_BLOCKERS=0   KISS_REVIEW=PASS
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   G-P1/G-T/G-C1/G-P2/G-C2=NOT_GRANTED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Ziel und Nicht-Ziele

**Ziel (Rev. 3):** Ein zusammenhängender Software-PR (#235, Issue #234) koordiniert die konkret belegten digitalen Restarbeiten zu #35: V1 (firmwarefeste Grenzen), V2 (Restnachweise), W5/M4 (unabhängige Überwachung) und B4 (produktiver Rücksetzpfad). Abschlussziel ist ein softwareseitig verifizierter Stand
mit beiden gebauten ESP-IDF-v6.1.1-Profilen, dokumentierter Artefaktidentität, Konfiguration, Ressourcenberichten und digitalen Nachweisen (ab Rev. 7 bezogen auf den reduzierten PR-Softwarestand nach §10). Beibehalten: Roadmap-Sync nach #233, Entscheidungsvorlage in Gatepaket C1 §10 (Rev. 2, erledigt).

**Nicht-Ziele:** keine Werte, Vorschläge oder Empfehlungen zu Grenzen; keine Geräteaktion, keine Hardware-Testanleitung, kein Flash; keine Vertragslockerung, keine Freigabe, kein Wiederöffnen getroffener Entscheide; keine Zielbindung und keine Aussage zur physischen Eignung aus einem erfolgreichen Build;
keine zweite Evidenzmatrix, keine erneute Gesamtplanung, kein vorsorglicher Ausbau; keine Behandlung der #230-Qualifikation und der externen C1/C2-Nachweise (nur getrennt ausgewiesen); D-1 (`mdns`), #177. O-1 wird nur bei beabsichtigter Vertragsrevision behandelt; sie ist nicht beabsichtigt.

## 2. Verifizierte Ausgangslage (Live, 2026-12-10)

- PR #233 gemergt (`67b7951`), Independent Review `PASS`, `pre-ready/local=success` auf `fcda2dc` (`NOT_REQUIRED_MARKDOWN_ONLY`). Issue #232 und #230 sind `OPEN` (Schliessen beim Owner).
- Plan Rev. 2 #32/#33 und Gatepaket §9 sind gemergt; `C1=NOT_RUN`, `C2=BLOCKED`, alle Gates `NOT_GRANTED`.
- Befund: O-1 verweist auf „Q-1/Q-2“; diese Kennungen sind im Repository nirgends ausgeführt (Volltextsuche). Sie gelten als **historische Referenzlücke** und werden nicht als neue Fragen rekonstruiert; Anlage A.1 stützt sich auf den tatsächlichen Wortlaut von O-1, D-5, Trial-Plan §8 und Abhängigkeitsplan §4 (Ownerentscheid F-2).

## 3. Übernommene Entscheide (nicht erneut geöffnet)

D-1 bis D-5 (Plan Rev. 2 §2), E2 = Option A, D0, F1 (keine zusätzlichen vorgelagerten Tests), F2, E-1 bis E-4 (aufgelöst), `HW-33-06` `PASS` (nicht wiederholen), `HW-32-04/-05` `PASS` (nicht wiederholen),
Q-3/Q-4 entfallen/entschieden, M3 digital geschlossen (#227), Ü5 ist kein Vorgänger von C1.

**Ownerentscheide zu Rev. 1 (Nachtrag, ausdrücklich genehmigt):** F-1 Vorlage im bestehenden Gatepaket C1 §10 ohne dauerhaft gepflegte Kopie; F-2 Anlage A.1 auf Basis von O-1, D-5 und den bestehenden Verträgen, Q-1/Q-2 als historische Referenzlücke; A.6 #230 organisatorisch in die gemeinsame C1/C2-Qualifikationskampagne eingeordnet, eigenständige Upgrade-Nachweise und bestehende Sicherheits- und Freigabebedingungen unverändert, keine vorweggenommene Anrechnung oder Zielbindung.

## 4. Umsetzung Rev. 2 (ausgeführt: S1, S2; S3 nicht ausgelöst)

| Schnitt | Inhalt | Nachweis |
|---|---|---|
| S1 | Anlage A als neuer §10 „Entscheidungsvorlage für die Fachperson“ im bestehenden [Gatepaket C1](../audits/R1_C1_GATE_PACKAGE.md) (F-1: kein neues Dokument, keine Matrixkopie, **keine zweite dauerhaft gepflegte Vorlage**). Beim Verschieben werden relative Links angepasst (Anlage liegt in `docs/tasks/`, Gatepaket in `docs/audits/`, daher Präfixe `../tasks/`, `../`), und die Anlage in diesem Plan wird durch einen Verweis auf §10 ersetzt, der die freigegebene Plan-SHA nennt (der freigegebene Wortlaut bleibt über diese SHA in der Git-Historie nachvollziehbar) | Wortlautvergleich freigegebene Anlage (Plan-SHA) ↔ §10 ausser Linkpräfixen, im PR-Nachweis; Linkprüfung |
| S2 | Je ein Verweis in Plan Rev. 2 §9 (Kopfzeile der Tabelle) und `docs/ROADMAP.md`; keine Statusänderung der O-Punkte | Linkprüfung |
| S3 | Anpassung der Roadmap nur, wenn der Owner Antworten liefert (dann Ownerentscheid-Eintrag, kein Agentenentscheid) | – |

Markdown-only: `git diff --check`, `scripts/check_secrets.py`, Linkprüfung. Kein Build, kein Gerät. Independent Review, dann Pre-Ready nur auf Owneranweisung (erwartet `NOT_REQUIRED_MARKDOWN_ONLY`).

## 5. Abgrenzung (ersetzt durch §7)

Die Rev.-2-Abgrenzung „V1-Schnitt 3 und W5/M4 ungestartet, eigene PRs“ entfällt für diesen Scope (Owner-Integrationsauftrag). Unverändert gilt: V1 ist Vorgänger von `G-P2`/C2, nicht von C1; der Vorgängerstatus von W5/M4, B4 und der V2-Restlücken gegenüber `G-C2` ist weder belegt noch ausgeschlossen und wird nicht angenommen. Ohne übernommene fachliche Antworten bleibt der betreffende Punkt offen.

## 6. Owner-Fragen und Risiken

| Nr. | Frage / Risiko | Zuständig |
|---|---|---|
| F-1 | **Entschieden (Owner):** Vorlage in Gatepaket C1 §10, ohne dauerhaft gepflegte Kopie (S1) | – |
| F-2 | **Entschieden (Owner):** Anlage A.1 auf Basis O-1/D-5/Verträge; Q-1/Q-2 historische Referenzlücke, nicht rekonstruiert | – |
| F-3 | **Entschieden (Owner):** PR #235 bleibt der gemeinsame Software-Integrations-PR; **kein automatischer Teilabschluss** bei fehlenden Eingaben. Unabhängige Slices werden nach Planfreigabe bearbeitet, ausstehende Eingaben punktgenau zur Entscheidung vorgelegt. I3/I5/I7 bleiben im Umfang, bis ihre Voraussetzungen geklärt sind und der freigegebene Umfang umgesetzt oder ein fachlich begründeter Nichtbedarf **ausdrücklich** entschieden ist. Eine Reduktion des Abschlussumfangs erfordert einen separaten ausdrücklichen Ownerentscheid. **Rev. 7:** Dieser liegt als Variante B vor (§10). Kein neuer PR, kein zwischenzeitlicher Pre-Ready oder Merge | – |
| R-1 | Vorlage als Empfehlung oder Freigabe gelesen | Statuszeile; Vorlage ohne Wert, Empfehlung oder Freigabe; Review-Fokus |
| R-2 | O-1 als neue Abhängigkeit missverstanden | Plan Rev. 2 §10: aus O-1 folgt keine Abhängigkeit; bestehende Stufenfolge gilt |
| R-3 | Organisatorische Einordnung von #230 als vorweggenommene Anrechnung, Zielbindung oder Gate-Erfüllung gelesen | A.6: eigenständige Gates, offene vertragsgebundene Abgrenzung |

Rückfall: Branch verwerfen, `main` unverändert.

## 7. Erweiterung Rev. 3: Gemeinsamer Software-Integrations-PR zu #35

Grundlagen (keine zweite Evidenzmatrix, keine erneute Gesamtplanung): [V1-Schnitt-3-Plan Rev. 2](issue-35-schnitt3-v1-enforcement-plan.md), [V2-Plan](issue-35-v2-contract-evidence-plan.md), [Befundbericht](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md) (§8.3–§9.3), [Gatepaket C1 §§9–10](../audits/R1_C1_GATE_PACKAGE.md), [#35-Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md). Bestehende Anforderungen bleiben unverändert.

### 7.1 Begründung des gemeinsamen Scopes

- **Gemeinsame Berührungspunkte:** alle vier Themen betreffen dieselbe Kette (Interlock, Planner, Control Chain, Hauptschleife in `main/app_main.cpp`), dieselben Fixtures (`test_r1_control_chain_integration`) und dieselbe Imageidentität. Jede Codeänderung ändert den Image-Hash (`G-T` je Image); ein Zielstand mit **einem** Abschluss-Build vermeidet vier Hash-Brüche und vier Evidenzläufe.
- **Keine Gate- oder Vertragsänderung:** keine Anforderung wird gelockert; Vorgängerstatus gegenüber `G-P2`/`G-C2` bleibt wie in §5 (V1: Vorgänger von `G-P2`/C2, nicht C1; V2-Restlücken, W5/M4, B4: weder belegt noch ausgeschlossen).
- **Nur belegte Befunde:** Aufgenommen ist nur, was Befundbericht, V2-Plan oder Schnitt-3-Plan konkret als digitale Lücke ausweisen. Kein vorsorglicher Ausbau.
- **Stoppregel:** Ergibt ein Slice eine festgestellte Vertragsabweichung oder erforderte er Produktionscode außerhalb §7.2, wird angehalten und der Plan nach AGENT_WORKFLOW §6 revidiert und neu freigegeben.

### 7.2 Slices (einzeln prüfbar, im selben PR)

| Slice | Inhalt (konkret belegter Befund) | Art | Voraussetzung |
|---|---|---|---|
| I1 | **V2-digital:** V2-1 (F2: Feedback `Rejected` und unveränderte laufende Basis in der Kette, V2-Plan P2), V2-2 (Kette Planner-Feedback → Integralsperre im Watchdog-Fall), V2-3 (Akkumulator verwerfen im integrierten Aufbau), V2-5 (Auslöserouten R-a bis R-c: Erreichbarkeit im Produktpfad belegen, sonst Befund zur Erreichbarkeit). Ist ein Fall im Fixture nicht herstellbar, entsteht ein dokumentierter Befund, kein Produktionscode | Tests in `test_r1_control_chain_integration`; Befund in Befundbericht §10 | keine (unabhängig) |
| I2 | **V1-vorbereitend:** fehlender Negativtest des Run-Checkpoint-Decoders (P8) für einen **strukturell** ungültigen Planner-Satz (Befundbericht B1-F2) und weitere nur nach Pfadinventur P1–P11 belegte Testlücken; **ohne Zahlen**, gegen das bestehende `classifyActuatorPlannerParameters` | Tests (`test_run_checkpoint_codec`, ggf. weitere der Pfadinventur) | keine (unabhängig) |
| I3 | **V1-Erzwingung** (Schnitt-3-Plan S1, S3, S4) gemäß §8.4: Konstanten je Feld getrennt nach Unter-/Obergrenze, Erweiterung von `classify` (E2 = Option A, kein neuer Zustand), Konsistenz-`static_assert`, Einheits- und Pfadtests, Fixtures, Dokumentation, neue `SIM-`-Zeilen; Umfang je Feld nach §9.5 (angestrebt O-5 = L3: Kappe bleibt Serviceparameter, zusätzliche feste Schranke nur bei belegtem Schutzbedarf; geltender Vertrag unverändert) | Produktionscode, Tests, Doku | die in Gatepaket C1 §10 A.2 offenen Grundlagen fachlich qualifiziert und vom Owner übernommen **und** ausdrückliche I3-Umsetzungsfreigabe (O-6 = B umfasst sie nicht; die Freigabe dieses Plans ersetzt sie nicht) |
| I4 | **W5/M4-Entscheidungsgrundlage** (§7.4): je W5-Bereich Code-Anker, Mechanismus und Nachweisstand, Herstellerfakten ESP-IDF v6.1.1, Optionenübersicht ohne Empfehlung | Dokumentation in Befundbericht §10 (neu, kein neues Dokument) | keine (unabhängig) |
| I5 | **W5/M4-Umsetzung:** die getrennte Überwachung gemäß `SYSTEM_SAFETY_AND_RECOVERY` (alle Bereiche; Persistenzaufgabe, soweit für den Lauf kritisch) ist verbindlich. bevorzugter **Untersuchungskandidat** ist M′ (Abonnement der Hauptschleife am vorhandenen TWDT, §9.2; Ressourcenvergleich §8.3), nicht als nachgewiesene Erfüllung und nicht als abschließende Auswahl; keine zusätzliche Architektur auf Vorrat | Produktionscode (nur nach Freigabe) | O-7 a bis d fachlich qualifiziert bestätigt und vom Owner übernommen **und** das konkrete I5-Delta gegen den unveränderten Vertrag und diese Eingaben erneut beurteilt und freigegeben; kein Code vorher |
| I6 | **B4-Entscheidungsgrundlage** (§7.4): geltende #24-R1-Verträge, Trial-Semantik und historische Legacy-Regeln getrennt, vorhandene Mechanik, offene Anforderung an einen etwaigen neuen Pfad, Optionen ohne Empfehlung | Dokumentation in Befundbericht §11 (neu) | keine (unabhängig) |
| I7 | **B4: Nichtbedarf eines neuen produktiven Rücksetzpfads** (O-9 = A, Owner-Entscheid) gemäß §8.2: Begründung und Zuordnung vorhandener digitaler Nachweise; nicht belegte Vertragserfüllung und externe Eignung offen ausgewiesen; **keine** neue UI, API, Persistenz oder Resetmechanik; Status `DECIDED_NO_NEW_PATH`, `QUALIFICATION_OPEN` | Dokumentation in diesem Plan (§8.2); kein Produktionscode, kein weiterer Bericht | Plan Rev. 4 freigegeben; ein später als notwendig erkannter Pfad bräuchte Planrevision und neuen Ownerentscheid |
| I8 | **Abschlussnachweis** (§7.6, endgültiger Softwarestand, kein Zwischenabschluss): beide Profile v6.1.1 gebaut, Artefaktidentität, Konfiguration (schließt V2-6), Ressourcenberichte, digitale Nachweise | Evidence `docs/audits/ISSUE234_R1_SOFTWARE_TARGET_STATE_EVIDENCE.md` | alle Slices des Gesamtumfangs (ausgeführt oder durch ausdrücklichen Ownerentscheid als Nichtbedarf entschieden); endgültiger Codestand. **Rev. 7:** bezogen auf den durch Ownerentscheid Variante B reduzierten PR-Softwarestand (§10); V2-6 wird dabei nicht als geschlossen ausgewiesen |

### 7.3 Abhängigkeiten und Reihenfolge

I1, I2, I4, I6 sind **unabhängig** voneinander und von fachlichen Eingaben; sie werden nicht durch offene Punkte blockiert. I3 hängt an Eingaben (O-2 bis O-6), I5 an I4, Planfreigabe Rev. 4 und O-7 a bis d, I7 ist nach O-9 = A reine Dokumentation (§8.2) ohne Produktionscode. I8 folgt als letzter Slice und bezieht sich auf den **endgültigen** Softwarestand des Gesamtumfangs, nicht auf einen Zwischenabschluss (ab Rev. 7: des nach §10 reduzierten PR-Umfangs; der spätere Gesamtnachweis nach den ausstehenden Implementierungen wird nicht vorweggenommen). Vorgeschlagene Reihenfolge: I2, I1, I4, I6, [I3, I5, I7, sobald ihre Voraussetzungen erfüllt sind], I8. Berührte Stellen: `test_r1_control_chain_integration` (I1, I3-Fixtures), `classifyActuatorPlannerParameters` und Konsumenten (I2, I3), `main/app_main.cpp`/`sdkconfig.defaults` (nur I5), Interlock/Application werden von I7 nicht berührt.

### 7.4 Erarbeitete digitale Entscheidungsgrundlagen (Stand `main` `67b7951`, ESP-IDF-Checkout `v6.1.1`; Beobachtungen, keine Eignungsaussage, nichts ausgeführt)

**W5/M4 (Quellen: Code, `esp_task_wdt.h`, `docs/en/api-reference/system/wdts.rst` im Checkout v6.1.1, `SYSTEM_SAFETY_AND_RECOVERY`):**

| W5-Bereich | Code-Anker | Heutiger Mechanismus |
|---|---|---|
| Sensorerfassung | `lib/device_platform_esp_idf/src/ds18b20_sampler_task.cpp` (eigene Task, `xTaskCreatePinnedToCore`, Schleife mit `vTaskDelay`) | Frische über Probenalter; nicht im TWDT abonniert |
| Regel- und Sicherheits-/Fehleraufgabe | kein eigener Task: `application.update()` in der `for (;;)`-Hauptschleife von `main/app_main.cpp` (Task „main“), je Durchlauf `vTaskDelay(kCooperativeYieldTicks)` | keine Task-Überwachung nachgewiesen |
| Persistenzaufgabe („soweit für den Lauf kritisch“) | kein eigener Task; Persistenzkoordination läuft im Anwendungsaufruf derselben Hauptschleife | keine Task-Überwachung nachgewiesen; Einordnung siehe Präzisierung unten |
| Aktoranforderungs-Watchdog | Planner (#23) | vorhanden |
| Hauptsystem | **historisch** (Befundbericht §8.4, Source-HEAD `898e228` von PR #226, ESP-IDF v6.1): TWDT aktiv (5 s, Idle-Tasks beider Kerne, `CONFIG_ESP_TASK_WDT_PANIC` nicht gesetzt), IWDT 300 ms, Bootloader-WDT 9000 ms; **versionierte** `sdkconfig.defaults*` setzen keine Watchdog-Option. **Auf den aktuellen Stand bezogen** ist nur belegt, dass `sdkconfig.defaults*` keine Watchdog-Option setzen; die Projekt-`sdkconfig` im Arbeitsbaum ist lokal und unversioniert (git-ignoriert) und daher kein Nachweis für HEAD und v6.1.1. Die aktuelle Effektivkonfiguration beider Profile wird erst in I8 an den Build gebunden erhoben (V2-6) | ESP-IDF-Voreinstellung (historisch belegt, aktuell in I8 zu bestätigen) |

Herstellerfakten (v6.1.1): Der TWDT überwacht standardmäßig die Idle-Tasks und erkennt damit Tasks, die zu lange nicht yielden; weitere Tasks sind per `esp_task_wdt_add`, beliebige Nutzer per `esp_task_wdt_add_user` abonnierbar und müssen `esp_task_wdt_reset`/`esp_task_wdt_reset_user` aufrufen; bei Timeout wird standardmäßig nur gewarnt (Backtrace), ein Panic folgt nur mit `CONFIG_ESP_TASK_WDT_PANIC` bzw. `trigger_panic` (Standard: aus).
**Herleitung (nicht getestet, `NOT_RUN`):** Die Hauptschleife yieldet in jedem Durchlauf. Eine logische Blockade innerhalb eines weiter yieldenden Durchlaufs wird von den Idle-Task-Abonnements nicht erkannt; eine nicht yieldende Schleife erzeugte nur Warnung und Backtrace, also keine Sicherheitsreaktion im Sinn von `SYSTEM_SAFETY` („Peltier sofort AUS, dann Lüfterreaktion“). Daraus folgt keine Eignungsaussage und keine Konfigurationsempfehlung.
**Präzisierung „Persistenzaufgabe, soweit fuer den Lauf kritisch“ (`SYSTEM_SAFETY_AND_RECOVERY`):** Die Einschränkung betrifft ausschließlich die Persistenzaufgabe: sie ist nur überwachungspflichtig, soweit sie für den Lauf kritisch ist. Der Vertrag beziffert nicht, welche Persistenzvorgänge laufkritisch sind; diese Einordnung ist fachlich (O-7 a) und wird weder angenommen noch vom Agenten vorgenommen. Die übrigen fünf Bereiche sind unbedingt zu überwachen. Eine heute nicht erfüllte verbindliche Anforderung bleibt als **Lücke** ausgewiesen; ein Mechanismus ohne Erfüllungsnachweis ist keine gleichwertige Erfüllung.
**Gegenstände der Beurteilung (O-7, nicht entschieden, keine Empfehlung, keine Werte):** (a) wie und mit welchem Nachweis jeder Bereich die Anforderung erfüllt; (b) der Reaktionsvertrag bei Timeout (Meldung, Panic/Reset) im Verhältnis zu „kein automatischer Neustart als erste Reaktion“; (c) der unbekannte Ausgangszustand im Reset (`HW-33-02`); (d) die Gate-Relevanz. Die Voreinstellung zu belassen ist **keine** Erfüllung, sondern der heutige Lückenstand.

**B4 (Quellen: `SAFETY_AND_FAULTS` Zeilen 26–28 und 86–92, `ACTUATOR_TIMING` „Issue #24 Release-1-Grenze“, Trial-Plan §7, `SYSTEM_SAFETY_AND_RECOVERY` „SAFE_BOOT“, `actuation_interlock.*`).** Drei Ebenen werden getrennt geführt:

| Ebene | Inhalt | Status |
|---|---|---|
| **A. Geltende #24-R1-Verträge** | `SAFETY_AND_FAULTS` (verbindlicher #24-R1-KISS-Interlockvertrag, Z. 26–28): kein generischer persistenter Safety-Latch, kein Restart-Zähler, kein Resetzeitfenster, **keine Service-PIN-Pflicht**, Ack ist Anzeige und löscht weder Ursache noch Gate, jeder Boot validiert neu und erzeugt weder `Allowed` noch automatisch aktivierendes Resume. `ACTUATOR_TIMING` (#24-Grenze): Watchdog-Latch ist RAM-Latch je Boot; Reset im selben Boot nur über `applyExternalWatchdogFaultReset()` mit frischer Evidenz und explizitem Pfad; neue Request oder Ack löschen nicht; Reboot startet erneut all-off. `SYSTEM_SAFETY` (`SAFE_BOOT`): „Service-PIN ist kein #24-R1-Vertrag“. Diese drei Stellen sind untereinander **konsistent**; zur Lesart des Satzes „Ein Neustart ist kein Fehlerreset“ (`SAFETY_AND_FAULTS`, „Grundsaetze“) gilt die angenommene Klarstellung Q-A (§9.4) | geltend, unverändert |
| **B. Trial-Semantik** | Trial-Plan §7: Thermal-Latch flüchtig; Rearm = Neustart und erneutes `thermal set`; Parameter nie persistent; ein produktiver Service-PIN-Reset mit Stabilitätsprüfung ist **nicht** Teil des Trials | geltend für den Trial, unverändert |
| **C. Historische Legacy-Regeln** | `SAFETY_AND_FAULTS` „C2-Legacy/Future“ (ab Z. 86–92 ausdrücklich „kein #24-R1-Vertrag“): u. a. Fehler zurücksetzen mit fünf Bedingungen und Service-PIN-Berechtigung | historisch, **nicht** R1-Vertrag; nur referenzierbar |

**Befund (digital):** `resetRequestWatchdog` hat im Produktpfad keinen Aufrufer (nur Tests); für den Thermal-Latch gibt es keinen produktiven Rücksetzpfad. Das ist mit Ebene A und B vereinbar: Rücksetzen geschieht per Neustart; für den Watchdog-Latch besteht im selben Boot zusätzlich der explizite Planner-Pfad (Ebene A) ohne produktiven Aufrufer.
**Offene Anforderung (getrennt):** Ob ein **neuer** produktiver #35-Rücksetzpfad in R1 benötigt wird, und welche Anforderung (Auslöser, Berechtigung, Vorbedingungen, Vorgängerrolle gegenüber C2/Produktbetrieb) er erfüllen müsste, ist **nicht definiert** und Gegenstand von O-9 a/b. Diese Korrektur schafft keinen Rücksetzvertrag und keine Implementierung; die Ebenen A bis C werden nicht vermischt.
**Entscheid zu O-9:** Option (1) (kein neuer produktiver Pfad; Rücksetzen bleibt der Neustart gemäß Ebene A/B) ist vom Owner entschieden (O-9 = A, §8.2); die früher geführten Optionen (2) neuer Pfad und (3) andere Gestaltung entfallen für R1, solange kein neuer Bedarf erkannt und entschieden wird.

### 7.5 Fachliche Eingaben punktgenau (aus Gatepaket C1 §10; nichts erfunden)

| Slice | Benötigte Eingabe | §10 | Folge bei Ausbleiben |
|---|---|---|---|
| I3 | Richtungen je Parameter entschieden (§9.1). Offen: die je Punkt fehlende Grundlage, die Werte der beiden bestätigten Schutzuntergrenzen, die Vertragsfreigaben der gewünschten Änderungen und die I3-Umsetzungsfreigabe | A.2 | V1 bleibt offen; Vorgänger von `G-P2` nicht erfüllt |
| I5 | Richtungen entschieden (§9.2, §9.3). Offen: Abdeckung, Reaktion und Zeitbudget, Zustand im Reset, Gate-Zuordnung, Vertragsrevision und I5-Umsetzungsfreigabe; außerdem Effektivkonfiguration und Fehlerbehandlung beim Abonnement | A.3 | W5/M4 bleibt offen; digitale Grundlagen liegen vor |
| I7 | **entschieden:** O-9 = A (kein neuer produktiver Pfad). Offen bleibt nur die fachliche Bestätigung des Nichtbedarfs und die Eignung; keine neue Eingabe für eine Implementierung | A.5 | I7 bleibt `QUALIFICATION_OPEN`; kein Code |
| (I1) | nicht Voraussetzung; O-8 = B: Restkriterien ohne separate Kampagne in den vorhandenen Arbeitspaketen geführt (§9.4) | A.4 (O-8) | V2-Konformität insgesamt weiter nicht belegt |
| O-1 | **nicht behandelt**: keine Vertragsrevision beabsichtigt | A.1 | bestehende Stufenfolge gilt |

### 7.6 Tests, Abschluss, Review

- **Je Slice** gezielte lokale Tests des betroffenen Bereichs (u. a. `test_r1_control_chain_integration`, `test_run_checkpoint_codec`, bei I3 die in Schnitt-3-Plan §6 genannten Tests), ohne Merge und ohne vollständigen Pre-Ready-Lauf je Slice. Gezielte Zwischenreviews nach Bedarf auf Owneranweisung.
- **I8 (Abschlussnachweis, Builder-Evidenz getrennt von Pre-Ready und CI, Muster #231):** beide Profile `esp32_bringup` und `esp32_release` auf dem Implementierungs-`HEAD` mit v6.1.1 sauber bauen; je Profil Source-HEAD, App-Binary (Größe, SHA-256), Projekt-`sdkconfig` (SHA-256) und Effektivkonfiguration inklusive Watchdog-Optionen (schließt V2-6 nur im vollen Umfang; Rev. 7: V2-6 wird im reduzierten Umfang nicht als geschlossen ausgewiesen, §10.5 Nr. 3; Vergleich zum dokumentierten Stand), `esp_idf_size`-Ressourcenbericht mit Vergleich zum Vorstand (bei Codeänderung zusätzlich `app_main`-Stackframe), Liste der ausgeführten digitalen Nachweise. Berührt eine Änderung die Reserve-Grenzen, wird angehalten und dem Owner vorgelegt. **Kein** Rückschluss auf Zielbindung, Eignung oder Hardwarefreigabe; Zielbindung setzt ausschließlich der Owner (O-10). #230-Qualifikation (Q-230-1, F-U1 bis F-U3, NVS) und externe C1/C2-Nachweise (K1–K8, `HW-33-01..05`, `REAL_PELTIER_TEST`) werden in der Evidence getrennt und offen ausgewiesen.
- **Abschluss:** Builder-Self-Check (`self-check`) nach der Implementation, Independent Review des gesamten PR, danach Pre-Ready (`host` und `esp`) nur auf Owneranweisung auf dem finalen `HEAD`; `Ready`/Merge beim Owner. Der bisherige Review deckt nur den Dokumentationsschnitt (Rev. 2) ab; der erweiterte Umfang wird als Ganzes reviewt.
- **Fehlende Eingaben (F-3, entschieden):** Es gibt keinen automatischen Teilabschluss. Unabhängige Slices (I1, I2, I4, I6) werden nach Planfreigabe bearbeitet; für I3/I5/I7 werden die ausstehenden Eingaben punktgenau (§7.5) zur Entscheidung vorgelegt. I3/I5/I7 bleiben im vorgesehenen Umfang, bis ihre Voraussetzungen geklärt sind und der jeweilige freigegebene Umfang umgesetzt oder ein fachlich begründeter Nichtbedarf **ausdrücklich** vom Owner entschieden ist. Eine Reduktion des Abschlussumfangs braucht einen separaten ausdrücklichen Ownerentscheid. Solange I3/I5/I7 offen sind, wird V1/W5/M4/B4 nicht als erfüllt ausgewiesen, und der PR wird nicht als abgeschlossen geführt; Pre-Ready und Merge erfolgen erst am Ende des Gesamtumfangs. **Rev. 7 (ausdrücklicher Ownerentscheid Variante B, §10):** Der Abschlussumfang dieses PR ist reduziert; I3/I5/I7 und die zugehörigen Nachweise sind damit nicht erledigt, sondern aus diesem PR herausgenommen und offen; V1/W5/M4/B4 werden weiterhin nicht als erfüllt ausgewiesen. Pre-Ready und Merge erfolgen am Ende des reduzierten Umfangs, nur auf Owneranweisung.

### 7.7 Risiken und Synchronisierung

| Nr. | Risiko | Gegenmaßnahme |
|---|---|---|
| R-4 | Scope-Aufblähung durch bedingte Slices; umgekehrt stiller Teilabschluss (ab Rev. 7: nur der ausdrückliche Scopeentscheid §10, kein stiller) | Stoppregel §7.1; I5/I7 erst nach Plan-Delta; kein vorsorglicher Code; Umfangsreduktion nur per separatem Ownerentscheid (F-3) |
| R-5 | Test-Slice deckt Vertragsabweichung auf | Stopp, Befund, Planrevision; keine stille Korrektur |
| R-6 | Erfolgreicher Build als Eignung oder Zielbindung gelesen | I8-Ausschluss, Statuszeilen, Review-Fokus |
| R-7 | Evidence veraltet nach späterem Commit | Evidence nennt den Source-HEAD; Pre-Ready erst auf finalem `HEAD` |
| R-8 | Imageänderung bricht Hash-Bindung historischer Evidenz | historische Bindung bleibt historisch (D-2); neue Bindung nur durch Owner |

Synchronisiert werden mit diesem Plan-Commit: Issue #234 (Titel, Scope, Referenz zu #35), PR #235 (Titel, Beschreibung) und der Roadmap-Verweis.

---

## 8. Planungsdelta Rev. 4: I7, I5, I3 und Ressourcenpräzisierung I8

Dokumentation (Befundbericht §11.2 präzisiert; kein weiterer Bericht); keine Firmwareänderung, kein Build, keine Geräteaktion, keine Änderung der Stufenfolge oder der Gates, keine Hardware-/Aktorfreigabe. Physische Sicherheitsbeurteilung und fachliche Grenzwertqualifikation bleiben bei einer qualifizierten erwachsenen Fachperson.

### 8.1 Übernommene Owner-Entscheide (nicht erneut geöffnet)

| Entscheid | Inhalt | Wirkung |
|---|---|---|
| O-9 = A | für R1 keine zusätzliche produktive Resetfunktion; bestehender Recovery-/Clear-Vertrag unverändert | I7 wird Nichtbedarf-Dokumentation (§8.2) |
| O-7, Richtung | Espressif-first, kleinstmögliches Software-Delta auf Basis von I4, Ressourcen als Auswahlkriterium; a: M′ bevorzugt, b/c: B mit Rückfall A, d: kriterienspezifisch; Eignung offen | I5 Untersuchungskandidat (§9.2, §9.3), keine Implementierung vorher |
| O-5 = L3 | Impulsakkumulator-Kappe bleibt konfigurierbarer Serviceparameter; zusätzliche feste Schutzgrenze nur bei belegtem Schutzbedarf; angestrebte Richtung, geltender Vertrag unverändert; E2 = A | I3-Umfang (§9.1, §9.5) |
| Ressourcen | `docs/RESOURCE_BUDGET_AND_MAINTENANCE.md` (R1-RAM-Referenzbasis PR #174, LVGL-Pool 49 152 B) massgebend; knappe RAM-/Stackreserven sind Auswahlkriterium | §8.3 Variantenvergleich, §8.5 I8 |

**Produktkontext (Owner-Präzisierung):** Consumer-Fermentationsschrank, kein Medizintechnikprodukt. Zusätzliche Komplexität und RAM-/Stack-/Heap-Bedarf müssen durch den tatsächlichen R1-Scope begründet sein. Das ändert keine Anforderung und kein Safety-Gate; Herkunft und Geltung der berührten Anforderungen stehen in §8.9.

### 8.2 I7 – B4: Nichtbedarf eines neuen produktiven Rücksetzpfads (O-9 = A)

**Begründung (aus geltenden Quellen, Befundbericht §11):** Ebene A (`SAFETY_AND_FAULTS`, `ACTUATOR_TIMING`, `SYSTEM_SAFETY`) verlangt für R1 weder Service-PIN noch persistenten Latch, Restart-Zähler oder Resetzeitfenster; der Watchdog-Latch ist ein RAM-Latch je Boot und geht beim Neustart verloren; der Reboot startet all-off und jeder Boot validiert neu (zur Aussage „Ein Neustart ist kein Fehlerreset“ siehe Klarstellung Q-A in §9.4); Ebene B (Trial-Plan §7) legt Thermal-Rearm als Neustart plus `thermal set` fest. Ein zusätzlicher produktiver Pfad ist dafür nicht erforderlich. Er würde neue Bedien-, Berechtigungs- und Persistenzanforderungen erzeugen, die keine geltende Anforderung begründet (kein neuer Vertrag, Ebene C bleibt Legacy).

**Zuordnung vorhandener digitaler Nachweise (Host, Stand `66024ba`; keine neuen Tests):**

| Aussage | Nachweis |
|---|---|
| Watchdog-Latch bleibt bis zum expliziten Reset; neue Auswertungen und Ack löschen nicht | `test_watchdog_fault_is_sticky_until_explicit_reset`, `test_acknowledgement_is_presentation_only` (`test_actuation_interlock`); `test_v2_p3_…` (Kette) |
| Reset nur mit frischer Evidenz, RAM-only | `test_watchdog_reset_requires_fresh_evidence_and_is_ram_only` |
| Latch überdauert SAFE_BOOT-Freigabe bis zum expliziten Reset (Interlock-Ebene) | `test_watchdog_fault_survives_safe_boot_clear_until_explicit_reset` |
| Neuaufbau der Anwendung nach Trip startet fail-closed | `test_m3_ack_is_independent_and_watchdog_survives_until_rebuild` (`SIM-35-06`) |
| Thermal-Latch flüchtig, verweigert Konfiguration, wird nicht gelöscht | `test_latch_refuses_configuration_and_survives_clearing` (`test_thermal_safety_supervisor`); Quellkommentar `thermal_safety.hpp` („cleared only by a restart“) |

**Offen ausgewiesen (nicht belegt):** Neustart nach Trip am Gerät und Verhalten der Ausgänge im Reset (`NOT_RUN`, `HW-33-02`/V2-4); externe Eignung des Neustarts als einzigem Rücksetzweg im Betrieb; die vertragliche Möglichkeit des expliziten Planner-Resets im selben Boot besteht, hat aber keinen produktiven Einstieg und ist keine nachgewiesene Produktfunktion (Befundbericht §11.2). **Status:** `DECIDED_NO_NEW_PATH`, `QUALIFICATION_OPEN`; I7 wird nicht als technisch oder fachlich qualifiziert ausgewiesen. Es entsteht keine UI, API, Persistenz oder Resetmechanik. Ein später erkannter Bedarf bräuchte Planrevision und Ownerentscheid.

### 8.3 I5 – W5/M4: Vertragsabdeckung und ressourcenschonender Untersuchungskandidat (Planung; keine Konfiguration, keine Zeitwerte, keine Implementierung)

**Auswahlrichtung:** M′ ist der vom Owner bevorzugte Untersuchungskandidat (§9.2). Der folgende Vergleich der Varianten ist die Ressourcen- und Abdeckungsgrundlage.

**Verbindliche Anforderung (nicht Gegenstand der Auswahl):** `SYSTEM_SAFETY_AND_RECOVERY`, „Getrennte Ueberwachung“: mindestens getrennt überwacht werden Sensorerfassung, Regelaufgabe, Sicherheits- und Fehleraufgabe, Aktoranforderungs-Watchdog, Persistenzaufgabe (soweit für den Lauf kritisch) und Hauptsystem/Task-Watchdog. O-7 a entscheidet **nicht** über die Geltung, sondern über die belegte Erfüllung und Eignung. Die Anforderung nennt keine Implementierungsform (keine Task-Zahl); ob eine Erweiterung über den Kandidaten hinaus nötig ist, ist anhand der Vertragsabdeckung zu beurteilen, nicht aus der Anzahl der Bereiche abzuleiten.

**Vorhandene Struktur (wiederverwendbar):** TWDT von ESP-IDF v6.1.1 (historisch aktiv, Idle-Tasks, aktuell in I8 zu bestätigen); Ausführungsstruktur: Task „main“ mit `for (;;)`-Schleife (`main/app_main.cpp`, enthält `application.update()` und damit Regel-, Sicherheits-/Fehler- und Persistenzausführung sowie UI/Netzwerk-Poll) und `ds18b20_sampler` (eigene Task, `Ds18b20Sampler::run`, freigegebenes Budget Stack 4096 B, Beobachtung 1376 B, #190/C3). Herstellerfakten (gelesen, v6.1.1): `esp_task_wdt_add(NULL)` abonniert die aufrufende Task; `esp_task_wdt_reset()` füttert ohne Allokation (kurze Critical Section; Quelle `task_wdt.c`); jeder Abonnement-Eintrag ist ein einmaliges `calloc` von `sizeof(twdt_entry_t)`; `esp_task_wdt_isr_user_handler` ist ein schwacher Hook; ein Panic folgt nur mit `CONFIG_ESP_TASK_WDT_PANIC` (Voreinstellung `n`).

**Je W5-Bereich: Lücke, Delta, Nachweisstand**

| W5-Bereich | Verbleibende Lücke heute | Kandidat M | Nachweisstand mit Kandidat M (Erfüllung in keiner Zeile belegt) |
|---|---|---|---|
| Sensorerfassung | Task nicht überwacht | Abonnement der Sampler-Task zu Beginn von `run()` und ein Reset je Schleifendurchlauf | Build/Konfiguration digital (I8); Funktion und Zeitverhalten extern (`NOT_RUN`) |
| Regel-, Sicherheits-/Fehleraufgabe | keine Überwachung des Fortschritts der Hauptschleife | Abonnement der Task „main“ vor der Schleife und ein Reset je Schleifendurchlauf (Stelle ist Gegenstand O-7 a) | wie oben; die drei Ausführungsbereiche der Schleife sind mit **einem** Eintrag nicht einzeln unterscheidbar; ob das die getrennte Überwachung erfüllt, ist **nicht belegt** |
| Persistenzaufgabe (soweit laufkritisch) | wie Regelaufgabe; laufkritische Einordnung fachlich (O-7 a) | durch denselben Schleifeneintrag mitüberwacht, keine eigene Task vorhanden | Einordnung offen |
| Aktoranforderungs-Watchdog | – | unverändert (Planner #23) | belegt (§8.1 Befundbericht, §10.1) |
| Hauptsystem / Task-Watchdog | Voreinstellung (Idle-Tasks) erkennt keine blockierte, aber yieldende Schleife | die obigen Abonnements ergänzen die Idle-Überwachung; keine Konfigurationsänderung im Delta | Effektivkonfiguration beider Profile in I8 |

**Wirkung ohne Reaktion:** Mit der Voreinstellung (kein Panic) erzeugt ein Ausbleiben des Resets nur Warnung und Backtrace, **keine** Sicherheitsreaktion im Sinn von `SYSTEM_SAFETY`. Kandidat M kann das Ausbleiben des Schleifenfortschritts erkennbar machen, schafft aber keine Reaktion. Reaktionsvertrag (O-7 b), Ausgangszustand im Reset (O-7 c), Gate-Relevanz (O-7 d), Timeout-Werte und Konfiguration bleiben offen; das Delta setzt sie weder voraus noch nimmt es sie vorweg. Die Voreinstellung zu belassen ist keine Erfüllung.

**Variantenvergleich vor Auswahl (Ressourcen gegenüber der aktuellen Basis; Schätzung, Quellen und nicht bestimmbare Anteile gekennzeichnet; keine Bytegenauigkeit):**

Basis (Quellen, Gate-Kontext angegeben): **Akzeptierte R1-RAM-Referenz (48-KiB-LVGL-Pool, PR #174; [`R1_RAM_LVGL48_HW_EVIDENCE.md` §3](../audits/R1_RAM_LVGL48_HW_EVIDENCE.md#3-basis-messung-und-vergleich-64-kib-s6--48-kib), Hardwaremessung, Einzelwerte an Messpunkten):** freier Heap 37 176 B (`after_ui_init`), 35 084 B (`stable_home_wifi`), 32 420 B (`stable_ap_only`), 28 600 B vor Netzwerkmoduswechsel mit Client; größter Block dort 24 576 B; Low-Water-Mark beim Moduswechsel 20 612 B; niedrigster Main-Stack-HWM 6 256 B von 24 576 B. Die älteren 64-KiB-Werte aus S6/S8 (u. a. 12 288 B, 7 168 B, 4 124 B, 5 936 B) sind **Historie und nicht die Referenz**. **Spätere Einzelmessung** (#222 Lauf 2, `REVIEWED_HEAD` `0fe145e5894c61e7f6f1370a0211210d6806cde1`, Trial-App, bediente Sitzungen, mit der Referenz nicht direkt vergleichbar): Stack-Reserve 5 536 B (Vergleichswert #192, vom Owner akzeptiert: 5 432 B), Heap-Tiefststand 15 248 B, größter Block ab 22 528 B. **Statisch (Build-Evidenz):** DRAM Release v6.1.1 93 739 B belegt, 86 997 B statische Regionsreserve, IRAM 102 535 B (`ISSUE230_…_EVIDENCE.md`, dortiger Source-Stand; keine Heap-Aussage). **Konfiguriert:** LVGL-Pool 49 152 B, Main-Task-Stack 24 576 B, Sampler-Stack 4 096 B (beobachteter Bedarf 1 376 B bei Bring-up, #190/C3). **Die Laufzeitreserven des aktuellen Stands sind nicht nachgewiesen.** Keine neue Ressourcen-SSOT und keine Grenzwerte.

| Variante | Statisch DRAM/IRAM | Dauerhafter/dynamischer Heap | Task/Stack/RTOS-Objekte | Abdeckung | Beurteilung |
|---|---|---|---|---|---|
| **V0** Zustand belassen | 0 | 0 | 0 | Lücke bleibt | keine Erfüllung |
| **M** (Untersuchungskandidat: Abonnement + Reset an zwei vorhandenen Tasks) | 0 B neue Variablen (nur wenige Aufrufstellen in Flash, Größe nicht bestimmbar vorab) | 2 einmalige Allokationen à `sizeof(twdt_entry_t)` = 16 B (3 Zeiger + `bool`, 32-Bit-Layout aus dem Quelltext abgeleitet) zuzüglich Allokator-Overhead (nicht bestimmbar); **keine** wiederkehrende Allokation (Reset ohne Allokation, aus Quelle gelesen) | 0 neue Tasks, 0 RTOS-Objekte; zusätzliche Aufruftiefe von `esp_task_wdt_reset` auf dem Stack von „main“ und Sampler (Rahmengröße nicht vorab bestimmbar) | gemeinsame Fortschrittsüberwachung: Sensor-Task und Schleife (Regel/Sicherheit/Persistenz **zusammen**), Idle bleibt; getrennte Überwachung je Bereich **nicht belegt** | ressourcenschonendster Kandidat mit Erkennungswirkung; weder W5-Erfüllung noch abschließend ausgewählt |
| **F** M + `esp_task_wdt_add_user` je Bereich der Schleife | +4 B Handle je Nutzer (statisch) | +16 B je Nutzer, einmalig | 0 | je Schleifenschritt ein eigener Eintrag (sequentielle Schleife; ob das eine unabhängige Überwachung im Sinn der Anforderung ist, nicht belegt) | Notwendigkeit anhand der Vertragsabdeckung zu beurteilen; weder gewählt noch ausgeschlossen |
| **S** eigene Supervisor-Task/Queue/Zustandskopie | Task-Stack aus internem RAM (mindestens ein Stack im KiB-Bereich) plus TCB, Queue und Kopie | Heap für Objekte | +1 Task | nicht untersucht | derzeit nicht vorgeschlagen: Notwendigkeit nicht belegt, belastet knappe Reserve, Eigenbau gegenüber Espressif-Mechanismus |
| **H** Reaktion über `esp_task_wdt_isr_user_handler` oder `CONFIG_ESP_TASK_WDT_PANIC` | Handler: Code in Flash/IRAM (IRAM-Eignung nicht geprüft); Kconfig: 0 | 0 | 0 | betrifft die Reaktion, nicht die Erkennung | gehört zu O-7 b/c; nicht Teil dieses Deltas |

**Stand der Auswahl:** Es gibt **keine abschließende Auswahl**. Bevorzugt untersucht wird M′ (§9.2); weder Vertragsabdeckung noch Ressourcenbedarf sind vollständig belegt, ein Ressourcenkonflikt ist damit weder festgestellt noch ausgeschlossen. Nicht bestimmbar sind die Rahmengröße der zusätzlichen Aufrufe und der Allokator-Overhead; aktuelle Laufzeitreserven sind nicht nachgewiesen. Offen bleiben Reaktion, Effektivkonfiguration, Fehlerbehandlung und fachliche Eignung. **Vor einer Umsetzung** wird das konkrete I5-Delta gegen den unveränderten Vertrag und die qualifizierten externen Eingaben erneut beurteilt und gesondert freigegeben. Keine zusätzliche Task, keine Stackvergrößerung, keine Absenkung von Reserven, keine PSRAM-Annahme, keine Schwächung einer Sicherheitsanforderung zur Speicherersparnis. Bei Konflikt wird der Befund mit begründeten Alternativen vorgelegt.

**Nachweise des Deltas (digital, Host nicht möglich):** der Aufruf liegt in ESP-IDF-Adaptercode (`main/`, `device_platform_esp_idf`), nicht in portabler Fachlogik; es wird bewusst **keine** Abstraktion nur für einen Host-Test eingeführt (KISS, keine Überabstraktion). Nachweis: beide Profile bauen mit v6.1.1, Effektivkonfiguration und Ressourcenvergleich in I8; Wirksamkeit, Timeout-Verhalten und Reaktion sind externe Laufzeitnachweise (`NOT_RUN`).

### 8.4 I3 – V1: Vertragslesart zu O-3/O-4 und zur Kappe

Die Zielrichtungen je Feld stehen in §9.1, der I3-Umfang in §9.5. **Technische Schlussfolgerungen aus dem geltenden Vertrag (`ACTUATOR_TIMING`; keine fachliche Entscheidung, keine Zahlen):**

| Punkt | Vertragsstelle | Technische Schlussfolgerung | Fachlich offen |
|---|---|---|---|
| Mindest-Auszeit | „Mindest-Auszeit und Polaritätswechsel-Totzeit müssen vor einer neuen Richtung beide erfüllt sein; firmwarefeste **Untergrenzen** dürfen durch Konfiguration nur verschärft werden“ (Phase 7B); „Beide Werte … innerhalb firmwarefester Grenzen“ | Technische Lesart: Der Vertragstext stützt die Richtung Untergrenze (Totzeit zusätzlich ausdrücklich „niemals unterschritten“). Der Schnitt-3-Plan führt Mindest-Aus ohne Richtung (dokumentierte Divergenz); sie wird dem Owner vorgelegt und nicht still aufgelöst | Bestätigung der Lesart (O-3 zweiter Teil); Zahl und Sicherheitsbegründung (O-2) |
| Mindest-Einschaltzeit | „innerhalb firmwarefester Grenzen“ ohne Richtung; strukturelle Beziehung `minimumOn ≤ Schaltfenster` besteht bereits in `classify` | Die Richtung einer **firmwarefesten** Grenze lässt sich aus dem Vertrag nicht ableiten; die Obergrenze durch das Schaltfenster ist strukturell, nicht firmwarefest | Richtung (Unter/Ober/beide) und Zahl (O-3 erster Teil, O-2) |
| Innenlüfter-Nachlauf | „konfigurierbar“; „zulässiger Einstellbereich … `TBD_COMMISSIONING`“; `0` zulässig; für den Außenlüfter dagegen ausdrücklich „firmwarefeste Mindest- und Maximalgrenzen“ | Der Vertrag nennt für den Innenlüfter keine firmwarefeste Grenze; die Lesart „keine V1-Grenze, `0` bleibt zulässig“ ist mit dem Vertrag verträglich. Der Einstellbereich bleibt eine PIN-geschützte Serviceeinstellung und ist nicht dasselbe wie eine firmwarefeste Grenze | ob eine Grenze aus Sicherheitsgründen dennoch nötig ist (Fehlerstrategie Phase 8B/8C offen) → Bestätigung ja/nein (O-4) |
| Impulsakkumulator-Kappe | „feste Obergrenze, nicht unbegrenzt wachsend“; Kappe ist bereits Servicefeld (`pulseAccumulatorCapMillis`) mit Beziehung `Kappe ≥ minimumOn` | Die Kappe begrenzt nur das übertragene Restguthaben; das Guthaben bleibt unabhängig von ihr unter der Mindest-Einschaltzeit (Befundbericht §12.8.1) | Lesart „feste Obergrenze“ und Schutzbedarf (O-5 = L3) |

**I3-Umfang nach Freigabe:** §9.5. Die bestehende Validierungs- und Persistenzstruktur bleibt. Folge für bereits gespeicherte Sätze außerhalb neuer Grenzen: Ablehnung wie im Schnitt-3-Plan (E2 = A; Befundbericht B1-F4) mit dort definierter Folge; keine neue Semantik.

**Ressourcen I3 (Schätzung):** konstante Grenzen in Flash (Größenordnung zweistellige Bytes je Konstante, nicht bestimmbar vorab), 0 DRAM, 0 Heap, kein neuer Task; `classify` bleibt eine reine Funktion ohne Allokation, Stackrahmen unverändert in der Größenordnung (nicht bestimmbar vorab, im I8-Vergleich).

**Offene fachliche Eingaben für I3:** Gatepaket C1 §10 A.2. Es werden keine Grenzwerte erfunden; vor den Freigaben keine Implementierung.

### 8.5 I8 – Ressourcenpräzisierung (keine neue Ressourcen-SSOT, keine Messkampagne)

Der vorgesehene Profilvergleich (§7.6) wird präzisiert: je Profil Vergleich der statischen Anteile (DRAM, IRAM, Flash) gegen den dokumentierten Vorstand (`ISSUE230_…_EVIDENCE.md`, `esp_idf_size`); die tatsächlich betroffenen Stackpfade (nicht nur `app_main`: bei I5 zusätzlich `Ds18b20Sampler::run`, soweit der Build den Rahmen ohne neue Werkzeuge liefert, sonst „nicht bestimmbar“); die Task-/Stackbudgets als Tabelle (Main 24 576 B, Sampler 4 096 B, unverändert; keine Vergrößerung); dokumentierbare zusätzliche Heapkosten als Rechnung (Anzahl Allokationen × `sizeof`, Allokator-Overhead als nicht bestimmbar). **Getrennt** davon werden externe Laufzeitnachweise (Heap-Minimum, größter freier Block, Stack-HWM) als `NOT_RUN` ausgewiesen und nicht als erbracht dargestellt. Die Ergebnisse stehen in der I8-Evidence, nicht in einem neuen Ressourcendokument; die Basiszahlen in `RESOURCE_BUDGET_AND_MAINTENANCE.md` bleiben unverändert.

### 8.6 Tatsächlich noch offene fachliche Eingaben (Stand Rev. 4)

Maßgebend sind die Tabelle in §7.5 und Gatepaket C1 §10 A.2–A.5. Die Richtungsentscheide stehen in §9; alle Vertragslesarten dieses Plans sind technische Schlussfolgerungen mit offener Bestätigung. I8 folgt auf dem endgültigen Softwarestand; Zielbindung nur durch den Owner (O-10). Unverändert getrennt offen: #230-Qualifikation, externe C1/C2-Nachweise, D-1, #177. F-3 gilt unverändert.

### 8.7 Erledigte kleine Review-Follow-ups

R-c-Test: die Aussage ist auf den beobachteten Zustand beschränkt: Request-Richtung `Idle`, Quote 0, Planner-Grund `NeutralIdle` (jetzt asserted). `acceptedCommand` ist in diesem Zustand leer, `NoValidRequest` nicht beobachtbar und wird nicht behauptet; Befundbericht §10.1 entsprechend präzisiert. Befundbericht §11.2: `applyExternalWatchdogFaultReset` wird nur intern von `ActuationInterlock::resetRequestWatchdog` aufgerufen, der produktive Einstieg fehlt. Keine Produktionsschnittstelle für Tests ergänzt.

### 8.8 Risiken

| Nr. | Risiko | Gegenmaßnahme |
|---|---|---|
| R-9 | Kandidat M wird als Erfüllung von W5 oder als Auswahl gelesen | §8.3 „Verbindliche Anforderung“ und „Stand der Auswahl“; I5 erst nach O-7 a bis d und erneuter Freigabe; Status bleibt Lücke |
| R-10 | Falsche Legitimation: Hauptschleife füttert den TWDT trotz inhaltlich blockiertem Teil | Stelle des Resets ist Gegenstand von O-7 a; kein Reset in Fehlerzweigen; Nachweis extern |
| R-11 | Reset-Timeout kollidiert mit legitimen langen Schleifenschritten oder mit der Sampler-Kadenz (die Sampler-Task schläft bis `nextDueMillis`, auch in Fehlerpfaden; ihre Kadenz ist an einen künftigen Timeout gekoppelt) | Timeout-Werte nicht Teil dieses Plans; werden mit O-7 b/c fachlich festgelegt; Randbedingung für O-7 b: der Reset muss auch bei blockiertem Sampler innerhalb des Timeouts erfolgen können; keine eigene Messkampagne |
| R-13 | Voraussetzungen von Variante M: der TWDT muss in der aktuellen Effektivkonfiguration initialisiert sein (nur historisch belegt; sonst liefert `esp_task_wdt_add` `ESP_ERR_INVALID_STATE`); Verhalten bei fehlgeschlagenem Abonnement | Effektivkonfiguration in I8; Verhalten bei fehlgeschlagenem Abonnement ist **offene Entwurfsfrage** (fail-closed gilt), nicht entschieden; im Plan-Delta zu I5 nach O-7 zu klären |
| R-12 | Ressourcenkonflikt bei Umsetzung | Anhalten, Befund mit Alternativen; I8-Vergleich |

Synchronisiert werden mit diesem Plan-Commit: PR #235 (Beschreibung), Issue #234, Gatepaket C1 §10 (A.2, A.5), Roadmap.

### 8.9 Herkunft und Geltung der in I3/I5/I7 berührten Anforderungen (einmalige Nachverfolgung, keine gepflegte Matrix, kein Repo-Audit)

Geprüft: R1-Basis `SPECIFICATION_REVIEW`, #24-KISS-Abgrenzung (`SAFETY_AND_FAULTS`, `SYSTEM_SAFETY_AND_RECOVERY`, `ACTUATOR_TIMING`), #24-Plan, Phasenentscheide. Nichts wird hier geändert, gestrichen oder neu entschieden.

- **I3 (firmwarefeste Grenzen):** **aktiv** – R1-Basis `SPECIFICATION_REVIEW` („firmwarefeste Grenzen koennen durch Konfiguration nur verschaerft werden“); `ACTUATOR_TIMING` Phase 7B (Schaltfenster, Mindest-Ein/-Aus, Totzeit, Außenlüfter-Nachlauf, Akkumulator-„feste Obergrenze“). **Offen:** Zahlen (`TBD_COMMISSIONING`). **Nicht eindeutig:** Richtung bei Mindest-Ein; Innenlüfter ohne ausdrückliche firmwarefeste Grenze; Mindest-Aus-Richtung (§8.4, Divergenz zum Schnitt-3-Plan).
- **I5 (W5):** **aktiv** – `SYSTEM_SAFETY_AND_RECOVERY`, „Getrennte Ueberwachung“ (Phase 8C, Commit `cd58873`; im Abschnitt „… in #24-R1“); `SPECIFICATION_REVIEW`: „Watchdog bleiben Pflicht“. **Future:** nur konkrete Watchdog-Zeiten und Neustartzählergrenzen (E5, ebd. „Noch offen“). **Historisch:** der offene Punkt „Software-Watchdogs und Task-Ueberwachung“ in `SAFETY_AND_FAULTS` (Liste „Noch offen fuer Phase 8B und 8C“). Der #24-Plan ändert ausdrücklich weder TWDT-Zeitwerte noch Panic-Konfiguration; #24 hat die Überwachung also nicht umgesetzt und nicht aufgehoben. **Pflicht und Form getrennt:** verlangt ist getrennte Überwachung, keine Task- oder Architekturform.
  - Heute nachweislich abgedeckt: **Aktoranforderungs-Watchdog** (Planner, Host-Tests §8.1/§10.1 Befundbericht).
  - Teilweise, aber kein Nachweis der Überwachung der Aufgabe: Sensorerfassung (Frische/Probenalter schließt das Gate, `test_v2_p1_…`; die Sampler-Task selbst wird nicht überwacht); Regelaufgabe (Request-Watchdog wirkt nur bei laufender Schleife); Persistenz (kritische Persistenzfehler schalten das Peltier aus, kein Fortschrittsnachweis).
  - Fehlender Nachweis: Sicherheits-/Fehleraufgabe; Hauptsystem/Task-Watchdog über die Voreinstellung hinaus.
- **I7 (Rücksetzen):** **aktiv** – #24-KISS (kein persistenter Latch, keine Service-PIN-Pflicht, Resetursache ist Diagnose, jeder Boot validiert neu), #23-Reset nur explizit im selben Boot. **Historisch, nicht R1:** „C2-Legacy/Future“ (Service-PIN-Reset, persistente Latches).

**Quellenfragen und Ownerentscheide:**

| Nr. | Frage | Quellen | Stand |
|---|---|---|---|
| Q-A | `SAFETY_AND_FAULTS` sagt „Ein Neustart ist kein Fehlerreset“; zugleich geht der RAM-Latch beim Neustart verloren und es gibt für den Thermal-Latch keinen anderen Rücksetzweg. Wie ist der Satz mit O-9 = A vereinbar zu lesen? | `SAFETY_AND_FAULTS` „Grundsaetze“; `ACTUATOR_TIMING` „Issue #24 Release-1-Grenze“; Trial-Plan §7 | **Angenommen:** Klarstellung in „Grundsaetze“ (§9.4); reale Eignung offen |
| Q-B | Welches Issue trägt die Umsetzung der getrennten Überwachung? Die Abschnittsüberschrift nennt „#24-R1“, #24 hat sie aber nicht umgesetzt | `SYSTEM_SAFETY_AND_RECOVERY`; #24-Plan | **Angenommen:** #35; Herkunft der Anforderung ist #24; kein neues Issue |
| Q-C | Was bedeutet „getrennt überwacht“ für Aufgaben, die im selben Task laufen? | `SYSTEM_SAFETY_AND_RECOVERY` „Getrennte Ueberwachung“ | **Q-C = A:** funktionale Abdeckung als Vertragsziel (§9.2); fachliche Bestätigung und Vertragsfreigabe offen |

Bis zu einer gesondert qualifizierten und genehmigten Vertragsentscheidung bleiben alle Anforderungen und Safety-Gates unverändert. O-9 = A bleibt bestehen; zur Kappe ist L3 angestrebt (§9.1).

---

## 9. Rev. 6 – Workshopentscheide und Vertragsvorschläge (10.12.2026)

**Grundlage:** HEAD `6905e6d259cf8b0b17e43fb8ac01685ba74d76ea`, Rev. 5 `44075ddadc76ffc526dbce64942faf3fe38666bf`, Owner-Fachworkshop 2. Digitale Befunde: [Befundbericht §12.7](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#127-gezielte-restnachweise-nach-rev-5) und [§12.8](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#128-digitale-restuntersuchungen-nach-workshop-2-plan-rev-6). Die verbleibende Entscheidungsliste steht nur in [Gatepaket C1 §10 A.2–A.5](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a).

**Drei Ebenen, getrennt geführt:** *Ownerrichtung* (gewünschtes Ziel), *geltender Vertrag* (verbindlich bis zu gesonderter Freigabe), *Befund* (digital belegt, keine Eignungsaussage). Eine Ownerrichtung ändert weder Vertrag noch Safety-Gate.

**Abschlusskonsolidierung (Owner, nach dem Review):** **K0** – kein separater optionaler Schaltfenster-Höchstwert, bestehender Serviceparameter bleibt, kein Feld und kein Schemawechsel; die bestehende Pflicht zur festen Obergrenze ist davon getrennt. **Q-A** angenommen (§9.4). **Q-B** angenommen: #35 ist zuständig für die verbleibende Watchdog-Integration. **Q-C = A:** §9.2 als Vertragsziel. **Schutzparameter-Vorgehen A:** offene Schutzparameterfragen gebündelt in A.2 mit minimal nötigem Qualifikationsaufwand; die Richtungen je Parameter werden nicht erneut gefragt.

**Autorisierung (O-6 = B):** Planungsdelta, Code-Lesen und eng begrenzte Host-/Mock-Nachweise. Keine produktive I3-/I5-Implementierung, keine Vertragsfreigabe, kein Gerätezugriff.

**Aus Workshop 1 fortgeltend:** E-1=C (Schutzgrenzen nur vorab, soweit belastbar begründbar), E-2=C+B (Schutzgrenzen von Regelungs- und Strukturgrenzen unterscheiden und zentral im Quellcode pflegen), E-3=B (Parameter einzeln beurteilen), E-4=B (relevante Ausfälle nachweislich abdecken statt eine Anzahl Mechanismen vorschreiben), E-5=B (fehlerfallspezifische Reaktion), E-6=B (technische Abhängigkeit und organisatorische Bündelung trennen), E-7=A. O-9=A und F-3 bleiben bestehen.

### 9.0 Abgrenzung zu Rev. 5

Historischer Vergleich der Revisionen 5 und 6; die am 11.12. neu vorgegebenen Wünsche und Konflikte stehen aktuell in §9.1.

| Thema | Rev. 5 | Rev. 6 |
|---|---|---|
| Impulsakkumulator-Kappe | L2 als Architekturziel | L3 angestrebt (ersetzt L2 als Richtung, nicht den Vertrag) |
| Totzeit, Fenster-Minimum, Innenlüfter | Vorschläge | als Ziel bestätigt; Werte offen |
| Mindest-Ein | Grenze entfällt nur bei belegtem Regelungszweck (Vorschlag) | Ownerrichtung: Serviceparameter, feste Grenze nur bei belegtem Schutzbedarf |
| Mindest-Aus | Untergrenze zunächst beibehalten | Owner wünscht keine feste Schutzgrenze; Bestätigung offen |
| Fenstermaximum | feste Pflicht ggf. entfallen lassen | optionaler Höchstwert analysiert und mit K0 verworfen; ob die feste Obergrenze entfallen kann, bleibt Fachfrage |
| Aussenlüfter-Nachlauf | Mindestgrenze beibehalten, Maximum ggf. entfallen | Owner wünscht keine feste Mindest- und Maximalgrenze; Schutzzweck bleibt verbindlich |
| W5-Kandidat | M′ minimaler Vorschlag, M/F Gegenprobe | M′ bevorzugt; M/F nur bei belegter Lücke |
| Reaktion | Vertragsvorschlag | B bevorzugt, A als Rückfalloption; Vorschlagstext unverändert |
| Gate, V2, B4 | offen | O-7d=B, O-8=B, O-9=A bestätigt, Q-A angenommen |
| Digitale Fragen | Akkumulatorschranke nur stichprobenhaft; Erreichbarkeit des fehlenden Ticks offen | geklärt in Befundbericht §12.8 |

### 9.1 I3 – Prüfung und vorgeschlagene Vertragsdeltas

Quellen: [ACTUATOR_TIMING](../ACTUATOR_TIMING.md) (Phase 7B) und [SPECIFICATION_REVIEW](../SPECIFICATION_REVIEW.md) „Safety“. Weicht eine Ownerrichtung vom geltenden Vertrag ab, ist sie ein **Vorschlag zur separaten fachlichen Prüfung und Owner-Vertragsfreigabe**; bis dahin gilt die bisherige Pflicht. Die textlichen Präzisierungen des Owners gehen den Auswahlbuchstaben vor. Strukturvalidierung (`classifyActuatorPlannerParameters`), PIN-Schutz, Laufschnappschuss und E2=A bleiben.

| Parameter (Workshopwahl) | Ownerrichtung | Geltender Vertrag (unverändert) | Verhältnis |
|---|---|---|---|
| Impulsakkumulator-Kappe (O-5=L3, Lesart laut [Schnitt-3-Plan Anlage A.2](issue-35-schnitt3-v1-enforcement-plan.md#a2-offene-zuordnung-der-impulsgrenze-vertragsfrage-keine-empfehlung)) | konfigurierbarer Regelungsparameter; zusätzliche feste Schutzgrenze nur bei belegtem Schutzbedarf; Kappe nicht entfernen, Akkumulator nicht umbauen | „feste Obergrenze“, darf nicht unbegrenzt wachsen | Lesart bzw. Änderung zu bestätigen |
| Mindest-Einschaltzeit (B) | Serviceparameter; zusätzliche feste Grenze nur bei belegtem Schutzbedarf; strukturelle Validierung bleibt | „innerhalb firmwarefester Grenzen“ | ohne Schutzbedarf Vertragsänderung |
| Mindest-Auszeit (B, präzisiert) | Regelungsparameter ohne zusätzliche feste Schutzgrenze; Parameter und Funktion bleiben | „innerhalb firmwarefester Grenzen“, firmwarefeste Untergrenze | gewünschte Vertragsänderung |
| Polaritäts-Totzeit (A) | feste Schutzuntergrenze und Serviceparameter | Untergrenze ausdrücklich | **Ziel bestätigt**, Wunsch 50 ms, fachliche Qualifikation offen |
| Schaltfenster Minimum (neu 11.12.) | keine zusätzliche firmwarefeste Untergrenze gewünscht (Owner: 0 ms); Serviceparameter bleibt strukturell strikt positiv | „innerhalb firmwarefester Grenzen“, kein faktisch hochfrequentes PWM | **neues materielles Vertragsdelta gegenüber Rev. 6**, nicht freigegeben |
| Schaltfenster Maximum (B, präzisiert; K0) | keine zusätzliche feste Schutzobergrenze; **kein** separater optionaler Höchstwert, der bestehende Serviceparameter bleibt | „innerhalb firmwarefester Grenzen“ | gewünschte Vertragsänderung |
| Aussenlüfter-Nachlauf Minimum (Präzisierung zu A) | ausschliesslich Serviceparameter | firmwarefeste Mindest- und Maximalgrenzen; zwingender Nachlauf zur Wärmeabfuhr | gewünschte Vertragsänderung; Restwärmeabfuhr bleibt verbindlich |
| Aussenlüfter-Nachlauf Maximum (B, präzisiert) | ausschliesslich der bestehende Serviceparameter, keine neue Höchstwert-Konfiguration | wie oben | gewünschte Vertragsänderung |
| Innenlüfter-Nachlauf (A) | Serviceparameter ohne feste Grenzen; dieselbe Parameterarchitektur auch für den Aussenlüfter | keine feste Grenze genannt | **bestätigt**; keine Gleichsetzung von Fehlerreaktionen oder Schutzzielen |
| Gegenrichtungsquote/-dauer, Request-Watchdog-Zeit | in Workshop 2 nicht entschieden | nur strukturelle Prüfung; Watchdog-Zeit aus Zyklen und Latenz abzuleiten | unverändert; keine implizite Änderung |

Nach dem Ownerauftrag vom 11.12. ist nur für die Totzeit eine zusätzliche feste Schutzuntergrenze gewünscht; das Schaltfenster-Minimum wurde gegenüber Rev. 6 als **materielles Vertragsdelta** geändert. Sämtliche geltenden Grenzpflichten bleiben unverändert; die folgenden Zahlen sind protokollierte Wünsche und keine Produktivwerte.

**Konstantenort nach Freigabe:** Für die in I3 tatsächlich qualifizierten firmwarefesten **Planner-Schutzgrenzen** ist die bestehende Parameter-/Validierungsdatei `lib/fermentation_app/src/actuator_plan_types.hpp` vorgesehen: Sie enthält `ActuatorPlannerParameters` und die zentrale `classifyActuatorPlannerParameters`-Prüfung, die vorhandene Konsumenten und Persistenzpfade bereits nutzen. Dort je Schutzgrenze genau eine `constexpr`-Definition, keine Service-/NVS-/Laufzeitänderung und keine zweite numerische Quelle; alle Prüfpfade nutzen diese Definition. Das fachfremde `configuration_limits.hpp` enthält vor allem Format- und Kapazitätsgrenzen und ist deshalb hier weniger geeignet. Bestehende Schutzkonstanten anderer Verantwortungsbereiche werden weder dupliziert noch ungeprüft verschoben; keine neue Parameterarchitektur, kein Schemawechsel. Umsetzung und konkrete Werte bleiben gesperrt.

**Owner-Vorgaben 11.12.2026 (Wunschwerte, weder qualifiziert noch aktiviert):** Der Tabellenwert `0 ms` bei einer *zusätzlichen Schutzuntergrenze* bedeutet „keine zusätzliche Grenze“, nicht einen gültigen Servicewert von null. Die Ownerwünsche ersetzen keine fachliche Begründung und heben keine Anforderung auf.

| Parameter | Gewünschte zusätzliche Firmware-Grenze / Richtung | Gewünschter Service-Startwert |
|---|---|---|
| Polaritäts-Totzeit | Untergrenze 50 ms (Wunsch, Eignung offen) | 500 ms |
| Mindest-Einschaltzeit | keine zusätzliche Untergrenze (Owner: 0 ms); strukturell `> 0` und `≤ Fenster` bleibt | 2'000 ms |
| Mindest-Auszeit | keine zusätzliche Untergrenze; strukturell `> 0` bleibt | 2'000 ms |
| Schaltfenster | keine zusätzliche Untergrenze (Owner: 0 ms), **neues Vertragsdelta**; K0 unverändert, strukturell `> 0` und `≤ 2^53` | 10'000 ms |
| Impulsakkumulator | keine zusätzliche feste Schutzkappe angestrebt; konfigurierte Kappe und geltende feste Obergrenze bleiben | Delta 1'000 ms: gewünschte effektive Kappe = Mindest-Ein + Delta |
| Gegenrichtungsschwelle | bestehende Strukturvalidierung `(0, 1]` | 50 % |
| Gegenrichtungs-Bestätigungsdauer | bestehende Strukturvalidierung `> 0` | 10'000 ms |
| Aussenlüfter-Nachlauf | nur Serviceparameter gewünscht; Mindest-/Maximalpflicht gilt, Restwärmeabfuhr bleibt Schutzziel | 15'000 ms |
| Innenlüfter | Normalmodi Immer EIN, Immer AUS, Automatik mit separat gespeichertem Nachlauf; Schutz-/Fehlerreaktion hat Vorrang | Immer EIN; Auto-Nachlauf-Startwert 0 ms (Ownerwunsch) |
| Request-Watchdog | gesonderte Ableitung und Nachweis offen | 20'000 ms (Owner-Vorschlag); früher 5'000 ms allein Software-Testkandidat |

**Abgrenzung:** „Keine feste Grenze“ bei Mindest-Ein/-Aus und Fenster sowie Aussenlüfter steht gegen die jeweiligen geltenden firmwarefesten Grenzpflichten (`ACTUATOR_TIMING`, Phase 7B); K0 schafft keinen optionalen Fensterhöchstwert, hebt die geltende Obergrenzenpflicht nicht auf. Mindest-Ein `0` oder Fenster `0` ist nach bestehendem `classifyActuatorPlannerParameters` ungültig; `minimumOff`, Totzeit, Watchdog, Aussenlüfternachlauf und Bestätigungsdauer sind ebenfalls strikt positiv. Die Einzelbewertung, Schutzwirkung, physische Eignung, Vertrags- und spätere Umsetzungsfreigabe bleiben offen. PI, Sensorqualität und Thermalschutz sind ausserhalb dieser abgeschlossenen Aktorplaner-Wertrunde.

**Delta-Kappe – konkrete Code-/Schemaauswirkung (Prüfvorschlag):** Das bestehende `pulseAccumulatorCapMillis` ist eine absolute Obergrenze in `ActuatorPlannerParameters`, `ServiceConfiguration` (Schema 2/3, aktuell 3), Service-Codec und Run-Checkpoint-Snapshot (Schema 6). Ein schlanker Kandidat verwendet weiterhin genau diese **eine gespeicherte absolute Quelle**: beim Lesen/Anzeigen `Delta = Kappe − Mindest-Ein` nur nach erfolgreicher bestehender Validierung; beim editierenden Producer vor Validierung und Commit `Kappe = Mindest-Ein + Delta` mit geprüfter `uint64_t`-Addition (Überlauf zurückweisen, nie wickeln oder sättigen). Danach den vollständigen Kandidaten durch das bestehende `classify` prüfen; gleiches Minimum und gleiche absolute Kappe müssen denselben Planner-/Kappeneffekt ergeben. Kappenwert nicht beim Start, Recovery oder Boot aus einem anderen Satz neu berechnen. Bei Änderung von Mindest-Ein kann gleichbleibendes Delta die absolute Kappe erhöhen und bestehende Begrenzung lockern: Vergleich und ausdrückliche, fachlich zulässige Entscheidung im späteren Änderungspfad nötig, kein stilles Aufweiten. Die Rechnung ändert selbst keine feste Vertragspflicht und schliesst eine später qualifizierte zusätzliche Grenze nicht aus. Binary64-Rundung der bestehenden Plannerrechnung bei sehr grossen `uint64_t`-Kappen bleibt separat zu beachten; keine neue Grenze erfunden.

Bei dieser Variante bleiben bestehende Service-Schemas 1–3 und Run-Schema 6 als **absolute** Werte lesbar: `absent` bleibt absent; valide Altwerte werden bei Anzeige verlustfrei durch Subtraktion interpretiert und bei unveränderter Eingabe exakt wiederhergestellt; ungültige Sätze und Unterlauf ablehnen. Daher braucht allein diese Darstellung weder Umdeutung noch Migration des bestehenden Wires. Alternativ wäre ein tatsächlich als Delta gespeichertes Feld eine **andere materielle Schemaentscheidung**: versionierte Service- und Run-Snapshot-Reader/Writer, Legacy-Konversion `altKappe − altMinimum` nach Validierung, Overflow-/Unterlauf- und Fallback-/Recovery-Tests, Rollback-/Versionsstrategie sowie Kapazitäts- und Dokumentationsupdates wären erforderlich; alte Bytes nie ungekennzeichnet als Delta lesen. Ob und wie migriert wird, entscheidet der Owner nach Fachprüfung. UI/Service-Eingabe, Trial-`planner set` (heute absolute Kappe), API-/Codec- und Snapshot-Dokumentation müssen dieselbe Semantik tragen. Aktive Runs behalten ihren unveränderlichen alten Snapshot; Current/Fallback werden je eigenem Snapshot validiert, nie aus Live-Parametern ergänzt.

**Innenlüfter – Vertrag und Designgrenze:** `ACTUATOR_TIMING` „Innenluefter und Nachlauf“ und `TEMPERATURE_CONTROL` „Innenluefter“ verlangen dauerhaft EIN in jeder temperaturgeregelten Phase und nach beendetem Nachlauf AUS im Standby. `Immer AUS` widerspricht dem ersten, `Immer EIN` im Standby dem zweiten; beide benötigen eine punktuelle qualifizierte Vertragsentscheidung. Ob fehlende Luftzirkulation bei Sensorführung, Wärmeverteilung und Thermalschutz vertretbar ist, ist **nicht belegt**. `SAFETY_AND_FAULTS` verlangt ursachenabhängige Behandlung, die Fehler-/Schutzreaktionen haben Vorrang vor jedem Normalmodus; ein Modusschalter oder ein laufender Lüfter ist keine Safetyfreigabe. Boot/Reset, fehlende oder invalide Konfiguration, Sensorfehler, Thermaltrip, laufende Nachlaufverpflichtung, Zustand nach Recovery und Änderungen während eines Laufs sind zu klären; insbesondere darf ein Moduswechsel eine notwendige Nachlauf- oder Schutzreaktion nicht still abbrechen. Dauer, thermische Eignung und physische Wirksamkeit bleiben offen.

Die drei Modi und eine separat auch ausserhalb Auto erhaltene Dauer (0 bis zu einer **noch fachlich/technisch zu bestimmenden** Obergrenze, kein Unendlich-Sentinel) benötigen einen eindeutig validierten Modus und speichern die Dauer nicht als Sonderwert. `ServiceConfiguration`/Codec/Limit, Preview/Commit, lokale Service-UI und gegebenenfalls Web/API müssten geändert werden; `innerFanPostRunMillis` allein trägt heute keinen Modus. Ob Modus und Dauer je Lauf fest in den vorhandenen #106-Snapshot gehören oder eine andere vertragskonforme Lebensdauer haben, ist vor Umsetzung zu entscheiden; entsprechend wären Service-Schema, ggf. Run-Schema 6, Legacy-Default, Recovery, unbekannte Modi und Upgrade/Rollback explizit zu versionieren und zu prüfen. Keine neue Konfigurationsquelle, keine Produktimplementierung; aus `uint64_t`-Darstellbarkeit und saturierter Deadline folgt keine freigegebene maximale Nachlaufzeit.

**Werkssatz / Initialisierung:** `ActuatorPlannerParameters{}` klassifiziert `Unconfigured`, nicht als gültigen Satz. `ServiceConfiguration::actuatorPlannerParameters` ist optional; der Factory-Initialisierungs-/Resetpfad in `configuration_graph_store.cpp` erzeugt derzeit eine leere ServiceConfiguration. Der Composition Root bleibt unkonfiguriert, und #106 bindet einen gültigen `present`-Snapshot aus `ConfigurationService`/`RuntimeConfigurationReadLease` erst im vorgesehenen Fresh-Start-/Recoverypfad; `absent` bleibt actor-free. Ein später qualifizierter Werkssatz könnte über diesen bestehenden Producer als ein ausdrücklich verwalteter, validierter Service-Satz bereitgestellt werden. Ob und wann ein leerer Erststart/Factory-Reset damit vorbelegt wird, benötigt eine separate Freigabe; Initialisierung oder Boot allein aktiviert weder Planner noch Aktoren. Kein zweiter Producer, kein stiller Ersatz von `absent` oder bestehendem Run-Snapshot. Der Owner hat 0 ms als Auto-Nachlauf-Startwert des Entwurfs entschieden; Watchdog-Ableitung aus Publikationsabstand, Ankunftslatenz und zulässiger Reaktionszeit sowie physische Schutzqualifikation bleiben offen.

**Freigabeneutrale Softwarevorbereitung (Ownerauftrag, Basis `53efe9cccd9aaecc357b4de0bc08d669d12a2f4c`, Delta-Review laut Owner PASS):** `configuration_parameter_draft.hpp/.cpp` enthält `displayCapDeltaMillis` und `previewCapDelta`: echte Planner-Typen und `classify`, Eingabestatus für unkonfiguriert, invalid, unvollständig, Überlauf und strukturell gültig; geprüfte Addition, unveränderter Quellsatz und ein explizites Merkmal für erhöhte absolute Kappe. Das Ergebnis enthält **keinen** vollständigen Service- oder Run-Parametersatz und besitzt keinen Commit-/Apply-Pfad. Die numerischen Wünsche sind weiterhin ausschliesslich Host-Testdaten. Das Übereinstimmen mit der Strukturvalidierung ist keine Schutzfreigabe.

`InnerFanConfigurationDraft` trägt nur einen typisierten Normalmodus (Entwurfsstart Immer EIN) und eine unabhängige Auto-Nachlaufdauer mit explizitem Owner-Entwurfsstandard `0 ms`, ohne Unendlich-Sentinel. Modus- und Dezimalzeit-Eingaben werden geprüft; ungültige Eingaben und `uint64_t`-Überlauf verändern den Entwurf nicht. Die Zahlenbelegung ist rein interne Entwurfseingabe, kein Wirevertrag. Der Typ ist weder `ServiceConfiguration` noch an Planner, UI, Persistenz, Boot, Fehlerreaktionen oder Sink angeschlossen. Der vorhandene Automatikpfad bleibt unverändert; ein späteres fachlich und vom Owner freigegebenes Delta muss Vorrang, technische Obergrenze, aktiven Run, Persistenz, Recovery und UI erst festlegen.

**Gezielte Nachweise:** `test_configuration_parameter_draft` prüft Konversion, strukturell invalid/unvollständig/unkonfiguriert, `uint64_t`-Grenzen, Aufweitung, Typtrennung, Lüftermodus/Dauer sowie unveränderte Service-Schema-2/3-Codecs. Der damalige Host-Wunschsatz hatte eine offene Auto-Dauer; der anschliessend entschiedene Entwurfsstandard ist 0 ms (siehe Integrationsstand unten). `test_configuration_graph_store` prüft beim echten Initialisierungs-/Reset-Producer `absent`, `test_configuration_service` dessen Runtime-Lease vor/nach Entwurfsoperationen und einen bereits vorhandenen synthetischen Satz ohne Entwurfs-Commit. `test_issue234_parameter_delta_model` behält nur die unabhängigen Planner-Kappen-, Stop-/Run-Wechsel- und bestehenden Auto-Nachlaufnachweise; doppelte Test-Konverter und das parallele Lüfter-Auswahlmodell wurden entfernt. `test_run_checkpoint_codec` bestätigt die bestehenden Snapshot-/Legacy-Pfade. Dies sind Hostnachweise, kein Geräte-, Eignungs- oder Gate-Nachweis.

**Watchdog:** Die vorhandenen Tests zu Ankunftsalter, Watchdog-Basis, Trip, Latch und Wiederanlauf bleiben unverändert; durch dieses isolierte Delta ist kein zusätzlicher konkreter digitaler Fehlerfall festgestellt. Die fachliche Ableitung aus Publikationsabstand, Ankunftslatenz und zulässiger Reaktionszeit sowie der Owner-Vorschlag bleiben offen; keine Zeit oder Konfiguration geändert.

**Freigabeneutrale Konfigurationsintegration (Ownerauftrag nach geprüftem HEAD `2e428bf79c2fe043ddf885f614930373702c7fd6`, `PREPARATION_DELTA_REVIEW=PASS` laut Owner):** `ServiceConfiguration::actuatorCapDeltaMillis()` stellt an der bestehenden Service-Grenze die Kappe lesend als Delta dar und verwendet den vorhandenen Konverter; `absent` und strukturell ungültige Werte ergeben keine Anzeige. Es wird kein weiteres Feld gespeichert und kein produktiver Commitpfad geändert. Die echte `ConfigurationService`-Runtime-Lease, `beginPreview`, Codec und `ConfigurationGraphStore` werden im Native-Test durchlaufen: unveränderter Wert, abgeänderter synthetischer Kandidat, ungültiger Kandidat, vollständige Validierung und Preview-Abbruch ohne `confirmPreview`; aktive und gespeicherte Konfiguration bleiben gleich. Der lesende Zugriff ist an der Konfigurationsschnittstelle vorhanden, **keine** Geräteoberfläche wurde dafür angebunden.

**Innenlüfter und Werkssatz:** Der Owner hat die Wertrunde mit `0 ms` als Auto-Nachlauf-Entwurfsstartwert und `Immer EIN` als Entwurfsmodus abgeschlossen. Im Native-Test wird die bestehende absolute Auto-Dauer aus der echten Service-Preview in den vorhandenen `InnerFanConfigurationDraft` übernommen und eine synthetische Änderung in das bereits vorhandene Nachlauffeld der Preview zurückgegeben; der Codec und Service validieren sie, die Preview wird abgebrochen. Ungültige Modi werden im Entwurf abgewiesen. Die **Modusübergabe in `ServiceConfiguration` ist nicht integriert**: Schema 2/3 trägt keinen Modus; ein Feld oder produktive UI würde Persistenz-/Lifecycle- und Vertragsentscheid vorwegnehmen. Deshalb bleibt der Modus separat und nicht wirksam, weder Legacy-Daten noch Run-Snapshots werden umgedeutet. Die tatsächliche Kappen-/Lüfter-Commitintegration, Schema-/Recovery-Regel, UI und Schutzvorrang erfordern weiterhin fachliche und Ownerfreigaben. Der vollständige Owner-Wunschsatz einschliesslich Auto `0 ms` wird nur in einer Native-Fixture auf Struktur und Codec geprüft und **nicht** in den Producer installiert; Factory-Reset, `absent` und bestehende Werte bleiben unverändert.

**Native-Ergebnis:** `test_configuration_service` 53/53, `test_configuration_graph_store` 45/45 (inkl. Schema-2-Legacy mit absoluter Kappe), `test_configuration_parameter_draft` 6/6, `test_run_checkpoint_codec` 39/39 (Snapshot-Reencoding bytegleich), `test_configuration_documents` 17/17. Keine Produktwerte, Geräteansteuerung, geänderte Schutzreaktion oder Pre-Ready-Freigabe. Die geänderten Tests ersetzen das veraltete unvollständige Wunschsatz-Testmodell; keine neue parallele Entwurfsarchitektur.

**Kontext dieser Vorbereitung:** `CONTEXT_BASELINE_BRANCH=agent/issue-234-r1-c1c2-decision-package`, `CONTEXT_BASELINE_SHA=53efe9cccd9aaecc357b4de0bc08d669d12a2f4c`, `CONTEXT_HEAD_SHA=53efe9cccd9aaecc357b4de0bc08d669d12a2f4c` (vor Umsetzung), `CONTEXT_PLAN_SHA=4170096ee38c13a6aabd2232be1250c22b98696e`, `CONTEXT_REFRESH_MODE=FULL`, `CONTEXT_DELTA=Auftrag auf geprüftem Delta-HEAD; ausdrückliches GO für isolierte Softwarevorbereitung`, `SOURCE_OF_TRUTH_CONFLICT=Fenster und Innenlüfter bleiben unfreigegebene Vertragsdeltas`.

**Kontext:** `CONTEXT_BASELINE_BRANCH=agent/issue-234-r1-c1c2-decision-package`, `CONTEXT_BASELINE_SHA=c30003a1563cd756803369fe1a0e1dd8bb079e75`, `CONTEXT_HEAD_SHA=c30003a1563cd756803369fe1a0e1dd8bb079e75` (vor Delta), `CONTEXT_PLAN_SHA=4170096ee38c13a6aabd2232be1250c22b98696e`, `CONTEXT_REFRESH_MODE=FULL`, `CONTEXT_DELTA=4170096..c30003a Statusnachtrag`, `SOURCE_OF_TRUTH_CONFLICT=Fensteruntergrenze und Innenlüftermodi gegen geltende Fachverträge; Qualifikation und Vertragsfreigabe offen`.

### 9.2 I5 – Abdeckung und minimaler Prüfpfad

**Ownerrichtung (O-7 a):** **M′** (ein Abonnement der Hauptschleife am vorhandenen ESP-IDF-TWDT, an tatsächlichen Schleifenfortschritt gebunden) ist der bevorzugte **Untersuchungskandidat**, zusammen mit der vorhandenen Sensorfrische-/Thermalschutz-Auswertung und dem Planner-Request-Watchdog. M und F werden nur bei konkret belegter verbleibender Lücke weiterverfolgt; keine neue Überwachungsarchitektur auf Vorrat.

**Vertragsziel (Q-C = A; Wortlaut noch nicht freigegeben)** zu `SYSTEM_SAFETY_AND_RECOVERY` „Getrennte Ueberwachung“: „Für Sensorerfassung, Regelung, Sicherheits-/Fehlerfunktion, Aktoranforderungs-Watchdog, laufkritische Persistenz und Hauptsystem sind die relevanten Ausfälle und ihre rechtzeitige sichere Reaktion nachzuweisen. Ein Mechanismus darf mehrere Bereiche abdecken, wenn seine funktionale Abdeckung und gemeinsame Ausfallabhängigkeiten für jeden betroffenen Fehlerfall nachgewiesen und fachlich akzeptiert sind.“ Die bisherige Formulierung der getrennten Überwachung gilt bis zur fachlichen Bestätigung und ausdrücklichen Vertragsfreigabe; es ist eine materielle Änderung der geforderten Form. Gemeinsame Ausfallabhängigkeiten und sichere Reaktion bleiben nachweispflichtig. Zuständig ist #35 (Q-B; Herkunft der Anforderung #24). `ACTUATOR_TIMING` „Aktualisierungs-Watchdog“ und `SPECIFICATION_REVIEW` Watchdogpflicht sind auf Konsistenz zu prüfen; keine dortige Schutzpflicht entfällt implizit.

**Digitaler Stand:**

- Eingefrorener Probenzeitstempel: Host-Kettentest liegt vor (Befundbericht §12.7).
- Durchlauf ohne Planner-Tick: Mock-Befund bestätigt, **kein regulärer Softwarepfad** gefunden, physische Wirkung nicht untersucht (§12.8.3). Kein Änderungsdelta.
- Zuordnung der sechs Bereiche, laufkritische Persistenz, gemeinsame Abhängigkeiten und UI-/Web-/Serializer-Blockaden: §12.8.4. Eine konkrete Lücke, die jetzt eine Erweiterung auf M oder F begründet, ist nicht belegt; die **funktionale Relevanz der verbleibenden Unterschiede ist nicht abschließend geklärt** (Review-Follow-up). M′ weist die geltende getrennte Überwachung nicht nach und ist auch gegenüber dem angenommenen Ziel nicht qualifiziert.

Task-Fortschritt allein belegt keine vollständige Schutzabdeckung. Der vom Owner gewünschte **Dauertest** ist ein gemeinsamer Nachweis der Betriebsstabilität (einschließlich Fehlalarmfreiheit) und ersetzt keine gezielten Fehlerfallnachweise. Physische Reaktion und zulässiges Zeitbudget bleiben externe Qualifikationsfragen; keine Watchdog-Konfiguration wird geändert.

### 9.3 I5 – Reaktionsvertrag als Vorschlag

**Ownerrichtung (O-7 b/c):** **B** – fehlerfallspezifische Wiederherstellung mit vorhandenen Herstellermechanismen. Erfordert die automatische Wiederherstellung unverhältnismäßige Komplexität oder Qualifikationsaufwand, ist die manuelle Neustartstrategie (**A**) als Alternative zu beurteilen. Keine eigene Recovery-FSM, kein Restart-Zähler, kein zusätzliches Subsystem. **A ist keine bereits qualifizierte sichere Reaktion.**

Für `SYSTEM_SAFETY_AND_RECOVERY` „Erste Reaktion“ und „SAFE_BOOT“, `ACTUATOR_TIMING` „Betrieb und Nachlauf“/„Aktualisierungs-Watchdog“ sowie `SAFETY_AND_FAULTS` „Grundsaetze“ wird folgende punktuelle Zielrichtung zur separaten Freigabe vorgeschlagen: „Für jeden relevanten Fehlerfall werden Erkennung, erreichbarer sicherer Zustand und zulässige Reaktionsfolge anhand des Schutzziels nachgewiesen. Peltier und beide Richtungen sind bei fehlender verlässlicher Freigabeevidenz sicher zu deaktivieren; veraltete Anforderungen dürfen keine Wiederaktivierung bewirken. Erforderliche Wärmeabfuhr ist auch im Fehlerfall zu gewährleisten, soweit der betroffene Pfad dies leisten kann. Diagnose erfolgt soweit möglich. Die Wiederherstellung der Gerätefunktion und die erneute Prozess-/Aktorfreigabe sind getrennte Schritte; Boot und Reset bleiben fail-closed, Neustart allein behebt keine Ursache und gibt keinen Prozess frei. Bestehende Fehlerverriegelung und ihre Clear-Bedingungen bleiben wirksam.“

Dies würde die heute feste Reihenfolge nur insoweit fehlerfallspezifisch ersetzen, wie eine qualifizierte Fachprüfung eine gleichwertige Schutzwirkung und die konkrete Abweichung begründet und der Owner sie ausdrücklich freigibt. **Schutzwirkung offen:** Bei blockierter Firmware kann die vorgeschlagene Reihenfolge möglicherweise nicht aktiv ausgeführt werden; ein Reset kann die Lüfterreaktion unterbrechen und bei versorgter Leistungsstufe andere Risiken als ein Versorgungsausfall erzeugen. Daher sind vor jeder Änderung nach §12.4 ausdrücklich zu qualifizieren: erreichbare Reaktionsreihenfolge bei blockierter Firmware, tatsächlicher Ausgangszustand während Reset (`HW-33-02`), Restwärme und erforderlicher Lüfternachlauf, zulässiges Erkennungs-/Reaktionszeitbudget einschliesslich legitimer UI-/Web-Latenz sowie Zulässigkeit und Zeitpunkt eines Neustarts. TWDT-Panic/Reset, ISR-Hook und Warnung sind nicht als geeignet nachgewiesen; kein Herstellerdefault ist Produktgrenzwert. Keine universelle Safety-/Recovery-Abstraktion, Fehlerklassen-FSM oder Restart-Zählung vorsehen. Die Klarstellung Q-A (§9.4) ändert daran nichts; R1-RAM-Latch und physischer Neustart sind nicht mit Prozessfreigabe gleichzusetzen.

Offen für beide Optionen sind der tatsächliche Zustand während Reset bzw. Halt, die erforderliche Wärmeabfuhr und die Einhaltung der bestehenden Wiederfreigabebedingungen (Gatepaket C1 §10 A.3 b/c; Quelltextfakten Befundbericht §12.8.5: Neustart führt die Reihenfolge nicht aus und setzt den Lüfternachlauf nicht fort; ein Panic-Halt schaltet Ausgänge nicht ab). Keine Schutzanforderung wird abgeschwächt.

### 9.4 Abhängigkeiten, V2, I7 und Q-A

- **Technisch:** V1 ist nach geltendem [Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md) Vorgänger von `G-P2`/C2, **nicht** von C1. Ein offener Wert ist kein produktiver Laufzeitwert.
- **O-7 d = B:** Abhängigkeiten werden je Kriterium geführt; keine pauschalen neuen Vorgängerkanten und keine pauschale Verschiebung von W5/M4. Belegbares und Offenes steht in A.3 d.
- **O-8 = B:** keine separate V2-Kampagne. Erbrachte digitale Nachweise werden mit ihren Aussagegrenzen angerechnet, offene Kriterien in den vorhandenen Arbeitspaketen geführt (A.4). Jedes Akzeptanzkriterium bleibt eigenständig; keine Nachweiskampagne wird allein wegen der Zusammenführung wiederholt. Die Gate-Relevanz je Restkriterium ist nicht entschieden.
- **O-9 = A / I7:** `DECIDED_NO_NEW_PATH`; kein zusätzlicher produktiver Resetpfad, keine neue UI, API, Persistenz oder Recovery-Mechanik; interner Resetpfad und Bootverhalten unverändert. I7 bleibt `QUALIFICATION_OPEN`.
- **Q-A angenommen:** Neustart, Fehlerquittierung, Ursachenbehebung und Wiederfreigabe sind verschiedene Vorgänge; der Wortlaut steht in [SAFETY_AND_FAULTS „Grundsaetze“](../SAFETY_AND_FAULTS.md#grundsaetze). Begriffliche Klarstellung: Resetverhalten und Freigabebedingungen bleiben unverändert, es entsteht keine neue Resetfunktion. Fachliche Eignung und reale Reset-Nachweise bleiben offen (A.3 c, A.5).
- **Organisatorisch:** Gemeinsamer PR und gemeinsame Kampagnenvorbereitung begründen keine zusätzliche technische Vorgängerkante. I1/I2/I4/I6 sind erledigt. C1 vor C2 und alle Sicherheitsfreigaben bleiben unverändert. Keine automatische Scope-Ausgliederung (F-3). I8 ist der einmalige Abschlussnachweis auf dem endgültigen Softwarestand (Rev. 7: des reduzierten PR-Umfangs, §10).
- **Freigabefolge:** Der unabhängige Delta-Review der Rev. 6 und die Ownerfreigabe der Plan-SHA `4170096` als Entscheidungsgrundlage liegen vor. Davon getrennt folgen die fachlichen Antworten zu A.2–A.5 (gebündelt, bereits erbrachte Nachweise werden übernommen), die ausdrückliche Ownerfreigabe materieller Vertragsänderungen und gesonderte Umsetzungsfreigaben je Slice. Bei unzureichender Grundlage bleibt der Slice offen. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`, `TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK`.

### 9.5 Vorgeschlagenes Umsetzungsdelta I3/I5 (nicht freigegeben)

**Integrationsstand:** Der lesende Kappen-Delta-Zugriff ist an `ServiceConfiguration` integriert; geprüfte Bearbeitung und Auto-Dauertransfer wurden ausschliesslich im Native-Preview getestet und abgebrochen. Owner-Entwurfsstandard Auto 0 ms; produktive Speicherung eines neuen Lüftermodus, Werteaktivierung und I3/I5 bleiben bis zu den notwendigen materiellen Freigaben offen (Details §9.1).

**Vorbereitet durch den ausdrücklichen Ownerauftrag:** rein rechnerische Kappen-Vorschau und isolierter Innenlüfter-Konfigurationsentwurf wie in §9.1. Kein produktiver Commit, kein Werkssatz, keine Lüfteransteuerung und keine I3/I5-Schutz- oder Vertragsfreigabe. Die Integration, das Setzen wirksamer Werte und eine Modus-Lifecycle-Semantik bleiben gesondert freigabepflichtig.

**Stand Rev. 6:** Die neuen Wünsche vom 11.12. in §9.1 ändern insbesondere die geplante Fensteruntergrenze, Kappendarstellung und Innenlüfterfrage; die folgenden alten I3-Zeilen sind insoweit überholt und keine Umsetzungsvorgabe. Ein materialkonformes Umsetzungsdelta benötigt spätere Fach-/Ownerfreigabe.

Nur soweit aus den digitalen Befunden ableitbar; fehlende qualifizierte Eingaben bleiben sichtbar.

**I3**

| Teil | Delta | Fehlende Eingabe |
|---|---|---|
| Untergrenzen Totzeit und Schaltfenster | je eine `constexpr`-Untergrenze in `actuator_plan_types.hpp`, Prüfung in `classifyActuatorPlannerParameters`; Grenztests je Feld, Pfadtests P1–P11 (P8 vorbereitet), Fixtures, Dokumentation, `SIM-`-Zeilen. Kein Schemawechsel | zwei qualifizierte Werte; Umsetzungsfreigabe |
| Mindest-Ein, Mindest-Aus, Fenstermaximum, Aussenlüfter-Nachlauf min/max | bei freigegebener Vertragsänderung nur Dokumentation (`ACTUATOR_TIMING`). Ohne Freigabe gilt die Pflicht fort; dann je Feld eine Konstante nach demselben Muster | je Zeile fachliche Bestätigung und Vertragsentscheid (bzw. Wert) |
| Kappe (L3) | kein Code, sofern die konfigurierte Kappe als ausreichende Obergrenze bestätigt wird | Lesart bzw. Vertragsentscheid |
| Innenlüfter | kein Code | – |
| Optionaler Fensterhöchstwert | **entfällt (K0):** kein Feld, keine Änderung an Persistenz, Laufschnappschuss oder Schnittstellen | – |

**I5 (M′)**

- `main/app_main.cpp`: Task „main“ am vorhandenen TWDT abonnieren, genau ein Reset je Schleifendurchlauf; kein Reset aus Timer, anderem Task oder nur in Teilzweigen.
- Fehlgeschlagenes Abonnement fail-closed (Builder-Vorschlag: keine Aktorports anbinden); Zeitpunkt des Abonnements gegenüber der Bootdauer im konkreten Delta festlegen.
- Keine neue Task, keine Queue, keine Änderung an `tickControlChain()`, keine `sdkconfig`-Änderung in diesem Teil. Ressourcenschätzung §8.3 (ein TWDT-Eintrag).
- Allein erkennt M′ nur; der TWDT warnt. **Reaktion, Zeitgrenze und Panic-Konfiguration sind nicht ableitbar** und bleiben bis zu O-7 b/c offen.
- Nachweis: beide Profile, Effektivkonfiguration und Ressourcenvergleich in I8; Wirksamkeit extern.

**Kontextnachweis:** `CONTEXT_BASELINE_BRANCH=agent/issue-234-r1-c1c2-decision-package`; `CONTEXT_BASELINE_SHA=2c589ff563293db622b3b2a1285c46e4959c426e` (reviewte Rev. 6); `CONTEXT_HEAD_SHA=f245bd89d78f16d8f793440f84d7511a2bae535c` (vor Planänderung; nur Q-A-Klarstellung); `CONTEXT_PLAN_SHA=2c589ff563293db622b3b2a1285c46e4959c426e`; `CONTEXT_REFRESH_MODE=INCREMENTAL`; `SOURCE_OF_TRUTH_CONFLICT=gewünschte Vertragsänderungen einschließlich Q-C-Ziel gegenüber geltendem Wortlaut nicht freigegeben`.

---

## 10. Rev. 7 – Ownerscopeentscheid Variante B: reduzierter Abschlussumfang

Gezieltes Plandelta nach dem Owner-Auftrag „PR #235 – Abschluss nach ausdrücklichem Owner-Scopeentscheid“ (Basis `b36c59ed9ff355ace757775031ccecacaf2dbb84`, Baseline-Sync reviewt `PASS`; `main` `cceafe9a601090a58b36e4ef1340b2d8b39d0f70`). Es ändert keine Vertragslesart, keinen Wert und keine Entscheidung aus §§8–9; nur Abschlussumfang, Statusführung und I8-Bezug.

### 10.1 Entscheid (Owner, ausdrücklich)

PR #235 wird mit den bereits abgeschlossenen Softwarearbeiten beendet (Variante B). Dies ist die in F-3 vorgesehene **ausdrückliche** Reduktion des Abschlussumfangs, keine automatische Teilerledigung. Die bisherigen Parameter- und Architekturentscheidungen bleiben bestehen; keine erneute Wertrunde, Variantenanalyse oder Evidenzsuche; keine neue Entscheidungsvorlage über bereits entschiedene Werte; keine erneuten Ermittlungsaufträge zu A.2–A.5.

### 10.2 Reduzierter Abschlussumfang dieses PR

- I1, I2, I4, I6 (umgesetzt und reviewt, Nachweise in Befundbericht §§10–12).
- Die bereits reviewte freigabeneutrale Konfigurationsvorbereitung und -integration (`2e428bf`: isolierte Kappen-Vorschau und typisierter Innenlüfterentwurf; `724959c`: lesende Kappen-Delta-Anzeige über `ServiceConfiguration`; Owner-Entwurfsstandard Innenlüfter `Immer EIN`, Auto-Nachlauf `0 ms`).
- Die dokumentierten Entscheidungen einschließlich O-9 = A (I7 als Dokumentation ohne neuen Code) und Q-A (begriffliche Klarstellung in `SAFETY_AND_FAULTS`).
- **Keine neue Produktfunktion wird aktiviert.** Neue Lüftermodi bleiben nicht im Service-Schema gespeichert und nicht wirksam.

### 10.3 Aus dem Abschlussumfang herausgenommen (offen, nicht erledigt)

Produktive I3-Implementierung (V1-Erzwingung), produktive I5-Implementierung (W5/M4), offene I7-Qualifikation sowie die noch ausstehenden V1-, V2- (u. a. V2-6 als Gesamtkonformität, V2-7, V2-9, V2-10), W5/M4- und B4-Nachweise. Sie bleiben in den bestehenden zuständigen Stellen nachvollziehbar offen: Issue #234 (nicht pauschal als erledigt zu schließen; Statusabschnitt mit Restumfang), Issue #35 und dessen Pläne, Befundbericht §§8–12, Gatepaket C1 §10 A.2–A.5 und dieser Plan §§7.2, 8 und 9 (als unveränderte Vorgabe für eine spätere Umsetzung). Keine neue Issue-Struktur ohne Bedarf. Es wird **keine** Schutzanforderung, Hardwarequalifikation oder Gate-Voraussetzung gestrichen oder als erfüllt umgedeutet; `G-P1/G-T/G-C1/G-P2/G-C2=NOT_GRANTED`, `C1=NOT_RUN`, `C2=BLOCKED`, `ACTUATOR_RELEASE=NO` und `TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK` bleiben unverändert. Eine spätere Umsetzung der herausgenommenen Teile erfordert wie bisher Plan-, Vertrags- und Umsetzungsfreigabe und einen eigenen Review- und Evidenzweg.

### 10.4 Trennung Softwareabschluss und Test-/Qualifikationsphase

Der reduzierte Softwareabschluss ist kein Eignungs-, Konformitäts- oder Qualifikationsnachweis. Die nachfolgende Test- und Qualifikationsphase (externe Durchführung durch eine qualifizierte erwachsene Fachperson: A.2–A.5, C1/C2, #230-Qualifikation, Hardwarenachweise) ist von diesem Abschluss getrennt und nicht Teil von PR #235.

### 10.5 Umsetzung nach Freigabe dieser Rev. 7 (ausschließlich der reduzierte Abschlussumfang)

1. **Statusnachführung, widerspruchsfrei und ohne zweite Übersicht:** `docs/ROADMAP.md`, PR-Titel und -Beschreibung, kanonischer Handover, Issue #234 (Statusabschnitt: Abschluss des PR-Umfangs, Restumfang offen, Issue bleibt offen) sowie nur die bestehenden Statusstellen in Befundbericht und Gatepaket, die den PR-Abschluss oder den Umfang von I3/I5/I7 betreffen. Historische Entscheidungen und Nachweise bleiben erhalten; Formulierungen werden gezielt angepasst, nicht neu geschrieben.
2. **Integrationsprüfung des reduzierten Stands (lesend, keine vorsorgliche Umgestaltung):** Es wird belegt, dass die Änderungen gegenüber `origin/main` keine unvollständige produktive Integration, keine Vertragslockerung und keine unbeabsichtigte Aktivierung enthalten. Geprüft werden: (a) Produktionsänderungen beschränken sich auf `lib/fermentation_app/src/configuration_documents.*` und `configuration_parameter_draft.*` (vorläufiger lesender Befund auf `b36c59e`: vier Dateien, nur Ergänzungen; `ServiceConfiguration::actuatorCapDeltaMillis()` und die Draft-Typen `CapDeltaDraftStatus`, `CapDeltaDraftResult`, `InnerFanDraftMode`, `InnerFanConfigurationDraft`, `previewCapDelta` haben außerhalb von Tests und der eigenen Dateien keine Aufrufer oder Verwender; Web, Anzeige, Service-API, Hauptschleife und Persistenz erreichen sie nicht; die Prüfung wird nach Freigabe auf dem endgültigen Stand wiederholt und belegt); (b) Referenzen der neuen Symbole aus Produktions- und Hauptschleifenpfaden (Factory/Runtime, Commit, Persistenz, Planner, Boot, Ausgänge); (c) Service-Wire, Schema, Persistenzformat und Run-Snapshots unverändert; (d) Interlock, Planner, Control Chain, Watchdog-Pfade und `sdkconfig.defaults` ohne Produktionsänderung; (e) Architekturgrenzen (ADR-013) und Tests der betroffenen Bereiche. Ergibt sich ein **konkreter** Konflikt, wird angehalten und er wird gezielt zur Entscheidung vorgelegt, nicht eigenmächtig gelöst.
3. **I8-Abschlussnachweis auf den endgültigen reduzierten PR-Softwarestand** gemäß §7.6 in `docs/audits/ISSUE234_R1_SOFTWARE_TARGET_STATE_EVIDENCE.md`: beide Profile `esp32_bringup` und `esp32_release` mit ESP-IDF v6.1.1 gebaut, Source-HEAD, App-Binary (Größe, SHA-256), Projekt-`sdkconfig` (SHA-256), Effektivkonfiguration einschließlich Watchdog-Optionen im Vergleich zum dokumentierten Stand (als Beobachtung; V2-6 wird nicht als geschlossen ausgewiesen), `esp_idf_size`-Ressourcenvergleich zum Vorstand (bei Codeänderung zusätzlich `app_main`-Stackframe) und Liste der ausgeführten digitalen Nachweise. **Kein** V2-6- oder Gesamtkonformitätsnachweis für noch nicht implementierte Funktionen; der spätere Gesamtnachweis nach den ausstehenden Implementierungen wird nicht vorweggenommen; ein erfolgreicher Build ist keine Eignungs- oder Zielbindungsaussage. **D-1-Bindung erhalten:** `idf_component.yml` und `dependencies.lock` bleiben blob-identisch zu `main`; ändert der Build das Lockfile, wird angehalten.
4. **Abschluss:** Builder-Self-Check, danach Halt für die unabhängige Abschlussprüfung des finalen Stands; Pre-Ready, `Ready for review` und Merge nur auf Owneranweisung. Keine Geräteaktion, keine Zielimagebindung, keine Aktorfreigabe.

### 10.6 Stoppregel und Grenzen

Ein konkreter Konflikt in 10.5 Nr. 2, eine Änderung an Produktionscode außerhalb des reduzierten Umfangs oder ein veränderter Lockfile-Blob führt zum Stopp und zur gezielten Vorlage. Dieser Abschnitt gibt weder I3/I5/I7 noch Vertragsänderungen, Parameter, Hardware- oder Zielimagebindungen frei.

**Kontextnachweis:** `CONTEXT_BASELINE_BRANCH=agent/issue-234-r1-c1c2-decision-package`; `CONTEXT_BASELINE_SHA=b36c59ed9ff355ace757775031ccecacaf2dbb84` (reviewter Baseline-Sync); `CONTEXT_HEAD_SHA=b36c59ed9ff355ace757775031ccecacaf2dbb84` (vor dieser Planänderung); `CONTEXT_PLAN_SHA=NONE_PENDING_OWNER_APPROVAL`.

```text
PLAN_REV7=APPROVED (6d12ad25883312a077857b9a66b1970ec6a4553d)   SCOPE_DECISION=VARIANT_B_OWNER_EXPLICIT   F-3_REDUCTION=EXPLICIT_OWNER_DECISION
REDUCED_SCOPE=I1,I2,I4,I6,CONFIG_PREPARATION_INTEGRATION(2e428bf,724959c),DECISIONS(O-9,Q-A)
REMOVED_OPEN=I3_PRODUCTIVE,I5_PRODUCTIVE,I7_QUALIFICATION,V1,V2_REST(V2-6,V2-7,V2-9,V2-10),W5M4,B4_EVIDENCE
I8=ON_REDUCED_PR_STATE_ONLY   V2-6_CLAIM=NONE   D-1_BINDING=PRESERVED   ISSUE_234=REMAINS_OPEN
CONTRACT_CHANGES=NOT_APPROVED   IMPLEMENTATION_GO_I3_I5=PENDING   QUALIFICATION=EXTERNAL_OPEN
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

---

## Anlage A – Entscheidungsvorlage für die Fachperson

Die Anlage ist mit der Umsetzung (S1) in [Gatepaket C1 §10](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a) übernommen; dort steht die einzige gepflegte Fassung. Der freigegebene Wortlaut bleibt über die Plan-SHA `5f0fefeb15861a802fad6934b030bb909e0d840b` (Plan Rev. 2) in der Git-Historie nachvollziehbar (`git show 5f0fefeb15861a802fad6934b030bb909e0d840b:docs/tasks/issue-234-r1-c1c2-decision-package-plan.md`); es gibt keine dauerhafte Kopie.
