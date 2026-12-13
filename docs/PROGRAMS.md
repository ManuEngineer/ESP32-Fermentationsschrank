# Programme und Prozessablauf

## Status

Dieses Dokument beschreibt den akzeptierten Grundaufbau der Programme. Die
konkreten Temperaturen, Zeiten und Grenzwerte der vier Standardprogramme werden
im naechsten Schritt festgelegt.

## Grundsaetze

- Das erste Release enthaelt vier vorbereitete Standardprogramme.
- Weitere Programme koennen dynamisch angelegt werden.
- Standardprogramme sind bearbeitbar und auf ihre Werkseinstellungen
  zuruecksetzbar.
- Das erste Release zeigt eine einfache Bedienoberflaeche mit einer
  Fermentationstemperatur.
- Das interne Modell wird bereits als Folge von Prozessphasen gedacht, damit
  spaetere Programme mit mehreren Temperaturstufen nicht verhindert werden.
- Ein gestartetes Programm verwendet einen unveraenderlichen Schnappschuss
  seiner Startparameter.

## Temperaturfuehrung und Sensorwahl

Es gibt zwei zulaessige Betriebsarten.

### Produktgefuehrter Betrieb

Wenn ein Produktfuehler angeschlossen und fuer den Lauf ausgewaehlt ist:

- Der Produktfuehler ist der primaere Prozesssensor.
- Der Luftfuehler unterstuetzt die Regelung und dient fuer schnelle Reaktionen,
  Plausibilitaetskontrolle sowie Temperaturgrenzen im Schrank.
- Die Zielqualifikation und der Start der Fermentationszeit richten sich nach
  dem Produktfuehler.
- Ein Ausfall des Produktfuehlers waehrend eines produktgefuehrten Laufs darf
  nicht unbemerkt auf Luftregelung umschalten. Die konkrete Fehlerreaktion wird
  in `SAFETY_AND_FAULTS.md` festgelegt.

### Luftgefuehrter Betrieb

Wenn kein Produktfuehler verwendet wird:

- Der Luftfuehler ist der primaere Prozesssensor.
- Die Zielqualifikation und der Start der Fermentationszeit richten sich nach
  der Lufttemperatur.
- Die Software zeigt deutlich an, dass die Produkttemperatur nicht direkt
  gemessen wird.
- Luftgefuehrter Betrieb ist ein normaler, unterstuetzter Betriebsmodus und kein
  Fehlerzustand.

### Auswahl beim Programmstart

Vor dem Start zeigt die Bedienoberflaeche den erkannten Sensorstatus und den
vorgesehenen Regelmodus an.

- Ist ein Produktfuehler vorhanden, wird produktgefuehrter Betrieb angeboten
  beziehungsweise vorausgewaehlt.
- Ist kein Produktfuehler vorhanden, wird luftgefuehrter Betrieb verwendet.
- Ein Wechsel des Regelmodus erfolgt nicht still oder unbemerkt.
- Der Benutzer bestaetigt den Regelmodus zusammen mit den Startparametern.

## Abnehmbarer Produktfuehler

Der Produktfuehler soll abnehmbar ausgefuehrt werden, damit der Schrank je nach
Anwendung mit oder ohne Produktmessung betrieben werden kann.

Der konkrete Steckverbinder ist noch offen. Ein normaler 3,5-mm-Klinkenstecker
wird nicht als Standard festgelegt, weil beim Ein- und Ausstecken Kontakte
kurzzeitig ueberbrueckt werden koennen. Zu pruefen sind insbesondere:

- verriegelbarer dreipoliger Steckverbinder
- Schutz gegen Feuchtigkeit und Kondensat
- eindeutige Polung
- Reinigbarkeit
- sichere elektrische Trennung beim Ein- und Ausstecken

Moegliche Kandidaten sind ein dreipoliger M8-Steckverbinder, ein GX12-3 oder
ein anderer verpolungssicherer dreipoliger Steckverbinder. Die endgueltige
Auswahl ist eine Hardwareentscheidung.

Ein Produktfuehler darf nur direkt mit Lebensmitteln in Kontakt kommen, wenn
Sonde, Kabeluebergang und Reinigungsverfahren fuer diesen Einsatz geeignet
sind. Andernfalls wird er nur in einer geeigneten geschlossenen Referenz oder
ueber eine andere definierte thermische Kopplung verwendet.

## Vorheizen

Vorheizen ist pro Programmlauf ein- oder ausschaltbar.

### Lauf ohne Vorheizen

```text
Programm auswaehlen
  -> Startparameter und Sensorbetrieb bestaetigen
  -> Zieltemperatur erreichen
  -> Zieltemperatur qualifizieren
  -> Fermentationszeit
  -> Abschlussphase
```

Das Produkt befindet sich bereits beim ersten Start im Schrank.

### Lauf mit Vorheizen

```text
Programm auswaehlen
  -> Vorheizen aktivieren
  -> erster Start
  -> Schrank anhand des Luftfuehlers vorheizen oder vorkuehlen
  -> Zieltemperatur des leeren Schranks qualifizieren
  -> Temperatur halten
  -> Anzeige und Signal: Produkt einsetzen
  -> Benutzer setzt Produkt ein
  -> zweiter Start / Weiter
  -> Zieltemperatur fuer den gewaehlten Regelmodus qualifizieren
  -> Fermentationszeit
  -> Abschlussphase
```

Der zweite Tastendruck ist eine bewusste Bestaetigung, dass das Produkt
eingesetzt wurde. Ohne diese Bestaetigung beginnt die Fermentationszeit nicht.

Nach dem Einsetzen kann die Temperatur durch geoeffnete Tuer und Produktmasse
abweichen. Deshalb wird die Zieltemperatur nach dem zweiten Start erneut
qualifiziert.

