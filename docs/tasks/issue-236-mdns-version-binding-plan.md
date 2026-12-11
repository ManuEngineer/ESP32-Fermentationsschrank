# Issue #236 – D-1: mDNS-Versionsbindung (Plan, Revision 2)

**Status:** Revision 2 zur Ownerfreigabe; keine Implementierung freigegeben. Revision 1 (`58876ca726727fc44b00a72a3517d5973c79cf5e`) war freigegeben; ihre Umsetzung wurde am 11.12.2026 durch die eigene Stoppregel angehalten (§1), nichts wurde übernommen. Lösungsrichtung „Override der Hilfsbibliothek“ ist vom Owner genehmigt, die exakte Plan-SHA dieser Revision ist es noch nicht. **Basis:** kanonisches `main` `67b79516ad818e2fabb7d44adf816309fc0285ca`, PR #231 gemergt (`5e286c2f0dc04384c0c5a181ce09ab279148a130`). Issue #230 bleibt offen; PR #235 ist unabhängig und keine Basis.

## 1. Ziel und verifizierte Ausgangslage

D-1 aus [Upgradeplan §5 und §8](issue-230-esp-idf-v6-1-1-upgrade-plan.md) beheben, indem die bereits aufgelöste mDNS-Version im bestehenden Manifest exakt gebunden wird, **ohne dass sich irgendein Komponentenstand ändert**. Auf der Basis steht in `lib/device_platform_esp_idf/idf_component.yml` `espressif/mdns: version: "^1.2"`; `dependencies.lock` löst `1.13.1` mit `component_hash` `b679eafd0acae2066e2645bd91d073e33ca5be515e2545cd3c4e55a3e3bce3cb` auf. Der Lockfile-Git-Blob `76af4ad44a9c97479bdf54494d307b566c01f1fb` ist identisch mit dem Stand des PR-#231-Heads `9c5e1c4f015b8c82ee9c80f7ad86aaa16e5b8b17`; auch das betroffene Manifest ist gegenüber diesem Stand unverändert. Damit ist der auf aktuellem `main` vorhandene Lockstand vorab bestätigt.

**Befund des Umsetzungsversuchs von Revision 1 (11.12.2026):** Mit dem reinen mDNS-Pin löst der Component Manager (`idf-component-manager` 3.1.2, ESP-IDF `v6.1.1`) wegen des geänderten Manifest-Hashes das gesamte Lockfile neu auf. mDNS blieb `1.13.1` mit identischem Hash; zusätzlich stieg `esp-idf-lib/esp_idf_lib_helpers` von `1.4.0` auf `1.4.2` (neuer `component_hash`, Feld `targets` entfällt). Alle übrigen 13 Einträge, `direct_dependencies`, `target` und Lockfile-`version` blieben identisch. Ursache nach Lesen des Solver-Codes: Gesperrte Versionen bleiben bei einer Neuauflösung nur für direkt im Manifest genannte Komponenten erhalten; indirekte erhalten die neueste passende Version. `esp-idf-lib/ds3231` und `esp-idf-lib/i2cdev` verlangen die Hilfsbibliothek mit `*`. Die Stoppregel hat gegriffen; Manifest und Lockfile wurden zurückgesetzt, nichts committet. Der dabei erzeugte Testbuild enthielt 1.4.2 und ist kein Nachweis. Die Belege liegen lokal außerhalb des Repositories (`evidence-pr237-mdns/`).

Massgebend sind die bestehenden Manifeste, `dependencies.lock`, der [ESP-IDF-Upgradevertrag](../ESP_IDF_UPGRADE_CONTRACT.md) und die [Qualitätsgates](../CI_AND_QUALITY_GATES.md). Der Upgradevertrag verlangt feste Versionen und Erzeugung des Lockfiles durch den Component Manager. Die gelesenen Prüfskripte und Workflows prüfen weder Manifestschlüssel noch `direct_dependencies`; die Manifeste dienen dem CI-Workflow nur als Auslöserpfade. Die Toolchain bleibt ESP-IDF `v6.1.1`, Commit `051e4c4eb20346e043cdd47bc388fde75ff8af63`.

