# R1 – Temperaturanzeige, Firmware-Temperaturschutz und erster integrierter Regelversuch (Plan, Revision 5 mit Korrektur B1)

Status **Revision 5 mit Korrektur B1; S10 unter D10 auf
`e3d030bb407db09242cb6faf5adc76073134f135` freigegeben und umgesetzt.** Für den Abschluss von
PR #221 gilt der [Nachtrag zum Scopeabschluss](#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221):
S1–S10 und C0 mit akzeptierten Abweichungen; C1 und C2 bleiben offene, separate Schritte.
S1–S6 wurden nach Rev. 2 (`ae68a14ef611cf69b3765a2438b90ab0840107c5`, D1), S8a und S9 nach
Rev. 4 (`42819f9aad6b84838c94ca4cd57c92abc172edc2`, D8) umgesetzt und reviewt. C0-Läufe
2026-12-02 und 2026-12-03 `NOT_PASS`.
`ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`, `C2_PHYSICAL_PRECONDITIONS=NOT_VERIFIED`.
[Evidence](../audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#s10c0--realer-gerätenachweis-2026-12-05)

Basis: `origin/main` `124418acfbe61b364c416261d476e3b80b5f4840` (Merge PR #220;
Issue #190 `CLOSED`). Betroffene bestehende Issues: #32, #33, #34, #35; spaetere
Abnahme #36, Dauerlauf #37. Keine neuen Issues, kein zweiter PR.

Kontext für S8a/S9: [Draft-PR #221](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/pull/221),
Branch `agent/r1-sensor-display-control-commissioning-plan`, Ausgangs-HEAD
`0f5bdf29802ddecad8b2733bca07bd39c42ee44d` (Rev. 3), bisheriger Fix-Code
`307c38281447243a1abed5a226cfa337bff3e9a3`. Rev. 4 konsolidiert das Delta aus
dem Ownerauftrag vom 2026-12-03 zur Planänderung „persistente LVGL-Widgets
(Variante B)“. Die Architektur folgt [ADR-013](../ADR-013_REUSABLE_DEVICE_PLATFORM.md)
und ADR-019 in [DECISIONS](../DECISIONS.md). Für S8a/S9 gelten außerdem der lokale
[UI-Vertrag](../LOCAL_RUNTIME_UI.md), [WEB_UI](../WEB_UI.md), das
[Ressourcenbudget](../RESOURCE_BUDGET_AND_MAINTENANCE.md),
[CI_AND_QUALITY_GATES](../CI_AND_QUALITY_GATES.md) und das
[bestehende C0-Gatepaket](../audits/R1_C0_GATE_PACKAGE.md).

## 0. Ownerentscheide und Review-Korrekturen (verbindlich eingearbeitet)

Quellen sind die Ownerentscheidungen vom 2026-11-20 (PR-Kommentar
`7040200219`), das Independent Plan Review `5993022626` und der
Planänderungsauftrag vom 2026-12-03.

| Entscheid | Wirkung in diesem Plan |
|---|---|
| **D7 – Summer entfaellt aus R1** | Kein Summer-Treiber, keine Muster, keine OUT3-Pulse, keine akustische Abnahme; OUT3 bleibt softwareseitig AUS/unbenutzt. Sichtbare Meldungen und automatische Sicherheitsabschaltung bleiben Pflicht. Normative Dokumente gezielt synchronisiert (siehe §10). |
| **D5 – Temperaturschutz** | Beim ersten beaufsichtigten Trial: separates, unabhaengig ablesbares Messgeraet **und** sofort stromlos schaltbarer Leistungspfad durch den Owner = **manuelle Ueberwachung**, kein Thermoschutzsystem. Der dritte DS18B20 (Kuehlkoerper) uebernimmt die automatische Ueberwachung **im bestehenden Produkt-Safety-Pfad** (rohwertbasiert, fail-closed, verriegelnd) – eigener Schnitt S6. Die unabhaengige Absicherung aus `HARDWARE.md` bleibt eigene Pflicht. Unklarer/fehlender vorgeschriebener Schutz ⇒ **C2 `BLOCKED`**, kein stiller Waiver. |
| **D2** | Service-Writer fuer Planner-Parameter **mit validiertem Clear**. |
| **D3** | Frische Rohwerte ≤ 5 s nur lokal; qualifizierter Web-Vertrag unveraendert. |
| **D4** | Erstes Trial ueber ein Benutzerprogramm (kein manueller Halt-Lauf). |
| **S8a, Variante B (2026-12-03)** | Ein Umsetzungsschnitt für Render-Trigger und persistente Widgets der aktiven Seite (§5.1). |
| **Anzeige bei Trial-Grenzwerten (2026-12-03)** | `gültig`/`valid`/`válido` ist bei `SensorQuality::Valid` fachlich korrekt. S8b entfällt. `roh`/`raw`/`crudo` ist der lokalen Rohbasis vorbehalten. Die endgültige Abnahme der Trial-Parameter läuft über ihre eigenen Gates. |
| **D9 (2026-12-03)** | Der qualifizierte Web-Vertrag gilt auch im Trial. C0 prüft Wert und Qualität im Browser und die korrekte Kennzeichnung alter Daten (§8). |
| **D6** | Numerische Trialparameter und C2-Thermik-/Sicherheitsgrenzen werden **nicht erfunden und nicht jetzt freigegeben**, sondern an getrennten Gates anhand tatsaechlicher Parameter/Aufbau (§7). |
| P-1 (Review) | `Ki = 0` verworfen: `validDirectionParameters` fordert `Ki > 0` fuer alle vier PI-Saetze. |
| P-2 (Review) | `S-A ODER S-B` entfernt: C2 braucht **beide** Ebenen (Firmware-Cutoff **und** unabhaengige Schutzebene), nicht gegeneinander aufgerechnet. |
| P-3 (Review) | Trial-Plannerwerte: Geltung, semantischer Cleanup, Provenance-Kanon, G4 auch bei Confirm/Revalidate, C1 ohne Summer. |

## 1. Ziel und Nicht-Ziele

Ziel: (1) echte DS18B20-Temperaturen mit der zugehörigen Qualität lokal anzeigen,
(2) echte Messwerte kontrolliert in
Qualitaets-, Regelungs- und Sicherheitskette, (3) Schliessen der tatsaechlich
fehlenden Parameter-, Verbindungs-, Start- und Safety-Bausteine, (4) ein
beaufsichtigter integrierter Regelversuch ueber den Produktpfad, dessen
Ergebnisse #32/#33/#34/#35 zugeordnet werden.

Aktuelles Ziel nach C0 ist die Teilaktualisierung der aktiven LVGL-Seite mit
gemessenem Ressourcennutzen und erneuter aktorloser C0-Abnahme. Web-Serialisierung,
Sensorqualitätspipeline, Regelung, Safety, Touch-Routing und Hardwareumfang
bleiben außerhalb von S8a/S9.

Nicht-Ziele: keine Wiederholung von Luefterpuls-, unbelastetem H-Bruecken-,
Sensor-Grund- oder Stabilitaetstests; kein paralleler Testcontroller, keine zweite
Aktorsteuerung, keine zweite DS18B20-Pipeline, kein Sensorzugriff im Renderer; keine
Peltierfreigabe/`ACTUATOR_RELEASE`; Release-Image bleibt fail-closed;
keine finalen #35-Sicherheitsgrenzen erfinden; kein Summer; Offsets/Thermik #34,
finale Parameter #35, Fehlerinjektionen #36, Langzeittest #37.

## 2. Verifizierte Ausgangslage (Code `main` `124418a`)

- `app_main.cpp`: Sampler laeuft (Budget 4096/2/1); Quellen speisen
  `ControlSensorEvidenceProducer`; Qualitaetskonfiguration
  `kSensorQualityConfigUnconfiguredUntilIssue35 = std::nullopt` ⇒ `sample()` liefert
  keine Evidenz (`control_sensor_evidence.cpp`).
- `FermentationApplication::refreshUiSnapshot()` baut die Temperaturen
  ausschliesslich aus `resolveRuntimeEvidence().plausibility` (gespeist von
  `publishOwningRuntimeEvidence`); ohne Evidenz leere Snapshots ⇒ Display leer.
  `valueOf()` faellt auf `rawCelsius` zurueck, auch bei `Stale`/`Failed`.
- Renderer (`main/fermentation_ui_renderer.cpp`) zeigt Wert, Qualitaetstext und auf
  der Diagnoseseite Roh-/korrigiert-/gefiltert-Wert und Alter; Web-Codec
  (`web_json_codec.cpp`) emittiert `valueCelsius` (null wenn fehlend) und
  `quality`-Name.
- `ControlChainParameters` = Unconfigured-Konstante (`0`) ⇒ Regler
  `Unavailable/NoCommissioning`. `validDirectionParameters` fordert
  `Kp>0`, **`Ki>0`**, Neutralband>0, `0<maxQuote≤1` fuer alle **vier** Saetze,
  dazu `maximumIntegrationStepMillis>0` und geordnete Luftlimits
  (`temperature_control.cpp:14-43`).
- `ActuatorPlannerParameters` ausschliesslich aus persistiertem
  `ServiceConfiguration.actuatorPlannerParameters` (Codec V2), Fresh-Start-Snapshot
  via `FreshStartSnapshotProvenance::fromRuntimeLease`, `planner_->beginRun`;
  **kein Produktions-Writer**. Provenance bleibt actor-frei
  (`run_persistence_coordinator.cpp`).
- `kManualRunLimitsOwnerAvailable = false` sperrt nur manuelle Laeufe/Kuehlplaene,
  nicht `prepareStartProgram`. `prepareStartProgram` und
  `revalidatePreparedRequest` (Confirm) pruefen **keine** Regelbereitschaft.
- `ActuationInterlock` (#24): Evidenzfelder ohne Temperaturschwellen; Faults
  (`FaultCode`, `kFaultCount = 8`): Konfiguration, Persistenz, Sensor, Watchdog.
  Er haelt keinen eigenen Latch. Im Code existiert **kein** Eingriffs-/
  Notgrenzen-Mechanismus, kein Trend- und kein Kuehlkoerper-Uebertemperaturschutz;
  `CommandKind` enthaelt keinen Fault-Eintritt; `FaultCode` wird nur ueber
  `requireService(...)` (Lifecycle `ServiceRequired`, Wiederanlauf per Neustart)
  sichtbar gemacht. Ein allgemeiner Fault-Reset-/Service-PIN-Pfad ist fuer
  Temperaturfehler **nicht** vorhanden (nur `applyExternalWatchdogFaultReset`).
- Positiver Gesamtpfad ist digital bewiesen (`SIM-218-01`) mit
  `testChainParameters()`, `testPlannerParameters()`, `testQualityConfig()`;
  das Produkt scheitert an Quellen von Werten/Writer/Admission/Safety, nicht an der
  Kettenlogik.
- Aussenluefter-Nachlauf: Planner-Semantik vorhanden (`SIM-218-05/-08`); Summer: nur
  Ausgangs-Sink (`ready_inactive`), kein Treiber (jetzt D7: entfaellt).

## 3. Spur der Aktorfreigabe-Evidenz (alle Felder aus aktuellem Zustand, keines hart `false`)

| Feld (`ActuationEvidence`) | Produzent (`tickControlChain`) | Produkt heute |
|---|---|---|
| `bootValidationComplete` | `lifecycleState_ == Ready` | erfuellbar |
| `configurationValidated`, `-ServiceMode` | Runtime-Lease + Epoche | erfuellbar |
| `persistenceValidated`/`-LoadStatus` | Coordinator + `applicationReadiness()` | erfuellbar |
| `explicitActivationRequested`, `activationKind`, `processActivationApplied` | `freshStartActivation_` (nur expliziter Start) | erfuellbar |
| `plannerEvidenceValidated` | `classifyActuatorPlannerParameters(planner.parameters())==Valid` | **nie** (G3) |
| `sensorEvidenceValidated` | `freshPublication` | **nie** (G1) |
| `peltierSensor` (Kuehlkoerper) | `owningRuntimeEvidence_.cooling` | **nie `Valid`** (G1) |
| `sensorSelectionRuntime`, `actuatorPlanner` | Run-Zustand/Planner | erfuellbar |

Start-Admission (`makePreparedRequest`/`revalidatePreparedRequest`) verlangt
`safetyAllowsStart && airSensorValid && coolingSensorValid`; ohne Evidenz ist jeder
Start `Unavailable`. Begriffe: **`Unavailable`** = manuelle Laeufe (O5) oder fehlende
Sensorevidenz; **`Unconfigured`** = PI/Planner-Parameter alle `0` (`NoCommissioning`);
**`NotAllowed`** = Interlock ≠ `Allowed`.

## 4. Lueckenliste (V vorhanden/nur konfig, X fehlende Verbindung/Quelle, S echte Safety-Voraussetzung)

| Nr. | Luecke | V/X/S | Issue / Schnitt |
|---|---|---|---|
| G0 | Keine Messwertanzeige ohne Producer-Evidenz | X | S1 |
| G1 | `SensorQualityConfig` ohne Werte; ein Config fuer alle Rollen (Kuehlkoerper-Bereich abweichend) | V + Werte | #35 / S3 (Rolle), Werte §7 |
| G2 | PI-/Policy-/Luftbegrenzungswerte | V + Werte | #35 / §7 |
| G3 | Planner-Parameter ohne Writer | X + Werte | S4 |
| G4 | Start ohne Regelbereitschaft (stiller Lauf ohne Regelung sobald Sensoren `Valid`; gilt auch beim Confirm) – Klasse „Ready ohne Kette“ aus #219 | X | S2 |
| G5 | Manuelle Lauflimits (O5) | Owner | D4: nicht noetig fuer Programmstart |
| G6 | **Firmware-Temperaturschutz** (Kuehlkoerper/Luft Grenzen, Trend, fehlende/alte/fehlerhafte Werte → Peltier AUS, Latch/Rearm, Nachlauf) | **S – nicht erfuellt** | S6 (Pflicht vor C2) |
| G7 | Einmalige Temperatursicherung/Ueberstromsicherung am Bench-Aufbau | S (Hardware) | G-C2 Vorbedingung; #35 |
| G8 | Summer | entfaellt (D7) | – |
| G9 | Kein Luefter-Tacho | S | #35/#36 |
| G10 | `thermalCompatibility` bleibt `Unavailable` (kein Produzent); Wirkung auf Produkt-Sensormodus pruefen | V/X | S3 |

## 5. Teil A – Echte Temperaturen auf dem Display (S1)

Entwurf (kleinster Pfad, keine zweite Pipeline, keine Veraenderung der Evidenz):

- **Quelle:** dieselben drei `ITemperatureSource`-Referenzen des vorhandenen
  `ControlSensorEvidenceProducer` (`read()` je Kanal). Die in `app_main` bereits
  gelesenen Rohproben werden **einmal je Schleife** als schmaler, rein anzeigender
  `RawTemperatureSample`-Satz (je Rolle: Status, Celsius, Messzeitstempel, Identitaet)
  an die Application gegeben: `publishRawTemperatureSamples(...)`, gespeichert unter
  dem vorhandenen Application-Lock in einem eigenen Member.
- **Isolation:** `owningRuntimeEvidence_`/`publishOwningRuntimeEvidence`,
  `resolveRuntimeEvidence`, `validSensor`, Start-Admission, Interlock, Planner und
  Persistenz bleiben **unveraendert** und lesen die Anzeige-Eingabe nicht. (Der
  Firmware-Temperaturschutz S6 liest dieselben Rohproben ueber eine **eigene**,
  getrennte Leseseite; die Anzeige beeinflusst ihn nie.)
- **Frische zur Anzeigezeit:** `refreshUiSnapshot()` bewertet mit **einer**
  monotonen Zeitablesung (`timeSource_`) das Alter = jetzt − Messzeitstempel;
  angezeigt wird nur bei `status==Ok` **und** Alter ≤ `kRawDisplayMaxAgeMs`
  (**5000 ms**, Ownerentscheid D3). Ohne neue Proben verschwindet der Wert dadurch
  von selbst (digital mit virtueller Zeit testbar).
- **Vorrang:** die Herkunft der qualifizierten Evidenz entscheidet (§5.2): stammt der
  Snapshot einer Rolle aus einer Qualitäts-Pipeline, gilt die qualifizierte Basis, auch
  ohne Wert; sonst die Rohbasis.
- **Projektion:** `TemperatureView` erhaelt `TemperatureValueBasis
  {Qualified, RawUnqualified}` (Standard `Qualified`); bei Rohbasis bleibt
  `SensorQualitySnapshot.quality = Stale` (nie `Valid`), `rawCelsius`,
  `lastAcceptedSampleAgeMs`, `identity` werden gesetzt. **Kein** neuer
  `SensorQuality`-Wert (Enum haengt in Persistenz-/Web-Codec und Renderer).
- **Renderer/Text:** Rohbasis zeigt den neuen Textschluessel `quality-unqualified`
  (Warnton) statt `quality-stale`; eine gemeinsame Hilfsfunktion in
  `fermentation_ui_text` liefert das Qualitätslabel für Temperaturstatus und
  Diagnose. Qualifizierte `Valid`-Werte erscheinen als `gültig`. Die Home-Kacheln
  zeigen `Status` nur bei qualifiziert `Valid`, sonst das Qualitätslabel (§5.2).
  Der Anzeigewert qualifizierter Evidenz auf Home und Statusseite ist nie der Rohwert
  (§5.2); die Diagnoseseite zeigt die diagnostischen Werte mit Label bzw. Alter. Ein
  alter Wert erscheint nie ohne Warnung/Alter als „live“.
- **Web (D3/D9):** `web_json_codec` liefert bei qualifizierter Qualität `Valid`
  und endlichem Messwert `quality="valid"`, `valid=true` und `valueCelsius`.
  Bei `Stale`/`Failed` liefert er die jeweilige Qualität, `valid=false` und
  `valueCelsius=null`. Die lokale Rohbasis bleibt wire-seitig `stale` ohne Wert.
- **`app_main` in S1:** `publishControlSensorEvidence` publiziert die Rohwerte
  neben der qualifizierten Evidenz.

Tests (digital): frischer Rohwert → Anzeige `RawUnqualified`, Qualitaet nie
`Valid`; `MissingSample`/`CrcFault`/`BusFault`/zu alt → kein Wert; Ablauf ohne neue
Proben (virtuelle Zeit 5 s); Rolle folgt der gespeicherten ROM-Bindung (Quelle
liefert die Rolle); Vorrang nach Herkunft (§5.2); **Isolation:**
`resolveRuntimeEvidence`/`validSensor`/Start-Admission/Interlock/Persistenz bleiben
bitgleich ohne/mit Rohanzeige; Renderer-Text (Status/Diagnose); Web-JSON unveraendert.

### 5.1 S8a – Render-Trigger und persistente LVGL-Widgets

**Ist-Code und Render-Trigger (B1).** `fermentation_ui_models.cpp` vergleicht
`valueCelsius` und die Felder aus `equalQuality` exakt, einschließlich
`lastAcceptedSampleAgeMs` und `lastValidSampleAgeMs`. Der native C0-Nachtest
belegte fortlaufend wechselnde `refreshRevision` für beide Temperaturbasen. Auch neue Sensorproben
mit gleichem Ausgabetext ändern damit den Render-Key. `makeRepresentativeScreen()`
reserviert je Aufruf `kMaximumDrawCommands` und erzeugt weitere temporäre Daten.
`render()` baut danach den bisherigen Widgetbaum neu auf. B1 zur Plan-SHA
`9e2e877a96f1ee30dbb3db4f47726097b0f1f8fa` setzt deshalb bereits vor der
Screen-Projektion an. Maßgeblich sind die Warm-up-Regel in
[RESOURCE_BUDGET_AND_MAINTENANCE](../RESOURCE_BUDGET_AND_MAINTENANCE.md#hauptschleife-und-lokale-ui)
und der [RAM-S4-Vertrag](../audits/R1_RAM_S4_EVIDENCE.md).

`UiRenderGate` vergleicht weiterhin `ScreenRenderKey` vor `render()` und
`makeRepresentativeScreen()`. `FermentationUiRefreshRevisionTracker::publish()`
verwendet für `refreshRevision` den bestehenden Snapshot-Vergleich ohne den
Temperaturvektor. Damit verändern weder exakte Sensorwerte noch die Anzahl,
Qualitätsdetails oder Alter der Proben unmittelbar diesen Teil des Keys. Der
bisherige Vergleich der übrigen Felder bleibt bestehen, einschließlich
sichtbarer Zustandsänderungen, Meldungen und Faults infolge eines Sensorfehlers.
Der recycelte Snapshot erhält weiterhin die vollständigen aktuellen Daten mit
Messpräzision, Basis, Qualität und Altersfeldern. Für den allgemeinen
Snapshot-Vergleich gilt weiter die in Rev. 4 vorgesehene Ausnahme der zwei
Millisekunden-Altersfelder. Sensorqualität, Web, Regelung und Safety greifen
weiter auf ihre bestehenden Daten und Verträge zu.

Der Temperaturanteil von `makeScreenRenderKey()` bildet genau die derzeit
sichtbaren Felder ab und nutzt deren Reihenfolge, Rollenwahl und Pagerfenster
gemeinsam mit der bestehenden Projektion:

- `Home` erfasst die sichtbaren Temperaturkacheln in Zeichenreihenfolge mit
  Anzahl und formatierten Werten.
- `Technical` erfasst die Zeilen im sichtbaren Pagerfenster mit Rolle,
  formatiertem Wert, Qualitätslabel und sichtbarem Farbton. Der Pagerstand mit
  Elementanzahl deckt seine Anzeige und die Verfügbarkeit der Slots ab.
- `Diagnostics` erfasst für die sichtbaren Sensorzeilen das Qualitätslabel
  und den Ton. Je nach Zeile kommen `lastValidSampleAgeMs` in ganzen Sekunden
  (`--` bei unbekanntem Alter) oder die formatierten Roh-, korrigierten und
  gefilterten Werte hinzu. Rolle, Zeilentyp und Sensorzuordnung stammen aus
  derselben Zuordnung wie in `addDiagnosticsRow`, auch wenn die Alterszeile
  außerhalb des Fensters liegt und nur die Wertezeile sichtbar ist.
- Auf den übrigen Seiten ist der Temperaturanteil leer.

Die vorhandenen Formatierer für Temperatur, Diagnose und Alter schreiben
in feste Puffer. Der Key vergleicht die Ausgabebytes der sichtbaren Zahlen
und Platzhalter exakt. Der Renderer verwendet dieselben Formatierer und
übernimmt deren Ausgabe bei der Screen-Projektion. Das Temperaturformat behält
die abgeschnittene Nachkommastelle bei. Die Diagnose behält ihre Rundung,
Ganzzahlgrenzen, Überlaufmarker, Behandlung fehlender und nicht endlicher
Werte und die Unterdrückung von `-0.0`. Qualitätslabel und Ton stammen aus
derselben Auswahl wie im Renderer. Der Key verwendet dafür kleine Marker ohne temporäre
Textpack- oder `TextKey`-Allokation. Die bestehende Locale im Key bleibt die
Schranke für eine neue Übersetzung.

Der Key nutzt den vorhandenen Pagerindex lesend und prüft höchstens die drei
sichtbaren Zeilen bzw. Kacheln mit ihren festen Feldern. Key-Bildung und
Vergleich lesen den recycelten Snapshot ohne `workspace.view()` und ohne
Heap-Allokation. Gleich bleibende Darstellung nach Warm-up überspringt
`makeRepresentativeScreen()` und LVGL vollständig. Wechsel von Text oder Ton,
sichtbares Diagnosealter und Wegfall oder Wiederkehr eines Werts bleiben
erfasst. Die bestehenden Key-Anteile für Seite, Workspace, Katalog, Locale,
Kontakt, Uhr und Netz sowie Touch, Render-Bestätigung und Retry gelten weiter.

**Zuordnung zur aktiven Seite.** Der Renderer besitzt alle direkten Zeichenkinder
des bestehenden Roots. `lv_obj_get_child(root, i)` liefert das Objekt in
Zeichenreihenfolge. Vor jedem Update werden aktive Seite, Kinderzahl und der
vollständige geordnete Strukturvergleich geprüft. Ein kompakter Eintrag hält
`ScreenDrawKind`, die vier `DisplayRect`-Koordinaten und den Wrap-Modus. Der
Renderer prüft die erwartete LVGL-Klasse pro Position und die feste Logoquelle
bei `Logo`. Reihenfolge und Überlagerung entsprechen der Befehlsliste. Semantisch
andere Inhalte am gleichen typ- und geometriegleichen Platz werden als neuer
Text/Style desselben Zeichenplatzes projiziert. Abweichender Typ, Geometrie,
Wrap-Modus, Logoquelle oder geänderte Grundstruktur lösen einen Neuaufbau aus,
ebenso Erstaufbau und Seitenwechsel. Der feste `PressFeedback`-Befehl am Ende
kann unabhängig ergänzt, entfernt oder bei Geometriewechsel ersetzt werden,
sobald die übrige Sequenz vollständig verglichen ist. Damit behält der
Seiteninhalt beim Drücken und Loslassen seine Identität. Ein neuer Befehlstyp
braucht eine ausdrückliche Zuordnung. Befehlsgrenzen und erwartete Typen werden
vor der ersten Mutation geprüft.

**Teilaktualisierung.** Beim kompatiblen Baum liest der Renderer Text mit
`lv_label_get_text()` aus LVGL und vergleicht ihn exakt mit dem tatsächlichen
Zieltext, beim Netzsymbol mit `LV_SYMBOL_WIFI`. `lv_label_set_text()` läuft
nur bei einer Abweichung. Für Label und Füllung werden nur geänderte sichtbare
Farbwerte gesetzt. Verglichen werden die lokalen LVGL-Style-Werte mit den
aus `themeColor565` abgeleiteten LVGL-Farben. Feste Eigenschaften (Position,
Größe, Font, Wrap/Clip, Opazität, Rahmen und Radius) werden bei Anlage gesetzt.
Das Logo verwendet den bestehenden festen Deskriptor. Root-Hintergrund einmal
bei Initialisierung setzen. Die LVGL-Setter und die Objektanlage/-löschung
übernehmen die Invalidierung. Ein normales Wertupdate braucht keinen Aufruf
von `lv_obj_clean()` oder `lv_obj_invalidate(state.root)`.

Der QR-Befehl hat einen Platz auf `HeaderNetwork`. LVGL 9.6 speichert den Inhalt
selbst, bietet öffentlich aber keinen Payload-Getter. Für den Vergleich genügt
ein SHA-256-Digest des kodierten Payload-Strings im Renderer über das bereits
gebundene mbedtls. Digest und Gültigkeitsflag existieren nur für den aktiven
QR-Platz und gehen weder in Logs noch in Persistenz. Eine reine IP-, Sprach- oder
Uhränderung kodiert den QR nicht erneut. Payload-Wechsel aktualisieren ihn im
bestehenden Objekt. Wegfall des Netzzugangs entfernt den QR. Die bestehende
WLAN-Payload-Erzeugung bleibt die einzige Quelle seines Inhalts.

**Lock und Wiederanlauf.** Projektion erfolgt wie bisher vor dem Port-Lock.
Alle LVGL-Lesezugriffe, Änderungen, Fallbacks und Teardown laufen unter
`lvgl_port_lock()`. Bei Lock-Timeout bleibt der vorhandene Baum unangetastet.
Bei erkennbaren allgemeinen Fehlern nach Beginn einer Mutation (z. B. Objekt
fehlt oder ein Label-Setter hat seinen Zieltext nachweislich nicht gespeichert)
wird der unvollständige Baum unter Lock bereinigt und die Zuordnung verworfen.
Für den QR-Fehlerpfad wird das fehlgeschlagene QR-Objekt samt altem Bitmap durch
das bestehende `QR unavailable`-Label an diesem Platz ersetzt. Bleibt die
Grundstruktur kompatibel, wiederholt der nächste Versuch nur die fehlende
QR-Aktualisierung an diesem Platz und setzt weitere Widgets nur bei Änderungen.
Ein wiederholter QR-Fehler lässt das bestehende Fallback stehen. Schlägt auch
dessen Anlage fehl, greift dieselbe Bereinigung wie bei einem allgemeinen
Fehler. Stilsetter ohne Rückgabestatus werden bei relevanten Fehlerfällen über
den tatsächlich gesetzten lokalen Wert geprüft. Die Grenzen der von LVGL
erkennbaren Fehler werden in der Evidence festgehalten. Ein injizierter
Fehlschlag nach bereits ausgeführtem Setter prüft den Wiederanlauf gezielt.

`render()` liefert `true` erst nach erfolgreicher Projektion in LVGL. Der
Aufrufer bestätigt erst dann `markRendered()`. Nach `false` verwirft
`UiRenderGate` die Bestätigung des bisherigen Schlüssels und prüft den jeweils
aktuellen Schlüssel beim nächsten durch das RAM-Gate zugelassenen Durchlauf.
Damit greift der Retry auch für A → fehlgeschlagenes B → A. Die LVGL-Task
übernimmt den physischen Paneltransfer weiterhin asynchron. Ein erfolgreicher
Objektupdate ist allein kein Nachweis für den Transfer oder die Anzeige am Gerät.

**RAM-Auswirkung.** Für derzeit `kMaximumDrawCommands = 104` ist eine feste,
zeigerlose Tabelle unter `ProductiveLvglRenderer::Impl` vorgesehen. Mit acht
Byte Geometrie und je einem Byte Typ und Flags ergibt sich als Planwert
1040 Byte für die Tabelle, zuzüglich Seiteneintrag, Zähler, eines QR-Digests und
der begrenzten Temperatur-Anzeigewerte in den beiden bestehenden Schlüsseln des
Gates. Die konkrete Xtensa-Größe (`sizeof`, Alignment, Ort im Heap bzw.
Main-Stack) wird separat ausgewiesen. LVGL besitzt Texte und Kinderliste.
Das Screen-Modell lebt nur für den jeweiligen Render. Begrenzung und Hysterese von `UiMemoryGate`,
LVGL-Pool, DMA-Puffer und Task-Stack-Größen bleiben verbindlich. Die Tabelle
braucht keine Allokationen pro Wertwechsel.

**Digitale Nachweise.** `test_fermentation_ui_models`, `test_raw_temperature_display`,
`test_renderer_boundary`, `test_ui_steady_state_allocations`,
`test_press_dispatcher` und direkt betroffene Web-Konsumenten nutzen. Prüfen:

- Mit `test_ui_steady_state_allocations` nach Warm-up viele neue Proben
  einspeisen, mit unterschiedlichen internen Werten und gleicher sichtbarer
  Formatierung (z. B. 21.412 und 21.437 °C in `Technical`). Bei sonst gleichen
  Render-Eingängen sind die volle Screen-Projektion und gezählte
  C++-Heap-Allokationen im bestehenden UI-Pfad jeweils null. Prüfen, dass der
  Snapshot die neuen genauen Werte führt. Gleiches auf einer Seite ohne
  Temperaturfelder und für ausschließlich außerhalb des Diagnosefensters
  geänderte Werte und Alter nachweisen. Am produktiven LVGL-Pfad müssen auch
  Setter und Widget-Neuerstellungen in diesen Fällen ausbleiben.
- Stabile Revision bei reinem Altersfortschritt in beiden Temperaturbasen.
  Geänderte formatierte Werte, sichtbare Sekundengrenze und Diagnoseübergang
  von/zu `--`, Qualitäts-/Fehlerwechsel sowie Pagerfenster und Rollenwechsel
  müssen die erforderlichen Aktualisierungen auslösen. Vergleich mit den
  gezeichneten Texten an Formatgrenzen, einschließlich Ganzzahl- und
  Überlaufgrenzen, nicht endlicher Werte und der Darstellung der Null in der
  Diagnose.
- Rohwertablauf an der 5000-ms-Grenze, fehlend/Fehler, qualifiziert
  `Valid` → `Stale`/`Failed` → `Valid`, korrekte DE/EN/ES-Texte und Web-JSON.
  Evidenz, Admission und Interlock weiter über die vorhandenen Konsumententests
  prüfen.
- Widget-Nachweis am produktiven LVGL-Pfad mit Identitäten und Operationszählern.
  In der stabilen Ansicht nach Warm-up erzeugen unveränderte Schleifen keine
  neuen Widgets, Setter oder Vollaufbauten. Bei verschiedenem internem Wert mit
  identischem Anzeigetext bleiben diese Zähler ebenfalls unverändert. Ändert
  sich eine formatierte Temperatur, erhalten nur die dazugehörigen Widgets
  Text-/Style-Updates, alle übrigen behalten Identität und Inhalt.
- Strukturwechsel, Navigation, Pager, Dialog, Sprache, Status und Netz/QR
  inklusive IP-Wechsel und Wegfall, Press-Feedback und Release, Lock-Timeout,
  injizierter Abbruch nach Teilmutation, QR-Fehler/Fallback und A → B-Fehler → A.
  Nach Retry stimmt die vollständige sichtbare Projektion und jede Position hat
  genau ihr vorgesehenes Objekt. RAM-Skip, Hysterese, Touch-Gates und fehlende
  Bestätigung bei `false` regressionsprüfen.

Die Native-Tests decken Modell, Schlüssel, Gate und Touch-Vertrag ab. Aufrufe,
Objektidentitäten und Fehler im konkreten LVGL-Pfad werden mit den begrenzten
Messpunkten aus §8 belegt. Builds und native Modelltests allein belegen diese
Gerätepfade nicht.

### 5.2 S10 – Kein ungültiger Wert ohne Warnung (Home und Statusseite)

**Befund (C0 2026-12-03 am Gerät beobachtet, nativ reproduziert).** Die Home-Kacheln
zeigen immer die Überschrift `Status` und `TemperatureView::valueCelsius` ohne
Qualität. `valueOf` in `fermentation_application.cpp` fällt ohne gefilterten und
korrigierten Wert auf `rawCelsius` zurück; die Pipeline behält diesen bewusst
unabhängig von der Plausibilität. Reproduziert mit Trial-Grenzwerten:
nach Ausfall `Status` / `21.3 C`; nach unplausibler Probe und Ausfall sowie bei
unplausibler **erster** Probe (`Stale` ohne Filterwert) `Status` / `112.1 C`.
Rückfall und Kacheln bestehen bereits auf `main` `124418a`.
[Reproduktion](../audits/pr221-s10/home_stale_repro.cpp.txt),
[Ergebnis](../audits/pr221-s10/home_stale_repro.result.txt) (3 von 3 Fällen verletzen
die Erwartung `--.- C`).

**Massgeblicher Vertrag.**
[SENSOR_TUNING_COMMISSIONING](../SENSOR_TUNING_COMMISSIONING.md) „Qualitätszustände“:
bei `STALE` wird der „letzte gültige Wert“ nur „sichtbar veraltet“ geführt;
[SAFETY_COMPONENT_FAULTS](../SAFETY_COMPONENT_FAULTS.md) „Sensorzustandsfolge“ ebenso.
Abschnitt „Rohwertanzeige“: fehlende, fehlerhafte oder zu alte Rohwerte werden nicht
angezeigt. Ein nicht plausibilisierter Rohwert ist kein letzter gültiger Wert. Für
`FAILED` ist keine Weiteranzeige eines Werts vorgesehen.

**Qualifizierungsbasis getrennt von der Wertverfügbarkeit (B1).** Heute entscheidet
`addTemperature` (`fermentation_application.cpp`) mit `qualifiedValue.has_value()`
zugleich über den Wert **und** über den Wechsel auf die Rohbasis. Entfiele nur der
Rohwert-Rückfall in `valueOf`, wechselte eine konfigurierte Rolle ohne Filter- und
Korrekturwert bei frischer technischer `Ok`-Probe auf `RawUnqualified` und zeigte den
unplausiblen Wert als `roh`. Beide Entscheidungen werden deshalb getrennt.

Vorhandene Felder genügen dafür nicht verlässlich: Eine unkonfigurierte Rolle behält
den Standard-Snapshot (`control_sensor_evidence.cpp`), eine konfigurierte Pipeline ohne
akzeptierte Probe sieht gleich aus (`quality=Stale`, alle optionalen Felder leer);
`lastAcceptedSampleAgeMs`, Identität oder ein Temperaturfeld wären nur ein Rückschluss.
Die Herkunft wird daher dort festgehalten, wo sie entsteht.

**Vertragsänderung eines öffentlichen Typs (`device_platform`, ADR-013 und lokale
`AGENTS.md`).**

- `device_platform::SensorQualitySnapshot` erhält direkt hinter `quality` das
  anwendungsneutrale Merkmal `fromQualityPipeline` (Standard `false`). Allein
  `SensorQualityPipeline::snapshot()` setzt `true`. Es ist keine zweite
  Qualitätsberechnung und ändert keine Bewertung; es wird weder persistiert noch
  übertragen (Persistenz und Web kopieren Felder einzeln).
- Damit gilt je Rolle: konfigurierte Pipeline `true`; unkonfigurierte optionale
  Produktrolle `false`; Produktprofil ohne Konfiguration (keine publizierte Evidenz)
  `false`; sind Luft oder Kühlkörper unkonfiguriert, publiziert der Producer wie bisher
  gar keine Evidenz, alle Rollen `false`.
- Geprüfte Alternative: ein Flag je Rolle in `CrossRolePlausibilityContext`, gesetzt vom
  Producer. Nicht gewählt, weil es die Herkunft neben statt am Snapshot führt, jede
  weitere Quelle es getrennt konsistent halten müsste und der Anwendungskontext mehrerer
  Auswerter erweitert würde.
- `equalQuality` vergleicht das Merkmal nicht: Ein sichtbarer Unterschied entsteht nur
  über `TemperatureView::basis` bzw. Wert und Qualität, die bereits verglichen werden.
- Dokumentationsfolge: Feldkommentar im Header. Eine normative Feldliste des Snapshots
  ausserhalb historischer Aufgabenpläne wurde nicht als zu ändern festgestellt; die
  Anzeigeregel wird in `SENSOR_TUNING_COMMISSIONING` („Rohwertanzeige“) um „Rohbasis nur
  ohne Qualitäts-Pipeline der Rolle“ ergänzt.
- `begin()`/`beginPersistent()` setzen die Evidenz auf den Standard zurück. `app_main`
  publiziert je Schleife Rohproben und Evidenz vor dem nächsten Rendern
  (`publishControlSensorEvidence`); diese Reihenfolge bleibt.

**Änderung 1 – Projektion (`addTemperature`).** Allein das Merkmal entscheidet über die
Basis; kein Rückschluss aus vorhandenen oder fehlenden Temperaturwerten.

1. `fromQualityPipeline == true`: *qualifizierte Basis*. `valueCelsius` ist der
   gefilterte, sonst der korrigierte Wert, sonst leer; **nie** `rawCelsius`. Kein Wechsel
   auf die Rohbasis.
2. `false`: *Rohbasis* nach den bestehenden Regeln (frisch, `Ok`, höchstens
   `kRawDisplayMaxAgeMs`); ohne frische Probe kein Wert.

Im Produktcode erzeugt nur die Pipeline qualifizierte Snapshots. Testfixtures, die
qualifizierte Evidenz von Hand publizieren, setzen das Merkmal; zu prüfen und bei Bedarf
anzupassen: `test_actuator_planner_writer`, `test_fermentation_ui_commands`,
`test_issue144_run_identity`, `test_press_dispatcher`,
`test_r1_control_chain_integration`, `test_sensor_commissioning`,
`test_ui_steady_state_allocations`, `test_user_settings_application`,
`test_web_application_routes`.

Folgen für Home **und** Statusseite:

| Zustand der Rolle | Wert |
|---|---|
| qualifiziert `Valid` | gefiltert (wie bisher) |
| qualifiziert `Stale` mit Filterwert | letzter gültiger Wert, bleibt sichtbar |
| qualifiziert `Stale` ohne Filterwert | `--.- C` |
| qualifiziert `Failed` | `--.- C` |
| lokale Rohbasis | frischer Rohwert (unverändert) |

**Änderung 2 – Kennzeichnung auf Home (`main/fermentation_ui_renderer.cpp`).** Die
Kachelüberschrift bleibt nur bei qualifiziert `Valid` `Status`; sonst zeigt sie das
bestehende Qualitätslabel (`veraltet`, `Fehler`, `roh`) im Warnton über
`temperatureQualityTextId`/`temperatureQualityTextKey` und `temperatureStatusTone`.
Überschrift, Ton und die entsprechenden Felder des Home-Render-Keys stammen aus
denselben Helfern. Der Key ändert sich auch bei gleichem Zahlenwert und sichtbarem
Labelwechsel, sonst nicht; eine unveränderte Darstellung bleibt allokationsfrei
(S8a-Invarianten: Teilupdate, gleiche Anzahl Zeichenbefehle).

**Sichtbare Folge auch im Produktprofil (Teil von D10).** `esp32_release` hat keine
Qualitätskonfiguration: Home zeigt dort bei frischen Werten dauerhaft `roh` im Warnton
statt `Status`, ohne frische Probe `veraltet` mit `--.- C`.

**Betroffene Dateien:** `sensor_quality_snapshot.hpp`, `sensor_quality_pipeline.cpp`
(`device_platform`, ADR-013: portabel, ohne Fachbegriffe), `fermentation_application.cpp`,
`main/fermentation_ui_renderer.cpp`, `SENSOR_TUNING_COMMISSIONING.md` und Tests.

**Unverändert:** Qualitätsbewertung und `rawCelsius` der Pipeline, Diagnoseseite
(diagnostische Rohdaten mit Label bzw. Alter bleiben sichtbar), Web-Vertrag
(`valueCelsius` nur bei `Valid`), Evidenzverbraucher, Regelung, Interlock,
Temperaturschutz, Schutzparameter, Persistenz, Texte und Layout.

**Regressionstests (versioniert).** Die drei Fälle der
[Reproduktion](../audits/pr221-s10/home_stale_repro.cpp.txt) werden Teil der Testsuite
(neues `test/test_temperature_display_validity`). Sie laufen über den echten Pfad
Producer → `FermentationApplication` → `uiSnapshot()` → `makeRepresentativeScreen()`
(Home **und** Statusseite, `FermentationUiPage::Technical`) mit Trial-Qualitätsgrenzen;
Rohproben und Evidenz werden wie in `app_main` beide publiziert, die technische Probe
ist also frisch:

| Fall | Erwartung auf Home und Statusseite (`FermentationUiPage::Technical`) |
|---|---|
| T1 Ausfall nach gültigen Werten (`Failed`) | `--.- C`, `Fehler` |
| T2 Probe 112,125 °C `Ok`, danach Ausfall | `--.- C`, `Fehler`, nirgends `112` |
| T3 erste Probe 112,125 °C `Ok`, frisch | qualifizierte Basis, `--.- C`, `veraltet`, nicht `roh` |
| T4 `Failed`, frische plausible `Ok`-Probe während unvollständiger Wiedererkennung | `--.- C`, `Fehler`, nicht `roh` |
| T5 unkonfigurierte optionale Produktrolle, Luft/Kühlkörper konfiguriert | Produkt `roh` mit frischem Wert; übrige Rollen qualifiziert |
| T6 Produktprofil ohne Konfiguration | `roh` mit frischem Wert; nach Ablauf `--.- C`, `veraltet` |
| T7 spätere gültige Werte nach Wiedererkennung | `Valid`: Wert, Home `Status` |
| T8 einzelne Fehlprobe nach `Valid` | letzter gültiger Wert, `veraltet` |

Dazu: Pipeline-Test (`snapshot()` setzt das Merkmal, der Standard-Snapshot nicht);
Render-Key bei `Valid`→`Stale` mit gleichem Wert und bei `Stale`→`Failed` geändert, bei
unveränderter Darstellung gleich; bestehender Allokationstest um die Home-Ansicht mit
Label ergänzt; DE/EN/ES samt Kachelbreite. Statische Prüfung aus den
ELF-Strukturgrößen (Verfahren wie bei S8a), dass `sizeof(SensorQualitySnapshot)` im
Xtensa-Build unverändert bleibt; andernfalls Zuwachs ausweisen (die Stack-Reserve ist
ein offener Punkt). Alle bestehenden Konsumenten (Sensorpipeline, Rohanzeige,
UI-Modelle, Renderer, Press-Dispatcher, Web-Codec/-Routen, Allokationstest,
Regelketten-Integration, Persistenz-/Recovery-Tests mit Snapshots). Beide Profile,
Trial-Build, Builder-Self-Check; danach Review gemäss `AGENT_WORKFLOW` (Fix
Verification oder nach Reviewerurteil Full Review).

**Nicht Teil von S10 und weiterhin offen:** der beobachtete Whitescreen; die nicht
erklärte `nvs`-Hashabweichung; offene Geräte- und Webnachweise; die technisch als `Ok`
gemeldete Rohprobe 112,125 °C am Treiber-/Samplingpfad und ihre Wirkung auf S6. Aus dem
Anzeigefix folgt keine Validierung des Sensor- oder Schutzpfads. Dieses Delta umfasst
keine Gerätearbeit; ein späterer Gerätenachweis braucht ein neues Image mit neuem Hash
und eigenen Gates.

## 6. Teil B – Regelbereitschaft, Parameterquellen, Planner-Writer

### 6.1 Start-Admission „Regelbereitschaft“ (G4, S2)

`prepareStartProgram` verweigert mit dem bestehenden `Unavailable`, wenn nicht
gilt: Kette vorhanden **und** `classifyTemperatureControlParameters(PI)==Valid`
**und** `classifyActuatorPlannerParameters(Lease-Parameter)==Valid` **und**
`thermalSafety == Ok` des Firmware-Temperaturschutzes (S6) auf **frischen, aktuell
evaluierten, gueltigen Rohproben** (nicht nur „konfiguriert und nicht `Tripped`“:
`Unconfigured`, `Blocked`, `Tripped`, fehlende/alte/fehlerhafte Rohproben oder eine
verletzte Temperatur-/Trendgrenze verweigern den Start; keine vorgespiegelte
`Ok`-Evidenz). Die Pruefung liegt
**vor** jeder identitaets-/persistenzwirksamen Nebenwirkung (vor
`runIdentity_->allocateForApplication()`), wird in
`revalidatePreparedRequest` (Confirm/Revalidate) wiederholt und gilt nach
Rebuild/Recovery. Das schliesst den Fall „Sensoren zunaechst qualifiziert, aber
PI-/Planner-Snapshot fehlt“ und den Fall „Lauf aktiv bei `Blocked`“ (Klasse „aktiv
ohne wirksame Regelung“). Zustandssprung zwischen Prepare und Confirm (z. B.
`Ok` → `Blocked`/`Tripped`/Stale/Grenzverletzung) wird beim Confirm erneut
bewertet und verweigert. Keine Parallelsafety, nur eine zusaetzliche
Bedingung in der bestehenden Admission.

### 6.2 Parameterquellen und Trial-Profil (S3–S5)

- **Release/Produkt:** unveraendert die benannten Unconfigured-Konstanten;
  `peltier_composition_guard`/`SIM-218-00` bleiben gruen; Release enthaelt keine
  Trial-Symbole (`strings`-/Guard-Test).
- **Trial-Image:** eigener Bring-up-Build mit `APP_R1_CONTROL_TRIAL`
  (`esp32_bringup`, wechselseitig ausgeschlossen mit den #30/#32/#33/#90-Harnesses,
  nie Release; eigenes Buildskript mit Release-Verbot; Boot-Warnung
  `TRIAL_NOT_COMMISSIONED`). Compile-time: `SensorQualityConfig` je Rolle
  (Kuehlkoerper getrennt, kleine Producer-Erweiterung S3), `ControlChainParameters`.
  Das nach §8 gepruefte C0-Image dient auch als Basis fuer C1→C2 mit
  phasenweisen Gates. Muessen sich compile-time Werte (PI/Qualitaet) fuer C2
  aendern, braucht der neue Build ein neues Flash-Gate.
- **Planner-Writer (D2, G3):** `applyActuatorPlannerParameters(...)` nach dem Muster
  `applySensorCommissioning`: validiert per `classifyActuatorPlannerParameters`
  (nur `Valid` oder explizites `nullopt` zum Clear), Revisions-/Lock-Vertrag der
  Service-Commit-Mechanik, nur ueber Trial-UART-Kommandos
  (`planner set|show|clear`), nie aus UI/Web. Provenance bleibt der kanonische Weg:
  der Fresh-Start-Snapshot liest weiter ausschliesslich
  `ServiceConfiguration.actuatorPlannerParameters`; keine Umgehung.
- **Geltung/Cleanup (P-3):** Persistierte Trial-Plannerwerte allein erzeugen **nie**
  eine `ControlRequest`, weil Release-/Nicht-Trial-Images PI-Parameter
  `Unconfigured` haben (G4 verweigert den Start; Interlock/Planner bleiben aus). Sie
  sind dort inert, werden aber nie still akzeptiert: Beim Boot meldet **jedes** Image
  mit Writer-Unterstuetzung einen Status `planner_params=present|absent` und im
  Trial-Image zusaetzlich `matches_trial_profile=0|1`. Cleanup (Ende, Abbruch,
  Reset, vor Reflash eines Nicht-Trial-Images): `planner clear` und anschliessende
  **semantische Verifikation** ueber `planner show` (`absent`) plus erhoehte
  Konfigurationsrevision; **keine** Behauptung identischer Partitionshashes
  (Journal-/Revisionsfortschritt). Der Werksreset entfernt den Slot
  (bestehender Resetpfad; Nachweis per Test in S4). Bei ungeplantem Abbruch ohne Cleanup: der naechste
  Trial-Boot meldet `present`; Cleanup bleibt Pflicht vor Abschluss.
- **C1-/C2-Werte:** siehe §7 und Anhang A.

### 6.3 Programmstart statt manueller Laeufe (D4, G5)

Das erste Trial laeuft ueber ein kurzes Benutzerprogramm aus dem vorhandenen Editor.
`kManualRunLimitsOwnerAvailable` und O5 bleiben unberuehrt; kein Manual-Hold-Scope.

## 7. Firmware-Temperaturschutz (G6, S6) – Voraussetzung fuer jedes C2

Der bestehende Produkt-Safety-Pfad ist `ActuationInterlock` (#24); der Schutz wird
**dort** eingehaengt, nicht parallel. Er ersetzt weder die unabhaengige
Hardware-Absicherung noch ist er hardwareunabhaengig (er faellt bei MCU-Haenger,
Treiberdefekt oder ausbleibender Sensorabfrage aus).

- **Eingaenge:** die Rohproben (Status, Celsius, Zeitstempel, Identitaet) von
  **Kuehlkoerper und Schrankluft** aus denselben Quellen, **unabhaengig** von
  `SensorQualityConfig`/Median/Tiefpass (rohwertbasiert, daher auch ohne G1 wirksam).
  Eigene Leseseite, getrennt von der Anzeige-Eingabe (§5).
- **`ThermalSafetySupervisor`** (`fermentation_app`, abstrakt, keine Hardware):
  Zustaende `Unconfigured | Ok | Blocked | Tripped(Latch, Grund)`.
  - **Grenzen:** obere/untere Eingriffsgrenze und weiter entfernte harte Notgrenze je
    Sensor (Kuehlkoerper, Luft) sowie **Trend** (Anstieg des Kuehlkoerpers je Zeit
    ueber Fenster); Grenzwerte nur innerhalb **firmwarefester** Aussengrenzen
    parametrierbar, geordnet und endlich.
  - **Ungueltige Daten:** fehlend/alt/CRC-/Busfehler/nicht-finit/ausserhalb absolutem
    Messbereich ⇒ sofort `Blocked` (Peltier AUS) und nach firmwarefester Dauer
    `Tripped` (Latch) – fail-closed, nicht durch Trial-PI-/Luftlimits umgehbar.
  - **Eingriffsgrenze/Notgrenze:** `Tripped` verriegelt, beide Richtungen gesperrt, kein
    automatischer Gegenrichtungsversuch im Trial (Versuchszahl `0`).
  - **Nicht konfiguriert:** `Unconfigured` zaehlt wie `Blocked` (Peltier AUS, **kein**
    `Allowed`); im Release dauerhaft so. Es gibt **keinen C1-Bypass** in Interlock,
    Planner oder Start-Admission.
- **Verdrahtung:** neues Feld `thermalSafety` in `ActuationEvidence`, neuer stabiler
  `FaultCode::TemperatureSafetyLimit`, `kFaultCount` 8→9, in `kFaultPriority`; jeder
  Zustand ≠ `Ok` ⇒ Interlock ≠ `Allowed`. Der Latch liegt im Supervisor (Interlock
  bleibt zustandslos). Bei `Tripped` ruft die Application `requireService(
  TemperatureSafetyLimit)` (sichtbarer Sicherheitsfehler im vorhandenen
  Fault-Anzeigepfad; Lifecycle `ServiceRequired`).
- **Lueftersemantik:** Peltier AUS; Aussenluefter-Nachlauf und Innenluefter gemaess
  vorhandener Planner-Semantik (nicht abgeschaltet); Nachweis per Test
  (analog `SIM-218-05/-08`).
- **Rearm (eindeutig, Trial):** Latch ist fluechtig (`SPECIFICATION_REVIEW`: Neustart
  erzwingt vollstaendige Neubewertung); Rearm = Neustart **und** erneutes Setzen der
  RAM-Grenzwerte ueber das geschuetzte Trial-UART-Kommando (`thermal limits set`);
  Parameter stehen **nie** persistent. Ein produktiver Service-PIN-Reset mit
  Stabilitaetspruefung gemaess `SAFETY_COMPONENT_FAULTS.md` existiert nicht und ist
  **kein** Teil dieses PR (→ #35/#36); das wird nicht als erfuellt behauptet.
- **Grenzwerte/Totzeiten/Trend – zwei Konfigurationsstufen (konsistent mit §8):**
  keine Zahl in diesem Plan. Weil der Interlock nur bei `thermalSafety == Ok` freigibt,
  braucht schon C1 eine gueltige Thermal-Konfiguration:
  1. **C1-Thermalkonfiguration (Gate G-P1):** technisch gueltige, als *Trial/C1*
     beschriftete Grenzen (Eingriffs-/Notgrenze, Trend, Mindestframes/Alter) innerhalb
     der firmwarefesten Aussengrenzen, vom Owner zusammen mit Sensor-/PI-/Planner-
     Parametern unter **G-P1** freigegeben, **waehrend der Peltier-Leistungspfad
     nachweislich stromlos** bleibt. Sie ersetzt **nicht** die C2-Thermikgrenzen und
     keine Hardware-Absicherung.
  2. **C2-Thermalkonfiguration (Gate G-P2):** am realen Aufbau (Peltier-Datenblatt,
     Kuehlkoerper, Bench) verschaerfte/angepasste Temperatur-, Trend-, Last- und
     Abbruchgrenzen; werden **vor** C2 per `thermal limits set` neu gesetzt (RAM,
     fluechtig) bzw. bei geaenderten compile-time Werten per neuem Build.
  (Alternative nach Ownerwahl: vor C1 alle geeigneten Grenzen freigeben, falls das
  weniger Komplexitaet bedeutet.) C0 bleibt lesend und actor-frei: keine Pflicht zu
  einer freigegebenen Peltier-/Thermalkonfiguration.

**Zusaetzliche Pruefpunkte im S6-Review:** `requireService(TemperatureSafetyLimit)` sperrt
den Peltierpfad unmittelbar und unterbricht den vorgesehenen Aussenluefter-Nachlauf
nicht (`lifecycleState_ != Ready` aendert `applicationReadiness`, Interlock und
Planner – Wirkung je Konsument nachweisen); alle Konsumenten und Test-Switches des
`FaultCode` fuer die neue ID mitpruefen; `FaultMask` ist `uint16_t` (9 Bits
ausreichend); kein neues Modul nur fuer diese Pruefungen.

Tests (digital): jeder Grund → `Blocked`/`Tripped`, Latch haelt bis Neustart,
Peltier nie bei `Unconfigured`/`Blocked`/`Tripped`, Aussenluefter-Nachlauf im Trip,
Start-Admission (Prepare **und** Confirm) verweigert bei `Unconfigured`, `Blocked`,
`Tripped`, Stale-Rohproben und Temperatur-/Trendgrenzverletzung, auch bei
Zustandssprung zwischen Prepare und Confirm; positive Admission nur bei `Ok` mit
C1-Konfiguration und frischen Rohproben; Fault sichtbar, keine
Beeinflussung durch Anzeige-Eingabe, Release-Default fail-closed.

## 8. Teil C – Gestufter integrierter Regelversuch (Hardware nur nach Owner-Gate)

Alle Stufen laufen ueber den Produktpfad (Programmstart → Regler → Planner →
Interlock → Treiber), nicht ueber UART-Aktorbefehle; kein Summer. **Ein** geprueftes
Image, ein App-only-Flash (separates Gate **G-T**, Hash-Bindung; das verbrauchte
#190-G2 gilt nicht); phasenweise **physische** GOs statt Pflicht-Refash. Ein blosser
Boot mit Trialwerten aktiviert nichts: Regelung braucht expliziten Programmstart,
gueltige PI-/Planner-/Schutzparameter und G4.

| Stufe | Inhalt | Gate | Peltier-Leistung | Nachweise |
|---|---|---|---|---|
| C0 | Boot und aktorlose Anzeigeprüfung (§5) | G-T + G-C0 | **stromlos** | Display und Web, Rollen und Frische, Teilupdates, Ressourcen und Stabilität |
| C1 | Programmstart mit bewusst gesetzten **C1-Parametern inkl. C1-Thermalkonfiguration (§7)**; BTS7960-Logik angeschlossen, **Leistungspfad physisch nachweislich stromlos**; Luefter an OUT1/OUT2 | G-P1 (Sensor-/PI-/Planner-/**Thermal-Schutz**-Parameter, Trial/C1) + G-C1 | **stromlos** | echte `ControlRequest`, Planner→Driver-Signale, Innen-/Aussenluefterzustaende, **Aussenluefter-Nachlauf bei Stop**, Fail-closed bei Sensorverlust/Trip (Schutz S6 digital+Bench), Admission G4 → #32 |
| C2 | Peltierleistung, beaufsichtigt, unabhaengige Schutzebene (a) **und** Firmware-Cutoff (b) | G-P2 (angepasste C2-Parameter, verschaerfte Thermik-/Trend-/Abbruchgrenzen) + G-C2 + physische Vorbedingungen | **bestromt** | Heiz-/Kuehlanforderung, Sollwert erreichen/halten, Richtungswechsel/Totzeit, Sicherheitsabschaltung → #33/#34/#35 |

**C2-Vorbedingungen (alle am Geraet vom Owner zu bestaetigen, sonst `C2=BLOCKED`):**
(a) **Unabhaengige Schutzebene**, nachpruefbar: 7,5-A-Ueberstromsicherung im
Peltier-Leistungspfad montiert; strombegrenzte/abgesicherte Versorgung; einmalige
Temperatursicherung montiert und auf Durchgang geprueft, Montageort dokumentiert
(`DIAGNOSTICS_AND_MAINTENANCE.md`, `HARDWARE.md`); Kuehlkoerper und Luefter
montiert, thermisch begrenzbar; Leistungspfad vom Owner sofort stromlos schaltbar.
(b) **Firmware-Cutoff S6** digital geprueft und mit freigegebenen Grenzen aktiv.
(c) **Manuelle Ueberwachung:** unabhaengiges, ablesbares Messgeraet; ueberwachte
Messstelle und physische Trennmoeglichkeit **konkret festgehalten**. Manuelle
Ueberwachung und Strombegrenzung gelten **nicht** als montierte Temperatursicherung
und nicht als Safety-PASS. (d) Aussenluefter zuvor funktionsgeprueft (`HW-32-05`),
BTS7960-Adapterinterlock auf Command-/GPIO-Ebene bestanden. Fehlt etwas oder ist es
unklar ⇒ `C2=BLOCKED`, Owner-Entscheid zum pruefbaren Aufbau anfordern.

Beobachtungskriterien je Stufe: echte Werte erreichen Software/Display; Heiz-/
Kuehlanforderung korrekt; Planner steuert BTS7960; Innen-/Aussenluefter in den
vorgesehenen Zustaenden; Sollwert erreicht/gehalten (C2); Stop, Sicherheits-
abschaltung, Aussenluefter-Nachlauf; ungueltige Sensoren/fehlende Voraussetzungen
fail-closed. Abbruch ohne Wiederherstellungspflicht (DEV): Test beenden, Leistungspfad
stromlos, dokumentieren, Planner-Cleanup (§6.2). Kein unbeaufsichtigter Betrieb.
Ergebnisse → #32/#33/#34/#35; vollstaendige Fehlerinjektionen → #36, Dauerlauf → #37.

### 8.1 S9 – Gatepaket und Wiederholung C0 nach S8a

Das [bestehende C0-Gatepaket](../audits/R1_C0_GATE_PACKAGE.md) erhält einen
aktuellen Kopf und die geänderten Prüfschritte. Es bindet Source-HEAD, App- und
Partitions-SHA-256, Prüfergebnisse und offenen Freigabestand des neuen Images.
Bis zum Nachweis bleiben Status und Freigaben offen. Der historische Lauf vom
2026-12-02, sein Hash `bbaaa764…`, Fotos, Logs und `C0=NOT_PASS` bleiben in der
Evidence dokumentiert. S9 ergänzt dort einen datierten Nachtrag zum Labelbefund
und verweist auf den Ownerentscheid aus §0. Die frühere Pflicht zu `roh` für
`Valid` ist aufgehoben. Die Whitescreen-Ursache ist offen.

Für jeden tatsächlich zu flashenden App-Hash gilt die bestehende G-T/G-C0-Bindung
und der Independent Review im vorgesehenen Umfang. Für den neuen C0-Lauf gilt
das vorhandene App-only-Verfahren mit Partitionsvergleich, Hashprüfung,
persistenter Integritätsprüfung, bestätigter physischer Trennung des
Peltier-Leistungspfads und aktorlosem Betrieb. Gerätebeobachtung wiederholen:

- **Anzeige und Rollen:** Die drei gespeicherten ROM-Rollen einzeln durch
  Anwärmen zuordnen. Frische Messwerte und Qualität im Temperaturstatus und
  in der Diagnose dokumentieren. `Valid` erscheint als `gültig` und die lokale
  unqualifizierte Rohbasis als `roh`, jeweils auch in den vorhandenen Sprachen.
- **Fehler und Rückkehr:** Eine Sonde nach bestehendem Gate-Ablauf abziehen,
  im UART die Rolle und den Übergang belegen und Display sowie Web bis zur
  Wiederkehr beobachten. Rohwerte verschwinden spätestens nach der bestehenden
  5000-ms-Frischegrenze. Bei qualifizierten Werten gelten die bestehenden
  `Stale`-/`Failed`-Übergänge. Lokal ist ein noch projizierter alter Wert nur mit
  Warnlabel sichtbar. Bei fehlendem Wert erscheint `--` bzw. der bestehende
  Diagnoseplatzhalter. Ein alter Wert darf nicht als aktuell und gültig
  erscheinen. Die übrigen Rollen müssen ihre Zustände behalten.
- **Web/D9:** Tatsächliche Browseranzeige mit Zeitbezug zum Sensor-/UART-Status
  und Read-only-Statusantwort erfassen. Frische qualifizierte Werte erscheinen
  numerisch, nicht valide Werte als `--` mit zugehörigem Grund. Sensorqualität
  aus dem Payload und Alter des Statusabrufs getrennt prüfen. Bei stale/offline
  Abruf darf die bestehende gedimmte letzte Anzeige mit Abrufalter bestehen.
  Die 5000-ms-Grenze gilt allein für die lokale Rohbasis. Wenn Web-Erreichbarkeit
  oder ein erwarteter Übergang fehlt, Ergebnis für diesen Prüfschritt offenlegen.
- **Bedienung und Stabilität.** Stabile Ansicht, Temperaturänderung, Navigation,
  Diagnose, Touch-Feedback und Wiederkehr nach Sensorfehler beobachten. Für den
  Heartbeat bleibt ein Median von ca. 1000 ms das bisherige Ziel. p95 und
  Touch-Reaktion nach §8.2 dokumentieren und vom Owner bewerten lassen. Das
  bestehende Abbruchkriterium einer Heartbeat-Lücke über 3000 ms gilt weiter.
  Ohne belegte Wiederholung bleibt der Whitescreen-Befund offen. Bei erneutem
  Whitescreen ist C0 `NOT_PASS`. Das bestehende Gatepaket sieht dann den Abbruch
  und die stromlose Prüfung von Versorgung, GND, Display-Reset und Lötstellen vor.

### 8.2 Vergleich der Renderer-Ressourcen

Baseline ist der alte Renderer mitsamt bisherigem Render-Trigger auf
`307c38281447243a1abed5a226cfa337bff3e9a3`. Vergleichsstand ist das resultierende
S8a-Image. Den früheren Lauf und dessen Heartbeat (Median 1180–1200 ms, p95
1420–1430 ms) als historischen Bezug führen, ebenso das ältere Niveau (Median
ca. 1000 ms, p95 meist 1010 ms). Diese Logs ersetzen keine Vergleichsmessung.

1. Beide Varianten mit derselben kleinen Messinstrumentierung beobachten.
   Nur für den Messlauf benötigte Änderungen an der Baseline als dokumentierten
   Patch verwenden. Source-HEAD, Messpatch und App-Hash pro Messstand ausweisen.
   Instrumentierung auf feste Zähler und begrenzte Messfenster beschränken,
   nach Versuch oder mit der bestehenden periodischen Ressourcenmeldung ausgeben.
   Es gibt keinen zweiten Betriebsmodus für den Renderer. Falls ein Messimage
   andere Bytes als das C0-Image hat, sind Freigabe und Evidence hashgetrennt.
2. Gleiches Board, gleiche Profile/SDK-Konfiguration, gleiche Sensorrollen,
   gleiches Netzprofil, gleiche Sprache und vergleichbare Web-/UART-Last.
   Pro Variante nach Warm-up dieselbe Abfolge und dieselbe Anzahl wiederholter
   Durchgänge mit dokumentierter Dauer aufzeichnen. Stabile Ansicht ohne Touch,
   wiederholte Temperaturänderungen bei gleicher Seite, wiederholte Wechsel
   derselben Seiten inklusive Touch-Feedback und Diagnose mit demselben
   Pagerfenster ablaufen. Gleichen Ausgangs-/Endzustand erneut messen, um
   Wachstum über wiederholte Navigation zu erkennen. Nativer Festwert/virtuelle
   Zeit und tatsächliche Temperaturschwankungen am Gerät separat protokollieren.
3. Volle temporäre Screen-Projektionen am Aufruf von `makeRepresentativeScreen()`
   im Renderpfad zählen und separat von LVGL-Widget-Vollaufbauten ausweisen.
   Weitere Zähler für Root-Invalidierung, angelegte/gelöschte Widgets,
   Teilupdates (Text, Style, QR, Overlay), Durchläufe ohne Widgetänderung und
   RAM-Gate-Skips. Gleich formatierte neue Proben und Änderungen außerhalb des
   sichtbaren Fensters in den vorgesehenen Szenarien ausweisen. An den
   Messpunkten im Produktivpfad die Identität unveränderter Objekte im selben
   Fenster vergleichen. Renderzeit mit
   monotoner Mikrosekundenmessung erfassen, einschließlich Modellprojektion und
   Lock-Wartezeit. Stichprobenanzahl, Median und p95 ausweisen. Heartbeat-Median
   und -p95 aus UART-Intervallen bestimmen. Touch bis sichtbares Feedback nach
   demselben Ablauf beobachten und, soweit möglich, zeitlich messen. Ein
   Zeitstempel des Kontaktpfads allein beschreibt keine Panelreaktion.
4. `logResources()` und `lvglPoolStats()` wiederverwenden. Zu festen Punkten je
   8-Bit-Heap und internem Heap freien Speicher, Tiefststand und größten freien
   Block ausweisen. DMA-Sicht getrennt belassen. LVGL-Pool mit freiem und
   größtem freiem Block, Peak und optional Fragmentierung, Main-Stack-HWM als
   Reserve erfassen. Die tatsächlich benötigten zusätzlichen Bytes der
   Zuordnung und der Key-Felder getrennt von Widget-Pool und Messinstrumentierung
   ausweisen. Peak/Minimum nach vergleichbarem Boot und Lastfenster ablesen.
5. Soll sind null Vollaufbauten und Widget-Neuerstellungen im normalen
   Wertpfad, nur tatsächlich nötige Änderungen, keine wachsende Belegung nach
   Wiederholungen und keine Verschlechterung der kritischen RAM-Reserve
   (insbesondere interne und LVGL-Blockreserve und RAM-Skip-Verhalten).
   Die Werte je Szenario, Messstreuung und nachgewiesenen Nutzen samt Touch und
   Heartbeat vor C0-PASS bewerten. Bestehende Grenzen bleiben gültig. Fehlende
   Daten und neue Abweichungen mit offenem Status zur Ownerentscheidung
   festhalten. Eine fehlende reale Messung bleibt offen und wird nicht aus
   nativen Zählern, Builds oder der Architektur abgeleitet.

## 9. Teil D – Vorlaeufige Bewertung #32 / #33 (Vorschlag, Owner entscheidet)

**#32:** `HW-32-04/-05` uebernommen, nicht wiederholt. Summer: `NOT_REQUIRED_R1
(Owner-Scopeentscheid D7)`, nicht `PASS`. #32 ist nach **nachgewiesener produktiver
Luefterfunktion und Aussenluefter-Nachlauf (C1)** fachlich abschliessbar
(Kanal-/Verbraucherzuordnung der Luefter, Nachlauf aus `HW-32-03`); bis dahin offen.
**#33:** `HW-33-06=PASS` bleibt. Nicht durch C0–C2 abgedeckt und Safety-relevant:
`HW-33-01` (Variante, 3,3-V-Logik, Enable, reale Polaritaet – indirekt in C2),
`HW-33-02` (Boot/Reset/Brownout mit Richtungen/Enable aus), `HW-33-03`
(Sicherung/Temperatursicherung/Kuehlkoerper/Pflichtsensoren – C2-Vorbedingung).
`HW-33-04/-05` werden von C1/C2 weitgehend abgedeckt. #33 bleibt offen, bis das reale
sichere C2-End-to-End-Mindestpaket belegt oder die uebergreifende #36-Restmatrix
legitim zugeordnet ist; keine Umetikettierung elektrischer Fehler-/Boot-Reset-Belege.

## 10. Umsetzungsschnitte (nach Planfreigabe, jeweils digital getestet)

- **S1 Anzeige** (§5). **S2 Regelbereitschaft** (§6.1, inkl. Confirm). **S3 Producer
  je Rolle + `thermalCompatibility`-Pruefung.** **S4 Planner-Writer + Clear + Status.**
  **S5 Trial-Image/Profil/Buildskript/Release-Guard** (Werte nur gemaess §7 Gates).
  **S6 Firmware-Temperaturschutz** (§7, eigener Review-Schwerpunkt; kein Peltier-C2
  ohne S6). **S7 Dokumentation:** `ROADMAP`, `ACCEPTANCE_TESTS` (Nachweiszeilen
  C0–C2 als `NOT_RUN` bis Ausfuehrung), `SENSOR_TUNING_COMMISSIONING`, Evidence.
- **Spezifikationssynchronisierung D7 (in diesem PR bereits erledigt, nur Doku):**
  `SPECIFICATION_REVIEW` (R1-Scopeentscheid), `PROGRAMS`, `RUNTIME_BEHAVIOR`,
  `STATE_MACHINE`, `STANDARD_PROGRAMS`, `LOCAL_RUNTIME_UI`,
  `SAFETY_COMPONENT_FAULTS`, `RECOVERY_AND_INTERRUPTION`, `HARDWARE` (inkl.
  korrigierter Luefter-/Planner-Aussage seit #219), `OPEN_POINTS`,
  `ACCEPTANCE_TESTS` (`NOT_REQUIRED_R1`), `DECISIONS` (ADR-Nachtrag). `REQUIREMENTS`
  enthaelt keine betroffene Aussage. Historische Aussagen bleiben als Nachweis
  erhalten, mit R1-Vorbehalt markiert; Meldungen bleiben sichtbar, Sicherheits-
  abschaltung bleibt Pflicht. Der vorhandene lokale „Stummschalten“-Code bleibt
  unveraendert (kein Produktcodeumbau fuer D7).
- **S8a, Variante B** (§5.1): Render-Trigger und aktiver Widgetbaum gemeinsam
  umsetzen, mit den gezielten Modell-/Gate-/Renderer- und Konsumententests.
  `esp32_bringup`, `esp32_release` und Trial-Image für den betroffenen LVGL-Pfad
  bauen. Release-Guard und Ausschluss von Trial-Artefakten wie bisher prüfen.
- **S10** (§5.2, nach D10): Herkunftsmerkmal des Qualitäts-Snapshots, Anzeigewert ohne
  Rohwert-Rückfall, Qualitätslabel auf Home, versionierte Regressionstests.
- **S9** (§8.1–§8.2): C0-Gatepaket, Nachtrag zur historischen Evidence und
  Verweise auf die neuen digitalen und realen Nachweise aktualisieren. Die
  vorhandene Zeile `HW-R1-C0` in `ACCEPTANCE_TESTS` verweist auf Gatepaket und
  Evidence mit Laufstatus.
  Gerätebefunde erst nach den jeweiligen Hash-Gates eintragen. Nach dem
  Builder-Self-Check folgt für die materiellen Änderungen an Renderer und Abnahme
  ein Independent Full Review nach `AGENT_WORKFLOW`.
- Nach S1–S6: Builder-Self-Check, Independent Review, dann (getrennt) Gates G-T,
  G-C0, G-P1, G-C1 sowie G-P2, G-C2. Voller Pre-Ready erst auf Owneranweisung.

## 11. Entscheidungen und Gates

Entschieden sind D1 (Rev. 2, `ae68a14`), D2, D3, D4, D5 (Prinzip), D7, S8a als
Variante B, der Entfall von S8b und D9 (bestehender qualifizierter Web-Vertrag).
D8 ist für Rev. 4 (`42819f9`) erteilt. **Offen ist D10**, die Freigabe der exakten
Plan-SHA (Rev. 5 mit B1) für S10 **einschliesslich der sichtbaren Änderung im Produktprofil**
(`roh` statt `Status` auf Home). Alternative mit kleinerem Umfang, nicht empfohlen: nur
Home ändern; die Statusseite zeigte dann weiter einen unplausiblen Rohwert neben
`veraltet`/`Fehler`.
**D6 getrennt:**
G-P1 (C1-Parameter inkl. C1-Thermalschutzkonfiguration bei
stromlosem Peltier) und G-P2 (C2-Parameter, verschaerfte Thermik-/Trend-/Abbruchgrenzen
anhand tatsaechlicher Parameter/Aufbau); **G-T** (App-only-Flash,
Image-Hash); **G-C0, G-C1, G-C2** (physische Freigaben). Fuer das kommende Image alle
`NOT_GRANTED`. Der Nutzen des Renderers, die kritische RAM-Reserve und ein
bestandener C0-Wiederholungslauf sind bis zu den jeweiligen Nachweisen offen.
Risiken: Trial-Werte thermisch ungeeignet (beaufsichtigt, strombegrenzt, kurz);
persistierte Plannerwerte verbleiben (inert + semantischer Cleanup);
`app_main` nahe der Komplexitaetsgrenze; S6 ist neuer Safetycode (Review-/Testaufwand);
fehlender produktiver Fault-Reset bleibt ausdruecklich offen (#35/#36).

## Anhang A – Ableitung gueltiger Trial-Werte (keine Zahlen, keine Freigabe)

- **PI (je Richtung/Rolle):** alle vier Saetze muessen `classifyTemperatureControl
  Parameters==Valid` erfuellen: `Kp>0`, **`Ki>0`** (strikt positiv, kleiner Wert aus
  `Ki = Kp/Ti` mit `Ti` deutlich groesser als das Schaltfenster), Neutralband>0,
  `0<maxQuote≤1` (klein fuer C1/C2), `maximumIntegrationStepMillis>0`, geordnete
  Luftlimits. Nachweis vor Vorlage: digitaler Validierungstest plus Simulation, dass
  der Integralanteil innerhalb `maxQuote` bleibt. **Keine** „P-only“-Vorgabe.
- **Planner:** nur `Valid` nach `classifyActuatorPlannerParameters`; Schaltfenster/
  Mindest-Ein aus `docs/ACTUATOR_TIMING.md` (Beispiel 30 s/3 s) als Ausgangspunkt,
  Mindest-Aus/Totzeit/Nachlauf als Ownerwerte.
- **Sensorqualitaet je Rolle:** innerhalb `sensor_limits.hpp`-Obergrenzen; Kuehlkoerper
  mit weiterem Plausibilitaetsbereich als Luft.
- **Schutz S6:** Grenzen/Trend/Totzeiten ausschliesslich vom Owner: C1-Stufe (technisch
  gueltig, Peltier stromlos) unter G-P1, C2-Stufe (verschaerft, am realen Aufbau)
  unter G-P2; keine Zahl durch Review oder Agent.
- Jeder uebernommene Wert wird im Trial-Header mit Quelle, Gueltigkeit (nur
  Trial-Image/Versuch), Schutzgrenzen und Abloesebedingung durch #34/#35 dokumentiert;
  die konkreten Zahlen erscheinen erstmals im S5-/S6-Commit nach den digitalen
  Validierungstests und werden am jeweiligen Gate vom Owner freigegeben.

## Nachtrag 2026-12-05 – Ownerentscheid zum Scopeabschluss von PR #221

Quelle: Owner-Auftrag „PR #221 – Scopeabschluss nach C0 und Pre-Ready“ vom 2026-12-05,
Ausgangs-HEAD `fe6d58dabce9dea991592acdc026e39f0b02b8aa`. Der Nachtrag ist keine neue
Planrevision; der genehmigte Implementierungsplan bleibt
`e3d030bb407db09242cb6faf5adc76073134f135`. Er ändert allein den Abschlussumfang von
PR #221 und geht den Abschnitten §1, §8, §10 und §11 vor, soweit sie C1 und C2 als Teil
dieses PR führen. Wortlaut:

> Der Owner genehmigt den Abschluss von PR #221 nach dem bisherigen Softwareumfang S1–S10 und der C0-Abnahme mit akzeptierten Abweichungen. C1 und C2 werden aus dem Abschlussumfang dieses PR herausgelöst und als separate, offene Inbetriebnahmeschritte weitergeführt. Das ist keine Freigabe der Aktoren, keine vollständige technische C0-Abnahme und keine Freigabe eines Regelversuchs.

**Stand beim Abschluss.** Software-Review und abschließende Evidence-Fix-Verification
`PASS`, keine offenen Software- oder Dokumentationsblocker (laut Owner-Auftrag).
`C0_TECHNICAL_EVIDENCE=PARTIAL`, `C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS`,
`P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS`, `C1=NOT_RUN`, `C2=BLOCKED`,
`ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`. `G-P1`, `G-P2`, `G-C1` und `G-C2` sind
`NOT_GRANTED`. Die offenen C0-Abweichungen bleiben wie in der
[Evidence](../audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#offene-punkte-nach-dem-gerätelauf)
geführt offen.

**Zuordnung des offenen Umfangs** (nach §8 und §9). Nichts davon gilt durch den
Softwareabschluss als bestanden oder erledigt.

| Issue | Weitergeführter offener Umfang |
|---|---|
| #32 | C1 (`HW-R1-C1`, `NOT_RUN`) unter `G-P1` und `G-C1`, Peltier-Leistungspfad stromlos: Programmstart mit C1-Parametern inkl. Thermalschutzkonfiguration, echte `ControlRequest`, Planner→Driver-Signale, produktive Lüfteransteuerung, Außenlüfter-Nachlauf, Fail-closed bei Sensorverlust und Trip, Admission G4 |
| #33 | C2 (`HW-R1-C2`, `NOT_RUN`) für BTS7960/Peltier: Heiz-/Kühlanforderung, Richtungswechsel/Totzeit, Sicherheitsabschaltung, C2-Vorbedingungen (a)–(d) aus §8; offene `HW-33-01` bis `-05` gemäß §9 |
| #34 | C2, thermischer Anteil: Sollwert erreichen und halten mit dokumentierten Messdaten, im Rahmen von Sensorvergleich, Offsets und thermischer Grundvermessung |
| #35 | Parameter und Grenzen für C1 und C2 (`G-P1`, `G-P2`), einschließlich Thermalschutzgrenzen; die Trial-Werte bleiben `PROPOSAL_NOT_APPROVED`. Der offene produktive Fault-Reset bleibt bei #35/#36 |
| #36 / #37 | weitere Systemqualifikation (vollständige Fehlerinjektionen, Dauerlauf); bleiben offen |

Jeder weitere Flash benötigt eine eigene Hash-Bindung (G-T); `G-T`/`G-C0` für S10 sind
verbraucht. Die Sicherheitsbeurteilung der Hardware bleibt bei einer qualifizierten
erwachsenen Fachperson. Der Abschluss umfasst keine Gerätearbeiten, keinen Flash und keine
Aktorversuche.

**Reihenfolge nach dem Merge.** Zuerst
[#222](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/222) als
eigenständiger nächster UI-Schnitt; danach die ausstehenden Inbetriebnahme- (#32–#35) und
Qualifikationsschritte (#36/#37) separat.