### Maximale Wartezeit auf das Produkt

Ein Programm mit aktiviertem Vorheizen besitzt
`maximumProductWaitMinutes` (`defaults.max_product_wait_min`). Das Feld begrenzt
die Phase `WAITING_FOR_PRODUCT` auf 1 bis 1.440 Minuten.

- Im Schema ist das Feld vorhanden, sein Wert bleibt fuer eine Katalogvorlage
  optional und darf dort `TBD_COMMISSIONING` repraesentieren.
- Fuer ein ausfuehrbares Programm mit aktiviertem Vorheizen ist ein Wert
  verpflichtend.
- Bei deaktiviertem Vorheizen ist ein Wert unzulaessig, weil
  `WAITING_FOR_PRODUCT` nicht durchlaufen wird.
- Es gibt keinen stillen Laufzeit- oder Migrationsstandard.
- Die Migration von Schema 4 auf Schema 5 uebernimmt das Feld ohne Wert.
  Vorheizprogramme bleiben dadurch als Katalogvorlage gueltig, sind aber bis zur
  bewussten Konfiguration nicht ausfuehrbar.

Die entwicklerseitig festgelegten Wertebereiche des Programmmodells werden
ausschliesslich in
`lib/fermentation_app/src/program_limits.hpp` mit sprechendem Namen und Einheit
definiert. Dazu gehoeren auch die bisher direkt in der Validierung definierten
Temperatur-, Dauer-, Zielband-, Sensorersatz- und Kuehlzielbereiche. Reale
Sicherheitsgrenzen, Hardwarewerte, Inbetriebnahmewerte, Regelparameter und
Benutzerwerte gehoeren nicht in diese Datei.

## Zieltemperatur erreichen

`Zieltemperatur erreichen` kann je nach Ausgangslage bedeuten:

- heizen
- kuehlen
- Temperatur bereits im Zielbereich halten

Die Regelung entscheidet aus Messwerten und Zielwert, welche Richtung benoetigt
wird. Heizen und Kuehlen bleiben elektrisch und logisch gegenseitig verriegelt.

## Zielqualifikation

Die bisher verwendete Bezeichnung `Stabilisierung` wird genauer als
**Zielqualifikation** bezeichnet.

Die Zielqualifikation ist **nicht** Teil der Fermentationszeit. Sie ist eine
kurze Pruefphase unmittelbar davor und verhindert, dass der Timer bereits bei
einem einmaligen kurzen Durchqueren des Zielbereichs startet.

Ein Ziel gilt als qualifiziert, wenn:

- der fuer den Lauf massgebende Sensor im Zielband liegt
- dieser Zustand fuer eine festgelegte Qualifikationsdauer ausreichend stabil
  war
- kein relevanter Sensor- oder Sicherheitsfehler vorliegt

Kurze einzelne Abweichungen sollen die Qualifikation nicht zwingend komplett
zuruecksetzen. Dafuer werden spaeter eine kleine Ausreisser- oder Gnadenzeit
und Plausibilitaetsregeln definiert. Laengere oder deutliche Abweichungen
unterbrechen oder starten die Qualifikation neu.

`bandCelsius` beschreibt dabei die einseitige Toleranz beziehungsweise
Halbbreite um das Ziel: Das inklusive Zielband ist
`targetCelsius - bandCelsius` bis `targetCelsius + bandCelsius`.
Qualifikationsdauer und Gnadenzeit werden pro Programm oder als validierte
Standardwerte festgelegt; die Bandgrenzen selbst stammen aus der zentralen
Programmvalidierung und werden nicht parallel in diesem Vertrag definiert.

Der fachliche Zustandsautomat wertet keine Rohsensoren aus. Er erhaelt bereits
qualitaetsgepruefte Prozesssignale. Filterung, Ausreisser- und Gnadenzeit sowie
die Bewertung der Sensorqualitaet werden getrennt von der Zustandsmaschine
implementiert.

## Start der Fermentationszeit

Die Fermentationszeit startet erst, nachdem die Zielqualifikation erfolgreich
abgeschlossen wurde.

Nicht zur Fermentationszeit zaehlen:

- Vorheizen oder Vorkuehlen des leeren Schranks
- Warten auf das Einsetzen des Produkts
- erneutes Erreichen der Zieltemperatur nach dem Einsetzen
- Zielqualifikation

## Temperaturabweichungen waehrend der Fermentation

Die Regelung soll die Temperatur im vorgesehenen Arbeitsbereich halten.
Trotzdem koennen kurze Abweichungen durch Regeltraegheit, Tueröffnung oder
Messrauschen auftreten.

Standardverhalten im ersten Release:

- Die Fermentationszeit laeuft bei kurzen oder moderaten Abweichungen weiter.
- Abweichungen werden protokolliert.
- Eine deutliche oder laenger andauernde Abweichung erzeugt eine Warnung.
- Harte Sicherheitsgrenzen fuehren unabhaengig vom Programm zur sicheren
  Abschaltung oder zum Fehlerzustand.

Das Datenmodell darf pro Programm spaeter unterschiedliche Reaktionen erlauben,
beispielsweise:

- Timer weiterlaufen lassen
- Timer nach einer Gnadenzeit pausieren
- Benutzerentscheidung verlangen
- Programm wegen Prozessabweichung beenden

Fuer die vier ersten Standardprogramme wird im naechsten Schritt festgelegt,
ob sie vom Standardverhalten abweichen.

## Maximale Zeit zum Erreichen der Zieltemperatur

Jedes Programm besitzt eine maximale erwartete Zeit fuer das Erreichen und
Qualifizieren der Zieltemperatur.

Wird diese Zeit ueberschritten:

- das Programm erzeugt eine sichtbare Warnung (akustisch nur in einem spaeteren Release; R1: Summer entfaellt, Ownerentscheid 2026-11-20 D7)
- die Regelung versucht standardmaessig weiter, sofern kein Sicherheitsfehler
  vorliegt
- der Benutzer kann den Lauf fortsetzen beobachten oder abbrechen
- das Ereignis wird mit Zeit und Temperaturen protokolliert

Das Ueberschreiten ist damit zunaechst eine Prozesswarnung und nicht automatisch
ein harter Fehler. Harte Grenzen, Sensorfehler oder unplausibles Verhalten
werden separat behandelt.

## Akustische Signale

> **R1-Scopeentscheid (Owner 2026-11-20, D7): Der Summer entfaellt aus Release 1.**
> Es gibt keine akustische Ausgabe, keinen Summer-Treiber und keine
> Signalmuster; die unten stehenden Anforderungen sind historischer
> Spezifikationsstand und gelten erst wieder, wenn ein Summer als neuer Scope
> ausdruecklich beauftragt wird. In R1 werden alle genannten Ereignisse
> ausschliesslich sichtbar (Banner/Meldungsliste) gemeldet.

Fuer wichtige lokale Meldungen wird ein Pieper beziehungsweise Summer als
zusaetzliche Hardware vorgesehen.

Mindestens zu signalisierende Ereignisse:

- Vorheizen beendet; Produkt einsetzen
- maximale Zielerreichungszeit ueberschritten
- Benutzerentscheidung erforderlich
- Programm beendet
- Fehler oder Sicherheitsabschaltung

Akustische Signale ersetzen nie die Anzeige. Sie muessen quittierbar sein und
duerfen bei einer laenger anstehenden Meldung nicht ununterbrochen laufen.

Bevorzugte Hardware fuer die erste Ausbaustufe ist ein aktiver 5-V- oder
12-V-Summer, der ueber einen noch zu bestaetigenden freien MOSFET-Kanal oder
eine geeignete Treiberstufe geschaltet wird. Spannung, Stromaufnahme,
Lautstaerke und Kanalzuordnung sind noch offen.

## Abschlussphase

Das Verhalten nach der Fermentation wird pro Programm festgelegt. Zulaessige
Varianten sind:

1. ohne aktive Kuehlung beenden
2. bis zur Kuehlzieltemperatur kuehlen und beenden
3. bis zur Kuehlzieltemperatur kuehlen und fuer eine festgelegte Dauer halten
4. bis zur Kuehlzieltemperatur kuehlen und bis zur manuellen Beendigung halten

Der Status muss klar zwischen diesen Phasen unterscheiden:

- Fermentation abgeschlossen
- aktives Herunterkuehlen
- Kuehlhalten
- vollstaendig beendet

## Phasenmodell

Ein Programm wird konzeptionell als geordnete Folge von Phasen betrachtet.
Die erste Oberflaeche bildet diese Phasen mit einfachen Feldern ab.

```text
Programm
├── optionale Vorheizphase
├── Zieltemperatur erreichen
├── Zielqualifikation
├── Fermentationsphase
├── optionale Kuehlphase
└── optionale Haltephase
```

Spaetere Releases koennen mehrere temperaturgefuehrte Fermentationsphasen
ermoeglichen, beispielsweise:

```text
6 Stunden bei Temperatur A
  -> 2 Stunden bei Temperatur B
  -> auf Temperatur C herunterkuehlen
```

Das erste Release implementiert jedoch nur eine Fermentationstemperatur pro
Programm.

## Standardprogramme und Werkseinstellungen

Die vier Standardprogramme sind:

1. Joghurt mild
2. Joghurt stichfest
3. Milchkefir
4. Wasserkefir

Sie duerfen bearbeitet werden. Fuer jedes Standardprogramm bleibt eine
unveraenderliche Werkseinstellung verfuegbar, auf die der Benutzer es
zuruecksetzen kann.

Benutzerprogramme koennen angelegt, kopiert, umbenannt und geloescht werden.
Die genaue Bedienung und maximale Anzahl werden spaeter festgelegt.

## Bereits akzeptierte Entscheidungen

- [x] Produktfuehler vorhanden: Produktfuehler primaer, Luftfuehler fuer
      Unterstuetzung und Sicherheit
- [x] Produktfuehler nicht vorhanden: Luftfuehler primaer
- [x] Regelmodus wird vor dem Start sichtbar bestaetigt
- [x] abnehmbarer Produktfuehler vorgesehen; Steckverbinder noch offen
- [x] Zielqualifikation ist getrennt von der Fermentationszeit
- [x] kurze Ausreisser duerfen innerhalb definierter Grenzen ignoriert werden
- [x] Fermentationszeit startet erst nach Zielqualifikation
- [x] Timer laeuft bei normalen Abweichungen standardmaessig weiter
- [x] abweichende Reaktion kann spaeter pro Programm konfigurierbar sein
- [x] maximale Zielerreichungszeit pro Programm
- [x] Zeitueberschreitung erzeugt Warnung und versucht standardmaessig weiter
- [x] lokaler akustischer Signalgeber vorgesehen (R1: entfaellt, Ownerentscheid 2026-11-20 D7)
- [x] Vorheizen pro Lauf ein- oder ausschaltbar
- [x] nach Vorheizen zweiter Start zur Bestaetigung des eingesetzten Produkts
- [x] Standardprogramme bearbeitbar und auf Werkseinstellung ruecksetzbar
- [x] internes Phasenmodell, erste Oberflaeche bleibt einfach

## Offene Entscheidungen fuer Phase 2B

