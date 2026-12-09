# #230 – ESP-IDF v6.1 → v6.1.1 Bugfix-Upgrade (Plan, Revision 1)

Auftrag: „ESP-IDF v6.1.1 – Planung und Governance-Bereinigung“. Basis: `main` `264f0a653b76351442c31be18ade9119e969c969` (nach #229). Dieser Stand ist **nur Planung und Statusbereinigung**;
die Upgrade-Umsetzung beginnt erst nach Freigabe des exakten Plan-Commits.

```text
PLAN_APPROVED=NO   IMPLEMENTATION_GO=PENDING   FLASH=NO   ACTUATOR_RELEASE=NO
C1=NOT_RUN   C2=BLOCKED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Ziel und Nicht-Ziele

**Ziel:** Die fixierte ESP32-Produktionsgrundlage von ESP-IDF `v6.1` (`fff9895c82d744c7237be8847347bdd1b07c6643`) auf den stabilen Bugfix-Release `v6.1.1`
(Tag-Commit `051e4c4eb20346e043cdd47bc388fde75ff8af63`) anheben, nach den Bugfix-Gates des [Upgradevertrags](../ESP_IDF_UPGRADE_CONTRACT.md).

**Nicht-Ziele:** zusätzliche Komponenten-Upgrades, Refactorings, Hardware-/GPIO-/Partitions-/Safety-Policy-Änderungen, V1/V2/W5/M4-Arbeiten, Bindung eines C1/C2-Zielimages
(bleibt `UNBOUND_PENDING_SOFTWARE_WORK`; das Upgrade ist ein Softwarearbeitsschritt davor), Umschreiben historischer Versionsangaben und Evidence, jede Geräteaktion durch den Agenten.
Hardwarebezogene Qualifikation ausschliesslich durch eine qualifizierte erwachsene Fachperson.

## 2. Verifizierte Ausgangslage (Stand 2026-12-09, per GitHub-API gelesen)

| Gegenstand | Befund |
|---|---|
| Tag `v6.1` | annotierter Tag, zeigt auf Commit `fff9895c82d744c7237be8847347bdd1b07c6643` (= heutiger Pin) |
| Tag `v6.1.1` | signierter annotierter Tag `28569fea03f8059256af6cf37d2651b030382c06` → Commit `051e4c4eb20346e043cdd47bc388fde75ff8af63` (Release `v6.1.1`, getaggt 2026-11-13, veröffentlicht 2026-11-16, kein Prerelease) |
| Abstand | `v6.1...v6.1.1`: 1079 Commits, `ahead`, nicht `behind` (reiner Bugfix-Zweig `release/v6.1`) |
| Werkzeuge (`tools/tools.json`) | gegenüber `v6.1` unterscheiden sich nur `openocd-esp32` (`…20260703` → `…20260831`) und `esp-rom-elfs` (`20241011` → `20260528`); `xtensa-esp-elf` (`esp-15.2.0_20251204`) und `esp-clang` (`esp-21.1.3_20260408`) sind unverändert. Der Static-Analysis-Pin `ESP_CLANG_TOOL_VERSION` in `scripts/esp_idf_contract.py` bleibt damit voraussichtlich gültig (in U3 zu belegen) |
| Component-Manager-Bestand | `dependencies.lock` bindet `idf` `6.1.0` (Eintrag für Tag `v6.1`), Komponenten fest versioniert (u. a. `espressif/mdns`, `esp-idf-lib/*`, `espressif/ds18b20`, `lvgl/lvgl` `9.6.0~1`); `target: esp32` |

## 3. Hersteller-Änderungen und Auswirkung auf dieses Projekt

Quellen: [Release Notes v6.1.1](https://github.com/espressif/esp-idf/releases/tag/v6.1.1) und die Commitliste `v6.1...v6.1.1` (alle 1079 Commit-Titel gesichtet, nach Komponenten gefiltert;
für die in der Tabelle genannten Commits wurden Dateilisten bzw. Patches gelesen). **Grenze:** Das Webportal `release-notes.espressif.tools` wurde nicht ausgewertet; es wurde kein vollständiger Diff
aller 300+ Dateien gelesen. Das Projekt nutzt den klassischen ESP32 (`target: esp32`), Bluetooth/BLE sind in `sdkconfig.defaults*` nicht aktiviert.

**Release-Notes „Breaking changes“:** (1) `esp_http_server`: Content-Length-Kürzung behoben (Schutz vor HTTP-Request-Smuggling), neue Kconfig-Option `HTTPD_MAX_REQ_BODY_LEN_KB` (Default 16 MB) → **projektrelevant**, siehe Tabelle.
Alle weiteren Einträge (BLE Audio/ISO, Key Manager ESP32-C5/P4/S31, `MAC_EXT` ESP32-C5/H21) betreffen andere Chips oder nicht genutzte Funktionen → **nicht betroffen**. Security-Fixes: `esp_https_ota` (nicht genutzt; OTA ist nicht Release 1),
TEE (nicht genutzt), Wi-Fi/Supplicant (**genutzt**, siehe Tabelle).

| Komponente (Projektbezug) | Änderung in v6.1.1 | Auswirkung / Planreaktion |
|---|---|---|
| `esp_http_server` (Web-Adapter `esp_idf_http_server_lifecycle.cpp`) | Content-Length-Kürzung/Smuggling-Fix; Ablehnung `> UINT32_MAX`; Kconfig `HTTPD_MAX_REQ_BODY_LEN_KB` (16 MB); Kürzungsmeldung bei Header-Wert, dessen Länge gleich der Puffergrösse ist (`val_size <= full_size`) | **Code geprüft, kein Anpassungsbedarf erkennbar:** der Adapter begrenzt `content_len` selbst auf 4096 B (strenger als 16 MB) und liest Header mit Puffer `Länge + 1`. Neues Kconfig-Symbol erscheint im `sdkconfig`-Diff (U3). Verhalten durch Hosttest `esp_idf_http_server_adapter_host` unter v6.1.1 gegenzuprüfen (U4) |
| `mbedtls` (PSA-Nutzung: `esp_idf_replay_digest.cpp` SHA-256, `esp_idf_authentication_kdf.cpp` PBKDF2-HMAC-SHA-256) | Update auf mbedtls 4.1.1; Härtungen; AES-GCM-/ECP-Korrekturen; cross-signed-Zertifikatsprüfung standardmässig an | **projektrelevant:** SHA-256- und PBKDF2-Ergebnisse müssen byte-identisch bleiben (persistierte Credential-Hashes, Replay-Digest). Vorhandener ESP-IDF-Linux-Hosttest `esp_idf_replay_digest_host` deckt SHA-256; für PBKDF2 gibt es **keinen** Test gegen die ESP-IDF-mbedtls → Nachweislücke, Entscheid E-U1 |
| `esp_wifi` / `wpa_supplicant` (`esp_idf_network_lifecycle.cpp`) | mehrere Robustheits-/Security-Fixes (OWE-Double-Free, FT/RRM-OOB-Read, DPP, SAE-Rückgabewert, Supplicant-Portierungen), Roaming-Änderungen („Preserve roam_config ABI“, RSSI-Gewinn vor Low-RSSI-Roam), Scan-Änderungen | Keine Anpassung geplant; Roaming wird im Repo nicht konfiguriert (kein Treffer). Wirkung nur über Hardware (WLAN-Verhalten) → bleibt Fachpersonen-/Ownernachweis, nicht Teil des Gate-Smoke |
| `esp_event` | mehrere Korrekturen (Format-String in `esp_event_dump`, Mutex-/Unregister-/Cleanup-Races) | keine API-Änderung; Wirkung nur über Laufzeit; durch Builds und Smoke abgedeckt |
| `esp_timer` | Dispatch-Stall, Restart-Expiry-Race, Dump-Overflow | keine API-Änderung; positiv für Laufzeitstabilität; Smoke |
| `nvs_flash` (produktiver NVS-Adapter, Power-Cut-Evidence aus #90) | Handles bei Partition-Deinit freigeben/löschen; XTS-Kontexte nullen (verschlüsselte Partitionen) | nach Dateiliste nur `nvs_api.cpp`/`nvs_flash.h`/verschlüsselte Partition, **kein Seiten-/Item-Format-Eintrag erkennbar**; Hosttest `esp_idf_nvs_adapter_host`/`_consumer` und das NVS-Modell (`scripts/check_issue90_partitions.py`) werden in U4 gegen v6.1.1 geprüft |
| `esp_netif`, `heap`, `spi_flash`, `driver_spi` (SPI-Display), `esp_ringbuf`, `freertos`, `bootloader` (Größenoptimierung), `build` (Alignment eingebetteter Dateien, `data_file_embed_asm.cmake`) | NULL-/OOM-Härtung, Tracing-Korrekturen, DMA-Fehlerpfad, Bootloader-Größe, Ausrichtung des Längensymbols | keine geplante Anpassung; **Ressourcen- und Layoutvergleich in U3** (Bootloader-Binary ändert sich → Kompatibilität der App-only-Flash-Praxis mit dem auf dem Gerät befindlichen Bootloader ist eine Fachpersonenfrage im Smoke, Frage F-U2) |
| BLE/Bluedroid/NimBLE, OpenThread, 802.15.4, TEE, ESP32-S31/P4/C5/C6/H2/S2/S3-spezifische Änderungen, ULP, ISP, PPA, Debug-/Trace-Werkzeuge | – | nicht betroffen (anderer Chip bzw. nicht genutzt) |

## 4. Betroffene Stellen im Repository (ermittelt, Stand `264f0a6`)

| Stelle | Inhalt | Plan |
|---|---|---|
| `scripts/esp_idf_contract.py:15–16` | `ESP_IDF_TAG`, `ESP_IDF_COMMIT` (zentraler Pin; Build-, Static-Analysis- und Manifestprüfung beziehen sich darauf) | auf `v6.1.1` / `051e4c4e…` |
| `CMakeLists.txt:29–34` | Fail-fast `idf_ver STREQUAL "v6.1"` samt Meldung | auf `v6.1.1` |
| `scripts/check_secrets.py:276` | Selbsttest-Fixture mit `"idf_version": "v6.1"`, `fff9895c8` (Test-Eingabe, kein Geheimnis) | Fixture konsistent nachziehen |
| `.github/workflows/build.yml:77–78, 107` | `ESP_IDF_TAG`, `ESP_IDF_COMMIT`, Schrittname, Cache-Schlüssel (commit-gebunden) | Pin nachziehen; Cache-Schlüssel ändern sich dadurch automatisch |
| `dependencies.lock` | `idf` `6.1.0`, `manifest_hash` | **nur** per Component Manager unter v6.1.1 neu erzeugen, nicht manuell (Vertrag) |
| `README.md:15`, `docs/CI_AND_QUALITY_GATES.md:17, 407`, `docs/THIRD_PARTY_COMPONENTS.md:47`, `docs/ESP_IDF_UPGRADE_CONTRACT.md:5–6` | Pin-Angaben (`v6.1`, Commit) | routinemässig nachziehen (Statuspflege) |
| `scripts/*` (Build-/Prüfskripte), `scripts/check_issue90_partitions.py:32` | rufen die zentrale Prüfung auf bzw. kommentieren das NVS-Modell „ESP-IDF v6.1“ | Skripte prüfen, Kommentare nur bei sachlicher Änderung anfassen |
| `docs/tasks/issue-159-*`, `docs/tasks/issue-164-*`, `docs/audits/*`, Evidence | historische Versionsangaben | **unangetastet** |

Vor der Umsetzung wird die Liste durch einen vollständigen Repository-Grep (`fff9895`, `v6.1`, `6.1.0`) ohne historische Pfade erneut verifiziert; Treffer ausserhalb der Tabelle werden im Self-Check gemeldet, nicht still geändert.

## 5. Komponenten und Lockfile

`dependencies.lock` wird mit dem Component Manager unter `v6.1.1` neu erzeugt und vollständig geprüft (Vertrag: nicht manuell gepflegt). **Erwartung:** Änderungen nur am `idf`-Eintrag (`6.1.0` → `6.1.1`) und an abgeleiteten
Kopfwerten (`manifest_hash`). **Stoppregel:** Ändert sich die Version einer anderen Komponente (z. B. wegen eines Versionsbereichs wie `espressif/mdns ^1.2` oder transitiver Bereiche), ist das ein zusätzliches Komponenten-Upgrade ausserhalb des Scopes; die
Umsetzung hält an, der Diff wird dem Owner vorgelegt, das Lockfile wird dann nicht übernommen. `idf_component.yml` bleibt unverändert.

## 6. Umsetzungsschnitte (nach Planfreigabe; je ein Commit)

| Schnitt | Inhalt | Nachweis |
|---|---|---|
| U1 | Pin-/Vertragsstellen aus §4 (zentraler Pin, CMake-Fail-fast, Workflow, Dokumente, Selbsttest-Fixture) | gezielte Skripttests/Selbsttests (`check_build_profiles`, `check_secrets`), `git diff --check` |
| U2 | `dependencies.lock` unter `v6.1.1` neu erzeugen; Diff gegen §5 prüfen | Lockfile-Diff dokumentiert |
| U3 | **Vergleich auf identischer Quellbasis:** Bring-up- und Release-Build desselben Quell-HEAD je unter `v6.1` (Baseline) und `v6.1.1`; Vergleich App-/Flash-/DRAM-/IRAM-Grössen, `sdkconfig`-Diff je Profil gegen die Overlays (inkl. neues `HTTPD_MAX_REQ_BODY_LEN_KB`), Compilerwarnungen, Static-Stack-Gate, `esp-clang`-Provenienz | Vergleichstabelle im Evidence-Dokument; Hashes/Grössen nur als Builder-Nachweis |
| U4 | alle nativen Tests und Quality Gates (Pre-Ready-Wrapper nur auf Owner-Anweisung am finalen HEAD); ESP-IDF-Linux-Hosttests `esp_idf_replay_digest_host`, `esp_idf_http_server_adapter_host`, `esp_idf_nvs_adapter_host`/`_consumer`, `esp_idf_shared_enable_bridge_host` unter `v6.1.1`; NVS-Modellprüfung | Testausgaben je Lauf |
| U5 | Evidence-Dokument und Statusbereinigung (Roadmap, `THIRD_PARTY_COMPONENTS`); Hardware-Smoke-Vorlage für die Fachperson | keine Geräteaktion durch den Agenten |

Die Werkzeugumgebung (`v6.1.1`-Checkout, Tools-Installation, `IDF_PATH`) ist Umgebungsaufgabe; der Baseline-Checkout `v6.1` ist lokal vorhanden. Ein Build von `v6.1.1` hat einen anderen App-Hash als jeder frühere Build; vorhandene Builder-Bindungen (z. B. Gatepaket C1 §1) werden nicht überschrieben.

## 7. Bugfix-Gates des Upgradevertrags und Zuständigkeit

| Gate (Vertrag, „Bugfix-Upgrade“) | Plan |
|---|---|
| 1. getrennter Vollbuild Bring-up und Release | U3 |
| 2. alle nativen Tests und Quality Gates | U4 (Pre-Ready-Wrapper auf Owner-Anweisung am finalen HEAD) |
| 3. Ressourcenvergleich gegen die letzte Baseline | U3 (identische Quellbasis; keine Byte-Schwellen, `TBD_IMPLEMENTATION_BUDGET` bleibt) |
| 4. Diff der generierten `sdkconfig` gegen die Overlays | U3 |
| 5. beide Hardware-Smoke-Tests (≥ 35 s je Profil, unbelastetes Board ohne externe Last, Kriterien laut Vertrag) | **ausschliesslich externe Durchführung durch eine qualifizierte erwachsene Fachperson**, nur auf dem exakten finalen Implementierungs-Head (bei Head-Änderung wiederholen); der Agent führt keinen Flash und keinen Gerätezugriff aus. Bis dahin `NOT_RUN` |

Verbleibende Messgates (Heap, Jitter, Watchdog, Flashatomizität, reale Hardwaremessungen) werden durch den Build nicht ersetzt.

## 8. Offene Entscheidungen und Fragen

| Nr. | Frage | Zuständig |
|---|---|---|
| E-U1 | PBKDF2-HMAC-SHA-256 gegen die ESP-IDF-mbedtls ist nicht getestet (Credential-Hashes sind persistiert). Soll ein minimaler ESP-IDF-Linux-Hosttest mit öffentlichen Testvektoren (reine Testergänzung, kein Produktcode) Teil dieses Upgrades sein, oder bleibt die Lücke als offene Nachweislücke ausgewiesen? Empfehlung: Testergänzung, da mbedtls 4.1.1 betroffen ist | Owner |
| E-U2 | Der Upgradevertrag nennt als „aktuellen Produktionsstand“ nur vier Komponenten; `dependencies.lock`/`idf_component.yml` enthalten mehr (u. a. `mdns`, LVGL, `esp_lcd_*`, `cjson`). Liste im Vertrag als Statuskorrektur im Upgrade-PR anpassen? | Owner (Dokumentenkorrektur, keine Regeländerung) |
| F-U1 | Eignung der Wi-Fi-/Roaming-Änderungen und des geänderten Bootloaders am realen Aufbau (siehe §3) | Fachperson |
| F-U2 | Ob das Gerät beim App-only-Flash mit dem vorhandenen Bootloader kompatibel bleibt oder der Bootloader mitgeflasht werden muss (Smoke-Gate) | Fachperson / Owner |

## 9. Risiken

Stille Komponentenänderung durch Lockfile-Neuerzeugung (Stoppregel §5); mbedtls-Verhaltensänderung bei PBKDF2/SHA-256 (E-U1); Ressourcenreserve (IRAM/DRAM-Reserve ist knapp: Vergleich in U3 entscheidet, kein Schwellenwert wird geraten);
Missdeutung als Hardwarefreigabe (Smoke bleibt `NOT_RUN`, `ACTUATOR_RELEASE=NO`); Verwechslung mit der C1/C2-Zielbindung (bleibt `UNBOUND`). Rückfall: Branch verwerfen, `main` bleibt auf `v6.1`.

## Anlage A – Prüfung der Governance-Dokumente (Befunde, **nicht umgesetzt**, getrennt freizugeben)

Gelesen: `AGENTS.md`, `docs/AGENT_WORKFLOW.md`, `docs/ENGINEERING_PRINCIPLES.md`, `docs/CI_AND_QUALITY_GATES.md` (Kopf, Zeitpunkte, Vollständiger lokaler Lauf, CI-Pipeline). Keine neue Regel, kein neues Gate. Die routinemässigen Statusstellen
(Pin-Angaben) laufen in U1; alles Folgende ist nur Befund.

| Nr. | Befund | Art | Vorschlag (nur zur Freigabe) |
|---|---|---|---|
| G-1 | `AGENTS.md` (Abschnitt „Tests, CI und Review“) wiederholt die Pre-Ready-Reihenfolge, die Bedingungen des vollständigen Laufs und das Ready-Gate, obwohl sie dieselben Aussagen als „Details stehen ausschliesslich in `docs/AGENT_WORKFLOW.md`“ ausweist; `AGENT_WORKFLOW` §8/§10 und `CI_AND_QUALITY_GATES` führen sie erneut | normative Doppelung (DRY) | Reihenfolge nur an einer Stelle führen (CI-Dokument) und in `AGENTS.md` verweisen; Owner-Gates in `AGENTS.md` kurz belassen |
| G-2 | ROADMAP-Pflege: `AGENTS.md` („zu Beginn jedes neuen PR, nach jedem Merge …“) und `AGENT_WORKFLOW` §12/„Pflege“ stimmen überein, `AGENT_WORKFLOW` §5 sagt dagegen „nur bei tatsächlicher Status- oder Scopewirkung“ | Widerspruch (gering) | §5 auf die Regel aus `AGENTS.md` angleichen oder §5 streichen |
| G-3 | `AGENT_WORKFLOW` §7/§9 nennen agenten-/modellspezifische Betriebsdetails (Codex, „GPT-5.6 Sol“, „Terra“); das Projekt wird auch mit anderen Agenten betrieben | veraltete/zu enge Formulierung | als Ownerkonfiguration auslagern oder neutral formulieren; Owner entscheidet |
| G-4 | Die ESP-IDF-Pinangabe (`v6.1` + Commit) steht an mindestens acht Stellen (Vertrag, CI-Dokument ×2, README, THIRD_PARTY, Workflow, `esp_idf_contract.py`, CMake) | DRY-Befund | nach dem Upgrade prüfen, ob Dokumente auf `scripts/esp_idf_contract.py` verweisen können; kein Eingriff vor dem Upgrade |
| G-5 | `docs/ESP_IDF_UPGRADE_CONTRACT.md` listet nur vier Komponenten als „aktueller Produktionsstand“ | veralteter Inhalt | siehe E-U2 |
| G-6 | `docs/ENGINEERING_PRINCIPLES.md`: keine Widersprüche zu den anderen drei Dokumenten gefunden (Stichprobe aller Abschnitte gelesen) | – | keine |

Nicht gefunden: widersprüchliche Gate-Definitionen im CI-Dokument gegenüber `AGENT_WORKFLOW` (Pre-Ready-Wrapper, `pre-ready/local`, Required Check stimmen überein). Eine materielle Konsolidierung (G-1, G-3) wäre ein eigenes Delta mit eigener Freigabe.
