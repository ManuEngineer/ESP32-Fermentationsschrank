# Sensorverarbeitung, Tuning und Inbetriebnahme

## Umfang

Dieses Dokument spezifiziert Messzyklus, Qualitätszustände, Filterung,
Kalibrierung, PI-Parametersätze und thermische Inbetriebnahme für die drei
DS18B20-Rollen des ersten Aufbaus:

1. Schrankluft
2. abnehmbares Produkt
3. Kühlkörper beziehungsweise Aussenwärmetauscher

Konkrete numerische Werte bleiben bis zu den Messungen
`TBD_COMMISSIONING`.

## Messzyklus

- DS18B20-Auflösung: 12 Bit
- nominaler vollständiger Messzyklus: ungefähr 2 Sekunden
- feste, reproduzierbare Abtastrate im Regelkern
- Konvertierung und Buszugriff nicht blockierend
- jeder Sensor besitzt Zeitstempel, Alter und Qualitätsstatus
- ein langsamer Sensorbus darf Aktor-Watchdog und Sicherheitsaufgaben nicht
  blockieren

Der exakte Tasktakt kann technisch feiner sein; ein neuer Regelmesswert entsteht
nominal ungefähr alle zwei Sekunden.

## Verarbeitungskette

```text
Rohprobe
-> Bus- und CRC-Prüfung
-> DS18B20-Fehlerwertprüfung
-> physikalischer Wertebereich
-> maximale Änderungsrate und Sprungprüfung
-> Medianfilter gegen Einzelspitzen
-> individueller Kalibrier-Offset
-> sensorbezogener Tiefpass
-> Qualitätsstatus und gefilterter Regelwert
```

Diagnose zeigt getrennt:

- Rohwert
- korrigierten Wert
- gefilterten Wert
- Offset
- Messalter
- CRC- und Busfehler
- Trend
- Sensorrolle und Verwendung

## Rohwertanzeige ohne Qualitätsfreigabe (R1)

Solange keine Sensorqualitaetskonfiguration freigegeben ist, zeigt das lokale Display den
aktuellen technischen Rohwert je Rolle **unqualifiziert** (Label `roh`/`raw`/`crudo`): nur bei
erfolgreicher Probe und einem Alter von hoechstens 5 s, nie als `VALID`, nie als Regel-, Start-
oder Sicherheitsevidenz. Fehlende, fehlerhafte oder zu alte Werte werden nicht angezeigt. Der
Web-Vertrag bleibt unveraendert. Quelle: R1-Trial-Plan S1
(`docs/tasks/r1-sensor-display-and-control-trial-plan.md`).

Die Rohbasis gilt je Rolle nur, wenn keine Qualitaets-Pipeline diese Rolle bewertet
(Herkunft des Snapshots, Plan S10). Eine bewertete Rolle zeigt auf Home und Statusseite nur
den gefilterten, sonst den korrigierten Wert und nie den Rohwert; ohne solchen Wert
erscheint der Platzhalter. Die Home-Kacheln nennen ausser bei `VALID` das Qualitaetslabel.

## Qualitätszustände

### `VALID`

- aktuelle, wiederholt gültige Messung
- alle relevanten Plausibilitätsprüfungen bestanden
- darf entsprechend der Rolle für Regelung oder Sicherheit verwendet werden

### `STALE`

- einzelne Probe fehlt oder ist ungültig
- letzter gültiger Wert wird nur als sichtbar veraltet geführt
- enge, firmwarebegrenzte Überbrückungszeit
- keine minutenlange Aktorfreigabe auf altem Wert

### `FAILED`

- Fehleranzahl oder maximale Zeit ohne gültige Probe überschritten
- Sensor verliert seine Regel- beziehungsweise Sicherheitsfreigabe
- Wiedererkennungsablauf erforderlich

Grenzen und Anzahl notwendiger Proben bleiben `TBD_COMMISSIONING`, besitzen aber
firmwarefeste sichere Obergrenzen.

