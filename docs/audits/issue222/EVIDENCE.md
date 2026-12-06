# Issue #222 – Home und untere Tasten: Evidence (C1–C3)

**Statusstand 2026-12-06 (nach Gerätelauf 2).** Die digitalen Nachweise für C1 bis C3 gelten für den
Stand `66e98f6`, die für C4 für `3d84569` (Abschnitt „C4“). Planstand: [Revision 2](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/blob/2e9b1a19962c4b05bbfa484b8558790e10cd6b7f/docs/tasks/issue-222-home-role-tiles-plan.md)
(`2e9b1a19962c4b05bbfa484b8558790e10cd6b7f`, freigegeben und umgesetzt) und
[Revision 3](../../tasks/issue-222-home-role-tiles-plan.md) für C4 (E7, `O4=REMOVE`), freigegeben mit
Plan-Commit `377c98bd6bc7bfdf51dab41dfd295a0226aa4d66`. Der Independent Review zu C4 ergab erst
`CHANGES_REQUIRED` (B1 bis B3); nach der Korrektur gilt laut Owner-Auftrag „Anzeigeabnahme Lauf 2“
`FIX_VERIFICATION=PASS`, `INDEPENDENT_FULL_REVIEW=PASS`, `OPEN_BLOCKERS=0`, `REVIEW_GO=YES` auf
`0fe145e5894c61e7f6f1370a0211210d6806cde1`. Gerätelauf 1 (`HW-222-01`, Image `9ac9fc8`) ist historisch `FAIL`; Lauf 2
(Image `e0743ac`) ist technisch `PARTIAL` ([HW222_ABNAHME §10](HW222_ABNAHME.md)), am unveränderten Aufbau aus Lauf 1
(Abweichung vom Auftrag eines separaten aktorlosen Teststands, siehe dort). Der Owner hat die begrenzte
UI-Evidence als `ACCEPTED_WITH_DEVIATIONS` akzeptiert (Chat 2026-12-06, HW222_ABNAHME §10); die technische
Evidence bleibt `PARTIAL`, und der finale lokale Pre-Ready-Lauf wurde autorisiert.

