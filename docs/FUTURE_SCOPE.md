# Future Scope

## Status und Geltungsgrenze

```text
FUTURE_SCOPE_REFERENCE_NON_NORMATIVE
FUTURE_SCOPE_TRACKING_ISSUE=163
R1_IMPLEMENTATION_ISSUE=164
R1_GATE=NOT_APPLICABLE
ISSUE164_OWNER_DECISION=VARIANT_B_QR_RETAINED
R1_BROWSER_HOME_WIFI_SETUP=RETAINED
R1_TOUCH_HOME_WIFI_CREDENTIAL_ENTRY=DEFERRED
R1_TOUCH_WIFI_KEYBOARD=DEFERRED
R1_WLAN_QR_TO_JOIN_SOFTAP=REQUIRED
R1_WEBSITE_QR=DEFERRED
IMPLEMENTATION_AUTHORIZATION=NO
```

Dieses Dokument sammelt bewusst aus R1 entfernte oder fuer spaeter
verschobene Produktideen. Es erweitert keine aktuellen R1-SSOTs, ist kein
R1-Gate und erteilt keine Implementierungsfreigabe. Die R1-Entscheidungen fuer
Issue #89 stehen in [`NETWORK.md`](NETWORK.md) und im abgeschlossenen
Evaluationsnachweis.

Bei einer spaeteren Aktivierung muessen `main`, konkreter Produktbedarf,
aktuelle Architektur sowie die betroffenen Security-, Safety-, Recovery-,
Persistenz- und Webvertraege revalidiert werden. Danach ist ein eigener Plan
mit Ownerfreigabe erforderlich. Future-Punkte werden nicht automatisch zu
Pflichttests.

Das zugehoerige allgemeine Tracking-Issue ist [#163 – Product enhancements /
deferred scope](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/163).
Die separate R1-Integration ist als [#164 – R1 WLAN AP-only und Heim-WLAN ueber
nativen ESP-IDF-HTTP-Pfad integrieren](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/164)
angelegt. PR #165 ist auf `main` integriert; der offene lokale
Touch-Abschluss wird ueber PR #171 plan- und owner-gesteuert weitergefuehrt.

## R2-/Future-Referenzen aus dem YAGNI-Zuschnitt