## Plausibilitätsprüfungen

Mindestens:

- CRC und Busantwort
- typische DS18B20-Fehler- und Einschaltwerte
- physikalisch zulässiger Temperaturbereich
- maximal plausible Änderung pro Zeit
- dauerhaft unveränderter Wert nur rollen- und prozessbezogen bewerten
- Widerspruch zwischen Sensorrollen
- Sensorkennung und erwartete ROM-Adresse fester Sensoren

Die Produkttemperatur darf wegen der ungefähr 50-W-Peltierleistung, grosser Masse
und träger Gefässe lange nahezu unverändert bleiben. Das allein ist kein
Sensorfehler. Für kurzfristige Aktordiagnose sind Schrankluft- und
Kühlkörpertrend aussagekräftiger.

## Filter

### Medianfilter

Ein kurzer Medianfilter entfernt einzelne Spitzen, ohne einen dauerhaften Trend
zu verstecken.

### Tiefpass

- Schrankluft: relativ schnelle Filterung
- Produkt: stärkere Glättung aufgrund hoher thermischer Trägheit
- Kühlkörper: ausreichend schnell für thermische Sicherheitsreaktion

Rohpfad und Sicherheitsprüfung bleiben getrennt vom gefilterten Regelwert. Ein
extremer Rohwert darf nicht durch einen langsamen Filter verdeckt werden.

Filterlängen und Zeitkonstanten: `TBD_COMMISSIONING`.

## Kalibrierung

Jeder Sensor erhält anhand seiner ROM-Adresse einen individuellen Offset.

Gespeichert werden:

- ROM-Adresse
- Rolle
- Offset
- Referenzmessgerät
- Referenztemperatur beziehungsweise Messbereich
- Datum oder monotone Revisionsinformation
- Bedienquelle

Der Offset ist PIN-geschützt und innerhalb firmwarefester Grenzen.

Umsetzungsstand Issue #30: Die ServiceConfiguration (Schema 3) speichert je
Sensor ROM-Adresse, Rolle und Offset (siehe `CONFIGURATION_PERSISTENCE.md`).
Referenzmessgerät, Referenztemperatur, Datum und Bedienquelle sind nicht Teil
dieses Datensatzes; sie gehören zu #34/#28. Der Schreibpfad existiert vorerst nur
im `esp32_bringup` (UART-Kommandos); die PIN-geschützte Bedienung folgt mit #28.

Umsetzungsstand #28 (PR #239): Die lokale Touch-Oberfläche zeigt den Datensatz
(`Service -> Sensoren`, lesend, mit getrennter Ausweisung von gespeicherter
Zuordnung, letzter Busenumeration und verwendeter Identität) und bietet den
PIN- und sitzungsgebundenen Bearbeitungsablauf für ROM-Zuordnung, Offset und die
Verwaltung der Produktfühler (hinzufügen, entfernen, Kapazität vier). Der
Bearbeitungsablauf ist im Gerätepfad **nicht freigegeben**
(`sensorCommissioningWriteAuthorized=false`); er ist ausschließlich mit
synthetischen Daten in Native-/Simulationstests nachgewiesen und erzeugt weder
eine Sensorqualifikation noch eine Messwertkorrektur: Die Anwendung des
gespeicherten Offsets auf die laufende Messung ist im Produktivpfad nicht
belegt und bleibt mit #35/#34. Reale Kalibrier-/Referenzmessnachweise und die
Metadaten (Referenzmessgerät, Referenztemperatur, Datum, Bedienquelle) bleiben
#34; es wurde kein vorsorgliches Schema ergänzt.

Release 1 verwendet zunächst eine Einpunkt-Offsetkorrektur im relevanten
Temperaturbereich. Eine Zweipunktkorrektur ist nur nötig, wenn Vergleichsmessungen
eine systematische Steigungsabweichung zeigen.

## Wiedererkennung eines Sensors

