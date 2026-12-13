# Temperaturregelung und Aktorlogik

## Status

Dieses Dokument beschreibt die in Phase 7A akzeptierten Grundregeln fuer
Regelverfahren, Heiz-/Kuehlbetrieb, Sensorrollen, Zielqualifikation,
Sensor-Rueckwechsel und Aenderungen waehrend eines aktiven Laufes.

Konkrete Regelparameter, Schaltfenster, Hysteresen, Luftbegrenzungen,
Qualifikationszeiten und Nachlaufzeiten bleiben bis zu den praktischen
Schranktests `TBD_COMMISSIONING`.

## Grundsaetze

- Die Regelung muss sowohl heizen als auch kuehlen koennen.
- Ein neutraler Bereich verhindert unnoetiges Umschalten nahe am Sollwert.
- Das Peltier wird nicht mit hochfrequentem direktem PWM betrieben.
- Leistungsdosierung erfolgt zeitproportional in ausreichend langen
  Schaltfenstern.
- Vor jedem Polaritaetswechsel wird das Peltier sicher ausgeschaltet und die
  vorgeschriebene Totzeit eingehalten.
- Die Temperaturregelung ist von Weboberflaeche, WLAN und Netzwerkzeit
  unabhaengig.
- Sicherheitsgrenzen und Sensorplausibilitaet haben immer Vorrang vor der
  normalen Regelanforderung.
- Alle Regelstrategien muessen ohne PSRAM und innerhalb des festgelegten
  4-MB-Flashbudgets funktionieren.

## Regelverfahren des ersten Releases

### Zeitproportionale PI-Regelung

Das erste Release verwendet eine zeitproportionale PI-Regelung mit:

- proportionalem Anteil
- integralem Anteil
- neutralem Bereich um den Sollwert
- begrenztem Reglerausgang
- Anti-Windup beziehungsweise einer vergleichbaren Begrenzung des
  Integralanteils
- getrennten Freigabe- und Begrenzungsregeln fuer Heizen und Kuehlen
- langen Schaltfenstern statt hochfrequentem Peltier-PWM

Der Regler erzeugt keine direkten GPIO-Pegel, sondern eine abstrakte
Aktoranforderung, beispielsweise:

```text
HEAT mit geforderter Zeitquote
OFF
COOL mit geforderter Zeitquote
```

Eine nachgelagerte Aktorlogik prueft Totzeiten, Mindestlaufzeiten,
Richtungswechsel, Sensorstatus und Sicherheitsgrenzen, bevor die H-Bruecke
angesteuert wird.

### Implementierter Issue-22-Fachkern

Der native Issue-22-Kern verwendet vier getrennte Parametersaetze fuer
`Air/Heating`, `Air/Cooling`, `Product/Heating` und `Product/Cooling`. Jeder
Satz validiert endliche, positive `Kp`-/`Ki`-Werte, eine positive einseitige
Neutralbandschwelle und eine Quote in `(0, 1]`. Die Parameterpruefung
unterscheidet ein unkonfiguriertes Defaultprofil
(`Unavailable / NoCommissioning`) von einer vorhandenen, strukturell
ungueltigen Konfiguration (`InvalidInput / InvalidConfiguration`). Die
gemeinsame `maximumIntegrationStepMillis`-Grenze wird vor der Richtungs- und
Profilwahl geprueft; die konkrete Kommissionierung bleibt `TBD_COMMISSIONING`.

Die aktive Richtung und Quote werden checked berechnet:

```text
rawError = target - measured
activeError = abs(rawError) - directionNeutralBand
rawP = Kp * activeError
I <= max(0, maximumQuote - rawP)
quote = min(rawP + I, maximumQuote)
```

