# #177 – Projektlizenz und Distribution: Entscheidungsgrundlage (Plan, Revision 3)

Status: **zur Ownerprüfung vorgelegt, nicht entschieden.** Basis `main`
`8f29a8bcd8e4d019d7468823e19456f7f7ce5923`. Dieses Dokument wählt keine
Lizenz und lizenziert nichts. LICENSE, README, Notices,
`docs/LICENSE_STATUS.md`, die Register, Produktcode, Buildkonfiguration und
Abhängigkeiten bleiben unverändert. `PROJECT_LICENSE_UNDECIDED` gilt weiter,
bis der Owner ausdrücklich entscheidet.

Die Auswertung ist eine technische Governance-Analyse und keine
Rechtsberatung. Echte Rechts- und Kompatibilitätsunsicherheiten sind in §11
mit `U-n` markiert (§11) und nicht ausgelegt.

**Revision 2 (nichtkommerzielle Community-Nutzung und Branding)** ersetzt die
MPL-Empfehlung aus Revision 1. **Revision 3 (Fix Verification)** korrigiert die
Vergleichsmatrix §5, schliesst L-5 begrenzt (§6.4), dokumentiert die
Ownerbestätigung (§7), reduziert die Ownerfragen (§12) und begrenzt die
Evidenzaussagen zum Drittbestand (§3).

Priorität: #32 bleibt der kritische Pfad. #177 ist ein eigenständiges
Veröffentlichungsgate und kein Vorgänger von C1.

## 1. Auftrag und Grenzen

