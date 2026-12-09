# Issue #230 – ESP-IDF v6.1 → v6.1.1: Builder-Nachweise (U1–U6)

Plan: [issue-230-esp-idf-v6-1-1-upgrade-plan.md](../tasks/issue-230-esp-idf-v6-1-1-upgrade-plan.md) Rev. 2 (freigegeben auf `fdebd7737dce16c5e094af17f40ff4f82f0f996f`).
Alle Aussagen sind **Builder-Nachweise** (lokal, nicht unabhängig verifiziert). Kein Flash, kein Gerätezugriff, keine Parameteränderung.

```text
BUILDER_EVIDENCE=PRESENT          PRE_READY_LOCAL_GATES=NOT_RUN       GITHUB_CI=NOT_RUN
HARDWARE_SMOKE_BRINGUP=NOT_RUN    HARDWARE_SMOKE_RELEASE=NOT_RUN      FLASH=NO
ACTUATOR_RELEASE=NO               C1=NOT_RUN   C2=BLOCKED   TARGET_IMAGE=UNBOUND_PENDING_SOFTWARE_WORK
```

## 1. Ziel-Checkout und Werkzeuge

| Gegenstand | Befund |
|---|---|
| ESP-IDF-Checkout | `git describe` = `v6.1.1`, `HEAD` = `051e4c4eb20346e043cdd47bc388fde75ff8af63` (gleich dem Tag-Commit laut GitHub-API), Submodule vollständig ausgecheckt |
| Werkzeuge | nur `openocd-esp32` (`v0.12.0-esp32-20260831`) und `esp-rom-elfs` (`20260528`) neu installiert; `xtensa-esp-elf` und `esp-clang` unverändert; Python-Umgebung unverändert wiederverwendet |

## 2. U1/U2 – Pin und Lockfile

Zentraler Pin (`scripts/esp_idf_contract.py`), CMake-Fail-fast, Workflow-Pin und Selbsttest-Fixture auf `v6.1.1` / `051e4c4eb20346e043cdd47bc388fde75ff8af63`.
Selbsttests PASS: `scripts/selftest_quality_gates.py`, `scripts/check_secrets.py --selftest`, `scripts/check_build_profiles.py --selftest`, `scripts/check_secrets.py`.

**Lockfile-Diff** (unter `v6.1.1` vom Component Manager erzeugt, Prüfung nach Plan §5):

```text
dependencies.lock | 2 +-   (idf: version 6.1.0 -> 6.1.1)
```

Keine Änderung an `component_hash`, `source`, Abhängigkeitsgraph, `direct_dependencies`, `manifest_hash`, `target` oder einer Komponentenversion → die Stoppregel greift nicht. Der Build im sauberen Stand B hat das Lockfile nicht verändert.

## 3. U3 – Vergleich auf zwei sauberen Ständen

| Stand | Commit | Pin | Lockfile |
|---|---|---|---|
| A (Baseline) | `fdebd7737dce16c5e094af17f40ff4f82f0f996f` | `v6.1` | `6.1.0` |
| B (Upgrade) | `4269ab7715aedd413a1865e7b3cf23b37613a67b` | `v6.1.1` | `6.1.1` |

`git diff A..B --stat`: ausschliesslich `.github/workflows/build.yml`, `CMakeLists.txt`, `dependencies.lock`, `scripts/check_secrets.py`, `scripts/esp_idf_contract.py` (je Pin/Fail-fast/Fixture/Lock). `git diff A..B -- main lib src include partitions sdkconfig.defaults*`: **leer**
(identischer Produktcode). Beide Stände in je einem eigenen sauberen Worktree mit `scripts/build_esp_idf_profiles.py --require-clean-source-tree all` gebaut; die Herkunfts-/Versions-/Profilprüfung (`check_build_profiles`) lief unverändert und meldete für beide Stände
`PASS: angeforderte ESP-IDF-Profile wurden gebaut und validiert`; kein `--allow-dirty-source-tree`. Beide Arbeitsbäume blieben nach dem Build sauber. Compilerwarnungen (Zeilen mit `warning:` im Buildlog): A 0, B 0.

