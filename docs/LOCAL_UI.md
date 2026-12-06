# Lokale Touch-Bedienung

## Status

Dieses Dokument beschreibt die lokale Bedienoberflaeche auf dem
320-x-240-Pixel-Touchdisplay. Die in Phase 4A akzeptierten Grundlagen sind
verbindlich. Detailablaeufe, einzelne Dialoge und die genaue visuelle Gestaltung
werden in den folgenden Teilphasen ergaenzt.

Die verbindliche Shell-, Sprach-, Theme- und Renderergrenze steht in
[`DEVICE_UI_ARCHITECTURE_DECISIONS.md`](DEVICE_UI_ARCHITECTURE_DECISIONS.md).

## Hardware- und Bedienannahmen

- Displayausrichtung: Querformat, 320 x 240 Pixel
- resistiver Touchscreen
- Bedienung muss ohne Wischgesten vollstaendig moeglich sein
- grosse, deutlich getrennte Schaltflaechen
- keine wichtigen Funktionen nur ueber kleine Symbole
- jeder Unterdialog besitzt einen klaren `Zurueck`- oder `Abbrechen`-Weg
- kritische Aktionen benoetigen eine bewusste Bestaetigung
- es gibt keine physischen Taster, keinen Encoder, keinen Programmwahlschalter
  und keine Status-LED als Bedien- oder Recoveryersatz

Die genaue Touchkalibrierung und der konkrete Touchcontroller bleiben von der
Hardwareverifikation abhaengig.

## Feste Device-Shell

Jede normale lokale Ansicht verwendet dieselbe Shell: Der Header zeigt das zur
Build-Zeit gewaehlte Branding, die aktive Sprache, WLAN-Status und Uhrzeit. Der
mittlere Bereich gehoert vollstaendig der aktiven Anwendung oder dem gewaehlten
Plattformbereich.

Am unteren Rand befinden sich immer genau vier gleich breite, feste Slots.
Nicht benoetigte Slots bleiben sichtbar leer und verbreitern keine anderen
Slots. Auf der Hauptansicht enthalten sie die primaeren App- und
Plattformbereiche; auf Unterseiten enthalten sie lokale Navigation, Tabs,
`Home`, `Zurueck`, `Abbrechen` oder `Speichern`. Auf der ersten Ebene unterhalb
der Hauptansicht ist `Home` sichtbar, auf tieferen Ebenen ersetzt `Zurueck` es
und steigt genau eine Ebene auf. Ungespeicherte Aenderungen und kritische
Abläufe duerfen dadurch weder still verworfen noch umgangen werden.