Nach `STALE` oder `FAILED`:

1. Bus und Messablauf neu initialisieren
2. mehrere gültige Proben verlangen
3. Wertebereich und Änderungsrate prüfen
4. Stabilitätszeit abwarten
5. Rolle und ROM-Adresse prüfen
6. Status sichtbar aktualisieren
7. Ereignis protokollieren

Ein automatischer Rückwechsel zum Produktfühler erfolgt nur, wenn das Programm
die Strategie `automatic_validated_return_to_product` erlaubt und die
Plausibilitätsprüfung bestanden ist.

Schrankluft- und Kühlkörpersensor sind Sicherheitssensoren. Ihr dauerhafter
Ausfall erlaubt keine normale Peltierfreigabe.

## PI-Parametersätze

Vier Maschinenparametersätze:

```text
Luftregelung Heizen
Luftregelung Kühlen
Produktregelung Heizen
Produktregelung Kühlen
```

Sie enthalten mindestens:

- proportionalen Faktor
- integralen Faktor beziehungsweise Integrationszeit
- Neutralbereich
- Ausgangsgrenzen
- Anti-Windup-Regeln
- Richtungsspezifische Leistungslimits

Die Parameter gehören zur Maschine, nicht zum einzelnen Rezept. Programme legen
Solltemperatur und Prozessverhalten fest, aber keine beliebigen
Reglerverstärkungen.

Der implementierte #22-Kern waehlt den Parametersatz aus der bereits
aufgeloesten `ControlSensorRole` (`Air` oder `Product`) und der Richtung. Im
Produktmodus sind Luft- und Produktsnapshot beide Pflicht; ein Luftausfall
bleibt `Unavailable`/`SensorUnavailable` und loest keinen Rollenfallback aus.
Die konkrete Kommissionierung der vier Saetze und der gemeinsamen
Sample-Gap-/Integrationsgrenze bleibt offen.

## Integratorregeln

Der Integrator wird begrenzt oder eingefroren bei:

- Sicherheits- oder Luftbegrenzung
- Mindest-Auszeit und Totzeit
- ungültigem Regelsensor
- Richtungswechsel
- gesperrter Aktorfreigabe
- Wechsel des primären Regelsensors
- Prozessphasen, in denen keine Temperaturregelung aktiv ist

Die nachgelagerte Aktorkette bestaetigt nur die Disposition der unmittelbar
vorherigen aktiven Request: `NoIntegratorConstraint`, `DeferredOrLimited` oder
`Rejected`. Der #22-Kern behauptet keine physische Quote. Ein fehlendes,
fremdes, altes oder doppelt konsumiertes Feedback friert die positive
Integration ein beziehungsweise wird fail-closed verworfen.

Ein Sensor-, Ziel- oder Richtungswechsel verwendet die injizierte Policy
`Reset` oder `BoundedCarry`; ein gespeicherter grosser Integratorimpuls darf
nicht ungebunden in die neue Lage uebertragen werden. Die produktive Wahl und
Carry-Grenze bleiben `TBD_COMMISSIONING`/#35.

## Strukturierte Inbetriebnahme

### 1. Sensorvergleich

- alle drei DS18B20 nebeneinander messen
- externes Referenzmessgerät dokumentieren
- Offsets im relevanten Temperaturbereich bestimmen
- Wiederholbarkeit und Rauschen erfassen

### 2. Leerer Schrank

- Aufheizen
- Abkühlen
- Halten mehrerer Sollwerte
- Luftverteilung an mehreren Messpunkten
- Reaktion von Schrankluft und Kühlkörper

### 3. Kleine Referenzmasse

- definierte Masse und Gefäss
- Produkt- und Luftreaktion
- Überschwingen und Einschwingzeit
- Heiz- und Kühlrichtung

### 4. Grosse Referenzmasse

- gleiche Messungen mit höherer Trägheit
- Grenzen direkter Produktregelung beurteilen
- realistische maximale Zielerreichungszeit bestimmen

