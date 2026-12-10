# #234 – R1: Gemeinsamer Software-Integrations-PR zu #35 (V1, V2, W5/M4, B4) und Entscheidungsvorlage C1/C2 (Plan, Revision 5, als Entscheidungsgrundlage freigegeben)

**Rev. 5 (als Entscheidungsgrundlage freigegeben auf `44075ddadc76ffc526dbce64942faf3fe38666bf`; Vertragsvorschläge und Umsetzung nicht freigegeben):** §9 führt die Owner-Workshopentscheide vom 10.12.2026 und die konkreten Vertragsvorschläge fort. Bei Abweichungen beschreibt §9 die vorgeschlagene Änderung von Rev. 4; §§1–8 bleiben als Stand und Begründung der früheren Revisionen lesbar. Bis zu gesonderter Vertragsfreigabe gelten die kanonischen Verträge unverändert.

Auftrag: „R1 – Anschluss an PR #229 / Issue #35“. Basis: `main` `67b79516ad818e2fabb7d44adf816309fc0285ca` (nach PR #233). Anknüpfung (keine erneute Gesamtplanung, keine neue Kampagnenmatrix):
[Plan Rev. 2 #32/#33](issue-32-33-joint-commissioning-evidence-plan.md) (D-5, O-1 bis O-12), [Gatepaket C1 §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233),
[#35-Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md). **Revision 4, korrigiert** (gemäß „PR #235 – Gezielte Plankorrektur Rev. 4“ und Nachtrag „R1-Anforderungsherkunft“, Review-Basis `dcbda93dbbb55317b83e19ca16ea79e6ec3f33ee`: W5-Vertragsabdeckung §8.3, Ressourcenbasis, Herkunft §8.9). **Revision 4** (Planungsdelta §8 gemäß „PR #235 – Workshop-Entscheide und nächstes Planungsdelta (I3/I5/I7)“, Basis reviewter HEAD `66024bae8722e614a9939b385b06e11388a7ec98`) konsolidiert die Owner-Entscheide zu I3/I5/I7 in §7.2, §7.5 und §8. **Revision 3** (Korrekturstand gemäß „PR #235 – Gezielte Plankorrektur Rev. 3“, Review-Basis `ab56f9f68170d188ea4092d9be995f3becc29810`: F-3, B4-Abgrenzung, W5-Präzisierung) erweitert den Plan auf demselben Branch gemäß „PR #235 – Gemeinsamer R1-Software-Integrationsauftrag“ (Ausgangsstand `219f4eae39331024b0e7877533da17c82c2edaa2`) um den gemeinsamen Software-Integrationsumfang (§7); §1–§6 und Anlage A gelten fort, soweit §7 sie nicht ausdrücklich ändert. Revision 2 setzte das Plankorrekturdelta Rev. 1 (Review-HEAD `b964b0602e43d45130ce5bae27af19fe737272b4`: B1, F-1, F-2, Präzisierung A.6) und den Nachtrag „Ownerentscheide zu Plan Rev. 1“ um; der Nachtrag ist keine Umsetzungs-, Parameter- oder Hardwarefreigabe. Dieser Plan-PR enthält den Roadmap-Sync nach #233 und die Entscheidungsvorlage (Anlage A); er ändert keine Anforderung.

```text
PLAN_REV2=APPROVED (5f0fefeb15861a802fad6934b030bb909e0d840b; S1_S2_DONE, nur Dokumentation)
PLAN_REV3=APPROVED (30abcc3779db7f2cd9a24d31e65fe73ed9ac371f; I1/I2/I4/I6 umgesetzt, Zwischenreview PASS auf 66024bae8722e614a9939b385b06e11388a7ec98)
PLAN_REV4=APPROVED (fde9d44a6485d8428cd5076435079fea23a8e2aa)
PLAN_REV5=APPROVED_AS_DECISION_BASIS (44075ddadc76ffc526dbce64942faf3fe38666bf)   CONTRACT_CHANGES=PROPOSED_NOT_APPROVED   IMPLEMENTATION_GO_I3_I5=PENDING   VALUES_PROPOSED=NONE
INDEPENDENT_SLICES=I1,I2,I4,I6 (DONE)   CONDITIONAL_SLICES=I3,I5,I7 (Rev. 4: O-9=A, O-5=L2 als Architekturziel, I5 Untersuchungskandidat M ohne belegte W5-Erfüllung; Umsetzung nur nach Plan-Freigabe und qualifizierten Eingaben; bleiben im Umfang)
FINAL_EVIDENCE=I8 (nach Klärung aller bedingten Slices und auf endgültigem Softwarestand; §§7.2, 7.3 und 7.6)
F-3=DECIDED (kein automatischer Teilabschluss; Reduktion des Abschlussumfangs nur per separatem Ownerentscheid)
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   G-P1/G-T/G-C1/G-P2/G-C2=NOT_GRANTED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Ziel und Nicht-Ziele

**Ziel (Rev. 3):** Ein zusammenhängender Software-PR (#235, Issue #234) koordiniert die konkret belegten digitalen Restarbeiten zu #35: V1 (firmwarefeste Grenzen), V2 (Restnachweise), W5/M4 (unabhängige Überwachung) und B4 (produktiver Rücksetzpfad). Abschlussziel ist ein softwareseitig verifizierter Stand
mit beiden gebauten ESP-IDF-v6.1.1-Profilen, dokumentierter Artefaktidentität, Konfiguration, Ressourcenberichten und digitalen Nachweisen. Beibehalten: Roadmap-Sync nach #233, Entscheidungsvorlage in Gatepaket C1 §10 (Rev. 2, erledigt).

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
| F-3 | **Entschieden (Owner):** PR #235 bleibt der gemeinsame Software-Integrations-PR; **kein automatischer Teilabschluss** bei fehlenden Eingaben. Unabhängige Slices werden nach Planfreigabe bearbeitet, ausstehende Eingaben punktgenau zur Entscheidung vorgelegt. I3/I5/I7 bleiben im Umfang, bis ihre Voraussetzungen geklärt sind und der freigegebene Umfang umgesetzt oder ein fachlich begründeter Nichtbedarf **ausdrücklich** entschieden ist. Eine Reduktion des Abschlussumfangs erfordert einen separaten ausdrücklichen Ownerentscheid. Kein neuer PR, kein zwischenzeitlicher Pre-Ready oder Merge | – |
| R-1 | Vorlage als Empfehlung oder Freigabe gelesen | Statuszeile, jede Zeile „keine Empfehlung“; Review-Fokus |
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
| I3 | **V1-Erzwingung** (Schnitt-3-Plan S1, S3, S4) gemäß §8.4: Konstanten je Feld getrennt nach Unter-/Obergrenze, Erweiterung von `classify` (E2 = Option A, kein neuer Zustand), Konsistenz-`static_assert`, Einheits- und Pfadtests, Fixtures, Dokumentation, neue `SIM-`-Zeilen; Impulsakkumulator-Kappe bleibt Serviceparameter mit firmwarefester Begrenzung (O-5 = L2, vorbehaltlich fachlicher Qualifikation) | Produktionscode, Tests, Doku | O-2 (Zahlen mit Sicherheitsbegründung, einschließlich Kappe), O-3 (Mindest-Ein-Richtung), O-4 (Bestätigung) fachlich qualifiziert und vom Owner übernommen **und** ausdrückliche Umsetzungsfreigabe O-6 (die Freigabe dieses Plans ersetzt sie nicht) |
| I4 | **W5/M4-Entscheidungsgrundlage** (§7.4): je W5-Bereich Code-Anker, Mechanismus und Nachweisstand, Herstellerfakten ESP-IDF v6.1.1, Optionenübersicht ohne Empfehlung | Dokumentation in Befundbericht §10 (neu, kein neues Dokument) | keine (unabhängig) |
| I5 | **W5/M4-Umsetzung:** die getrennte Überwachung gemäß `SYSTEM_SAFETY_AND_RECOVERY` (alle Bereiche; Persistenzaufgabe, soweit für den Lauf kritisch) ist verbindlich. §8.3 führt die gemeinsame Fortschrittsüberwachung über den vorhandenen TWDT als **ressourcenschonenden Untersuchungskandidaten M**, nicht als nachgewiesene Erfüllung und nicht als abschließende Auswahl; keine zusätzliche Architektur auf Vorrat | Produktionscode (nur nach Freigabe) | O-7 a bis d fachlich qualifiziert bestätigt und vom Owner übernommen **und** das konkrete I5-Delta gegen den unveränderten Vertrag und diese Eingaben erneut beurteilt und freigegeben; kein Code vorher |
| I6 | **B4-Entscheidungsgrundlage** (§7.4): geltende #24-R1-Verträge, Trial-Semantik und historische Legacy-Regeln getrennt, vorhandene Mechanik, offene Anforderung an einen etwaigen neuen Pfad, Optionen ohne Empfehlung | Dokumentation in Befundbericht §11 (neu) | keine (unabhängig) |
| I7 | **B4: Nichtbedarf eines neuen produktiven Rücksetzpfads** (O-9 = A, Owner-Entscheid) gemäß §8.2: Begründung und Zuordnung vorhandener digitaler Nachweise; nicht belegte Vertragserfüllung und externe Eignung offen ausgewiesen; **keine** neue UI, API, Persistenz oder Resetmechanik; Status `DECIDED_NO_NEW_PATH`, `QUALIFICATION_OPEN` | Dokumentation in diesem Plan (§8.2); kein Produktionscode, kein weiterer Bericht | Plan Rev. 4 freigegeben; ein später als notwendig erkannter Pfad bräuchte Planrevision und neuen Ownerentscheid |
| I8 | **Abschlussnachweis** (§7.6, endgültiger Softwarestand, kein Zwischenabschluss): beide Profile v6.1.1 gebaut, Artefaktidentität, Konfiguration (schließt V2-6), Ressourcenberichte, digitale Nachweise | Evidence `docs/audits/ISSUE234_R1_SOFTWARE_TARGET_STATE_EVIDENCE.md` | alle Slices des Gesamtumfangs (ausgeführt oder durch ausdrücklichen Ownerentscheid als Nichtbedarf entschieden); endgültiger Codestand |

### 7.3 Abhängigkeiten und Reihenfolge

I1, I2, I4, I6 sind **unabhängig** voneinander und von fachlichen Eingaben; sie werden nicht durch offene Punkte blockiert. I3 hängt an Eingaben (O-2 bis O-6), I5 an I4, Planfreigabe Rev. 4 und O-7 a bis d, I7 ist nach O-9 = A reine Dokumentation (§8.2) ohne Produktionscode. I8 folgt als letzter Slice und bezieht sich auf den **endgültigen** Softwarestand des Gesamtumfangs, nicht auf einen Zwischenabschluss. Vorgeschlagene Reihenfolge: I2, I1, I4, I6, [I3, I5, I7, sobald ihre Voraussetzungen erfüllt sind], I8. Berührte Stellen: `test_r1_control_chain_integration` (I1, I3-Fixtures), `classifyActuatorPlannerParameters` und Konsumenten (I2, I3), `main/app_main.cpp`/`sdkconfig.defaults` (nur I5), Interlock/Application werden von I7 nicht berührt.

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
| **A. Geltende #24-R1-Verträge** | `SAFETY_AND_FAULTS` (verbindlicher #24-R1-KISS-Interlockvertrag, Z. 26–28): kein generischer persistenter Safety-Latch, kein Restart-Zähler, kein Resetzeitfenster, **keine Service-PIN-Pflicht**, Ack ist Anzeige und löscht weder Ursache noch Gate, jeder Boot validiert neu und erzeugt weder `Allowed` noch automatisch aktivierendes Resume. `ACTUATOR_TIMING` (#24-Grenze): Watchdog-Latch ist RAM-Latch je Boot; Reset im selben Boot nur über `applyExternalWatchdogFaultReset()` mit frischer Evidenz und explizitem Pfad; neue Request oder Ack löschen nicht; Reboot startet erneut all-off. `SYSTEM_SAFETY` (`SAFE_BOOT`): „Service-PIN ist kein #24-R1-Vertrag“. Diese drei Stellen sind untereinander **konsistent**; die Lesart des Satzes „Ein Neustart ist kein Fehlerreset“ (`SAFETY_AND_FAULTS`, „Grundsaetze“) ist als Quellenfrage Q-A offen (§8.9) | geltend, unverändert |
| **B. Trial-Semantik** | Trial-Plan §7: Thermal-Latch flüchtig; Rearm = Neustart und erneutes `thermal set`; Parameter nie persistent; ein produktiver Service-PIN-Reset mit Stabilitätsprüfung ist **nicht** Teil des Trials | geltend für den Trial, unverändert |
| **C. Historische Legacy-Regeln** | `SAFETY_AND_FAULTS` „C2-Legacy/Future“ (ab Z. 86–92 ausdrücklich „kein #24-R1-Vertrag“): u. a. Fehler zurücksetzen mit fünf Bedingungen und Service-PIN-Berechtigung | historisch, **nicht** R1-Vertrag; nur referenzierbar |

**Befund (digital):** `resetRequestWatchdog` hat im Produktpfad keinen Aufrufer (nur Tests); für den Thermal-Latch gibt es keinen produktiven Rücksetzpfad. Das ist mit Ebene A und B vereinbar: Rücksetzen geschieht per Neustart; für den Watchdog-Latch besteht im selben Boot zusätzlich der explizite Planner-Pfad (Ebene A) ohne produktiven Aufrufer.
**Offene Anforderung (getrennt):** Ob ein **neuer** produktiver #35-Rücksetzpfad in R1 benötigt wird, und welche Anforderung (Auslöser, Berechtigung, Vorbedingungen, Vorgängerrolle gegenüber C2/Produktbetrieb) er erfüllen müsste, ist **nicht definiert** und Gegenstand von O-9 a/b. Diese Korrektur schafft keinen Rücksetzvertrag und keine Implementierung; die Ebenen A bis C werden nicht vermischt.
**Entscheid zu O-9:** Option (1) (kein neuer produktiver Pfad; Rücksetzen bleibt der Neustart gemäß Ebene A/B) ist vom Owner entschieden (O-9 = A, §8.2); die früher geführten Optionen (2) neuer Pfad und (3) andere Gestaltung entfallen für R1, solange kein neuer Bedarf erkannt und entschieden wird.

### 7.5 Fachliche Eingaben punktgenau (aus Gatepaket C1 §10; nichts erfunden)

| Slice | Benötigte Eingabe | §10 | Folge bei Ausbleiben |
|---|---|---|---|
| I3 | **O-2:** Werte und Sicherheitsbegründung je Feld (Unter-/Obergrenze getrennt), einschließlich Unter-/Obergrenze der Impulsakkumulator-Kappe (L2). **O-3:** Richtung der Mindest-Einschaltzeit-Grenze und Bestätigung der Untergrenzen-Lesart für Mindest-Aus (technische Lesart §8.4). **O-4:** Bestätigung, dass für den Innenlüfter-Nachlauf keine firmwarefeste Grenze besteht (Vertragslesart §8.4), oder Grenze mit Begründung. **O-6:** ausdrückliche Umsetzungsfreigabe. **O-5** entschieden als Architekturziel L2, fachliche Qualifikation vorbehalten | A.2 | V1 bleibt offen; Vorgänger von `G-P2` nicht erfüllt |
| I5 | O-7 a (belegte Erfüllung und Eignung je Bereich; die Geltung der Anforderung steht nicht zur Auswahl; welche Persistenz laufkritisch ist), O-7 b (Reaktionsvertrag), O-7 c (Ausgangszustand im Reset), O-7 d (Gate-Relevanz); jeweils qualifizierte externe Bestätigung. Außerdem offen: Effektivkonfiguration, Fehlerbehandlung beim Abonnement | A.3 | W5/M4 bleibt offen; digitale Grundlage (I4) und Untersuchungskandidat (§8.3) liegen vor |
| I7 | **entschieden:** O-9 = A (kein neuer produktiver Pfad). Offen bleibt nur die fachliche Bestätigung des Nichtbedarfs und die Eignung; keine neue Eingabe für eine Implementierung | A.5 | I7 bleibt `QUALIFICATION_OPEN`; kein Code |
| (I1) | nicht Voraussetzung; offen bleiben V2-7, V2-9, V2-10 und die Frage, welche V2-Lücken Vorgänger von `G-P2` sind | A.4 (O-8) | V2-Konformität insgesamt weiter nicht belegt |
| O-1 | **nicht behandelt**: keine Vertragsrevision beabsichtigt | A.1 | bestehende Stufenfolge gilt |

### 7.6 Tests, Abschluss, Review

- **Je Slice** gezielte lokale Tests des betroffenen Bereichs (u. a. `test_r1_control_chain_integration`, `test_run_checkpoint_codec`, bei I3 die in Schnitt-3-Plan §6 genannten Tests), ohne Merge und ohne vollständigen Pre-Ready-Lauf je Slice. Gezielte Zwischenreviews nach Bedarf auf Owneranweisung.
- **I8 (Abschlussnachweis, Builder-Evidenz getrennt von Pre-Ready und CI, Muster #231):** beide Profile `esp32_bringup` und `esp32_release` auf dem Implementierungs-`HEAD` mit v6.1.1 sauber bauen; je Profil Source-HEAD, App-Binary (Größe, SHA-256), Projekt-`sdkconfig` (SHA-256) und Effektivkonfiguration inklusive Watchdog-Optionen (schließt V2-6; Vergleich zum dokumentierten Stand), `esp_idf_size`-Ressourcenbericht mit Vergleich zum Vorstand (bei Codeänderung zusätzlich `app_main`-Stackframe), Liste der ausgeführten digitalen Nachweise. Berührt eine Änderung die Reserve-Grenzen, wird angehalten und dem Owner vorgelegt. **Kein** Rückschluss auf Zielbindung, Eignung oder Hardwarefreigabe; Zielbindung setzt ausschließlich der Owner (O-10). #230-Qualifikation (Q-230-1, F-U1 bis F-U3, NVS) und externe C1/C2-Nachweise (K1–K8, `HW-33-01..05`, `REAL_PELTIER_TEST`) werden in der Evidence getrennt und offen ausgewiesen.
- **Abschluss:** Builder-Self-Check (`self-check`) nach der Implementation, Independent Review des gesamten PR, danach Pre-Ready (`host` und `esp`) nur auf Owneranweisung auf dem finalen `HEAD`; `Ready`/Merge beim Owner. Der bisherige Review deckt nur den Dokumentationsschnitt (Rev. 2) ab; der erweiterte Umfang wird als Ganzes reviewt.
- **Fehlende Eingaben (F-3, entschieden):** Es gibt keinen automatischen Teilabschluss. Unabhängige Slices (I1, I2, I4, I6) werden nach Planfreigabe bearbeitet; für I3/I5/I7 werden die ausstehenden Eingaben punktgenau (§7.5) zur Entscheidung vorgelegt. I3/I5/I7 bleiben im vorgesehenen Umfang, bis ihre Voraussetzungen geklärt sind und der jeweilige freigegebene Umfang umgesetzt oder ein fachlich begründeter Nichtbedarf **ausdrücklich** vom Owner entschieden ist. Eine Reduktion des Abschlussumfangs braucht einen separaten ausdrücklichen Ownerentscheid. Solange I3/I5/I7 offen sind, wird V1/W5/M4/B4 nicht als erfüllt ausgewiesen, und der PR wird nicht als abgeschlossen geführt; Pre-Ready und Merge erfolgen erst am Ende des Gesamtumfangs.

### 7.7 Risiken und Synchronisierung

| Nr. | Risiko | Gegenmaßnahme |
|---|---|---|
| R-4 | Scope-Aufblähung durch bedingte Slices; umgekehrt stiller Teilabschluss | Stoppregel §7.1; I5/I7 erst nach Plan-Delta; kein vorsorglicher Code; Umfangsreduktion nur per separatem Ownerentscheid (F-3) |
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
| O-7, Richtung | Espressif-first, kleinstmögliches Software-Planungsdelta auf Basis von I4, Ressourcen als Auswahlkriterium; O-7 b bis d und Eignung offen | I5 Untersuchungskandidat (§8.3), keine Implementierung vorher |
| O-5 = L2 | Impulsakkumulator-Kappe bleibt Serviceparameter mit firmwarefester Begrenzung, vorbehaltlich fachlicher Qualifikation; E2 = A | I3-Umfang (§8.4) |
| Ressourcen | `docs/RESOURCE_BUDGET_AND_MAINTENANCE.md` (R1-RAM-Referenzbasis PR #174, LVGL-Pool 49 152 B) massgebend; knappe RAM-/Stackreserven sind Auswahlkriterium | §8.3 Variantenvergleich, §8.5 I8 |

**Produktkontext (Owner-Präzisierung):** Consumer-Fermentationsschrank, kein Medizintechnikprodukt. Zusätzliche Komplexität und RAM-/Stack-/Heap-Bedarf müssen durch den tatsächlichen R1-Scope begründet sein. Das ändert keine Anforderung und kein Safety-Gate; Herkunft und Geltung der berührten Anforderungen stehen in §8.9.

### 8.2 I7 – B4: Nichtbedarf eines neuen produktiven Rücksetzpfads (O-9 = A)

**Begründung (aus geltenden Quellen, Befundbericht §11):** Ebene A (`SAFETY_AND_FAULTS`, `ACTUATOR_TIMING`, `SYSTEM_SAFETY`) verlangt für R1 weder Service-PIN noch persistenten Latch, Restart-Zähler oder Resetzeitfenster; der Watchdog-Latch ist ein RAM-Latch je Boot und geht beim Neustart verloren; der Reboot startet all-off und jeder Boot validiert neu (zur Aussage „Ein Neustart ist kein Fehlerreset“ siehe offene Quellenfrage Q-A in §8.9); Ebene B (Trial-Plan §7) legt Thermal-Rearm als Neustart plus `thermal set` fest. Ein zusätzlicher produktiver Pfad ist dafür nicht erforderlich. Er würde neue Bedien-, Berechtigungs- und Persistenzanforderungen erzeugen, die keine geltende Anforderung begründet (kein neuer Vertrag, Ebene C bleibt Legacy).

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

**Stand der Auswahl:** Es gibt **keine abschließende Auswahl**. M ist der ressourcenschonende Untersuchungskandidat; weder Vertragsabdeckung noch Ressourcenbedarf sind vollständig belegt, ein Ressourcenkonflikt ist damit weder festgestellt noch ausgeschlossen. Nicht bestimmbar sind die Rahmengröße der zusätzlichen Aufrufe und der Allokator-Overhead; aktuelle Laufzeitreserven sind nicht nachgewiesen. Offen bleiben Reaktion, Effektivkonfiguration, Fehlerbehandlung und fachliche Eignung. **Vor einer Umsetzung** wird das konkrete I5-Delta gegen den unveränderten Vertrag und die qualifizierten externen Eingaben erneut beurteilt und gesondert freigegeben. Keine zusätzliche Task, keine Stackvergrößerung, keine Absenkung von Reserven, keine PSRAM-Annahme, keine Schwächung einer Sicherheitsanforderung zur Speicherersparnis. Bei Konflikt wird der Befund mit begründeten Alternativen vorgelegt.

**Nachweise des Deltas (digital, Host nicht möglich):** der Aufruf liegt in ESP-IDF-Adaptercode (`main/`, `device_platform_esp_idf`), nicht in portabler Fachlogik; es wird bewusst **keine** Abstraktion nur für einen Host-Test eingeführt (KISS, keine Überabstraktion). Nachweis: beide Profile bauen mit v6.1.1, Effektivkonfiguration und Ressourcenvergleich in I8; Wirksamkeit, Timeout-Verhalten und Reaktion sind externe Laufzeitnachweise (`NOT_RUN`).

### 8.4 I3 – V1: Planung für L2 und Vertragslesart zu O-3/O-4

**Technische Schlussfolgerungen aus dem geltenden Vertrag (`ACTUATOR_TIMING`; keine fachliche Entscheidung, keine Zahlen):**

| Punkt | Vertragsstelle | Technische Schlussfolgerung | Fachlich offen |
|---|---|---|---|
| Mindest-Auszeit | „Mindest-Auszeit und Polaritätswechsel-Totzeit müssen vor einer neuen Richtung beide erfüllt sein; firmwarefeste **Untergrenzen** dürfen durch Konfiguration nur verschärft werden“ (Phase 7B); „Beide Werte … innerhalb firmwarefester Grenzen“ | Technische Lesart: Der Vertragstext stützt die Richtung Untergrenze (Totzeit zusätzlich ausdrücklich „niemals unterschritten“). Der Schnitt-3-Plan führt Mindest-Aus ohne Richtung (dokumentierte Divergenz); sie wird dem Owner vorgelegt und nicht still aufgelöst | Bestätigung der Lesart (O-3 zweiter Teil); Zahl und Sicherheitsbegründung (O-2) |
| Mindest-Einschaltzeit | „innerhalb firmwarefester Grenzen“ ohne Richtung; strukturelle Beziehung `minimumOn ≤ Schaltfenster` besteht bereits in `classify` | Die Richtung einer **firmwarefesten** Grenze lässt sich aus dem Vertrag nicht ableiten; die Obergrenze durch das Schaltfenster ist strukturell, nicht firmwarefest | Richtung (Unter/Ober/beide) und Zahl (O-3 erster Teil, O-2) |
| Innenlüfter-Nachlauf | „konfigurierbar“; „zulässiger Einstellbereich … `TBD_COMMISSIONING`“; `0` zulässig; für den Außenlüfter dagegen ausdrücklich „firmwarefeste Mindest- und Maximalgrenzen“ | Der Vertrag nennt für den Innenlüfter keine firmwarefeste Grenze; die Lesart „keine V1-Grenze, `0` bleibt zulässig“ ist mit dem Vertrag verträglich. Der Einstellbereich bleibt eine PIN-geschützte Serviceeinstellung und ist nicht dasselbe wie eine firmwarefeste Grenze | ob eine Grenze aus Sicherheitsgründen dennoch nötig ist (Fehlerstrategie Phase 8B/8C offen) → Bestätigung ja/nein (O-4) |
| Impulsakkumulator-Kappe (O-5 = L2) | „feste Obergrenze, nicht unbegrenzt wachsend“; Kappe ist bereits Servicefeld (`pulseAccumulatorCapMillis`) mit Beziehung `Kappe ≥ minimumOn` | L2 ändert weder Parameter- noch Persistenzvertrag (kein Schemawechsel, E2 = A); V1 ergänzt die firmwarefeste Begrenzung des bestehenden Felds; keine neue Konstante als Parameterersatz (L1 entfällt) | Zahlen der Begrenzung mit Begründung (Teil von O-2) |

**I3-Umfang nach Freigabe (Schnitt-3-Plan S1, S3, S4 unverändert gültig):** Konstanten je Feld getrennt nach Unter-/Obergrenze, Erweiterung von `classifyActuatorPlannerParameters`, Konsistenz-`static_assert`, Einheits- und Pfadtests P1–P11 (P8 durch I2 vorbereitet), Fixtures, Doku. Bestehende Validierungs- und Persistenzstruktur bleibt. Folge für bereits gespeicherte Sätze außerhalb neuer Grenzen: Ablehnung wie im Schnitt-3-Plan (E2 = A; Befundbericht B1-F4) mit dort definierter Folge; keine neue Semantik.

**Ressourcen I3 (Schätzung):** konstante Grenzen in Flash (Größenordnung zweistellige Bytes je Konstante, nicht bestimmbar vorab), 0 DRAM, 0 Heap, kein neuer Task; `classify` bleibt eine reine Funktion ohne Allokation, Stackrahmen unverändert in der Größenordnung (nicht bestimmbar vorab, im I8-Vergleich).

**Offene fachliche Eingaben für I3:** O-2 (Zahlen mit Sicherheitsbegründung je Feld, einschließlich Kappe; Messbasis `HW-33-04` `NOT_RUN`), O-3 (Richtung Mindest-Ein; Bestätigung der Mindest-Aus-Lesart), O-4 (Bestätigung der Lesart, keine Innenlüfter-Grenze), fachliche Qualifikation der L2-Wahl, O-6. Es werden keine Grenzwerte erfunden; vor diesen Freigaben keine Implementierung.

### 8.5 I8 – Ressourcenpräzisierung (keine neue Ressourcen-SSOT, keine Messkampagne)

Der vorgesehene Profilvergleich (§7.6) wird präzisiert: je Profil Vergleich der statischen Anteile (DRAM, IRAM, Flash) gegen den dokumentierten Vorstand (`ISSUE230_…_EVIDENCE.md`, `esp_idf_size`); die tatsächlich betroffenen Stackpfade (nicht nur `app_main`: bei I5 zusätzlich `Ds18b20Sampler::run`, soweit der Build den Rahmen ohne neue Werkzeuge liefert, sonst „nicht bestimmbar“); die Task-/Stackbudgets als Tabelle (Main 24 576 B, Sampler 4 096 B, unverändert; keine Vergrößerung); dokumentierbare zusätzliche Heapkosten als Rechnung (Anzahl Allokationen × `sizeof`, Allokator-Overhead als nicht bestimmbar). **Getrennt** davon werden externe Laufzeitnachweise (Heap-Minimum, größter freier Block, Stack-HWM) als `NOT_RUN` ausgewiesen und nicht als erbracht dargestellt. Die Ergebnisse stehen in der I8-Evidence, nicht in einem neuen Ressourcendokument; die Basiszahlen in `RESOURCE_BUDGET_AND_MAINTENANCE.md` bleiben unverändert.

### 8.6 Tatsächlich noch offene fachliche Eingaben (Stand Rev. 4)

Maßgebend ist die Tabelle in §7.5 (je Slice, mit Verweis auf Gatepaket C1 §10). **Entschieden** sind nur O-5 = L2 (Architekturziel, fachliche Qualifikation vorbehalten) und O-9 = A (kein neuer produktiver Pfad, Qualifikation offen); alle Vertragslesarten dieses Plans (§8.4) sind technische Schlussfolgerungen mit offener Bestätigung. I8 folgt auf dem endgültigen Softwarestand; Zielbindung nur durch den Owner (O-10). Unverändert getrennt offen: O-8, #230-Qualifikation, externe C1/C2-Nachweise, D-1, #177. F-3 gilt unverändert.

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

**Offene Quellenfragen (an Owner und unabhängig qualifizierte Fachperson; keine wird hier aufgelöst):**

| Nr. | Frage | Quellen |
|---|---|---|
| Q-A | `SAFETY_AND_FAULTS` „Grundsaetze“ (nicht als Legacy gekennzeichnet) sagt „Ein Neustart ist kein Fehlerreset“; zugleich geht der RAM-Latch beim Neustart verloren und es gibt für den Thermal-Latch keinen anderen Rücksetzweg. Wie ist der Satz im R1-Umfang mit O-9 = A vereinbar zu lesen? | `SAFETY_AND_FAULTS` „Grundsaetze“; `ACTUATOR_TIMING` „Issue #24 Release-1-Grenze“; Trial-Plan §7 |
| Q-B | Welches Issue trägt die Umsetzung der getrennten Überwachung? Die Abschnittsüberschrift nennt „#24-R1“, #24 hat sie aber nicht umgesetzt. (Dieser PR führt sie unter #35.) | `SYSTEM_SAFETY_AND_RECOVERY`; #24-Plan |
| Q-C | Was bedeutet „getrennt überwacht“ für Aufgaben, die im selben Task laufen (Regel-, Sicherheits-/Fehler-, Persistenzausführung)? | `SYSTEM_SAFETY_AND_RECOVERY` „Getrennte Ueberwachung“ |

Bis zu einer gesondert qualifizierten und genehmigten Vertragsentscheidung bleiben alle Anforderungen und Safety-Gates unverändert. O-5 = L2 und O-9 = A bleiben bestehen.

---

## 9. Rev. 5 – Workshopentscheid und Vertragsvorschläge (10.12.2026)

**Nachtrag:** Rev. 5 ist auf `44075ddadc76ffc526dbce64942faf3fe38666bf` als Entscheidungsgrundlage freigegeben, nicht als Vertrags- oder I3/I5-Umsetzungsfreigabe. Gezielte Restnachweise und ihre Grenzen: [Befundbericht §12.7](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#127-gezielte-restnachweise-nach-rev-5).

**Grundlage:** reviewter HEAD `6b695c831dbb9adaffe252af0470ba5a619ca6c7`, freigegebene Rev. 4 `fde9d44a6485d8428cd5076435079fea23a8e2aa`, [Befundbericht §12](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#12-entscheidungsgrundlage-i3i5-aus-software--und-regelungssicht) und die einzige gepflegte [Entscheidungsvorlage C1 §10](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a). Die historische Fragenlage vor dem Workshop ist in §12.6 anhand des dort genannten früheren Commits nachvollziehbar; §12.6 selbst nennt den aktuellen Entscheidungsstand.

**Entschieden:** E-1=C: Schutzgrenzen nur vorab, soweit belastbar begründbar; messabhängige Grenzen bleiben offen. E-2=C+B: notwendige Schutzgrenzen von Regelungs- und Strukturgrenzen unterscheiden und erstere zentral im Quellcode pflegen. E-3=B: die Beurteilung in §12.1–12.2 einzeln fortführen, L2 einschliesslich Invariante einordnen. E-4=B: relevante Ausfälle nachweislich abdecken statt eine Anzahl separater Mechanismen vorzuschreiben. E-5=B: schutzziel- und fehlerfallspezifische Reaktion vorschlagen. E-6=B: technische Abhängigkeit und organisatorische Bündelung trennen. E-7=A: gezieltes Rev.-5-Delta zur Prüfung; keine Umsetzung. O-9=A und F-3 bleiben bestehen. Diese Architektur- und Arbeitsrichtungen sind **weder** qualifizierte Fachentscheide über Grenzen, Abdeckung, Reaktion oder Gates **noch** eine Vertrags- oder Umsetzungsfreigabe.

### 9.1 I3 – Prüfung und vorgeschlagene Vertragsdeltas

Alle Zeilen beziehen sich auf [ACTUATOR_TIMING](../ACTUATOR_TIMING.md), die dort genannten Abschnitte und Phase 7B; die allgemeine R1-Basis zu firmwarefesten Grenzen steht in [SPECIFICATION_REVIEW](../SPECIFICATION_REVIEW.md) „Safety“. Die folgende Zielformulierung ist jeweils ein **Vorschlag zur separaten fachlichen Prüfung und Owner-Vertragsfreigabe**; auch die Entfernung einer Pflicht wird nicht vorweggenommen. Bei Unklarheit bleibt die bisherige Pflicht unverändert. Strukturvalidierung (`classifyActuatorPlannerParameters`), PIN-Schutz, Laufschnappschuss und E2=A (strikte Validierung/Persistenz, keine Migration) bleiben erhalten.

| Anforderung / geltende Stelle | Vorschlag gegenüber Rev. 4 und Begründung | Noch erforderlich |
|---|---|---|
| Polaritäts-Totzeit, „Richtungswechsel“ und Phase 7B | Firmwarefeste **Untergrenze beibehalten**: Schutz der Leistungsstufe; Servicewert darf sie nur verschärfen. Keine Obergrenze neu fordern. | Fachperson begründet Untergrenze anhand Bauteilen, realem Aufbau und ggf. Messung `HW-33-04`; Owner übernimmt sie. |
| Schaltfenster, „Gemeinsames … Schaltfenster“ | Schutz-Untergrenze beibehalten (kein faktisch hochfrequentes PWM). **Vorschlag:** firmwarefeste Obergrenzenpflicht nur dann entfallen lassen, wenn sie ausschliesslich den Regelungsbereich begrenzt; servicekonfigurierbar und strukturelle `2^53`-Grenze bleiben. Diese mathematische Grenze ist keine Schutzgrenze. | Fachprüfung möglicher Schutzwirkung einer grossen Fensterdauer und Zusammenwirken mit Min-Ein/Kappe; Untergrenze begründen, bei Schutzbedarf Obergrenze beibehalten und qualifizieren. |
| Mindest-Aus, „Mindest-Ein- und Mindest-Auszeit“ und Phase 7B | Untergrenze zunächst beibehalten: Phase 7B nennt sie, Schutzzweck jedoch nicht ausdrücklich belegt. **Kein Streichvorschlag allein wegen unklarer Schutzwirkung.** | Schutzbedarf und Richtung fachlich klären, auch Redundanz gegenüber Totzeit und übrigen Sperren für gleiche und wechselnde Richtung; nur bei belegtem Nichtbedarf gezielter Änderungsentscheid. |
| Mindest-Ein, gleicher Abschnitt | **Vorschlag:** bei belegtem rein regelungstechnischem Zweck keine zusätzliche firmwarefeste Unter-/Obergrenze verlangen; Serviceparameter bleibt, insbesondere `> 0` und `≤ Schaltfenster`. Daraus folgt keine physische Schutzobergrenze. | Fachprüfung extrem kurzer Impulse und thermisch/elektrischer Schutzwirkung; falls erforderlich Grenzrichtung und Wert qualifizieren statt streichen. |
| Außenlüfter-Nachlauf, „Betrieb und Nachlauf“ | Schutz-Mindestgrenze und notwendige Lüfterreaktion beibehalten. **Vorschlag:** Pflicht zu firmwarefester Maximalgrenze nur bei nachgewiesen rein betrieblichem Zweck entfallen lassen; vorhandene Nachlauf-Deadlines und Vorrang der Wärmeabfuhr bleiben. | Mindestdauer anhand Restwärme/Versorgung qualifizieren; Schutzwirkung eines zu langen Laufs und mögliche Redundanz prüfen; bei Schutzbedarf Maximum beibehalten und begründen. |
| Impulsakkumulator, „Kleine Regleranforderungen …“ | L2 bleibt Architekturziel: Kappe Serviceparameter, bestehende feste Obergrenze und `Kappe ≥ Mindest-Ein` gelten. `Kappe ≤ Schaltfenster` ist **nur ein Vorschlag** für die firmwarefeste Begrenzung unter L2; sie erbt eine numerische Obergrenze nur, falls eine solche für das Fenster tatsächlich besteht, und beweist für sich keine feste absolute Obergrenze. Keine Streichung der Vertragspflicht. | Fachperson/Owner klären, ob Relation und ggf. zusätzliche feste Schranke die geltende Obergrenze erfüllen. §12.2 beobachtet `Akkumulator < Mindest-Ein` nach dem Fenster und zwischenzeitlich `< 2 × Mindest-Ein`; dies war eine Code-Lesart, keine Vertragsersetzung. Gezielte Tests, Annahmen und Grenzen siehe Befundbericht §12.7; fachliche Eignung bleibt offen. |
| Gegenrichtungsquote und -dauer | Kein neues firmwarefestes Limit vorschlagen; vorhandene endliche Quote `(0, 1]` und positive Dauer bleiben strukturell, fachliche Betriebswerte einstellbar. | Bestätigen, dass kein zusätzlicher Schutzbedarf besteht; Richtungswechsel- und Totzeitschutz gesondert nachweisen. |
| Request-Watchdog-Zeit, „Aktualisierungs-Watchdog“ | Kein neues firmwarefestes Limit in I3 vorschlagen; positive strukturelle Prüfung bleibt. Eine sehr grosse Zeit kann den Schutz entwerten; die geforderte Ableitung aus Zyklen und Latenz bleibt verbindlich. | V2-9/W4: zulässige Erkennungsdauer, Sensor-/Reglerzyklen und maximale Latenz qualifizieren; bei Bedarf begründetes separates Vertragsdelta. |
| Innenlüfter-Nachlauf, „Innenlüfter und Nachlauf“ | Keine firmwarefeste Grenze genannt; `0` bleibt strukturell zulässig, Service-Einstellbereich offen. Keine neue Grenze ohne Nachweis. | O-4 und Fehlerstrategie Phase 8B/8C fachlich bestätigen; benötigte Lüfterreaktion unabhängig prüfen. |

**Konstantenort nach Freigabe:** Für die in I3 tatsächlich qualifizierten firmwarefesten **Planner-Schutzgrenzen** ist die bestehende Parameter-/Validierungsdatei `lib/fermentation_app/src/actuator_plan_types.hpp` vorgesehen: Sie enthält `ActuatorPlannerParameters` und die zentrale `classifyActuatorPlannerParameters`-Prüfung, die vorhandene Konsumenten und Persistenzpfade bereits nutzen. Dort je Schutzgrenze genau eine `constexpr`-Definition, keine Service-/NVS-/Laufzeitänderung und keine zweite numerische Quelle; alle Prüfpfade nutzen diese Definition. Das fachfremde `configuration_limits.hpp` enthält vor allem Format- und Kapazitätsgrenzen und ist deshalb hier weniger geeignet. Bestehende Schutzkonstanten anderer Verantwortungsbereiche werden weder dupliziert noch ungeprüft verschoben; keine neue Parameterarchitektur, kein Schemawechsel. Umsetzung und konkrete Werte bleiben gesperrt.

### 9.2 I5 – Abdeckung und minimaler Prüfpfad

**Vertragsvorschlag** zu `SYSTEM_SAFETY_AND_RECOVERY` „Getrennte Ueberwachung“: „Für Sensorerfassung, Regelung, Sicherheits-/Fehlerfunktion, Aktoranforderungs-Watchdog, laufkritische Persistenz und Hauptsystem sind die relevanten Ausfälle und ihre rechtzeitige sichere Reaktion nachzuweisen. Ein Mechanismus darf mehrere Bereiche abdecken, wenn seine funktionale Abdeckung und gemeinsame Ausfallabhängigkeiten für jeden betroffenen Fehlerfall nachgewiesen und fachlich akzeptiert sind.“ Die bisherige Formulierung der getrennten Überwachung gilt bis zur separaten Freigabe; insbesondere ist dies eine materielle Änderung der geforderten Form, keine blosse Interpretation von Q-C. `ACTUATOR_TIMING` „Aktualisierungs-Watchdog“ und `SPECIFICATION_REVIEW` Watchdogpflicht sind auf Konsistenz zu prüfen; keine dortige Schutzpflicht entfällt implizit.

**Minimaler Lösungsvorschlag zur fachlichen Prüfung, keine Auswahl:** Bereits vorhandene Sensorfrische-/Thermalschutz-Auswertung und Planner-Request-Watchdog für die jeweils belegten Fehlerfälle wiederverwenden; für das nach §12.3 belegte Fehlen einer Erkennung der hängenden Hauptschleife den vorhandenen ESP-IDF-TWDT mit einem an tatsächlichen Schleifenfortschritt gebundenen Abonnement **M′** untersuchen. Er kann den Schleifenstillstand erkennen, ist aber weder eine qualifizierte sichere Reaktion noch ein Nachweis einzelner Teilfunktionen. Gegenprobe mit M und F aus §12.3: M ergänzt Sampler-Task-Stillstand, beweist keine frischen Messdaten oder vollständigen Samplerfunktionen; F kann bei tatsächlich ausgeführten Schritten deren Ausfall differenzieren, bleibt aber von derselben Schleife abhängig. Zusätzliche Einträge erst bei konkret nachgewiesener Lücke und Eignung erwägen; keine vorsorgliche Supervisor-Task, Queue, Zustandskopie oder neue Abstraktion. Die Zuordnung laufkritischer Persistenzvorgänge ist offen.

Vor einem konkreten I5-Umsetzungsentscheid: je sechs Bereichen Fehlerfälle, Erkennungs- und Reaktionspfad, gemeinsame Fehlerabhängigkeiten und Eignung anhand §12.3 belegen; einen Kettentest mit eingefrorenem Probenzeitstempel ergänzen; die Erreichbarkeit eines Schleifendurchlaufs ohne Planner-Tick bei aktiven Ausgängen prüfen und bei bestätigter Lücke behandeln. Keine Folgerung von lebender Task auf vollständige Regel-, Sicherheits- oder Persistenzausführung. UI-/Web-/Serializer-Blockaden und legitime längste Schleifenschritte vermessen; Fehlalarme und Wirkung auf den lokalen Regler prüfen. Initialisierung und Fehler beim Abonnement fail-closed beurteilen, Effektivkonfiguration beider Profile in I8 nachweisen. Timeout aus zulässiger Reaktionszeit und belegter Laufzeit herleiten, nicht Herstellerdefault übernehmen. Die offene Reaktions- und Hardwarequalifikation aus §9.3 ist zwingende Voraussetzung einer Eignungsaussage.

### 9.3 I5 – Reaktionsvertrag als Vorschlag

Für `SYSTEM_SAFETY_AND_RECOVERY` „Erste Reaktion“ und „SAFE_BOOT“, `ACTUATOR_TIMING` „Betrieb und Nachlauf“/„Aktualisierungs-Watchdog“ sowie `SAFETY_AND_FAULTS` „Grundsaetze“ wird folgende punktuelle Zielrichtung zur separaten Freigabe vorgeschlagen: „Für jeden relevanten Fehlerfall werden Erkennung, erreichbarer sicherer Zustand und zulässige Reaktionsfolge anhand des Schutzziels nachgewiesen. Peltier und beide Richtungen sind bei fehlender verlässlicher Freigabeevidenz sicher zu deaktivieren; veraltete Anforderungen dürfen keine Wiederaktivierung bewirken. Erforderliche Wärmeabfuhr ist auch im Fehlerfall zu gewährleisten, soweit der betroffene Pfad dies leisten kann. Diagnose erfolgt soweit möglich. Die Wiederherstellung der Gerätefunktion und die erneute Prozess-/Aktorfreigabe sind getrennte Schritte; Boot und Reset bleiben fail-closed, Neustart allein behebt keine Ursache und gibt keinen Prozess frei. Bestehende Fehlerverriegelung und ihre Clear-Bedingungen bleiben wirksam.“

Dies würde die heute feste Reihenfolge nur insoweit fehlerfallspezifisch ersetzen, wie eine qualifizierte Fachprüfung eine gleichwertige Schutzwirkung und die konkrete Abweichung begründet und der Owner sie ausdrücklich freigibt. **Schutzwirkung offen:** Bei blockierter Firmware kann die vorgeschlagene Reihenfolge möglicherweise nicht aktiv ausgeführt werden; ein Reset kann die Lüfterreaktion unterbrechen und bei versorgter Leistungsstufe andere Risiken als ein Versorgungsausfall erzeugen. Daher sind vor jeder Änderung nach §12.4 ausdrücklich zu qualifizieren: erreichbare Reaktionsreihenfolge bei blockierter Firmware, tatsächlicher Ausgangszustand während Reset (`HW-33-02`), Restwärme und erforderlicher Lüfternachlauf, zulässiges Erkennungs-/Reaktionszeitbudget einschliesslich legitimer UI-/Web-Latenz sowie Zulässigkeit und Zeitpunkt eines Neustarts. TWDT-Panic/Reset, ISR-Hook und Warnung sind nicht als geeignet nachgewiesen; kein Herstellerdefault ist Produktgrenzwert. Keine universelle Safety-/Recovery-Abstraktion, Fehlerklassen-FSM oder Restart-Zählung vorsehen. Q-A zur Neustart-/Fehlerreset-Lesart bleibt offen; R1-RAM-Latch und physischer Neustart sind nicht mit Prozessfreigabe gleichzusetzen.

### 9.4 Abhängigkeiten, I7 und verbleibende Entscheidungen

- **Technisch:** V1 ist nach geltendem [Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md) Vorgänger von `G-P2`/C2, **nicht** von C1. Messabhängige Grenzentscheidungen werden nicht durch Vorabwerte erzwungen; Fachperson und Owner klären, welche sichere vorgelagerte Qualifikation zur jeweiligen Grenze möglich ist. Ein offener Wert ist kein produktiver Laufzeitwert.
- **Kriterienspezifisch offen:** Für W5/M4 beurteilen Fachperson und Owner die Relevanz für `G-P1`/C1 und `G-P2`/`G-C2` anhand der konkreten Fehlerfälle, Reaktion und Prüfbedingungen (O-7 d); für V2 die einzelnen offenen digitalen/realen Nachweise und ihre Rolle gegenüber `G-P2` sowie ggf. C1/C2 (O-8); für B4 die Eignung des bestehenden Rücksetzwegs und die Rolle gegenüber C1, C2 und Produktbetrieb (O-9). Kein offenes Kriterium wird als Freigabe oder Nichtbedarf gelesen. Die Entscheidungsvorlage C1 §10 A.3–A.5 bleibt Anlaufstelle.
- **Organisatorisch:** Gemeinsamer PR und gemeinsame Kampagnenvorbereitung begründen keine zusätzliche technische Vorgängerkante. I1/I2/I4/I6 sind erledigt; fachliche Auswertung und zulässige Qualifikationsvorbereitung für I3, I5 und I7 können parallel stattfinden, soweit ihre eigenen Sicherheitsvoraussetzungen erfüllt sind. C1 vor C2 und alle erforderlichen Sicherheitsfreigaben bleiben unverändert. Keine automatische Scope-Ausgliederung; F-3 bleibt gültig. I8 ist der einmalige Abschlussnachweis auf dem endgültigen Softwarestand nach Klärung aller bedingten Slices, kein Zwischenabschluss.
- **I7:** O-9=A bleibt `DECIDED_NO_NEW_PATH`; kein zusätzlicher produktiver Resetpfad, keine neue UI, API oder Persistenz. Fachliche Qualifikation des Nichtbedarfs und Q-A bleiben offen; Neustart allein ist keine Wiederfreigabe.
- **Freigabefolge:** Owner prüft Rev. 5 anhand der exakten Plan-SHA; danach fachlich begründete Einzelentscheide und ausdrückliche Ownerfreigabe materieller kanonischer Vertragsänderungen. I3 erst nach erforderlichen qualifizierten Grenzen und O-6; I5 erst nach qualifizierter Abdeckung/Reaktion, Gate-Zuordnung, Prüfung des konkreten Deltas und ausdrücklicher Umsetzungsfreigabe. Bei unzureichender Grundlage bleibt der betreffende Slice offen. I8, unabhängiger Full Review und separat autorisierter Pre-Ready folgen erst nach dem endgültigen Softwarestand. `ACTUATOR_RELEASE=NO`, `C1=NOT_RUN`, `C2=BLOCKED`, Zielimage ungebunden.

**Kontextnachweis:** `CONTEXT_BASELINE_BRANCH=agent/issue-234-r1-c1c2-decision-package`; `CONTEXT_BASELINE_SHA=6b695c831dbb9adaffe252af0470ba5a619ca6c7`; `CONTEXT_HEAD_SHA=6b695c831dbb9adaffe252af0470ba5a619ca6c7` (vor Planänderung); `CONTEXT_PLAN_SHA=fde9d44a6485d8428cd5076435079fea23a8e2aa`; `CONTEXT_REFRESH_MODE=FULL`; `CONTEXT_DELTA=Rev.4..HEAD: Befundbericht §12, Gatepaket und Roadmap`; `SOURCE_OF_TRUTH_CONFLICT=Q-A/Q-B/Q-C offen; Vertragsvorschläge gegenüber geltendem Wortlaut nicht freigegeben`.

---

## Anlage A – Entscheidungsvorlage für die Fachperson

Die Anlage ist mit der Umsetzung (S1) in [Gatepaket C1 §10](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a) übernommen; dort steht die einzige gepflegte Fassung. Der freigegebene Wortlaut bleibt über die Plan-SHA `5f0fefeb15861a802fad6934b030bb909e0d840b` (Plan Rev. 2) in der Git-Historie nachvollziehbar (`git show 5f0fefeb15861a802fad6934b030bb909e0d840b:docs/tasks/issue-234-r1-c1c2-decision-package-plan.md`); es gibt keine dauerhafte Kopie.