### 3.1 Grössen (Bytes, `esp_idf_size --format json2` auf der Map-Datei)

| Grösse | Bring-up A | Bring-up B | Δ | Release A | Release B | Δ |
|---|---:|---:|---:|---:|---:|---:|
| App-Datei | 1 842 096 | 1 848 432 | +6 336 | 1 831 216 | 1 837 456 | +6 240 |
| Flash gesamt | 1 841 980 | 1 848 320 | +6 340 | 1 831 096 | 1 837 344 | +6 248 |
| Flash Code | 1 459 586 | 1 464 118 | +4 532 | 1 450 622 | 1 455 046 | +4 424 |
| Flash Data | 261 388 | 262 632 | +1 244 | 259 468 | 260 728 | +1 260 |
| IRAM | 101 991 | 102 535 | **+544** | 101 991 | 102 535 | **+544** |
| DRAM statisch | 93 503 | 93 747 | +244 | 93 495 | 93 739 | +244 |
| Bootloader-Binary | 26 176 | 25 904 | −272 | 26 176 | 25 904 | −272 |
| Partitionstabelle (SHA-256, 12 Zeichen) | `d7f180e4ea98` | `d7f180e4ea98` | gleich | `d7f180e4ea98` | `d7f180e4ea98` | gleich |

**Statische Regionen und verbleibender statischer Platz** (aus den Map-Dateien der A/B-Builds, `esp_idf_size`; Region = Linker-Segment `iram0_0_seg` bzw. `dram0_0_seg`; „frei“ = Region − belegt, **kein** Heap-, Stack- oder Laufzeitwert, DRAM wird zur Laufzeit mit dem Heap geteilt):

| Region | Grösse | A belegt / frei (beide Profile ähnlich) | B belegt / frei | Δ frei |
|---|---:|---|---|---:|
| IRAM, Bring-up | 131 072 | 101 991 / 29 081 | 102 535 / 28 537 | −544 |
| IRAM, Release | 131 072 | 101 991 / 29 081 | 102 535 / 28 537 | −544 |
| DRAM statisch, Bring-up | 180 736 | 93 503 / 87 233 | 93 747 / 86 989 | −244 |
| DRAM statisch, Release | 180 736 | 93 495 / 87 241 | 93 739 / 86 997 | −244 |

Es werden keine Byte-Schwellen bewertet (`TBD_IMPLEMENTATION_BUDGET` bleibt). Die IRAM-Zunahme von 544 B ist für die Review ausgewiesen; die Beurteilung der Reserve liegt beim Review/Owner.

### 3.2 Zuordnung der Differenzen (Release, Archive laut `esp_idf_size --archives`)

| Grösse | Haupttreiber (Δ B) | Zuordnung zum Upgrade |
|---|---|---|
| IRAM +544 | `libesp_system` +216, `libesp_hw_support` +212, `libpp` +56, `libesp_driver_rmt` +44, `libnet80211` +13, `libesp_driver_spi` +2 | IDF-Komponentenänderungen (esp_system, esp_hw_support, Wi-Fi-Bibliotheken, Treiber) |
| DRAM +244 | `libnet80211` +208, `libesp_system` +21, `libspi_flash` +20 | IDF-Komponenten (Wi-Fi-Blob, System, spi_flash) |
| Flash Code +4 424 | `libnet80211` +4 489, `libwpa_supplicant` +960, `libpp` +217, `libesp_event` +133, `libesp_netif` +117; `libtfpsacrypto` −1 056, `libesp_hw_support` −207, `libvfs` −189 | Wi-Fi-/Supplicant-Fixes, `esp_event`/`esp_netif`-Härtungen, mbedtls-Update (laut Release Notes und Commitliste) |
| Bootloader −272 | Bootloader-Binary | „optimize bootloader size“ (Upstream-Commit `66f79e57`) |