### 5. Sprungantworten

Für Luft/Produkt und Heizen/Kühlen:

- Ausgangszustand dokumentieren
- begrenzten definierten Aktorbetrieb anwenden
- Temperaturverläufe und Trends exportieren
- Totzeit, Verzögerung und Zeitkonstanten abschätzen
- keine automatische Aktoridentifikation ohne Sicherheitsgrenzen

### 6. PI-Abstimmung

- Luftregelung Heizen stabil abstimmen
- Luftregelung Kühlen stabil abstimmen
- Produktregelung Heizen mit Luftbegrenzung abstimmen
- Produktregelung Kühlen mit Luftbegrenzung abstimmen
- Überschwingen, Einschwingzeit und Richtungswechsel prüfen

### 7. Grenzwerte

- frühe Luftbegrenzung
- Prozesswarnungen
- Sicherheits-Eingriffsgrenze
- harte Notgrenze
- Kühlkörpergrenzen und Trendregeln
- begrenzte Gegenrichtungsversuche
- Temperatursicherung und Montageort

### 8. Prozessnahe Tests

- typische Tages-/Nachtumgebung mit Wechsel Heizen/Kühlen
- Vorheizen und Produkteinsatz
- Zielqualifikation
- Stromunterbrechung
- Sensorabzug und Rückkehr
- kleine und grosse Produktmasse

Die Messprotokolle werden den Issues #34 und #35 zugeordnet.

## Eigentum, Parameterstände und Beziehungen der #35-Werte

Dieser Abschnitt enthält keine Zahlen und keine Freigabe. Er fasst Zuständigkeiten
und Beziehungen zusammen; Werte, Grenzen und Status stehen in den jeweiligen
Fachdokumenten, im Live-Issue beziehungsweise in `ROADMAP.md`.

### Eigentum

- **#35** ist Eigentümer der fachlichen Werte und Grenzen (PI-Sätze, Luft- und
  Sicherheitsgrenzen, Aktorplaner-Zeiten, Watchdog, Sensorqualität).
- **#34** führt die Messprotokolle (Offsets, thermische Reihen, Sprungantworten);
  #35 konsumiert sie und erhebt sie nicht erneut.
