# Issue #236 – D-1: mDNS-Versionsbindung

**Status:** Plan zur Ownerfreigabe; keine Implementierung freigegeben. **Basis:** kanonisches `main` `67b79516ad818e2fabb7d44adf816309fc0285ca`, PR #231 gemergt (`5e286c2f0dc04384c0c5a181ce09ab279148a130`). Issue #230 bleibt offen; PR #235 ist unabhängig und keine Basis.

## 1. Ziel und verifizierte Ausgangslage

D-1 aus [Upgradeplan §5 und §8](issue-230-esp-idf-v6-1-1-upgrade-plan.md) beheben, indem die bereits aufgelöste mDNS-Version im bestehenden Manifest exakt gebunden wird. Auf der Basis steht in `lib/device_platform_esp_idf/idf_component.yml` `espressif/mdns: version: "^1.2"`; `dependencies.lock` löst `1.13.1` mit `component_hash` `b679eafd0acae2066e2645bd91d073e33ca5be515e2545cd3c4e55a3e3bce3cb` auf. Der Lockfile-Git-Blob `76af4ad44a9c97479bdf54494d307b566c01f1fb` ist identisch mit dem Stand des PR-#231-Heads `9c5e1c4f015b8c82ee9c80f7ad86aaa16e5b8b17`; auch das betroffene Manifest ist gegenüber diesem Stand unverändert. Damit ist der auf aktuellem `main` vorhandene Lockstand vorab bestätigt.

Massgebend sind die bestehenden Manifeste, `dependencies.lock`, der [ESP-IDF-Upgradevertrag](../ESP_IDF_UPGRADE_CONTRACT.md) und die [Qualitätsgates](../CI_AND_QUALITY_GATES.md). Der Upgradevertrag verlangt feste Versionen und Erzeugung des Lockfiles durch den Component Manager. Die Toolchain bleibt ESP-IDF `v6.1.1`, Commit `051e4c4eb20346e043cdd47bc388fde75ff8af63`.

Keine neue mDNS-Funktion, keine neue oder aktualisierte Komponente, keine Änderung der Netzwerklogik, Schutzfunktionen, Produktkonfiguration, Hardware oder Gates. Insbesondere keine Geräteaktion. #230-Hardware-Smoke und andere offene Qualifikationen werden weder bestanden noch erlassen.

## 2. Umsetzung nach Freigabe dieser exakten Plan-SHA

1. Branch, aktuelles `main`, Planfreigabe und sauberen Kontext prüfen. Die Manifest- und Lockfile-Baseline erneut gegen `main` verifizieren; bei geänderter mDNS-Version, Lockdatei oder anderem materiellen Basiskonflikt anhalten und dem Owner vorlegen. Vor der Änderung das gesamte Lockfile aus der gültigen Basis ausserhalb des Arbeitsbaums als Vergleichseingabe sichern.
2. Ausschliesslich den mDNS-Eintrag im Manifest von `"^1.2"` auf `"1.13.1"` ändern. Die unveränderte ESP-IDF-Version und deren Herkunft mit dem vorhandenen Prüfvertrag sicherstellen. Über den bestehenden Profil-Buildtreiber `python3 scripts/build_esp_idf_profiles.py bringup` den Component Manager ausführen und das Lockfile erzeugen lassen; keine manuelle Lockfile-Bearbeitung. Der Build ist ein gezielter Draft-Nachweis, kein Flash und keine Hardwarefreigabe. Bei fehlender Toolchain oder fehlendem Registryzugang `BLOCKED` melden, nicht die Herkunftsprüfung umgehen.
3. Vorher und nachher das gesamte YAML semantisch vergleichen: Menge aller Einträge unter `dependencies`, pro Eintrag vollständige Daten einschliesslich `version`, vorhandenem `component_hash`, `source`, Abhängigkeitslisten, Regeln und `targets`; ebenso `direct_dependencies`, `target` und Lockfile-`version`. Nur ein vom Component Manager notwendiger neuer `manifest_hash` darf abweichen. Zusätzlich den Textdiff lesen, um unbeabsichtigte Änderungen zu erkennen. Der Vergleich muss auch `idf` und Einträge ohne Komponenten-Hash erfassen. Keine handgepflegte Komponentenliste als zweite Quelle.
4. **Stoppregel:** Bei jeder Änderung von Komponentenzahl, -version oder -hash, Quellen, Graph, Target oder sonstiger Lockfile-Metadaten ausser dem notwendigen `manifest_hash` die Umsetzung anhalten, die Abweichung dem Owner vorlegen und das abweichende Lockfile nicht übernehmen. Ebenso anhalten, falls der Manager nicht reproduzierbar erzeugt oder der exakte Pin die bestehende Auflösung nicht erhält. Keine automatische Upgradefreigabe.
5. Den tatsächlichen Befund in der bestehenden D-1-Stelle des Upgradeplans durch einen datierten aktuellen Status ergänzen, ohne historische Aussagen oder Planfreigaben umzuschreiben; die Roadmap knapp nachführen. Keine abgeschlossene Behebung behaupten, bevor Manifest, erzeugte Lockdatei und Vergleich nachweislich passen. Technisches Delta und Dokumentation in kleinen nachvollziehbaren Commits festhalten.

## 3. Nachweise und Übergabe

- Vergleichsergebnis für **alle** aufgelösten Komponenten und den vollständigen übrigen Lockfile-Inhalt sowie Herkunft des Component Managers und Build-Ergebnis dokumentieren; `1.13.1` und der obige Hash müssen unverändert sein. Falls der Manager keine Lockfile-Änderung benötigt, diesen tatsächlich erzeugten Zustand statt einer erfundenen Metadatenänderung dokumentieren.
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