Differenzen ohne Zuordnung: keine festgestellt. Produktarchive (`libfermentation_app`, `libmain`, `libdevice_platform*`, `liblvgl`) erscheinen nicht unter den grössten Deltas.

### 3.3 Generierte `sdkconfig` (je Profil gegen Baseline, identische Overlays)

| Differenz | Zuordnung |
|---|---|
| `CONFIG_IDF_INIT_VERSION` `"6.1.0"` → `"6.1.1"` | Versionsstand |
| `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_CROSS_SIGNED_VERIFY` `not set` → `y` | mbedtls-Update (Standard „cross-signed“ an) |
| `CONFIG_MBEDTLS_X509_TRUSTED_CERT_CALLBACK` `not set` → `y` | mbedtls-Update (Abhängigkeit der vorigen Option) |
| neu: `# CONFIG_MBEDTLS_CONSTANT_TIME_PRIME_GEN is not set` (Abschnitt „Security hardening“), `# CONFIG_UHCI_RECV_FUNC_IN_IRAM is not set` | neue Optionen mit Voreinstellung „aus“ |

Beide Profile zeigen dieselben Differenzen. **Korrektur der Planannahme:** das in den Release Notes genannte Symbol `HTTPD_MAX_REQ_BODY_LEN_KB` ist weder in der erzeugten `sdkconfig` noch im Quellbaum `components/esp_http_server` des ausgecheckten `v6.1.1` zu finden (Textsuche ohne Treffer);
es erscheint daher nicht im Diff. Der Adapter begrenzt `content_len` ohnehin selbst auf 4096 B.

### 3.4 Builder-Hashes (Builder-Nachweis, nicht gebunden, nicht geflasht)

| Stand / Profil | App-SHA-256 | Bootloader-SHA-256 (Anfang) |
|---|---|---|
| A bringup | `d66846789951ea0e06e1b54843b108bf716e379b4118637be9cfb3bcd40cd201` | `6c6f41da57bca2a2` |
| A release | `1983081dde7c89e10ff74f82fbd67de4f5c029deaa625b7b3129ef893d315ad3` | `9b39cadd862b5807` |
| B bringup | `bb30e357baeb57db550fba85f27204da5e3fde6285c5e1f163cbbda662d89e85` | `f0a56969e3254369` |
| B release | `56bce91fbc53560c8c08d95227ad42ad387219d51b2e4423ed03721ec8ea60be` | `3edc604973c27f7a` |

Eingebettete Bauzeit macht Hashes nicht vergleichbar. Diese Builds sind **kein** Zielimage und werden an keine Evidenzbindung (Gatepaket C1 §1/§1a) gebunden; der endgültige Upgrade-Head erzeugt eigene Hashes.

## 4. U4a – PBKDF2-Kompatibilitätsnachweis (E-U1)

Neuer Test `test/esp_idf_authentication_kdf_host` (Testcode, keine Produktänderung; Beschreibung dort im README): öffentliche Vektoren (RFC 7914 §11, `c`=1/2/4096) über den PSA-Pfad der tatsächlichen ESP-IDF-mbedtls und der **produktive Adapter**
`EspIdfPbkdf2HmacSha256` mit Produktionsparametern (Work Factor 10000) gegen einen unabhängig mit Python `hashlib.pbkdf2_hmac` berechneten Wert. Die öffentlichen Vektoren wurden zusätzlich mit derselben Python-Funktion reproduziert. Eingaben als Bytefelder.

| ESP-IDF | RFC 7914 c=1 (64 B) | c=1 | c=2 | c=4096 | Adapter (Produktionsparameter) | Gesamt |
|---|---|---|---|---|---|---|
| `v6.1` (Baseline) | PASS | PASS | PASS | PASS | PASS | `PBKDF2_COMPATIBILITY=PASS` |
| `v6.1.1` | PASS | PASS | PASS | PASS | PASS | `PBKDF2_COMPATIBILITY=PASS` |