- Zieltemperatur und Standarddauer jedes Standardprogramms
- Standardregelmodus jedes Programms
- Standardwert fuer Vorheizen je Programm
- Zielband fuer Zielqualifikation und Regelung
- Qualifikationsdauer und erlaubte kurze Ausreisser
- maximale Zeit zum Erreichen der Zieltemperatur je Programm
- Warnschwellen bei Temperaturabweichungen waehrend der Fermentation
- Kuehlziel und Abschlussverhalten je Programm
- Standardlautstaerke beziehungsweise Signalmuster des Summers (R1: entfaellt)
- endgueltiger Steckverbinder fuer den abnehmbaren Produktfuehler

## Rezeptreferenzen und Feldinventar der Standardprogramme

Status: **Anforderungsgrundlage, keine Freigabe.** Die Referenzwerte sind fachliche
Vorschlaege fuer Programmdokumente. Sie stammen aus einer ChatGPT-Recherche
beziehungsweise daraus abgeleiteten Vorschlaegen, uebermittelt im Owner-Auftrag vom
2026-12-07; sie sind keine eigenstaendige Recherche des Owners, keine freigegebenen
Factory-Defaults, keine freigegebenen Geraete-, Schutz- oder
Lebensmittelsicherheitsparameter. R1 behaelt die vier
vorhandenen Standardprogramme; weitere Anwendungen sind ausschliesslich
Anforderungsreferenzen, es entsteht kein neuer Standardprogramm-Eintrag. Rezepte
sind Programmdaten; Maschinenparameter (PI, Aktorzeiten, Watchdog, Thermalschutz)
werden nicht pro Rezept dupliziert und nicht aus dieser Matrix abgeleitet. Die
Liste „Offene Entscheidungen fuer Phase 2B“ bleibt offen; diese Matrix schliesst
sie nicht.

### Rezeptmatrix

Die Quellen Q1–Q12 mit direkten Links und Pruefstatus stehen im Abschnitt
„Quellenpruefung“; es gibt keine zweite Quellenliste. Die Maschinenanforderungen an die
Genauigkeit stehen als Vorschlag in `SENSOR_TUNING_COMMISSIONING.md`
(„Maschinenanforderungen an die Genauigkeit“); sie werden nicht pro Rezept dupliziert.

| Anwendung | Quellenlage | Referenzvorschlag / Konsequenz | Zuordnung |
|---|---|---|---|
| Joghurt mild | Q1: Hersteller nennt 42–44 °C und mindestens 5 h; kulturgebundene Empfehlung, kein generischer Sicherheitsnachweis | 43 °C, 300 min als kulturabhaengiger Referenzvorschlag, aus der Herstellerspanne abgeleitet | R1 |
| Joghurt stichfest | Q2: gleicher Temperatur- und Zeitbereich; „Original“ ist nicht gleichbedeutend mit garantiert stichfest. Ergaenzend (UAF, eigener Abruf): Inkubation 4–7 h bei 110 °F ±5 °F (rund 43 °C); laengere Inkubation nach dem Festwerden erhoeht die Saeure und kann Molkenabscheidung verursachen; Milchfeststoffgehalt und Vorbehandlung (Erhitzen, Gelatine) beeinflussen die Festigkeit | 43 °C, 300 min als Referenz; 5 h sind Referenz, kein Endpunktnachweis; die zuvor erwogenen 6 h sind nicht als notwendige Bedingung fuer Stichfestigkeit belegt. Konsistenz haengt auch von Milch, Kultur und Vorbehandlung ab | R1 |
| Milchkefir | Q3: traditioneller Milchkefir bei 20–25 °C fuer 18–24 h; im selben Review weitere Angaben: Kefir aus Kulturmilch bei 19–28 °C fuer 24 h, Kornreaktivierung bei 20–25 °C fuer 24–48 h, Fermentation oberhalb 37 °C veraendert die Kornmorphologie. Keine Aussage ueber garantierte Alkoholfreiheit. Q4 belegt eine breitere Zeitspanne nicht (Abstract ohne diese Angabe) | 22 °C, 1440 min als aus der Quellenspanne abgeleiteter Referenzvorschlag, nicht von der Quelle festgelegter Default | R1 |
| Wasserkefir | keine Quelle; kulturabhaengig, Alkoholbildung moeglich | keine pauschale Zeit-/Temperaturvorgabe, keine Ableitung eines Herstellungsprofils; fachlich validierte Lebensmittelgrundlage erforderlich, keine Zusicherung eines alkoholfreien Ergebnisses | bestehender R1-Katalogeintrag, Werte offen |
| Sauerteig | Q5: 70–78 °F (21,1–25,6 °C) fuer die Starterentwicklung, nicht fuer jede Teigfuehrung | Arbeitsbereich im Modell (4–72 °C) abgedeckt; Dauer abhaengig von Starter, Rezept und Reifestadium | Referenzanwendung |
| Sauerkraut/Gemuese | Q6 (Ersatzquelle UAF, Method 2, eigener Abruf): 70–75 °F (21,1–23,9 °C), etwa 3–4 Wochen, bei niedrigerer Temperatur laengere Dauer; auf Sauerkraut begrenzt, nicht auf alle Gemuese uebertragbar | Die heutige Modellgrenze von 20 160 min (14 Tage) reicht fuer diese Anwendung nicht aus | Referenzanwendung |
| Reis-Koji | Q7/Q8: nur Abstracts gelesen; Temperaturfuehrung, Feuchte, Belueftung und Eigenerwaermung sind dort nicht ausdruecklich belegt und bleiben offen. Ergaenzend (Aspergillus oryzae in Festphasen- und Submersfermentation): Sauerstoffbedarf, Feuchte- und Temperaturgradienten, metabolische Waerme und Waermeabfuhr; Untersuchung an Weizen, kein validiertes Reis-Koji-Rezept | Der Temperaturbereich allein genuegt nicht zur Eignungsbehauptung; keine neue Automatik | Referenzanwendung |
| Tempeh | Q9 (Abschnitt 4): „endogenous heat production begins through the developing mycelium, which requires temperature control of the process“ (nach etwa 12–15 h); typisch 30–35 °C bei 85–90 % relativer Luftfeuchte, 24–48 h unter aeroben Bedingungen. Belueftung als Prozessgroesse und Substrateinfluss sind im gelesenen Text nicht beschrieben und bleiben offen | Thermische Produktlast (Eigenerwaermung) bei der Anforderungsbewertung beruecksichtigen; keine neue Automatik | Referenzanwendung |
| Reis-Koji-Amazake (ohne Sake-Trester) | Q10 (Abstract): Saccharifizierungstemperatur empirisch 45–60 °C; Glucosegehalt am hoechsten bei 50 °C, acht der zwoelf untersuchten Oligosaccharide bei 50–60 °C, Sophorose bei 70 °C. Versuchsabhaengig, kein pauschales Optimum fuer alle Qualitaetsmerkmale | die genannten Temperaturen liegen im Modellbereich. Die Anwendung bleibt ohne Prozessqualifikation ausserhalb R1 | ausserhalb R1 |
| Schwarzer Knoblauch | Q11: thermische Reifung (Maillard-Reaktion) statt klassischer mikrobieller Fermentation; Waerme-, Feuchte- und Langzeitanforderungen; Botulismusrisiko sowie Anforderungen an Ueberwachung und Lagerfaehigkeit | Hochtemperatur-/Langzeitanforderung, Feuchte, Material- und Dauerbetriebseignung, Lebensmittelsicherheit und Unterbrechungsbewertung separat qualifizieren; nur Future-Anforderung, kein Prozessprofil, kein Betriebsversuch und keine Betriebsanleitung fuer den aktuellen Aufbau | ausserhalb R1 |

