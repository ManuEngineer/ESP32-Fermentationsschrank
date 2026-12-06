# Issue #222 – Home und untere Tasten: Evidence (C1–C3)

**Statusstand 2026-12-06.** Die digitalen Nachweise unten gelten historisch für C1 bis C3
(Stand `66e98f6`). Freigegebener Plan:
[Revision 2](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/2e9b1a19962c4b05bbfa484b8558790e10cd6b7f/docs/tasks/issue-222-home-role-tiles-plan.md)
auf `2e9b1a19962c4b05bbfa484b8558790e10cd6b7f`. [Revision 3](../../tasks/issue-222-home-role-tiles-plan.md)
(E7, C4) ist **noch nicht freigegeben**; sie ändert diese Nachweise nicht, C4 ist nicht
umgesetzt. Gerätelauf 1 (`HW-222-01`) ist `FAIL`/offen.

| Gegenstand | Stand |
|---|---|
| Ownerfreigabe | `APPROVED_PLAN_SHA=2e9b1a19962c4b05bbfa484b8558790e10cd6b7f`, `PLAN_FIX_VERIFICATION=PASS`, `OPEN_TECHNICAL_BLOCKERS=0`, `O1`–`O3=ACCEPTED`, `IMPLEMENTATION_GO=YES` (Owner-Auftrag „PR #223 / Issue #222 – Umsetzungsfreigabe“) |
| Umsetzung | C1 `150df1b`, C2 `3684e0b` (letzte Änderung an Code und Konfiguration), C3 `9ac9fc8` und dieser Nachweisstand |
| Gezielte Native-Tests | `PASS`, 511/511 in 15 Suites auf dem Stand von C2 |
| Darstellungsnachweis mit gebautem LVGL (T222-10) | `PASS` am Host |
| Profile und Trial-Build (T222-11) | `PASS` auf `9ac9fc8` |
| Independent Full Review | `PASS`, `OPEN_BLOCKERS=0` auf `66e98f6b85c3b46f5635a012c4e24a1b057842a8` (laut Owner-Auftrag „Anzeigeabnahme“) |
| Gerätenachweis `HW-222-01` | Lauf 1 am 2026-12-06 (Image `9ac9fc8`): `FAIL`/offen – abgeschnittene feste Texte ausserhalb der Tasten, `PERSIST_CHANGED` beim ersten Boot (Fortsetzung auf Ownerentscheid), Heartbeat-Abstand 3980 ms über der Grenze von 3000 ms; Home und untere Tasten laut Owner ohne Befund (Fotos unvollständig). [Ablauf, Checkliste und Protokoll](HW222_ABNAHME.md) (§8, §9) |
| Pre-Ready | `NOT_RUN` |
| Aktoren | `ACTUATOR_RELEASE=NO`; keine Änderung an Regelung, Safety, Sensorqualität, Persistenz oder Web |

## Umsetzung

- **Home:** zwei rollengebundene Kacheln (Schrank, Produkt) mit Rollenname, Wert und
  Qualitätszeile; Warnzeile für den Kühlkörperfühler ohne Wert. Zeichnen und Render-Key
  nutzen dieselbe allokationsfreie Projektion (`homeTileProjection`,
  `homeCoolingWarningProjection`).
- **Untere Tasten:** Befehlsart `SlotLabel`, Rechteck `{x+2, 203, 76, 34}`. Der
  LVGL-Renderer misst nur bei geändertem Text: Montserrat 14, wenn jedes Wort passt und
  höchstens zwei Zeilen entstehen, sonst Montserrat 12; `pad_top = (32 − Texthöhe)/2`.
- **Fehlgeschlagene LVGL-Updates:** Schrift und Einzug werden nach dem Setzen zurückgelesen,
  der Text wird zuletzt gesetzt. Jeder Fehlschlag verwirft den Widgetbaum;
  `render()` liefert dann `false`, `UiRenderGate::markRenderFailed()` verwirft den
  gespeicherten Schlüssel (`app_main.cpp`) und der nächste Durchlauf baut neu auf.
- **Texte:** O1–O3 und die Trennungen wie freigegeben; neue Schlüssel `home-role-cabinet`,
  `home-heatsink`, `slot-recovery` (231 Texte). `sdkconfig.defaults`:
  `CONFIG_LV_FONT_MONTSERRAT_12=y`.

## Tests nach Plan §6

| ID | Nachweis | Ergebnis |
|---|---|---|
| T222-01 bis -05 | `test_temperature_display_validity`: Rollenbindung bei vertauschter und fehlender Rolle, Zustandstabelle beider Kacheln, DE/EN/ES, Kühlkörperzeile ohne und mit aktivem Lauf inklusive Wiederkehr, stabile Befehlsfolge. Der aktive Lauf ist wie in den bestehenden Allokationstests in den Laufzustand der Anwendung eingesetzt, nicht über Startkommandos erzeugt | `PASS` |
| T222-06 | `test_ui_steady_state_allocations`: je Warnwechsel jeder Zeile genau eine Aktualisierung; Kühlkörperwert, Diagnosefelder und Wert unterhalb der Anzeigeauflösung ohne Aktualisierung; null Allokationen im unveränderten Zustand | `PASS` |
| T222-07 | `test_renderer_boundary`: Home-Geometrie in allen Zuständen und Sprachen, keine neuen Touch-Ziele; jede Taste jeder Seite als `SlotLabel` im festen Rechteck; bestehende Überlappungsprüfungen erfassen `SlotLabel` | `PASS` |
| T222-08 | `test_renderer_boundary`, `test_local_touch_ui`, `test_press_dispatcher`, `test_factory_reset_flow`: Aktionen und Enabled-Zustand sicherheitsrelevanter Tasten; `static_assert` für `ScreenDrawCommand` und `WidgetShape` | `PASS` |
| T222-09 | `test_local_touch_ui`: Textpakete vollständig, 231 | `PASS` |
| T222-10 | [Skript](replay-host-lvgl.py), [Ausgabe](replay-host-lvgl.result.txt), siehe unten | `PASS` |
| T222-11 | Builds und Ressourcen, siehe unten | `PASS` |
| T222-12 | `test_renderer_boundary`: der Workspace erreicht exakt die 55 Schlüssel aus [`bottom_slot_labels.inc`](../../../test/test_renderer_boundary/bottom_slot_labels.inc) | `PASS` |

Ausgeführte Suites: `test_device_ui_contracts`, `test_display_language_application`,
`test_factory_reset_flow`, `test_fermentation_ui_commands`, `test_fermentation_ui_editing`,
`test_fermentation_ui_models`, `test_fermentation_ui_presentation_cache`,
`test_local_touch_ui`, `test_press_dispatcher`, `test_raw_temperature_display`,
`test_renderer_boundary`, `test_temperature_display_validity`,
`test_ui_steady_state_allocations`, `test_user_settings_application`,
`test_web_application_routes`.

## Darstellungsnachweis mit gebautem LVGL (T222-10)

Produktiver `ActiveWidgets`-Abschnitt und Modellrenderer, LVGL 9.6.0 am Host nach dem
S8a-Rezept mit `LV_CONF_SKIP`, zusätzlich `LV_FONT_MONTSERRAT_12=1`. Der LVGL-Pool hat den
Host-Standard von 65536 B auf 64 Bit, nicht den Gerätewert von 49152 B auf 32 Bit.

- 165 Beschriftungen (55 Schlüssel × DE/EN/ES): gewählte Schrift und Zeilen stimmen in allen
  Fällen mit der Plantabelle §4.6 überein; 18 in Montserrat 12, 36 zweizeilig. Je
  Beschriftung geprüft: höchstens zwei Zeilen innerhalb 34 px, Umbruch nur an
  Umbruchzeichen, Tinte je Zeile innerhalb 76 px, alle Glyphen vorhanden, Textpixel nur im
  Label, jede Zeile sichtbar, und gleiche Pixelzahl wie die Zeilen ohne Breitengrenze
  (nichts abgeschnitten).
- Home in DE/EN/ES und fünf Zuständen: 93 Texte innerhalb ihrer Rechtecke, Zustandswechsel
  ohne Neuaufbau.
- 100 unveränderte Frames ohne Setter und ohne Neuaufbau, LVGL-Pool unverändert;
  Textwechsel mit anderer Zeilenzahl und Schrift ohne Neuaufbau.
- Injizierte Fehlschläge für Schrift, Einzug und Text: `synchronize` liefert `false`, der
  Baum ist leer, auch beim wiederholten Fehlschlag; der nächste Versuch stellt Text,
  Schrift und Einzug her.
- Die sieben S8a-Prüfungen laufen mit unveränderter S8a-Datei am neuen Abschnitt (`PASS`).
- Bildbögen zur Sichtprüfung (sicherheitsrelevante Tasten cyan gerahmt):
  [DE](slot-labels-de.png), [EN](slot-labels-en.png), [ES](slot-labels-es.png),
  [Home](home-states.png).

Grenzen: Der Host verwendet weder ESP-LVGL-Port noch Panel, Touch, DMA oder die
Speichergrenzen des ESP32. Lesbarkeit auf dem Panel ist damit nicht belegt.

## Builds und Ressourcen (T222-11)

ESP-IDF v6.1 (`fff9895c`). Vergleichsstand `fc326d0`: Ressourcenbericht des Pre-Ready-Laufs
auf `a690b0a`, dessen Quellbaum mit `fc326d0` identisch ist.

| Grösse [B] | `fc326d0` | `9ac9fc8` | Differenz |
|---|---:|---:|---:|
| `esp32_bringup` Flash gesamt | 1823960 | 1837672 | +13712 |
| `esp32_bringup` App-Datei | 1824080 | 1837792 | +13712 |
| `esp32_release` Flash gesamt | 1813204 | 1826852 | +13648 |
| `esp32_release` App-Datei | 1813328 | 1826976 | +13648 |
| DRAM statisch, bringup / release | 93503 / 93495 | 93503 / 93495 | 0 |
| IRAM, beide Profile | 101991 | 101991 | 0 |

Zielstrukturen (Xtensa, Übersetzungseinheit mit den Compilerflags von `esp32_release` gegen
beide Quellstände), unverändert: `ScreenDrawCommand` 64 B, `TemperatureRowRenderKey` 36 B,
`ScreenRenderKey` 200 B, `UiRenderGate` 1168 B, `RepresentativeScreen` 1152 B.
`WidgetShape` bleibt 10 B (`static_assert`). LVGL-Pool der Tastenzeile am Host (64 Bit, nur
Anhaltspunkt): +32 B. Die Pool- und Heapreserve am Gerät ist nicht gemessen.

Trial-Build `scripts/build_r1_control_trial.py --clean`: `PASS`, App 1853904 B, SHA-256
`db7a1735ac6200963e59eb9111934c610e73dd1c5ab6557845d02b739aa77f9b`. Nicht geflasht; der
Hash ist keine Freigabe.

**Lokale Buildverzeichnisse:** Eine bereits generierte `sdkconfig` mit
`# CONFIG_LV_FONT_MONTSERRAT_12 is not set` hat Vorrang vor `sdkconfig.defaults`. Die beiden
Profil-`sdkconfig` wurden deshalb neu erzeugt (Unterschied: nur diese Zeile). Andere alte
Buildverzeichnisse brechen mit dem `#error` des Renderers ab, bis ihre `sdkconfig` neu
erzeugt ist. Ein Clean-Room-Build ist nicht betroffen.

## Offen

- Gerätenachweis (`HW-222-01`): Lauf 1 am 2026-12-06 mit dem Image `db7a1735…` ist
  protokolliert ([HW222_ABNAHME §9](HW222_ABNAHME.md)): Home und untere Tasten ohne Befund laut
  Owner, aber abgeschnittene feste Texte ausserhalb der Tasten (Plan Rev. 3, E7, noch nicht
  freigegeben); zwei Abbruchkriterien ausgelöst bzw. überschritten. Das Ergebnis bleibt offen
  bis Lauf 2 mit dem Image nach C4. Lauf- und Recovery-abhängige Seiten wie der
  STOP-Dialog bleiben am Gerät `NOT_RUN`.
- Pre-Ready nur auf Owneranweisung. Die schwere GitHub-CI ist
  wegen `sdkconfig.defaults` bei Ready Pflicht.
- Beobachtungen ohne Änderung (Plan §7): fester Home-Text „Meldungen“ im Warnton; geerbte
  Tasten auf Werksreset-, Sprach- und Web-Setup-Seite; englischer Rohtext `cancel  confirm`
  im Bestätigungs-Overlay beim Programmlöschen.
