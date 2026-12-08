# #177 – Projektlizenz und Distribution: Entscheidungsgrundlage (Plan, Revision 1)

Status: **zur Ownerprüfung vorgelegt, nicht entschieden.** Basis `main`
`8f29a8bcd8e4d019d7468823e19456f7f7ce5923`. Dieses Dokument wählt keine
Lizenz und lizenziert nichts. LICENSE, README, Notices,
`docs/LICENSE_STATUS.md`, die Register, Produktcode, Buildkonfiguration und
Abhängigkeiten bleiben unverändert. `PROJECT_LICENSE_UNDECIDED` gilt weiter,
bis der Owner ausdrücklich entscheidet.

Die Auswertung ist eine technische Governance-Analyse und keine
Rechtsberatung. Echte Rechts- und Kompatibilitätsunsicherheiten sind in §9
mit `U-n` markiert und nicht ausgelegt.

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
| Q-OSD | [Open Source Definition](https://opensource.org/osd) | Kriterium 6 |
| Q-CC | [CC-FAQ](https://creativecommons.org/faq/) | Empfehlung gegen CC für Software (nur teilweise wörtlich lesbar, siehe U-6) |
| Q-OHL | [CERN-OHL v2](https://ohwr.org/licences/) | Varianten P, W, S |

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
| Branding | `assets/branding/manuengineer/*.svg`; daraus generiert `main/generated/manuengineer_logo_168x24.*` | **im Firmwarebinary enthalten** |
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
Umsetzung nach dem Entscheid (§12).

### 3.7 Befunde für die Register (Korrektur erst nach Entscheid)

R-1 bis R-6 werden in diesem PR nicht korrigiert. Die Register sind die
Grundlage der Notices, und der Auftrag schliesst Notice-Änderungen vor dem
Ownerentscheid aus. Die Korrektur ist Schritt 2 in §12.

## 4. Bewertungsrahmen

Die Kriterien entsprechen #177 §2. Entscheidend ist eine einzige
Ownerfrage: **Welche Quelloffenlegung soll bei der Weitergabe veränderter
Firmware gelten?**

| Antwort | Modellfamilie |
|---|---|
| keine | permissiv: Apache-2.0 oder MIT |
| für veränderte Projektdateien | dateibezogenes Copyleft: MPL-2.0 |
| für das gesamte abgeleitete Werk | starkes Copyleft: GPL-3.0 |
| keine allgemeine Weitergabe oder kein kommerzieller Einsatz Dritter | proprietär bzw. „Rechte vorbehalten“. Ein Verbot kommerzieller Nutzung ist nicht Open Source (Q-OSD Kriterium 6); ohne Sonderlizenz bleibt nur „Rechte vorbehalten“ |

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
Spalten mit den Regeln aus §6.

## 6. Getrennte Behandlung der Inhaltsarten

| Inhaltsart | Optionen | Vorschlag |
|---|---|---|
| Eigen-Code (Firmware, Tests, Skripte, Web-JS) | Spalten aus §5 | siehe §8 |
| Dokumentation | gleiche Lizenz wie der Code; CC BY 4.0; CC BY-SA 4.0. CC empfiehlt seine Lizenzen nicht für Software (Q-CC) | CC BY 4.0 für `docs/` und Texte; Code-Schnipsel in Dokumenten unter der Codelizenz |
| Eigene Hardwareunterlagen | heute keine; CERN-OHL-P/W/S-2.0 (Q-OHL) oder „vorbehalten“ | jetzt nicht lizenzieren; Regel: Entscheid vor Erstpublikation, Default-Kandidat CERN-OHL-W-2.0 (schwach reziprok wie MPL) |
| Branding (Name, Logo, Bootsplash) | (a) Markenrechte vorbehalten, Logodateien urheberrechtlich unter der Projektlizenz; (b) Logodateien ganz ausgenommen | (a), weil das Logo im Binary steckt und (b) ohne Sonderregel die Weitergabe des unveränderten Binarys behindert (U-4) |
| Fremdinhalte (`references/`, Drittkomponenten) | – | immer ausgenommen, eigene Lizenzen bleiben |

## 7. Folgen für Device-Platform (#176) und Distribution

- **Owner als alleiniger Rechteinhaber** kann eigenen Code unabhängig von der
  gewählten Lizenz in weitere eigene Produkte übernehmen, auch proprietär.
  Das gilt nur, solange keine fremden Beiträge aufgenommen werden (U-3, F-9).
- **Drittbestand nach Modul:** `device_platform_esp_idf` bindet nur
  permissive Komponenten (MIT, ISC, Apache-2.0). cJSON hängt an
  `fermentation_app`, LVGL und der Port an `main`. Eine spätere Auslagerung
  der Plattform übernimmt also keine Copyleft-Pflichten aus Drittcode.
- **Je Modell für ein zweites Produkt (z. B. Klimaschrank):**
  - MIT/Apache-2.0: keine Bindung.
  - MPL-2.0: Plattformdateien bleiben MPL; die App darf jede Lizenz haben.
  - GPL-3.0: jedes Produkt mit der Plattform wird als Ganzes GPL-3.0,
    ausser der Owner nutzt sein Recht als alleiniger Rechteinhaber.
  - Rechte vorbehalten: keine Fremdnutzung möglich.
- **Getrennte Lizenzen für Plattform und App** sind möglich, aber ohne
  Repository-Trennung (#176, nicht jetzt) nur über Pfadregeln. Empfehlung:
  eine Softwarelizenz für das ganze Repository.
- **Distribution unabhängig vom Modell:** Bei Weitergabe von Source,
  Binary oder Gerät müssen die Hinweise der Drittkomponenten aus §3.2/§3.3
  beiliegen: MIT/ISC/BSD-Copyrights, Apache-2.0-Lizenztext, OFL-Text und
  Copyright der Fonts. Das ist der R1-Lizenzgate-Anteil, der in jedem Fall
  umzusetzen ist.

## 8. Empfehlung

**Software: MPL-2.0, ohne Exhibit B.** Dokumentation CC BY 4.0, Hardware
vorerst nicht lizenziert (Regel aus §6), Branding nach Option (a).

Annahmen, unter denen die Empfehlung gilt:

1. Kommerzielle Nutzung durch Dritte ist erlaubt.
2. Verbesserungen an den Projektdateien sollen bei Weitergabe offen bleiben.
   Proprietäre Ergänzungen Dritter in separaten Dateien sollen möglich sein.
3. Ein ausdrücklicher Patentgrant ist erwünscht.
4. Physisch weitergegebene Geräte sollen keine Pflicht zur Installation
   Information auslösen. Das hält den offenen Flash-/Secure-Boot-Gate
   (`EVALUATE_BEFORE_RELEASE` vor #37) frei.

Zwischen Apache-2.0 und MPL-2.0 entscheidet allein F-3: Sollen Änderungen
Dritter an Projektdateien bei Weitergabe offen bleiben? Annahme 2 ist ein
Vorschlag dieses Plans und kein belegtes Ownerziel. Die eigene Nutzung in
weiteren Geräten (#176) hängt nicht davon ab (§7).

Gründe: MPL-2.0 ist mit dem gesamten aktiven Drittbestand vereinbar. Sie
lässt proprietäre Kombination zu (Q-MPL §3.3), schliesst Marken aus
(Q-MPL §2.3) und bleibt über Secondary Licenses mit der GPL-Familie
verbindbar (Q-MPL §1.12, FAQ Q14; GPLv3 ist dort nur als spätere Version
erfasst). Der Mehraufwand gegenüber Apache-2.0 ist
überschaubar: ein Hinweis in LICENSE-Datei oder Verzeichnis ist nach Exhibit A
zulässig, dazu ein Quellbezug bei Binärweitergabe.

Nachteile: Die Pflicht nach Q-MPL §3.2 gilt auch für ein Gerät mit
Firmware, also Quellbezug im Lieferumfang. Die Reziprozität gilt nur je
Datei und ist dadurch umgehbar. Juristisch ist sie weniger erprobt als
Apache-2.0 oder GPL (U-7).

Wann die Empfehlung kippt:

- Keine Offenlegungspflicht gewünscht (Annahme 2 entfällt): **Apache-2.0**.
  Sie hat den Patentgrant und die Markenklausel und ist der einfachste Weg.
  MIT nur, wenn ausdrücklich kein Patentgrant gewünscht ist.
- Offenlegung des ganzen Werks gewünscht: **GPL-3.0**, nur wenn U-1 und U-2
  vorher fachlich geklärt sind.
- Keine allgemeine Weitergabe oder kein kommerzieller Einsatz: weiter
  „Rechte vorbehalten“. Das schliesst das Gate dann mit
  `SOFTWARE_LICENSE=PROPRIETARY`, nicht mit `UNDECIDED`.

## 9. Rechts- und Kompatibilitätsunsicherheiten (nicht ausgelegt)

| ID | Punkt | Betrifft |
|---|---|---|
| U-1 | Ob die nur binär vorliegenden ESP-IDF-Bibliotheken `esp_wifi`, `esp_phy` und `esp_coex` als „System Libraries“ (Q-GPL §1) gelten oder eine Corresponding-Source-Lücke bilden. Die GPL-FAQ war dazu nur zusammengefasst lesbar | nur GPL-3.0 |
| U-2 | GPL-3.0 §6 Installation Information für ein User Product gegenüber einer künftigen Secure-Boot-/Flash-Verschlüsselungsentscheidung | nur GPL-3.0; Querabhängigkeit zum Security-Gate |
| U-3 | Urheberschaft und Durchsetzbarkeit bei KI-assistiert erstellten Commits; Folgen für Copyleft-Durchsetzung und Relizenzierung | alle Open-Source-Modelle, besonders Copyleft |
| U-4 | Ob ein unregistrierter Name bzw. ein Logo markenrechtlich geschützt ist und ob Option (a) den gewünschten Schutz erreicht | Branding |
| U-5 | Ob die eingebetteten FontAwesome-Glyphen unter die OFL (Font-Datei) oder CC BY 4.0 (Icons) fallen und wie die Hinweise im Gerät sichtbar zu machen sind | Distribution, alle Modelle |
| U-6 | Eignung von CC BY 4.0 bzw. CC BY-SA 4.0 für Dokumentation: Die CC-FAQ war nur teilweise wörtlich lesbar | Dokumentation |
| U-7 | Rechtsordnung des Owners und Durchsetzbarkeit der gewählten Lizenz dort | alle |
| U-8 | Ob die Weitergabe der Dateien in `references/` im öffentlichen Repository zulässig ist | Quellrepository |

## 10. Gebündelte Ownerfragen

Jede Frage enthält den Vorschlag dieses Plans. Der Owner bestätigt oder
korrigiert.

| ID | Frage | Vorschlag |
|---|---|---|
| F-1 | Kommerzielle Nutzung durch Dritte erlaubt? | ja |
| F-2 | Private Forks und interne Änderungen ohne Veröffentlichung erlaubt? | ja |
| F-3 | Quelloffenlegung bei Weitergabe veränderter Firmware: keine, dateibezogen oder ganzes Werk? | dateibezogen |
| F-4 | Proprietäre Kombination mit eigenem Projektcode möglich? | ja |
| F-5 | Ausdrücklicher Patentgrant gewünscht? | ja |
| F-6 | Pflichten bei Binary- bzw. Geräteweitergabe | Drittanbieter-Notices plus Quellbezug der MPL-Dateien |
| F-7 | Falls GPL-3.0 in Betracht kommt: Folgen für das User Product akzeptabel? | nicht gewählt |
| F-8 | Externe Beiträge annehmen? | vorerst nein; bei Bedarf eigener Entscheid (Inbound=Outbound mit DCO; keine CLA ohne Bedarf) |
| F-9 | Wie wichtig ist spätere Relizenzierbarkeit? | hoch, solange der Owner alleiniger Rechteinhaber ist |
| F-10 | Software, Dokumentation, Grafik und Hardware gleich oder getrennt lizenzieren? | getrennt nach §6 |
| F-11 | Welche Namen und Logos sind nicht freigegeben? | Name „ManuEngineer“, Logo und Bootsplash als Marken; Option (a) |
| F-12 | `references/` weiter öffentlich versionieren? | Ownerentscheid offen (U-8); Pfad in jedem Fall von der Projektlizenz ausnehmen |

## 11. Vorgeschlagener Entscheidungsblock (Entwurf)

Nur ein Entwurf. Gültig wird er erst, wenn der Owner ihn ausdrücklich
übernimmt.

```text
PROJECT_LICENSE_DECISION=<PROPOSED, nicht FINAL>
SOFTWARE_LICENSE=MPL-2.0
DOCUMENTATION_LICENSE=CC-BY-4.0
HARDWARE_DESIGN_LICENSE=keine eigenen Unterlagen; Entscheid vor Erstpublikation, Kandidat CERN-OHL-W-2.0
BRANDING_POLICY=Name und Logos als Marken vorbehalten; Logodateien urheberrechtlich unter der Projektlizenz (Option a)
COMMERCIAL_USE=YES
COPYLEFT_LEVEL=FILE
BINARY_DISTRIBUTION_REQUIREMENTS=Drittanbieter-Notices (§3.2/§3.3) und MPL-Quellbezug beilegen; bei Geräten im Lieferumfang
EXTERNAL_CONTRIBUTIONS_POLICY=vorerst keine; spätere Annahme nur nach eigenem Entscheid
RELICENSING_POLICY=Owner alleiniger Rechteinhaber; MPL §10.2 unverändert
R1_RELEASE_LICENSE_GATE=OPEN (PASS erst nach Umsetzung §12)
```

## 12. Umsetzung nach dem Ownerentscheid (nicht freigegeben)

Diese Schritte erfolgen als eigener Plan bzw. eigene Revision nach dem
Entscheid und nur nach ausdrücklicher Freigabe:

1. Top-Level-`LICENSE` und Pfadausnahmen (`references/`, Drittkomponenten,
   Branding-Regel), README-Lizenzabschnitt, `docs/LICENSE_STATUS.md`
   umstellen.
2. Register korrigieren (R-1 bis R-6) und Lücken L-1 bis L-4 schliessen.
3. Drittanbieter-Notice-Datei für Source und Binary erstellen und festlegen,
   wie sie bei einem Gerät beiliegt.
4. Keine SPDX-Massenköpfe; Hinweis nach MPL Exhibit A auf Verzeichnis- bzw.
   LICENSE-Ebene, falls MPL-2.0 gewählt wird.
5. Danach `R1_RELEASE_LICENSE_GATE` bewerten.

Keine Produktfunktion, Safetylogik oder Architektur ändert sich durch #177.
