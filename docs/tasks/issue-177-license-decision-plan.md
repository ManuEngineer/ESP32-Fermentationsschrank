# #177 – Projektlizenz und Distribution: Entscheidungsgrundlage (Plan, Revision 2)

Status: **zur Ownerprüfung vorgelegt, nicht entschieden.** Basis `main`
`8f29a8bcd8e4d019d7468823e19456f7f7ce5923`. Dieses Dokument wählt keine
Lizenz und lizenziert nichts. LICENSE, README, Notices,
`docs/LICENSE_STATUS.md`, die Register, Produktcode, Buildkonfiguration und
Abhängigkeiten bleiben unverändert. `PROJECT_LICENSE_UNDECIDED` gilt weiter,
bis der Owner ausdrücklich entscheidet.

Die Auswertung ist eine technische Governance-Analyse und keine
Rechtsberatung. Echte Rechts- und Kompatibilitätsunsicherheiten sind in §11
mit `U-n` markiert (§11) und nicht ausgelegt.

**Revision 2 (Delta nichtkommerzielle Community-Nutzung und Branding):** Die
MPL-Empfehlung aus Revision 1 ist durch neue Ownerziele überholt und durch §6
bis §14 ersetzt. §1 bis §5 bleiben, soweit nicht in §6 genannt.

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
| Q-MPL | [MPL-2.0](https://www.mozilla.org/MPL/2.0/), [MPL-FAQ](https://www.mozilla.org/MPL/2.0/FAQ/) | §1.5, §1.12, §2.1, §2.3, §3.2, §3.3, §10.2, Exhibit A/B; FAQ Q1, Q12, Q14, Q22 |
| Q-APL | [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0) | §3, §4, §6 |
| Q-GPL | [GPLv3](https://www.gnu.org/licenses/gpl-3.0.html), [GPL-FAQ](https://www.gnu.org/licenses/gpl-faq.html), [GNU-Lizenzliste](https://www.gnu.org/licenses/license-list.html) | §1 (System Libraries, Corresponding Source), §6 (User Product, Installation Information), §11, §14; Lizenzliste: Apache-2.0 und MPL-2.0 |
| Q-MIT | [MIT](https://opensource.org/license/mit) | Bedingungen, kein ausdrücklicher Patentgrant |
| Q-OSD | [Open Source Definition](https://opensource.org/osd) | Kriterien 1, 3, 5, 6 |
| Q-CC | [CC-FAQ](https://creativecommons.org/faq/), [BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode) | Empfehlung gegen CC für Software (nur teilweise wörtlich lesbar, U-6); §1(11) NonCommercial, §2(b)(2), §3(b) |
| Q-OHL | [CERN-OHL v2](https://ohwr.org/licences/) | Varianten P, W, S |
| Q-PFN | [PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0) | Copyright, Distribution, Changes and New Works, Noncommercial Purposes, Personal Uses, Noncommercial Organizations, Patent Defense, Violations; Übersichtsseite lieferte 404 |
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
- Komponentenliste und Konfigurationsflags stammen aus den lokalen,
  unversionierten Artefakten des #226-Release-Builds:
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

Ergebnis: Alle produktiven Abhängigkeiten sind permissiv (MIT, ISC,
Apache-2.0). Es gibt keine produktive Copyleft-Abhängigkeit und keine
Apache-`NOTICE`-Datei in den Paketen.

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

### 3.4 Projektverfasste Inhalte

| Inhaltsart | Ort | Besonderheit |
|---|---|---|
| Firmware-Code | `main/`, `lib/device_platform*`, `lib/fermentation_app`, `include/`, `src/` | eigene Arbeit; teils KI-assistiert erstellt (U-3) |
| Web-Oberfläche | `lib/fermentation_app/src/web_application_asset.hpp` (eingebettetes JS) | eigener Code, kein Fremdasset |
| Tests, Skripte, Buildkonfiguration | `test/`, `scripts/`, `config/`, CMake, `sdkconfig.defaults*` | eigene Arbeit |
| Dokumentation | `docs/`, `README.md`, `AGENTS.md`, Evidence-Logs, eigene Screenshots | eigene Arbeit; zitierte Fremdtexte bleiben fremd |
| Branding | `assets/branding/manuengineer/*.svg`; daraus generiert `main/generated/manuengineer_logo_168x24.*` | **im Firmwarebinary enthalten**; Regelung siehe §7 |
| Hardwareunterlagen | derzeit keine eigenen Platinen-/CAD-Dateien | erst bei Erstpublikation relevant |

### 3.5 Fremde Inhalte im Quellrepository

| Pfad | Inhalt | Folge |
|---|---|---|
| `references/` (13 Dateien) | Hersteller- und Lieferantendatenblätter, LCDWiki-Archiv, Altium-Bibliothek | nicht von der Projektlizenz erfasst; braucht eine ausdrückliche Pfadausnahme. Ob die Weitergabe im öffentlichen Repository erlaubt ist, wird hier nicht geprüft (Ownerfrage F-12) |
| `spikes/issue89_wlan_onboarding/*/main/app_main.c` | Kopf `SPDX-License-Identifier: CC0-1.0` | Herkunft des Kopfs ist vor einer Lizenzierung zu klären; vermutlich aus ESP-IDF-Beispielen übernommen (L-4) |
| `docs/audits/*.patch` | Projekt-Probe-Patches | eigene Arbeit |
| `managed_components/`, `build/` | nicht versioniert | keine Quellverteilung über Git |

### 3.6 Lücken (benannt, nicht geschlossen)

- **L-1:** Komponentenliste aus dem Build des finalen HEAD vor einer
  Distribution erneut ziehen, bevorzugt aus `project_description.json` des
  Pre-Ready-Laufs.
- **L-2:** Ob `cmake_utilities` Code ins Binary bringt, per Map-Abgleich
  klären.
- **L-3:** ESP-IDF-Drittanteile auf die tatsächlich gebauten Komponenten
  abbilden; daraus entsteht die Notice-Liste.
- **L-4:** Herkunft der CC0-Köpfe in `spikes/` klären.

Keine dieser Lücken blockiert die Wahl des Modells. Sie bleiben Teil der
Umsetzung nach dem Entscheid (§14).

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
| Unveränderte Weitergabe | nicht erlaubt | Copyright- und Lizenzhinweis | Lizenzkopie, Hinweise erhalten | Quelle der MPL-Dateien verfügbar machen und Empfänger informieren (Q-MPL §3.2) | Corresponding Source (Q-GPL §6) |
| Veränderte Weitergabe | nicht erlaubt | wie oben | zusätzlich Änderungsvermerke (Q-APL §4) | geänderte MPL-Dateien bleiben MPL und quelloffen | ganzes abgeleitetes Werk GPL-3.0 |
| Copyleft-Reichweite | – | keine | keine | je Datei (Q-MPL FAQ Q1, Q12) | ganzes Werk |
| Kombination und grössere Werke | – | frei | frei | Larger Work unter Bedingungen nach Wahl des Verteilers (Q-MPL §3.3) | nur mit GPL-kompatiblen Teilen; Apache-2.0 ist mit GPLv3 kompatibel (Q-GPL Lizenzliste) |
| Patentregelung | – | kein ausdrücklicher Grant (Q-MIT) | Grant mit Erlöschen bei Patentklage (Q-APL §3) | Grant der Contributor (Q-MPL §2.1) | Grant der Contributor (Q-GPL §11) |
| Marken und Logo | vorbehalten | nicht geregelt | ausdrücklich nicht gewährt (Q-APL §6) | ausdrücklich nicht gewährt (Q-MPL §2.3) | nicht gesondert geprüft |
| Binärdistribution | – | Hinweise beilegen | Lizenz und Hinweise beilegen | zusätzlich Quellbezug der MPL-Dateien angeben | zusätzlich vollständige Corresponding Source |
| Gerät mit installierter Firmware | – | Hinweise beilegen | Hinweise beilegen | Quellbezug angeben | zusätzlich Installation Information für ein User Product (Q-GPL §6), siehe U-2 |
| Kompatibilität mit aktivem Drittbestand (§3) | unkritisch | unkritisch | unkritisch | unkritisch (alles permissiv) | Quellen permissiv; Binär-Blobs siehe U-1 |
| Externe Beiträge und Relizenzierung | nur mit Rechteübertragung | inbound=outbound unkritisch; Relizenzierung durch Owner praktisch frei | wie MIT | Beitragsdateien bleiben MPL; spätere MPL-Versionen nach Wahl des Verteilers (Q-MPL §10.2) | Relizenzierung nur mit Zustimmung aller Urheber; `-only` oder `-or-later` (Q-GPL §14) |
| Pflegeaufwand | gering | gering | gering bis mittel | mittel: Hinweis je Datei oder je Verzeichnis (Q-MPL Exhibit A) und Quellbezug bei Binärweitergabe | hoch: Corresponding Source und Installation Information je Release und Gerät |

„Geteiltes Modell“ ist kein eigener Kandidat. Es kombiniert eine der
Spalten mit den Regeln aus §7 bis §9.

## 6. Neue Ownerziele und PolyForm Noncommercial 1.0.0 (Delta Revision 2)

### 6.1 Ownerziele

| ID | Ziel |
|---|---|
| Z-1 | Kostenlose private und Hobbynutzung, eigene Änderungen und freiwillige Beiträge |
| Z-2 | Nichtkommerzielle Weitergabe geänderter Fassungen **mit Quellzugang für Empfänger** (zu prüfen); private Änderungen müssen nicht veröffentlicht werden |
| Z-3 | Kommerzielle Nutzung des eigenen Projektcodes und Vertrieb damit ausgestatteter Produkte nur nach separater Zustimmung; kein Lizenzserver, keine Editionen |
| Z-4 | Drittanbieterrechte bleiben unverändert |
| Z-5 | Branding getrennt (siehe §7) |
| Z-6 | Niederschwelliger Beitragspfad, Inbound-Rechte ohne unterstellte kommerzielle Relizenzierung (siehe §8) |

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
| Marken | Der Text erwähnt Marken nicht. „No Other Rights“ schliesst Unterlizenzierung und Übertragung aus. Eine ausdrückliche Markenklausel fehlt, Branding braucht eine eigene Regelung (§7) |
| Verstösse | Heilung innerhalb von 32 Tagen nach erster Mitteilung, wenn vollständig konform und Fehler korrigiert |
| Kommerzielle Nutzung | Ausserhalb des erlaubten Zwecks. Der Text nennt kein Verfahren für Zustimmung. Der Owner kann als alleiniger Rechteinhaber separat zustimmen (nur eigener Code, §8) |
| Einordnung | Eine Lizenz mit Beschränkung auf nichtkommerzielle Nutzung ist **keine Open-Source-Lizenz** (OSD Kriterien 5 und 6; eine ausdrückliche OSI-Aussage zu NC fand sich nicht, die Schlussfolgerung folgt aus den Kriterien). Die PolyForm-Seiten selbst machen keine OSI-Aussage. Korrekte Bezeichnung: **source-available** bzw. „kostenlos für nichtkommerzielle Nutzung“ |
| Drittbestand | Der produktive Drittbestand ist permissiv (§3). Eigene Dateien unter anderer Lizenz bleiben möglich. Hinweise der Drittlizenzen müssen beiliegen (§9) |

### 6.3 Zielabgleich

| Modell | Z-1 | Z-2 Quellzugang | Z-3 kommerziell nur mit Zustimmung | Anmerkung |
|---|---|---|---|---|
| PolyForm-NC-1.0.0, unverändert | ja | **nein** (nicht durchsetzbar) | **ja** | nicht Open Source; Organisationsnutzung weit gefasst |
| MPL-2.0 | ja | ja, dateibezogen und auch kommerziell | **nein** (kommerzielle Nutzung frei) | Z-3 nur über Marken und Branding steuerbar |
| GPL-3.0, optional mit separater Zweitlizenz des Owners | ja | ja, ganzes Werk | **nein** (kommerzielle Nutzung mit Quellen frei) | Zweitlizenz nur für eigenen Code ohne Fremdbeiträge oder mit deren Zustimmung (§8); Folgen für Gerät siehe §5 und U-2 |
| Apache-2.0 / MIT | ja | nein | nein | verfehlt Z-2 und Z-3 |
| Rechte vorbehalten | nein | – | ja | verfehlt Z-1 |
| CC BY-NC-SA 4.0 für Code | formal ja | ShareAlike nur mit CC-Lizenz | ja | CC empfiehlt CC-Lizenzen nicht für Software (nur teilweise wörtlich gelesen, U-6); Patente und Marken nicht lizenziert (§2(b)(2)); keine Quell- oder Binärbegriffe. Nicht empfohlen |

Eine **etablierte Softwarelizenz, die Z-2 und Z-3 zugleich erfüllt**
(Nichtkommerziell **und** Quellpflicht bei Weitergabe), wurde in den gelesenen
Quellen nicht gefunden. Eine abschliessende Marktübersicht weiterer
Source-available-Lizenzen wurde nicht erstellt (L-5). Eine selbst formulierte
Kombination wäre eine Sonderlizenz und ist ausgeschlossen.

### 6.4 Zielkonflikt und Entscheidungsalternativen

Z-3 (kommerzielle Kontrolle) und Z-2 (durchsetzbarer Quellzugang) lassen sich
mit einer Standardlizenz nicht gemeinsam rechtlich erzwingen. Der Owner
entscheidet zwischen:

| Option | Inhalt | Verhältnis zu den Zielen |
|---|---|---|
| **A** | PolyForm-NC-1.0.0 unverändert. Quellzugang bei nichtkommerzieller Weitergabe wird nur **erbeten** (README bzw. Community-Hinweis, keine Lizenzbedingung). Kommerzielle Nutzung per Einzelzustimmung des Owners | Z-1 und Z-3 erfüllt, Z-2 nicht durchsetzbar |
| **B** | Copyleft ohne NC (MPL-2.0 oder GPL-3.0). Kommerzielle Kontrolle nur über Branding und Marke | Z-1 und Z-2 erfüllt, Z-3 aufgegeben |
| **C** | Fachlich zu prüfende Sonderlösung, z. B. Standardlizenz plus getrennte Zustimmungs- und Brandingregeln mit juristischer Beratung, oder Copyleft plus separate kommerzielle Zweitlizenz | nur nach Rechtsprüfung; keine eigene Klausel in diesem PR |

**Empfehlung dieses Plans: Option A**, weil Z-3 das Geschäftsmodell trägt und
Z-2 im Auftrag als „zu prüfen“ formuliert ist. Der Preis ist ehrlich zu
benennen: Dritte dürfen geänderte nichtkommerzielle Fassungen ohne Quellen
weitergeben, und das Projekt ist nicht Open Source. Wenn Z-2 verbindlich sein
muss, ist Option B die Standardlösung, mit Verlust von Z-3.

## 7. Branding (Name, Logo, Assets)

### 7.1 Trennung

| Ebene | Regel (Vorschlag) |
|---|---|
| Urheberrecht an Logodateien und Brandingassets (`assets/branding/`, daraus Generiertes `main/generated/manuengineer_logo_168x24.*`) | **nicht** von der Projektlizenz erfasst, Rechte vorbehalten, mit eng gefasster ausdrücklicher Erlaubnis (siehe Fälle) |
| Name „ManuEngineer“ und Logo als Marke | keine Markenrechte durch die Softwarelizenz. PolyForm schweigt (§6.2); MPL schliesst Marken ausdrücklich aus |
| Schweizer Markeneintragung | **eigenständige Option** (F-16). Nach IGE-FAQ ist eine Marke nur geschützt, wenn sie im Register eingetragen ist; Schutzdauer ab Anmeldung zehn Jahre, verlängerbar. Eine Eintragung ist weder beantragt noch behauptet. Welcher Schutz ohne Eintragung besteht, ist nicht geprüft (U-4) |

### 7.2 Entscheidungsfälle (nicht pauschal entschieden)

| Fall | Vorschlag | Offen |
|---|---|---|
| E-1 Persönliche Anzeige im unveränderten offiziellen Hobbygerät | ausdrücklich erlaubt | – |
| E-2 Private Modifikation | Logo darf auf eigenem Gerät bleiben, solange nicht weitergegeben; Neutralisierung nur bei Weitergabe | F-15: oder generell ausgenommen? |
| E-3 Weitergabe **unveränderter** offizieller Images | erlaubt unter Bedingungen, die Mozilla für unveränderte Software nennt: keine Gebühr, keine Änderung, aktuelle Version (Q-MOZ, „Unaltered Software Distribution Policy“, übertragen, nicht übernommen) | F-15 |
| E-4 Öffentlich weitergegebene **geänderte** Fassungen | neutrales Branding statt Logo und Namen; sachliche Herkunftsnennung („basiert auf …“) und alle Copyright- und Lizenzhinweise bleiben. Mozilla verlangt für Änderungen ausdrücklich vorherige Zustimmung zur Markennutzung (Q-MOZ). Die dortige Nennung von Herkunftsangaben ist **nicht** Teil der gelesenen Seite und gilt hier als eigener Vorschlag | F-15 |
| E-5 Eigenständige Weitergabe oder Verwertung der Logos, Verwendung als eigene Produktmarke | nicht erlaubt | – |
| E-6 Kommerzielle Produkte | nur mit Zustimmung (Z-3), inklusive Branding | F-14 |

### 7.3 Eignung des bestehenden Buildzeit-Brandingpfads (nur geprüft, nicht geändert)

- Vorhanden: Vertragsebene `BrandingId` (`lib/device_platform/src/device_ui_contracts.hpp`),
  Generator `scripts/generate_branding_asset.py` mit Provenance-Datei.
- Fehlt: Eine Buildzeit-Auswahl. `main/CMakeLists.txt` kompiliert das Logo fest ein,
  `main/fermentation_ui_lvgl_renderer.cpp` verwendet `manuengineer_logo_168x24`
  unmittelbar, und `main/Kconfig.projbuild` enthält keine Brandingoption.
- **Eignung: teilweise.** Ein neutrales Profil für E-4 braucht später eine
  Brandingauswahl. Das ist Umsetzungsumfang nach Entscheid und kein Teil dieses PR.
- Regel für die Lizenzdateien: Der Pfad `assets/branding/` und die generierten
  Logo-Dateien sind von der Projektlizenz auszunehmen.

## 8. Beiträge und Inbound-Rechte

| Aspekt | Vorschlag |
|---|---|
| Beitragspfad | Issues und PRs ausdrücklich willkommen, kein Formular |
| Private Änderungen | keine Pflicht zur Einsendung |
| Inbound-Lizenz | Beiträge kommen unter derselben Lizenz wie das Projekt (inbound = outbound). Der Owner darf sie im eigenen Projekt und in dessen Distributionen nutzen |
| Kommerzielle Relizenzierung fremder Beiträge | **nicht unterstellt.** Eine Zustimmung nach Z-3 erfasst nur den Eigen-Code und Beiträge, deren Urheber zugestimmt haben. Bei wesentlichen Fremdbeiträgen wird Z-3 für das Gesamtwerk dadurch eingeschränkt (F-17) |
| DCO | Wortlaut (a) bis (c): Beitrag unter der „open source license indicated in the file“ (Q-DCO). PolyForm NC ist keine Open-Source-Lizenz. Passung offen (U-10), kein eigener Wortlaut |
| CLA | nur bei konkretem Rechtebedarf, etwa wenn die Zustimmung nach Z-3 auch Fremdbeiträge abdecken soll |
| Empfehlung | zunächst nur inbound = outbound als kurzer Hinweis in CONTRIBUTING bzw. PR-Vorlage; Entscheid über DCO oder CLA vor der ersten angenommenen Fremdänderung |

## 9. Weitere Inhaltsarten und Folgen

- **Dokumentation:** Entweder gleiche Regel wie der Code oder CC BY-NC-SA 4.0
  (NC und ShareAlike, Q-CC §1(11), §3(b)). Nur für Dokumentation, nicht als
  Standardempfehlung für Code. Code-Schnipsel in Dokumenten folgen der Codelizenz.
  Vorschlag: CC BY-NC-SA 4.0 für `docs/` (U-6).
- **Eigene Hardwareunterlagen:** weiterhin nicht lizenziert; Entscheid vor
  Erstpublikation. Ein NC-Modell für Hardware wurde nicht untersucht (L-6).
- **Fremdinhalte** (`references/`, Drittkomponenten): immer ausgenommen.
- **Device-Platform (#176):** Der Owner als alleiniger Rechteinhaber kann eigenen
  Code unabhängig von der Lizenz in weiteren eigenen Produkten verwenden. Unter
  Option A dürfen Dritte die Plattform nicht kommerziell weiterverwenden. Das
  bremst eine breite Plattformnutzung, schützt aber Z-3. Die Lizenz der
  ausgelagerten Plattform kann später getrennt entschieden werden (nicht jetzt).
- **Distribution unabhängig vom Modell:** Hinweise der Drittkomponenten (§3.2,
  §3.3) liegen bei Source, Binary und Gerät bei. Bei Option A zusätzlich der
  PolyForm-Text oder dessen URL und „Required Notice“-Zeilen.

## 10. Empfehlung

**Option A:** Software unter **PolyForm-Noncommercial-1.0.0 unverändert**, als
source-available und nicht als Open Source bezeichnet. Quellzugang bei
nichtkommerzieller Weitergabe wird erbeten, nicht verlangt. Kommerzielle
Nutzung nur mit separater Zustimmung des Owners. Dokumentation CC BY-NC-SA 4.0,
Hardware offen bis Erstpublikation, Branding und Marken nach §7 getrennt,
Beiträge inbound = outbound nach §8.

Vorteile: erfüllt Z-1 und Z-3 ohne Sonderlizenz, kein Lizenzserver, keine
Editionen; Standardtext; patentseitig durch Grant geregelt; permissiver
Drittbestand bleibt unberührt.

Nachteile und Risiken:

- Z-2 ist nicht durchsetzbar.
- Nicht Open Source: Contributions, Community und Ökosystem (z. B. ESP-IDF-Nutzer)
  können zurückhaltender sein.
- „Commercial“ ist undefiniert (U-9), Grenzfälle wie Kleinserien zum Selbstkostenpreis
  sind offen; Organisationsnutzung ist weit erlaubt (F-13).
- Beitragsmodell mit DCO passt nicht wörtlich (U-10).
- Kommerzielle Einzelzustimmungen sind Ownerpflege.

Wann die Empfehlung kippt: Ist durchsetzbarer Quellzugang unverzichtbar, ist
Option B (MPL-2.0 oder GPL-3.0) der Standardweg, mit Verlust von Z-3. Ist breite
Community-Akzeptanz wichtiger als Kontrolle, ist die frühere Empfehlung
(MPL-2.0) bzw. Apache-2.0 wieder tragfähig.

## 11. Rechts- und Kompatibilitätsunsicherheiten (nicht ausgelegt)

| ID | Punkt | Betrifft |
|---|---|---|
| U-1 | Ob die binären ESP-IDF-Bibliotheken `esp_wifi`, `esp_phy`, `esp_coex` „System Libraries“ nach GPLv3 §1 sind | nur GPL-3.0 (Option B) |
| U-2 | GPL-3.0 §6 Installation Information für ein User Product gegenüber Secure-Boot-/Flash-Verschlüsselung | nur GPL-3.0 |
| U-3 | Urheberschaft und Durchsetzbarkeit bei KI-assistiert erstellten Commits | alle Modelle |
| U-4 | Markenrechtlicher Schutz eines unregistrierten Namens und Logos in der Schweiz; Wirkung einer Eintragung | Branding |
| U-5 | Einordnung der FontAwesome-Glyphen (OFL oder CC BY 4.0) und Sichtbarkeit der Hinweise im Gerät | Distribution |
| U-6 | Eignung von CC BY-NC-SA 4.0 für Dokumentation; CC-FAQ nur teilweise wörtlich lesbar | Dokumentation |
| U-7 | Rechtsordnung des Owners und Durchsetzbarkeit | alle |
| U-8 | Zulässigkeit der Weitergabe der Dateien in `references/` | Quellrepository |
| U-9 | Abgrenzung „commercial“ im PolyForm-Text; Grenzfälle (Selbstkostenweitergabe, Kleinserie, Spenden) | Option A |
| U-10 | Passung von DCO (open source license) zu einer Source-available-Lizenz; Zulässigkeit der Nutzung von Beiträgen für Z-3 | Beiträge |
| U-11 | SPDX-Kennung der PolyForm-Lizenz vor Umsetzung gegen die SPDX-Liste prüfen; ob PolyForm eine eigene Hinweis-Konvention für „Required Notice“ vorgibt | Umsetzung |

Zusätzliche Evidenzlücken: **L-5** keine Marktübersicht weiterer
Source-available-Lizenzen. **L-6** NC-Modell für Hardware nicht untersucht.
Die Mozilla-Seite enthält weder „Community Edition“ noch Branding-Schalter noch
Herkunftsnennung; diese Punkte wurden nicht übernommen.

## 12. Gebündelte Ownerfragen

Jede Frage enthält den Vorschlag dieses Plans.

| ID | Frage | Vorschlag |
|---|---|---|
| F-1 | Kommerzielle Nutzung durch Dritte erlaubt? | **nein**, nur nach Zustimmung |
| F-2 | Private Forks und interne Änderungen ohne Veröffentlichung? | ja |
| F-3 | Quellzugang bei nichtkommerzieller Weitergabe: durchsetzbare Pflicht (Option B) oder Bitte (Option A)? | Bitte, Option A |
| F-4 | Proprietäre Kombination mit eigenem Code? | nur nichtkommerziell bzw. mit Zustimmung |
| F-5 | Ausdrücklicher Patentgrant? | ja (in PolyForm enthalten) |
| F-6 | Pflichten bei Binary- und Geräteweitergabe | Drittanbieter-Notices plus PolyForm-Text und Required Notices |
| F-7 | GPL-3.0 | nicht gewählt |
| F-8 | Externe Beiträge | ja, niederschwellig, inbound = outbound (§8) |
| F-9 | Relizenzierbarkeit | Owner für Eigen-Code; Fremdbeiträge nur mit Zustimmung |
| F-10 | Getrennte Lizenzen für Software, Doku, Grafik, Hardware | ja, nach §9 |
| F-11 | Nicht freigegebene Namen und Logos | Name, Logo, Boot-Splash, Brandingassets (§7) |
| F-12 | `references/` weiter öffentlich versionieren? | offen (U-8); in jedem Fall von der Projektlizenz ausnehmen |
| F-13 | Ist die weite Organisationsnutzung von PolyForm NC (Bildung, Wohltätigkeit, Behörden) gewollt? | ja |
| F-14 | Wie wird kommerzielle Zustimmung erteilt (Einzelfall, schriftlich, Kontaktweg)? | Einzelfall, schriftlich; kein Lizenzserver |
| F-15 | Brandingfälle E-2, E-3, E-4 | wie §7.2 |
| F-16 | Schweizer Markeneintragung als eigene Option? | später, getrennter Entscheid |
| F-17 | Wie wichtig ist Z-3 für das Gesamtwerk, wenn Fremdbeiträge angenommen werden? | Fremdbeiträge erst nach DCO/CLA-Entscheid |
| F-18 | Bezeichnung „source-available, nicht Open Source“ akzeptieren? | ja |

## 13. Vorgeschlagener Entscheidungsblock (Entwurf, Option A)

Nur ein Entwurf. Gültig wird er erst durch ausdrückliche Übernahme.

```text
PROJECT_LICENSE_DECISION=<PROPOSED, nicht FINAL>
SOFTWARE_LICENSE=PolyForm-Noncommercial-1.0.0 (SPDX-Kennung vor Umsetzung prüfen, U-11); source-available, nicht Open Source
DOCUMENTATION_LICENSE=CC-BY-NC-SA-4.0 (U-6)
HARDWARE_DESIGN_LICENSE=keine eigenen Unterlagen; Entscheid vor Erstpublikation
BRANDING_POLICY=Logo und Brandingassets urheberrechtlich vorbehalten, Marken separat; Fälle E-1 bis E-6 nach §7
COMMERCIAL_USE=NO (nur nach separater Zustimmung des Owners)
COPYLEFT_LEVEL=NONE
BINARY_DISTRIBUTION_REQUIREMENTS=Drittanbieter-Notices, PolyForm-Text oder URL und Required Notices; Quellzugang nur erbeten
EXTERNAL_CONTRIBUTIONS_POLICY=willkommen; inbound = outbound; DCO/CLA vor der ersten angenommenen Fremdänderung entscheiden
RELICENSING_POLICY=Owner nur für Eigen-Code; keine kommerzielle Relizenzierung fremder Beiträge ohne Zustimmung
R1_RELEASE_LICENSE_GATE=OPEN (PASS erst nach Umsetzung §14)
```

## 14. Umsetzung nach dem Ownerentscheid (nicht freigegeben)

Eigener Plan bzw. eigene Revision, nur nach ausdrücklicher Freigabe:

1. Top-Level-`LICENSE`, Pfadausnahmen (`references/`, `assets/branding/`,
   generierte Logo-Dateien, Drittkomponenten), README-Abschnitt (mit Bezeichnung
   „source-available“), `docs/LICENSE_STATUS.md`.
2. Branding- und Markenregel als Dokument; Prüfung eines Neutral-Brandingprofils.
3. Register korrigieren (R-1 bis R-6), Lücken L-1 bis L-6 schliessen.
4. Drittanbieter-Notice-Datei für Source, Binary und Gerät.
5. Contribution-Hinweis nach §8.
6. Danach `R1_RELEASE_LICENSE_GATE` bewerten.

Keine Produktfunktion, Safetylogik oder Architektur ändert sich durch #177.