- **#106** besitzt den Producer-/Schema-/Snapshotmechanismus für Aktorplaner-
  Parameter und legt selbst keine Werte fest. `ServiceConfiguration` ist der
  kanonische Ort der Planner-Parameter (Issue #106); es gibt keine zweite
  dauerhafte Parameterquelle. Das compile-time-Trial-Profil sowie `planner set`
  und `thermal set` sind Übergangswege ohne eigene Wahrheit. Für die
  Planner-Parameter endet der Übergang mit dem produktiven Producer aus #106
  und den durch #35 freigegebenen Werten. Ob und wie PI-, Sensorqualitäts- und
  Thermalschutzwerte einen produktiven Producer erhalten, ist eine offene
  Integrationsfrage von #106/#35 und hier nicht entschieden.
- Die Hardware-Kampagnen liegen in #32 (C1) und #33 (C2), Fehlerinjektion und
  Abnahme in #36/#37. Je Kriterium gibt es genau eine Kampagne mit mehreren
  Konsumenten.

### Messabhängige Parameter und Owneranforderungen (12.12.2026)

Der Owner nennt 80 °C Schrankluft und 95 °C Kühlkörper als absolute
Maximalanforderungen. Diese Vorgaben sind keine qualifizierten Geräte-Schutzwerte
und erlauben keine Ableitung von Eingriffs- oder Notgrenzen, Trend- und
Zeitbudgets. Trial-Luftbegrenzungen bleiben unverändert und nicht endgültig.
Die fachliche Beurteilung und die tatsächlich fehlenden Eingaben stehen im
[Gatepaket C1 §10 A.2–A.5](audits/R1_C1_GATE_PACKAGE.md#10-entscheidungsvorlage-für-die-fachperson-plan-234-anlage-a).

C3 ist der Arbeitsname für die bestehende Systemidentifikation und PI-Optimierung
in #34/#35, keine eigene Kampagne. Vorhandene PI-Testwerte sind ausschliesslich
Ausgangspunkt für Host-/Simulationstests. Aus späteren qualifiziert erhobenen
#34-Messreihen sind thermische Dynamik, Verzögerungen, Überschwingen und Modellgüte
mit Quellen und Aussagegrenzen auszuwerten; die fachliche Schutzbeurteilung und
Übernahme der Endparameter erfolgen separat. Ohne solche Messdaten gibt es keine
messgestützte Endwertfestlegung.

### Parameterstände

„G-P1-Stand“, „G-P2-Stand“ und „Endstand“ sind Etiketten der bestehenden Gates
`G-P1` (technisch gültiger Satz für C1 bei stromlosem Leistungspfad), `G-P2`
(am realen Aufbau begründeter Rahmen für C2) und der Definition of Done von #35
(messgestützt qualifiziert). Es gibt keine zusätzliche Kampagne und keine
zusätzliche Freigabestufe; ein Parameterstand ist keine Aktor- oder
Sicherheitsfreigabe. Frühere Stände setzen keine Messung voraus, ihre fachlich
begründeten Voraussetzungen bleiben offen ausgewiesen. Erst die endgültige
Parameterrevision ist messgestützt.

### Beziehungen für Sensorqualität und Thermalschutz (ohne Zahlen)

| Beziehung | Quelle |
|---|---|
| Je Luft und Kühlkörper gilt streng: untere Notgrenze < untere Eingriffsgrenze < obere Eingriffsgrenze < obere Notgrenze, alle im Messbereich des Sensors | `validateThermalSafetyLimits` |
| Trendfenster, Probenalter und Latch-Dauer liegen innerhalb firmwarefester Aussengrenzen; die Latch-Dauer ist nicht kürzer als das maximale Probenalter; die Anstiegsrate des Kühlkörpers ist positiv und innerhalb einer firmwarefesten Aussengrenze | `validateThermalSafetyLimits`, `thermal_safety_supervisor.hpp` |
| Eingriffs- und Notgrenze werden getrennt begründet und getrennt nachgewiesen | Abschnitt „7. Grenzwerte“, Akzeptanzkriterien #35 |

Prüfpunkte der Parameterbegründung für die Ownerentscheidung (keine Anforderung
und keine Festlegung): das Probenalter des Thermalschutzes gegenüber der realen
Evidenzperiode (nominal siehe „Messzyklus“); frühe Luftbegrenzung,
Sicherheits-Eingriffsgrenze und Plausibilitätsgrenzen der Sensorrollen
zusammen.

### Evidence-Eigentum je Kriterium

Eine Kampagne je Kriterium, mehrere Konsumenten:

| Kriterium | Eigentümer der Kampagne | Konsumenten |
|---|---|---|
| `HW-R1-C1` (Lüfter, Nachlauf, Fail-closed, Leistungspfad stromlos) | #32 | #35 (Bestätigung des G-P1-Stands), #36 |
| `HW-R1-C2` (begrenzter Peltier-/Leistungspfad, Schutzebene) | #33 | #34, #35 (G-P2-Stand) |
| thermische Messreihen, Offsets, Sensorpositionen, Referenzmessung | #34 (Messprotokolle) | #35, #36 |
| Sprungantwort, Sollwerthalten, Überschwingen, Notgrenze | #34 führt die Messprotokolle, #35 konsumiert und verantwortet die Akzeptanz | #36, #37 |

Die Beziehungen der Aktorplaner-Zeiten stehen in `ACTUATOR_TIMING.md`.

## Maschinenanforderungen an die Genauigkeit (Vorschlag)

Die folgenden Entwicklungsziele sind ein **Vorschlag** und keine bestandenen
Akzeptanzgrenzen. Sie gelten fuer die Maschine und werden aus der Rezeptmatrix in
`PROGRAMS.md` nur referenziert, nicht pro Rezept dupliziert; offen bleibt unter
anderem die thermische Produktlast (Eigenerwärmung, z. B. Tempeh) bei der Bewertung
der Anforderungen. `OPEN_POINTS.md` und `ACCEPTANCE_TESTS.md` fuehren bisher nur die
Messung von Sensorpositionen und Temperaturverteilung ohne numerisches Ziel; eine
Abweichung zu einem bestehenden Vertrag wird dem Owner vorgelegt.

| Ziel | Vorschlag | Offen |
|---|---|---|
| absolute Produkttemperaturabweichung | höchstens ±1 °C | Messdefinition und Referenz |
| zeitliche Abweichung im eingeschwungenen Zustand | höchstens ±0,5 °C | Messdefinition festzulegen (Bezugsgrösse, Auswertefenster, Referenz); nicht mit dem Spitze-Spitze-Wert zu verwechseln |
| Sensorvergleich bei gleicher Referenztemperatur nach Kalibrierung | maximale Differenz 0,3 °C als Ziel | Nachweis nach Kalibrierung je ROM durch #34 |
| räumliche Temperaturdifferenz im Schrank | möglichst höchstens 2 °C | Sensorpositionen und Messverfahren (#34) |

Die Ziele sind eigene Engineering-Ziele, keine aus der DS18B20-Herstellerangabe
garantierten Werte und keine lebensmitteltechnischen Schutzgrenzen. #34 liefert die
Messnachweise, #35 konsumiert sie; es gibt keine separate Messkampagne.

Die Herstellerangabe ist von weiteren Anteilen zu unterscheiden. Geprüft gegen das
archivierte Datenblatt `references/datasheets/ds18b20.pdf` (Maxim Integrated,
19-7487, Rev 6, 7/19; die Produktseite war am 2026-12-07 nicht erreichbar, die
Gleichheit des Stands ist nicht geprüft). Fundstellen: „Electrical Characteristics“,
Zeile „Thermometer Error t_ERR“: ±0,5 °C im Bereich −10 bis +85 °C, ±1 °C im
Bereich −30 bis +100 °C und ±2 °C im Bereich −55 bis +125 °C, laut Fussnote als
3-Sigma-Werte; „General Description“ und Abschnitt zur Temperaturmessung: Auflösung
9 bis 12 Bit einstellbar (Schritte 0,5 / 0,25 / 0,125 / 0,0625 °C), 12 Bit
voreingestellt; „Absolute Maximum Ratings“: Betriebsbereich −55 bis +125 °C; der
Power-on-Wert des Temperaturregisters ist +85 °C. Auflösung ist keine Genauigkeit.
Systemmessunsicherheit (Einbau, thermischer Kontakt, Leitung), Einbaufehler und die
Unsicherheit der Referenz stehen nicht im Datenblatt und sind durch Kalibrierung und
Messung (#34) zu bestimmen.

## Kaskadenregelung und PID

Release 1 implementiert keine aktive Kaskadenregelung und kein PID-Autotuning.
Vorbereitet werden lediglich:

- austauschbare Regelstrategie
- Diagnosefelder für Produkt- und Luftkreis
- getrennte Parameterrevisionen
- begrenzter dynamischer Luftsollwert als späterer Erweiterungspunkt

Spätere Freigabe benötigt:

- stabile Luftregelung Heizen und Kühlen
- Messungen mit mehreren Produktmassen
- nachweisbare Verbesserung gegenüber direkter Produktregelung
- validierte Luftsollwertgrenzen
- eigene Sicherheits- und Akzeptanztests
- dokumentierte Rückfallstrategie

Eine nicht validierte Zukunftsstrategie darf in Release 1 nicht auswählbar sein.