- Ausgangspunkt sind [#177](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/177),
  [LICENSE_STATUS](../LICENSE_STATUS.md),
  [THIRD_PARTY_COMPONENTS](../THIRD_PARTY_COMPONENTS.md) und
  [THIRD_PARTY_SOURCE_AND_LICENSE_REVIEW](../audits/THIRD_PARTY_SOURCE_AND_LICENSE_REVIEW.md).
  Die dortige Bewertung wird übernommen. Abgeglichen werden nur fehlende oder
  seither geänderte produktive Bestandteile (§3).
- Kandidaten mit `AUDIT_ONLY`, `NOT_SELECTED`, `SPIKE_REQUIRED` ohne
  Produktnutzung und historische Spike-Kandidaten werden nicht erneut
  untersucht. Sie werden erst bei einer späteren Auswahl wieder relevant
  (Lizenzgate je Komponenten-PR, Review-Register Abschnitt „Noch
  erforderliche Prüfung“).
- Keine Sonderlizenz und keine Zusatzklausel.
- Kein Build, keine Buildkampagne. Fehlende Evidenz wird als Lücke benannt
  (§3.6).

## 2. Primärquellen

Verwendet werden die Quellen aus #177. Die zitierten Stellen wurden am
2026-12-08 abgerufen und geprüft:

| Kürzel | Quelle | Geprüfte Stellen |
|---|---|---|
| Q-MPL | [MPL-2.0](https://www.mozilla.org/MPL/2.0/), [MPL-FAQ](https://www.mozilla.org/MPL/2.0/FAQ/) | §1.5, §1.10, §1.12, §2.1, §2.3, §3.1 bis §3.4, §10.2, Exhibit A/B; FAQ Q1, Q12, Q14, Q22 |
| Q-APL | [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0) | §3, §4, §6 |
| Q-GPL | [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html), [GPL-FAQ](https://www.gnu.org/licenses/gpl-faq.html), [GNU-Lizenzliste](https://www.gnu.org/licenses/license-list.html) | §1 (System Libraries, Corresponding Source), §6 (User Product, Installation Information), §11, §14; Lizenzliste: Apache-2.0 und MPL-2.0 |
| Q-MIT | [MIT](https://opensource.org/license/mit) | Bedingungen, kein ausdrücklicher Patentgrant |
| Q-OSD | [Open Source Definition](https://opensource.org/osd) | Kriterien 1, 3, 5, 6 |
| Q-CC | [CC-FAQ](https://creativecommons.org/faq/), [BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode) | Empfehlung gegen CC für Software (nur teilweise wörtlich lesbar, U-6); §1(11) NonCommercial, §2(b)(2), §3(b) |
| Q-OHL | [CERN-OHL v2](https://ohwr.org/licences/) | Varianten P, W, S |
| Q-PFN | [PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0), [Übersicht](https://polyformproject.org/licenses) | Copyright, Distribution, Changes and New Works, Noncommercial Purposes, Personal Uses, Noncommercial Organizations, Patent Defense, Violations. Übersicht erreichbar: „general noncommercial license for software“, Use, Change und Distribute „Yes“, Limitation „Non-Commercial“ |
| Q-SPDX | [SPDX PolyForm-Noncommercial-1.0.0](https://spdx.org/licenses/PolyForm-Noncommercial-1.0.0.html) | Kennung bestätigt |
| Q-AFPL | [SPDX Aladdin](https://spdx.org/licenses/Aladdin.html) | §0, §1, §2(a) bis (c) |
| Q-ETH | [ETH Non-Commercial Software Licensing](https://transfer.ethz.ch/researchers/noncommercial.html) | Seite gelesen, Lizenzvolltext nicht |
| Q-ASL | [Academic Software License (GAP)](https://github.com/libAtoms/GAP/blob/master/LICENSE.md) | Präambel, §2, §3, §13(a) |
| Q-MOZ | [Mozilla Distribution Policy](https://www.mozilla.org/en-US/foundation/trademarks/distribution-policy/) | Unaltered Software Distribution, Modified Versions; Markenleitlinien nicht gelesen |
| Q-DCO | [Developer Certificate of Origin 1.1](https://developercertificate.org/) | Punkte (a) bis (d) |
| Q-IGE | [IGE Marken-FAQ](https://www.ige.ch/en/protecting-your-ip/trade-marks/faqs) | Eintragung, Schutzdauer; zur Hälfte wörtlich gelesen |

## 3. Bestandsabgleich gegen Lockfile und Build-Evidenz

### 3.1 Evidenzbindung

- `dependencies.lock`: `manifest_hash`
  `fca57d3f1ae30b62c5c418387f1767d1ba2131a70f98dd334e8224646b0c398f`,
  ESP-IDF `6.1.0`, Ziel `esp32`. Zuletzt geändert in `8bb4482` (2026-10-08).
- Zwischen dem #226-HEAD `898e228` und `8f29a8b` gibt es keine Änderung an
  `dependencies.lock`, `idf_component.yml`, `sdkconfig.defaults*`,
  `CMakeLists.txt` oder `partitions/`. [Befundbericht §9.2](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#92-gezielter-ressourcenvergleich)
  belegt zudem eine bytegleiche effektive `sdkconfig` zwischen #226 und M3.
- **Builder-Evidenz, nicht unabhängig reproduziert:** Komponentenliste und
  Konfigurationsflags stammen aus den lokalen, unversionierten Artefakten des
  #226-Release-Builds (`898e228`):
  `build/esp32_release/project_description.json` (99 Buildkomponenten) und
  `build/esp32_release/sdkconfig` (SHA-256 `966960dd…`, wie in
  [Befundbericht §8.4](../audits/ISSUE35_SCHNITT2_BEFUNDBERICHT.md#84-w5-digital-p6-read-only)).
  Der Pre-Ready-Lauf von #227 hat beide Profile auf `6b8f24a` gebaut. Seine
  Komponentenliste wurde nicht gesondert ausgewertet (Lücke L-1).

### 3.2 Produktive Component-Manager-Abhängigkeiten

Spalte „Register“: Stand in THIRD_PARTY_COMPONENTS / Review-Register.

| Komponente (Lock) | Bezug | Lizenz (Paketdatei) | Register | Befund |
|---|---|---|---|---|
| `esp-idf-lib/ds3231` 1.1.7 | direkt, `device_platform_esp_idf` | MIT | erfasst | unverändert |
| `esp-idf-lib/i2cdev` 2.1.2 | direkt, `device_platform_esp_idf` | MIT | erfasst | unverändert |
| `esp-idf-lib/esp_idf_lib_helpers` 1.4.0 | transitiv | ISC | erfasst | unverändert |
| `espressif/onewire_bus` 1.1.2 | direkt, `device_platform_esp_idf` | Apache-2.0 | Komponentenregister erfasst; Review-Register noch 1.1.1 `SPIKE_REQUIRED` | **R-1** Review-Zeile veraltet |
| `espressif/ds18b20` 0.4.0 | direkt, `device_platform_esp_idf`; `sensor_hub` aus | Apache-2.0 | Komponentenregister erfasst; Review-Register `SPIKE_REQUIRED` | **R-1** |
| `espressif/esp_lcd_ili9341` **2.1.0** | direkt, `device_platform_esp_idf` | Apache-2.0 | 2.0.2 `SPIKE_REQUIRED` | **R-2** produktiv, Version geändert |
| `espressif/esp_lcd_touch` 1.2.1 | direkt, `device_platform_esp_idf` | Apache-2.0 | `SPIKE_REQUIRED` | **R-2** produktiv |
| `atanisoft/esp_lcd_touch_xpt2046` 1.0.6 | direkt, `device_platform_esp_idf` | MIT (Copyright 2022 Mike Dunston) | `SPIKE_REQUIRED` | **R-2** produktiv |
| `espressif/mdns` 1.13.1 | direkt, `device_platform_esp_idf` (`esp_idf_network_lifecycle.cpp`) | Apache-2.0 | **fehlt** | **R-3** fehlende produktive Dependency |
| `espressif/cmake_utilities` 0.5.3 | transitiv über `esp_lcd_ili9341` | Apache-2.0 | **fehlt** | **R-4** Buildhilfe (CMake/Skripte); Beitrag zum Binary nicht nachgewiesen (L-2) |
| `espressif/cjson` 1.7.19~2 | direkt, `fermentation_app` (privat) | MIT | erfasst | unverändert |
| `espressif/esp_lvgl_port` 2.9.0 | direkt, `main` | Apache-2.0 | erfasst | unverändert |
| `lvgl/lvgl` 9.6.0~1 | transitiv über `esp_lvgl_port` | MIT | erfasst | interne Bestandteile siehe §3.3 |

Ergebnis, begrenzt: Geprüft wurden die **Lizenzdateien der 13
Component-Manager-Pakete**. Sie nennen MIT, ISC oder Apache-2.0 und enthalten
keine Apache-`NOTICE`-Datei. Das ist **keine** Aussage über den gesamten aktiven
Drittbestand und **keine** finale Kompatibilitätsaussage. Nicht erfasst sind
die Lizenzen auf Dateiebene innerhalb dieser Pakete, ESP-IDF selbst, die
Toolchain-/Runtime-Bestandteile, der mitverteilte Bootloader und konkrete
Fremdassets (§3.3).

### 3.3 Eingebettete Fremdbestandteile im Firmwarebinary

| Bestandteil | Aktiviert durch | Lizenz | Befund |
|---|---|---|---|
| LVGL-Font Montserrat 12/14 | `CONFIG_LV_FONT_MONTSERRAT_12/14=y` | SIL OFL 1.1 (LVGL `font_license/Montserrat/OFL.txt`) | **R-5** nicht im Register. OFL Bedingung 2: Copyright-Hinweis und Lizenz bei jeder Kopie, als Textdatei oder für Nutzer leicht einsehbar |
| FontAwesome-5-Glyphen in denselben Fonts | Fontgenerierung laut Kopf von `lv_font_montserrat_14.c` (`FontAwesome5-Solid+Brands+Regular.woff`) | Font-Dateien: SIL OFL 1.1, Reserved Font Name „Font Awesome“ (LVGL `font_license/FontAwesome5/LICENSE.txt`) | **R-5**; Einordnung als Font oder Icon siehe U-5 |
| LVGL `qrcodegen` (Nayuki) | `CONFIG_LV_USE_QRCODE=y` | MIT | erfasst |
| LVGL TLSF-Allocator | `CONFIG_LV_USE_BUILTIN_MALLOC=y` | BSD-3-Clause (LVGL `COPYRIGHTS.md`) | **R-5** nicht im Register |
| LVGL printf | `CONFIG_LV_USE_BUILTIN_SPRINTF=y` | MIT (LVGL `COPYRIGHTS.md`) | **R-5** nicht im Register |
| ESP-IDF v6.1 (`fff9895`) | Buildgraph | Apache-2.0; Drittanteile laut `docs/en/COPYRIGHT.rst`, u. a. Newlib (BSD), FreeRTOS (MIT), lwIP (BSD), wpa_supplicant (BSD), net80211 (BSD), Mbed TLS (Apache-2.0), TLSF (BSD-3), Fast PBKDF2 (CC0), http_parser (MIT-artig) | **R-6** Review-Register nennt noch v6.0.2; Abgleich je gebauter Komponente fehlt (L-3) |
| Vorkompilierte `esp_wifi`, `esp_phy`, `esp_coex` | Buildgraph (WLAN) | `LICENSE` je `lib/`: Apache-2.0; nur Binärform | relevant nur für GPL-3.0 (U-1) |

Nicht aktiviert und daher nicht Teil des Artefakts: FreeType, TinyTTF,
libpng, libjpeg-turbo, LZ4, ThorVG, LodePNG, TJpgDec, GIF, BMP,
`sensor_hub`.

**Distributionsumfang (Builder-Evidenz):** Ein Release-Image besteht aus
`bootloader/bootloader.bin`, Partitionstabelle und App-Image
(`esp32_fermentationsschrank.bin`). Der Bootloader wird aus ESP-IDF-Komponenten
(`bootloader`, `bootloader_support`, `esp_bootloader_format`) gebaut und ist damit
Teil der mitverteilten Binaries. Toolchain-Runtime (`esp_libc`, `cxx`) ist im
Distributionsumfang, ihre Hinweise sind nicht abgebildet (L-3).

**Fonts, konkret (aus den LVGL-Lizenzdateien):**

- Montserrat: „Copyright 2011 The Montserrat Project Authors“, SIL OFL 1.1.
  In der Lizenzdatei ist kein Reserved Font Name nach dem Copyright-Vermerk
  deklariert, nur die Definition und die Klausel dazu.
- FontAwesome 5: „Copyright (c) 2022 Fonticons, Inc.“ mit Reserved Font Name
  „Font Awesome“, SIL OFL 1.1.
- OFL §2: Bei Bündelung mit Software muss jede Kopie den Copyright-Vermerk und
  die Lizenz enthalten (Textdatei, lesbarer Header oder Metadaten). Die OFL gilt
  für die **Font Software**, nicht für die gesamte Firmware. Das ist hier nur
  als Annahme angesetzt (U-5).
- Ob die in LVGL-Bitmaps umgewandelten Zeichensätze „Modified Versions“ sind und
  damit den Reserved-Font-Name-Regeln (OFL §3) unterliegen, ist offen (U-5).

### 3.4 Projektverfasste Inhalte

| Inhaltsart | Ort | Besonderheit |
|---|---|---|
| Firmware-Code | `main/`, `lib/device_platform*`, `lib/fermentation_app`, `include/`, `src/` | eigene Arbeit; teils KI-assistiert erstellt (U-3) |
| Web-Oberfläche | `lib/fermentation_app/src/web_application_asset.hpp` (eingebettetes JS) | eigener Code, kein Fremdasset |
| Tests, Skripte, Buildkonfiguration | `test/`, `scripts/`, `config/`, CMake, `sdkconfig.defaults*` | eigene Arbeit |
| Dokumentation | `docs/`, `README.md`, `AGENTS.md`, Evidence-Logs, eigene Screenshots | eigene Arbeit; zitierte Fremdtexte bleiben fremd |
| Branding | `assets/branding/manuengineer/*.svg`; daraus generiert `main/generated/manuengineer_logo_168x24.*` | **im Firmwarebinary enthalten**; Regelung siehe §8 |
| Hardwareunterlagen | derzeit keine eigenen Platinen-/CAD-Dateien | erst bei Erstpublikation relevant |

### 3.5 Fremde Inhalte im Quellrepository

| Pfad | Inhalt | Folge |
|---|---|---|
| `references/` (13 Dateien) | Hersteller- und Lieferantendatenblätter, LCDWiki-Archiv, Altium-Bibliothek | nicht von der Projektlizenz erfasst; braucht eine ausdrückliche Pfadausnahme. Ob die Weitergabe im öffentlichen Repository erlaubt ist, wird hier nicht geprüft (§9.3, D-5) |
| `spikes/issue89_wlan_onboarding/*/main/app_main.c` | Kopf `SPDX-License-Identifier: CC0-1.0` | Herkunft des Kopfs ist vor einer Lizenzierung zu klären; vermutlich aus ESP-IDF-Beispielen übernommen (L-4) |
| `docs/audits/*.patch` | Projekt-Probe-Patches | eigene Arbeit |
| `managed_components/`, `build/` | nicht versioniert | keine Quellverteilung über Git |

### 3.6 Lücken (benannt, nicht geschlossen)

- **L-1:** Komponentenliste für den **tatsächlichen Distributionsumfang**
  (Bootloader, Partitionstabelle, App-Image, ggf. Gerät) aus dem Build des
  finalen HEAD erneut ziehen, bevorzugt aus `project_description.json` des
  Pre-Ready-Laufs. Die vorhandene Liste ist Builder-Evidenz.
- **L-2:** Ob `cmake_utilities` Code ins Binary bringt, per Map-Abgleich
  klären.
- **L-3:** ESP-IDF-Drittanteile, Toolchain-/Runtime-Bestandteile und
  vorkompilierte Bibliotheken auf die tatsächlich gebauten Komponenten abbilden
  und je Distributionsform (Quelle, Binary, Gerät) in Notices übersetzen.
- **L-4:** Herkunft der CC0-Köpfe in `spikes/` klären.

Keine dieser Lücken blockiert die **strategische** Wahl des Modells auf dem
vorläufigen Bestand. Das R1-Lizenzgate wird dagegen erst bewertet, wenn die für
das gewählte Modell und das konkrete Artefakt relevanten Lücken geklärt sind
(§10, §14). Keine neue Buildkampagne, keine vollständige neue Inventur.

### 3.7 Befunde für die Register (Korrektur erst nach Entscheid)

R-1 bis R-6 werden in diesem PR nicht korrigiert. Die Register sind die
Grundlage der Notices, und der Auftrag schliesst Notice-Änderungen vor dem
Ownerentscheid aus. Die Korrektur ist Schritt 3 in §14.

## 4. Bewertungsrahmen

Die Kriterien entsprechen #177 §2. Mit den Ownerzielen aus §6.1 entscheidet
nicht mehr allein die Quelloffenlegung, sondern der Zielkonflikt zwischen
kommerzieller Kontrolle (Z-3) und durchsetzbarem Quellzugang (Z-2).
§5 vergleicht die Standardmodelle aus #177. PolyForm NC folgt in §6.

## 5. Modellvergleich für die Software

| Kriterium | Rechte vorbehalten | MIT | Apache-2.0 | MPL-2.0 | GPL-3.0 |
|---|---|---|---|---|---|
| Kommerzielle Nutzung durch Dritte | nein | ja | ja | ja | ja |
| Private Nutzung und Änderung ohne Veröffentlichung | nein (ausser gesetzliche Rechte) | ja | ja | ja; Pflichten erst bei Weitergabe | ja; Pflichten erst beim Conveying |
| Unveränderte Weitergabe | nicht erlaubt | Copyright- und Lizenzhinweis | Lizenzkopie, Hinweise erhalten | Quellform unter MPL weitergeben (Q-MPL §3.1); Hinweise nicht entfernen (§3.4) | Corresponding Source (Q-GPL §6) |
| Veränderte Weitergabe | nicht erlaubt | wie oben | zusätzlich Änderungsvermerke (Q-APL §4) | „Modifications“ (Q-MPL §1.10) sind Änderungen an MPL-Dateien **und neue Dateien, die MPL-Code enthalten**; sie bleiben in Quellform unter MPL (§3.1). Keine beliebige Relizenzierung | ganzes abgeleitetes Werk GPL-3.0 |
| Copyleft-Reichweite | – | keine | keine | je Datei (Q-MPL FAQ Q1, Q12) | ganzes Werk |
| Kombination und grössere Werke | – | frei | frei | Larger Work unter Bedingungen nach Wahl des Verteilers (Q-MPL §3.3) | nur mit GPL-kompatiblen Teilen; Apache-2.0 ist mit GPLv3 kompatibel (Q-GPL Lizenzliste) |
| Patentregelung | – | kein ausdrücklicher Grant (Q-MIT) | Grant mit Erlöschen bei Patentklage (Q-APL §3) | Grant der Contributor (Q-MPL §2.1) | Grant der Contributor (Q-GPL §11) |
| Marken und Logo | vorbehalten | nicht geregelt | ausdrücklich nicht gewährt (Q-APL §6) | ausdrücklich nicht gewährt (Q-MPL §2.3) | nicht gesondert geprüft |
| Binärdistribution | – | Hinweise beilegen | Lizenz und Hinweise beilegen | zusätzlich passende Quellfassung zu angemessenen Bedingungen verfügbar machen und Empfänger darauf hinweisen; der Binary darf unter anderen Bedingungen stehen, solange sie die Rechte an der Quellform nicht beschränken (Q-MPL §3.2) | zusätzlich Corresponding Source (Q-GPL §6) |
| Gerät mit installierter Firmware | – | Hinweise beilegen | Hinweise beilegen | Quellbezug und Hinweis wie bei Binärdistribution | Installation Information **nur**, wenn das Gerät ein User Product ist (Verbrauchergut oder für Wohnräume) und Besitz und Nutzungsrecht übertragen werden; Ausnahme, wenn niemand Änderungen am Gerät installieren kann (Q-GPL §6), siehe U-2 |
| Kompatibilität mit Drittbestand (§3) | keine Aussage nötig | Drittrechte und ihre Bedingungen bleiben bestehen; keine pauschale Freigabe | wie MIT | in den geprüften Paketlizenzen keine Copyleft-Bedingung; finale Aussage offen (§3.6) | geprüfte Paketlizenzen permissiv; Binär-Blobs siehe U-1; finale Aussage offen |
| Externe Beiträge und Relizenzierung | Beiträge nur mit ausdrücklicher Rechteeinräumung | Beiträge Dritter bleiben unter ihrer Lizenz. Relizenzierung nur der selbst verfassten Teile; alleinige Rechteinhaberschaft ist nicht unterstellt; bereits gewährte Rechte bleiben | wie MIT | Beitragsdateien bleiben MPL; spätere MPL-Versionen nach Wahl des Verteilers (Q-MPL §10.2) | Relizenzierung nur mit Zustimmung aller Urheber; `-only` oder `-or-later` (Q-GPL §14) |
| Pflegeaufwand | gering | gering | gering bis mittel | mittel: Hinweis je Datei oder je Verzeichnis (Q-MPL Exhibit A) und Quellbezug bei Binärweitergabe | hoch: Corresponding Source und Installation Information je Release und Gerät |

„Geteiltes Modell“ ist kein eigener Kandidat. Es kombiniert eine der
Spalten mit den Regeln aus §8 und §9.

## 6. Neue Ownerziele und PolyForm Noncommercial 1.0.0 (Delta Revision 2)

### 6.1 Ownerziele

| ID | Ziel |
|---|---|
| Z-1 | Kostenlose private und Hobbynutzung, eigene Änderungen und freiwillige Beiträge |
| Z-2 | Nichtkommerzielle Weitergabe geänderter Fassungen **mit Quellzugang für Empfänger** (zu prüfen); private Änderungen müssen nicht veröffentlicht werden |
| Z-3 | Kommerzielle Nutzung des eigenen Projektcodes und Vertrieb damit ausgestatteter Produkte nur nach separater Zustimmung; kein Lizenzserver, keine Editionen |
| Z-4 | Drittanbieterrechte bleiben unverändert |
| Z-5 | Branding getrennt (siehe §8) |
| Z-6 | Niederschwelliger Beitragspfad, Inbound-Rechte ohne unterstellte kommerzielle Relizenzierung (siehe §9.1) |

Folge: Die Annahmen 1 („kommerzielle Nutzung erlaubt“) und 2 („Verbesserungen
bleiben offen“) der Revision 1 entfallen. Die dortige MPL-Empfehlung gilt
**nicht mehr**. §5 bleibt als Vergleichsbasis stehen. Die Befunde aus §3
bleiben unverändert.

### 6.2 PolyForm Noncommercial 1.0.0, unverändert (Q-PFN, am 2026-12-09 gelesen)

| Kriterium | Befund |
|---|---|
| Nutzungsrecht | Alle urheberrechtlich relevanten Handlungen „for any permitted purpose“; Änderungen und neue Werke für jeden erlaubten Zweck („Changes and New Works License“) |
| Erlaubter Zweck | „Any noncommercial purpose is a permitted purpose.“ „Commercial“ ist im Text nicht definiert (U-9) |
| Persönliche Nutzung | Hobbyprojekte, Privatvergnügen, persönliches Studium, Amateuraktivitäten; Forschung und Tests „without any anticipated commercial application“ |
| Organisationen | Wohltätige, Bildungs-, öffentliche Forschungs-, Sicherheits-/Gesundheits-, Umweltorganisationen und staatliche Stellen sind erlaubt, „regardless of the source of funding“. Das ist mehr als reine Hobbynutzung (F-13) |
| Weitergabe | Zusätzliche Weitergabelizenz; Empfänger müssen die Lizenz oder ihre URL und alle „Required Notice“-Zeilen erhalten |
| **Quellzugang** | **Keine Pflicht**, weder zur Quelle noch zur Veröffentlichung von Änderungen (Z-2 nicht erfüllt) |
| Patente | Grant für Patentansprüche des Lizenzgebers; endet bei Patentklage („Patent Defense“) |
| Marken | Der Text erwähnt Marken nicht. „No Other Rights“ schliesst Unterlizenzierung und Übertragung aus. Eine ausdrückliche Markenklausel fehlt, Branding braucht eine eigene Regelung (§8) |
| Verstösse | Heilung innerhalb von 32 Tagen nach erster Mitteilung, wenn vollständig konform und Fehler korrigiert |
| Kommerzielle Nutzung | Ausserhalb des erlaubten Zwecks. Der Text nennt kein Verfahren für Zustimmung. Eine separate Zustimmung kann der Owner nur für die von ihm selbst verfassten Teile erteilen (§9.1) |
| Einordnung | Eine Lizenz mit Beschränkung auf nichtkommerzielle Nutzung ist **keine Open-Source-Lizenz** (OSD Kriterien 5 und 6; eine ausdrückliche OSI-Aussage zu NC fand sich nicht, die Schlussfolgerung folgt aus den Kriterien). Die PolyForm-Seiten selbst machen keine OSI-Aussage. Korrekte Bezeichnung: **source-available** bzw. „kostenlos für nichtkommerzielle Nutzung“ |
| Drittbestand | Die Lizenz ändert keine Rechte an Drittkomponenten; deren Bedingungen gelten unverändert (§3, finale Aussage offen). Hinweise der Drittlizenzen müssen beiliegen (§9.2) |

### 6.3 Zielabgleich (Standardmodelle)

| Modell | Z-1 | Z-2 Quellzugang | Z-3 kommerziell nur mit Zustimmung | Anmerkung |
|---|---|---|---|---|
| PolyForm-NC-1.0.0, unverändert | ja | **nein** | **ja** | nicht Open Source; Organisationsnutzung weit gefasst |
| MPL-2.0 | ja | ja, je Datei, auch bei kommerzieller Nutzung | **nein** | kommerzielle Nutzung frei; Z-3 nur über Branding und Marke |
| GPL-3.0 | ja | ja, ganzes Werk | **nein** | kommerzielle Nutzung mit Quellen frei; Installation Information nur unter den Voraussetzungen von §6 (U-2) |
| Apache-2.0 / MIT | ja | nein | nein | verfehlt Z-2 und Z-3 |
| Rechte vorbehalten | nein | – | ja | verfehlt Z-1 |
| CC BY-NC-SA 4.0 für Code | formal ja | nur ShareAlike unter CC-Lizenz, keine softwaretypische Quellpflicht | ja | CC empfiehlt CC-Lizenzen nicht für Software (U-6); Patent- und Markenrechte nicht lizenziert (§2(b)(2)). Nicht empfohlen |

### 6.4 Gegenkandidaten mit Quellpflicht und Nichtkommerziell-Bezug (L-5, begrenzt)

Geprüft wurden nur die drei vom Reviewer benannten Kandidaten, jeweils am
Primärtext (Q-AFPL, Q-ETH, Q-ASL). Eine Marktübersicht ist nicht beabsichtigt.

| Kandidat | Z-1 (private Nutzung, Änderung) | Z-2 (Quellzugang) | Z-3 (kommerziell nur mit Zustimmung) | Befund |
|---|---|---|---|---|
| Aladdin Free Public License (SPDX `Aladdin`) | ja: „Functional use (running) of the Program is not restricted“ (§2(b)); Änderung erlaubt (§1(b)) | ja: jedes weitergegebene Werk als Ganzes unter derselben Lizenz, mit vollständiger maschinenlesbarer Quelle (§2(c)) | **teilweise**: Nutzung ist nicht beschränkt, also auch kommerzielle Nutzung. Beschränkt ist nur die entgeltliche Weitergabe durch kommerzielle Organisationen (§2(a)) | Textbezug auf „Aladdin Ghostscript“ (§0). Für ein anderes Programm wäre eine Textanpassung nötig, damit Sonderlösung. Schliesst den Verkauf von Geräten durch Dritte teilweise aus, nicht aber die kommerzielle Nutzung |
| ETH Non-Commercial No-Distribution Licence | **nein**: eigene Forschung und Lehre, Hobbynutzung nicht genannt | **nein**: Weitergabe ausgeschlossen; Quellpflicht nicht angesprochen | ja | Weitergabe nur über eine Anpassung durch ETH, also Sonderlösung. Volltext der Lizenz nicht gelesen, nur die ETH-Seite |
| Academic Software License (GAP-Repository, v1.0) | **nein**: nur akademische, nicht gewinnorientierte Nutzung an Bildungs-, gemeinnützigen oder staatlichen Einrichtungen (§13(a)) | ja: gegenseitige Lizenzierung (§2) und Quelle bei Weitergabe (§3) | ja: Kommerzielle Nutzung braucht eine kommerzielle Lizenz (§13(a)) | Hobbynutzung nicht abgedeckt. Standardstatus ausserhalb des GAP-Projekts nicht belegt. Eigene Aussage: nicht kompatibel mit Copyleft-Lizenzen |

**Ergebnis, begrenzt auf diese Auswahl:** Keiner der drei Kandidaten erfüllt
Z-1, Z-2 und Z-3 zugleich als unveränderte, projektneutrale Standardlizenz.
Das heisst nicht, dass Nichtkommerziell und Quellpflicht grundsätzlich nicht
kombinierbar wären: Die Academic Software License verbindet beides, deckt aber
die Hobbynutzung nicht ab, und die AFPL verbindet Quellpflicht mit einer
Weitergabebeschränkung, aber ohne Beschränkung der kommerziellen Nutzung.
PolyForm NC bleibt der plausible Default, wenn freiwillige Rückführung genügt.
Eine selbst formulierte Kombination wäre eine Sonderlizenz und ist
ausgeschlossen. L-5 ist damit in diesem Umfang geschlossen.

### 6.5 Zielkonflikt und Entscheidungsalternativen

Z-3 und ein durchsetzbarer Quellzugang (Z-2) lassen sich mit den geprüften
Standardlizenzen nicht gemeinsam und unverändert erreichen. Der Owner
entscheidet (Frage D-1, §12):

| Option | Inhalt | Verhältnis zu den Zielen |
|---|---|---|
| **A** | PolyForm-NC-1.0.0 unverändert. Quellweitergabe und Rückführung werden **erbeten und ausdrücklich erwünscht**, aber nicht verlangt. Kommerzielle Nutzung nur per Einzelzustimmung | Z-1 und Z-3 erfüllt, Z-2 freiwillig |
| **B** | Gewöhnliches Copyleft (MPL-2.0 oder GPL-3.0) ohne Nichtkommerziell-Bezug. Ein Owner mit allen nötigen Rechten kann zusätzlich eine kommerzielle Zweitlizenz anbieten. **Das verbietet die kommerzielle Nutzung unter der offenen Lizenz nicht**; Z-3 ist damit aufgegeben | Z-1 und Z-2 erfüllt, Z-3 nicht |
| **C** | Anpassung oder Neufassung einer Lizenz mit Nichtkommerziell-Bezug **und** Quellpflicht, etwa auf Basis von AFPL oder ASL, nur nach juristischer Prüfung. Eine Standardlizenz mit Zusatzklausel gilt nicht mehr als unveränderte Standardlizenz und darf nicht so bezeichnet werden | Z-1 bis Z-3 angestrebt, Rechtsrisiko und Pflegeaufwand hoch; nicht Teil dieses PR |

**Empfehlung: Option A**, weil Z-3 das Geschäftsmodell trägt und freiwillige
Rückführung laut Ownerbestätigung ausreicht. Der Preis: Dritte dürfen
nichtkommerziell geänderte Fassungen ohne Quellen weitergeben, und das Projekt
ist nicht Open Source. Soll Z-2 verbindlich sein, ist Option B der
Standardweg mit Verlust von Z-3.

## 7. Ownerbestätigte Zielrichtung (aktuelles Gespräch)

Aus dem Ownerauftrag vom 2026-12-09 übernommen und **nicht erneut abgefragt**:

| Punkt | Zielentscheid |
|---|---|
| F-1 (Kommerzielle Nutzung durch Dritte) | nein, nur nach separater Zustimmung |
| F-2 (Private Forks, interne Änderungen) | ohne Veröffentlichungspflicht erlaubt |
| F-8 (Beiträge) | freiwillige Beiträge, Issues, PRs und Rückführung ausdrücklich erwünscht |
| F-11 und Brandinggrundrichtung | Offizielle Hobbynutzung mit Branding erlaubt. Öffentlich verbreitete geänderte Versionen neutral gebrandet, sachliche Herkunftsnennung erlaubt. Eigenständige Verwertung der Logos ausgeschlossen |

Das ist **keine** Zustimmung zu den Einzelheiten von E-2 und E-3 (§8.2).
Drittanbieterrechte bleiben unverändert (Z-4).

## 8. Branding (Name, Logo, Assets)

### 8.1 Trennung

| Ebene | Regel |
|---|---|
| Urheberrecht an Logodateien und Brandingassets (`assets/branding/`, daraus Generiertes `main/generated/manuengineer_logo_168x24.*`) | nicht von der Projektlizenz erfasst, Rechte vorbehalten, mit eng gefasster ausdrücklicher Erlaubnis nach den Fällen in §8.2 |
| Name „ManuEngineer“ und Logo als Marke | keine Markenrechte durch die Softwarelizenz. PolyForm schweigt dazu (§6.2), MPL schliesst Marken ausdrücklich aus (Q-MPL §2.3) |
| Copyright- und Lizenzhinweise des Codes | **nicht** Teil des Brandingschutzes. Sie bleiben in jeder weitergegebenen Fassung erhalten, unabhängig davon, ob Name und Logo ersetzt werden |
| Schweizer Markeneintragung | eigenständige Option (F-16, nicht blockierend). Nach IGE-FAQ ist eine Marke nur mit Eintragung geschützt, Schutzdauer ab Anmeldung zehn Jahre, verlängerbar. Es ist weder eine Eintragung beantragt noch ein Schutz behauptet. Schutz ohne Eintragung ist nicht geprüft (U-4) |

### 8.2 Fälle

| Fall | Stand | Vorschlag |
|---|---|---|
| E-1 Persönliche Anzeige im unveränderten offiziellen Hobbygerät | **bestätigt** | erlaubt |
| E-4 Öffentlich weitergegebene geänderte Fassungen | **bestätigt** (neutral, Herkunftsnennung erlaubt) | neutrales Branding; sachliche Herkunftsnennung („basiert auf …“); alle Copyright- und Lizenzhinweise bleiben |
| E-5 Eigenständige Weitergabe oder Verwertung der Logos, Verwendung als eigene Produktmarke | **bestätigt** | nicht erlaubt |
| E-6 Kommerzielle Produkte | durch Z-3 abgedeckt | nur mit Zustimmung, inklusive Branding |
| **E-2 Private Modifikation** | **offen** | Logo darf auf dem eigenen Gerät bleiben, solange nichts weitergegeben wird. Bei Weitergabe gilt E-4 |
| **E-3 Weitergabe unveränderter offizieller Images** | **offen** | nichtkommerziell und unverändert erlaubt. Eine Gebühren- oder Aktualitätsauflage nach dem Mozilla-Vorbild wird nicht übernommen. Q-MOZ dient nur als Vergleich (unveränderte Weitergabe ohne Genehmigung, Genehmigungspflicht für Änderungen) |

### 8.3 Eignung des bestehenden Buildzeit-Brandingpfads (nur geprüft)

- Vorhanden: Vertragsebene `BrandingId` (`lib/device_platform/src/device_ui_contracts.hpp`),
  Generator `scripts/generate_branding_asset.py` mit Provenance-Datei.
- Fehlt: Buildzeit-Auswahl. `main/CMakeLists.txt` kompiliert das Logo fest ein,
  `main/fermentation_ui_lvgl_renderer.cpp` verwendet `manuengineer_logo_168x24`
  unmittelbar, und `main/Kconfig.projbuild` enthält keine Brandingoption.
- **Eignung: teilweise.** Ein neutrales Profil für E-4 gehört in ein späteres,
  separates und minimales Umsetzungsdelta. Die Lizenzwahl ist kein Auftrag zur
  Implementierung. In den Lizenzdateien sind `assets/branding/` und die
  generierten Logo-Dateien auszunehmen.

## 9. Beiträge, Rechte und weitere Inhaltsarten

### 9.1 Beiträge und Inbound-Rechte

- Beitragspfad (Issues, PRs) ist niederschwellig, keine Pflicht zur Einsendung privater Änderungen.
- Vor Annahme eines **fremden Codebeitrags** entscheidet der Owner den einfachen
  Rechtepunkt D-4: Der Beitrag ist für Owner und Community nichtkommerziell
  nutzbar, in der Projektlizenz weitergebbar. Eine kommerzielle Relizenzierung
  fremder Beiträge wird **nicht unterstellt**. Eine kommerzielle Zustimmung nach
  Z-3 erfasst daher nur Eigen-Code und Beiträge, deren Urheber ihr zugestimmt haben.
- **Keine vorsorgliche CLA-Infrastruktur.** Der DCO ist eine Bestätigung des
  Beitragenden, keine Rechteübertragung (Q-DCO (a) bis (d)), und verweist auf eine
  „open source license“. Seine Passung zu PolyForm NC ist offen (U-10). Er wird
  erst bei konkretem Bedarf geprüft.
- **Alleinige Rechteinhaberschaft wird nicht unterstellt.** Der Owner entscheidet
  über die von ihm selbst verfassten Teile. Drittkomponenten bleiben an ihre
  Lizenzen gebunden, Beiträge Dritter an die Bedingungen ihrer Einreichung, und
  die Urheberschaft KI-assistiert erstellter Teile ist ungeklärt (U-3).
- Bereits wirksam gewährte Rechte werden durch eine spätere Modellwahl nicht
  aufgehoben. Für den Eigen-Code ist bisher keine allgemeine Lizenz erteilt
  ([LICENSE_STATUS](../LICENSE_STATUS.md)).

### 9.2 Weitere Inhaltsarten

- **Dokumentation:** gleiche Regel wie der Code oder CC BY-NC-SA 4.0 (Q-CC §1(11),
  §3(b)); nur für Dokumentation, nicht als Standardempfehlung für Code. Code-Schnipsel
  folgen der Codelizenz. Vorschlag: CC BY-NC-SA 4.0 (U-6).
- **Eigene Hardwareunterlagen:** nicht lizenziert; Entscheid erst bei deren
  Erstpublikation (L-6). Kein Gate für die R1-Software.
- **Fremdinhalte** (Drittkomponenten): immer ausgenommen. `references/` siehe §9.3.
- **Device-Platform (#176):** Unter Option A dürfen Dritte die Plattform nicht
  kommerziell weiterverwenden. Eigene Wiederverwendung des selbst verfassten Codes
  ist möglich, nicht aber unbesehen für Fremdbeiträge und Drittkomponenten. Eine
  getrennte Lizenz der ausgelagerten Plattform bleibt späterer Entscheid.
- **Distribution:** Hinweise der Drittkomponenten (§3.2, §3.3) liegen bei Source,
  Binary und Gerät bei, soweit sie für den tatsächlichen Distributionsumfang
  gelten (§3.6). Bei Option A zusätzlich der PolyForm-Text oder dessen URL und
  „Required Notice“-Zeilen.

### 9.3 Fremdreferenzen in `references/` (eigenes Rechteproblem)

Die öffentliche Weitergabe der 13 Dateien (Hersteller- und Lieferantendatenblätter,
LCDWiki-Archiv, Altium-Bibliothek) ist ein **aktuelles Rechteproblem** und keine
Präferenzfrage. Ob eine Berechtigung zur Weitergabe besteht, ist nicht belegt
(U-8). Weder eine pauschale Freigabe noch eine Löschung oder Historienänderung
ist Teil dieses PR. Vorschlag: gesonderte Einzelprüfung je Datei in einem
eigenen Schritt (D-5); bis dahin Ausnahme von der Projektlizenz.

## 10. Empfehlung

**Option A:** Software unter **PolyForm-Noncommercial-1.0.0 unverändert**
(SPDX `PolyForm-Noncommercial-1.0.0`, Q-SPDX), als source-available und nicht als
Open Source bezeichnet. Quellweitergabe und Rückführung ausdrücklich erwünscht,
nicht verlangt. Kommerzielle Nutzung nur nach separater Zustimmung. Dokumentation
CC BY-NC-SA 4.0, Hardware offen bis Erstpublikation, Branding und Marke nach §8,
Beiträge nach §9.1.

Vorteile: erfüllt Z-1 und Z-3 mit einem Standardtext, ohne Sonderlizenz,
Lizenzserver oder Editionen; Patentgrant enthalten; die Lizenz schränkt die
Rechte an Drittkomponenten nicht ein, deren Bedingungen unverändert gelten.

Nachteile und Risiken:

- Z-2 nicht durchsetzbar.
- Nicht Open Source: Community und Ökosystem können zurückhaltender sein.
- „Commercial“ ist undefiniert (U-9); Kleinserien oder Selbstkostenweitergabe sind Grenzfälle.
- Organisationen (Bildung, Wohltätigkeit, Behörden) sind unabhängig von der Finanzierung erlaubt.
- DCO passt nicht wörtlich (U-10).
- Einzelzustimmungen sind Ownerpflege.

Wann die Empfehlung kippt: Ist durchsetzbarer Quellzugang unverzichtbar, ist
Option B der Standardweg mit Verlust von Z-3. Option C nur nach Rechtsprüfung.

Die strategische Entscheidung darf auf dem **vorläufigen Bestand** getroffen
werden. Das R1-Lizenzgate wird erst bewertet, wenn die für das gewählte Modell
und das konkrete Artefakt relevanten Rechte- und Kompatibilitätslücken (§3.6)
geklärt sind. Eine finale Kompatibilitätsaussage liegt **nicht** vor.

## 11. Rechts- und Kompatibilitätsunsicherheiten (nicht ausgelegt)

| ID | Punkt | Betrifft |
|---|---|---|
| U-1 | Ob die binären ESP-IDF-Bibliotheken `esp_wifi`, `esp_phy`, `esp_coex` „System Libraries“ nach GPLv3 §1 sind | nur GPL-3.0 (Option B) |
| U-2 | GPL-3.0 §6 Installation Information: Voraussetzungen sind User Product und Übertragung von Besitz und Nutzungsrecht; Querbezug zu Secure Boot und Flash-Verschlüsselung | nur GPL-3.0 |
| U-3 | Urheberschaft und Durchsetzbarkeit bei KI-assistiert erstellten Commits | alle Modelle |
| U-4 | Schutz eines unregistrierten Namens und Logos in der Schweiz; Wirkung einer Eintragung | Branding |
| U-5 | Fonts: OFL-Hinweise und Reserved Font Names (siehe §3.3); ob die in LVGL umgewandelten Bitmap-Fonts „Modified Versions“ im Sinn der OFL sind; Einordnung der FontAwesome-Glyphen und Sichtbarkeit der Hinweise im Gerät | Distribution |
| U-6 | Eignung von CC BY-NC-SA 4.0 für Dokumentation; CC-FAQ vom Reviewer bestätigt (keine softwaretypische Quellpflicht, Empfehlung gegen CC für Software), von mir nur teilweise wörtlich gelesen | Dokumentation |
| U-7 | Rechtsordnung des Owners und Durchsetzbarkeit | alle |
| U-8 | Berechtigung zur öffentlichen Weitergabe der Dateien in `references/` | Quellrepository |
| U-9 | Abgrenzung „commercial“ im PolyForm-Text; Grenzfälle | Option A |
| U-10 | Passung des DCO („open source license“) zu einer Source-available-Lizenz | Beiträge |
| U-11 | **Geschlossen:** SPDX-Kennung `PolyForm-Noncommercial-1.0.0` bestätigt (Q-SPDX). Die SPDX-Seite zeigt ein unbeschriftetes Feld, daraus folgt keine OSI-Aussage | – |

Evidenzlücken: **L-5 geschlossen** (§6.4, begrenzt auf drei Kandidaten).
**L-6** (Hardware-Lizenz) erst bei Erstpublikation. Die Mozilla-Seite enthält
weder „Community Edition“ noch Branding-Schalter noch Herkunftsnennung; das
wurde nicht übernommen.

## 12. Verbleibende Ownerfragen

Die Zielentscheide aus §7 und die davon abgeleiteten Punkte (Patentgrant,
Binary-Pflichten, getrennte Lizenzen nach Inhaltsart, Bezeichnung
„source-available“) werden nicht abgefragt. Entscheidungsrelevant sind:

| ID | Frage | Vorschlag |
|---|---|---|
| D-1 (F-3) | Modellentscheid: freiwillige Quellweitergabe (Option A) oder verpflichtende Quellbereitstellung (Option B, Option C nur nach Rechtsprüfung)? Unter Option A auch: weite Organisationsnutzung von PolyForm NC (F-13) akzeptiert? | Option A; Organisationsnutzung akzeptiert |
| D-2 (F-14) | Modalität der Sondergenehmigung für kommerzielle Nutzung: Einzelfall, schriftlich, Kontaktweg. Kein Lizenzserver | Einzelfall, schriftlich |
| D-3 (F-15) | Details E-2 (private Modifikation) und E-3 (unveränderte nichtkommerzielle Weitergabe offizieller Images) | wie §8.2 |
| D-4 (F-17) | Rechtepunkt vor Annahme eines fremden Codebeitrags: nichtkommerzielles Nutzungsrecht für Owner und Community sichern, keine kommerzielle Relizenzierung unterstellt, keine CLA-Infrastruktur, DCO nur bei Bedarf | wie §9.1 |
| D-5 (F-12) | Gesonderte Einzelprüfung der Weitergabeberechtigung für `references/` beauftragen? Keine Löschung, keine Historienänderung | ja, als eigener Schritt |
| optional (F-16) | Schweizer Markeneintragung als späterer, getrennter Entscheid | später |

## 13. Vorgeschlagener Entscheidungsblock (Entwurf, Option A)

Nur ein Entwurf. Gültig wird er erst durch ausdrückliche Übernahme.

```text
PROJECT_LICENSE_DECISION=<PROPOSED, nicht FINAL>
SOFTWARE_LICENSE=PolyForm-Noncommercial-1.0.0 (SPDX bestätigt); source-available, nicht Open Source
DOCUMENTATION_LICENSE=CC-BY-NC-SA-4.0 (U-6)
HARDWARE_DESIGN_LICENSE=keine eigenen Unterlagen; Entscheid bei Erstpublikation
BRANDING_POLICY=Logo und Brandingassets urheberrechtlich vorbehalten, Marken separat; Grundrichtung bestätigt (§7); E-2, E-3 offen (D-3)
COMMERCIAL_USE=NO (nur nach separater Zustimmung des Owners, Modalität D-2)
COPYLEFT_LEVEL=NONE
BINARY_DISTRIBUTION_REQUIREMENTS=Drittanbieter-Notices für den tatsächlichen Distributionsumfang, PolyForm-Text oder URL und Required Notices; Quellweitergabe erwünscht, nicht verlangt
EXTERNAL_CONTRIBUTIONS_POLICY=erwünscht; Rechtepunkt D-4 vor dem ersten fremden Codebeitrag; keine CLA-Infrastruktur
RELICENSING_POLICY=nur selbst verfasste Teile; keine kommerzielle Relizenzierung fremder Beiträge unterstellt
R1_RELEASE_LICENSE_GATE=OPEN (erst nach Klärung der für Modell und Artefakt relevanten Lücken, §3.6)
```

## 14. Umsetzung nach dem Ownerentscheid (nicht freigegeben)

Eigener Plan, nur nach ausdrücklicher Freigabe:

1. Top-Level-`LICENSE`, Pfadausnahmen (`references/` bis zur Einzelprüfung,
   `assets/branding/`, generierte Logo-Dateien, Drittkomponenten),
   README-Abschnitt mit Bezeichnung „source-available“, `docs/LICENSE_STATUS.md`.
2. Branding- und Markenregel als Dokument. Neutrales Branding als **separates,
   minimales Umsetzungsdelta**.
3. Register korrigieren (R-1 bis R-6); L-1 bis L-3 auf den tatsächlichen
   Distributionsumfang beziehen (§3.6).
4. Notice-Datei für Source, Binary und Gerät; konkrete Font-Hinweise (§3.3).
5. Beitragshinweis nach §9.1; DCO oder CLA nur bei konkretem Bedarf.
6. Danach `R1_RELEASE_LICENSE_GATE` bewerten.

Keine Produktfunktion, Safetylogik oder Architektur ändert sich durch #177.
