# Issue #222 – Home: Schrank und Produkt, Kühlkörperwarnung, vollständige untere Tasten (Plan, Revision 3)

Status: **Planrevision zur Ownerfreigabe der exakten Plan-SHA.** Die Entscheidungen E1 bis E7
sind eingearbeitet; E6 erweitert den Scope auf alle unteren Tasten, E7 (nach dem Gerätelauf
HW-222-01, 2026-12-06) auf alle festen Texte aller Seiten. Revision 2 (SHA `2e9b1a1`, O1 bis O3
angenommen) ist umgesetzt (C1 bis C3, Review `PASS`); diese Revision ergänzt nur C4 (§4.8)
und beschreibt den Gerätenachweis neu. Offen ist nur O4 (§3.2), das der Owner ausdrücklich
entscheidet (die Freigabe der SHA allein entscheidet O4 nicht). Keine Implementierung von C4
ohne Freigabe. `ACTUATOR_RELEASE=NO`.

## 0. Kontextbaseline und Quellen

```text
CONTEXT_BASELINE_BRANCH: main
CONTEXT_BASELINE_SHA: fc326d0bcbbc2a22b8a306a2f3dc5552912ac0aa   (Merge PR #221)
CONTEXT_HEAD_SHA: 90f75c8                                         (Umsetzung C1 bis C3, Rev. 2 freigegeben)
CONTEXT_PLAN_SHA: 2e9b1a19962c4b05bbfa484b8558790e10cd6b7f       (Rev. 2, freigegeben; Rev. 3 wartet auf Freigabe)
CONTEXT_REFRESH_MODE: INCREMENTAL
CONTEXT_DELTA: Gerätelauf HW-222-01 (2026-12-06): abgeschnittener fester Text auf der
               WLAN-Seite (DE); Inventar aller festen Texte (Seiten x Zustände x DE/EN/ES)
               gegen die Glyphentabellen von LVGL 9.6.0; Renderer-Rechtecke
SOURCE_OF_TRUTH_CONFLICT: NONE (LOCAL_UI.md ist für C1 bis C3 nachgeführt; die Regel für feste
                         Texte aus E7 wird erst mit C4 nachgeführt)
```