Nicht normativ. Massgeblich ist ausschliesslich die Releasezuordnung in
[SPECIFICATION_REVIEW](SPECIFICATION_REVIEW.md#r1r2-zuschnitt-nach-yagni).
Die folgenden Referenzen halten den Bedarf sichtbar; sie enthalten weder eine
R2-Lieferzusage noch eine Implementierungsfreigabe, neue Schemas oder Reserven.

| Spaeter zu bewertender Bedarf | Einordnung / bestehender Owner |
|---|---|
| Webeditor fuer Benutzerprogramme | R2 vorgemerkt, #27 (D6) |
| Zusaetzliche Web-Manuelloberflaeche | R2 vorgemerkt, #27; reale Laufgrenzen #34/#35 |
| Vollstaendige technische Webdiagnose / Detail-APIs samt zugehoeriger Diagnose-/Systemnavigation | R2 vorgemerkt, #28, D-28-2=A; neues Budget vor Aktivierung |
| Zusatz-Boot-Selbsttest-Dashboard/-modell | R2-Kandidat bei konkretem Nutzen, #28; keine zweite Safetyentscheidung |
| Persistentes Ereignis-/Fehler-/Resetjournal | R2 vorgemerkt, #19/#28; rein diagnostisch, gesonderter K1-Normentscheid |
| Lauf-/Messhistorie, Bereinigung und Archiv | R2 vorgemerkt, #19; historisches 5/50 erneut pruefen |
| Aktueller Web-Laufchart / historische Diagramme | R2 vorgemerkt, #28/#19; keine erfundenen Verlaeufe |
| JSON/CSV-Laufexport, Diagnoseexport, Serviceberichtsexport | R2 vorgemerkt, #19/#28; Geheimnisschutz bleibt |
| Portables Backup und atomarer Import | R2 vorgemerkt, #19; neuer Ressourcen-/Security-/Schema-Plan |
| Zusaetzliche gefuehrte Service-UI / Mock-Aktor-Sequenz | R2-Kandidat bei konkretem Nutzen, #28; echte R1-Pruefungen bleiben Pflicht |
| Vier gleichzeitig nutzbare Temperaturmesskanaele, flexible Bus-/ROM-Zuordnung mehrerer logisch unabhaengiger Kanaele auf einem 1-Wire-Bus | R2-Kandidat, [#163](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/163) (Owner 2026-12-12); R1 bleibt bei drei gleichzeitig genutzten Kanaelen (Schrankluft, Kuehlkoerper, Produkt) und bis zu vier registrierten, austauschbaren Produktfuehleridentitaeten; Rolle/Nutzen des vierten Kanals offen; keine Aenderung des R1-Samplers, keine Hardware-/Implementierungsfreigabe, bei Aktivierung gegen den aktuellen Stand planen |
| Web-Favicon | Future bei Bedarf, #204; keine vorsorgliche LittleFS-/Branding-Infrastruktur |
| Programmeditor: Qualifikationsband und -dauer am Display einstellbar (Pflichtfelder der Startbarkeit; derzeit nicht eingebbar) | R1-Folgearbeit, hohe Prioritaet, [#243](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/243) (Owner 2026-12-13); Interim nur im Trial-Image ueber die Konsole (`program new`) |

Reale R1-Hardware-, Safety-, Commissioning-, Ressourcen- und Siebentagegates
bleiben in ihren vorhandenen Vertraegen. Lizenz/Distribution #177 ist ein
R1-Gate vor offizieller Weitergabe, keine optionale Future-Funktion.

## WLAN: bewusst nicht R1

### Automatisches Ersatz-WLAN

Moegliche spaetere Erweiterung:

- bei laengerem Verlust des Heim-WLANs einen zusaetzlichen geschuetzten AP
  starten;
- parallel weiter versuchen, das Heim-WLAN zu erreichen;
- die normale lokale Weboberflaeche ueber den Ersatz-AP anbieten;
- den Ersatz-AP nach stabiler Rueckkehr des Heim-WLANs kontrolliert beenden.

Das ist nicht R1. R1 bietet die lokale Moduswahl am Display mit einem
ausdruecklichen AP-only-Modus sowie einen einzelnen gespeicherten
Heim-WLAN-Pfad. Ein moeglicher Aktivierungstrigger ist ein nachgewiesener
Bedarf bei headless/entferntem Einsatz oder ein konkretes reales
Wiederherstellungsproblem.

### Captive Portal

Eine spaetere Variante koennte die automatische OS-/Browser-Erkennung und
Portaleroeffnung anbieten. Das ist nicht R1, weil normaler Browserzugriff
ueber den bevorzugten mDNS-Namen beziehungsweise die direkte lokale IP als
Fallback ausreicht. Ein konkreter UX-Befund, dass manuelle Navigation auf
realen Zielgeraeten problematisch ist, ist Voraussetzung fuer eine neue
Bewertung.

### Mehrere gespeicherte Heim-WLANs

Eine spaetere Variante koennte mehrere bekannte Netze priorisieren und als
Fallback verwenden. Das ist nicht R1: Ein stationaerer Fermenter verwendet
typischerweise genau ein Heim-WLAN. Es gibt deshalb keine vorsorgliche
Mehrfach-WLAN-Abstraktion im R1-Scope. Aktivierung setzt einen realen
Produktbedarf und einen neuen, gegen den Persistenzvertrag geprueften Plan
voraus.

### Lokale HOME_WIFI-Credentialeingabe und Bildschirmtastatur

Die direkte Eingabe von HOME_WIFI-SSID und -Passwort am Touchdisplay sowie die
dafuer erforderliche Bildschirmtastatur sind nach der Ownerentscheidung fuer
Issue #164 (`VARIANT_B`) bewusst nicht Teil von R1. Der browserbasierte
Setup-Assistent bleibt der vollstaendige lokale R1-Eingabepfad. Eine spaetere
Aktivierung benoetigt einen konkreten UX-/Betriebsbedarf, einen neuen Plan und
ein eigenes Owner-Gate; sie darf keinen zweiten Credential- oder
Persistenzpfad erzeugen.

### Zusaetzlicher Webseiten-QR

Ein optionaler QR-Code koennte direkt die lokale Webadresse oeffnen. Er ist
vom R1-WLAN-QR zum Beitritt am geschuetzten SoftAP getrennt und bleibt als
Webseiten-QR ein spaeterer Komfortpfad sowie kein R1-Pflichtbestandteil. Er darf
nicht als Ersatz fuer den direkten-IP-Fallback oder als zweiter Credentialpfad
eingefuehrt werden.

## Erweiterte Qualifikation nur bei realem Bedarf

Die folgenden Nachweise werden nicht automatisch als Future-Pflichten
ausgeloest:

- laenger dauernder Reconnect-Stress;
- Clientlast-Untersuchungen zu Leaks, Handles, Watchdog und Jitter;
- eine weitergehende Plattformmatrix;
- keine zusaetzliche QR-Funktion: Der WLAN-QR zum SoftAP-Beitritt ist R1;
  der reale Kamera-/Client-Scan ist dessen spaetere Hardware-/Client-Evidence
  und kein eigener Future-Scope-Produktpfad.

Ein konkreter spaeterer Produktbedarf, ein reproduzierbares Fehlerbild oder
belastbare UX-Evidence muss den jeweiligen Nachweis begruenden. Erst danach
werden Umfang, Testorakel und Acceptance Criteria neu festgelegt.

## Verwandte Future-Issues

- [#114 – Advanced Safety & Recovery / Safety Core v2](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/114)
  bleibt die spezifische Referenz fuer spaetere Safety-/Recovery-Erweiterungen.
- [#33 – BTS7960, R_IS/L_IS und begrenzte Peltierpruefungen](https://github.com/ManuEngineer/ESP32-Fermentationsschrank/issues/33)
  bleibt die spezifische Referenz fuer die reservierte R_IS/L_IS- und
  Peltier-Hardwarequalifikation.

Die Inhalte dieser Issues werden hier nicht dupliziert. Dieses Dokument
verweist nur auf ihre Rolle im deferred Scope.
