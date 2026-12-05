# Issue #222 – Home: Schrank und Produkt beschriftet, Taste „Meldungen“ vollständig (Plan, Revision 1)

Status: **Planvorschlag zur Ownerfreigabe der exakten Plan-SHA.** Keine Implementierung ohne
diese Freigabe. Offen sind die Entscheidungen E1 bis E6 (§3.3). `ACTUATOR_RELEASE=NO`.

## 0. Kontextbaseline und Quellen

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: fc326d0bcbbc2a22b8a306a2f3dc5552912ac0aa   (Merge PR #221)
CONTEXT_HEAD_SHA: fc326d0bcbbc2a22b8a306a2f3dc5552912ac0aa
CONTEXT_PLAN_SHA: NONE
CONTEXT_REFRESH_MODE: INCREMENTAL
CONTEXT_DELTA: Renderer, LVGL-Renderer, UI-Modelle/-Texte/-Workspace, Temperaturprojektion,
               Meldungspfad, betroffene Tests, UI-Verträge auf fc326d0 gelesen
SOURCE_OF_TRUTH_CONFLICT: docs/LOCAL_UI.md nennt „nicht angeschlossen“ (Ownerentscheid D2
               ersetzt die Darstellung); die Auftragsvorgaben zur Taste „Meldungen“ sind
               zusammen nicht erfüllbar (§2.4, Entscheidung E1)
```

Quellen: [Issue #222](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/222),
Planungsauftrag nach Workshop vom 2026-12-05, [LOCAL_UI](../LOCAL_UI.md),
[DEVICE_UI_ARCHITECTURE_DECISIONS](../DEVICE_UI_ARCHITECTURE_DECISIONS.md) (UI-13, UI-14),
[LOCAL_RUNTIME_UI](../LOCAL_RUNTIME_UI.md), [Plan zu PR #221](r1-sensor-display-and-control-trial-plan.md)
(S8a: Render-Trigger und persistente Widgets; S10: kein ungültiger Wert ohne Warnung),
[ADR-013](../ADR-013_REUSABLE_DEVICE_PLATFORM.md), [CI_AND_QUALITY_GATES](../CI_AND_QUALITY_GATES.md).
Zeilenangaben beziehen sich auf `fc326d0`.

## 1. Ziel und Nicht-Ziele

Ziel:

1. Home zeigt genau zwei gleich grosse, breitere Kacheln für `CabinetAir` und `Product`,
   mit Rollenname und Zuordnung über die Rolle.
2. Ein Fehler des Kühlkörperfühlers bleibt auf Home sichtbar, ohne Temperaturwert.
3. „Meldungen“ ist in den unteren Tasten auf Status und Technik vollständig lesbar.
4. `LOCAL_UI.md` beschreibt die gewählte Darstellung.

Nicht-Ziele: Änderungen an Sensorqualität, Regelung, Safety, Interlock, Persistenz,
Web-Vertrag, Diagnose, Meldungsmodell, Hitboxen, Routing oder Navigation; Status und
Technik ausser der Taste „Meldungen“; eine neue Sensorzustandslogik; eine allgemeine
Renderer-Umgestaltung; Gerätearbeiten, Flash oder Aktorfreigabe. C0 aus PR #221 wird nicht
neu eröffnet.

## 2. Verifizierte Ausgangslage

### 2.1 Home heute

`main/fermentation_ui_renderer.cpp:864` zeichnet bis zu drei Kacheln nach Position im
Snapshot (`x = 8 + i*104`, 96 × 48 px, y = 68): Überschrift `status` bzw. Qualitätslabel
(`homeTileHeadingId`, Zeile 389) und Wert. Ein Rollenname fehlt. Der Render-Key
(`fillTemperatureRenderKey`, Zeile 1850) bildet dieselben Zeilen positionsweise ab. Darunter
stehen drei feste Texte bei y = 128 (`messages`, Service, Netzwerk). Zwischen y = 146 und den
Tasten (y = 200) ist Home frei: `blockedReason` wird nur auf anderen Seiten gezeichnet, die
einzige `confirmationWarning` gehört zur Programm-Löschbestätigung.

### 2.2 Herkunft der Anzeigezustände

`fermentation_application.cpp:1767` projiziert je Rolle:

- mit Qualitätspipeline: Basis `Qualified`, Wert gefiltert, sonst korrigiert, nie roh;
- ohne Pipeline mit frischem Rohwert (`status=Ok`, höchstens 5000 ms alt): `RawUnqualified`;
- ohne Pipeline und ohne frischen Rohwert: `Qualified` ohne Wert mit Standard-Snapshot,
  dessen Qualität `Stale` ist. Im Release-Profil (keine Qualitätskonfiguration) erscheint ein
  abgezogener Fühler deshalb als `veraltet`, nicht als `Fehler`.

Das Label liefert `temperatureQualityTextId` (`fermentation_ui_text.cpp:181`). Die Zustände
unterscheiden einen nicht angeschlossenen Fühler nicht zuverlässig von einem Fehler.

### 2.3 Vorhandener Meldungs- und Warnpfad für den Kühlkörper (D3)

**Befund: Der vorhandene Pfad deckt einen Fehler des Kühlkörperfühlers nicht ab, weder mit
noch ohne aktiven Lauf.**

| Weg | Beleg | Ergebnis |
|---|---|---|
| Meldungsliste | Der Projektor übernimmt nur `RunCommandState::messages` (`fermentation_ui_projector.cpp:192`); `MessageCode` (`run_commands.hpp:235`) und `ProcessMessage` (`process_state_machine.hpp:151`) kennen keinen Sensorfehler | keine Sensormeldung |
| `SafetyFault`/`FaultEntered` | entsteht nur über `ProcessSignals::criticalFault` (`process_state_machine.cpp:1047`); kein Produktionscode setzt das Feld | nicht erreichbar |
| Thermischer Trip | `requireService(TemperatureSafetyLimit)` (`fermentation_application.cpp:2882`), Home-Modus „Eingeschränkt“; nur im Regeltakt bei vorhandenem Laufzustand und konfigurierten Grenzen, die es nur im Trial-Image per Konsole gibt | im Produktprofil nie |
| Text `messages` auf Home | fester Text bei y = 128, immer im Warnton, unabhängig von Meldungen (`fermentation_ui_renderer.cpp:890`) | keine Anzeige eines Zustands |

Ohne die dritte Kachel wäre ein Kühlkörperfehler auf Home unsichtbar. Nötig ist deshalb eine
kleine reine Präsentationsergänzung (§4.3).

### 2.4 Textbreiten mit dem tatsächlichen Font

Berechnet aus den Glyphentabellen von LVGL 9.6.0 (`lv_font_montserrat_14.c`/`_12.c`, Formel
aus `lv_font_get_glyph_dsc_fmt_txt`): [Skript](../audits/issue222/measure-label-widths.py),
[Ergebnis mit Font-SHA-256](../audits/issue222/measure-label-widths.result.txt). Das ist eine
Dateiauswertung; die Prüfung mit gebautem LVGL ist Teil der Umsetzung (T222-10). Die
Abschneidung ist am Gerät in der C0-Evidence zu PR #221 beobachtet (Status und Technik).
Der Font enthält ASCII und LVGL-Symbole, keine Umlaute.

| Text | Breite [px] | Platz |
|---|---:|---|
| „Meldungen“, Montserrat 14 | **85** | Label 68, ganze Taste 80 |
| „Meldungen“, Montserrat 14, Zeichenabstand −1 | 77 | |
| „Meldungen“, Montserrat 12 | 68 | |
| „Messages“ / „Mensajes“, Montserrat 14 | 70 / 67 | Label 68 |
| „Schrank“ / „Cabinet“ / „Armario“ | 60 / 57 / 58 | Kacheltext 140 |
| „Schrankluft“ / „Cabinet air“ / „Aire del armario“ | 85 / 79 / 116 | Kacheltext 140 |
| „Produkt“ / „Product“ / „Producto“ | 60 / 59 / 68 | Kacheltext 140 |
| breitestes Qualitätslabel ohne / mit Warnsymbol („Nicht verfuegbar“) | 124 / 144 | Zeile 144 |
| breiteste Kühlkörperzeile mit Symbol (DE, ES) | 224 | Zeile 304 |

**„Meldungen“ passt in Montserrat 14 auch bei voller Tastenbreite nicht.** Breiterer
Labelplatz allein genügt nicht; Wort, Schriftgrösse und unveränderte Taste sind zusammen
nicht erfüllbar (E1).

## 3. Entscheidungen

### 3.1 Ownerentscheide aus dem Workshop (bestätigt)

- **D1:** A im Normalzustand (Rollenname und Temperatur, keine Gültig-Kennzeichnung), B bei
  Fehler (Rollenname, Platzhalter, eigene Qualitätszeile). Bei veraltet bevorzugt der Owner
  ebenfalls B, sofern der Zustand angezeigt werden muss. Geometrie und Widgetstruktur bleiben
  über alle Zustände gleich; keine Kennzeichnung allein durch Farbe.
- **D2:** Platzhalter `--.- C`, kein neues Symbol dafür; nur vorhandene, zuverlässig
  unterscheidbare Zustände.
- **D3:** Kühlkörperfehler bleibt auf Home sichtbar, kein zusätzlicher Temperaturwert,
  keine neue Meldungspersistenz, keine Änderung an Safety, Interlock oder Qualität.

### 3.2 Reviewer-Empfehlung (nicht Ownerentscheid)

**R1:** Das bestehende Verhalten für `Stale` und `RawUnqualified` bleibt; beide erscheinen in
der eigenen Qualitätszeile. `Stale` kennzeichnet einen alten statt aktuellen Wert,
`RawUnqualified` einen frischen technischen Wert ohne Qualitätskonfiguration. Qualitätslogik
und Freigabebedeutung bleiben unverändert. Zur Freigabe als E2.

### 3.3 Zur Planfreigabe offen

| Nr. | Frage | Empfehlung | Alternativen und Folge |
|---|---|---|---|
| **E1** | Wie wird „Meldungen“ vollständig? | **A: nur diese Taste in Montserrat 12**, Labelbreite 72 statt 68 bei gleichem Textanfang. Wort bleibt, Hitbox bleibt. Kosten: `CONFIG_LV_FONT_MONTSERRAT_12=y` in `sdkconfig.defaults` (materielle Build-Änderung, löst die schwere GitHub-CI aus), geschätzt rund 11 KB Flash, ein Schriftmerkmal im Zeichenbefehl. Eine nur lokale Verkleinerung; der Bedarf ist mit §2.4 belegt | **B:** Montserrat 14 mit Zeichenabstand −1 (77 px), Label `x+1`, Breite 78: keine Build-Änderung, aber enge Glyphen und 1–2 px zum Tastenrand, Lesbarkeit unbelegt. **C:** anderes deutsches Wort nur auf der Taste („Meldung“ 66 px, „Hinweise“ 65 px) über einen neuen Schlüssel: keine Schriftänderung, weicht aber vom geforderten Wort und vom Begriff aus UI-13 ab; EN „Messages“ braucht trotzdem 72 px Label |
| **E2** | `Stale` und Rohwert in der Kachel (R1) | **R1 annehmen:** veralteter letzter Wert bleibt sichtbar und trägt `veraltet`; Rohwert trägt `roh` | Owner-Variante B wörtlich für `Stale`: `--.- C` mit `veraltet`. Folge: ein einzelner ausgefallener Messzyklus blendet den Wert aus, abweichend von Technik, Diagnose und S10. **Folge von R1 im heutigen Produktstand:** `esp32_bringup` und `esp32_release` haben bis #35 keine Qualitätskonfiguration (`app_main.cpp:627`); beide Kacheln tragen dort dauerhaft `roh`. Das ist eine ständige Zusatzzeile, anders als bei der Kühlkörperzeile (E5); ohne sie erschiene ein unqualifizierter Wert ohne Kennzeichnung |
| **E3** | Warnsymbol (`LV_SYMBOL_WARNING`) vor Qualitäts- und Kühlkörperzeile? | **Ja:** UI-13 verlangt Farbe, Symbol und Text; alle Texte passen (höchstens 144 px, bei „Nicht verfuegbar“ ohne Reserve). D2 betrifft nur den Wertplatzhalter | Nur Farbe und Text wie heute (S10); UI-13 wäre dann für die neuen Zeilen nur teilweise erfüllt |
| **E4** | Rollenname der Schrankkachel | **Neuer kurzer Schlüssel** „Schrank“ / „Cabinet“ / „Armario“, wie im Workshop benannt; Produkt nutzt `temperature-product` | `temperature-cabinet-air` wiederverwenden („Schrankluft“, „Cabinet air“, „Aire del armario“): passt ebenfalls, Textanzahl bleibt 228 |
| **E5** | Wann erscheint die Kühlkörperzeile, und wie heisst sie? | Bei `Stale`, `Failed`, nicht verfügbar; **nicht** bei frischem `RawUnqualified` (sonst im Release-Profil dauerhaft). Name über den vorhandenen Schlüssel `temperature-cooling` („Kuehlung“ / „Cooling“ / „Enfriamiento“), wie auf Technik | Auch bei Rohwert: dauerhafte Zusatzzeile. Neuer Schlüssel „Kuehlkoerper“: eindeutiger gegenüber „Kühlen“, aber abweichend von der Technikseite |
| **E6** | Weitere zu breite Tastentexte | **Eigenes Follow-up**, nicht in #222 | Befund: „Diagnostics“ 85 px (EN) und „Diagnostico“ 87 px (ES) auf der Seite Status sind breiter als die Taste; DE „Diagnose“ hat 69 px Vorschubbreite bei 68 px Label (sichtbare Abschneidung offen, T222-10). Weitere Tasten anderer Seiten stehen im [Messergebnis](../audits/issue222/measure-label-widths.result.txt). In #222 aufnehmen vergrössert den Scope auf alle Seiten |

Die §4-Entwürfe gelten für die Empfehlungen. Wählt der Owner eine Alternative, wird der Plan
vor der Umsetzung konsolidiert und erneut freigegeben.

## 4. Entwurf

### 4.1 Geometrie auf Home

| Element | Schrank | Produkt |
|---|---|---|
| Kachelfläche | `{8, 62, 148, 62}` | `{164, 62, 148, 62}` |
| Rollenname | `{12, 66, 140, 18}` | `{168, 66, 140, 18}` |
| Wert | `{12, 84, 140, 18}` | `{168, 84, 140, 18}` |
| Qualitätszeile | `{10, 102, 144, 18}` | `{166, 102, 144, 18}` |

Die Textzeile bei y = 128 bleibt unverändert (Kachelunterkante 124). Die Kühlkörperzeile liegt
bei `{8, 152, 304, 18}`. Titelzeile, Kopf und Tasten bleiben unverändert. Home bekommt keine
neuen Touch-Ziele.

### 4.2 Zustände je Kachel

Die Rolle wird im Snapshot gesucht, nie über die Position bestimmt.

| Zustand der Rolle | Wert | Qualitätszeile | Grundlage |
|---|---|---|---|
| qualifiziert `Valid` mit Wert | Wert | leer | D1 (A) |
| qualifiziert `Stale` mit letztem Wert | letzter gültiger Wert | veraltet | **R1 / E2** |
| qualifiziert `Stale` ohne Wert | `--.- C` | veraltet | D1, D2 |
| qualifiziert `Failed` | `--.- C` | Fehler | D1 (B), D2 |
| `RawUnqualified`, frischer Rohwert | Rohwert | roh | **R1 / E2**, wie S10 |
| ohne Pipeline und ohne frischen Rohwert | `--.- C` | veraltet | Bestand (§2.2), D2 |
| `Valid` ohne Wert (nicht erwartet) | `--.- C` | `unavailable` | fail-closed |
| Rolle fehlt im Snapshot | `--.- C` | `unavailable` | wie `DiagnosticSensorRow` |

Jede nicht leere Qualitätszeile steht im Warnton mit Symbol (E3) und Text. Der Rollenname
steht in allen Zuständen. Das Symbol kommt als UTF-8-Konstante `"\xEF\x81\xB1"` aus dem
LVGL-freien Renderer (`fermentation_ui_renderer.hpp`) und steht vor dem Rohtext; der
LVGL-Renderer sichert per `static_assert` ab, dass sie `LV_SYMBOL_WARNING` entspricht. Die
Befehlsfolge bleibt damit gleich. Die bisherige Überschrift `Status` entfällt auf Home.

### 4.3 Kühlkörperzeile

`[Warnsymbol] <temperature-cooling>: <Qualitätslabel>`, Warnton, **ohne Temperaturwert**:

| Zustand `Cooling` | Zeile |
|---|---|
| qualifiziert `Valid` mit Wert | leer |
| qualifiziert `Stale` (mit oder ohne Wert), auch ohne Pipeline ohne frischen Rohwert | veraltet |
| qualifiziert `Failed` | Fehler |
| `RawUnqualified`, frischer Rohwert | leer |
| `Valid` ohne Wert oder Rolle fehlt | `unavailable` |

Die Zeile ist eine Ableitung aus der vorhandenen `TemperatureView`: keine Meldung, keine
Quittierung, keine Persistenz. Sie gilt mit und ohne aktiven Lauf. Der Home-Modus oben (etwa
„Eingeschraenkt“ nach thermischem Trip) und die Meldungsliste bleiben unverändert und
vorrangig; die Zeile ersetzt nichts davon. Kurze Übergänge (einzelner fehlender Messwert,
Zeit vor der ersten Probe) sind sichtbar, wie heute in der Kachel.

### 4.4 Eine sichtbare Projektion für Zeichnen und Render-Key

Zeichnen und Schlüssel nutzen dieselben beiden Funktionen im Renderer:

```cpp
// Allokationsfrei; von makeRepresentativeScreen() und dem Render-Key genutzt.
struct HomeSensorProjection {
    TemperatureText value{};         // leer bei der Kühlkörperzeile
    std::string_view qualityTextId;  // leer: keine Kennzeichnung, nie aus nullptr
    device_platform::ThemeToken tone{};
};
HomeSensorProjection homeTileProjection(const FermentationUiSnapshot&,
                                        FermentationTemperatureRole) noexcept;
HomeSensorProjection homeCoolingWarningProjection(
    const FermentationUiSnapshot&) noexcept;
```

Render-Key auf Home: Zeile 0 Schrank, Zeile 1 Produkt, Zeile 2 Kühlkörperzeile mit leerem
Wertfeld; `temperatureCount = 0` (kein Pager). Damit lösen reine Kühlkörperwerte,
Diagnosefelder und eine geänderte Reihenfolge im Snapshot keine Projektion aus; ein Wechsel
der Warnung löst eine aus. `ScreenRenderKey` behält seine Grösse.

Feste Struktur: Home erzeugt in jedem Zustand und jeder Sprache dieselbe Befehlsfolge (je
Kachel Fläche, Rollenname, Wert, Qualitätszeile; dazu die Kühlkörperzeile). Leere Zeilen sind
Rohtext `""`; ein leerer Textschlüssel würde sichtbar als Schlüssel aufgelöst. Die Anzahl der
Home-Inhaltsbefehle bleibt bei 13, `kMaximumDrawCommands` unverändert.

### 4.5 Taste „Meldungen“ (E1, Empfehlung A)

- Nur Tasten mit dem Textschlüssel `messages` (Status Taste 2, Technik Taste 4, Home im
  Wartezustand ohne eigene Aktion): Label `{x+4, y, 72, 18}` in Montserrat 12. Textanfang,
  Tastenfläche, Hitbox und Routing bleiben; alle anderen Tasten bleiben pixelgleich.
- Der Zeichenbefehl erhält ein Schriftmerkmal; `WidgetShape` vergleicht es mit, damit die
  Widget-Wiederverwendung korrekt bleibt. `sizeof(ScreenDrawCommand)` bestimmt die Schwelle
  des RAM-Gates und darf nicht wachsen. `WidgetShape` ist heute 10 B gross (104 Einträge); ein
  zusätzliches `bool` ergäbe 12 B und 208 B mehr Heap. Deshalb ersetzt ein gemeinsames
  Byte für Umbruch und Schrift das heutige `bool wrap`. Beide Grössen sichert ein
  `static_assert` (T222-08).
- `sdkconfig.defaults`: `CONFIG_LV_FONT_MONTSERRAT_12=y`. Standardschrift bleibt Montserrat 14.

### 4.6 Texte

Neu nach E4: ein Schlüssel für den Rollennamen der Schrankkachel in DE/EN/ES
(`kTextCount` 228 → 229). Alle übrigen Texte nutzen vorhandene Schlüssel. Das Warnsymbol ist
Teil der Zeichenausgabe, kein übersetzter Text.

### 4.7 Dokumentation

`LOCAL_UI.md` („Home“): Beispiel und der Punkt „Produkttemperatur oder klarer Status
`nicht angeschlossen`“ werden ersetzt durch: Schrank- und Produkttemperatur mit Rollenname;
ohne anzeigbaren Wert `--.- C` mit Qualitätszeile; ein eigener Zustand `nicht angeschlossen`
wird nicht gezeigt, solange die vorhandenen Zustände ihn nicht zuverlässig unterscheiden; ein
Fehler des Kühlkörperfühlers erscheint als Warnzeile ohne Wert. UI-13 und UI-14 bleiben
unverändert.

## 5. Umsetzungsschnitte

Eine Planfreigabe deckt C1 bis C3; zwischen den Schnitten ist keine weitere Freigabe nötig.

- **C1 – Home:** Projektion, Layout, Kühlkörperzeile, Render-Key, Rollentext;
  `main/fermentation_ui_renderer.{cpp,hpp}`, `fermentation_ui_text.cpp`; Tests T222-01 bis
  -07 und -09.
- **C2 – Taste „Meldungen“:** Schriftmerkmal im Zeichenbefehl und in
  `fermentation_ui_lvgl_renderer.cpp`, `sdkconfig.defaults`; T222-08.
- **C3 – Nachweise und Dokumentation:** Host-LVGL-Prüfung (T222-10), Builds (T222-11),
  `LOCAL_UI.md`, `ACCEPTANCE_TESTS.md` (Zeilen für #222, Gerätenachweis `NOT_RUN`),
  Evidence unter `docs/audits/`, `ROADMAP.md`.

Danach Builder-Self-Check und Halt für den Independent Review.

## 6. Tests und Nachweise

Die Zustandsfälle laufen über den echten Pfad Produzent → Anwendung → `uiSnapshot()` →
Bildschirmmodell, mit Qualitätskonfiguration (Trial-Fixtures), ohne (Release-Verhalten) und
mit unkonfigurierter Produktrolle.

| ID | Prüfung | Ort |
|---|---|---|
| T222-01 | Genau zwei Kacheln; Zuordnung über die Rolle bei vertauschter Reihenfolge und bei fehlendem Schrank, Produkt oder Kühlkörper | `test_temperature_display_validity` (`observe()` auf Rollen und neue Rechtecke umstellen) |
| T222-02 | Jede Zeile aus §4.2 je Rolle: Wert, Qualitätszeile, Warnton, Symbol; nie ein Rohwert bei qualifizierter Rolle | ebenda |
| T222-03 | DE/EN/ES: Rollennamen, alle Qualitätslabels, Kühlkörperzeilen; keine Überschrift `Status`; nirgends auf Home ein Kühlkörperwert | `test_home_labels_in_every_locale` erweitern |
| T222-04 | Jede Zeile aus §4.3, ohne aktiven Lauf, mit und ohne Qualitätskonfiguration | `test_temperature_display_validity` (Rig um Kühlkörperausfall erweitern) |
| T222-05 | Befehlsfolge (Art, Rechteck, Umbruch- und Schriftmerkmal, Anzahl) über alle Zustände und Sprachen identisch | ebenda |
| T222-06 | Render-Key: unveränderte Anzeige, reine Kühlkörperwertänderung und Diagnosefelder → keine Projektion, keine Allokation; Qualitätswechsel jeder der drei Zeilen → genau eine Aktualisierung; Grösse unverändert | `test_ui_steady_state_allocations` (Home-Schlüsseltest erweitern) |
| T222-07 | Home in allen Zuständen und Sprachen: keine überlappenden Texte, alles oberhalb y = 200, Kacheln oberhalb y = 128; keine neuen Touch-Ziele, Tasten-Ziele unverändert | `test_renderer_boundary` |
| T222-08 | `messages`-Taste auf Status und Technik mit Schriftmerkmal und Label 72; alle anderen Tasten und das Routing unverändert; `static_assert` für `sizeof(ScreenDrawCommand)` und `sizeof(WidgetShape)` | `test_renderer_boundary`, Renderer-Quellen |
| T222-09 | Textpakete vollständig (Anzahl 229, `test_local_touch_ui.cpp:2487`) | `test_local_touch_ui` |
| T222-10 | Host-LVGL mit den echten Fonts (S8a-Rezept mit `LV_CONF_SKIP`, zusätzlich `-DLV_FONT_MONTSERRAT_12=1` in C- und CXX-Flags): `lv_text_get_width` ≤ Rechteckbreite für alle Home-Texte (aus den Texttabellen gelesen, DE/EN/ES) und die Taste; Symbolkonstante gleich `LV_SYMBOL_WARNING`; Home Valid → Stale → Failed → Valid ohne `widget_rebuilds`; die sieben S8a-Prüfungen bestehen weiter; DE „Diagnose“ als Befund ausweisen | neues `docs/audits/issue222/replay-host-lvgl.py` nach dem S8a-Rezept; die S8a-Dateien bleiben unverändert |
| T222-11 | `esp32_bringup`, `esp32_release` und Trial-Build; erzeugte Konfiguration enthält Montserrat 12; Flash- und RAM-Vergleich zum Stand `fc326d0` | Build-Skripte, `build_report.py` |

Gezielte Native-Läufe umfassen die genannten Suites sowie `test_raw_temperature_display`,
`test_fermentation_ui_models` und `test_local_touch_ui`. Der vollständige Pre-Ready-Lauf
erfolgt erst nach Review und Owneranweisung.

## 7. Gates, Ressourcen, Risiken

- **Gerätenachweis separat und offen:** Home DE/EN/ES, Abziehen von Produkt- und
  Kühlkörperfühler, Taste „Meldungen“ auf Status und Technik, Lesbarkeit der kleineren
  Schrift. Jeder Flash braucht eine eigene, an den Image-Hash gebundene Ownerfreigabe;
  Gerätearbeiten und Sicherheitsbeurteilung bleiben bei einer qualifizierten erwachsenen
  Fachperson. Keine Aktoraktivierung, `ACTUATOR_RELEASE=NO`.
- **Ressourcen:** zusätzlicher Flash durch Montserrat 12 (Schätzung aus den Fonttabellen,
  Messung in T222-11; App rund 1,8 MB in einer Partition von `0x2F0000` Bytes). Kein neuer
  dynamischer Speicher im unveränderten Zustand; keine neuen Felder im Render-Key.
- **Risiko Lesbarkeit:** Montserrat 12 auf dem Panel ist digital nicht beurteilbar; Rückfall
  ist E1-B oder -C als Planrevision.
- **Risiko Breite ohne Reserve:** „Nicht verfuegbar“ mit Symbol füllt die Qualitätszeile
  vollständig (144 px); der Zustand tritt im Produktpfad nicht auf, T222-10 prüft ihn.
- **Beobachtung ausserhalb des Scopes:** Der feste Text „Meldungen“ auf Home steht immer im
  Warnton, auch ohne Meldung; UI-14 (Warnungszusammenfassung auf Home) ist damit nicht
  umgesetzt. Keine Änderung in #222.