**Nicht-Ziele:** keine neue mDNS-Funktion, keine neue oder aktualisierte Komponente, keine Änderung der Netzwerklogik, Schutzfunktionen, Produktkonfiguration, Hardware oder Gates, keine Geräteaktion. Es werden **keine weiteren Abhängigkeiten vorsorglich gebunden**; die übrigen offenen transitiven Bereiche (etwa `lvgl/lvgl` `>=8,<10`, `espressif/cmake_utilities` `0.*`) bleiben unverändert und sind nicht Gegenstand dieses Plans. Keine zusätzliche Infrastruktur, kein Skript, kein Gate. #230-Hardware-Smoke und andere offene Qualifikationen werden weder bestanden noch erlassen.

## 2. Umsetzung nach Freigabe dieser exakten Plan-SHA

1. Branch, aktuelles `main`, Planfreigabe und sauberen Kontext prüfen. Die Manifest- und Lockfile-Baseline erneut gegen `main` verifizieren; bei geänderter mDNS-Version, Lockdatei oder anderem materiellen Basiskonflikt anhalten und dem Owner vorlegen. Vor der Änderung das gesamte Lockfile aus der gültigen Basis ausserhalb des Arbeitsbaums als Vergleichseingabe sichern.
2. Im bestehenden Manifest `lib/device_platform_esp_idf/idf_component.yml` genau zwei Änderungen vornehmen und sonst nichts:
   - den mDNS-Eintrag von `"^1.2"` auf `"1.13.1"` ändern;
   - die Hilfsbibliothek über den nativen Mechanismus `overrides` des Component Managers auf `1.4.0` binden:

     ```yaml
     overrides:
       - esp-idf-lib/esp_idf_lib_helpers:
           with:
             esp-idf-lib/esp_idf_lib_helpers:
               version: "1.4.0"
               registry_url: "https://components.espressif.com"
           reason: "D-1 (#236): gesperrten Stand 1.4.0 halten; die Neuaufloesung hob ihn ueber ds3231/i2cdev ('*') sonst auf 1.4.2."
     ```

   Der Override bindet nur die bereits gesperrte Version; er fügt keine Komponente hinzu. `registry_url` ist vorgesehen, damit die Quelle des Lock-Eintrags voraussichtlich unverändert bleibt: Das Lockfile führt die indirekte Hilfsbibliothek mit `https://components.espressif.com` (ohne abschliessenden Schrägstrich); ohne die Angabe würde der Override die Standardform mit Schrägstrich erzeugen, also die Quelle ändern (am Manifest-Loader geprüft, §3). Der Component Manager erlaubt `overrides` in genau einem Manifest; das Repository verwendet bislang keines. `reason` ist die knappe Dokumentation des Grundes im Manifest selbst.