Jede Beschriftung der vier unteren Slots ist auf allen Seiten und Zustaenden in
DE, EN und ES vollstaendig lesbar, auch bei deaktivierten Slots (Ownerentscheid
2026-12-05, Issue #222). Standardschrift bleibt Montserrat 14; Montserrat 12 und
eine zweite Zeile werden nur eingesetzt, wo sie dafuer noetig sind. Abschneiden,
Auslassungszeichen und Lauftext sind fuer Aktionsbeschriftungen unzulaessig. Eine
kuerzere Beschriftung darf keine andere Aktion nahelegen.

Dasselbe gilt fuer jeden festen Text jeder Seite und jedes Zustands (Titel,
Zeilen, Werte aus Aufzaehlungen, Hinweise, Tastaturtasten, Bestaetigungswarnung;
Ownerentscheid 2026-12-06, Issue #222): vollstaendig sichtbar in DE, EN und ES,
mit Montserrat 14, nur wo noetig Montserrat 12 oder Zeilenumbruch im Rechteck des
Textes, ohne Aenderung des Wortlauts. Ausgenommen ist nur das Abschneiden
freigegebener Nutzerdaten am Feldende (Programmname, Gerätename, davon abgeleitete
SSID); ihre feste Beschriftung bleibt sichtbar. Das Loeschen-Overlay zeigt nur die
Warnung.

Nur Splashscreen, Touchkalibrierung, kritische Recoverybildschirme und
ausdruecklich nicht unterbrechbare Sicherheits- oder Bestaetigungsablaeufe
duerfen die Shell voruebergehend vollflaechig ersetzen. Status und Service sind
Plattformbereiche; die Fermentations-App darf rendererunabhaengige
Unterseiten hinzufuegen, aber keine Plattformseiten oder Schutzregeln ersetzen.

## Grundprinzip: zustandsabhaengiger Hauptbildschirm

Der Hauptbildschirm passt sich dem aktuellen Betriebszustand an. Das Geraet
zeigt nicht immer zuerst ein starres Hauptmenue.

### Standby

Im Standby stehen Status und Startfunktionen im Vordergrund.

Beispiel:

```text
Fermentationsschrank

Schrank       Produkt
22,4 °C       --.- C
              ! Fehler
! Kuehlkoerper: veraltet

[Programm starten]
[Manueller Betrieb]
[Menue]
```

Verbindliche Inhalte:

- genau zwei gleich grosse Temperaturkacheln, beschriftet `Schrank` und
  `Produkt` und der Sensorrolle zugeordnet, nicht der Position; die technische
  Sensorrolle bleibt `Schrankluftfuehler` (Ownerentscheid 2026-12-05, #222)
- bei gueltigem Wert nur Rollenname und Temperatur; veraltet: letzter gueltiger
  Wert (ohne Wert `--.- C`) mit Zeile `veraltet`; Fehler: `--.- C` mit `Fehler`;
  frischer unqualifizierter Rohwert: Wert mit `roh`; nicht verfuegbare Werte
  bleiben gekennzeichnet; kein Rohwert bei qualifizierter Rolle. Ein eigener
  Zustand `nicht angeschlossen` wird nicht gezeigt, solange die vorhandenen
  Zustaende ihn nicht zuverlaessig von einem Fehler unterscheiden
- Warnzeilen nennen Warnsymbol und Text, nie nur eine Farbe
- eine Stoerung des Kuehlkoerperfuehlers (veraltet, Fehler, nicht verfuegbar)
  erscheint als Warnzeile ohne Temperaturwert, mit und ohne aktiven Lauf; der
  Kuehlkoerperwert selbst steht nicht auf der Hauptansicht
- Start eines gespeicherten Programms
- Start eines manuellen Betriebs
- Zugang zu Menue, Einstellungen und Servicefunktionen

Umgesetzter R1-Stand der lokalen Touch-UI (Issue #172): Im Standby belegen die
vier festen Slots `Start | Programme | Status | Einstellungen`. Servicefunktionen
liegen unter `Einstellungen`, nicht als eigener Standby-Slot; die Texte der
Beispielansicht oben sind nicht der Layoutvertrag.

### Laufender Prozess

Waerend eines Laufes stehen Prozesszustand, Temperaturen und verbleibende Dauer
im Vordergrund.

Beispiel:

```text
Joghurt mild
FERMENTIERT

Soll:       42,0 °C
Produkt:    41,8 °C
Schrank:    42,3 °C
Restzeit:   06:14

[Details]       [STOP]
```

Der dargestellte Phasenname muss fuer normale Benutzer verstaendlich sein. Die
internen Zustandsnamen wie `QUALIFYING_TARGET` duerfen in der normalen Ansicht
nicht zwingend unveraendert angezeigt werden.

Moegliche Benutzernamen:

| Interner Zustand | Normale Anzeige |
|---|---|
| `PREHEATING` | Schrank wird vorbereitet |
| `WAITING_FOR_PRODUCT` | Produkt einsetzen |
| `REACHING_TARGET` | Zieltemperatur wird erreicht |
| `QUALIFYING_TARGET` | Zieltemperatur wird geprüft |
| `FERMENTING` | Fermentation laeuft |
| `COOLING` | Wird heruntergekuehlt |
| `COOL_HOLDING` | Wird gekuehlt gehalten |
| `COMPLETED` | Programm beendet |

Die Anzeige fuer `QUALIFYING_TARGET` bezeichnet die Zielqualifikation und darf
nicht mehr mit dem frueher verwendeten Begriff `Stabilisierung` benannt werden.
Die endgueltigen Formulierungen werden spaeter sprachlich geprueft.

## Navigation

Die Bedienung erfolgt primaer ueber grosse Schaltflaechen.

Verbindliche Regeln:

- keine notwendige Wischgeste
- keine versteckten Randgesten
- `Zurueck` ist in Unterseiten immer eindeutig erreichbar
- `STOP` ist waehrend eines Laufes eindeutig sichtbar, aber gegen
  versehentliche Ausloesung geschuetzt
- Dialoge duerfen nicht mehrere unterschiedliche Aktionen unter identischen
  Symbolen verstecken
- bei mehr Inhalt als auf eine Seite passt, bewegen sichtbare `Auf`-/`Ab`-
  Schaltflaechen am rechten Inhaltsrand seitenweise oder um vollstaendige
  Eintraege; weder horizontales noch freies Wischscrollen ist erforderlich

## Temperaturanzeige

Produkt- und Schranktemperatur werden waehrend eines Laufes grundsaetzlich
gleichwertig und gleich gross angezeigt, sofern beide verfuegbar sind.

Beispiele:

```text
Produkt     41,8 °C
Schrank     42,3 °C
```

```text
Produkt     --.- °C
Schrank     24,1 °C
```

Die Hauptansicht muss nicht durch unterschiedliche Schriftgroessen erklaeren,
welcher Sensor die Regelung fuehrt. Diese technische Information wird unter
`Details` angezeigt.

Die Detailansicht zeigt mindestens:

- aktiver Regelmodus: Produkt oder Schrankluft
- primaerer Regelsensor
- Sensorstatus beider Fühler
- Sollwert
- Zielband beziehungsweise Regeltoleranz, sofern fuer Benutzer freigegeben
- aktuelle Prozessphase
- Heiz-, Kuehl- oder Halteanforderung
- Warnungen oder ein erfolgter Sensorersatz

Bei nur einem verfuegbaren Sensor bleibt die Position des fehlenden Sensors
sichtbar und wird mit einem klaren Status statt mit einem scheinbar gueltigen
Wert dargestellt.

## Displaybeleuchtung

Das Display bleibt nicht dauerhaft mit voller Helligkeit aktiv.

Vorgesehenes Verhalten:

1. Nach einer zentral konfigurierten Zeit ohne Bedienung wird die Beleuchtung
   reduziert; die konkrete Grenze ist `TBD_HARDWARE`/`TBD_COMMISSIONING`.
2. Eine Beruehrung stellt zuerst die normale Helligkeit wieder her.
3. Die erste Beruehrung zum Aufwecken darf keine darunterliegende Aktion
   versehentlich ausloesen.
4. Warnung, Fehler, Programmende oder erforderliche Benutzeraktion stellen die
   normale Helligkeit automatisch wieder her.
5. Ein Sicherheitsfehler darf nicht durch eine abgedunkelte Anzeige verborgen
   bleiben.

Helligkeit ist eine plattformseitige Benutzereinstellung. Dimm- und spaetere
Ausschaltzeiten bleiben innerhalb zentraler Grenzen; Hintergrundereignisse
zaehlen nicht als Bedienung.

## Programmstart und Startbestaetigung

Vor jedem Programmstart wird im normalen Betrieb eine Zusammenfassung angezeigt.

Beispiel:

```text
Joghurt mild

Ziel:          42,0 °C
Dauer:         8:00 h
Vorheizen:     Ja
Regelung:      Produkt, sonst Schrank
Danach:        Kuehlen und halten

[START]       [Zurueck]
```

Die Zusammenfassung zeigt mindestens:

- Programmname
- Zieltemperatur
- Fermentationsdauer
- Vorheizen EIN/AUS
- gewaehlter Sensorbetrieb
- Status des Produktfuehlers
- Abschlussverhalten
- Kuehlziel, falls Kuehlung aktiviert ist
- wichtige programmspezifische Warnungen

### Standardverhalten

Die Startbestaetigung ist standardmaessig immer erforderlich.

### Spaetere Serviceeinstellung

Es soll spaeter eine geschuetzte Serviceeinstellung geben, mit der fuer
bestimmte gespeicherte Programme ein Direktstart ohne den zusaetzlichen
Bestaetigungsdialog erlaubt werden kann.

Rahmenbedingungen:

- nicht Bestandteil des einfachen normalen Einstellungsmenues
- werkseitig beziehungsweise standardmaessig AUS
- keine Umgehung von Sicherheitspruefungen
- Sensorstatus und Programmdaten werden auch beim Direktstart validiert
- Programme mit fehlenden oder ungueltigen Pflichtwerten starten niemals direkt
- Start aus einem Warn- oder Fehlerzustand bleibt unzulaessig

Die konkrete Einstellung und Berechtigung wird in
`SETTINGS_AND_STORAGE.md` festgelegt.

## Eingabe von Zahlenwerten

Fuer numerische Werte werden zwei Bedienarten kombiniert.

### Kleine Anpassung

Grosse Plus- und Minus-Schaltflaechen:

```text
Zieltemperatur

[-]     42,0 °C     [+]

[Direkt eingeben]
```

### Direkte Eingabe

Beim Antippen des Wertes oder von `Direkt eingeben` erscheint ein grosser
Ziffernblock.

Der Ziffernblock muss mindestens unterstuetzen:

- Ziffern 0 bis 9
- Dezimaltrennzeichen bei Temperaturwerten
- Rueckschritt
- Eingabe loeschen
- Abbrechen
- Uebernehmen

Verbindliche Validierungsregeln:

- ungueltige Eingaben koennen nicht uebernommen werden
- erlaubter Wertebereich wird sichtbar genannt
- das Dezimaltrennzeichen wird fuer die deutsche Oberflaeche als Komma
  dargestellt, intern aber eindeutig gespeichert
- Dauerwerte werden fuer normale Benutzer als Stunden und Minuten angezeigt
- Plus/Minus-Schrittweite richtet sich nach dem Feldtyp
- langes Gedrueckthalten darf spaeter eine schnellere Aenderung erlauben, ist
  aber keine notwendige Bedienfunktion

## Touch-Zielgroesse und Fehlbedienung

Wegen des resistiven Touchscreens gelten folgende Gestaltungsregeln:

- grosse Touchflaechen mit ausreichendem Abstand
- keine eng nebeneinanderliegenden kleinen Plus-, Minus- und Loeschsymbole
- gefaehrliche Aktionen nicht direkt neben haeufigen Komfortaktionen
- keine Aktion nur durch Farbe kennzeichnen; Text oder Symbol ergaenzt die Farbe
- deutliche Rueckmeldung nach jedem erkannten Tastendruck
- waehrend eines noch laufenden Speichervorgangs keine wiederholte Ausloesung
  derselben Aktion

## Akzeptierte Entscheidungen aus Phase 4A

- [x] Querformat 320 x 240 Pixel
- [x] zustandsabhaengiger Hauptbildschirm
- [x] Bedienung ueber grosse Schaltflaechen ohne notwendige Wischgesten
- [x] Produkt- und Schranklufttemperatur gleich gross anzeigen
- [x] aktiven Regelmodus in der Detailansicht darstellen
- [x] Display nach einstellbarer Zeit abdunkeln
- [x] erste Beruehrung nach Abdunkelung weckt nur die Anzeige
- [x] Startbestaetigung standardmaessig immer erforderlich
- [x] spaetere geschuetzte Serviceeinstellung fuer Direktstart vorsehen
- [x] Plus/Minus und Ziffernblock fuer numerische Eingaben kombinieren

## Noch offen fuer Phase 4B und spaeter

- Aufbau der Programmauswahl bei vielen Programmen
- Bearbeiten, Kopieren, Umbenennen und Loeschen von Programmen
- genaue Detailansicht waehrend eines Laufes
- STOP- und Abbruchdialoge
- Anzeige und Quittierung mehrerer Meldungen
- Bedienablauf fuer `WAITING_FOR_PRODUCT`
- Bedienablauf nach automatischem Wiederanlauf
- Menuestruktur fuer Einstellungen, Diagnose und Servicemodus
- Sprache, Symbole, Kontraste und konkrete Schriftgroessen
- Touchkalibrierung und Wiederherstellung bei fehlerhafter Kalibrierung