**Herkunft der fünf Referenzwerte** (Werte stehen im Testcode; hier Quelle und Methode):

| Wert | Eingabe | Quelle / Methode |
|---|---|---|
| RFC 7914 §11, `c`=1, 64 B | Passwort `passwd`, Salt `salt` | veröffentlichter Beispielvektor in RFC 7914 §11 (Primärquelle); zusätzlich mit Python `hashlib.pbkdf2_hmac('sha256', …)` reproduziert |
| `c`=1, 32 B | Passwort `password`, Salt `salt` | weit verbreiteter öffentlicher PBKDF2-HMAC-SHA-256-Vektor (kein RFC-Abschnitt als Primärquelle angegeben); mit Python `hashlib.pbkdf2_hmac` reproduziert |
| `c`=2, 32 B | wie oben | wie oben |
| `c`=4096, 32 B | wie oben | wie oben |
| Adapter, `c`=10000, 32 B | Geheimnis = Bytes `0x30..0x3b`, Salt = Bytes `0xa0..0xaf` (Testmuster, kein Zugangsdatum) | **keine öffentliche Quelle:** ausschliesslich unabhängig mit Python `hashlib.pbkdf2_hmac('sha256', secret, salt, 10000, 32)` berechnet |

Die Python-Berechnung ist eine zweite, von mbedtls unabhängige Implementierung (OpenSSL über CPython); sie ist keine kryptografische Zertifizierung.

**Grenze:** Linux-Target, mbedtls-Softwarepfad; die ESP32-Hardwarebeschleunigung ist nicht abgedeckt (F-U3, externe Beobachtung).

## 5. U4b – vorhandene Hosttests und NVS-Modell unter v6.1.1

| Test | Ergebnis `v6.1.1` | Anmerkung |
|---|---|---|
| `esp_idf_replay_digest_host` (SHA-256) | `REPLAY_DIGEST_KNOWN_VECTOR=PASS` | – |
| `esp_idf_shared_enable_bridge_host` | 13 Tests, 0 Failures | – |
| `esp_idf_http_server_adapter_host` | `ESP_IDF_HTTP_ADAPTER_DISPATCH=PASS` (alle Fälle) | Der erste Lauf scheiterte mit `bind (98)`: Port 8080 war durch einen unabhängigen Prozess der Umgebung belegt. Wiederholung in einem isolierten Netzwerk-Namespace: PASS; Baseline `v6.1` im selben Verfahren ebenfalls PASS |
| `esp_idf_nvs_adapter_host` | nach dem freigegebenen Testdelta (`5614aed…`, siehe 5.1): **`ISSUE90_HOST_ADAPTER_GATE=PASS`** im eingecheckten Stand, sauber gebaut | vorher im Repo-Stand unter `v6.1` und `v6.1.1` nicht baubar (vorbestehende Konfigurationsdrift); Nachweisgrenzen siehe 5.1 |
| `esp_idf_nvs_adapter_consumer` | **nicht baubar** (Component-Manager: `esp-idf-lib/i2cdev 2.1.2` für das Linux-Target nicht auflösbar); **kein PASS**, kein Ersatz durch den Produktbuild | identisch unter `v6.1` → vorbestehend; vom Owner akzeptierte begrenzte Abweichung von U4b, FOLLOW-UP (5.2) |
| `scripts/check_issue90_partitions.py` (NVS-Modell) | Exitcode 0 | Modellprüfung gegen die Partitionstabelle; keine Aussage über das NVS-Laufzeitverhalten |

### 5.1 NVS-Hosttest: Abgrenzung, freigegebenes Testdelta und Ergebnis

