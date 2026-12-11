# #230 – ESP-IDF v6.1 → v6.1.1 Bugfix-Upgrade (Plan, Revision 2)

Auftrag: „ESP-IDF v6.1.1 – Planung und Governance-Bereinigung“ sowie Korrekturdelta Rev. 1 (Review-Basis `607ae262f90dadf23d0e55b7f7d5f0c9419a230a`: B1, B2, E-U1/E-U2, Hardware-Koordination, Governance) und Nachtrag der Ownerentscheide (E-U1 = JA, E-U2 = JA, G-1 bis G-6). Rev. 2 ersetzt Rev. 1 kanonisch (keine Nachtragsschicht). Basis: `main` `264f0a653b76351442c31be18ade9119e969c969` (nach #229). Dieser Stand ist **nur Planung und Statusbereinigung**;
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
| `mbedtls` (PSA-Nutzung: `esp_idf_replay_digest.cpp` SHA-256, `esp_idf_authentication_kdf.cpp` PBKDF2-HMAC-SHA-256) | Update auf mbedtls 4.1.1; Härtungen; AES-GCM-/ECP-Korrekturen; cross-signed-Zertifikatsprüfung standardmässig an | **projektrelevant:** SHA-256- und PBKDF2-Ergebnisse müssen byte-identisch bleiben (persistierte Credential-Hashes, Replay-Digest). Vorhandener ESP-IDF-Linux-Hosttest `esp_idf_replay_digest_host` deckt SHA-256 (Regression beibehalten); PBKDF2 hat keinen Test gegen die ESP-IDF-mbedtls → **Entscheid E-U1 = JA: minimaler Kompatibilitätsnachweis als Testergänzung (U4a)** |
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
| `README.md:15`, `docs/CI_AND_QUALITY_GATES.md:17, 407`, `docs/THIRD_PARTY_COMPONENTS.md:47`, `docs/ESP_IDF_UPGRADE_CONTRACT.md:5–6` | Pin-Angaben (`v6.1`, Commit) | Upgradevertrag: Pin einmalig nachziehen (U5); `README`, CI-Dokument, `THIRD_PARTY_COMPONENTS`: durch Verweis auf den Vertrag ersetzen (U6, G-4) |
| `scripts/*` (Build-/Prüfskripte), `scripts/check_issue90_partitions.py:32` | rufen die zentrale Prüfung auf bzw. kommentieren das NVS-Modell „ESP-IDF v6.1“ | Skripte prüfen, Kommentare nur bei sachlicher Änderung anfassen |
| `docs/tasks/issue-159-*`, `docs/tasks/issue-164-*`, `docs/audits/*`, Evidence | historische Versionsangaben | **unangetastet** |

Vor der Umsetzung wird die Liste durch einen vollständigen Repository-Grep (`fff9895`, `v6.1`, `6.1.0`) ohne historische Pfade erneut verifiziert; Treffer ausserhalb der Tabelle werden im Self-Check gemeldet, nicht still geändert.

## 5. Komponenten und Lockfile

Kanonische Quellen des Komponentenbestands sind die Manifeste `lib/device_platform_esp_idf/idf_component.yml`, `lib/fermentation_app/idf_component.yml`, `main/idf_component.yml` und `dependencies.lock`
(die `spikes/*`-Locks sind keine Produktionsprovenienz und bleiben unberührt). `dependencies.lock` wird mit dem Component Manager unter `v6.1.1` neu erzeugt und vollständig geprüft (Vertrag: nicht manuell gepflegt).
Keine zusätzlichen Komponenten-Upgrades.

**Prüfung des Lockfile-Diffs (nicht nur Versionsnummern):** je Eintrag `version`, `component_hash`, `source` (Typ und Registry-URL), die `dependencies`-Liste samt Versionsbereichen und `require`-Art, `targets`, Kopfwerte `direct_dependencies`, `manifest_hash`, `target`, Lockfile-`version`.
**Erwartung:** Änderungen nur am `idf`-Eintrag (`6.1.0` → `6.1.1`) und an daraus abgeleiteten Kopfwerten. **Stoppregel:** Ändert sich irgendein anderer Hash, eine Quelle, der Abhängigkeitsgraph oder eine Komponentenversion
(z. B. wegen eines Versionsbereichs), ist das ein zusätzliches Komponenten-Upgrade ausserhalb des Scopes: die Umsetzung hält an, der Diff wird dem Owner vorgelegt, das Lockfile wird nicht übernommen. `idf_component.yml` bleibt unverändert.

**Governance-Abweichung (ausgewiesen, nicht Teil des Upgrades):** `lib/device_platform_esp_idf/idf_component.yml` bindet `espressif/mdns` mit dem Versionsbereich `^1.2`; der Vertrag verlangt feste Versionen und schliesst unfixierte Bereiche aus.
Die aufgelöste Version ist im Lockfile fest. Die Abweichung wird hier nur ausgewiesen; Behandlung (Fixierung im Manifest) ist ein eigener Ownerentscheid ausserhalb von #230.

**Aktueller Status D-1 (11.12.2026, [#236](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/236) / PR #237, noch nicht auf `main`):** `espressif/mdns` ist im Manifest exakt auf `1.13.1` gebunden. Weil jede Manifeständerung eine Neuauflösung auslöst und dabei die indirekte Hilfsbibliothek `esp-idf-lib/esp_idf_lib_helpers` von `1.4.0` auf `1.4.2` gehoben hätte, wird sie über `overrides` auf `1.4.0` gehalten. Das vom Component Manager erzeugte `dependencies.lock` unterscheidet sich von `main` nur im `manifest_hash`; alle 14 Komponenten, Hashes, Quellen und der Graph sind identisch. Plan: [Issue-236-Plan](issue-236-mdns-version-binding-plan.md).

## 6. Umsetzungsschnitte (nach Planfreigabe; je ein Commit)

| Schnitt | Inhalt | Builder-Nachweis |
|---|---|---|
| U1 | Pin-/Vertragsstellen aus §4 (zentraler Pin `scripts/esp_idf_contract.py`, CMake-Fail-fast, Workflow, Selbsttest-Fixture) | gezielte Skript-/Selbsttests, `git diff --check`, `scripts/check_secrets.py` |
| U2 | `dependencies.lock` unter `v6.1.1` neu erzeugen; Diff nach §5 prüfen | Lockfile-Diff dokumentiert, Stoppregel angewandt |
| U3 | Ressourcen-/Konfigurationsvergleich (§6.1) | Vergleichstabelle im Evidence-Dokument |
| U4a | **PBKDF2-Kompatibilitätsnachweis (E-U1, §6.2)** | ESP-IDF-Linux-Hosttest, Läufe unter `v6.1` und `v6.1.1` |
| U4b | vorhandene ESP-IDF-Linux-Hosttests unter `v6.1.1`: `esp_idf_replay_digest_host` (SHA-256-Regression), `esp_idf_http_server_adapter_host`, `esp_idf_nvs_adapter_host`/`_consumer`, `esp_idf_shared_enable_bridge_host`; NVS-Modellprüfung `scripts/check_issue90_partitions.py` | Testausgaben je Lauf |
| U5 | Dokumentation: Upgradevertrag (Pin einmalig; **Komponentenabschnitt ersetzt durch Verweise** auf die kanonischen Manifeste und `dependencies.lock`, keine parallele Liste), `THIRD_PARTY_COMPONENTS`, Roadmap-Status; Evidence-Dokument | `git diff --check`, Linkprüfung |
| U6 | G-4 (dokumentarisch, eigener Commit): redundante **Dokument**-Pinangaben in `README.md`, `CI_AND_QUALITY_GATES.md`, `THIRD_PARTY_COMPONENTS.md` durch Verweis auf den Upgradevertrag ersetzen; der Vertrag nennt Tag und Commit einmalig. Technische, voneinander unabhängige Guards (`scripts/esp_idf_contract.py`, CMake-Fail-fast, Workflow-Pin, Selbsttest) bleiben unverändert und werden nicht abgeschwächt | `git diff --check`, Linkprüfung |

Die Werkzeugumgebung (`v6.1.1`-Checkout, Tools-Installation, `IDF_PATH`) ist Umgebungsaufgabe; der Baseline-Checkout `v6.1` ist lokal vorhanden. Ein Build von `v6.1.1` hat einen anderen App-Hash als jeder frühere Build; vorhandene Builder-Bindungen
(z. B. Gatepaket C1 §1) werden nicht überschrieben.

### 6.1 U3 – Vergleich auf zwei exakt referenzierten, sauberen Buildständen (B1)

- **Stand A (Baseline):** der Commit unmittelbar vor U1, sauberer Baum, Pin `v6.1`, unverändertes `dependencies.lock`.
- **Stand B (Upgrade):** der Commit nach U2 (Pin, Buildvertrag, Lockfile; Dokumentationsschnitte ändern keinen Buildinput), sauberer Baum, Pin `v6.1.1`.
- **Gleichheitsnachweis des Produktcodes:** `git diff <A>..<B> --stat` zeigt ausschliesslich die Dateien des dokumentierten Upgrade-Deltas (§4: Pin, Fail-fast, Workflow, Selbsttest-Fixture, `dependencies.lock`); `git diff <A>..<B> -- main lib src include partitions sdkconfig.defaults*` ist leer. Beide Stände werden mit `--allow-dirty-source-tree` **nicht** gebaut; beide Builds laufen über die kanonischen Skripte (`scripts/build_esp_idf_profiles.py`) mit unveränderter Herkunfts-/Versionsprüfung (`check_build_profiles`), je gegen den passenden ESP-IDF-Checkout; keine Umgehung dieser Prüfungen.
- **Zuordnung der Differenzen:** App-/Flash-/DRAM-/IRAM-Grössen und Map-Unterschiede, generierte `sdkconfig` je Profil (neue/entfernte/geänderte Symbole, u. a. `HTTPD_MAX_REQ_BODY_LEN_KB`), Partitions-/Bootloader-Layout, Compilerwarnungen werden je Differenz einer der Upgrade-Quellen zugeordnet (IDF-Komponentenänderung, Pin/Buildvertrag, Lockfile); nicht zuordenbare Differenzen sind ein Befund und halten die Umsetzung an. Eingebettete Bauzeit macht die App-Hashes verschieden und ist kein Vergleichsmerkmal.

### 6.2 U4a – Minimaler PBKDF2-Kompatibilitätsnachweis (E-U1 = JA)

Neuer ESP-IDF-Linux-Hosttest nach dem Muster von `test/esp_idf_replay_digest_host` (vorhandene Hosttest-Infrastruktur, tatsächliche ESP-IDF-mbedtls/PSA des jeweiligen Checkouts, nur Testcode, **keine Produktcodeänderung**). Der produktive Adapter `EspIdfPbkdf2HmacSha256` akzeptiert nur `algorithmId` 1,
`workFactor` `10000`, Salt 16 B, Ausgabe 32 B und ein Geheimnis ≤ 256 B (Parametervertrag in `authentication_records.hpp`); öffentliche Vektoren mit anderen Iterationszahlen laufen daher nicht durch den Adapter. Deshalb zwei Teile im selben Test:

1. **Öffentliche Vektoren** (z. B. RFC 7914 §11 und weitere veröffentlichte PBKDF2-HMAC-SHA-256-Vektoren; Quelle je Vektor im Test dokumentiert) über denselben PSA-Aufrufpfad (`psa_key_derivation_setup` mit `PSA_ALG_PBKDF2_HMAC(PSA_ALG_SHA_256)`, Kosten/Salz/Passwort/Ausgabe) gegen die tatsächliche ESP-IDF-mbedtls.
2. **Produktiver Adapter** mit den Produktionsparametern gegen einen **unabhängig berechneten** Erwartungswert (Referenzimplementierung ausserhalb der ESP-IDF, z. B. Python `hashlib.pbkdf2_hmac`; Eingaben und Methode im Test dokumentiert).

Fixtures werden als Byte-/Hexfelder geführt, nicht als lesbare Passwortliterale (Erfahrung aus #222; `scripts/check_secrets.py` bleibt PASS). Der Test läuft unter `v6.1` (Baseline) und `v6.1.1` mit identischem Ergebnis; ein Fehlschlag unter `v6.1.1` ist ein Befund und stoppt das Upgrade.
**Grenze (ausgewiesen):** Der Linux-Host verwendet den Software-Pfad der mbedtls; eine etwaige ESP32-Hardwarebeschleunigung (SHA-Peripherie) wird dadurch nicht abgedeckt. Dafür siehe F-U3 (externe Beobachtung, kein neues Gate). Der Test wird als Hosttest geführt wie die bestehenden `esp_idf_*_host`-Tests (nicht Teil des Runners `run_pre_ready_gates.sh`); eine Aufnahme in den Runner wäre eine eigene Entscheidung und wird nicht vorgenommen.

## 7. Trennung der Nachweise und Gates (B2)

**Builder-Nachweise (gezielt, vor dem Review; Draft):** U1/U2-Skripttests, die Builds und Vergleiche aus U3 (je Stand A und B einmal), U4a, U4b, Lockfile-Diff, und – nach der Implementation, wie in `AGENT_WORKFLOW` §7 vorgesehen – der Self-Check `bash scripts/run_pre_ready_gates.sh self-check`.
Sie ersetzen weder den unabhängigen Review noch den Pre-Ready-Lauf. **Nicht** Teil der Builder-Nachweise: die vollständige native Suite, der vollständige clang-tidy-Lauf, die gesamte ESP-Phase samt Static Analysis und der Wrapper `scripts/run_pre_ready_and_publish.sh`.

**Owner-autorisierter Pre-Ready-Lauf (einmal, am finalen HEAD):** vollständiger Runner `host` und `esp` über `scripts/run_pre_ready_and_publish.sh`, erst nach Independent Review mit `OPEN_BLOCKERS=0` und ausdrücklicher Owner-Anweisung. Er wird **nicht** vorab manuell wiederholt; seine ESP-Phase baut
Bring-up und Release erneut als formales Gate. Die Zahlen aus U3 werden mit dem Ressourcenbericht dieses Laufs nur abgeglichen (Konsistenz, keine dritte Messkampagne). Eine zusätzliche vollständige Ausführung erfolgt nur bei konkretem Befund.

**GitHub-CI:** Das Upgrade ändert Gate-/Build-/Toolchain-Vertragsdateien der Pfadliste (u. a. Workflow, `CMakeLists.txt`, `scripts/esp_idf_contract.py`/Buildskripte laut Workflow-Liste); die Pflicht bleibt unverändert: Im Draft läuft sie nicht; nach dem Ownerwechsel auf `Ready for review` läuft sie für den reviewten Head,
ihr PASS ist Pflicht (`CI_AND_QUALITY_GATES.md`, „GitHub-CI“). Kein manueller Vorablauf ohne Owner-Anweisung.

| Bugfix-Gate des Vertrags | Plan |
|---|---|
| 1. getrennter Vollbuild Bring-up und Release | U3 (Builder) und formal im Pre-Ready-Lauf |
| 2. alle nativen Tests und Quality Gates | Pre-Ready-Lauf (Owner-autorisiert) und GitHub-CI |
| 3. Ressourcenvergleich gegen die letzte Baseline | U3 (keine Byte-Schwellen; `TBD_IMPLEMENTATION_BUDGET` bleibt) |
| 4. Diff der generierten `sdkconfig`-Dateien gegen die Overlays | U3 |
| 5. beide Hardware-Smoke-Tests (≥ 35 s je Profil, unbelastetes Board ohne externe Last, Kriterien laut Vertrag) | **ausschliesslich extern durch eine qualifizierte erwachsene Fachperson**, nur auf dem exakten finalen Implementierungs-Head (bei Head-Änderung wiederholen); der Agent führt keinen Flash und keinen Gerätezugriff aus; bis dahin `NOT_RUN` |

Verbleibende Messgates (Heap, Jitter, Watchdog, Flashatomizität, reale Hardwaremessungen) werden durch den Build nicht ersetzt.

**Koordination mit C1/C2 (organisatorisch):** Die externe Qualifikation des Upgrade-Smokes und eine spätere C1/C2-Kampagne dürfen **organisatorisch** koordiniert werden (z. B. dieselbe Fachperson und dieselbe Sitzungsplanung). Die Nachweisziele bleiben getrennt: Upgrade-Smoke-Evidence bindet an den App-Hash des Upgrade-Heads
und ist keine C1/C2-Evidence; C1/C2-Evidence bindet an die Zielbindung (Gatepaket C1 §1a, bleibt `UNBOUND_PENDING_SOFTWARE_WORK`). Die Upgrade-Gates werden dadurch weder verschoben noch gelockert; es entsteht keine neue Gerätefreigabe (`ACTUATOR_RELEASE=NO`).

## 8. Offene Entscheidungen und Fragen

| Nr. | Gegenstand | Stand / Zuständig |
|---|---|---|
| E-U1 | PBKDF2-Kompatibilitätsnachweis als Testergänzung | **entschieden: JA** (Owner), umgesetzt als U4a |
| E-U2 | Komponentenbestand im Upgradevertrag durch Verweise auf Manifeste und `dependencies.lock` ersetzen | **entschieden: JA** (Owner), umgesetzt als U5; keine parallele Liste |
| D-1 | `espressif/mdns ^1.2` (Versionsbereich) als Governance-Abweichung (§5) | ausgewiesen; Behandlung ausserhalb von #230, Owner |
| F-U1 | Eignung der Wi-Fi-/Roaming-Änderungen und des geänderten Bootloaders am realen Aufbau | Fachperson |
| F-U2 | Bootloader-Kompatibilität beim App-only-Flash (Bootloader mitflashen oder nicht) | Fachperson / Owner |
| F-U3 | ergänzende externe Beobachtung nach dem Upgrade: Anmeldung/Credential-Prüfung mit bestehenden Zugangsdaten am realen ESP32 (deckt die ESP32-Hardwarepfade ab, die der Linux-Hosttest nicht abdeckt); kein neues Gate, keine Lockerung der Smoke-Gates | Fachperson |

## 9. Risiken

Stille Komponentenänderung durch Lockfile-Neuerzeugung (Stoppregel §5); mbedtls-Verhaltensänderung bei PBKDF2/SHA-256 (U4a, F-U3); Ressourcenreserve (IRAM/DRAM-Reserve ist knapp: Vergleich in U3 entscheidet, kein Schwellenwert wird geraten);
Missdeutung als Hardwarefreigabe (Smoke bleibt `NOT_RUN`, `ACTUATOR_RELEASE=NO`); Verwechslung mit der C1/C2-Zielbindung (bleibt `UNBOUND`). Rückfall: Branch verwerfen, `main` bleibt auf `v6.1`.

## Anlage A – Governance-Prüfung (Befunde; Ownerentscheid zu G-1 bis G-6 liegt vor)

Gelesen: `AGENTS.md`, `docs/AGENT_WORKFLOW.md`, `docs/ENGINEERING_PRINCIPLES.md`, `docs/CI_AND_QUALITY_GATES.md` (Kopf, Zeitpunkte, Vollständiger lokaler Lauf, GitHub-CI, CI-Pipeline). **Keine neuen Regeln, keine Änderung von Ownerrechten oder Safety-Gates.** Nichts hiervon wird in #230 geändert,
ausser den dokumentarischen Pinangaben (U5/U6).

| Nr. | Befund | Ownerentscheid / Behandlung |
|---|---|---|
| G-1 | Die Pre-Ready-Reihenfolge, die Bedingungen des vollständigen Laufs und das Ready-Gate stehen in `AGENTS.md`, `AGENT_WORKFLOW` §8/§10 und `CI_AND_QUALITY_GATES` (obwohl `AGENTS.md` auf `AGENT_WORKFLOW` als einzige Detailquelle verweist) | akzeptiert: **separates, begrenztes Konsolidierungsdelta** (eigener Plan, eigener PR, eigene Freigabe), Entwurf s. u. |
| G-2 | `AGENT_WORKFLOW` §5 („Plan, PR-Beschreibung und ROADMAP nur bei tatsächlicher Status- oder Scopewirkung“) und `AGENTS.md`/§12/„Pflege“ („zu Beginn jedes neuen PR, nach jedem Merge, bei materieller Reihenfolgeänderung“) | **geprüft: kein materieller Widerspruch.** §5 betrifft Aktualisierungen *während* der Umsetzung; die Pflegeanlässe in `AGENTS.md` und §12 (u. a. Statuspflege nach Merge) sind mit „tatsächlicher Statuswirkung“ vereinbar, weil ein Merge bzw. ein neuer PR selbst Statuswirkung hat. Es bleibt eine **mögliche Formulierungsunklarheit** („zu Beginn jedes neuen PR“ klingt unbedingt); optionaler Einschub in §5 („zusätzlich zu den Pflegeanlässen der `AGENTS.md`“) nur im Konsolidierungsdelta von G-1/G-3, sonst keine Änderung |
| G-3 | `AGENT_WORKFLOW` §7/§9 nennen agenten-/modellspezifische Betriebsdetails (Codex, „GPT-5.6 Sol“, „Terra“) | akzeptiert: im selben **separaten Konsolidierungsdelta** neutral formulieren bzw. als Ownerkonfiguration kennzeichnen; keine neue Regel |
| G-4 | ESP-IDF-Pinangabe (`v6.1` + Commit) an mindestens acht Stellen | akzeptiert, **ausschliesslich dokumentarisch** (U6): redundante Dokumentangaben durch Verweis auf den Upgradevertrag ersetzen; technische unabhängige Guards bleiben unverändert |
| G-5 | veraltete Komponentenliste im Upgradevertrag | **mit E-U2 zusammengeführt** (U5) |
| G-6 | `ENGINEERING_PRINCIPLES.md`: keine Widersprüche gefunden | **NO-ACTION** |

**Entwurf des separaten Konsolidierungsdeltas (G-1/G-3; Vorbereitung, nicht Teil von #230):** (a) Reihenfolge `Independent Review → OPEN_BLOCKERS=0 → Owner-Anweisung → lokales Pre-Ready → Status → Ready (Owner) → Required Check → Merge` bleibt **einmal** kanonisch im CI-Dokument;
`AGENTS.md` behält die Owner-Gates in je einem Satz und verweist; `AGENT_WORKFLOW` §8/§10 verweisen statt zu wiederholen. (b) `AGENT_WORKFLOW` §7/§9: agenten-/modellspezifische Namen entfernen oder als „operative Ownereinstellung“ auslagern. (c) Optionaler §5-Einschub aus G-2.
Randbedingungen: keine Änderung von Ownerrechten, Gates, Finding-Klassen oder Safety-Regeln; vollständige Wirkungsprüfung aller Verweise; eigener Branch nach Merge von #231.
