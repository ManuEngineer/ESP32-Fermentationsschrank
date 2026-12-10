# #234 – R1: Gemeinsamer Software-Integrations-PR zu #35 (V1, V2, W5/M4, B4) und Entscheidungsvorlage C1/C2 (Plan, Revision 3)

Auftrag: „R1 – Anschluss an PR #229 / Issue #35“. Basis: `main` `67b79516ad818e2fabb7d44adf816309fc0285ca` (nach PR #233). Anknüpfung (keine erneute Gesamtplanung, keine neue Kampagnenmatrix):
[Plan Rev. 2 #32/#33](issue-32-33-joint-commissioning-evidence-plan.md) (D-5, O-1 bis O-12), [Gatepaket C1 §9](../audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233),
[#35-Abhängigkeitsplan §4](issue-35-dependency-resolution-plan.md). **Revision 3** erweitert den Plan auf demselben Branch gemäß „PR #235 – Gemeinsamer R1-Software-Integrationsauftrag“ (Ausgangsstand `219f4eae39331024b0e7877533da17c82c2edaa2`) um den gemeinsamen Software-Integrationsumfang (§7); §1–§6 und Anlage A gelten fort, soweit §7 sie nicht ausdrücklich ändert. Revision 2 setzte das Plankorrekturdelta Rev. 1 (Review-HEAD `b964b0602e43d45130ce5bae27af19fe737272b4`: B1, F-1, F-2, Präzisierung A.6) und den Nachtrag „Ownerentscheide zu Plan Rev. 1“ um; der Nachtrag ist keine Umsetzungs-, Parameter- oder Hardwarefreigabe. Dieser Plan-PR enthält den Roadmap-Sync nach #233 und die Entscheidungsvorlage (Anlage A); er ändert keine Anforderung.

```text
PLAN_REV2=APPROVED (5f0fefeb15861a802fad6934b030bb909e0d840b; S1_S2_DONE, nur Dokumentation)
PLAN_REV3=PROPOSED   PLAN_APPROVED_REV3=NO   IMPLEMENTATION_GO_REV3=PENDING   VALUES_PROPOSED=NONE   CONTRACT_RELAXATION=NONE
INDEPENDENT_SLICES=I1,I2,I4,I6,I8   CONDITIONAL_SLICES=I3,I5,I7 (nur mit fachlich qualifizierten, vom Owner übernommenen Eingaben)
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
| F-3 | **Abschluss bei fehlenden Eingaben** (§7.6): Soll der PR mit den unabhängigen Slices abschließen und die bedingten Slices I3/I5/I7 mit punktgenauer Eingabe offen ausweisen (Default), oder auf die Eingaben warten? | Owner |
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
| I3 | **V1-Erzwingung** (Schnitt-3-Plan S1, S3, S4): Konstanten je Feld getrennt nach Unter-/Obergrenze, Erweiterung von `classify` (E2 = Option A, kein neuer Zustand), Konsistenz-`static_assert`, Einheits- und Pfadtests, Fixtures, Dokumentation, neue `SIM-`-Zeilen | Produktionscode, Tests, Doku | O-2 bis O-5 fachlich qualifiziert und vom Owner übernommen **und** ausdrückliche Umsetzungsfreigabe O-6 für diesen Slice (die Freigabe dieses Plans ersetzt sie nicht) |
| I4 | **W5/M4-Entscheidungsgrundlage** (§7.4): je W5-Bereich Code-Anker, Mechanismus und Nachweisstand, Herstellerfakten ESP-IDF v6.1.1, Optionenübersicht ohne Empfehlung | Dokumentation in Befundbericht §10 (neu, kein neues Dokument) | keine (unabhängig) |
| I5 | **W5/M4-Umsetzung:** Inhalt wird erst nach O-7 a bis d als konkretes Plan-Delta geplant (nicht jetzt entworfen) | nach Plan-Delta | I4 und O-7 a bis d (Erfüllung/Eignung je Bereich, Reaktionsvertrag, Ausgangszustand im Reset, Gate-Relevanz) |
| I6 | **B4-Entscheidungsgrundlage** (§7.4): bestehende Rücksetzverträge, vorhandene Mechanik, Lücke, Optionen ohne Empfehlung | Dokumentation in Befundbericht §11 (neu) | keine (unabhängig) |
| I7 | **B4-Umsetzung:** nur bei O-9 a und b; konkretes Plan-Delta vorab | nach Plan-Delta | I6 und O-9 |
| I8 | **Abschlussnachweis** (§7.5): beide Profile v6.1.1 gebaut, Artefaktidentität, Konfiguration (schließt V2-6), Ressourcenberichte, digitale Nachweise | Evidence `docs/audits/ISSUE234_R1_SOFTWARE_TARGET_STATE_EVIDENCE.md` | alle ausgeführten Slices; letzter Codestand |

### 7.3 Abhängigkeiten und Reihenfolge

I1, I2, I4, I6 sind **unabhängig** voneinander und von fachlichen Eingaben; sie werden nicht durch offene Punkte blockiert. I3 hängt an Eingaben (O-2 bis O-6), I5 an I4 und O-7, I7 an I6 und O-9. I8 folgt als letzter Slice auf den endgültigen Codestand. Vorgeschlagene Reihenfolge: I2, I1, I4, I6, [I3, I5, I7, sobald ihre Voraussetzungen erfüllt sind], I8. Berührte Stellen: `test_r1_control_chain_integration` (I1, I3-Fixtures), `classifyActuatorPlannerParameters` und Konsumenten (I2, I3), `main/app_main.cpp`/`sdkconfig.defaults` (nur I5), Interlock/Application (nur I7).

### 7.4 Erarbeitete digitale Entscheidungsgrundlagen (Stand `main` `67b7951`, ESP-IDF-Checkout `v6.1.1`; Beobachtungen, keine Eignungsaussage, nichts ausgeführt)

**W5/M4 (Quellen: Code, `esp_task_wdt.h`, `docs/en/api-reference/system/wdts.rst` im Checkout v6.1.1, `SYSTEM_SAFETY_AND_RECOVERY`):**

| W5-Bereich | Code-Anker | Heutiger Mechanismus |
|---|---|---|
| Sensorerfassung | `lib/device_platform_esp_idf/src/ds18b20_sampler_task.cpp` (eigene Task, `xTaskCreatePinnedToCore`, Schleife mit `vTaskDelay`) | Frische über Probenalter; nicht im TWDT abonniert |
| Regel-, Sicherheits-/Fehler- und Persistenzaufgabe | kein eigener Task: `application.update()` in der `for (;;)`-Hauptschleife von `main/app_main.cpp` (Task „main“), je Durchlauf `vTaskDelay(kCooperativeYieldTicks)` | keine Task-Überwachung nachgewiesen |
| Aktoranforderungs-Watchdog | Planner (#23) | vorhanden |
| Hauptsystem | `sdkconfig`: TWDT aktiv (5 s, Idle-Tasks beider Kerne, `CONFIG_ESP_TASK_WDT_PANIC` nicht gesetzt), IWDT 300 ms; `sdkconfig.defaults*` setzen keine Watchdog-Option | ESP-IDF-Voreinstellung |

Herstellerfakten (v6.1.1): Der TWDT überwacht standardmäßig die Idle-Tasks und erkennt damit Tasks, die zu lange nicht yielden; weitere Tasks sind per `esp_task_wdt_add`, beliebige Nutzer per `esp_task_wdt_add_user` abonnierbar und müssen `esp_task_wdt_reset`/`esp_task_wdt_reset_user` aufrufen; bei Timeout wird standardmäßig nur gewarnt (Backtrace), ein Panic folgt nur mit `CONFIG_ESP_TASK_WDT_PANIC` bzw. `trigger_panic` (Standard: aus).
**Herleitung (nicht getestet, `NOT_RUN`):** Die Hauptschleife yieldet in jedem Durchlauf. Eine logische Blockade innerhalb eines weiter yieldenden Durchlaufs wird von den Idle-Task-Abonnements nicht erkannt; eine nicht yieldende Schleife erzeugte nur Warnung und Backtrace, also keine Sicherheitsreaktion im Sinn von `SYSTEM_SAFETY` („Peltier sofort AUS, dann Lüfterreaktion“). Daraus folgt keine Eignungsaussage und keine Konfigurationsempfehlung.
**Optionen (nicht gewählt, nicht empfohlen; Entscheid O-7 b/c):** (1) bestehende Voreinstellung belassen und Lücke ausweisen; (2) Abonnement der Hauptschleife und/oder des Sampler-Tasks mit Reset-Punkten; (3) Reaktion bei Timeout: nur Meldung oder Panic/Reset, mit der offenen Vertragsfrage „kein automatischer Neustart als erste Reaktion“ und unbekanntem Ausgangszustand im Reset (`HW-33-02`).

**B4 (Quellen: `SAFETY_AND_FAULTS` „Quittieren und Fehler zuruecksetzen“, `ACTUATOR_TIMING` „Issue #24 Release-1-Grenze“, Trial-Plan §7, `SYSTEM_SAFETY_AND_RECOVERY` „SAFE_BOOT“, `actuation_interlock.*`):**

| Aspekt | Bestehender Vertrag / Stand |
|---|---|
| Watchdog-Latch | RAM-Latch je Boot; Reset im selben Boot nur über `applyExternalWatchdogFaultReset()` mit frischer Safety-/Planner-Evidenz und explizitem Pfad; neue Request oder Ack löschen nicht; Reboot startet erneut all-off. `resetRequestWatchdog` hat im Produktpfad **keinen** Aufrufer (nur Tests) |
| Thermal-Latch | flüchtig; Rearm laut Trial-Plan §7 = Neustart und erneutes `thermal set`; produktiver Service-PIN-Reset mit Stabilitätsprüfung existiert nicht |
| Allgemeiner Fehlerreset | nur wenn Ursache nicht mehr besteht, Prüfungen bestanden, keine gleich-/höherklassige Ursache, Laufzustand rekonstruierbar und Berechtigung vorliegt; sicherheitskritische Fehler verlangen Service-PIN |
| Spannung im Vertrag | `SYSTEM_SAFETY` führt für R1 aus: „ein Service-PIN ist kein #24-R1-Vertrag“; `SAFETY_AND_FAULTS` verlangt ihn für sicherheitskritische Rücksetzungen. Welches Berechtigungsmodell für einen produktiven R1-Reset gilt, ist offen (O-9 a) |
| **Lücke** | kein produktiver Rücksetz-Aufrufer für beide Latches; für C1 laut Trial-Plan §7 nicht Vorgänger (Neustart plus `thermal set`) |

**Optionen (nicht gewählt, nicht empfohlen; Entscheid O-9):** (1) in R1 kein produktiver Rücksetzpfad, Rearm ausschließlich per Neustart (bestehender Vertrag); Software: nur Dokumentation und Nachweis des Neustartverhaltens; (2) expliziter Rücksetzpfad mit den fünf Bedingungen und Berechtigung (neue Funktion, Plan-Delta I7); (3) andere Gestaltung durch die Fachperson.

### 7.5 Fachliche Eingaben punktgenau (aus Gatepaket C1 §10; nichts erfunden)

| Slice | Benötigte Eingabe | §10 | Folge bei Ausbleiben |
|---|---|---|---|
| I3 | Werte und Sicherheitsbegründung je Feld (Untergrenze/Obergrenze getrennt), Grenzart Mindest-Ein, Untergrenze Mindest-Aus, Innenlüfter-Nachlauf (Grenze ja/nein), Lesart Impulsakkumulator L1/L2/L3, dazu ausdrückliche Umsetzungsfreigabe O-6 | A.2 (O-2 bis O-5) | V1 bleibt offen; Vorgänger von `G-P2` nicht erfüllt |
| I5 | Erfüllung/Eignung je W5-Bereich (Geltung steht nicht zur Auswahl), Reaktionsvertrag, Ausgangszustand im Reset, Gate-Relevanz | A.3 (O-7 a bis d) | W5/M4 bleibt offen; digitale Grundlage (I4) liegt vor |
| I7 | Bedingungen und Berechtigungsmodell des Rearm; Vorgängerrolle gegenüber C2/Produktbetrieb | A.5 (O-9 a, b) | B4 bleibt offen; digitale Grundlage (I6) liegt vor |
| (I1) | nicht Voraussetzung; offen bleiben V2-7, V2-9, V2-10 und die Frage, welche V2-Lücken Vorgänger von `G-P2` sind | A.4 (O-8) | V2-Konformität insgesamt weiter nicht belegt |
| O-1 | **nicht behandelt**: keine Vertragsrevision beabsichtigt | A.1 | bestehende Stufenfolge gilt |

### 7.6 Tests, Abschluss, Review

- **Je Slice** gezielte lokale Tests des betroffenen Bereichs (u. a. `test_r1_control_chain_integration`, `test_run_checkpoint_codec`, bei I3 die in Schnitt-3-Plan §6 genannten Tests), ohne Merge und ohne vollständigen Pre-Ready-Lauf je Slice. Gezielte Zwischenreviews nach Bedarf auf Owneranweisung.
- **I8 (Abschlussnachweis, Builder-Evidenz getrennt von Pre-Ready und CI, Muster #231):** beide Profile `esp32_bringup` und `esp32_release` auf dem Implementierungs-`HEAD` mit v6.1.1 sauber bauen; je Profil Source-HEAD, App-Binary (Größe, SHA-256), Projekt-`sdkconfig` (SHA-256) und Effektivkonfiguration inklusive Watchdog-Optionen (schließt V2-6; Vergleich zum dokumentierten Stand), `esp_idf_size`-Ressourcenbericht mit Vergleich zum Vorstand (bei Codeänderung zusätzlich `app_main`-Stackframe), Liste der ausgeführten digitalen Nachweise. Berührt eine Änderung die Reserve-Grenzen, wird angehalten und dem Owner vorgelegt. **Kein** Rückschluss auf Zielbindung, Eignung oder Hardwarefreigabe; Zielbindung setzt ausschließlich der Owner (O-10). #230-Qualifikation (Q-230-1, F-U1 bis F-U3, NVS) und externe C1/C2-Nachweise (K1–K8, `HW-33-01..05`, `REAL_PELTIER_TEST`) werden in der Evidence getrennt und offen ausgewiesen.
- **Abschluss:** Builder-Self-Check (`self-check`) nach der Implementation, Independent Review des gesamten PR, danach Pre-Ready (`host` und `esp`) nur auf Owneranweisung auf dem finalen `HEAD`; `Ready`/Merge beim Owner. Der bisherige Review deckt nur den Dokumentationsschnitt (Rev. 2) ab; der erweiterte Umfang wird als Ganzes reviewt.
- **Fehlende Eingaben (F-3, Default):** Der PR schließt mit I1, I2, I4, I6, I8 ab, wenn I3/I5/I7 keine übernommenen Eingaben haben; sie bleiben mit punktgenauer Eingabe (§7.5) offen. Der „integrierte, softwareseitig verifizierte Stand“ gilt dann nur für den ausgeführten Umfang; V1/W5/M4/B4-Umsetzung wird **nicht** als erfüllt ausgewiesen.

### 7.7 Risiken und Synchronisierung

| Nr. | Risiko | Gegenmaßnahme |
|---|---|---|
| R-4 | Scope-Aufblähung durch bedingte Slices | Stoppregel §7.1; I5/I7 erst nach Plan-Delta; kein vorsorglicher Code |
| R-5 | Test-Slice deckt Vertragsabweichung auf | Stopp, Befund, Planrevision; keine stille Korrektur |
| R-6 | Erfolgreicher Build als Eignung oder Zielbindung gelesen | I8-Ausschluss, Statuszeilen, Review-Fokus |
| R-7 | Evidence veraltet nach späterem Commit | Evidence nennt den Source-HEAD; Pre-Ready erst auf finalem `HEAD` |
| R-8 | Imageänderung bricht Hash-Bindung historischer Evidenz | historische Bindung bleibt historisch (D-2); neue Bindung nur durch Owner |

Synchronisiert werden mit diesem Plan-Commit: Issue #234 (Titel, Scope, Referenz zu #35), PR #235 (Titel, Beschreibung) und der Roadmap-Verweis.

---

## Anlage A – Entscheidungsvorlage für die Fachperson

Die Anlage ist mit der Umsetzung (S1) in [Gatepaket C1 §10](../audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a) übernommen; dort steht die einzige gepflegte Fassung. Der freigegebene Wortlaut bleibt über die Plan-SHA `5f0fefeb15861a802fad6934b030bb909e0d840b` (Plan Rev. 2) in der Git-Historie nachvollziehbar (`git show 5f0fefeb15861a802fad6934b030bb909e0d840b:docs/tasks/issue-234-r1-c1c2-decision-package-plan.md`); es gibt keine dauerhafte Kopie.
