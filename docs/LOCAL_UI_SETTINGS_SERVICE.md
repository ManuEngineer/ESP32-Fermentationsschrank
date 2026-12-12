# Lokales Menue, Einstellungen und Service

## Status

Dieses Dokument definiert Menuestruktur, Diagnose, Servicezugang,
Wiederherstellung, Touchkalibrierung und Sprachen. Sicherheits- und
Recoverykorrekturen aus PR #38 sind integriert.

Die feste Device-Shell mit genau vier Slots, Plattformbereichen und
App-Erweiterungspunkten folgt
[`DEVICE_UI_ARCHITECTURE_DECISIONS.md`](DEVICE_UI_ARCHITECTURE_DECISIONS.md).

## Hauptmenue und Plattformbereiche

```text
Menue

[Programme verwalten]
[Einstellungen]
[Meldungen und Protokolle]
[Diagnose]
[Service]
[Systeminformationen]

[Zurueck]
```

Regeln:

- `Status` und `Service` sind feste Plattformbereiche der Shell. Die App darf
  eigene Status-, Diagnose-, Kalibrier- und Wartungsseiten nur ueber die
  rendererunabhaengigen Erweiterungspunkte hinzufuegen; Plattformseiten und
  ihre Schutzregeln bleiben erhalten.
- Jeder Bereich nutzt die vier festen Slots. Auf langen Seiten bewegen sichtbare
  `Auf`-/`Ab`-Schaltflaechen am rechten Inhaltsrand; Wischen ist nicht noetig.
- normale Funktionen stehen vor technischen Funktionen
- `Service` ist klar als geschuetzt gekennzeichnet
- `Diagnose` ist keine Aktorsteuerung
- ein laufender Prozess bleibt jederzeit erreichbar
- zerstoererische Funktionen stehen nicht im ersten normalen Menueblick

### Umgesetzter R1-Stand der lokalen Touch-UI (Issue #172)

Die lokale Touch-UI erreicht Einstellungen ueber den Standby-Slot
`Einstellungen` (`Start | Programme | Status | Einstellungen`). Die Seite
`Einstellungen` listet in fester Reihenfolge:

1. Sprache
2. Zeit / Zeitzone
3. Geraetename
4. Netzwerk
5. Webzugang
6. Service (lokalisiertes Textlabel `Service (PIN)` / `Servicio (PIN)`; ein Schloss-Symbol ist nicht umgesetzt)

Navigationspfade: `Sprache` und `Zeit / Zeitzone` oeffnen dieselben Seiten wie
die Header-Elemente Sprache und Uhrzeit; `Geraetename` oeffnet die
Bildschirmtastatur und Zurueck/Abbrechen/Uebernehmen kehren zu `Einstellungen`
zurueck; `Netzwerk` und `Webzugang` oeffnen die bestehenden Seiten. Der
Geraetename ist waehrend eines aktiven Laufs nicht aenderbar (der Owner
entscheidet). Die Zeitkorrektur im Recovery ist nicht angeboten. Die
Baumdarstellung oben bleibt die Zielstruktur; sie beschreibt hier kein
zusaetzlich umgesetztes Hauptmenue.

Umsetzungsstand `Service (PIN)` in Release 1 (Issue #188 A, Plan
`docs/tasks/issue-188-service-pin-entry-plan.md`):

- Der Eintrag `Service (PIN)` ist immer antippbar und zeigt keinen
  Sperrgrund. Ohne lokale Servicefreigabe oeffnet er direkt die PIN-Seite, mit
  gueltiger Freigabe die Service-Seite. Das Oeffnen der PIN-Seite erteilt keine
  Berechtigung.
- Die PIN-Seite bietet eine vierstellige maskierte Eingabe (Ziffern 1-0,
  Entf, Leeren), `Abbrechen`, `Bestaetigen` und "PIN vergessen?". Die Pruefung
  erfolgt ausschliesslich ueber den bestehenden Authentifizierungs-Owner
  (`AuthenticationDomain::verifyServicePin`, persistente Fehlversuchs- und
  Sperrregeln); die PIN wird weder gespeichert noch protokolliert. Eine
  Service-PIN entsteht nur ueber die Webzugangs-Einrichtung.