3. Die unveränderte ESP-IDF-Version und deren Herkunft mit dem vorhandenen Prüfvertrag sicherstellen. Über den bestehenden Profil-Buildtreiber `python3 scripts/build_esp_idf_profiles.py bringup` den Component Manager ausführen und das Lockfile erzeugen lassen; keine manuelle Lockfile-Bearbeitung. Der Build ist ein gezielter Draft-Nachweis, kein Flash und keine Hardwarefreigabe. Bei fehlender Toolchain oder fehlendem Registryzugang `BLOCKED` melden, nicht die Herkunftsprüfung umgehen. Ein zweiter Aufruf des Treibers muss die Lockdatei unverändert lassen (Reproduzierbarkeit).
4. Vorher und nachher das gesamte YAML semantisch vergleichen: Menge aller Einträge unter `dependencies`, pro Eintrag vollständige Daten einschliesslich `version`, vorhandenem `component_hash`, `source`, Abhängigkeitslisten, Regeln und `targets`; ebenso `direct_dependencies`, `target` und Lockfile-`version`. Nur ein vom Component Manager notwendiger neuer `manifest_hash` darf abweichen. Zusätzlich den Textdiff lesen, um unbeabsichtigte Änderungen zu erkennen. Der Vergleich muss auch `idf` und Einträge ohne Komponenten-Hash erfassen. Keine handgepflegte Komponentenliste als zweite Quelle.
5. **Stoppregel (unverändert):** Bei jeder Änderung von Komponentenzahl, -version oder -hash, Quellen, Graph, Target oder sonstiger Lockfile-Metadaten ausser dem notwendigen `manifest_hash` die Umsetzung anhalten, die Abweichung dem Owner vorlegen und das abweichende Lockfile nicht übernehmen. Das schliesst `direct_dependencies` ein: Erscheint die Hilfsbibliothek dort, gilt die Stoppregel. Ebenso anhalten, falls der Manager nicht reproduzierbar erzeugt, die Manifestprüfung den Override ablehnt oder der Override die bestehende Auflösung nicht erhält. Keine automatische Upgradefreigabe.
6. Den tatsächlichen Befund in der bestehenden D-1-Stelle des Upgradeplans durch einen datierten aktuellen Status ergänzen (mDNS exakt gebunden, Hilfsbibliothek per Override gehalten, Grund), ohne historische Aussagen oder Planfreigaben umzuschreiben; die Roadmap knapp nachführen. Keine abgeschlossene Behebung behaupten, bevor Manifest, erzeugte Lockdatei und Vergleich nachweislich passen. Technisches Delta und Dokumentation in kleinen nachvollziehbaren Commits festhalten.

## 3. Nachweise und Übergabe

- Vergleichsergebnis für **alle** aufgelösten Komponenten und den vollständigen übrigen Lockfile-Inhalt sowie Herkunft des Component Managers und Build-Ergebnis dokumentieren; mDNS `1.13.1` mit dem obigen Hash und die Hilfsbibliothek `1.4.0` mit Hash `689853bb8993434f9556af0f2816e808bf77b5d22100144b21f3519993daf237` müssen unverändert sein. Falls der Manager keine Lockfile-Änderung benötigt, diesen tatsächlich erzeugten Zustand statt einer erfundenen Metadatenänderung dokumentieren.
- Die Wirkung des Overrides ist aus dem Solver-Code abgeleitet und noch nicht erprobt; massgebend ist allein der Vergleich der tatsächlich erzeugten Lockdatei. Im Planungsstand geprüft wurde nur die Syntax: Der Manifest-Loader des Component Managers 3.1.2 akzeptiert eine Kopie des Manifests mit beiden Änderungen und führt den Override nicht unter den direkten Anforderungen; die Quelle des Override-Ersatzes ist ohne `registry_url` `https://components.espressif.com/` und mit `registry_url` `https://components.espressif.com`. Es gab keine Auflösung und keinen Build.
- Manifest- und Lockfile-Diff, `git diff --check`, direkte Dokumentverweise und Git-Status prüfen. Keine neuen Tests für die blosse Bindung; keine anderen Dateien oder Profile ritualistisch ändern oder ausführen.
- Nach Implementierung den verbindlichen Builder-Self-Check des bestehenden Runners ausführen und für den unabhängigen Full Review anhalten. Der vollständige lokale Pre-Ready-Lauf und Ready-Wechsel brauchen die separaten bestehenden Ownerfreigaben. Nicht durchgeführte Prüfungen und Hardware-Smokes bleiben offen.
- Planfreigabe ist ausschliesslich die ausdrückliche Freigabe des exakten Plan-Commits. Vorher keine Manifest-/Lockfileänderung und kein Build.

```text
CONTEXT_BASELINE_BRANCH=main
CONTEXT_BASELINE_SHA=67b79516ad818e2fabb7d44adf816309fc0285ca
CONTEXT_PLAN_SHA=NONE_PENDING_OWNER_APPROVAL
CONTEXT_REFRESH_MODE=FULL
SOURCE_OF_TRUTH_CONFLICT=NONE
```