### Quellenpruefung

Zwei Pruefwege sind getrennt gekennzeichnet:

- **Eigener Abruf:** von mir am 2026-12-07 durchgefuehrt. Fruehere HTTP-Fehler bleiben als
  historischer Befund stehen.
- **Uebermittelter Pruefweg:** vom Owner uebermittelte Fundstellen, am 2026-12-07
  unabhaengig im ChatGPT-Webzugriff geoeffnet. Dass die Seite dort abrufbar war,
  garantiert nicht, dass derselbe Server meinen Zugriff zulaesst; diese Belege habe ich
  nicht selbst nachgeprueft, sofern sie nicht als „eigener Abruf“ gekennzeichnet sind.
  Eine Fundstelle gilt nicht allein wegen eines Suchsnippets oder einer generierten
  Zusammenfassung als verifiziert.

Unterschieden werden Herstellerangabe (Q1, Q2, Q12), Anbieterrezept (Q5),
Extension-Publikation (Q2 ergaenzend, Q6), wissenschaftliche Beobachtung (Q3, Q4, Q7–Q10)
und Bericht einer Gesundheitsbehoerde (Q11). Ein Referenzvorschlag der Matrix ist ein
vorgeschlagener Default, keine technische Qualifikation. Quellen sind keine pauschale
Freigabe und nicht ohne Weiteres auf diesen Aufbau uebertragbar.