- Freigabe nur aus validiertem `STANDBY` (Lebenszyklus `Ready`, kein Lauf,
  keine offene Recovery-Entscheidung, Konfiguration geladen). Die lokale
  Freigabe endet nach 10 Minuten Inaktivitaet, bei ausdruecklichem
  `Abmelden`, beim Verlassen von `STANDBY`, bei `ServiceRequired`, bei jedem
  Neustart sowie bei Werksreset oder Neuinitialisierung der Authentifizierung.
  Sie ist von Web-Sitzungen getrennt.
- Nach korrekter PIN ist die Service-Seite der geschuetzte Einstieg mit
  `Abmelden`. Die Seite bietet eine Zeile `Sensoren` (lokale Sensorverwaltung,
  siehe unten); weitere Servicefunktionen hinter diesem Einstieg (Aktortests,
  Parameter, normales Wiederherstellungsmenue, Touchkalibrierung) sind bis zu
  ihrem Owner (#28) nicht umgesetzt. Der PIN-geschuetzte Werksreset
  (#19 Ablauf A) ist umgesetzt: auf der **entsperrten** Service-Seite belegt
  `Werksreset` den Slot 2 (ersetzt dort `Status`, der ueber Diagnose und
  Startseite erreichbar bleibt); die gesperrte Seite zeigt weiter `Status`.
- Der Slot `Wiederherstellung` der Service-Seite oeffnet die
  **Lauf-Recovery-Seite** (Fortsetzung/Fallback eines unterbrochenen Laufs). Er
  ist **nicht** das normale PIN-geschuetzte Wiederherstellungsmenue weiter
  unten in diesem Dokument; im `STANDBY` bietet die Lauf-Recovery-Seite nichts
  Bedienbares.
- Ohne Freigabe bleiben geschuetzte Ziele gesperrt, auch ueber
  `Status -> Diagnose -> Service`; dort fuehrt `PIN` zur PIN-Eingabe. Ausnahme
  ist die **lesende** Zeile `Sensoren` der Service-Seite: sie ist ohne Freigabe
  ueber diesen Diagnoseweg erreichbar (nur das Bearbeiten ist gesperrt); die
  Zeile `Service` unter `Einstellungen` fuehrt ohne Freigabe weiter zur
  PIN-Eingabe. Die
  lesende Diagnose-Seite (D1) ist umgesetzt (siehe [Plan](tasks/issue-28-readonly-diagnostics-first-slice-plan.md)).

### Lokale Sensorverwaltung (#28, mit #34)

Umgesetzt in PR #239 (Plan [issue-28-local-sensor-service-integration-plan](tasks/issue-28-local-sensor-service-integration-plan.md)).
Die Seite `Service -> Sensoren` ist die **lesende** Sicht auf den vorhandenen
Sensor-Inbetriebnahmedatensatz der ServiceConfiguration (Schema 3: ROM und Offset
je Rolle Schrankluft, Kuehlkoerper und bis zu vier Produktfuehler); sie braucht
keine PIN. Je Eintrag fuehrt sie **drei getrennte Identitaetsebenen**: die
gespeicherte Zuordnung, die letzte Busenumeration und die tatsaechlich
verwendete Identitaet der Pipeline; weichen sie ab, wird das ausgewiesen
(`weicht ab - wirkt nach Neustart`), nie still angeglichen, und Qualitaet wird
nur angezeigt, wenn die verwendete Identitaet zur Zeile gehoert. Fehlende
Konfiguration, nicht zugeordnet, ungueltiger Datensatz, Enumeration noch nicht
verfuegbar, Bus nicht erreichbar, Buskonflikt/Overflow, ROM nicht erkannt und
nicht angeschlossener Produktfuehler sind einzeln unterschieden; es werden keine
simulierten Werte angezeigt. Hinweise auf der Seite: Offset gespeichert, Wirkung
auf die Messung nicht belegt; nicht qualifiziert (Qualifikation durch #34).

Erkannte, keiner Rolle zugeordnete ROMs werden einzeln mit ROM und Bus
genannt (auch ohne Datensatz oder bei voller Registrierung); mehrere Geraete am
Einzelbus sind ein Konflikt (der Sampler liefert dann keine Probe); ein Busbericht
vor dem ersten Zyklus gilt nicht als Busfehler.

Der **Bearbeitungsablauf** (Kandidat -> ROM waehlen / Offset ueber das
Tastenfeld -> Vorschau alt->neu -> Bestaetigen oder Abbrechen -> Ergebnis) laeuft
ueber die vorhandene Service-Lease und die kanonische Validierung
(`validateSensorCommissioning`), schreibt ueber den vorhandenen
`ConfigurationService` und kennt kein zweites Schema. Der Kandidat ist an die
lokale Servicesitzung, den Servicezustand und die Konfigurationsrevision
gebunden; eine neue Anmeldung autorisiert keinen alten Kandidaten. Die
Application erzwingt Lease, Standby, Sitzung und Schreibfreigabe zum
Ausfuehrungszeitpunkt (auch ohne Workspace). Offsets gehoeren zur ROM-Identitaet:
ein anderes ROM beginnt mit Offset 0. Produktfuehler koennen innerhalb der
Kapazitaet vier hinzugefuegt und entfernt werden; ein Wiederhinzufuegen stellt
den alten Offset nicht wieder her. Ein vorhandener, aber ungueltiger Datensatz
bleibt lesend (kein implizites Loeschen). Die Application prueft zusaetzlich das
Aenderungsdelta gegen den gespeicherten Datensatz derselben Revision: hoechstens
ein Eintrag aendert sich (Erstzuordnung: beide feste Rollen), ein neu
zugeordnetes ROM muss am Bus seiner Rolle verlaesslich beobachtet sein, ein
neues ROM traegt Offset 0, solange der Offset nicht ausdruecklich bearbeitet
wurde; unveraenderte registrierte Identitaeten brauchen keine aktuelle
Anwesenheit. **Im Geraetepfad bleibt das Schreiben
gesperrt** (`sensorCommissioningWriteAuthorized=false`, sichtbarer Grund
`Sensorschreiben nicht freigegeben`); der Schreibpfad ist nur in den
Native-/Simulationstests ausgefuehrt. Eine ROM-Aenderung wirkt erst nach einem
Neustart; die tatsaechliche Anwendung des Offsets auf die laufende Messung ist
nicht Teil dieser Aenderung. Die Freigabe des Schreibens am Geraet ist eine
eigene Ownerentscheidung.

## Waehrend eines Laufes

Aenderbar bleiben nur ungefaehrliche Komfortwerte, beispielsweise:

- Displayhelligkeit und Abdunkeln
- Sprache
- zulaessige Toneinstellungen
- Stummschaltung gemaess Meldungsregeln

Gesperrt bleiben:

- Sensorzuordnung
- Regel-, Sicherheits-, Luefter- und Peltierparameter
- Direktstart-Freigaben
- Aktortests
- Touchkalibrierung
- Wiederherstellung und Werksreset
- Firmwareupdate mit Laufwirkung

Diagnose bleibt lesend verfuegbar und zeigt mindestens Temperaturen,
Sensorstatus, Regelmodus, Prozessphase, Aktoranforderung, Luefter,
Wiederanlaufstatus, Fehler, Netzwerk, Firmware und Resetursache.

## Normaler Servicebereich

Der normale Servicebereich ist durch eine vierstellige PIN geschuetzt.

Mindestens PIN-geschuetzt:

- Aktor- und Ausgangstests
- Sensorzuordnung
- technische Sensor- und Regelparameter
- Direktstart-Freigaben
- normale Wiederherstellungsaktionen
- normal aus dem Menue gestarteter vollstaendiger Werksreset
- Touchkalibrierung

Die PIN hebt keine Sensor-, Aktor-, Persistenz- oder Sicherheitspruefung auf.
Fehlversuche werden begrenzt oder verzoegert. Kritische Aktionen besitzen eine
eigene Bestaetigung.

Frei sichtbar bleiben Firmwareversion, Geraete-, Netzwerk- und Zeitstatus,
Anzeigehelligkeit sowie passive Logs und Diagnose. Neustart,
Netzwerkruecksetzen sowie gespeicherte Daten exportieren oder loeschen benoetigen
eine eigene Bestaetigung. Die normale, aus dem Menue gestartete
Touchkalibrierung benoetigt **immer Service-PIN und eigene bewusste
Bestaetigung**. Werkseinstellungen, Aktortest, Sensorkalibrierung,
Reglerparameter, Hardwarezuordnung und andere sicherheitsrelevante
Servicefunktionen benoetigen zusaetzlich die PIN.

### Eintritt und Aktortests

- Eintritt nur aus validiertem `STANDBY`
- nie aus aktivem Lauf, `FAULT` oder `SAFE_BOOT`
- Aktortests zeitlich und leistungsmassig begrenzt
- beim Verlassen alle Testausgaenge AUS
- erforderlicher Luefternachlauf bleibt aktiv

## Automatische Servicesperre

Nach Inaktivitaet wird der Servicebereich geschlossen:

1. laufenden Test abbrechen
2. Peltier und beide Richtungen AUS
3. Testausgaenge AUS
4. erforderlichen Nachlauf ausfuehren
5. Berechtigung verwerfen
6. sicheren Bildschirm anzeigen

Die lokale Touch-Servicefreigabe endet nach **10 Minuten Inaktivitaet**. Diese
Zeit ist ein zentraler Build-/Produktparameter, nicht ueber die UI aenderbar
und besitzt in Release 1 keine absolute Maximaldauer. Relevante Bedienung im
geschuetzten Bereich setzt den Inaktivitaetstimer zurueck; Hintergrundupdates
und automatische Anzeigen nicht.

Die Freigabe wird ebenso bei Geraeteneustart, ausdruecklichem Abmelden und bei
den durch den Safetyvertrag definierten sicherheitsrelevanten Zustandswechseln
verworfen. Editoren duerfen dabei keine Eingabe still verlieren; Speichern
fordert nach erneutem Entsperren wieder die PIN.

## Normales Wiederherstellungsmenue

Im PIN-geschuetzten Servicebereich:

```text
Wiederherstellung

[Standardprogramme wiederherstellen]
[Benutzereinstellungen zuruecksetzen]
[Netzwerkeinstellungen loeschen]
[Touchkalibrierung zuruecksetzen]
[Vollstaendiger Werksreset]

[Zurueck]
```

### Standardprogramme

Stellt den unveraenderlichen Factory-Katalog wieder her. Benutzerprogramme und
Protokolle bleiben erhalten, sofern nicht ausdruecklich anders bestaetigt.

### Benutzereinstellungen

Vor dem Reset werden alle betroffenen Gruppen angezeigt.

### Netzwerk

Loescht WLAN- und Netzwerkkonfiguration, nicht Programme und Laufprotokolle, und
fuehrt in den Einrichtungszustand.

### Touchkalibrierung

Loescht nur Kalibrierwerte und startet beim naechsten geeigneten Zeitpunkt eine
neue Kalibrierung. Nicht waehrend eines Laufes.

### Normaler vollstaendiger Werksreset

- nur ohne Lauf
- PIN-geschuetzt
- mindestens zweistufig bestaetigt
- zeigt geloeschte und wiederhergestellte Daten
- stellt Factory-Programme und Ersteinrichtung her

Umsetzung (Issue #19 Ablauf A): Der Ablauf ist derselbe wie beim
PIN-unabhaengigen Vollreset (Datenverlustwarnung, bewusste Bestaetigung,
langes Gedrueckthalten, vorhandener Resetkern). Als PIN-Nachweis dient die
aktive lokale Servicefreigabe; es gibt keine zweite PIN-Eingabe und keine
PIN-Ablage im Ablauf. Der Beginn setzt die Freigabe im validierten `STANDBY`
voraus. Ein noch nicht ausgefuehrter Ablauf ist an genau diese Freigabe
gebunden: Endet sie (Abmelden, 10 Minuten Inaktivitaet, Verlassen von
`STANDBY`, Neuinitialisierung der Authentifizierung) oder wird sie durch einen
neuen PIN-Login ersetzt, wird der Ablauf verworfen, ohne Reset; ein neuer
Beginn ist noetig. Jede bewusste Eingabe auf der Reset-Seite verlaengert die
Freigabe. Eine bereits gestartete Ausfuehrung wird durch Abmelden nicht
rueckgaengig gemacht. Der `Wiederherstellung`-Slot bleibt ausschliesslich die
Lauf-Recovery.

## Vergessene Service-PIN

Es gibt keinen isolierten PIN-Bypass und keinen ungeschuetzten Servicezugang.
Es gibt jedoch einen **separaten PIN-unabhaengigen lokalen Vollreset**, weil die
vergessene PIN fuer ihre eigene Wiederherstellung nicht verlangt werden darf.

Verbindlicher Ablauf:

```text
Geraet einschalten oder SAFE_BOOT aktiv
-> physischen Recoveryweg bewusst ausloesen
-> alle Aktoren und beide BTS7960-Richtungen bleiben AUS
-> mehrstufige Warnung ueber vollstaendigen Datenverlust
-> lange bewusste lokale Bestaetigung
-> vollstaendigen Werksreset ausfuehren
-> Ersteinrichtung starten
```

Umsetzung in Release 1 (Ownerentscheid O-R1 = B+, Issue #19): zwei lokale
Zugaenge zu **demselben** mehrstufigen Ablauf (Datenverlustwarnung, bewusste
Bestaetigung, langes Gedrueckthalten):

- Normalbetrieb: Taste "PIN vergessen?" auf der lokalen PIN-Seite
  (`Einstellungen -> Service (PIN)`, ohne PIN-Eingabe und auch waehrend einer
  PIN-Sperre erreichbar, sofern der Werksreset-Owner den Ablauf zulaesst);
- `SAFE_BOOT`: eigener lokaler Eintrag "Vollstaendiger Werksreset" auf der
  Startseite, unabhaengig vom gesperrten Servicebereich.

Der Zugang gilt auch fuer eine Konfiguration ohne geladene Runtime, die der
Recoverykern ausdruecklich als `ResetEligibleNoRuntime` zulaesst (Eintrag auf der
eingeschraenkten Startseite; nach dem Reset bleibt der Betrieb bis zum Neustart
gesperrt: "Geraet vollstaendig aus- und wieder einschalten"). Nicht zugelassene
Zustaende (globaler Scanblocker, Identitaetskollision, unbekannte Bootstrap-
Integritaet) bieten den Reset nie an.

Es gibt keine zusaetzliche Hardware und keine neue Boot-Geste; die
Raw-Touch-Recovery bleibt ausschliesslich der Touchkalibrierung vorbehalten. Die
Dauer des langen Gedrueckthaltens betraegt 5000 ms durchgehend auf dem
Halteziel (Ownerentscheid, fest, keine separate Laufzeitkonfiguration);
Loslassen oder Verlassen des Halteziels setzt den Fortschritt zurueck. Nach dem
Reset werden Netzwerk-Verbindung und HTTP-Server geordnet beendet; gelingt das
nicht erkennbar, meldet die Anzeige "Werksreset durchgefuehrt. Netzwerk konnte
nicht sicher beendet werden. Geraet vollstaendig aus- und wieder einschalten."

Regeln:

- nicht ueber Web oder Netzwerk ausloesbar
- keine Aktor- oder Servicefunktionen werden freigeschaltet
- kein alleiniger PIN-Reset
- konkrete rohe Touchgeste oder andere physische Eingabe bleibt
  `TBD_HARDWARE`
- UART-Loeschen beziehungsweise Neu-Flashen bleibt letzter physischer Recoveryweg

## Touchkalibrierung

### Normaler Weg

Die normale, aus dem Menue gestartete Touchkalibrierung ist nur im
PIN-geschuetzten Servicebereich nach einer eigenen bewussten Bestaetigung
zulaessig. Neue Werte werden erst nach erfolgreicher Plausibilitaetspruefung
gespeichert.

### PIN-unabhaengige Raw-Touch-Recovery bei unbrauchbarer Kalibrierung

```text
Geraet einschalten
-> Touch mindestens 10 Sekunden roh gedrueckt halten
-> Beruehrung ohne gespeicherte Kalibrierung erkennen
-> ausschliesslich Kalibrierungs-Recovery starten
-> Punkte erfassen und pruefen
-> erst danach speichern
```

- ist PIN-unabhaengig, erlaubt aber ausschliesslich die
  Kalibrierungswiederherstellung und keinen allgemeinen Servicezugang
- alle Aktoren bleiben AUS
- bei Abbruch bleiben alte beziehungsweise keine Werte aktiv
- Rohwerte und Controlleranbindung bleiben `TBD_HARDWARE`

Die Touchkalibrierungs-Recovery und der PIN-unabhaengige Vollreset muessen durch
unterschiedliche, eindeutig bestaetigte Ablaeufe getrennt sein. Mangels
physischer Bedienelemente duerfen weder Taster noch Encoder als Ersatzweg
vorausgesetzt werden; konkrete Raw-Touch-Geste, Schwellen und
Verwechselungsschutz bleiben `TBD_HARDWARE` und Scope von #31.

## SAFE_BOOT-Oberflaeche

`SAFE_BOOT` bietet keinen normalen PIN-Servicebereich. Es bietet nur einen
reduzierten, aktorfreien Diagnose-/Recoveryzugang:

- passive Diagnose
- Fehler- und Resetjournal
- Exporte
- Netzwerkwiederherstellung ohne Aktorwirkung
- PIN-unabhaengigen Vollreset
- Hinweise zum UART-Recoveryweg

Nicht angeboten werden Servicebereich, Lueftertest, Summer, BTS7960 oder Peltier.

## Sprachen

Release 1:

1. Deutsch
2. Spanisch
3. Englisch

Zu uebersetzen sind Menues, Phasen, Startzusammenfassungen, Warnungen, Fehler,
Service, Diagnose, Wiederherstellung, Kalibrierung und Standardprogramme.
Benutzerdefinierte Namen werden nicht automatisch uebersetzt.

Technische Regeln:

- stabile Sprachschluessel statt sichtbarer Texte in der Prozesslogik
- Plattform und App besitzen getrennte Textnamensraeume. Jede Firmware legt
  die enthaltenen Sprachpakete zur Build-Zeit fest; die aktive lokale Sprache
  bleibt persistent zur Laufzeit waehbar.
- gleicher Funktions- und Sicherheitsumfang in allen Sprachen
- fehlende Uebersetzung: aktive Sprache, danach Englisch, danach sichtbarer
  technischer Schluessel
- Sprachwechsel ohne Wirkung auf Programme oder Lauf
- Sprachpakete deklarieren ihren Zeichensatz, Fontunterstuetzung,
  Textlaengenpruefung und 320-x-240-Eignung; es wird kein voller grosser
  Unicode-Font eingebunden

## Branding und Themes

Das Standardbranding ist ManuEngineer und wird mit Logo, Bootlogo und
semantischen Theme-Grundwerten zur Build-Zeit festgelegt; Laufzeitbranding ist
nicht Teil von Release 1. Release 1 enthaelt nur das ManuEngineer Dark Theme.
Die Plattform kann spaeter weitere bereits zur Build-Zeit enthaltene Themes
laden; die aktive Themeauswahl ist persistent und verwendet ausschliesslich
semantische Tokens. Unvollstaendige Themes fallen sicher auf das Standardtheme
zurueck.

## Akzeptierte Entscheidungen

- [x] getrennte normale, Diagnose- und Servicebereiche
- [x] waehrend eines Laufes nur Komforteinstellungen
- [x] Diagnose waehrend eines Laufes nur lesend
- [x] normaler Servicebereich vierstellig PIN-geschuetzt
- [x] Aktortests nur aus validiertem `STANDBY`
- [x] `SAFE_BOOT` bleibt aktorfrei
- [x] automatische Servicesperre
- [x] normaler Werksreset PIN-geschuetzt
- [x] PIN-unabhaengiger lokaler Vollreset nur bei vergessener PIN
- [x] Touch-Recovery ueber rohe Beruehrung beim Boot
- [x] drei Sprachen