`rawP` wird nicht vorab auf `maximumQuote` begrenzt. Ein endlicher `rawP` ab
`maximumQuote` ist `Saturated`; bereits die positive Integrationsentscheidung
ist dann `0`, der Integralanteil bleibt null. Die Integralreserve wird vor der
`deltaI`-Berechnung aus `maximumQuote - rawP` bestimmt und begrenzt. Jede
gueltige Anforderung, einschliesslich `OFF`, traegt eine fluechtige Sequenz
und den monotonen Erzeugungszeitpunkt. Sequenz, Integral, Timestamp und
Feedbackfenster werden nicht persistiert.

Ein normaler PI- oder Qualifierwert ist ausschliesslich ein Snapshot mit
`SensorQuality::Valid` und vorhandenem, endlichem `filteredCelsius`.
`rawCelsius` und `correctedCelsius` bleiben Diagnose-, Roh- beziehungsweise
Safety-Evidenz und sind kein Fallback fuer den normalen Regelwert.

Im Produktbetrieb muessen Produkt- und Luftsnapshot gleichzeitig verwendbar
sein. Ein fehlender, `STALE`- oder `FAILED`-Luftsnapshot fuehrt fail-closed zu
`Unavailable / SensorUnavailable`; ein vorhandener, aber nicht-finiter oder
strukturell ungueltiger Wert zu `InvalidInput / InvalidSample`. Im Luftbetrieb
ist ein Produktwert nicht erforderlich; auch bei einem fehlenden, `STALE`-,
`FAILED`- oder nicht-finiten Luftsnapshot bleibt `AirLimitState` dort
`NotApplied`. Im Produktbetrieb bleibt fehlende oder ungueltige
Luftbegrenzungs-Evidenz `Unavailable`. Die normale Produkt-Luftbegrenzung ist
`Unrestricted`, `Reduced` oder `Blocked`; sie ist keine Safety-Grenze und
verwendet keine Safety-Fehlerursache. `#24` bleibt fuer Safety und
Aktorfreigabe zustaendig.

Der Kern liefert `HEAT`, `OFF` oder `COOL` als `ControlRequest` mit
`processTransitionSequence`, `runRevision` und `ControlSensorRole`. Ein
nachgelagerter Aktorplaner muss diese Identitaet und sein eigenes Watchdog-
Zeitfenster pruefen. Das PI-Feedback nennt nur
`NoIntegratorConstraint`, `DeferredOrLimited` oder `Rejected`; der Kern
behauptet keine physische Aktorquote.

### Warum im ersten Release kein vollstaendiger PID mit Autotuning

Ein vollstaendiger PID-Regler mit automatischer Einmessung bleibt technisch
moeglich, ist aber nicht Bestandteil des ersten Releases.

Der Grund ist nicht primaer Speicherplatz, sondern Validierung und
Inbetriebnahme:

- Der thermische Prozess ist langsam und besitzt unterschiedliche Traegheiten
  fuer Luft, Gefaess und Produkt.
- Der D-Anteil kann auf Messrauschen und Sensorquantisierung empfindlich reagieren.
- Automatisches Einmessen erfordert absichtliche Temperaturbewegungen und muss
  fuer Heizen und Kuehlen sicher begrenzt werden.
- Die Box, Produktmenge, Umgebungstemperatur und Luftfuehrung beeinflussen das
  Ergebnis stark.
- Ein unzureichend validiertes Autotuning darf keinen Lebensmittelprozess
  unkontrolliert ueber- oder unterschwingen lassen.

Die Softwarearchitektur trennt deshalb Regelstrategie, Sensoraufbereitung und
Aktorlogik. Eine spaetere Strategie wie `pid_autotuned` darf ergaenzt werden,
ohne Zustandsmaschine, Programme oder Sicherheitslogik neu zu entwerfen.

## Heizen, Neutralbereich und Kuehlen

Während temperaturgeregelter Phasen sind drei normale Anforderungen erlaubt:

```text
deutlich zu kalt  -> HEAT
nahe am Sollwert  -> OFF
deutlich zu warm  -> COOL
```

Dies gilt insbesondere auch waehrend der Fermentation. Das ist erforderlich,
weil die Box im Sommer tagsueber kuehlen und nachts heizen muessen kann.

Verbindliche Regeln:

- Heizen und Kuehlen duerfen niemals gleichzeitig angefordert oder angesteuert
  werden.
- Der Wechsel von Heizen zu Kuehlen oder umgekehrt erfolgt nicht direkt beim
  kleinsten Vorzeichenwechsel.
- Eine ausreichend grosse Umschaltschwelle beziehungsweise Richtungswechsel-
  Hysterese verhindert Pendeln.
- Vor einer Polaritaetsumkehr wird die Leistung deaktiviert.
- Die firmwarefeste Mindesttotzeit darf durch keine Einstellung unterschritten
  werden.
- Die konkrete Totzeit, das Schaltfenster, Mindest-Ein-/Auszeiten und die
  Umschaltschwellen werden in Phase 7B festgelegt beziehungsweise praktisch
  ermittelt.

## Sensorrollen im produktgefuehrten Betrieb

### Regelsensor

Ist ein gueltiger Produktfuehler ausgewaehlt, ist er der primaere Regelsensor fuer
Sollwert, Fortschritt und Zielqualifikation.

### Schrankluftfuehler als Begrenzungs- und Sicherheitssensor

Der feste Schrankluftfuehler besitzt zwei getrennte Aufgaben:

1. **Fruehe Regelbegrenzung**
   - verhindert bereits vor einer absoluten Sicherheitsgrenze unnoetig heisse
     oder kalte Schrankluft
   - darf die angeforderte Heiz- oder Kuehlleistung reduzieren oder voruebergehend
     sperren
   - ist ein normaler Teil der Produktregelung und keine Fehlerabschaltung

2. **Absolute Sicherheitsueberwachung**
   - verwendet firmwarefeste Grenzen
   - sperrt bei gefaehrlicher oder unplausibler Lufttemperatur zwingend die
     betroffene Aktorrichtung beziehungsweise den gesamten Peltierbetrieb
   - wird in `SAFETY_AND_FAULTS.md` genauer spezifiziert

Damit regelt der Produktfuehler den Prozess, waehrend der Luftfuehler verhindert,
dass die traegere Produkttemperatur zu extremen Lufttemperaturen fuehrt.

### Programm-Sollwert, produktgefuehrte Luftbegrenzung und Thermalschutz

- **Sollwert.** Programm, lokale Eingabe, Web und Laufvalidierung lassen
  4–72 °C zu, auch bei Luftfuehrung. Das ist die Modellgrenze.
- **Produktfuehrung.** Das Trial-Profil in `main/r1_control_trial_profile.hpp`
  reduziert die Heizanforderung ab 72 °C Luft und sperrt sie bei 75 °C.
  Die frueheren 38/42 °C blockierten die Joghurt-Referenz. Jetzt ergibt
  der Host-Test bei 43 °C Soll, 35 °C Produkt und 43 °C Luft eine positive
  Heizanforderung ohne Luftbegrenzung. 85 °C ist die Plausibilitaetsgrenze
  der beiden Sensoren.
- **Thermalschutz.** Im Trial auf `1511b71` war per `thermal set` fuer Luft
  der Eingriff bei 76 °C und die Notgrenze bei 78 °C konfiguriert.
  Diese Laufzeitparameter sind fachlich unqualifiziert. Sie erweitern
  weder den Sollwertbereich noch die Betriebsfreigabe.

**Offene Ownerentscheidung (2026-12-13).** Die Anforderung „Luft bis 78 °C
regelbar“ bei 80 °C absolutem Maximum und 2 K Marge ist als waehlbarer
Luftsollwert nicht erfuellt. 78 °C liegt 6 K ueber dem Modellmaximum und
entspricht der Trial-Notgrenze. Ist ein eigener Luftsollwertbereich bis
78 °C gefordert oder bezeichnet die Angabe den erforderlichen Arbeitsbereich
der Anlage? Auch die physische Regelbarkeit ist nicht nachgewiesen.
Das Trial-Profil bleibt `PROPOSAL_NOT_APPROVED`.

