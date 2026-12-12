# Issue #234 / PR #235 – I8: Abschlussnachweis auf dem reduzierten PR-Softwarestand

Plan: [issue-234-r1-c1c2-decision-package-plan.md](../tasks/issue-234-r1-c1c2-decision-package-plan.md) Rev. 7 (freigegeben auf `6d12ad25883312a077857b9a66b1970ec6a4553d`), [§10](../tasks/issue-234-r1-c1c2-decision-package-plan.md#10-rev-7--ownerscopeentscheid-variante-b-reduzierter-abschlussumfang) und §7.6.
Alle Aussagen sind **Builder-Nachweise** (lokal, nicht unabhängig verifiziert). Kein Flash, kein Gerätezugriff, keine Parameteränderung, keine Zielimagebindung.

**Geltungsbereich (Ownerentscheid Variante B):** Dieser Nachweis bezieht sich ausschliesslich auf den **reduzierten PR-Softwarestand** (I1, I2, I4, I6, freigabeneutrale Konfigurationsvorbereitung/-integration, dokumentierte Entscheidungen). Er ist **kein** V2-6-, V1-, W5/M4-, B4- oder Gesamtkonformitätsnachweis und nimmt den späteren Gesamtnachweis nach den ausstehenden Implementierungen nicht vorweg. Ein erfolgreicher Build ist keine Eignungs- oder Zielbindungsaussage.

```text
BUILDER_EVIDENCE=PRESENT (reduzierter PR-Stand)   V2-6=OPEN (Effektivkonfiguration nur als Beobachtung)   OVERALL_CONFORMITY_CLAIM=NONE
I3_PRODUCTIVE=NOT_IN_THIS_PR   I5_PRODUCTIVE=NOT_IN_THIS_PR   I7_QUALIFICATION=OPEN   V1/V2_REST/W5M4/B4_EVIDENCE=OPEN
D-1_BINDING=PRESERVED   PRE_READY_LOCAL_GATES=NOT_RUN   GITHUB_CI=NOT_RUN   FLASH=NO   HARDWARE_SMOKE=NOT_RUN
ACTUATOR_RELEASE=NO   C1=NOT_RUN   C2=BLOCKED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Stände, Werkzeuge, Verfahren

| Gegenstand | Befund |
|---|---|
| Baseline (Vorstand) | `main` `cceafe9a601090a58b36e4ef1340b2d8b39d0f70` (nach PR #237), sauberer eigener Worktree |
| Reduzierter PR-Stand | Quellstand `6d12ad25883312a077857b9a66b1970ec6a4553d` (Plan Rev. 7); alle späteren Commits dieses PR ändern nur Dokumentation (Prüfung in §6) |
| ESP-IDF | `v6.1.1`, Commit `051e4c4eb20346e043cdd47bc388fde75ff8af63`; Component Manager `3.1.2` |
| Verfahren | je Stand `scripts/build_esp_idf_profiles.py --require-clean-source-tree all` (beide Profile, Herkunfts-/Versions-/Profilprüfung, kein `--allow-dirty-source-tree`); danach Arbeitsbaum je Stand unverändert (0 geänderte Dateien) |
| Ergebnis beider Läufe | `PASS: esp32_bringup, esp32_release und der finale PlatformIO-Vertrag sind korrekt.` / `PASS: angeforderte ESP-IDF-Profile wurden gebaut und validiert.`; Compilerwarnungen (Zeilen mit `warning:` im Buildlog): Baseline 0, PR-Stand 0 |
| Rohdaten | ausserhalb des Repositories (`evidence-pr235-i8/`: Buildlogs, `collect.json`, Archivdaten, Symbollisten, `SHA256SUMS`) |

## 2. D-1-Bindung (Manifest und Lockfile)

`lib/device_platform_esp_idf/idf_component.yml` (Blob `fda7c610a35fa58ad3b48677674905ee8e776955`) und `dependencies.lock` (Blob `7f3f91cad992c1d2a0ed3cfc0c9ccb22289968c9`) sind im PR-Stand blob-identisch zu `main`; der Build hat beide nicht verändert (Arbeitsbaum nach dem Build unverändert). mDNS bleibt auf `1.13.1`, `esp_idf_lib_helpers` per `overrides` auf `1.4.0` (siehe [Plan #236](../tasks/issue-236-mdns-version-binding-plan.md)). Die Stoppregel (§10.6) griff nicht.

## 3. Artefaktidentität (Builder-Hashes, nicht gebunden, nicht geflasht)

| Stand / Profil | App-Datei (B) | App-SHA-256 | Bootloader (B) | Partitionstabelle (SHA-256, 12 Zeichen) | Projekt-`sdkconfig` (SHA-256, 12 Zeichen) |
|---|---:|---|---:|---|---|
| Baseline bringup | 1 848 432 | `d8cb5ec8112a92a7dde8e8e58134e4f9c249630ca673344d4d1d31da935479c1` | 25 904 | `d7f180e4ea98` | `9ebabda0988d` |
| PR-Stand bringup | 1 848 448 | `af0a5caabd13f0ef7cb18a89573c27a3405221406b15f9fb464f38fe279c5bd3` | 25 904 | `d7f180e4ea98` | `9ebabda0988d` |
| Baseline release | 1 837 456 | `32e712b5a9c12910c42ca36ca7f2462ff80c6ec956b1f1bba5f49a96162751da` | 25 904 | `d7f180e4ea98` | `6aded2c677fe` |
| PR-Stand release | 1 837 472 | `259e06d6e61c73358633412489f7a3fd42122382315ab39508e34f9e5f188e2b` | 25 904 | `d7f180e4ea98` | `6aded2c677fe` |

Die generierte `sdkconfig` ist je Profil zwischen Baseline und PR-Stand byte-identisch (Vergleich ohne Kommentarzeilen: keine Differenz). Eingebettete Bauzeit und Pfade machen die Hashes nicht reproduzierbar vergleichbar; diese Builds sind **kein** Zielimage und werden an keine Evidenzbindung (Gatepaket C1 §1/§1a) gebunden.

## 4. Effektivkonfiguration (Beobachtung, schliesst V2-6 nicht)

Unverändert gegenüber der Baseline, beide Profile (aus der generierten `sdkconfig`): `CONFIG_ESP_TASK_WDT_EN=y`, `CONFIG_ESP_TASK_WDT_INIT=y`, `CONFIG_ESP_TASK_WDT_TIMEOUT_S=5`, `CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0/1=y`, `# CONFIG_ESP_TASK_WDT_PANIC is not set`, `CONFIG_ESP_INT_WDT=y` mit `CONFIG_ESP_INT_WDT_TIMEOUT_MS=300` und `CHECK_CPU1=y`, `CONFIG_BOOTLOADER_WDT_ENABLE=y` mit `CONFIG_BOOTLOADER_WDT_TIME_MS=9000`; im Release-Profil zusätzlich `CONFIG_ESP_SYSTEM_PANIC_PRINT_REBOOT=y`. Der Stand entspricht den in [Befundbericht §8.4/§12](ISSUE35_SCHNITT2_BEFUNDBERICHT.md) dokumentierten Voreinstellungen. Das sind Herstellervoreinstellungen bzw. Projektwerte, **kein** begründetes Zeitbudget und keine Aussage zur Eignung oder zur Wirksamkeit des Schutzes; **V2-6 bleibt offen** (Plan §10.5 Nr. 3, Gatepaket C1 §10).

## 5. Ressourcenvergleich (Bytes, `esp_idf_size --format json2` auf der Map-Datei)

| Grösse | Bring-up Baseline | Bring-up PR | Δ | Release Baseline | Release PR | Δ |
|---|---:|---:|---:|---:|---:|---:|
| App-Datei | 1 848 432 | 1 848 448 | +16 | 1 837 456 | 1 837 472 | +16 |
| Flash gesamt | 1 848 320 | 1 848 324 | +4 | 1 837 344 | 1 837 348 | +4 |
| Flash Code | 1 464 118 | 1 464 122 | +4 | 1 455 046 | 1 455 050 | +4 |
| Flash Data | 262 632 | 262 632 | 0 | 260 728 | 260 728 | 0 |
| IRAM (belegt / frei von 131 072) | 102 535 / 28 537 | 102 535 / 28 537 | 0 | 102 535 / 28 537 | 102 535 / 28 537 | 0 |
| DRAM statisch (belegt / frei von 180 736) | 93 747 / 86 989 | 93 747 / 86 989 | 0 | 93 739 / 86 997 | 93 739 / 86 997 | 0 |

„frei“ = Region − belegt, **kein** Heap-, Stack- oder Laufzeitwert. Es werden keine Byte-Schwellen bewertet (`TBD_IMPLEMENTATION_BUDGET` bleibt). Archivvergleich (`esp_idf_size --archives`, Release): einzige Abweichung `libfermentation_app.a` 342 808 → 342 813 (+5 B); alle anderen Archive unverändert. Der Symbolgrössenvergleich der beiden Release-ELF-Dateien zeigt **dieselbe Symbolmenge**: vier vorhandene Funktionen ändern ihre Grösse um wenige Bytes (u. a. `validateProgramCatalog` +2 B); die Ursache dieser Layout-/Codegen-Verschiebungen wurde nicht weiter analysiert, eine funktionale Bedeutung wird nicht behauptet. `app_main`-Stackframe unverändert **9 072 B** (`.su`, Baseline = PR-Stand, `main/` ohne Änderung).

**Nicht integriert (Beleg):** In keinem der vier ELF-Dateien (beide Profile, Baseline und PR-Stand) kommt eines der Symbole `previewCapDelta`, `displayCapDeltaMillis`, `actuatorCapDeltaMillis`, `InnerFanConfigurationDraft` oder `CapDeltaDraft*` vor (`nm`, 0 Treffer). Die freigabeneutrale Konfigurationsvorbereitung ist damit im ausgelieferten Image nicht eingebunden; sie wirkt nur in Hosttests.

## 6. Integrationsprüfung (Plan §10.5 Nr. 2, lesend)

Gegenüber `main` ändern sich ausserhalb von Dokumentation und `test/` nur vier Dateien in `lib/fermentation_app/src/`: `configuration_documents.{cpp,hpp}` (nur Ergänzung der lesenden Methode `ServiceConfiguration::actuatorCapDeltaMillis() const noexcept`; kein neues Feld, kein Schreibpfad) und neu `configuration_parameter_draft.{cpp,hpp}` (freie Funktionen und Entwurfstypen ohne statischen oder globalen Zustand, ohne Persistenz, ohne Commit). Ergebnis je Punkt:

| Prüfpunkt | Befund |
|---|---|
| (a) Produktionsänderungen | nur diese vier Dateien; `main/`, `src/`, `include/`, `partitions/`, `sdkconfig*`, `CMakeLists.txt`, `scripts/`, `.github/`, `dependencies.lock`, `lib/device_platform*` ohne Änderung |
| (b) Aufrufer der neuen Symbole | ausserhalb von Tests und der eigenen Dateien keine; Web, Anzeige, Service-API, Hauptschleife, Persistenz, Planner, Boot und Ausgänge erreichen sie nicht; im ELF nicht vorhanden (§5) |
| (c) Service-Wire, Schema, Persistenzformat, Run-Snapshots | keine Produktionsdatei dieser Bereiche geändert; nur Testdateien erweitert |
| (d) Interlock, Planner, Control Chain, Watchdog-Pfade, `sdkconfig.defaults` | keine Produktionsänderung (Planner-, Control-Chain- und Codec-Änderungen betreffen ausschliesslich Tests) |
| (e) Architektur und Tests | native Tests der betroffenen Bereiche PASS (§7); die vollständige Architekturprüfung läuft im Builder-Self-Check |

Ergebnis: **kein konkreter Konflikt**; keine unvollständige produktive Integration, keine Vertragslockerung, keine unbeabsichtigte Aktivierung festgestellt.

## 7. Digitale Nachweise (gezielte native Tests, PR-Stand)

`pio test -e native` für `test_configuration_service`, `test_configuration_graph_store`, `test_configuration_parameter_draft`, `test_issue234_parameter_delta_model`, `test_run_checkpoint_codec`, `test_actuator_planner`, `test_r1_control_chain_integration`, `test_configuration_documents`: **260 Testfälle, 260 bestanden**, alle acht Suiten PASSED (Host, Mocks; Aussagegrenzen wie in [Befundbericht §10](ISSUE35_SCHNITT2_BEFUNDBERICHT.md) und [Gatepaket C1 §10](R1_C1_GATE_PACKAGE.md)). Die Tests erweisen weder V1/W5/M4/B4 noch V2-4/V2-6/V2-7/V2-9/V2-10 noch reale Hardwarewirkung.

## 8. Nicht ausgeführt / offen

Kein Pre-Ready-Lauf (`host`/`esp`), keine GitHub-CI, kein Flash, kein Hardware-Smoke, keine Laufzeitmessung (R-a-Latenz, Heartbeat), keine Zielimagebindung, kein V2-6-/Gesamtkonformitätsnachweis. Offen bleiben ausserhalb dieses PR: produktive I3/I5, I7-Qualifikation, V1, V2-Restnachweise, W5/M4, B4-Nachweise, die fachlichen Eingaben nach Gatepaket C1 §10 A.2–A.5, #230-Qualifikation und externe C1/C2-Nachweise. Pre-Ready und `Ready for review` nur auf Owneranweisung.