**Ursache des früheren Buildfehlers:** Das Wurzel-`sdkconfig.defaults` setzt `CONFIG_CJSON_NESTING_LIMIT=4` (Zeile 24); `test/esp_idf_nvs_adapter_host/sdkconfig.defaults` setzte es nicht. Der Test zieht `fermentation_app` (und damit `web_json_codec.cpp`) mit der cJSON-Voreinstellung (Limit 1000) hinein, die `static_assert` auf 4 schlug fehl.
Die Konfigurationsdrift war vorbestehend (nicht durch das Upgrade verursacht).

**Freigegebenes Testdelta (Owner, Bezugs-HEAD `276a1c1`):** eine Zeile `CONFIG_CJSON_NESTING_LIMIT=4` in `test/esp_idf_nvs_adapter_host/sdkconfig.defaults` (Commit `5614aed7010ce8cf29db27f524677ffb09ee4eac`). Rein testseitig; Produktkonfiguration, Komponenten, Lockfile und Akzeptanzkriterien unverändert.

**Lauf des eingecheckten Tests** (Quellstand `5614aed7010ce8cf29db27f524677ffb09ee4eac`, Arbeitsbaum sauber; Build in eigenem Build-Verzeichnis mit eigenem `sdkconfig`-Pfad, **ohne** Zusatzdefaults und ohne den in der Arbeitskopie vorhandenen älteren, ignorierten Test-`sdkconfig`; Linux-Target, GCC 14.2.0 (Debian) als Host-Compiler):

| ESP-IDF | Checkout-Commit | wirksame Konfiguration (generierte `sdkconfig`) | Build | Lauf |
|---|---|---|---|---|
| `v6.1` | `fff9895c82d744c7237be8847347bdd1b07c6643` | `IDF_TARGET="linux"`, `IDF_INIT_VERSION="6.1.0"`, `ESP_MAIN_TASK_STACK_SIZE=32768`, `NVS_BDL_STACK=y`, `CJSON_NESTING_LIMIT=4` | Exitcode 0 | Exitcode 0, `ISSUE90_HOST_ADAPTER_GATE=PASS` |
| `v6.1.1` | `051e4c4eb20346e043cdd47bc388fde75ff8af63` | wie oben mit `IDF_INIT_VERSION="6.1.1"` | Exitcode 0 | Exitcode 0, `ISSUE90_HOST_ADAPTER_GATE=PASS` |

Beide Läufe melden: GC-/Erase-Charakterisierung `PASS` und `gc_erase_cut=PASS`, `power_cut_harness=PASS`, `power_cut_evidence=PASS`, 5 negative Selbsttests `PASS`, Produktbrücke `PASS:3 FAIL:0 BLOCKED:0 NOT_RUN:0`, `DEFINED_BACKEND_MATRIX_COMPLETE=true`.