| Gegenstand | Stand |
|---|---|
| Ownerfreigabe | `APPROVED_PLAN_SHA=2e9b1a19962c4b05bbfa484b8558790e10cd6b7f`, `PLAN_FIX_VERIFICATION=PASS`, `OPEN_TECHNICAL_BLOCKERS=0`, `O1`–`O3=ACCEPTED`, `IMPLEMENTATION_GO=YES` (Owner-Auftrag „PR #223 / Issue #222 – Umsetzungsfreigabe“) |
| Umsetzung | C1 `150df1b`, C2 `3684e0b` (letzte Änderung an Code und Konfiguration), C3 `9ac9fc8`, C4 `eb05e71` (Abschnitt „C4“) und dieser Nachweisstand |
| Gezielte Native-Tests | `PASS`, 511/511 in 15 Suites auf dem Stand von C2 |
| Darstellungsnachweis mit gebautem LVGL (T222-10) | `PASS` am Host |
| Profile und Trial-Build (T222-11) | `PASS` auf `9ac9fc8` |
| Independent Full Review | C1 bis C3: `PASS`, `OPEN_BLOCKERS=0` auf `66e98f6b85c3b46f5635a012c4e24a1b057842a8`; C4: `CHANGES_REQUIRED` auf `b8c3254`, nach der Korrektur `PASS`, `OPEN_BLOCKERS=0` auf `0fe145e5894c61e7f6f1370a0211210d6806cde1` (laut Owner-Auftrag Lauf 2) |
| Gerätenachweis `HW-222-01` / `-02` | Lauf 1 (`9ac9fc8`) `FAIL`/offen. Lauf 2 (`e0743ac`, SHA-256 `646e771b…`): Flash und zwei Ruheboots ohne Abbruchkriterium, `nvs`/`state_store` über Flash und Boots unverändert, grösster Heartbeat-Abstand 1090 ms, WLAN-Seite DE/ES mit Fotos vollständig in zwei Zeilen; übrige Seiten nur als kurze Owner-Beobachtung (ES) oder `NOT_RUN` (DE-Seiten, Overlay, Editor, Meldungen); Heap-Tiefststand 15248 B in Sitzung 2 und Stack-Reserve 5536 B als nicht bewertete Abweichungen. [Ablauf, Checkliste, Protokoll](HW222_ABNAHME.md) (§8 bis §10) |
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

## C4 – feste Texte aller Seiten (E7, Plan-Commit `377c98b`)

Code und Tests `3d845693261f01771670864ba14bafe7f17442d0` (zuerst `eb05e71`, nach dem
Review-Korrekturdelta ergänzt), danach nur `docs/`.

| Gegenstand | Stand |
|---|---|
| Umsetzung | `ScreenDrawKind::FittedText`: gemeinsame Anpassregel mit den Tasten (Montserrat 14, sonst 12, Zeilen nach Rechteckhöhe, oben ausgerichtet); `ScreenDrawCommand`, `WidgetShape` und Render-Key unverändert gross. Angewendet auf alle Titel, Zeilenname der Technikseite, Wert der Diagnose-Zeile „Zustand“, WLAN ohne Zugangsdaten (zwei Zeilen), Taste „Leeren“, Overlay-Warnung, Meldungsstatus („quittiert“/„stumm“) und die Programm-Editor-Zeilen mit Textwert; Texteingabe: Titel 100 px, Wertfeld `{112, 40, 200}`; Overlay `{32, 146, 256, 46}` nur mit der Warnung, `cancel  confirm` entfällt (O4) |
| Durch T222-13 zusätzlich gefunden (Plan §4.8: dieselbe Regel) | Programm-Editor DE: „Fuehlerausfall: Auf Nutzer warten“ und „Rueckkehr: Automatisch zurueck“ (243/242 px in 236 px); Meldungen EN: „Acknowledged“ (111 px in 96 px). Beide jetzt `FittedText` (Montserrat 12). Ausserdem lag der Grund „Name nicht geaendert“ der Einstellungen auf y = 128 über Zeile 2 der Liste; er steht jetzt wie bei den Listen unter den Zeilen (y = 182) |
| Fester Texte (T222-13 a/b) | `fixed_text_inventory.inc`: nur endliche feste Texte (aus Texten der Pakete und Trennzeichen zusammengesetzt, einschliesslich Beschriftung plus Aufzählungstext, und Tastenkappen); Mengengleichheit mit dem Durchlauf. Der Durchlauf umfasst alle Seiten mit ihren Seitenzuständen (jeweils einzeln um einen Grundzustand variiert), alle Pagerfenster (über die „Runter“-Taste bzw. die Pagertasten der Seite, Anzahl aus dem Seitenumfang), die Zeilen der Fenster als geöffnete Seiten (Werteingabe, Texteingabe), jeden Wert von `ProcessState`, `RecoveryViewMode`, `FactoryResetOutcome`, `ResetCause` (auf den Seiten, die sie zeichnen), alle `MessageCode` × `MessageClass` mit quittiert, stumm, erledigt und Entscheidung, Meldungsliste und -detail, leere Meldungsliste, Uhr vertrauenswürdig und nicht, Sensorqualität und Basis auf Home, Technik und Diagnose, jede PIN-Antwort, Einstellungen im Standby und mit aktivem Lauf, nach abgelehntem Namen und abgelehnter Sprache, jeden Wert der Programm-Aufzählungen einzeln, nicht aktives, ungültiges Programm, ungültige Startwerte und die vier Tastaturmodi |
| Schlüsselabdeckung | Ein Test prüft, dass jeder der 231 Textschlüssel entweder eine Tastenbeschriftung (`bottom_slot_labels.inc`), in einem Befehlstext des Durchlaufs enthalten oder in `text_keys_not_drawn_locally.inc` aufgeführt ist. Aufgeführt sind vier Schlüssel ohne Verwendung ausser den Texttabellen (`uninstall`, `program-not-installed`, `network-current`, `network-browser-setup`). Ein später ergänzter Enumerationswert mit neuem Text fällt dadurch auf; die früheren festen Enum-Enden entfallen (der Durchlauf geht bewusst über die letzten Enumeratoren hinaus, technische Schlüssel ausserhalb der Enumeration werden ausgenommen) |
| Dynamische Felder (T222-13 b) | `dynamic_text_fields.inc`: 26 Felder (Rechteckform, Art Wert `V` oder Nutzerdaten `U`, Quelle); der Test verlangt, dass jede im Durchlauf beobachtete dynamische Form deklariert ist und jedes deklarierte Feld von den Fixtures seiner Art erreicht wird. `dynamic_field_worst_cases.inc`: Texte des echten Renderers aus Extremeingaben: Temperaturen −55/125 °C (Kachel, Technik; bis ±1000 °C gemessen), Diagnosewerte mit Sättigung ±OVF, Alter bis 8 Stellen Sekunden, Zähler 16/16 (`kMaximumProgramCount`, `kMaximumRuntimeMessages`), Uhr, IPv4 255.255.255.255, jeder Fehlercode, Minuten als 32-Bit-Wert, SoftAP-Passwort aus 16 breitesten Zeichen des Generators; Nutzerdaten (Namen 96 Byte, Notizen, SSID 28 Byte, Gerätename, Texteingabe) mit dem breitesten Buchstaben. Die Eingabekandidaten der Werteingabe (höchstens 8 Zeichen plus Einheit) misst das Host-Skript im Rechteck des Feldes |
| Geometrie mit gebautem LVGL (T222-13 c) | `PASS`, [Ausgabe](replay-host-lvgl.result.txt) (SHA-256 `c0201f9d706ba186f2136f32f98a63a81557a0d9974a323d9e0e471251fda22b`): 1794 feste Texte und 1155 Worst-Case-Texte je Feld in jeder Sprache; je Eintrag Schrift, Zeilenzahl in der Rechteckhöhe, Tinte, alle Glyphen, keine Pixel ausserhalb des Rechtecks und gleiche Pixelzahl wie die Zeilen ohne Breitengrenze. Bei Nutzerdaten muss die feste Beschriftung vollständig sichtbar sein, der Wert darf am Feldende enden. 489 Einträge sind `FittedText`, davon 33 in Montserrat 12 und 6 mehrzeilig. Die sieben S8a-Prüfungen und die Prüfungen aus T222-10 laufen unverändert `PASS` |
| Kompositionen (T222-13 d) | `PASS` in jedem Frame des Durchlaufs (`checkComposition`): alle Befehle im Bildschirm, keine Überlappung zweier Textzeilen, Touch-Ziele der vier Tasten; dazu die Tests zum Overlay (Warnung allein, im Rahmen, Zeichenreihenfolge) und zur Texteingabe (Titel/Wertfeld). Die bestehenden Prüfungen der exakten Trefferzonen laufen unverändert `PASS` |
| Host-Pool vor/nach C4 (Plan §7) | `PASS`, gleiche Hostkonfiguration (Pool 65536 B, 64 Bit) und identische Frames, einmal wie vom Modell erzeugt, einmal mit `FittedText` als `Text` (Stand vor C4): Texteingabe (grösste Seite, 76 Befehle, 2 `FittedText`) 27144 → 27224 B (+80 B), Diagnose +80 B, Technik (4 `FittedText`) +64 B, WLAN −8 B, Home ±0 B. Gerätewerte: Lauf 2 (siehe HW222_ABNAHME §10) mit anderer Bedienfolge, daher keine Vergleichsmessung dieser Differenz |
| Gezielte Native-Tests | `PASS`: `test_renderer_boundary` 99/99, `test_temperature_display_validity` 13/13, `test_ui_steady_state_allocations` 33/33, `test_local_touch_ui` 62/62, `test_press_dispatcher` 77/77, `test_raw_temperature_display` 7/7, `test_fermentation_ui_models` 10/10 |
| Builder-Self-Check | `PASS` auf `3d84569` (`scripts/run_pre_ready_gates.sh self-check`: clang-format und clang-tidy 21); Architekturgrenzen `PASS` |
| Builds | `esp32_bringup` 1838160 B App-Datei (1838044 B Flash gesamt, +372 B zu `9ac9fc8`), `esp32_release` 1827344 B (1827228 B, +376 B), Trial-Build 1854288 B (+384 B); DRAM (93503 / 93495 B) und IRAM (101991 B) unverändert, sdkconfig-Hashes unverändert; Build-Commit `e0743ac` |
| Trial-Image für Lauf 2 | `esp32_fermentationsschrank.hw222-e0743ac.bin`, SHA-256 `646e771b57616b84c4257e612540e229b4bb42115303f699483c28af82e5dd48` (historisch: bis zum Gerätelauf 2 nur gebaut und gesichert; **in Lauf 2 am 2026-12-06 geflasht**, siehe HW222_ABNAHME §10) |

**Beobachtung (kein Auftrag an C4).** Die aus dem Gerätenamen abgeleitete SoftAP-SSID („SSID: “
plus Name, bis zu 28 Byte; Standardname „Fermentationsschrank“) braucht im 140-px-Feld mit zwei
Zeilen Höhe (36 px) schon beim Standardnamen drei Zeilen; die dritte wird abgeschnitten. Das
ist nach Plan §1 zulässig (Nutzerdaten, feste Beschriftung bleibt sichtbar); das Layout wurde
nicht verändert. Der Test prüft Beschriftung und Feldgrenzen, nicht den ganzen Wert.

**Annahme zum Alter in der Diagnose.** Das Feld zeigt Sekunden bis 8 Stellen (3,1 Jahre ohne
gültige Probe) vollständig; das Format erlaubt 64 Bit (17 Stellen), die hier nicht in das Feld
passen, aber im Betrieb nicht erreichbar sind (Zeit seit dem Start).

Grenzen: Der Host belegt keine Lesbarkeit auf dem Panel und keine ESP32-Speichergrenzen.
Auf dem Gerät wurden in Lauf 2 Heap und LVGL-Pool unter anderer Bedienfolge gemessen (Heap-Tiefststand 15248 B, Stack-Reserve 5536 B, LVGL-Peak 14108 B, kein Low-Memory-Skip); der Zusatzbedarf von C4 ist daraus nicht isoliert ableitbar.

## Offen

- Owner-Akzeptanz der begrenzten UI-Evidence ist erfolgt (`ACCEPTED_WITH_DEVIATIONS`, technische Evidence bleibt `PARTIAL`), Grundlage:
  [HW222_ABNAHME §10](HW222_ABNAHME.md): am Gerät belegt sind die WLAN-Seite DE/ES (Fotos), Flash, Boots und die
  Abwesenheit von Abbruchkriterien; alle weiteren Seiten sind am Gerät nur kurz beobachtet (ES) oder `NOT_RUN`
  und digital nachgewiesen (SIM-222-03). Lauf- und Recovery-abhängige Seiten wie der STOP-Dialog bleiben am Gerät
  `NOT_RUN`.
- Nicht bewertete Abweichungen aus Lauf 2 (Bedienfolgen nicht vergleichbar): Heap-Tiefststand 15248 B (Sitzung 2),
  Stack-Reserve 5536 B (Sitzung 1, 104 B über dem dokumentierten Vergleichswert 5432 B), kein Low-Memory-Skip; die frühere Heartbeat-Lücke von 3980 ms trat nicht wieder auf, ihre Ursache bleibt offen. Das
  Gerät steht nach Lauf 2 auf Spanisch (vorher Deutsch).
- Pre-Ready: vom Owner autorisiert (Chat 2026-12-06); das Ergebnis steht als Commit Status `pre-ready/local` auf dem getesteten HEAD. Die schwere GitHub-CI ist wegen `sdkconfig.defaults` bei Ready Pflicht.
- Beobachtungen ohne Änderung (Plan §7): fester Home-Text „Meldungen“ im Warnton; geerbte Tasten auf Werksreset-,
  Sprach- und Web-Setup-Seite. Der Rohtext `cancel  confirm` im Lösch-Overlay ist mit C4 entfernt (O4). Die aus dem
  Gerätenamen abgeleitete SSID wird im 36-px-Feld bei langen Namen abgeschnitten (nach Plan §1 zulässig, kein
  C4-Blocker).