| Nr. | Quelle (Link) | Eigener Abruf 2026-12-07 | Uebermittelter Pruefweg: Fundstelle, Beleg, Einschraenkung | Pruefstatus |
|---|---|---|---|---|
| Q1 | [Yogourmet Mild](https://yogourmet.com/en/usa/product-details/mild-yogurt-starter/) | HTTP 403 | Product Details und Zubereitung: 42–44 °C, mindestens 5 h; kulturgebundene Empfehlung | uebermittelt belegt, von mir nicht verifiziert |
| Q2 | [Yogourmet Original](https://yogourmet.com/de/germany/product-details/original-joghurt-starter/) | HTTP 403 | Produktdetails und Zubereitung: gleicher Temperatur- und Zeitbereich; „Original“ nicht gleichbedeutend mit garantiert stichfest | uebermittelt belegt, von mir nicht verifiziert |
| Q2 ergaenzend | [UAF, Making Yogurt at Home](https://www.uaf.edu/ces/publications/database/food/making-yogurt.php) | HTTP 200, Text gelesen: „incubate for 4-7 hours at 110°F“, laengere Inkubation nach dem Festwerden erzeugt mehr Saeure und Molkenabscheidung, Milchfeststoffe machen den Set fester | Abschnitte Incubate, Refrigerate, Troubleshooting: Milchvorbehandlung beeinflusst die Festigkeit; ausreichende Saeuerung und Kuehlung sind relevant; 5 h sind Referenz, kein Endpunktnachweis | geprueft (eigener Abruf) |
| Q3 | [Kefir-Review (Open Access)](https://link.springer.com/article/10.1186/s43014-025-00351-y), DOI 10.1186/s43014-025-00351-y, Food Production, Processing and Nutrition 2026, 8:6 | Artikelseite leitete auf eine Anmeldeseite weiter; der ueber die Crossref-Metadaten ausgewiesene Open-Access-PDF-Link war abrufbar, Text per Skript extrahiert und woertlich gelesen | Abschnitt Applied and industrial perspectives, Kefir production: 20–25 °C, 18–24 h | geprueft (eigener Abruf des Volltexts) |
| Q4 | [Milk kefir microbiota](https://www.journalofdairyscience.org/article/S0022-0302%2822%2900120-5/fulltext), DOI per Titelabgleich ermittelt: 10.3168/jds.2021-21382 | Seite HTTP 403; Abstract ueber Europe PMC gelesen, ohne Dauer- oder Temperaturangabe | – | kein Nachweis einer breiteren Zeitspanne |
| Q5 | [King Arthur, Sourdough Starter Recipe](https://www.kingarthurbaking.com/recipes/sourdough-starter-recipe) | Seite abrufbar; die Angabe steht im nicht woertlich gelesenen hinteren Seitenteil, nur maschinelle Zusammenfassung | Abschnitt Tips: 70–78 °F (21,1–25,6 °C); gilt fuer die Starterentwicklung, nicht fuer jede Teigfuehrung | uebermittelt belegt, von mir nicht woertlich verifiziert |
| Q6 | [Penn State Extension, Sauerkraut and Pickles](https://extension.psu.edu/lets-preserve-fermentation-sauerkraut-and-pickles) | Seite abrufbar, Angaben nur ueber maschinelle Zusammenfassung | Volltext im ChatGPT-Webzugriff ebenfalls nicht erreichbar | nicht als Beleg verwendet |
| Q6 Ersatz | [UAF, Sauerkraut](https://www.uaf.edu/ces/publications/database/food/sauerkraut.php) | HTTP 200, Text gelesen (Method 2): 70–75 °F, etwa drei bis vier Wochen; bei niedrigerer Temperatur laengere Dauer | Method 2: 70–75 °F (21,1–23,9 °C), 3–4 Wochen; auf Sauerkraut begrenzt, nicht auf alle Gemuese uebertragbar | geprueft (eigener Abruf) |
| Q7/Q8 | [Koji und Miso, Mikrobiologie](https://doi.org/10.1111/1750-3841.15773) und [Koji und Miso, Lebensmittelsicherheit](https://doi.org/10.1111/jfs.13048) | Seiten HTTP 403; Abstracts ueber Europe PMC gelesen, Temperaturfuehrung, Feuchte, Belueftung und Eigenerwaermung dort nicht ausdruecklich genannt | – | Abstract geprueft, Detailaussagen nicht belegt, offen |
| Q7/Q8 ergaenzend | [Aspergillus oryzae in solid-state and submerged fermentations](https://academic.oup.com/femsyr/article/2/2/245/536983), DOI 10.1111/j.1567-1364.2002.tb00089.x | HTTP 403 | Abschnitte 1–2: Sauerstoffbedarf, Feuchte- und Temperaturgradienten, metabolische Waerme und Waermeabfuhr; Untersuchung auf Weizen, kein validiertes Reis-Koji-Rezept | uebermittelt belegt, von mir nicht verifiziert |
| Q9 | [Tempeh and Fermentation](https://doi.org/10.3390/app15168888), Applied Sciences 2025, 15(16), 8888, Open Access | Abschnitt 4 woertlich gelesen, Abschnitt 8 nur Zusammenfassung | im ChatGPT-Webzugriff gelang der Volltextabruf nicht | vom Builder berichteter Volltextnachweis, nicht unabhaengig bestaetigt; Belueftung und Substrateinfluss nicht belegt |
| Q10 | [Oguro et al. 2019, PubMed](https://pubmed.ncbi.nlm.nih.gov/30414826/), DOI per Titelabgleich ermittelt: 10.1016/j.jbiosc.2018.10.007 | Seite ScienceDirect HTTP 403; Abstract ueber Europe PMC gelesen | Abstract: versuchsabhaengige Glucose- und Oligosaccharidbildung; kein pauschales Optimum fuer alle Qualitaetsmerkmale | geprueft (Abstract, eigener Abruf ueber Europe PMC) |
| Q11 | [NCCEH, Black garlic](https://ncceh.ca/resources/evidence-reviews/black-garlic-food-safety-considerations-during-production-and-storage) | HTTP 403, kein Treffer ueber Europe PMC | Results: Herstellungsart; Food safety risks; Summary: thermische Reifung, Maillard-Reaktion, Waerme-/Feuchte-/Langzeitanforderungen, Botulismusrisiko, Ueberwachung und Lagerfaehigkeit | uebermittelt belegt, von mir nicht verifiziert |
| Q12 | [Analog Devices, DS18B20](https://www.analog.com/en/products/ds18b20.html) | Produktseite Zeitueberschreitung; archiviertes Datenblatt `references/datasheets/ds18b20.pdf` (Maxim Integrated, 19-7487, Rev 6, 7/19) gelesen | Overview/Features und Documentation: ±0,5 °C bei −10 bis +85 °C, 9–12 Bit, Datenblatt Rev. 6 verlinkt; Gleichheit der Dateibytes mit dem archivierten Datenblatt wird nicht behauptet | geprueft gegen archiviertes Datenblatt (Fundstellen in `SENSOR_TUNING_COMMISSIONING.md`) |

### Feldinventar der vier Standardprogramme

Grundlage ist `ProgramDefinition` in `program_model.hpp` und der Standardkatalog in
`standard_program_catalog.cpp`. Felder ohne Modellbezug sind als solche ausgewiesen
und nicht ergaenzt; fuer nicht belegte Pflichtfelder gibt es keine Defaults. Zwischen
tatsaechlich leeren und fuer die jeweilige Konfiguration nicht anwendbaren Feldern
unterscheiden die bestehenden `programUses*`-Praedikate in `program_model.cpp`.

| Feld | Modellfeld | Stand der vier Programme | Herkunft | Status | offene Begruendung |
|---|---|---|---|---|---|
| Solltemperatur | `fermentationStages[0].targetTemperatureCelsius` | leer | Standardkatalog | offen (`TBD_COMMISSIONING`) | Referenzvorschlaege nur fuer Joghurt und Milchkefir (Matrix), Wasserkefir offen; Freigabe durch den Owner |
| Dauer | `fermentationStages[0].durationMinutes` | leer | Standardkatalog | offen | wie Solltemperatur |
| Regelmodus | `sensorPreference` | Joghurt: `ProductIfAvailableElseAir`; Milch- und Wasserkefir: `AirProductOptional` | Standardkatalog | gesetzt, Begruendung offen | „Standardregelmodus jedes Programms“ (Phase 2B) |
| Vorheizen | `preheat` | Joghurt: ein; Kefir: aus | Standardkatalog | gesetzt, Begruendung offen | „Standardwert fuer Vorheizen je Programm“ (Phase 2B) |
| Qualifikation | `targetQualification.bandCelsius`, `.durationMinutes` | leer | Standardkatalog | offen | Zielband, Qualifikationsdauer (Phase 2B); Modellband 0,1–2 °C |
| Zielerreichungszeit | `maximumTargetReachMinutes` | leer | Standardkatalog | offen | „maximale Zeit zum Erreichen der Zieltemperatur je Programm“ (Phase 2B) |
| Produktwartezeit | `maximumProductWaitMinutes` | leer | Standardkatalog | Joghurt: anwendbar (`programUsesProductWait`, Vorheizen), offen; Kefir: nicht anwendbar | Pflicht fuer die Ausfuehrbarkeit (`Runnable`) nur bei Vorheizen; bei Kefir ist ein Wert unzulaessig |
| Warnungen | kein Modellfeld | nicht modelliert | – | offen | „Warnschwellen bei Temperaturabweichungen“ (Phase 2B); nicht ergaenzt |
| Abschluss/Kuehlung | `completion.mode`, `.coolingTargetCelsius`, `.holdDurationMinutes` | Modus: Joghurt und Milchkefir `CoolAndHoldUntilManualStop`, Wasserkefir `FinishWithoutCooling`; Kuehlziel und Haltedauer leer | Standardkatalog | Modus gesetzt. Kuehlziel: Joghurt und Milchkefir anwendbar (`programUsesCoolingTarget`), offen; Wasserkefir nicht anwendbar. Haltedauer: bei allen vier nicht anwendbar (`programUsesHoldDuration` nur bei `CoolAndHoldForDuration`), kein Default | „Kuehlziel und Abschlussverhalten je Programm“ (Phase 2B); ein Wert fuer nicht anwendbare Felder ist unzulaessig |
| Fallback | `productSensorFailure.policy`, `.returnStrategy`, `.fallbackDelaySeconds` | `FallbackToAirAfterTimeout`, `AutomaticValidatedReturnToProduct`; Verzoegerung leer | Standardkatalog | Richtlinie gesetzt; Verzoegerung bei allen vier anwendbar (`programUsesFallbackDelay`), offen | Pflicht fuer die Ausfuehrbarkeit; Stabilitaetszeit `TBD_COMMISSIONING` |

Katalogvorlagen mit leeren Zahlenwerten sind als `CatalogTemplate` gueltig, aber nicht
ausfuehrbar (siehe Programmmodell).

### Abgrenzungen

- Rezeptwerte sind kultur- und herstellerabhaengig und gelten nicht pauschal fuer
  jede Kultur, Milch, jeden Starter oder jedes Substrat.
- Die softwareseitige Zielqualifikation und der Beginn der Fermentationszeit sind
  nicht mit dem biologischen Prozessbeginn gleichzusetzen; die Fermentationszeit
  beginnt erst nach vollstaendig erfolgreicher Zielqualifikation (akzeptierte
  Entscheidung).
- Ein Timer ist kein Nachweis der Lebensmittelsicherheit. Kuehlung und
  Lagerfaehigkeit haengen vom Produkt und von der nachgewiesenen Leistungsfaehigkeit
  des Geraets ab; physische Qualifikation und sicherheitsrelevante Festlegungen
  gehoeren einer qualifizierten erwachsenen Fachperson.

### Modellgrenzen und offene Produktentscheide

Die aktuellen Modellgrenzen (`program_limits.hpp`) sind: Fermentationstemperatur
4–72 °C (Ownerentscheid 2026-12-13, vorher 45 °C), Dauer 1–20 160 min (14 Tage), genau eine Fermentationsphase,
Qualifikationsband 0,1–2 °C, Kuehlziel 4–25 °C. Modellvaliditaet ist weder eine
Hardware- noch eine Lebensmittelqualifikation. Fuer R1 gelten 72 °C und eine Phase. Offene Produktentscheide (nicht entschieden, nicht implementiert):

- Erweiterung der maximalen Programmdauer, erwogen bis 90 Tage; dabei waeren
  insbesondere Recovery und Dauerbetrieb zu beurteilen.
- Werte des Wasserkefir-Eintrags.
- Umgang mit Referenzanwendungen ausserhalb des R1-Modells (Sauerkraut ueber 14
  Tage; Prozessqualifikation fuer Amazake und Schwarzen Knoblauch).

Der Trial-Regler fordert fuer den Joghurtentwurf bei 43 °C Soll, 35 °C
Produkt und 43 °C Luft Waerme an (siehe `TEMPERATURE_CONTROL.md`).
Qualifikationsband und -dauer fehlen weiterhin in der lokalen Eingabe.
#243 ist dafuer zwingende R1-Folgearbeit. `program new` hilft vorlaeufig
nur an der Trial-Konsole.

## Implementiertes Release-1-Programmmodell

Das Programmmodell liegt in `lib/fermentation_app` und verwendet die aktuelle
Schemaversion 6 (`kCurrentProgramSchemaVersion`). Die einzelne Fermentationstemperatur der ersten
Bedienoberflaeche wird intern bereits als Liste von Fermentationsphasen
abgebildet. Die Release-1-Validierung akzeptiert genau eine Phase; dadurch ist
eine spaetere Erweiterung moeglich, ohne mehrere Stufen vorzeitig freizugeben.

Die Validierung unterscheidet bewusst zwei Zwecke:

- `CatalogTemplate` prueft Schema, Pflichtfelder, unbekannte Felder und die
  strukturell festgelegten Standardablaeufe. Noch offene Zahlenwerte duerfen
  dabei fehlen und bleiben sichtbar `TBD_COMMISSIONING`.
- `Runnable` verlangt zusaetzlich alle fuer einen Start benoetigten Zahlenwerte
  und prueft die dokumentierten Grenzen. Eine Katalogvorlage mit offenen
  Inbetriebnahmewerten kann dadurch nicht unbemerkt gestartet werden.

Der Factory-Katalog stellt vier unveraenderliche Eintraege bereit. Eine aktive
Auswahl und Benutzerprogramme sind davon getrennte Kopien; Aenderungen daran
veraendern weder den Factory-Eintrag noch andere bereits erstellte Kopien.

Die Schemaversionen 4 und 5 koennen deterministisch auf die aktuelle Version 6
migriert werden (Schritte 4 auf 5 und 5 auf 6; aeltere Versionen werden abgelehnt).
Beim Schritt 4 auf 5 bleibt das neue Feld `maximumProductWaitMinutes` leer, weil die
Migration keinen Inbetriebnahmewert erfinden darf. Beim Schritt 5 auf 6 entsteht die
Rueckkehrstrategie des Produktfuehlers (fuer `AirOnly` fest auf der Luft, sonst
`AutomaticValidatedReturnToProduct`). Migrierte Vorheizprogramme bleiben als
Katalogvorlage gueltig, sind aber bis zur bewussten Konfiguration nicht
ausfuehrbar. Aeltere oder zukuenftige Versionen sowie unvollstaendige
Quelldokumente werden abgelehnt, statt teilweise aktiviert zu werden. Parser
und der typisierte ProgramCatalog aus Issue #55 kodieren das bestehende Modell
deterministisch, ohne eine zweite Programmschema-Definition einzufuehren.
`ProgramDefinition::notes` bleibt dabei ein vorhandenes, unabhaengig von der
ProgramFieldMask kodiertes Feld; es wird kein neues Feldbit eingefuehrt.
Persistente Aktivierung, Manifeste, Roots und Slotrotation folgen weiterhin in
den dafuer vorgesehenen Persistenz-Issues.

## Implementierter Laufschnappschuss und Laufrevisionen

`ActiveRun` kopiert beim Start das vollstaendige, als `Runnable` validierte
Programmdokument zusammen mit Quellart und Programmrevision. Die wirksame
Zieltemperatur und Restdauer werden getrennt davon gefuehrt. Spaetere
Aenderungen am Factory-Eintrag oder Benutzerprogramm koennen den gespeicherten
Laufschnappschuss daher nicht veraendern.

Eine Laufanpassung wird nur nach ausdruecklicher Bestaetigung, bei aktivem Lauf
und positiver Sicherheitsfreigabe angenommen. Zieltemperatur und Restdauer
werden gemeinsam validiert und entweder zusammen oder gar nicht angewendet.
Jede erfolgreiche Anpassung erzeugt eine fortlaufende, unveraenderliche
Revision mit Phase, vorherigen und neuen Werten, Aenderungsquelle, Grund sowie
monotonem und optionalem UTC-Zeitstempel. Eine Zielaenderung markiert die
erneute Zielqualifikation als erforderlich. Abgeschlossene Phasen und
rueckwaerts laufende Zeitstempel werden abgelehnt.

Die Revisionshistorie ist auf 32 Eintraege begrenzt. Beim Wiederherstellen wird
der wirksame Zustand ausschliesslich aus Schnappschuss und lueckenlos gepruefter
Historie reproduziert; beschaedigte, umsortierte oder widerspruechliche Folgen
werden nicht teilweise uebernommen. Die physische, ausfallsichere Speicherung
dieser Daten ist weiterhin Aufgabe von Issue #17.

## Implementierter fachlicher Zustandsautomat

Der Zustandsautomat liegt als `process_state_machine.hpp/.cpp` in
`lib/fermentation_app`. `ProcessRunSnapshot` uebernimmt nur die fuer den
Prozessablauf erforderlichen, bereits validierten Werte aus `ActiveRun`.
Manuelle Halteplaene koennen dieselbe Struktur verwenden; ihre Erstellung und
Bedienvalidierung bleibt Aufgabe von Issue #15.

`decideProcessTransition()` berechnet aus aktuellem Zustand, unveraenderlichem
Prozessschnappschuss, phasenbezogenem Qualifikationssignal, fachlichem Ereignis
und monotoner Zeit eine Entscheidung. Der bisherige Zustand bleibt dabei
unveraendert. `applyProcessTransition()` akzeptiert nur eine Entscheidung, deren
vollstaendiger Ausgangszustand noch aktuell ist und deren Zustandsfolge zum
uebergebenen unveraenderlichen Prozessschnappschuss passt. Eine veraltete,
bereits angewendete oder zum Laufkontext widerspruechliche Entscheidung wird
ohne Teilmutation abgelehnt. Kritische Sicherheitsabschaltungen bleiben auch
ohne gueltigen Laufkontext anwendbar.

Phasenzeiten werden ausschliesslich aus monotonen Zeitpunkten berechnet.
Zielqualifikation startet den Fermentationstimer erst beim bestaetigten Wechsel
nach `FERMENTING`. Die harte Produktwartefrist hat Vorrang vor einer gleichzeitig
eintreffenden Produktbestaetigung; ein kritischer Fehler hat Vorrang vor jedem
anderen Ereignis. Der Automat greift weder auf Persistenz noch auf Hardware oder
reale Aktorfreigaben zu.