Eigentum (#35), Messnachweise (#34) und die Abloesung der Trialpfade stehen in
`SENSOR_TUNING_COMMISSIONING.md`.

## Vorgemerkte spaetere Kaskadenregelung

Eine vollstaendige Kaskadenregelung ist als spaetere Erweiterung vorgemerkt:

```text
äusserer Produktregler
  -> erzeugt begrenzten dynamischen Luftsollwert
  -> innerer Luftregler regelt die Schrankluft
  -> Aktorlogik steuert das Peltier
```

Sie kann die Produkttemperatur schneller und mit geringerem Ueberschwingen
fuehren, benoetigt aber zwei abgestimmte Regelkreise und eine saubere thermische
Charakterisierung.

Entscheidung fuer das erste Release:

- aktive Strategie: `product_primary_with_air_limits`
- vorgemerkte spaetere Strategie: `cascade_product_air`
- keine vollstaendige Kaskadenregelung im ersten Release
- Datenmodell, Diagnose und Modulgrenzen werden so angelegt, dass die spaetere
  Strategie ergaenzt werden kann
- Programme duerfen im ersten Release keine nicht implementierte
  Kaskadenstrategie auswaehlen

Der Grund fuer die Verschiebung ist Inbetriebnahme- und Testaufwand, nicht ein
wesentlicher Flash- oder RAM-Verbrauch.

## Luftgefuehrter Betrieb

Ohne ausgewaehlten gueltigen Produktfuehler ist der feste Schrankluftfuehler der
primaere Regelsensor.

In diesem Modus:

- regelt die PI-Regelung direkt auf die Schranklufttemperatur
- wird keine nicht gemessene Produkttemperatur behauptet
- bleibt der Produktfuehler optional als reine Anzeige oder Plausibilitaetsquelle
  nutzbar, sofern angeschlossen und im Programm erlaubt
- gelten weiterhin absolute Lufttemperatur- und Aktorsicherheitsgrenzen

## Regelsensor beim Kuehlen und Halten

Der fuer den Lauf wirksame primaere Regelsensor wird beim anschliessenden Kuehlen
und Halten standardmaessig weiterverwendet:

- produktgefuehrter Lauf -> Produktfuehler bleibt primaer
- luftgefuehrter Lauf -> Schrankluftfuehler bleibt primaer

Der Schrankluftfuehler bleibt in beiden Faellen Begrenzungs- und
Sicherheitssensor.

Ein laufender Wechsel des primaeren Sensors erfolgt nur gemaess der
spezifizierten Sensorfehler- und Rueckkehrregeln. Der Uebergang in die Kuehlphase
allein ist kein Grund fuer einen stillen Sensorwechsel.

## Innenluefter

Der Innenluefter laeuft waehrend aller temperaturgeregelten Phasen dauerhaft,
insbesondere:

- Vorheizen
- Halten der Vorheiztemperatur waehrend `WAITING_FOR_PRODUCT`, sofern die
  Vorheiztemperatur weiterhin geregelt wird
- Zielerreichung
- Zielqualifikation
- Fermentation
- Kuehlen
- Kuehlhalten
- manuelles Temperaturhalten
- Peltier-Totzeit innerhalb einer temperaturgeregelten Phase

Im normalen Standby ohne Temperaturregelung ist der Innenluefter aus.

Ein Fehlerzustand kann ein abweichendes Luefterverhalten verlangen; dies wird in
`SAFETY_AND_FAULTS.md` festgelegt. Die konkrete Nachlaufzeit wird in Phase 7B
behandelt.

## Zielqualifikation und kurze Abweichungen

Die Zielqualifikation verlangt, dass der primaere Regelsensor fuer eine
definierte Zeit ausreichend im Zielband liegt.

Kurze Abweichungen duerfen innerhalb einer konfigurierten Gnadenzeit toleriert
werden. Dauert die Abweichung laenger als diese Gnadenzeit, beginnt die
Zielqualifikation wieder bei null.

Verbindliche Regeln:

- Ein einzelner Messausreisser setzt die Qualifikation nicht zwingend sofort
  zurueck.
- Sensorfehler oder ungueltige Messwerte gelten nicht als erfolgreicher Aufenthalt
  im Zielband.
- Eine Gnadenzeit darf nicht dazu fuehren, dass ueberwiegend ausserhalb des
  Zielbands liegende Temperaturen qualifiziert werden.
- `bandCelsius` ist eine einseitige Toleranz/Halbbreite; die Grenze ist
  inklusiv: `abs(measured - target) <= bandCelsius`. Der bestehende
  Wertebereich wird zentral durch `program_limits::kMinimumQualificationBandCelsius`
  bis `program_limits::kMaximumQualificationBandCelsius` validiert.
- Der Evaluator unterscheidet `Unavailable`, `Invalid`, `OutsideBand`,
  `Grace`, `InBand` und `Complete`. Unavailable, Invalid, rueckwaerts laufende
  Zeit, eine zu grosse Luecke und ein abgelaufenes Grace-Fenster unterbrechen
  die aktuelle Episode und uebertragen keine Zeit.
- `Grace` mit `outsideElapsed == effectiveGraceMillis` ist bereits abgelaufen;
  eine direkte InBand-Rueckkehr vor dieser Grenze erhaelt den alten Kredit,
  schreibt aber keine Rueckkehrzeit gut.
- `qualificationValidSinceMillis` ist ausschliesslich Prozess-/Diagnosemarker.
  Der Evaluator liefert den einzigen Qualifikationsfortschritt und `Complete`;
  der Marker wird nie als zweite Zeitquelle ausgewertet.
- Die Qualifier-Evaluation erzeugt einen nicht mutierenden Kandidaten. Ein
  Kandidat wird bei persistierbarer Prozess-/Markeränderung erst nach
  erfolgreichem Write-before-Apply uebernommen; ohne solche Aenderung darf er
  RAM-only angewendet werden. Bei Persistenz-, Apply- oder Stale-Fehlern bleibt
  der vorherige Evaluatorzustand unveraendert; der fehlgeschlagene Kandidat ist
  single-use verworfen und ein Retry bewertet den unveraenderten Live-Zustand
  neu. `TargetQualificationContext` bindet Ziel, Band und Rolle. Der
  `TargetQualificationCommitContext` erweitert diesen Kontext um
  `runRevision` und `processTransitionSequence`. Qualifikationsdauer und
  Sample-Zeit sind separat durch den Orchestrator gebunden: Die Dauer wird
  gegen den kanonischen Live-Laufvertrag validiert, und
  `sampleTimestampMonotonicMillis` muss exakt zu
  `RunCheckpointTime.monotonicMillis` passen. Ohne identischen Lauf-,
  Prozess- und Zeitkontext ist der Kandidat stale; keine Revisionsaenderung
  wird dadurch allein automatisch als neue fachliche Episode behandelt.
- Ein erfolgreicher Prozess-/Marker-Commit liefert einen fluessigen
  Post-Commit-Hinweis fuer Target-, Cooling- oder Regelsensorwechsel. Nur der
  bereits angewendete effektive Kontext wird danach einmalig an den PI-Kern als
  `pendingContextTransition` uebergeben; eine Decision vor dem Commit ist nie
  selbst eine PI-Freigabe. `ProductInserted` erzeugt diesen Hinweis nur bei
  effektivem `Air -> Product`, nicht bei `Air -> Air`.
  Nur ein echter effektiver Rollenwechsel zwischen `Air` und `Product` erzeugt
  `SensorRoleChange`; der Moduswert allein erzeugt keinen solchen Hinweis.
- Die hardwarefreie
  `TemperatureControlApplicationOrchestrator`-Grenze kapselt den erfolgreichen
  Persistence-/RAM-Apply-Handoff fuer Commands, Prozessuebergaenge,
  Regelsensorauswahl und Recovery. Nur ein Ergebnis mit Status `Applied` darf
  den Hinweis konsumieren; fehlgeschlagene Writes oder Applies erreichen den
  PI-Kern nicht. Dieselbe Grenze leitet Vollresets aus dem kanonischen
  Before-/After-Laufzustand ab und leert PI/Qualifier bei neuem Lauf,
  Recovery/Rebase, Fault oder dem Verlassen der Temperaturregelung.
  Fuer diese Lifecycle-Entscheidung verwendet sie ausschliesslich den
  fluechtigen `TemperatureControlLifecycleSnapshot` mit `processState`; sie
  kopiert keinen vollstaendigen `RunCommandState`.
- PI- und Qualifier-RAM werden an der kanonischen Grenze fuer neuen Lauf,
  Recovery oder das Verlassen der Temperaturregelung fail-closed geleert.
  Normale Phasenwechsel im selben Regelkontext uebertragen diesen Vollreset
  nicht; Target-, Cooling- und Regelsensorwechsel verwenden ihre jeweilige
  Commit-/Transition-Policy.
- `ControlSensorRole` und `CommittedControlContextTransition` sind als kleine,
  dependency-arme gemeinsame Werttypen von den PI-Parametern und
  `TemperatureControlResult` getrennt. Prozess-, Kommando-, Persistenz- und
  Context-Schichten binden dadurch keinen breiten PI-Vertrag ein.
- Effektive Gnaden- und Sample-Gap-Werte sowie die konkreten
  Qualifikationswerte bleiben `TBD_COMMISSIONING` beziehungsweise Eigentum
  des freigegebenen Sampling-/Commissioning-Vertrags. Eigentum und
  Parameterstaende der #35-Werte stehen in `SENSOR_TUNING_COMMISSIONING.md`.
- Der Start der Fermentationszeit erfolgt erst nach vollstaendig erfolgreicher
  Zielqualifikation.

## Rueckkehr des Produktfuehlers nach Ersatzbetrieb

Das Verhalten ist pro Programm konfigurierbar.

Zulaessige Strategien:

- `remain_on_air_until_end`
- `manual_return_to_product`
- `automatic_validated_return_to_product`

Werkseinstellung fuer produktgefuehrte Standardprogramme:

```text
automatic_validated_return_to_product
```

Vor einem automatischen Rueckwechsel muss der Produktfuehler:

- wiederholt gueltige Messungen liefern
- CRC- und Buspruefungen bestehen
- innerhalb plausibler Temperatur- und Aenderungsgrenzen liegen
- fuer eine definierte Stabilitaetszeit gueltig bleiben
- mit dem aktuellen Prozesszustand vereinbar sein

Der Rueckwechsel:

- erfolgt nicht nach einem einzelnen gueltigen Messwert
- wird sichtbar angezeigt
- erzeugt einen Protokolleintrag
- wird als neue Laufrevision gespeichert
- kann quittiert werden, blockiert den laufenden Prozess aber nicht
- darf bei unplausibler Differenz zwischen Produkt und Luft zunaechst ausgesetzt
  werden

Stabilitaetszeit und Plausibilitaetsgrenzen bleiben `TBD_COMMISSIONING`.

## Aenderung von Laufwerten waehrend eines aktiven Prozesses

Zieltemperatur und verbleibende Dauer duerfen ueber eine ausdrueckliche
Laufaktion innerhalb sicherer Grenzen geaendert werden.

Vorgesehener Ablauf:

```text
Aktuellen Lauf bearbeiten
  -> neuen Zielwert beziehungsweise neue Restdauer eingeben
  -> alte und neue Werte zusammenfassen
  -> Auswirkungen und Grenzen pruefen
  -> ausdruecklich bestaetigen
  -> neue Laufrevision atomar speichern
  -> Regelung mit den bestaetigten effektiven Laufwerten fortsetzen
```

Verbindliche Regeln:

- Das gespeicherte Quellprogramm wird nicht automatisch veraendert.
- Der urspruengliche Programmschnappschuss bleibt nachvollziehbar.
- Die Aenderung wird als append-only Laufanpassung beziehungsweise neue
  Laufrevision gespeichert.
- Aenderungszeitpunkt, Quelle, alter Wert, neuer Wert und Begruendungscode werden
  protokolliert.
- Die neue Zieltemperatur muss innerhalb der programmseitigen und firmwarefesten
  Grenzen liegen.
- Die Restdauer darf nicht negativ werden.
- Eine Verlaengerung oder Verkuerzung darf bereits abgeschlossene Phasen nicht
  rueckwirkend umdeuten.
- Eine Aenderung waehrend Vorheizen oder Zielqualifikation wird phasenbezogen
  validiert und kann eine erneute Zielqualifikation erfordern.
- Sicherheitslogik darf eine Aenderung ablehnen.
- Die genaue Benutzeroberflaeche verwendet Zusammenfassung und Bestaetigung vor
  der Aktivierung.

Weitere direkte Laufparameter werden nicht still ueber normale
Einstellungsseiten veraendert.

## Architekturgrenzen

Die Implementierung trennt mindestens:

1. Sensorerfassung und Plausibilisierung
2. Auswahl des primaeren Regelsensors
3. Regelstrategie
4. Luftbegrenzung
5. Sicherheitsfreigabe
6. Aktoranforderung
7. H-Bruecken- und Luefterlogik
8. Persistenz und Diagnose

Dadurch kann eine spaetere Kaskaden- oder PID-Strategie ergaenzt werden, ohne
Sicherheitslogik oder direkte Aktoransteuerung in den Regler selbst zu
vermischen.

## Akzeptierte Entscheidungen aus Phase 7A

- [x] zeitproportionale PI-Regelung im ersten Release
- [x] vollstaendiger PID mit Autotuning als spaetere Erweiterung vorbereitet
- [x] Heizen, neutraler Bereich und Kuehlen auch waehrend der Fermentation
- [x] Richtungswechsel nur mit Hysterese, Abschaltung und Totzeit
- [x] Produktfuehler primaer, Schrankluftfuehler als fruehe Begrenzung und
      absolute Sicherheit
- [x] vollstaendige Kaskadenregelung `cascade_product_air` vorgemerkt, aber nicht
      Bestandteil des ersten Releases
- [x] primaeren Regelsensor beim Kuehlen und Halten weiterverwenden
- [x] Innenluefter waehrend aller temperaturgeregelten Phasen und Totzeiten aktiv
- [x] kurze Zielbandabweichungen innerhalb einer Gnadenzeit tolerieren
- [x] Rueckkehrstrategie des Produktfuehlers pro Programm konfigurierbar
- [x] bei produktgefuehrten Standardprogrammen validierter automatischer
      Rueckwechsel
- [x] Zieltemperatur und verbleibende Dauer als ausdrueckliche protokollierte
      Laufanpassung aenderbar

## Noch offen fuer Phase 7B und 7C

- Schaltfenster fuer zeitproportionale Ansteuerung
- Mindest-Ein- und Mindest-Auszeit des Peltiers
- konkrete Polaritaetswechsel-Totzeit und Umschalthysterese
- Verhalten bei sehr kleinen Reglerausgaengen
- konkrete Produktionswahl der validierten Anti-Windup-/Integral-
  Transition-Policy je Phase
- PI-Parameter fuer Luft- und Produktbetrieb
- fruehe obere und untere Luftbegrenzungen
- absolute Temperatur-Sicherheitsgrenzen
- Innen- und Aussenluefter-Nachlaufzeiten
- Verhalten der Luefter bei Fehlern
- Filterung, Abtastrate und Plausibilisierung der Sensorwerte
- konkrete Zielband-, Qualifikationsdauer- und Gnadenwerte
- validierte Stabilitaetszeit fuer Sensor-Rueckwechsel
- Inbetriebnahme-, Sprungantwort- und Tuningverfahren
- Kriterien fuer eine spaetere Freigabe von `cascade_product_air`
- Kriterien fuer eine spaetere PID- oder Autotuning-Funktion