**Bestehende Nachweisgrenzen (unverändert):** `evidence_scope=ESP_IDF_BDL_HOST` (RAM-Disk-Blockgerät auf dem Linux-Target, **nicht** der reale NVS-Flash des ESP32); `product_recovery_gate=NOT_RUN`; `callback_12=FAIL_CALLBACK_12_NOT_FOUND` mit `CALLBACK_12_REAL_NVS_PRODUCT_GATE=NOT_RUN_PENDING_SLICE7`
(bekannte Einschränkung des #90-Pfads, nicht Upgrade-bedingt). Die vollständige externe NVS-Qualifikation (reale NVS-/Power-Cut-Evidenz am Gerät) bleibt unverändert offen.

**Das frühere Machbarkeitsexperiment** (Zusatzdefaults ausserhalb des Repos, bevor das Delta freigegeben war) bleibt als solches gekennzeichnet; es lieferte dasselbe Ergebnis und ist durch den obigen Lauf des eingecheckten Tests ersetzt.

**Auswirkung des NVS-Upstream-Deltas:** `nvs_flash`-Änderungen in `v6.1.1` nach Dateiliste/Titel: `nvs_api.cpp` (Handles bei Partition-Deinit freigeben/löschen), `nvs_flash.h`, verschlüsselte Partition (XTS-Kontexte nullen). Kein Seiten-/Item-Format-Eintrag erkennbar; NVS-Verschlüsselung ist laut `THIRD_PARTY_COMPONENTS.md` nicht als aktiviert geführt, die XTS-Änderung betrifft das Projekt daher voraussichtlich nicht.

### 5.2 `esp_idf_nvs_adapter_consumer` – begrenzte Abweichung von U4b (FOLLOW-UP)

Vom Owner akzeptiert: vorbestehender Linux-Compile-/Dependency-Befund (identisch unter `v6.1` und `v6.1.1`; `esp-idf-lib/i2cdev 2.1.2` ist für das Linux-Target nicht auflösbar). **Kein PASS** und **kein Ersatz** durch den Produktbuild (die Produktbuilds in §3 prüfen den Komponentengraph für `esp32`, nicht diesen Linux-Consumer-Test).
Keine Reparatur im Upgrade-PR. **FOLLOW-UP:** Behandlung im bestehenden owning NVS-Testpfad (#90, `test/esp_idf_nvs_adapter_consumer`), eigener Scope. Die vollständige externe NVS-Qualifikation bleibt unverändert offen.

Das reale NVS-Laufzeitverhalten am Gerät unter `v6.1.1` ist damit nicht belegt (digital nur BDL-Host-Ebene, siehe 5.1); ein vollständiger NVS-Gerätenachweis bleibt Teil der externen Qualifikation.

## 6. Builder-Self-Check

`bash scripts/run_pre_ready_gates.sh self-check` auf dem Implementierungs-Head `e0ce6f904bc08d234c212d5e4ceb15b9a2e88cb7` (`PRE_READY_EXPECTED_HEAD` gesetzt, ESP-IDF-Umgebung `v6.1.1`, `esp-clang` `esp-21.1.3_20260408`):
`BOARD_PROFILE_SINGLE_SOURCE=PASS`, `CLANG_FORMAT=PASS`, `CLANG_TIDY=NOT_REQUIRED`, `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS`. Ein erster Lauf meldete `FAILED` wegen Formatierung des neuen Hosttests; nach `clang-format` korrigiert, der Hosttest danach erneut unter `v6.1.1` gebaut
und ausgeführt (`PBKDF2_COMPATIBILITY=PASS`). Wiederholung nach dem freigegebenen NVS-Testdelta auf `8d0970cef5051187a926d05732172a00c3234f76`: dieselben Ergebnisse (`CLANG_FORMAT=PASS`, `BUILDER_STATIC_ANALYSIS_SELF_CHECK=PASS`); danach änderte sich nur dieser Evidence-Text. Der Self-Check ersetzt weder den unabhängigen Review noch den Pre-Ready-Lauf.

## 7. Nicht ausgeführt / offen

- Owner-autorisierter Pre-Ready-Lauf (`scripts/run_pre_ready_and_publish.sh`) und GitHub-CI: `NOT_RUN` (CI-Pflicht nach `Ready for review`, siehe Plan §7).
- Hardware-Smoke beider Profile (Vertrag, Bugfix-Upgrade Punkt 5), externe Beobachtung der Anmeldung (F-U3), Beurteilung der Wi-Fi-/Bootloader-Änderungen und der Bootloader-Kompatibilität beim App-only-Flash (F-U1, F-U2): ausschliesslich durch eine qualifizierte erwachsene Fachperson; `NOT_RUN`.
- Governance-Abweichung D-1 (`espressif/mdns ^1.2`) und das Konsolidierungsdelta G-1/G-3 bleiben separate Folgethemen.
- Keine Aussage zu Heap, Stack-Reserve am Gerät, Jitter oder Laufzeitverhalten.