Quellen: [Issue #222](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/222),
Planungsauftrag und Planänderungsauftrag nach Workshop (2026-12-05), Ownerentscheid E7 im
Chat (2026-12-06), [Gerätelauf 1](../audits/issue222/HW222_ABNAHME.md),
[LOCAL_UI](../LOCAL_UI.md),
[DEVICE_UI_ARCHITECTURE_DECISIONS](../DEVICE_UI_ARCHITECTURE_DECISIONS.md) (UI-13, UI-14),
[Plan zu PR #221](r1-sensor-display-and-control-trial-plan.md) (S8a: Render-Trigger und
persistente Widgets; S10: kein ungültiger Wert ohne Warnung),
[ADR-013](../ADR-013_REUSABLE_DEVICE_PLATFORM.md),
[CI_AND_QUALITY_GATES](../CI_AND_QUALITY_GATES.md). Zeilenangaben beziehen sich auf `fc326d0`.

## 1. Ziel und Nicht-Ziele

Ziel:

1. Home zeigt genau zwei gleich grosse Kacheln für `CabinetAir` und `Product` mit Rollenname,
   Zuordnung über die Rolle.
2. Eine Störung des Kühlkörperfühlers erscheint auf Home als Warnzeile ohne Temperaturwert.
3. **Alle Beschriftungen der vier unteren Tasten** sind auf allen lokalen Seiten und Zuständen
   in DE, EN und ES vollständig lesbar.
4. **Alle festen Texte aller lokalen Seiten und Zustände** (Titel, Zeilen, Werte, Hinweise,
   Tastaturtasten, Overlay) sind in DE/EN/ES vollständig sichtbar (E7).
5. `LOCAL_UI.md` und Issue #222 beschreiben diesen Umfang.

Nicht-Ziele: Änderungen an Sensorqualität, Regelung, Safety, Interlock, Persistenz, Web,
Meldungsmodell, Diagnoseinhalten, Hitboxen, Navigation, Routing, Enabled-Logik,
Bestätigungsschritten oder Aktionen; Wortlaut der Texte (E7 ändert nur Schrift, Umbruch und
Rechtecke, keinen Text); die Trunkierung freigegebener Nutzerdaten am Feldende (Programmname,
Gerätename, SSID, Passwort; ihre feste Beschriftung und Präfixe wie „Passwort: “ sind prüfpflichtig);
Layoutframework, weiteres Fontpaket, Lauftext, Scrollen, Auslassungszeichen oder
Abschneiden; eine allgemeine Speicheroptimierung; Gerätearbeiten, Flash oder
Aktorfreigabe. C0 aus PR #221 wird nicht neu eröffnet.

## 2. Verifizierte Ausgangslage

### 2.1 Home

`main/fermentation_ui_renderer.cpp:864` zeichnet bis zu drei Kacheln nach Position im
Snapshot (`x = 8 + i*104`, 96 × 48 px, y = 68) mit Überschrift `status` bzw. Qualitätslabel
(`homeTileHeadingId`, Zeile 389) und Wert, ohne Rollennamen. Der Render-Key
(`fillTemperatureRenderKey`, Zeile 1850) bildet dieselben Zeilen positionsweise ab. Zwischen
y = 146 und den Tasten (y = 200) ist Home frei.

### 2.2 Herkunft der Anzeigezustände

`fermentation_application.cpp:1767`: mit Qualitätspipeline Basis `Qualified`, Wert gefiltert,
sonst korrigiert, nie roh; ohne Pipeline mit frischem Rohwert (höchstens 5000 ms)
`RawUnqualified`; sonst `Qualified` ohne Wert mit Standard-Snapshot (`Stale`). Im Produktstand
ohne Qualitätskonfiguration (`app_main.cpp:627`) erscheint ein abgezogener Fühler deshalb als
`veraltet`, ein angeschlossener dauerhaft als `roh`.

### 2.3 Kein vorhandener Meldungspfad für den Kühlkörper

Die Meldungsliste übernimmt nur `RunCommandState::messages`
(`fermentation_ui_projector.cpp:192`); `MessageCode` (`run_commands.hpp:235`) und
`ProcessMessage` (`process_state_machine.hpp:151`) kennen keinen Sensorfehler.
`FaultEntered` entsteht nur über `ProcessSignals::criticalFault`
(`process_state_machine.cpp:1047`), das kein Produktionscode setzt. Ein thermischer Trip
(`fermentation_application.cpp:2882`) braucht konfigurierte Grenzen, die es nur im Trial-Image
gibt. Der Text `messages` auf Home ist fest gezeichnet. Ohne die dritte Kachel braucht Home
deshalb eine reine Präsentationszeile (§4.3).

### 2.4 Untere Tasten

Die vier Tasten sind 80 × 40 px (y = 200). Die Beschriftung ist heute eine abgeschnittene
Zeile in Montserrat 14: Label 68 px bei `x+4`, auf der Netzwerkseite 76 px bei `x+2`
(`fermentation_ui_renderer.cpp:1712`). Alle Belegungen laufen über
`FermentationTouchWorkspace::setSlot`; jede Seite ausser Home beginnt mit
`back | up | down | status` und überschreibt einzelne Tasten.

| Seite / Zustand | Taste 1 | Taste 2 | Taste 3 | Taste 4 |
|---|---|---|---|---|
| Home Standby | start | programs | status | settings |
| Home Lauf | stop | programs | details | status |
| Home Warten | continue bzw. messages | programs | details | status |
| Home Abschluss | ok | programs | details | status |
| Home Recovery | resume-fallback / factory-reset\* / recovery | programs\* | status | service (aus) |
| Home Eingeschränkt | factory-reset\* / recovery\* | programs\* | status | service (aus) |
| Home nicht verfügbar | unavailable (aus) | programs (aus) | status | service (aus) |
| Programmliste | home | up\* | down\* | manual / new / status |
| Programmübersicht | back | edit | confirm\* | reset / status |
| Werteingabe | cancel | backspace\* | clear\* | ok\* |
| Programmaktionen | back | edit\* | copy\* | new |
| Programmeditor | back / discard | reset\* | delete\* | save\* |
| Löschen, Stufe 1 | back | confirm\* | cancel | status |
| Löschen, Stufe 2 | back | cancel | status | delete\* |
| Manuell, Auswahl | back | manual-holding | manual-timed | status |
| Manuell halten / Zeitlauf | back | cancel | confirm (aus) | status |
| Laufdetails | stop | programs | technical | status |
| STOP-Dialog | back | stop-turn-off | stop-and-cool (aus) | status |
| Technik | back | up\* | down\* | messages |
| Meldungen | back | up\* | down\* | details\* |
| Meldungsdetail | back | acknowledge\* | mute\* | continue / fault-reset\* |
| Abschlussseite | back | details | ok | cool-now (aus) |
| Status | back | messages | diagnostics | technical |
| Diagnose | back | up\* | down\* | service |
| Service | back | sign-out / pin | factory-reset\* / status | recovery\* |
| PIN | back | cancel | confirm\* | forgot-pin\* |
| Recovery-Seite | back | resume-fallback\* | status | diagnostics |
| Werksreset (je Stufe) | back / cancel / ok | up (aus) / factory-reset-hold | down (aus) / continue / confirm | status |
| Einstellungen | back | up\* | down\* | status |
| Texteingabe | cancel | kbd-lower / -upper / -digits / -symbols | backspace\* | ok\* |
| Sprache | back | network | clock | status |
| Netzwerk | back | network-ap-only\* | network-home-wifi\* | network-reconfigure\* |
| Web-Setup | back | web-access-open\* | down (aus) | status |
| Uhrzeit | back | language | network | status |

`*` je nach Zustand aktiv oder deaktiviert; `(aus)` stets deaktiviert. Der Platz „Home
Warten“ ohne Produkteinlegen nutzt `primaryAction`, das kein Produktionscode setzt; dort
erscheint `messages`. Erreichbar sind damit die 55 Textschlüssel aus den
`setSlot`-Literalen, den vier Tastaturmodi und diesem Ersatztext.

### 2.5 Platzverhältnisse

Planungsnachweis aus den Glyphentabellen von LVGL 9.6.0:
[Skript](../audits/issue222/measure-label-widths.py),
[Ergebnis](../audits/issue222/measure-label-widths.result.txt). Der Umbruch ist dort
angenähert; den Darstellungsnachweis führt erst T222-10 mit gebautem LVGL. Zeilenhöhe
16 px (Montserrat 14) bzw. 15 px (Montserrat 12). Der Font enthält ASCII und LVGL-Symbole,
keine Umlaute.

Mit den heutigen Texten passen von 165 Kombinationen (55 Schlüssel, drei Sprachen) bei 76 px
Textbreite 117 einzeilig in Montserrat 14, 23 zweizeilig in Montserrat 14, 12 einzeilig und
6 zweizeilig in Montserrat 12; **7 passen gar nicht** (`recovery` DE/ES, `reset` DE,
`manual-holding` ES, `stop-turn-off` DE, `acknowledge` EN, `mute` DE). Ausserdem tragen in ES
verschiedene Aktionen denselben Text: „Confirmar“ (Bestätigen und Quittieren),
„Restablecer“ (Werksreset und Zurücksetzen), „Ajustes“ (Einstellungen und WLAN-Setup).

### 2.6 Feste Texte ausserhalb der Tasten (Befund aus Gerätelauf 1)

Im Gerätelauf (Image `9ac9fc8`) fiel auf der WLAN-Seite in Deutsch ein abgeschnittener Text
auf. Ein Inventar aller Textbefehle des Bildschirmmodells mit den echten Textpaketen gegen die
Vorschubbreiten von Montserrat 14 (Planungsanalyse, 894 verschiedene Textbefehle) ergibt diese
festen Texte, die breiter sind als ihr Rechteck. Durchlaufen wurden alle Seiten und
Seitenzustände, alle 15 `ProcessState`, alle 7 `RecoveryViewMode`, alle `FactoryResetOutcome`,
alle `ResetCause` und alle 7 `MessageCode` je Sprache; Schlüssel, die der Renderer an keiner
Stelle zeichnet (z. B. `network-browser-setup`), sind ausgenommen. Einzeilige Rechtecke sind
18 px hoch (eine Zeile). Zeilen mit Umbruch (SSID, Passwort) sind bewusst mehrzeilig; ihre
Höhe lässt sich nur mit dem echten LVGL-Umbruch prüfen (T222-13), nicht mit der Näherung der
Planung. Randfälle von 1 bis 2 px (Vorschub, nicht Tinte) klärt ebenfalls erst T222-13.

| Seite / Zustand | Text (Sprache) | Rechteck | M14 / M12 (px) |
|---|---|---|---|
| Löschbestätigung (beide Stufen), Overlay-Warnung | „Wiederherstellung nur durch Werksreset“ (DE) | 240 × 18 | 303 / 245 |
| ebenda | „Restaurar solo mediante restablecimiento de fabrica“ (ES) | 240 × 18 | 382 / 315 |
| WLAN, ohne Zugangsdaten | „Zugangsdaten nicht verfuegbar“ (DE) | 184 × 18 | 234 / 191 |
| ebenda | „Datos de acceso no disponibles“ (ES) | 184 × 18 | 229 / 189 |
| Diagnose, Zeile „Zustand“, Prozesszustand und nicht bereit | „Anwendung nicht bereit“ (DE) | 160 × 18 | 180 / 147 |
| ebenda | „Wiederanlauf-Pruefung“ (DE), „Evaluando recuperacion“ (ES), „Mantenimiento manual“ (ES) | 160 × 18 | 174 / 141; 177 / 147; 172 / 142 |
| Technik, Zeilenname | „Aire del armario“ (ES) | 112 × 18 | 116 / 96 |
| Titel Programmaktionen | „Acciones de recetas“ (ES) | 144 × 18 | 145 / 120 |
| Titel Meldungsdetail | „Detalle del mensaje“ (ES) | 144 × 18 | 145 / 117 |
| Titel Werteingabe | „Temp. objetivo“ (ES) | 104 × 18 | 106 / 89 |
| Titel Texteingabe (Gerätename) | „Geraetename“ (DE) / „Device name“ (EN) / „Nombre equipo“ (ES) | 84 × 18 | 100 / 82; 95 / 79; 116 / 96 |
| Tastatur, Taste „Leeren“ | „Leeren“ (DE) / „Limpiar“ (ES) | 50 × 18 | 51 / 41; 55 / 46 |

Der Bestätigungs-Overlay zeichnet ausserdem den festen englischen Rohtext `cancel  confirm`
(passt in der Breite, Beobachtung §7).

## 3. Entscheidungen

### 3.1 Ownerentscheide (entschieden)

| Nr. | Entscheidung |
|---|---|
| D1–D3 | Rollenname und Temperatur im Normalzustand; `--.- C` als Platzhalter; Kühlkörperfehler bleibt auf Home sichtbar, ohne neue Persistenz oder Safety-Logik |
| E1 | Montserrat 12 als zusätzliche, gezielt eingesetzte Tastenschrift; Standard bleibt Montserrat 14; „Meldungen“ vollständig |
| E2 | Qualitätssemantik unverändert: `Valid` nur Rolle und Temperatur; `Stale` letzter gültiger Wert mit `veraltet` (ohne Wert `--.- C`); `Failed` `--.- C` mit `Fehler`; frischer Rohwert mit `roh`; kein Rohwert-Rückfall bei qualifizierten Rollen. Im heutigen Produktstand tragen beide Kacheln bis #35 dauerhaft `roh` (§2.2), zusammen mit E3 also mit Warnsymbol im Warnton |
| E3 | Warnsymbol und Text in Qualitäts- und Warnzeile, vorhandenes LVGL-Symbol, nichts abgeschnitten |
| E4 | Home-Rollenname „Schrank“ / „Cabinet“ / „Armario“, Produkt wie bisher; andere Seiten unverändert |
| E5 | Kühlkörperwarnzeile „[Symbol] Kuehlkoerper: …“ in DE/EN/ES bei `Stale`, `Failed` oder nicht verfügbar; leer bei gültigem Wert oder frischem Rohwert; kein Temperaturwert |
| E6 | **Scopeerweiterung:** alle unteren Tasten aller Seiten und Zustände in DE/EN/ES; kein separates Follow-up |
| E7 | **Scopeerweiterung (Owner, 2026-12-06, nach Gerätelauf):** alle festen Texte aller Seiten und Zustände in DE/EN/ES vollständig sichtbar, unabhängig davon, ob sie zu einer Taste gehören; kein Follow-up. Der Plan wird erweitert und genau das nach der Anpassung am Gerät erneut geprüft |

Mit E1–E5 bleibt kein UI-13-Konflikt für die neuen Zeilen: Farbe, Symbol und Text passen
vollständig (§2.5, T222-10).

### 3.2 Zur Entscheidung vorgelegt

| Nr. | Taste | Empfehlung | Alternativen und Folge |
|---|---|---|---|
| **O1** | STOP-Dialog DE, beide Tasten nebeneinander: `stop-turn-off` „Stoppen und ausschalten“ (passt nicht) und `stop-and-cool` „Stoppen und kuehlen“; der Dialog enthält keinen weiteren Text mit der vollen Bedeutung | **Als Paar „Stop und ausschalten“** (Montserrat 12, „Stop und / ausschalten“ 55/73 px) **und „Stop und kuehlen“** (Montserrat 14, „Stop und / kuehlen“ 68/61 px). Die Verben bleiben vollständig; „Stop“ ist der Begriff der STOP-Taste und des Dialogtitels | Paar „Stoppen und aus“ / „Stoppen und kuehlen“ (Montserrat 14 bzw. 12): verkürzt „ausschalten“. Wortlaut beider unverändert: Montserrat 12 mit „Stoppen und / ausschalten“ 78/73 px und „Stoppen und / kuehlen“; dafür gemeinsame Textbreite 78 (1 px Einzug je Seite, 2 px zwischen benachbarten Texten) und null Reserve |
| **O2** | DE `reset` „Zuruecksetzen“ (passt nicht) | **„Reset“**, wie in EN | „Zurueck-setzen“ (65/48 px) erhält das Wort, stellt aber „Zurueck-“ in dieselbe Tastenzeile wie die Taste „Zurueck“ (Programmübersicht, Programmeditor) und lädt zur Verwechslung ein |
| **O3** | ES: gleiche Texte für verschiedene Aktionen und ein zu langer Text | `acknowledge` **„Enterado“** statt „Confirmar“ (UI-13 trennt Quittieren und Bestätigen); `factory-reset` **„Reset fabrica“** statt „Restablecer“ (sonst gleich wie das Zurücksetzen von Werten; auch Seitentitel); `manual-holding` **„Mantener manual“** statt „Mantenimiento manual“ (passt nicht; auch Seitentitel) | „Reconocer“ (Montserrat 12) bzw. „Borrar todo“; Beibehaltung der heutigen Texte lässt die Doppelbelegungen bestehen. „Ajustes“ (Einstellungen und WLAN-Setup) bleibt in diesem Plan unverändert; Alternative „Config. WiFi“ |

| **O4** | Bestätigungs-Overlay beim Programmlöschen (nur bei Programmen des Werkskatalogs, beide Stufen): der feste englische Rohtext `cancel  confirm` in jeder Sprache. Er ist keine bedienbare Aktion; die Tastenleisten unterscheiden sich (Stufe 1: Zurück, Bestätigen, Abbrechen, Status; Stufe 2: Zurück, Abbrechen, Status, Löschen), der Text suggeriert in Stufe 2 eine nicht vorhandene Bestätigen-Taste (`fermentation_touch_workspace.cpp:1520`) | **Entfernen** (Empfehlung des Reviews; am Code geprüft). Warnung und Tastenleisten bleiben vollständig, der Löschablauf ändert sich nicht. Bei Annahme beschränkt sich das Overlay auf die Warnung (§4.8, Variante O4) und beide Stufen werden digital geprüft | **Unverändert lassen** (Rohtext bleibt, in DE/EN/ES englisch, Breite passt); **lokalisieren** mit den vorhandenen Schlüsseln `cancel` und `confirm` (keine neuen Texte, aber die Fehlsuggestion in Stufe 2 bleibt). **Ausdrückliche Ownerentscheidung nötig; bis dahin wird die Basisvariante von §4.8 (Rohtext bleibt) geplant und nichts am Rohtext umgesetzt** |

Mit der Planfreigabe gelten ausserdem diese Trennungen ohne Wortänderung: DE
„Wieder-herstellung“ und „Stumm-schalten“, EN „Acknowl-edge“, ES „Recupe-racion“.

Die Freigabe der Plan-SHA ohne weitere Angabe gilt für die Empfehlungen zu O1 bis O3 (mit
Rev. 2 entschieden und umgesetzt). **O4 wird nicht durch die Freigabe der SHA entschieden**;
der Owner nennt die gewählte Variante ausdrücklich, danach wird §4.8 konsolidiert, falls sie
von der Basisvariante abweicht. Wählt
der Owner eine Alternative, wird der Plan vor der Umsetzung konsolidiert und mit neuer SHA
vorgelegt.

## 4. Entwurf

### 4.1 Geometrie auf Home

| Element | Schrank | Produkt |
|---|---|---|
| Kachelfläche | `{8, 62, 148, 62}` | `{164, 62, 148, 62}` |
| Rollenname | `{12, 66, 140, 18}` | `{168, 66, 140, 18}` |
| Wert | `{12, 84, 140, 18}` | `{168, 84, 140, 18}` |
| Qualitätszeile | `{9, 102, 146, 18}` | `{165, 102, 146, 18}` |

Breiteste Qualitätszeile mit Symbol: „Nicht verfuegbar“ 144 px. Die Textzeile bei y = 128
bleibt (Kachelunterkante 124). Die Kühlkörperzeile liegt bei `{8, 152, 304, 18}` (breiteste
251 px). Keine neuen Touch-Ziele.

### 4.2 Zustände je Kachel

Die Rolle wird im Snapshot gesucht, nie über die Position bestimmt.

| Zustand der Rolle | Wert | Qualitätszeile |
|---|---|---|
| qualifiziert `Valid` mit Wert | Wert | leer |
| qualifiziert `Stale` mit letztem Wert | letzter gültiger Wert | veraltet |
| qualifiziert `Stale` ohne Wert | `--.- C` | veraltet |
| qualifiziert `Failed` | `--.- C` | Fehler |
| frischer `RawUnqualified` | Rohwert | roh |
| ohne Pipeline und ohne frischen Rohwert | `--.- C` | veraltet (§2.2) |
| `Valid` ohne Wert (nicht erwartet) | `--.- C` | `unavailable` |
| Rolle fehlt | `--.- C` | `unavailable` |

Jede nicht leere Zeile: Warnton, Warnsymbol, Text. Der Rollenname steht immer; die bisherige
Überschrift `Status` entfällt.

### 4.3 Kühlkörperwarnzeile

`[Symbol] <home-heatsink>: <Qualitätslabel>`, Warnton, ohne Temperaturwert:

| Zustand `Cooling` | Zeile |
|---|---|
| qualifiziert `Valid` mit Wert; frischer `RawUnqualified` | leer |
| `Stale` (mit oder ohne Wert), auch ohne Pipeline ohne frischen Rohwert | veraltet |
| `Failed` | Fehler |
| `Valid` ohne Wert oder Rolle fehlt | `unavailable` |

Reine Ableitung aus der `TemperatureView`: keine Meldung, Quittierung oder Persistenz, mit und
ohne aktiven Lauf, nach Wiederkehr wieder leer. Home-Modus (oben) und Meldungsliste bleiben
unverändert und vorrangig; die Zeile liegt in freier Fläche und verdrängt nichts. Kurze
Übergänge sind sichtbar wie heute in der Kachel.

Das Warnsymbol ist eine UTF-8-Konstante `"\xEF\x81\xB1"` im LVGL-freien Renderer
(`fermentation_ui_renderer.hpp`), die dem Rohtext vorangestellt wird; der LVGL-Renderer
sichert per `static_assert` ab, dass sie `LV_SYMBOL_WARNING` entspricht.

### 4.4 Eine sichtbare Projektion für Zeichnen und Render-Key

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

Render-Key auf Home: Zeile 0 Schrank, Zeile 1 Produkt, Zeile 2 Kühlkörperwarnung mit leerem
Wertfeld; `temperatureCount = 0`. Reine Kühlkörperwerte, Diagnosefelder und eine andere
Reihenfolge im Snapshot lösen keine Projektion aus; ein Warnzustandswechsel schon.
`ScreenRenderKey` behält seine Grösse.

Feste Struktur: Home erzeugt in jedem Zustand und jeder Sprache dieselbe Befehlsfolge (13
Inhaltsbefehle wie heute). Leere Zeilen sind Rohtext `""`; ein leerer Textschlüssel würde
sichtbar als Schlüssel aufgelöst. Warnwechsel sind damit Teilupdates.

### 4.5 Untere Tasten: eine gemeinsame Regel

**Modell (`fermentation_ui_renderer.cpp`, LVGL-frei):** jede Tastenbeschriftung wird als neue
Befehlsart `ScreenDrawKind::SlotLabel` mit festem Rechteck `{x+2, 203, 76, 34}` und Umbruch
erzeugt. Die Sonderbreite der Netzwerkseite entfällt. Tastenflächen, Press-Feedback, Hitboxen,
Routing und Aktionen bleiben.

**LVGL-Renderer:** nur wenn sich der Text eines `SlotLabel` ändert (und beim Anlegen):

1. Montserrat 14, wenn jedes Wort in 76 px passt und `lv_text_get_size` höchstens zwei
   Zeilen ergibt;
2. sonst Montserrat 12;
3. senkrechter Einzug `pad_top = (32 − Texthöhe) / 2`, linksbündig wie heute. Eine Zeile in
   Montserrat 14 steht damit an der heutigen Höhe (y = 211); zwei Zeilen belegen 32 px.

Schrift und `pad_top` werden beim Anlegen des Labels gesetzt, danach nur bei geändertem Wert.
Es gibt keinen Textersatz zur Laufzeit und keine zweite Metrik im Produktcode; dass jeder
erreichbare Text nach dieser Regel passt, beweist T222-10.

**Widget-Form:** die Befehlsart, das feste Rechteck und der Umbruch bilden die Form; Schrift
und Einzug sind Laufzeitstil wie die Farbe. Ein Textwechsel mit anderer Zeilenzahl (etwa
`start` → `stop`) baut keinen Widgetbaum neu. `ScreenDrawCommand`, `WidgetShape` und der
Render-Key wachsen nicht; die RAM-Schwellen bleiben.

`sdkconfig.defaults`: `CONFIG_LV_FONT_MONTSERRAT_12=y`; Standardschrift bleibt Montserrat 14.

### 4.6 Darstellung je Beschriftung

Nur Schlüssel, die nicht in allen Sprachen einzeilig in Montserrat 14 stehen oder einen neuen
Text erhalten (mit den Empfehlungen zu O1–O3). Angabe: Zeilen · Schrift · Zeilenbreiten in px
bei 76 px. Die übrigen 32 Schlüssel stehen in allen Sprachen unverändert einzeilig in
Montserrat 14.

| Schlüssel | DE | EN | ES |
|---|---|---|---|
| `messages` | Meldungen · M12 · 68 | Messages · M14 · 70 | Mensajes · M14 · 67 |
| `resume-fallback` | Fallback / fortsetzen · M14 · 60/74 | Resume / fallback · M14 · 60/56 | Reanudar / respaldo · M14 · 70/63 |
| `factory-reset` | Werksreset · M12 · 68 | Factory / reset · M14 · 54/37 | Reset / fabrica · M14 · 41/49 **neu** |
| `recovery` (Taste) | Wieder- / herstellung · M12 · 48/68 **neu** | Recovery · M14 · 67 | Recupe- / racion · M14 · 61/45 **neu** |
| `unavailable` | Nicht / verfuegbar · M12 · 33/66 | Unavailable · M12 · 70 | No / disponible · M12 · 18/62 |
| `edit` | Bearbeiten · M12 · 66 | Edit · M14 · 29 | Editar · M14 · 43 |
| `confirm` | Bestaetigen · M12 · 72 | Confirm · M14 · 60 | Confirmar · M14 · 74 |
| `reset` | Reset · M14 · 41 **neu** | Reset · M14 · 41 | Restablecer · M12 · 71 |
| `cancel` | Abbrechen · M12 · 67 | Cancel · M14 · 49 | Cancelar · M14 · 63 |
| `manual-holding` | Manuelles / Halten · M14 · 74/48 | Manual / holding · M14 · 53/57 | Mantener / manual · M14 · 71/55 **neu** |
| `manual-timed` | Manueller / Zeitlauf · M14 · 73/55 | Manual / timed · M14 · 53/44 | Tiempo / manual · M14 · 55/55 |
| `stop-turn-off` | Stop und / ausschalten · M12 · 55/73 **neu** | Stop and / turn off · M14 · 66/55 | Detener y / apagar · M14 · 73/50 |
| `stop-and-cool` | Stop und / kuehlen · M14 · 68/61 **neu** | Stop and / cool · M14 · 66/30 | Detener y / enfriar · M14 · 73/49 |
| `acknowledge` | Quittieren · M14 · 76 | Acknowl- / edge · M14 · 68/38 **neu** | Enterado · M14 · 67 **neu** |
| `mute` | Stumm- / schalten · M14 · 60/62 **neu** | Mute · M14 · 38 | Silenciar · M14 · 62 |
| `fault-reset` | Fehlerreset · M12 · 67 | Reset / fault · M14 · 41/33 | Restablecer / fallo · M12 · 71/25 |
| `cool-now` | Jetzt / kuehlen · M14 · 35/61 | Cool now · M14 · 68 | Enfriar / ahora · M14 · 49/41 |
| `diagnostics` | Diagnose · M14 · 69 | Diagnostics · M12 · 71 | Diagnostico · M12 · 73 |
| `sign-out` | Abmelden · M12 · 63 | Sign out · M14 · 62 | Cerrar / sesion · M14 · 45/46 |
| `forgot-pin` | PIN / vergessen? · M12 · 23/68 | PIN / forgotten? · M12 · 23/65 | PIN / olvidado? · M14 · 25/69 |
| `network-home-wifi` | Heimnetz · M14 · 71 | Home / WiFi · M14 · 44/33 | WiFi casa · M14 · 68 |
| `network-reconfigure` | Setup · M14 · 44 | WiFi / setup · M14 · 33/42 | Ajustes · M14 · 53 |
| `web-access-open` | Web- / Setup · M14 · 39/44 | Web / setup · M14 · 34/42 | Config. / web · M14 · 52/31 |

### 4.7 Texte

- Neue Schlüssel in DE/EN/ES: `home-role-cabinet` (Schrank / Cabinet / Armario),
  `home-heatsink` (Kuehlkoerper / Heatsink / Disipador), `slot-recovery`
  (Wieder-herstellung / Recovery / Recupe-racion). `kTextCount` 228 → 231.
- `slot-recovery` ersetzt `recovery` nur als Tastenschlüssel (drei `setSlot`-Stellen);
  Seitentitel, Route und Home-Modus behalten `recovery` ohne Trennstrich.
- Geänderte Werte vorhandener Schlüssel: `stop-turn-off` und `stop-and-cool` DE (O1), `reset` DE (O2),
  `acknowledge` ES, `factory-reset` ES, `manual-holding` ES (O3), `acknowledge` EN,
  `mute` DE. `factory-reset` und `manual-holding` sind auch Seitentitel; die neuen Texte
  gelten dort mit.
- Die Weboberfläche hat eigene Texttabellen und liest diese Pakete nicht; sie bleibt
  unverändert.

### 4.8 Feste Texte ausserhalb der Tasten (E7, C4)

**Regel.** Ein fester Text, der in Montserrat 14 nicht vollständig in sein Rechteck passt,
erhält die Anpassung wie die Tastenbeschriftung (§4.5), jedoch an seinem Rechteck: gewählt
wird Montserrat 14, wenn jedes Wort in die Rechteckbreite passt und der Text in die
Rechteckhöhe (Zeilenzahl = Höhe / 16, mindestens 1), sonst Montserrat 12. Oben ausgerichtet,
kein senkrechter Einzug. Das ändert keinen Wortlaut. Texte, die heute passen, behalten
Montserrat 14 und ihre Gestalt.

**Mechanismus.** Neue Befehlsart `ScreenDrawKind::FittedText` (Text mit festem Rechteck und
Umbruch); der LVGL-Renderer teilt die Anpassungsfunktion mit `SlotLabel` (Breite und
Zeilenzahl als Parameter, `fitSlotLabel` wird zu einer gemeinsamen Funktion mit dem Einzug als
Eigenschaft der Taste). `ScreenDrawCommand`, `WidgetShape` und der Render-Key wachsen nicht
(nur ein weiterer Enum-Wert); gemessen wird nur bei geändertem Text. Jede Stelle in `main/`
und `test/`, die nach `kind == ScreenDrawKind::Text` filtert, nimmt `FittedText` auf oder
schliesst ihn bewusst aus (wie bei `SlotLabel`).

**Anwendung (nur diese Stellen; alle übrigen Texte bleiben `Text`).**

| Stelle | Änderung |
|---|---|
| Overlay-Warnung der Löschbestätigung (DE, ES; beide Stufen) | **Basisvariante (Rohtext bleibt):** `FittedText` `{40, 138, 240, 34}` statt `{40, 154, 240, 18}` (zwei Zeilen Montserrat 14: „Wiederherstellung nur / durch Werksreset“, „Restaurar solo mediante / restablecimiento de fabrica“); der Rahmen wächst nach oben von `{32, 148, 256, 44}` auf `{32, 132, 256, 60}`, Unterkante 192 und Hinweiszeile `{40, 174, …}` bleiben. **Variante O4 (Rohtext entfällt, nur nach Ownerentscheidung):** Rahmen `{32, 146, 256, 46}`, `FittedText` `{40, 152, 240, 34}`, keine Hinweiszeile; Unterkante 192. Die Zeichenreihenfolge (Rahmen, Warnung, [Hinweis], dann Tastenleiste), die Tastenleisten und alle Hitboxen bleiben |
| WLAN ohne Zugangsdaten | `FittedText` `{8, 68, 184, 34}`: zwei Zeilen („Zugangsdaten / nicht verfuegbar“; ES „Datos de acceso / no disponibles“); darunter ist in diesem Zustand nichts |
| Diagnose, Wert der Zeile „Zustand“ | `FittedText` mit unverändertem Rechteck `{148, 155, 160, 18}`: einzeilig Montserrat 12 (142 bis 147 px); die Zeilengeometrie der Diagnose bleibt unberührt |
| Technik, Zeilenname | `FittedText` `{12, y, 112, 18}`: „Aire del armario“ in Montserrat 12 |
| Titel (alle Seiten) | `FittedText` mit unverändertem Rechteck: „Acciones de recetas“, „Detalle del mensaje“, „Temp. objetivo“ (ES) in Montserrat 12 |
| Titel und Wertfeld der Texteingabe | Wertfeld von `{96, 40, 216, 18}` auf `{112, 40, 200, 18}`, Titel auf `{8, 40, 100, 18}` (nur `TextEdit`; PIN-Seite unverändert 84 px): „Nombre equipo“ in Montserrat 12 (96 px) passt. Der Gerätename kann ohnehin länger sein als das Feld und wird wie bisher am Feldende abgeschnitten (Nutzerdaten, ausgenommen) |
| Tastatur, Taste „Leeren“ / „Limpiar“ | `FittedText` mit unverändertem Rechteck `{12, y, 50, 18}`: Montserrat 12 (41 / 46 px) |

Die genaue Liste ist das Ergebnis von T222-13 (Inventar), nicht diese Tabelle: findet der
Nachweis weitere Texte, die nicht passen, bekommen sie dieselbe Regel; fände er einen Text,
den die Regel nicht rettet (auch nicht in Montserrat 12), wird er als Planrevision vorgelegt,
nicht abgeschnitten.

## 5. Umsetzungsschnitte

Die Freigabe von Rev. 2 deckte C1 bis C3 (umgesetzt); die Freigabe von Rev. 3 deckt C4 und die
Wiederholung des Gerätenachweises.

- **C1 – Home:** Projektion, Layout, Warnzeilen, Render-Key, neue Home-Texte; Tests
  T222-01 bis -07, -09.
- **C2 – Untere Tasten:** `SlotLabel` in Modell und LVGL-Renderer, Anpassungsregel,
  `sdkconfig.defaults`, Tastentexte, `slot-recovery`; T222-08, -12. Eine neue Befehlsart
  fällt still aus bestehenden Filtern `kind == ScreenDrawKind::Text` heraus: jede solche
  Stelle in `main/` und `test/` wird geprüft und nimmt `SlotLabel` auf oder schliesst es
  bewusst aus.
- **C3 – Nachweise und Dokumentation:** Host-LVGL (T222-10), Builds (T222-11),
  `ACCEPTANCE_TESTS.md` (Zeilen für #222, Gerätenachweis `NOT_RUN`), Evidence unter
  `docs/audits/issue222/`, `ROADMAP.md`. `LOCAL_UI.md` ist für C1 bis C3 nachgeführt und
  wird mit dem Merge wirksam; die Regel für feste Texte (E7) folgt mit C4.

- **C4 – Feste Texte (E7):** `FittedText` in Modell und LVGL-Renderer, gemeinsame
  Anpassungsfunktion, Anwendung nach §4.8, Overlay- und Textfeld-Geometrie; T222-13;
  `LOCAL_UI.md` (Regel für feste Texte), `ACCEPTANCE_TESTS.md`, Evidence, `ROADMAP.md`.

Danach Builder-Self-Check und Halt für den Independent Review. C4 ist ein Delta auf den
bereits geprüften Stand (`66e98f6`); über Umfang und Form der erneuten Prüfung (Delta-Review
oder Fix Verification nach `AGENT_WORKFLOW.md`) entscheidet der Owner.

## 6. Tests und Nachweise

Zustandsfälle laufen über den echten Pfad Produzent → Anwendung → `uiSnapshot()` →
Bildschirmmodell, mit Qualitätskonfiguration, ohne (Produktstand) und mit unkonfigurierter
Produktrolle.

| ID | Prüfung | Ort |
|---|---|---|
| T222-01 | Genau zwei Kacheln; Zuordnung über die Rolle bei vertauschter Reihenfolge und bei fehlendem Schrank, Produkt oder Kühlkörper | `test_temperature_display_validity` (`observe()` auf Rollen und neue Rechtecke) |
| T222-02 | Jede Zeile aus §4.2 je Rolle: Wert, Qualitätszeile, Warnton, Symbol; nie ein Rohwert bei qualifizierter Rolle | ebenda |
| T222-03 | DE/EN/ES: Rollennamen, Qualitäts- und Warnzeilen; keine Überschrift `Status`; nirgends auf Home ein Kühlkörperwert | `test_home_labels_in_every_locale` erweitern |
| T222-04 | Jede Zeile aus §4.3 **ohne und mit aktivem Lauf**, inklusive Wiederkehr (Zeile wieder leer), fehlender Rolle, Rohwert und unveränderter Zeile bei wechselndem Messwert; keine neue Meldung im Snapshot | ebenda, Lauf über die vorhandene Anwendungs-Fixture |
| T222-05 | Befehlsfolge auf Home (Art, Rechteck, Umbruch, Anzahl) über alle Zustände und Sprachen identisch | ebenda |
| T222-06 | Render-Key: unveränderte Anzeige, reine Kühlkörperwertänderung, Diagnosefelder → keine Projektion, keine Allokation; Warnwechsel jeder der drei Zeilen → genau eine Aktualisierung; Grösse unverändert | `test_ui_steady_state_allocations` |
| T222-07 | Home in allen Zuständen/Sprachen: keine Überlappung, alles oberhalb y = 200, Kacheln oberhalb y = 128, keine neuen Touch-Ziele. Auf jeder Seite aus §2.4 sind alle Tastenbeschriftungen `SlotLabel` mit Rechteck `{i*80+2, 203, 76, 34}`. Die bestehenden Überlappungs- und Grenzprüfungen aller Sprachen erfassen `SlotLabel` | `test_renderer_boundary` |
| T222-08 | Unveränderte Bedienung: `slotActions`, Enabled-Zustand, `targetAt`, Press-Feedback und Navigation wie heute für alle Zustände aus §2.4; eigens geprüft STOP-Dialog, Löschbestätigungen, Werksreset-Stufen inklusive Halten, Recovery, PIN, Fehlerreset. `static_assert` für `sizeof(ScreenDrawCommand)` und `sizeof(WidgetShape)` | `test_local_touch_ui`, `test_renderer_boundary`, `test_press_dispatcher` |
| T222-09 | Textpakete vollständig (231, `test_local_touch_ui.cpp:2487`) | `test_local_touch_ui` |
| T222-10 | **Darstellungsnachweis mit gebautem LVGL** (S8a-Rezept mit `LV_CONF_SKIP`, zusätzlich `-DLV_FONT_MONTSERRAT_12=1` in C- und CXX-Flags), mit dem produktiven `ActiveWidgets`-Code, für **jeden Schlüssel aus T222-12 in DE/EN/ES**: gewählte Schrift; `lv_text_get_size` höchstens zwei Zeilen und innerhalb 34 px; Umbruch nur an Umbruchzeichen; Tintenbreite jeder Zeile (letztes Glyph `ofs_x + box_w`) innerhalb 76 px; alle Glyphen vorhanden; gerendert in den Bildspeicher liegen Textpixel nur innerhalb der Taste und jede Zeile hat Pixel. Dieselben Breiten-, Tinten- und Glyphenprüfungen für Rollennamen, Werte, Qualitäts- und Kühlkörperzeilen. Symbolkonstante gleich `LV_SYMBOL_WARNING`. Home Valid → Stale → Failed → Valid und Tastenwechsel mit anderer Zeilenzahl ohne `widget_rebuilds`; unveränderte Frames ohne Setter; die sieben S8a-Prüfungen. Bildbögen je Sprache für die Sichtprüfung, darin STOP-, Lösch-, Werksreset-, Recovery-, PIN- und Fehlerreset-Tasten gekennzeichnet | neues `docs/audits/issue222/replay-host-lvgl.py`; S8a-Dateien unverändert |
| T222-11 | `esp32_bringup`, `esp32_release`, Trial-Build; erzeugte Konfiguration enthält Montserrat 12; Flash-, statischer RAM- und Strukturgrössen-Vergleich zu `fc326d0`; LVGL-Pool-Differenz der Tastenzeile am Host als Anhaltspunkt | Build-Skripte, `build_report.py` |
| T222-12 | Vollständigkeit: der Workspace durchläuft alle Seiten und Zustände aus §2.4; die Menge der Tastenschlüssel gleicht exakt der versionierten Liste, die auch T222-10 liest; jeder Schlüssel ist in allen Sprachen vorhanden | `test_renderer_boundary` mit `bottom_slot_labels.inc` |
| T222-13 | **Alle festen Texte (E7)**, in den vorhandenen Testorten ergänzt, kein neues Layout- oder Testframework. **(a) Abgrenzung.** *Fest* sind Beschriftungen, lokalisierte Texte aus den Paketen (auch Aufzählungswerte), Präfixe in gemischten Feldern („Passwort: “, „IP: “, „Resetursache: “) und feste Rohtexte; sie sind prüfpflichtig, auch wenn ihr Feld daneben dynamisch ist. *Dynamisch formatiert* sind Werte aus Zahlen und Zeiten (Uhr, IP, Zähler wie `1/9`, Fehlercode, Messwerte, Alter): je Feld ein deterministisches Worst-Case-Fixture aus den im Code vorhandenen Formatgrenzen (Ziffernzahl, Wertebereich, Formatbreite), nicht eine Liste konkreter Laufzeitstrings; die Felder und ihre Grenzen werden in C4 aus dem Renderer-Code in das Inventar übernommen, ein Feld ohne dokumentierte Grenze wird als Planabweichung vorgelegt. Ausgenommen bleibt nur die Trunkierung freigegebener Nutzerdaten (Programmname, Gerätename, SSID, Passwort) am Feldende, gemessen mit Eingaben höchster Länge; ihre feste Beschriftung ist nicht ausgenommen. **(b) Inventar.** Natives Inventar `fixed_text_inventory.inc` der endlichen festen Texte (Seite, Sprache, Art, Rechteck, Text) mit Mengengleichheit und Fixtures für die dynamischen Felder (Seite, Feld, Worst-Case-Wert, Rechteck). Der Durchlauf deckt die Aufzählungen vollständig ab (alle `ProcessState`, `RecoveryViewMode`, `FactoryResetOutcome`, `ResetCause`, `MessageCode`, `FactoryResetStage`, Seiten, Netzwerk- und Webzustände, bereit/nicht bereit) und **alle erreichbaren Pagerpositionen** (Diagnose, Technik, Programmliste, Meldungen: jede Fensterposition, damit insbesondere die Diagnose-Zustandszeile in jeder Zeilenlage geprüft wird); ein Test prüft, dass jede Aufzählung vollständig durchlaufen wird. Die Mengengleichheit friert nur ein und ersetzt keinen geometrischen Nachweis. **(c) Geometrie mit gebautem LVGL** (Erweiterung von `replay-host-lvgl.py`, S8a-Rezept unverändert): für jeden Eintrag und jedes Fixture Schrift nach der produktiven Regel (§4.5/§4.8), Umbruch, Zeilenzahl in der Rechteckhöhe, Tintenbreite jeder Zeile (letztes Glyph `ofs_x + box_w`) im Rechteck, alle Glyphen vorhanden; Textart `Text` muss in Montserrat 14 innerhalb der Rechteckhöhe passen (Zeilen mit Umbruch wie SSID und Passwort mit dem echten LVGL-Umbruch); gerendert liegen Textpixel nur im Rechteck. **(d) Vollständige Bildschirmkompositionen** (`test_renderer_boundary`, bestehende Überlappungs- und Grenzprüfungen erweitert): je Seite und Zustand alle Befehle zusammen, keine Überlappung mit Nachbarfeldern, alles im Bildschirm; bei geändertem Layout (Overlay, WLAN, Texteingabe) die Nachbarfelder, die Zeichenreihenfolge (Overlay nach dem Seiteninhalt, Text im Rahmen, Rahmen vor der Tastenleiste), die Begrenzungen und die **unveränderten Hitboxen** (Trefferziele vor und nach C4 gleich, auch für die verschobenen Felder der Texteingabe) | `test_renderer_boundary`; Erweiterung von `replay-host-lvgl.py` |
| T222-14 | **Gerätenachweis Lauf 2 (HW-222-02):** neues Image, gleiches Verfahren wie `HW222_ABNAHME.md`, Prüfung genau der Stellen aus §4.8, soweit ohne Programmstart oder destruktive Aktion erreichbar (WLAN-Seite DE/ES, Titel und Technik ES, Texteingabe Gerätename DE/EN/ES mit Taste „Leeren“/„Limpiar“, Löschbestätigung nur öffnen und abbrechen), danach Durchgang durch alle erreichbaren Seiten; Telemetrie wie Lauf 1, zusätzlich ein Bedienprotokoll mit Uhrzeit je Seitenwechsel, um Auffälligkeiten (etwa den Heartbeat-Abstand von 3980 ms in Lauf 1) einer Seite zuordnen zu können. Nicht erreichbar bleibt `NOT_RUN` (z. B. Diagnose „nicht bereit“) | `docs/audits/issue222/` |

Gezielte Native-Läufe: die genannten Suites sowie `test_raw_temperature_display` und
`test_fermentation_ui_models`. Der vollständige Pre-Ready-Lauf erfolgt erst nach Review und
Owneranweisung.

## 7. Gates, Ressourcen, Risiken

- **Gerätenachweis, getrennt von der digitalen Evidence:** Lauf 1 (Image `9ac9fc8`, Owner
  bedient, Agent flasht, nur dieser Lauf) bestätigte Home und untere Tasten, fand aber
  abgeschnittene feste Texte (§2.6); er bleibt als Befund dokumentiert und ist für C4 nicht
  gültig. Lauf 2 (T222-14) folgt auf das neue Image: Lesbarkeit beider Schriften, der
  zweizeiligen Tasten und der Stellen aus §4.8 auf dem Panel; Home DE/EN/ES; die ohne
  Programmstart erreichbaren Seiten. Zustände, die
  einen Lauf oder eine Recovery-Lage brauchen (STOP-Dialog, Abschluss), bleiben am Gerät
  `NOT_RUN`, solange keine eigene Freigabe sie erreichbar macht. Jeder Flash braucht eine an
  den Image-Hash gebundene Ownerfreigabe; Gerätearbeiten und Sicherheitsbeurteilung bleiben
  bei einer qualifizierten erwachsenen Fachperson. Keine Aktoraktivierung,
  `ACTUATOR_RELEASE=NO`.
- **Ressourcen (C4):** jeder `FittedText` trägt lokale Schrift- und Einzugsstile im LVGL-Pool
  (wie die vier Tastenlabels); Titel gibt es auf jeder Seite. Die Zusatzlast wird gemessen und
  nicht nur behauptet: Pool-Differenz am Host (T222-10-Rezept, grösste Seite) und im
  Gerätelauf 2 (LVGL-Peak, Heap-Tiefststand, grösster Block, Stack-Reserve) gegen Lauf 1
  (Sitzung: Peak 16504 B, Heap 17116 B, Block 20480 B, Stack 5600 B; vergleichbar nur bei
  gleicher Bedienfolge, daher mit Bedienprotokoll). Die RAM-Schwellen des Render-Gates
  bleiben, da keine Struktur wächst.
- **Ressourcen (C1 bis C3):** Montserrat 12 kostet Flash (rund 11 KB, Schätzung aus den Fonttabellen;
  Messung T222-11; App rund 1,8 MB in einer Partition von `0x2F0000` Bytes). Keine
  Strukturvergrösserung, keine neue Allokation im unveränderten Zustand; Schrift und Einzug
  als lokale Stile der vier Labels im LVGL-Pool.
- **CI:** `sdkconfig.defaults` liegt im Pfadfilter; die schwere GitHub-CI wird Pflicht.
- **Risiken:** knappe Reserven („Quittieren“ 76 von 76 px, „Nicht verfuegbar“ mit Symbol 144
  von 146 px); die Umbruchnäherung der Planung kann von LVGL abweichen. Scheitert T222-10 für
  einen Text, wird der Text oder die Regel als Planrevision vorgelegt, nicht abgeschnitten.
- **Beobachtungen ohne Änderung in #222:** der feste Text „Meldungen“ auf Home steht immer im
  Warnton (UI-14-Warnungszusammenfassung fehlt); auf Werksreset-, Sprach- und Web-Setup-Seite
  bleiben geerbte Tasten (`up`, `down`, `status`) sichtbar; das Bestätigungs-Overlay beim
  Programmlöschen zeichnet in jeder Sprache den festen englischen Rohtext `cancel  confirm`
  (`fermentation_ui_renderer.cpp:1708`). Er passt in seine Breite und ist kein Wortlaut der
  Texttabellen; die Entscheidung (Entfernen, lassen, lokalisieren) liegt beim Owner (O4).
