# Akzeptanztests und Release-Gates

## Status

Dieses Dokument definiert die verbindlichen Testebenen, Fehlerinjektionen,
Hardwareabnahmen und Release-Gates fuer Release 1. Die Korrekturen aus den
Reviews von PR #38 sind integriert. Exakte thermische Grenzwerte,
Regelparameter und Ressourcenschwellen bleiben bis zu den jeweiligen Messungen
`TBD_COMMISSIONING` beziehungsweise `TBD_IMPLEMENTATION_BUDGET`.

## Grundsaetze

- Sicherheitskritische Funktionen werden gezielt unter Fehlerbedingungen getestet.
- Native Tests ersetzen keine Hardwaretests; Hardwaretests ersetzen keine
  deterministischen Softwaretests.
- Jeder formelle Test verweist auf eine Anforderung, Entscheidung, Fehlernummer
  oder Sicherheitsregel.
- Ein Test darf keine unkontrollierte Aktorfreigabe oder Umgehung der normalen
  Sicherheitslogik verlangen.
- Hardwaretests verwenden den bestaetigten Hardwarestand, die dokumentierte
  Verdrahtung und einen gespeicherten versionierten Testnachweis. Ein neuer
  Produkt-Serviceberichtsexport ist dafuer keine R1-Voraussetzung.
- Ein nicht ausgefuehrter Test ist `BLOCKED` oder `NOT_RUN`, nicht bestanden.
- Ein bestandener Einzeltest hebt keinen anderen aktiven Sicherheitsfehler auf.
- Ein Neustart gilt nie als Fehlerreset.
- `SAFE_BOOT` bleibt in allen Tests aktorfrei.

## Issue #24 Release-1-Testgrenze

Der #24-Schnitt testet nur reale R1-Pfade: ResetCause-Diagnose mit
all-off/`Unresolved`, frische Config-/Persistenz-/Sensorvalidierung,
`NoActiveRun` fuer integer nicht resumefaehige Laeufe, technisch untrusted
Load als `SAFE_BOOT`, die #17-Gesamttransaktion, die reale #20/#21-
Sensorprojektion, den #23-Current-Boot-Watchdog-Latch, Ack ohne Freigabe und
die E3/E5/#106-Negativgrenzen.

Ein Restart-Zaehler, Resetzeitfenster, persistenter allgemeiner Safety- oder
Watchdog-Latch, Service-PIN, automatische `SAFETY_RECOVERY`, Fallback-
Promotion, gewichteter Recoveryfortschritt sowie neue Thermal-/Hardwarefaults
sind keine #24-R1-Testfaelle. Historische Testpunkte dazu bleiben fuer ihre
spaeteren Issues/Hardware-Gates gekennzeichnet und gelten nicht als #24-
Abnahmekriterium.

## Issue #90 R5.9: getrennte Nachweise

Fuer die spaetere #90-Persistenz-/Recoveryverifikation werden technische
Backendcharakterisierung und das hoehere Produkt-Recovery-Gate getrennt und
maschinenlesbar ausgewiesen:

```text
backend_characterization:
    observed | known_limitation | unexpected_change

product_recovery_gate:
    PASS | FAIL | NOT_RUN
```

Callback 12/`NotFound` bleibt als sichtbare
`BACKEND_POWER_CUT_CHARACTERIZATION` / `KNOWN_BACKEND_LIMITATION` erhalten und
ist kein Backend-PASS. Slice 2 darf mit dem
`SimulatedPersistentStateStore` erwartete Produktoutcomes deterministisch im
Produktorakel pruefen. Ein finaler #90-Produkt-Recovery-PASS ist jedoch nur
zulaessig, wenn zusaetzlich jeder relevante real aus der gepinnten
NVS-/BDL-Charakterisierung hervorgehende Cut-/Recoveryzustand durch die
hoehere Produktions-Recovery laeuft:

```text
real charakterisierter NVS-/BDL-Cut-Zustand
-> Reinitialisierung / Reboot
-> vollstaendiges Reload
-> Record-/Envelope-/CRC-/Schema-/StorageEpoch-Pruefung
-> Generation/Root/Manifest/Fallback bzw. rc0/rc1/rh0
-> Prepared/Orphan/Indeterminate-Klassifikation
-> Produkt-Recovery-Outcome
-> stateless ActuationInterlock / Safe-Boot / logischer Actuator-Gate
```

Ein Simulator-PASS plus separat dokumentierte reale Backendcharakterisierung
reicht nicht fuer den finalen Produkt-PASS, solange die realen Zustaende nicht
auf Produktebene geprueft wurden. Callback 12 darf Backend-FAIL / Known
Limitation bleiben und zugleich zu einem sicheren Produkt-Recovery-PASS
fuehren, wenn die hoehere Ebene den realen Zustand korrekt erkennt und
fail-closed behandelt. Die gesamte Verifikation bleibt actor-free; UI und
physische Aktorsicherheit sind kein #90-Gate.

## Testebenen

### Ebene 1: Native Unit-Tests

Mindestens:

- Programm- und Konfigurationsvalidierung
- kanonische Zustandsuebergaenge
- Bootprioritaet fuer jede Resetcause, aktuelle Persistenzintegritaet und
  fail-closed `SAFE_BOOT`
- Wiederherstellung eines persistierten `COMPLETED`
- virtuelle monotone und absolute Zeit
- `C2-Legacy/#18`: Ausfallzeit als Unter-/Obergrenze und kein automatischer
  Phasenabschluss bei ueberlappendem Unsicherheitsintervall; kein #24-R1-Gate
- Zielqualifikation und Gnadenzeit
- PI-Reglerkern und Luftbegrenzung
- Impulsakkumulator
- Mindest-Einschaltzeit, Mindest-Ausschaltzeit und Totzeit
- Sensorstatus `VALID`, `STALE`, `FAILED`
- Regelsensorauswahl (Issue #21): vollstaendige Startmatrix ueber alle
  Programmpraeferenzen und Produktvaliditaeten; kanonische
  Entscheidungsfunktion fuer automatischen und manuellen Pfad identisch;
  laufzeitseitiger Auswahlzustand ausserhalb des Wireformats, fail-closed
  nach Restore; strukturell ungueltige externe Kompatibilitaetsevidenz
  blockiert nur die Rueckkehr, nicht unabhaengige Sicherheitsreaktionen
- begrenzte FaultCode-/Disposition-Projektion, Mehrfachfehler, Quittierung ohne
  Safetywirkung und code-spezifische positive Clear-Pfade
- Persistenzschema, atomare Revisionen und Rueckfall
- Transaktionsabsicht vor aktorwirksamer Zustandsaenderung
- #17-Transaktionsstatus und Bootauswertung ohne neue Safety-Persistenz
- reale Config-Producerprojektion ohne zweite Configuration-FSM; normale
  abgelehnte Mutationen bei gueltigem Operational-Runtime bleiben ohne
  `SAFE_BOOT`
- Unknown-Producer-Bits bleiben bei fehlender Quelle aktiv und loeschen sich nur
  durch einen spaeteren bekannten Wert derselben Quelle
- kritischer Schreibfehler sperrt neue Aktoranforderungen vor weiteren
  Persistenzversuchen; #17-Status und RAM/FSM bleiben ohne neuen persistenten
  Safety-Latch unknown-safe
- ein Fehler vor dem ersten dauerhaften #17-Write bleibt `Unchanged`; ein
  Fehler nach `PreparedHead` bleibt `BlockedIndeterminate`/`Changed`
- unvollstaendiger Transaktionsmarker fuehrt beim Boot zu `SAFE_BOOT`
- Resume-Angebot bleibt `Unresolved`; Resume und Fresh Start werden erst nach
  dem bestehenden Gesamtstatus `Applied`, FSM-Anwendung und frischer Evidenz
  freigeschaltet
- echter Fresh-Start-Bridge vom Start-Command ueber den #17-Gesamtstatus bis
  zur `ActuationInterlock`-Permission `Allowed`; Fehler vor `PreparedHead` und unaufgeloestes
  `CommitOutcomeUnknown` bleiben `Unresolved`
- normaler `Success` benoetigt keinen zweiten Readback; Readback erfolgt nur
  zur Aufloesung von `CommitOutcomeUnknown` durch `writeExact()`
- bestehende kritische R1-Persistenz- und Recoverytests (atomare Revisionen,
  Fehlerfaelle, Boot und fail-closed Verhalten); historische Aufbewahrung und
  Bereinigung von Journal-/Laufhistorie sind R2-Ausbau, kein R1-Unit-Test-Gate
- physische Vollreset-/Service-PIN-Tests gehoeren zu spaeteren E4/E5-/Service-
  Gates und sind kein #24-R1-`ActuationInterlock`-Gate
- Device-Shell mit Header, exakt vier festen Slots, Home-/Zurueck-Hierarchie
  und sichtbaren leeren Slots
- gemeinsame rendererunabhaengige View-Modelle, Commands, strukturierte
  Command-Ergebnisse, Bestaetigungen und Snapshotaktualisierung fuer Touch/Web
- Textfallback aktive Sprache -> Englisch -> sichtbarer technischer Schluessel,
  Theme-Standardfallback und 320-x-240-Textlaengenvertrag
- lokale Servicefreigabe: 10 Minuten Inaktivitaet, kein UI-Parameter, keine
  R1-Maximaldauer sowie Sperre bei Neustart, Abmelden und Safetyzustandswechsel

Tests sind reproduzierbar und unabhaengig von realer Uhrzeit, Netzwerk und
zufaelliger Taskplanung.

### Ebene 2: Simulierte Gesamt- und Fehlerablaeufe

Mindestens:

- Standby -> Vorheizen -> Produkt einsetzen -> Zielqualifikation -> Fermentation
- luftgefuehrter Lauf ohne Produktfuehler
- Produktfuehlerausfall, Luft-Ersatzbetrieb (manuell und automatisch nach
  Wartezeit) sowie manuelle und automatisch validierte Rueckkehr
  (Issue #21): im aktiven Luft-Ersatzbetrieb (`AirFallbackActive`) bleibt die
  Regelung ueber Luft weiterhin freigegeben, solange Schrankluft- und
  Kuehlkoerperfuehler gueltig sind - ein ungueltiger Produktfuehler allein
  sperrt dort nicht; erst die Rueckkehr zu `NormalProduct` verlangt Produkt-,
  Schrankluft- und Kuehlkoerperfuehler gemeinsam gueltig
  (Sicherheits-Vorrangregel). Ein einzelner Schrankluft-/Kuehlkoerperausfall
  waehrend Ersatzbetrieb sperrt dagegen sofort in den sicheren Zustand
  (`SafeLocked`); Re-Arm nach einem abgebrochenen Rueckkehrversuch nur bei
  neuer Evidenzgeneration (geaenderte Kompatibilitaetsrevision oder
  zwischenzeitlicher erneuter Produktausfall), kein unbegrenztes Wiederholen
- Heizen, Neutralbereich, Kuehlen und Richtungswechsel
- Stromunterbrechung in jeder Prozessphase
- jede Resetcause: all-off/`Unresolved`, vollständige Revalidierung, keine
  Restart-Akkumulation und keine Aktorfreigabe allein aus Recovery
- #124-Current-`FERMENTING`: bei exakter gültiger Current-Evidenz und trusted
  UTC automatische logische Recovery ohne Benutzerbestätigung; ohne aktuelle
  UTC `RecoveryEvaluation/WaitingForTrustedTime` RAM-only, ohne
  Persistenzmutation und mit verweigerter Aktorpermission
- Resume-Phasenmatrix: `PREHEATING`, `COOLING` und `MANUAL_HOLDING` behalten
  `ResumeOffer`; non-resumable trusted Phasen behalten `NoActiveRun`.
  Ältere gültige Checkpoints bleiben nicht-aktivierende Angebote und werden
  weder automatisch resumed noch promotet.
- unvollstaendige Persistenztransaktion -> `SAFE_BOOT`
- kritischer Persistenzschreibfehler -> sofortige Aktorsperre, sichere
  Abschaltung und bestehender #17-Coordinator-/unknown-safe-Zustand; kein
  neuer allgemeiner Current-Boot-RAM-Latch
- Watchdog: neue Request und Ack loeschen nicht; expliziter Reset nur ueber
  den bestehenden #23-Pfad mit aktueller Evidenz
- `NoActiveRun`-Abschluss: `PreparedHead -> CheckpointSlot -> CommittedHead`
  und erst nach `Applied` Standby anwenden
- korrupter Kontrollpunkt -> bestehender technischer #17-Speichervertrag und
  fail-closed Recovery. Ein vollstaendig validierter aelterer Fallback darf im
  #90-Orakel als `OLDER_VALID_CHECKPOINT_RESUME`-Angebot klassifiziert werden,
  aber nicht automatisch resume, promoten oder `Allowed` werden; erst
  explizites Resume, `Applied`, FSM und frische Safety-Evidenz oeffnen den
  weiteren Gatepfad
- `COMPLETED` bleibt nach Neustart `COMPLETED`
- kein Service- oder Aktortest aus `SAFE_BOOT`
- Quittierung ohne Fehlerreset
- Benutzerentscheidung bei `WARNING_REQUIRES_ACTION`
- Touchnavigation ohne Wischgeste, sichtbares Pressfeedback, keine
  Doppelausloesung und erster Wake-Touch ohne Command
- SAFE_BOOT mit reduziertem aktorfreiem Diagnose-/Recoveryzugang, getrennt von
  normalem PIN-Service und von Raw-Touch-Kalibrierungsrecovery

Die Simulation prueft erwartete Zustaende, Meldungen, Revisionen und abstrakte
Aktorbefehle. Eine verbotene Aktorfreigabe laesst den Test fehlschlagen.

### Issue #26 – lokale Touch-Shell und Workspace

Die native Consumer-Simulation führt den kanonischen Projector über die
generische Shell in den Fermentations-Workspace. Sie prüft insbesondere:

| ID | Consumer-Nachweis |
|---|---|
| SIM-26-01 | Lifecycle-/Process-Projektion von Bereit, Aktiv, Wartet, Abgeschlossen, Eingeschränkt, Recovery und technischem Unavailable; `ServiceRequired` bleibt `Restricted` und überlagert Recoverydaten. |
| SIM-26-02 | Genau vier sichtbare Slots, Home/Back-Hierarchie, vertikaler Pager und erster Touch im Idle-Zustand als `WakeOnly` ohne Command. |
| SIM-26-03 | ManualHolding und ManualTimed bleiben getrennte UI-Intents; ManualTimed konsumiert `ManualTimedRunValues` über `prepareStartManualTimed()` und erzeugt keine UI-eigene Identität. |
| SIM-26-04 | ProductInsertedConfirmed verwendet ausschließlich die erwartete kanonische Zustandsrevision, `decideProcessTransition()` und bleibt vor einem owning Apply `DecisionOnly`. |
| SIM-26-05 | Numerische/Text-Editoren halten nur flüchtige Kandidaten; Validierung und Commit bleiben bei Programmmodell, Preview und ConfigurationService. |
| SIM-26-06 | Maskierte PIN-Eingabe projiziert ownergelieferte Pending-/Retry-/Accepted-/Rejected-Zustände und verändert keine Safety-/Aktorfreigabe. |
| SIM-26-07 | SAFE_BOOT-Ziele sind bestehenden Ownern zugeordnet: #57 Werksreset, #31 Raw-Touch/Kalibrierung, #89 Netzwerk/Provisionierung und #28 Diagnose/Export; #26 implementiert diese Owner nicht vorzeitig. |

Die bestehenden #144- und #152-Contract-Regressionen bleiben die
Provenienztests für Run-Identity, ManualTimed-Quelle, Schema-5-Persistenz und
Recovery. Diese #26-Simulation behauptet keine Display-, Touchcontroller-,
elektrische oder thermische Hardwareabnahme.

#### Direkter SIM-26-Trace-Index für PR #143

Berichtigung (Issue #172, S11, O8 (b)): Die Testzuordnung von SIM-26-04 bis
SIM-26-07 war vorbestehend falsch (Locale-/Clock-/Editor-Tests statt der
definierten Nachweise) und ist nur in der Tabelle unten auf die passenden
bestehenden Tests umgehaengt; die Definitionen oben sind unveraendert.

Die folgende Zuordnung ist die ausführbare Planmatrix: Jeder Plan-ID ist ein
konkreter Test beziehungsweise ein statischer Trace zugeordnet. Die mit
`existing-owner` markierten Tests bleiben Nachweise der jeweiligen bestehenden
Ownerverträge; sie werden von #26 nur konsumiert. Die Zuordnung ist kein
Hardware- oder Pre-Ready-Nachweis.

| Plan-ID | Direkter Test/Trace |
|---|---|
| SIM-26-01 | `test_fermentation_ui_models::test_projector_home_modes_follow_lifecycle_and_process_matrix`; `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths` |
| SIM-26-02 | `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths`; `test_device_ui_contracts::test_shell_has_exactly_four_slots_and_home_back_hierarchy` |
| SIM-26-03 | `test_fermentation_ui_models::test_projector_builds_shared_snapshot_without_surface_state`; `test_local_touch_ui::test_workspace_has_fixed_slots_and_manual_paths_are_separate` |
| SIM-26-04 | `test_fermentation_ui_commands::test_product_inserted_decision_uses_state_revision_without_apply`; `test_press_dispatcher::test_product_inserted_waiting_for_product_reaches_target_and_persists` |
| SIM-26-05 | `test_fermentation_ui_editing::test_numeric_edit_model_keeps_actions_transient`; `test_fermentation_ui_editing::test_text_edit_model_has_mode_and_commit_without_validation`; `test_configuration_service::test_program_editor_consumes_the_opening_catalog_revision` |
| SIM-26-06 | `test_local_touch_ui::test_pin_model_is_masked_and_owner_states_are_display_only` |
| SIM-26-07 | `test_boot_classification::test_all_load_outcomes_map_to_the_r1_boot_classification` (existing-owner); `test_renderer_boundary::test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason`; `TRACE: docs/LOCAL_UI_SETTINGS_SERVICE.md#safe_boot-oberflaeche` (Owner #57/#31/#89/#28, keine vorgezogene Implementation) |
| SIM-26-08 | `test_process_state_machine::test_product_confirmation_starts_target_reach` (existing-owner); `test_run_persistence_coordinator::test_product_inserted_commits_before_advancing_and_restores` (existing-owner) |
| SIM-26-09 | `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths`; `test_run_commands::test_stop_back_is_inert_and_abort_off_is_atomic` (existing-owner) |
| SIM-26-10 | `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths`; `test_run_commands::test_completion_can_return_to_standby_or_start_manual_cooling` (existing-owner) |
| SIM-26-11 | `test_local_touch_ui::test_sim_26_message_sensor_and_recovery_actions`; `test_run_commands::test_message_priority_acknowledgement_and_mute_are_independent` (existing-owner) |
| SIM-26-12 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries`; `test_device_ui_contracts::test_platform_sections_precede_isolated_application_sections` |
| SIM-26-13 | `test_local_touch_ui::test_sim_26_navigation_and_non_command_slots` |
| SIM-26-14 | `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths`; `test_device_ui_contracts::test_command_outcome_categories_stay_bounded` |
| SIM-26-15 | `test_local_touch_ui::test_shell_wake_is_first_touch_and_frame_is_deterministic` |
| SIM-26-16 | `test_fermentation_ui_models::test_refresh_revision_changes_only_on_new_publication`; `test_device_ui_contracts::test_touch_and_web_session_policies_remain_separate` |
| SIM-26-17 | `test_local_touch_ui::test_pin_model_is_masked_and_owner_states_are_display_only` |
| SIM-26-18 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries`; `test_device_ui_contracts::test_expired_session_activity_cannot_resurrect_or_move_backwards` |
| SIM-26-19 | `test_device_ui_contracts::test_touch_and_web_session_policies_remain_separate` |
| SIM-26-20 | `test_run_persistence_coordinator::test_r1_time_pending_is_ram_only_and_rechecks_same_revision` (existing-owner); `test_local_touch_ui::test_sim_26_message_sensor_and_recovery_actions` |
| SIM-26-21 | `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths` (Recovery-Seite bei `FallbackSelectionRequired`: Slot `ResumeFallback` vorhanden, Druck liefert den `resumeFallback`-Intent); `test_actuation_interlock::test_fallback_pending_never_allows_before_recovery_apply` (existing-owner; Gate bleibt vor dem Recovery-Apply `Unresolved`/`RunPersistenceUntrusted`, nie `Allowed`). Kein dedizierter Test fuer "nur diese Aktion" und "Back/Home/Quittieren mutieren nichts" (siehe Hinweis zu Issue #188 B) |
| SIM-26-22 | `test_boot_classification::test_all_load_outcomes_map_to_the_r1_boot_classification` (existing-owner); `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths` |
| SIM-26-23 | `test_actuation_interlock::test_recovery_evaluation_actuation_is_blocked` (existing-owner); `test_actuation_interlock::test_fallback_selection_required_never_allows_even_with_complete_evidence` (existing-owner) |
| SIM-26-24 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries`; `test_device_ui_contracts::test_shell_has_exactly_four_slots_and_home_back_hierarchy` |
| SIM-26-25 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries` (`SimulatedDeviceShellFrame::splash`) |
| SIM-26-26 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries`; `test_device_ui_contracts::test_text_resolver_uses_active_then_english_then_visible_key` |
| SIM-26-27 | `test_fermentation_ui_models::test_refresh_revision_changes_only_on_new_publication`; `test_fermentation_ui_commands::test_canonical_validation_precedes_ui_confirmation` |
| SIM-26-28 | `test_fermentation_ui_commands::test_canonical_validation_precedes_ui_confirmation`; `test_run_commands::test_apply_run_command_staleness_regression_for_sensor_selection_and_other_commands` (existing-owner) |
| SIM-26-29 | `test_local_touch_ui::test_sim_26_navigation_and_non_command_slots`; `test_fermentation_ui_commands::test_ui_payloads_are_intents_and_not_owning_evidence` |
| SIM-26-30 | `test_fermentation_ui_models::test_projector_home_modes_follow_lifecycle_and_process_matrix`; `test_process_state_machine::test_boot_service_recovery_and_completion_topology_is_explicit` (existing-owner) |
| SIM-26-31 | `test_fermentation_ui_commands::test_product_inserted_decision_uses_state_revision_without_apply`; `test_process_state_machine::test_product_confirmation_starts_target_reach` (existing-owner) |
| SIM-26-32 | `test_fermentation_ui_commands::test_proposed_decision_is_not_reported_as_applied`; `test_run_persistence_coordinator::test_stale_invalid_and_time_mismatched_transitions_write_nothing` (existing-owner) |
| SIM-26-33 | `test_fermentation_ui_commands::test_product_inserted_decision_uses_state_revision_without_apply` |
| SIM-26-34 | `test_run_commands::test_processed_command_ids_form_a_bounded_rolling_window` (existing-owner); `test_run_persistence_coordinator::test_unknown_outcome_is_resolved_by_exact_readback_and_duplicate_is_safe` (existing-owner) |
| SIM-26-35 | `TRACE: rg -n 'RunPersistenceCoordinator' lib/fermentation_app/src/fermentation_touch_workspace.*` (zero matches); `python3 scripts/check_architecture_boundaries.py` |
| SIM-26-36 | `test_fermentation_ui_commands::test_proposed_decision_is_not_reported_as_applied`; `test_fermentation_ui_commands::test_command_result_preserves_typed_app_details` |
| SIM-26-37 | `test_run_commands::test_manual_start_summary_is_available_before_confirmation_but_never_masks_rejections` (existing-owner); `test_run_persistence_coordinator::test_manual_run_qualification_reaches_holding_via_application_path` (existing-owner) |
| SIM-26-38 | `test_run_commands::test_manual_timed_uses_timed_path_and_fixed_manual_sensor_semantics` (existing-owner); `test_local_touch_ui::test_sim_26_manual_and_program_consumer_paths` |
| SIM-26-39 | `test_fermentation_ui_editing::test_numeric_edit_model_keeps_actions_transient` |
| SIM-26-40 | `test_fermentation_ui_editing::test_text_edit_model_has_mode_and_commit_without_validation` |
| SIM-26-41 | `test_fermentation_ui_editing::test_program_list_and_mutations_use_catalog_ownership`; `test_configuration_service::test_program_editor_consumes_the_opening_catalog_revision` |
| SIM-26-42 | `test_fermentation_ui_editing::test_program_list_and_mutations_use_catalog_ownership`; `test_local_touch_ui::test_sim_26_program_editor_actions_are_real_requests` |
| SIM-26-43 | `test_local_touch_ui::test_sim_26_program_editor_actions_are_real_requests`; `test_local_touch_ui::test_sim_26_program_delete_owner_usage_gate`; `test_local_touch_ui::test_sim_26_standard_delete_uses_two_confirmations`; `test_configuration_service::test_program_delete_in_use_is_rejected_before_preview`; `test_fermentation_ui_editing::test_program_list_and_mutations_use_catalog_ownership` |
| SIM-26-44 | `test_configuration_service::test_program_catalog_expected_revision_is_checked_under_preview_lock`; `test_configuration_service::test_program_editor_consumes_the_opening_catalog_revision` |
| SIM-26-45 | `test_local_touch_ui::test_pin_model_is_masked_and_owner_states_are_display_only`; `test_fermentation_ui_models::test_projector_home_modes_follow_lifecycle_and_process_matrix` |
| SIM-26-46 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries`; `test_device_ui_contracts::test_touch_and_web_session_policies_remain_separate`; `test_actuation_interlock::test_fresh_start_stays_unresolved_until_new_run_is_applied` (existing-owner) |
| SIM-26-47 | `test_local_touch_ui::test_sim_26_workspace_action_matrix_and_owner_paths`; `test_boot_classification::test_fallback_recovered_requires_explicit_selection` (existing-owner) |
| SIM-26-48 | `test_fermentation_ui_commands::test_product_inserted_decision_uses_state_revision_without_apply`; `test_run_persistence_coordinator::test_stale_invalid_and_time_mismatched_transitions_write_nothing` (existing-owner) |
| SIM-26-49 | `test_fermentation_ui_commands::test_command_result_preserves_typed_app_details`; `test_fermentation_ui_commands::test_proposed_decision_is_not_reported_as_applied` |
| SIM-26-50 | `test_fermentation_ui_commands::test_product_inserted_decision_uses_state_revision_without_apply`; `test_run_persistence_coordinator::test_stale_invalid_and_time_mismatched_transitions_write_nothing` (existing-owner) |
| SIM-26-51 | `test_run_persistence_coordinator::test_unknown_outcome_is_resolved_by_exact_readback_and_duplicate_is_safe`; `test_actuation_interlock::test_fresh_start_commit_failure_never_allows` (existing-owner) |
| SIM-26-52 | `test_issue144_run_identity::test_application_prepares_every_envelope_action_with_one_identity` (existing-owner); `test_local_touch_ui::test_sim_26_manual_and_program_consumer_paths` |
| SIM-26-53 | `test_issue144_run_identity::test_catalog_revision_maps_to_neutral_run_provenance_without_truncation` (existing-owner); `test_run_commands::test_program_start_sensor_matrix_covers_all_eleven_rows` (existing-owner) |
| SIM-26-54 | `test_fermentation_ui_editing::test_user_program_id_allocation_is_deterministic_and_non_overwriting`; `test_fermentation_ui_editing::test_program_list_and_mutations_use_catalog_ownership` |
| SIM-26-55 | `test_fermentation_ui_editing::test_numeric_edit_model_keeps_actions_transient`; `test_fermentation_ui_editing::test_text_edit_model_has_mode_and_commit_without_validation` |
| SIM-26-56 | `test_local_touch_ui::test_sim_26_shell_locale_and_service_boundaries`; `test_local_touch_ui::test_pin_model_is_masked_and_owner_states_are_display_only`; `test_device_ui_contracts::test_touch_and_web_session_policies_remain_separate` |
| SIM-26-57 | `test_local_touch_ui::test_sim_26_manual_and_program_consumer_paths`; `test_fermentation_ui_commands::test_manual_timed_ui_intent_uses_the_merged_application_contract` (existing-owner) |
| SIM-26-58 | `test_configuration_service::test_program_editor_consumes_the_opening_catalog_revision` |
| SIM-26-59 | `test_fermentation_ui_models::test_projector_home_modes_follow_lifecycle_and_process_matrix`; `test_fermentation_ui_models::test_projector_marks_recovery_home_from_canonical_disposition` |
| SIM-26-60 | `test_fermentation_ui_commands::test_command_result_preserves_typed_app_details` |
| SIM-26-61 | `test_issue144_run_identity::test_application_composes_all_run_identities_at_one_boundary` (existing-owner); `test_fermentation_ui_commands::test_ui_payloads_are_intents_and_not_owning_evidence` |
| SIM-26-62 | `test_configuration_service::test_ui_configuration_confirmation_uses_current_owning_basis`; `test_fermentation_ui_commands::test_command_result_preserves_typed_app_details` |
| SIM-26-63 | `test_configuration_service::test_program_catalog_expected_revision_is_checked_under_preview_lock`; `test_configuration_service::test_persistent_failure_causes_remain_distinct` |
| SIM-26-64 | `test_configuration_service::test_confirmed_preview_commits_root_then_publishes_runtime`; `test_fermentation_ui_commands::test_command_result_preserves_typed_app_details` |
| SIM-26-65 | `test_actuation_interlock::test_fallback_pending_never_allows_before_recovery_apply` (existing-owner); `test_actuation_interlock::test_fallback_selection_required_never_allows_even_with_complete_evidence` (existing-owner). Beide pruefen die Gate-Ebene (nie `Allowed`); kein dedizierter Test fuer "`RecoveryPending` aus `resumeFallback()` bleibt `DecisionOnly`" (siehe Hinweis zu Issue #188 B) |
| SIM-26-66 | `test_local_touch_ui::test_sim_26_manual_and_program_consumer_paths`; `test_fermentation_ui_commands::test_manual_timed_ui_intent_uses_the_merged_application_contract` (existing-owner) |
| SIM-26-67 | `test_fermentation_ui_commands::test_manual_timed_ui_intent_uses_the_merged_application_contract`; `test_run_commands::test_manual_timed_rejects_invalid_values_without_starting` (existing-owner) |
| SIM-26-68 | `test_issue144_run_identity::test_application_prepares_manual_timed_with_shared_identity` (existing-owner); `test_fermentation_ui_commands::test_manual_timed_ui_intent_uses_the_merged_application_contract` |
| SIM-26-69 | `test_fermentation_ui_commands::test_canonical_validation_precedes_ui_confirmation`; `test_fermentation_ui_commands::test_manual_timed_ui_intent_uses_the_merged_application_contract` |
| SIM-26-70 | `test_run_commands::test_program_start_sensor_matrix_covers_all_eleven_rows`; `test_control_context::test_invalid_run_sensor_mode_does_not_fallback_to_air` (existing-owner) |
| SIM-26-71 | `test_run_persistence_coordinator::test_orchestrator_fresh_start_uses_existing_command_commit_boundary`; `test_run_persistence_coordinator::test_fresh_start_bridge_write_error_and_unresolved_unknown_never_allow` (existing-owner) |
| SIM-26-72 | `test_run_checkpoint_codec::test_schema_five_round_trips_manual_timed_without_catalog_provenance` (existing-owner); `test_run_checkpoint_codec::test_manual_snapshot_and_runtime_shape_must_be_canonical` (existing-owner) |
| SIM-26-73 | `test_run_persistence_coordinator::test_manual_timed_restore_resume_uses_fail_closed_sensor_gate` (existing-owner); `test_run_persistence_coordinator::test_r1_time_pending_is_ram_only_and_rechecks_same_revision` (existing-owner) |

#### Issue #172 – PR B Application-Owner (S5, S6)

Neue native Nachweise fuer die owning Application-Pfade der lokalen Touch-UI.
Die UI liefert nur Intent und erwartete Revision; Entscheidung und Persistenz
bleiben bei den bestehenden Runtime-/Persistence-Ownern. Hardware fuer S5 ist
`NOT_APPLICABLE`, solange der Produktbuild `WaitingForProduct` ohne #30/#35
nicht real erzeugt.

| ID | Nachweis |
|---|---|
| SIM-172-S5-01 | Ohne Runtime-/Persistence-Kontext liefert `confirmProductInserted()` fail-closed `ContextMissing`: `test_press_dispatcher::test_product_inserted_without_runtime_context_is_context_missing`; `test_press_dispatcher::test_dispatch_transition_action_without_context_is_decision_only`. |
| SIM-172-S5-02 | `WaitingForProduct` wird ueber `decideProcessTransition(ProductInsertedConfirmed)` und `persistTransition()` zu `ReachingTarget` und persistiert (Head aendert sich): `test_press_dispatcher::test_product_inserted_waiting_for_product_reaches_target_and_persists`; Dispatcher-Pfad `test_press_dispatcher::test_dispatch_transition_action_reaches_the_owning_application`. |
| SIM-172-S5-03 | Falscher Zustand und veraltete `transitionSequence` werden ohne Zustands- und Persistenzaenderung abgelehnt: `test_press_dispatcher::test_product_inserted_in_wrong_state_is_rejected_without_change`; `test_press_dispatcher::test_product_inserted_stale_sequence_is_rejected_without_change`. |
| SIM-172-S5-04 | Persistenzfehler ist fail-closed (Zustand unveraendert, erneuter Versuch moeglich) und ein wiederholter Press wird abgewiesen: `test_press_dispatcher::test_product_inserted_persistence_failure_is_fail_closed_and_retryable`; `test_press_dispatcher::test_product_inserted_repeated_press_is_rejected`. |
| SIM-172-S6-01 | F14: ein von `applyProgramEditPreview()` erzeugtes Preview ist bestaetigbar und nach Reload aus dem Store sichtbar (kanonische Wire-Werte `LocalDisplay=2`, `NormalEdit=1`, `StandardProgramReset=6`): `test_configuration_service::test_program_edit_preview_confirms_and_reloads_from_the_store`. |
| SIM-172-S6-02 | Copy, New, Delete, Uninstall (mit Bestaetigung) und Reset laufen ueber `FermentationApplication::applyProgramEdit()` bis zur Aktivierung; Werkprogramme sind nicht loeschbar: `test_press_dispatcher::test_program_copy_and_new_create_user_programs`; `test_press_dispatcher::test_program_delete_removes_user_program_but_never_a_factory_program`; `test_press_dispatcher::test_program_uninstall_needs_confirmation_and_reset_restores_factory`. |
| SIM-172-S6-03 | `Edit`, `Reset`, `Uninstall` und `Delete` eines aktiven Programms werden vor dem Preview blockiert (`NotAllowed`, Usage-Evidence aus dem Run-State); `Copy` und `New` bleiben moeglich, der laufende Run-Snapshot bleibt unveraendert, es bleibt kein Preview-Slot belegt: `test_press_dispatcher::test_program_edit_of_the_active_program_is_blocked_before_preview`; `test_press_dispatcher::test_program_edit_and_reset_of_the_active_program_are_blocked`. |
| SIM-172-S6-04 | Veraltete oder fehlende `ProgramCatalogRevision` und fehlende `UserConfigurationRevision` ergeben `StateChanged` ohne Aenderung; eine veraltete `UserConfigurationRevision` des gesehenen Snapshots wird bei der Bestaetigung abgelehnt (die aktuelle Runtime-Revision wird nicht eingesetzt): `test_press_dispatcher::test_program_edit_from_a_stale_user_configuration_snapshot_is_rejected`; `test_press_dispatcher::test_program_edit_without_expected_revisions_is_fail_closed`; Capacity wird als `InvalidCandidate` gemeldet und ist nach Delete wiederherstellbar; ohne Run-State/Service fail-closed: `test_press_dispatcher::test_program_edit_with_stale_catalog_revision_is_rejected`; `test_press_dispatcher::test_program_capacity_is_reported_and_recoverable`; `test_press_dispatcher::test_program_edit_without_run_state_or_service_is_fail_closed`. |
| SIM-172-S6-05 | Persistenz ueber Neustart und Dispatcher-Pfad (`programEdit` erreicht den Owner, ohne Katalogrevision im Snapshot keine Aenderung): `test_press_dispatcher::test_program_edit_persists_across_a_restart`; `test_press_dispatcher::test_dispatch_program_edit_reaches_the_owning_application`. |
| SIM-172-D5-01 | Die neuen Application-Entries `confirmProductInserted()` und `applyProgramEdit()` warten auf den gemeinsamen `ApplicationCallSerializer` und setzen nach Freigabe fort: `test_press_dispatcher::test_confirm_product_inserted_waits_for_the_application_gate`; `test_press_dispatcher::test_apply_program_edit_waits_for_the_application_gate`. |

#### Issue #172 – PR A, C und D lokale Touch-UI (S1–S4, S7–S10)

Native Nachweise der funktional vervollstaendigten lokalen Touch-UI. Die UI
liefert nur Intent und erwartete Revision; Validierung, Entscheidung und
Persistenz bleiben bei den bestehenden Ownern. Alle Zeilen sind native
Software-Nachweise; Hardware (Display/Touch, Sprachwechsel mit Neustart,
Programmverwaltung, Ressourcenlogs, 30-/34-px-Tastengroessen und Labelbreiten)
ist fuer PR C/D `NOT_RUN` bis zur konsolidierten Abnahme.
`ACTUATOR_RELEASE=NO`.

| ID | Nachweis |
|---|---|
| SIM-172-S1-01 | Programm-/Meldungslisten waehlen die Zeile des sichtbaren Fensters; nicht startbare Programme sind mit Grund waehlbar ohne Start; Zeilen sind 40-px-Touchzeilen mit exakten Hitzonen und stationaer ohne Allokation: `test_local_touch_ui::test_program_list_cell_selects_the_row_of_the_visible_window`; `test_local_touch_ui::test_unstartable_program_is_selectable_with_reason_and_no_start`; `test_local_touch_ui::test_message_list_cell_selects_the_canonical_message_id`; `test_local_touch_ui::test_waiting_home_opens_the_canonical_decision_message_not_an_earlier_one`; `test_renderer_boundary::test_program_list_rows_are_40px_touch_rows_with_exact_hit_zones`; `test_ui_steady_state_allocations::test_program_list_page_steady_state_allocates_nothing_and_rows_redraw`. |
| SIM-172-S3-01 | Sprachwahl laeuft ueber den Owner (`applyDisplayLanguage`): Commit aendert die Revision, ueberlebt einen Neustart, ein abgelehnter Wechsel ist sichtbar und wird durch einen Erfolg geloescht: `test_display_language_application::test_commit_activates_the_language_and_changes_the_revision`; `test_display_language_application::test_language_persists_across_a_restart`; `test_press_dispatcher::test_language_row_press_reaches_the_owning_configuration_commit`; `test_press_dispatcher::test_refused_language_change_is_visible_and_cleared_by_a_success`; `test_renderer_boundary::test_language_page_rows_show_endonyms_mark_the_active_language_and_hit`. |
| SIM-172-S4-01 | Lokalzeit im Header und auf der Zeitseite kommt aus dem Lokalzeit-Owner (#178); ohne vertrauenswuerdiges UTC oder Zonenregel zeigt die Anzeige keine Zeit; Hitzonen ueberlappen nicht; stationaer ohne Allokation: `test_local_time::test_zurich_reference_vectors_including_dst_boundaries`; `test_renderer_boundary::test_clock_text_dash_without_trusted_utc_even_with_a_zone_rule`; `test_renderer_boundary::test_header_clock_hit_zone_edges_do_not_overlap_network_or_language`; `test_renderer_boundary::test_header_clock_page_shows_trust_zone_and_local_time`; `test_ui_steady_state_allocations::test_clock_page_steady_state_and_local_time_path_allocate_nothing`. |
| SIM-172-S7-01 | Read-only Inhaltsseiten sind begrenzt, deterministisch, ueberlappungsfrei und stationaer ohne Allokation; Service bietet die Zeile `Sensoren` statt des frueheren Hinweises `zurueckgestellt (#28)` (Issue #28, PR #239, `SIM-28-S1-*`) (die Diagnose-Seite ist seit Issue #28 D1 eine lesende Inhaltsseite, `SIM-28-D1-*`) (die PIN-Seite ist seit Issue #188 A eine Eingabeseite, `SIM-188-A07`); eine Recovery-Zeitkorrektur wird nie angeboten: `test_renderer_boundary::test_content_pages_are_bounded_deterministic_and_do_not_overlap`; `test_renderer_boundary::test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason`; `test_local_touch_ui::test_recovery_time_correction_is_never_offered_even_with_a_staged_value`; `test_ui_steady_state_allocations::test_s7_content_pages_steady_state_allocate_nothing`. |
| SIM-172-S8-01 | Startwerte werden ueber den Ziffernblock nur als fluechtiger Kandidat des naechsten Laufs gesetzt; Sensorwahl folgt der strukturellen Startmatrix und der gespeicherten `SensorPreference`; Zuruecksetzen nur bei geaendertem Kandidaten; Ziffernblock-Hitzonen exakt: `test_local_touch_ui::test_start_value_keypad_edit_sets_only_the_next_run_candidate`; `test_local_touch_ui::test_sensor_cycle_follows_the_structural_start_matrix`; `test_local_touch_ui::test_reset_start_values_is_offered_only_for_a_changed_candidate`; `test_issue144_run_identity::test_program_start_requested_sensor_mode_follows_stored_preference`; `test_fermentation_ui_editing::test_keypad_key_sequences_commit_the_edited_value`; `test_renderer_boundary::test_value_edit_page_shows_the_candidate_and_a_keypad_with_exact_zones`. |
| SIM-172-S9-01 | Manueller Start und Kuehlplaene sind auf jeder Oberflaeche `Unavailable`, solange kein Owner technischer Laufgrenzen existiert (O5, #34/#35); die Anwendung verbraucht dabei keine Identitaet: `test_issue144_run_identity::test_manual_run_and_cooling_requests_are_unavailable_on_every_surface`; `test_press_dispatcher::test_manual_start_has_no_path_without_an_owner_of_the_run_limits`; `test_web_application_routes::test_handler_refuses_manual_runs_and_cooling_plans_without_a_limits_owner`. |
| SIM-172-S10-01 | Einstellungen in fester Reihenfolge inkl. Service als lokalisiertes Textlabel `Service (PIN)`; der im Lauf deaktivierte Geraetename nennt seinen Grund, `Service (PIN)` ist immer ein Ziel ohne Sperrgrund (Issue #188 A, `SIM-188-A01`); Standby-Slot 3 oeffnet Einstellungen: `test_local_touch_ui::test_settings_rows_are_in_the_decided_order_and_open_their_pages`; `test_local_touch_ui::test_standby_slot_three_opens_settings_and_service_lives_below_it`; `test_renderer_boundary::test_settings_page_draws_the_rows_in_the_decided_order`; `test_renderer_boundary::test_settings_disabled_rows_show_their_reason`. |
| SIM-172-S10-02 | Geraetename ueber `applyUserSettings`: Owner-Regeln und Byte-Limit, Persistenz ueber Neustart, aktiver Lauf blockiert die Aenderung in der Application: `test_press_dispatcher::test_device_name_commit_reaches_the_owner_and_an_active_run_refuses_it`; `test_user_settings_application::test_an_active_run_blocks_the_change_in_the_application`; `test_user_settings_application::test_the_name_persists_across_a_restart`; `test_local_touch_ui::test_keyboard_follows_the_owning_text_rules_and_byte_limit`. |
| SIM-172-S10-03 | Programmeditor: Kandidat ist fluechtig und nutzt dieselben Programmregeln wie der Validator; Speichern macht den Editor erst nach akzeptiertem Owner-Ergebnis sauber, ein abgelehnter Save behaelt Kandidat und `ConfirmDiscard`; Verwerfen ist ein expliziter Slot; die Tastatur zeigt die Route ihres Aufrufers: `test_local_touch_ui::test_program_editor_numeric_fields_use_the_program_validator`; `test_program_models::test_unexpected_value_rules_are_shared_by_validator_and_editor`; `test_local_touch_ui::test_program_save_marks_the_editor_clean_only_after_the_owner_accepts`; `test_press_dispatcher::test_program_save_outcome_decides_whether_the_editor_is_clean`; `test_local_touch_ui::test_program_editor_discard_is_an_explicit_slot_and_drops_the_candidate`; `test_local_touch_ui::test_text_edit_route_follows_the_program_editor_caller`. |
| SIM-172-S10-04 | Tastatur-, Editor- und (seit Issue #188 A) PIN-Seiten sind begrenzt und ueberlappungsfrei, Tastenhoehe 34 px, stationaer ohne Allokation: `test_renderer_boundary::test_s10_pages_are_bounded_deterministic_and_do_not_overlap`; `test_renderer_boundary::test_keyboard_page_draws_the_mode_keys_and_has_exact_34px_hit_rows`; `test_ui_steady_state_allocations::test_settings_page_adopts_the_device_name_and_is_a_steady_state`; `test_ui_steady_state_allocations::test_keyboard_held_key_redraws_once_per_target`. |

#### Issue #30 – DS18B20-Softwarepfad (C1–C3, nativ und Build)

Native Simulationen mit Fake-Bus und virtueller Zeit sowie ESP-IDF-Buildnachweise
fuer den hardwareunabhaengigen Softwareumfang von Issue #30. Sie sind **kein**
Hardwarenachweis: Die `HW-30-*`-Eintraege unten gehoeren zum Hardware-Folgeissue
(#190) und sind getrennte Hardware-Nachweise mit den dort einzeln dokumentierten
`PASS`/`PARTIAL`/`NOT_RUN`-Staenden. Die Plattform kennt nur technische Kanaele; Rollen
liegen in `fermentation_app` (ADR-013).

| ID | Nachweis |
|---|---|
| SIM-30-01 | Ungebunden/ungueltig ist fail-closed: leere, unvollstaendige, Null-/Doppel-ROM-Bindung liefert nie `Ok` und keine Identitaet; ohne Datensatz bleibt die Engine ungebunden, mit Datensatz folgt die Rollenabbildung ueber die Kanaele: `test_ds18b20_sampling::test_unbound_expected_rom_channels_never_ok_and_have_no_identity`; `test_ds18b20_sampling::test_invalid_bindings_stay_unbound`; `test_sensor_commissioning::test_engine_is_fail_closed_without_record_and_bound_through_the_mapping`. |
| SIM-30-02 | Bindung am Mehrteilnehmerbus: erstes `Ok` nur nach bestaetigter Bindung, 12 Bit genau einmal, Zuordnung nach ROM statt Enumerationsreihenfolge, fehlendes ROM betrifft nur seinen Kanal, unbekanntes Zusatz-ROM bzw. mehr als vier Teilnehmer = `BindingConflict`: `test_ds18b20_sampling::test_first_ok_after_verified_binding_fresh_conversion_and_resolution`; `test_ds18b20_sampling::test_channel_mapping_follows_rom_not_enumeration_order`; `test_ds18b20_sampling::test_missing_expected_rom_affects_only_its_channel`; `test_ds18b20_sampling::test_unknown_extra_rom_is_binding_conflict_for_both_channels`; `test_ds18b20_sampling::test_more_than_four_devices_is_a_binding_conflict`. |
| SIM-30-03 | Typisierte Fehler: Bus-/Presence-/CRC-/85-°C-/Konvertierungsfehler werden abgebildet, Einzelsensorfehler wirken nur auf den eigenen Kanal, ein Busfehler trifft nur seinen Bus: `test_ds18b20_sampling::test_bus_wide_failures_hit_both_expected_rom_channels`; `test_ds18b20_sampling::test_single_sensor_faults_do_not_affect_the_other_channel`; `test_ds18b20_sampling::test_power_on_value_is_never_a_measurement`; `test_ds18b20_sampling::test_start_conversion_and_set_resolution_failures_are_typed`; `test_ds18b20_sampling::test_bus_faults_are_independent_between_the_two_buses`. |
| SIM-30-04 | Einzelgeraet-Bus (Produktfuehler): 0/1/2/>4 Geraete, Entfernen und Wiederkehr mit erneutem 12-Bit-Setzen, ROM-Wechsel meldet die neue Identitaet: `test_ds18b20_sampling::test_single_device_bus_zero_one_two_and_overflow`; `test_ds18b20_sampling::test_single_device_absence_keeps_last_seen_rom_and_recovers`; `test_ds18b20_sampling::test_single_device_rom_change_reports_the_new_identity`. |
| SIM-30-05 | Takt und Frische: 2-s-Zyklus, gemeinsame Wartezeit, kein Lesen ohne frische Konvertierung, monotone Zeitstempel, kein Zyklus-Burst nach spaetem Scheduling, nie gesteppt/Task-Stillstand = fail-closed: `test_ds18b20_sampling::test_cycle_timing_freshness_and_monotonic_timestamps`; `test_ds18b20_sampling::test_late_scheduling_does_not_burst_cycles`; `test_ds18b20_sampling::test_engine_never_stepped_is_fail_closed_and_invalid_channel_is_missing`; `test_ds18b20_sampling::test_channel_source_returns_the_engine_reading`; `test_ds18b20_sampling::test_task_stall_leaves_a_non_valid_pipeline_state`. |
| SIM-30-06 | Identitaet bei Nicht-Ok-Proben gegen die echte `SensorQualityPipeline` (Plan 4b), verglichen mit einer von Hand gebauten Referenzfolge: `Ok(A)->Luecke->Ok(B)` setzt den Filter zurueck und uebernimmt weder A-Filter noch A-Offset, `Ok(A)->Luecke->Ok(A)` bleibt kontinuierlich (Luecke = abwesend/Busfehler/CRC/Mehrfachgeraet): `test_ds18b20_sampling::test_ok_a_gap_ok_b_resets_filter_for_every_gap_kind`; `test_ds18b20_sampling::test_ok_a_gap_ok_a_keeps_filter_history_and_offset`; `test_ds18b20_sampling::test_boot_missing_without_history_then_first_sensor_is_normal_start`; `test_ds18b20_sampling::test_non_ok_readings_never_lose_the_known_identity`. |
| SIM-30-07 | Datensatzmodell, Kalibrierung je ROM, Kanalabbildung und Kommando-Parser inkl. 1-Wire-ROM-CRC-Pruefung (manipulierte CRC wird in Datensatz, Codec und Kanalbindung fail-closed abgelehnt): `test_sensor_commissioning::test_model_validation_covers_every_invalid_shape`; `test_sensor_commissioning::test_rom_crc_check_matches_the_dallas_reference`; `test_sensor_commissioning::test_calibration_lookup_is_per_rom_and_unknown_rom_has_none`; `test_sensor_commissioning::test_record_maps_roles_to_technical_channels_and_invalid_stays_unbound`; `test_sensor_commissioning::test_parser_accepts_exact_commands_only`; `test_sensor_commissioning::test_command_application_builds_valid_records_only`. |
| SIM-30-08 | Persistenz Schema 3: Roundtrip/Strenge/Kanonikform, Schema-1/2-Migration und Referenzpruefung, Kapazitaet 179 B, Neustart-Persistenz: `test_configuration_codecs::test_service_configuration_schema_three_sensor_section_round_trips`; `test_configuration_codecs::test_service_configuration_schema_three_sensor_section_is_strict`; `test_configuration_codecs::test_service_configuration_schema_two_decodes_and_keeps_its_canonical_form`; `test_configuration_graph_codecs::test_manifest_rejects_inconsistent_wire_metadata_and_reference_contracts`; `test_configuration_graph_store::test_v2_service_record_survives_validation_and_changes_until_v3_write`; `test_sensor_commissioning::test_record_persists_across_a_restart`. |
| SIM-30-09 | Application-Owner `applySensorCommissioning`: gueltiger Commit, NoChange, Loeschen, ungueltige Datensaetze ohne Preview, fehlende/veraltete Revision, aktiver Lauf, nicht gestartete Application, Anwendungsgate: `test_sensor_commissioning::test_application_starts_unbound_and_commits_a_valid_record`; `test_sensor_commissioning::test_application_rejects_invalid_records_without_a_preview`; `test_sensor_commissioning::test_application_missing_and_stale_revisions_are_rejected`; `test_sensor_commissioning::test_application_refuses_changes_while_a_run_is_active`; `test_sensor_commissioning::test_not_started_application_has_no_record_and_refuses`; `test_sensor_commissioning::test_apply_sensor_commissioning_waits_for_the_application_gate`. |
| SIM-30-10 | ADR-013-Rollenneutralitaet der DS18B20-Plattform-/Adapter-/Testsupport-Dateien und Komponentenvertrag: `TRACE: python3 scripts/check_architecture_boundaries.py` und `--selftest`; Builds `python3 scripts/build_esp_idf_profiles.py bringup` und `release` sowie `python3 scripts/build_issue30_sensor_commissioning.py` (Harness nur im Bring-up, im Release-Image keine Harness-Symbole). |
| HW-30-01 | `PARTIAL` (H1, Probe-Image Source `e0da8ae`, 2026-11-19, `docs/audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md`): drei reale Sensoren, ROMs erfasst (`ds18b20 report`), Entfernen/Anstecken jedes Sensors (M3/M4) und Neustart (M5) `PASS`. `NOT_RUN`: Aufloesung 9–12 Bit gezielt, reale CRC-Fehler (keine aufgetreten), Konvertierung ohne Pause der Hauptschleife nur indirekt ueber Heartbeat (max. 1343 ms). |
| HW-30-02 | `PASS` (H2, reduzierter Ownerumfang, Probe-Image `e0da8ae`, `docs/audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md`): Zielverdrahtung (GPIO32 2 ROMs, GPIO33 1 ROM), Messreihe ca. 10,3 min mit 308 Zyklen je Sensor, alle `Ok`, Zykluszeit Median 2000 ms, keine eingefrorenen Werte, kein CRC-/Busfehler; M1–M6 aus `docs/tasks/issue-190-ds18b20-bringup-plan.md` Rev. 3 (Plan-SHA `c47e3cce50e69d855ab9a456f23e1ccdf65e8d0f`) durchgefuehrt. Ownerentscheid: kein pauschales Soll von 1000 Zyklen/10 Neustarts; die historische Fassung in Plan #30 bleibt unveraendert. `NOT_RUN`: Reset waehrend Konvertierung, 1000 Zyklen, 10 Neustarts (nicht mehr gefordert). |
| HW-30-03 | `PARTIAL` (H3/H4, `docs/audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md`): Stack-HWM 4768 B frei bei 6144 B Probe-Stack (Bedarf ca. 1376 B), Heap-/Blockwerte und Heartbeat unter Probe-Budget gemessen; Taskstart-Heap-Delta nicht isoliert (`NOT_PROVEN`); Ownerfreigabe Produktbudget `{stackBytes=4096, priority=2, coreId=1}` (C3) und `kApprovedDs18b20TaskBudget` gesetzt, Builds `bringup`/`release` `PASS`. Release-Image mit 4096 B (Source `c782156`, SHA-256 `cad364c0…d6db`) geflasht, `sampler: started`, 150 s ohne Panic/WDT, Heartbeat max. 1010 ms (Release-Test, Evidence-Abschnitt "Release-Test"). `NOT_RUN`/`NOT_PROVEN`: Stack-HWM des Tasks im Release (keine Ausgabe), `CrcFault`/`BusFault`-Stackpfade, RMT-Messung, Blockierzeit, Bestaetigung/Austausch `onewire_bus` 1.1.2 und Konvertierungsvariante (H4). **Nachtrag 2026-11-20 (C2, DEV-Harness-Image `93c750db…`, Source `63cddd3`, Produktbudget 4096/2/1):** Stack-HWM 2728–2792 B frei unter dem Produktbudget, Heartbeat max. 1108 ms, kein Panic/WDT; Status bleibt `PARTIAL` (Fehlerpfade `CrcFault`/`BusFault` real `NOT_RUN`, Release ohne Ausgabe). |
| HW-30-04 | `PASS` (H5, `docs/audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md`): ROM-Erfassung `report` (air `A60000006C724828`, heatsink `F90000006C4C6228` auf GPIO32; product `CF0000006C415328` auf GPIO33), vorlaeufiges `bind` mit Neustart, Zuordnung ueber vom Owner eingestellte unterschiedliche Temperaturen bestaetigt, ROM-Liste nach Neustart identisch (M1/M5). `docs/OPEN_POINTS.md` nicht aktualisiert (**Nachtrag 2026-11-20:** die ROM-Liste ist dort inzwischen eingetragen). |
| HW-30-05 | `PARTIAL` (H6, `docs/audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md`): feste Sensoren einzeln abgezogen (`MissingSample` ohne Temperatur, keine Identitaetsvertauschung, Wiederkehr gleicher ROM), Produktfuehler im Stillstand abgezogen/angesteckt (M3/M4) `PASS`; reale Temperaturen je Kanal plausibel zu den Ownereinstellungen. `NOT_RUN`: Hot-Plug waehrend einer Konvertierung, Bus stoeren, Offset-Wirkung, Messwerte gegen ein Diagnosemodell/Referenz. |
| HW-30-06 | `PARTIAL` (H7, `docs/audits/ISSUE190_DS18B20_BRINGUP_EVIDENCE.md`): Probe-Image Source `e0da8ae8228c334c33bab52772fd9380796befe7` mit getrennten Aktoren, `logResources` vor/nach Taskstart, kein Panic/WDT; Release-Image Source `c782156dbb8afb1dcf2803da92373c2f1b059fdd` (SHA-256 `cad364c0a9e58024d71ace26f2d71a582e456a59c863d97d7159d7fdf6e1d6db`): Boot, Sampler gestartet, `logResources` (frei 34 400 B, groesster Block 25 600 B nach 120 s), kein Panic/WDT, NVS/`state_store` byteidentisch. `NOT_PROVEN`: geladene Bindung und frische Messwerte im Release (D3: keine Release-Ausgabe), Aktorentrennung fuer den Release-Flash nicht neu abgefragt; Fix Verification/Review des Release-Nachweises steht aus. **Nachtrag 2026-11-20 (C2, DEV-Harness-Image `93c750db…`, Source `63cddd3`, Produktbudget 4096/2/1):** Stack-HWM 2728–2792 B frei unter dem Produktbudget, Heartbeat max. 1108 ms, kein Panic/WDT; Status bleibt `PARTIAL` (Fehlerpfade `CrcFault`/`BusFault` real `NOT_RUN`, Release ohne Ausgabe). |

**Abschluss #190 (2026-11-20, PR #220):** `C1=DONE`, `C2=PASS`, `G2=CONSUMED`, `FLASH=DONE` (einmaliger
App-only-Flash, kein weiterer freigegeben), `ACTUATOR_RELEASE=NO`, `REAL_PELTIER_TEST=NOT_RUN`. DS18B20-Stackreserve
2728–2792 Byte frei bei 4096 Byte Stackbudget (DEV-Harness, integrierter #219-Stand). Die oben mit `PARTIAL`/`NOT_RUN`
ausgewiesenen Restpunkte sind in der Abnahmematrix
[`docs/audits/ISSUE190_CLOSURE_REPORT.md`](audits/ISSUE190_CLOSURE_REPORT.md) je Punkt als erfuellt, nicht mehr erforderlich
(Ownerentscheid, u. a. D4: keine realen CRC-/Busfehler-Injektionen fuer #190) oder anderweitig zugeordnet (#33–#37)
eingeordnet. Die historischen Zeilenstatus (`PARTIAL`/`NOT_RUN`) werden dadurch nicht in `PASS` umetikettiert; der
DEV-Sensorpfad ist kein Nachweis einer vollstaendig geprueften produktiven Regelung.

### Issue #32 – Onboard-MOSFET-Ausgaenge (Software, hardwarefrei)

Softwarenachweise fuer den rollenfreien Ausgangsadapter `EspIdfBinaryOutputSink`
und die SSOT-Ableitung. `Unconfirmed` bedeutet nur „kein aktiver GPIO-Zugriff“,
nicht nachgewiesen „Verbraucher AUS“. Die Hosttests laufen als Linux-Target-Projekt
`test/esp_idf_binary_output_sink_host` (ESP-IDF-CMock fuer `driver/gpio.h`, Ruby
erforderlich) und sind kein Teil von `scripts/run_pre_ready_gates.sh`.

| ID | Nachweis |
|---|---|
| SIM-32-01 | `Unconfirmed` fuehrt keine GPIO-Operation aus (weder `begin()` noch `setEnabled`); Konstruktor und Aufrufe vor `begin()` greifen nicht auf GPIO zu: `esp_idf_binary_output_sink_host::test_unconfirmed_never_touches_gpio`; `::test_constructor_and_enable_before_begin_do_not_touch_gpio`. |
| SIM-32-02 | `begin()` setzt zuerst den inaktiven Pegel, danach Ausgang ohne Pull-up/Pull-down; EIN/AUS-Pegelabbildung fuer `ActiveHigh`/`ActiveLow`: `::test_begin_active_high`; `::test_begin_active_low`; `::test_mapping_active_high`; `::test_mapping_active_low`. |
| SIM-32-03 | Fehlerpfade fail-closed: `gpio_config`-/Preset-Fehler, Schreibfehler bei EIN und bei AUS (Faulted-Verriegelung, einmaliger Inaktiv-Versuch, keine Reaktivierung; softwareseitiger Abschaltversuch, keine garantierte physische Abschaltung), ungueltiger Pin/ungueltige Polaritaet: `::test_config_failure_is_fail_closed`; `::test_preset_failure_is_fail_closed_without_config`; `::test_enable_write_failure_latches_fault_and_tries_inactive_once`; `::test_disable_write_failure_after_enable_tries_inactive_once_and_blocks`; `::test_invalid_pin_and_invalid_polarity_fail_closed`. |
| SIM-32-04 | Kanaltrennung: Instanzen mit verschiedenen Pins/Polaritaeten beeinflussen sich nicht: `::test_channels_are_independent`. |
| SIM-32-05 | SSOT-Ableitung: GPIO16/17/26/27 und Polaritaet aus `application_role`/`active_level` (alle vier `high` -> `ActiveHigh` per Ownerentscheidung identischer PCB-Kanaele; `TBD_HARDWARE` -> `Unconfirmed`, `low` -> `ActiveLow`, ungueltig/fehlend/doppelt/Rolle fehlt = Fehler), Reserve (GPIO27) erzeugt (`kReservePin`/`kReservePolarity`) und nur unverbunden auf AUS initialisiert: `TRACE: python3 scripts/generate_board_profile_header.py --selftest` und `--check`. |
| SIM-32-06 | Lesende Diagnose der berechneten Kettenergebnisse (#32 C1, Plan Rev. 2, [Evidence](audits/ISSUE32_C1_OBSERVATION_EVIDENCE.md)): `actuationObservation()` zeigt nur den im letzten Tick berechneten Stand (kein bestaetigter Ausgangszustand, `drv=unconfirmed`), `nullopt` ohne Kette/Tick, Produkt-Default vorhanden aber unkonfiguriert und nie erfolgreich, `ControlRequest` nur ueber Sequenzgleichheit, Interlock-Urteil getrennt vom eingeschraenkten Planner-Gate, Zustand nach Lebenszykluswechsel/Abbau/Neuaufbau, rein lesend und serialisiert, semantischer Wechselzaehler ohne Zeiten; Zeilen nur im periodischen 5-s-Statusblock (manuelle Statusanfrage ohne Diagnosezeile und ohne Zuruecksetzen der Deltazaehler), gemeinsame Identitaet beider Zeilen (`e=? t=?` ohne Beobachtung), Plan/Regler/Anforderung getrennt, Maximalfeldlaenge unter 256 B ohne stilles Abschneiden, Ausgaberate auf beiden Aufrufpfaden, Quellguards: `test_r1_control_chain_integration` (`test_t32_*`), `test_r1_trial_profile_and_commands` (`test_t32_*`). Reine Software-Diagnose: kein physischer Nachweis, `HW-R1-C1` bleibt `NOT_RUN`. |
| HW-32-04 | `PASS` (2026-11-19, Image `11da33b`, Evidence `docs/audits/ISSUE32_BOOT_DIAGNOSIS_EVIDENCE.md`): manueller Bring-up-only-HIGH=EIN-Test (`scripts/build_issue32_output_pulse.py`, UART `pulse out1`/`pulse out4`/`off`, ein 3-s-EIN/AUS-Zyklus je Pruefast, Rueckkehr auf LOW bei Timeout/Abbruch/Fehler) fuer OUT1/GPIO16 und OUT4/GPIO27 (Reservekanal-Hardwaretest, kein Nachweis fuer OUT2); OUT2/OUT3 per Ownerentscheidung Gleichheitsannahme ohne Einzeltest; Owner-beobachtet je ein Zyklus AUS -> EIN -> AUS an OUT1 und OUT4. |
| HW-32-05 | `PASS` (2026-11-19, Bring-up-Image PR-HEAD `234ce8c096914c5b0c5f74d1726fc9650d307c5d`, SHA-256 `5cf00469645570afa0f29980a5ab81ab02f92466f197ce30a1f6f49a53c83913`, Evidence `docs/audits/ISSUE32_BOOT_DIAGNOSIS_EVIDENCE.md` Abschnitt PR #216, Plan-SHA `f93afa4bd01f7856a0e654a5e3d766cfdeb07c5a`): realer Aussenluefter OUT2/GPIO17, ein manueller Bring-up-only-Puls `pulse out2` (UART), Log `ISSUE32_PULSE channel=out2 state=ON` → `state=OFF result=PASS reason=TIMEOUT_OFF` (~3,0 s); **Owner-beobachtet:** AUS → EIN (~3 s) → AUS, richtiger Verbraucher, Innenluefter (OUT1) blieb AUS; nach dem Boot beide Luefter AUS. G2 App-only-Flash (Hash/`verify-flash` PASS, kein Erase/NVS/State-Store, kein Backup). Nicht Teil des PASS: Boot/EN-Reset als eigener Nachweis (`HW-32-02`), Dauerlauf/Nachlauf (`HW-32-03`, erst nach #35/#90), Summer OUT3, Stromaufnahme. OUT1-Nachweis `HW-32-04` gilt laut Ownerangabe fuer den realen Innenluefter; der OUT4-Test belegt OUT2 nicht. |
| HW-32-01 | `NOT_RUN` (Hardware-Folgescope): Polaritaetsbestimmung je Kanal mit sicherer Einzel-/Ersatzlast; SSOT-Aenderung nur ueber eigenen Plan-/Owner-Gate-Scope. |
| HW-32-02 | `NOT_RUN`: Boot-/Reset-/Brownout-Verhalten vor und nach `app_main` mit sicherem Einzelverbraucher (haengt an `external_bias`, `TBD_BOARD_CIRCUIT`). |
| HW-32-03 | `NOT_RUN`: Kanal-/Verbraucherzuordnung Innenluefter, Aussenluefter, Summer; Aussenluefter-Nachlauf bei Sicherheitsabschaltung; Summertyp (aktiv/passiv), nichtblockierende Summermuster (offen, Ownerentscheid O3 = B). **Nachtrag 2026-11-20 (Ownerentscheid D7):** der Summerumfang (Typ, Muster, OUT3-Pulse, akustische Abnahme) ist `NOT_REQUIRED_R1 (Owner-Scopeentscheid)`, nicht `PASS`; Kanal-/Verbraucherzuordnung der Luefter und der Aussenluefter-Nachlauf bleiben offen und werden im integrierten Regelversuch nachgewiesen. |

### Issue #33 – BTS7960-H-Bruecke (Software, hardwarefrei)

Softwarenachweise fuer Portvertrag, Aussenluefter-Sperre, Brueckenlogik, ESP-Adapter und
SSOT-Ableitung. `true` aus `setEnabled` ist nur ein im betriebsbereiten Zustand
erfolgreich ausgefuehrter Befehl, keine Lueferdrehung oder Lastfunktion; „AUS“ ist ein
softwareseitiger Befehl, keine garantierte physische Abschaltung. Die Linux-CMock-
Hosttests (`test/esp_idf_*_host`, Ruby erforderlich) sind kein Teil von
`scripts/run_pre_ready_gates.sh`. R_IS/L_IS sind kein Testfall.

| ID | Nachweis |
|---|---|
| SIM-33-01 | Portvertrag `setEnabled -> bool` und Aussenluefter-Sperre: abgelehntes Aussenluefter-EIN gibt weder Heizen noch Kuehlen frei, ein laufender Peltier wird abgeschaltet, `Idle`/`Unknown`/ungueltig bleiben AUS; Mock-Ablehnung aendert Zustand/Journal nicht: `test_actuator_plan_sink_driver::test_driver_refused_outer_fan_never_releases_heating`; `::test_driver_refused_outer_fan_never_releases_cooling`; `::test_driver_refused_outer_fan_switches_running_peltier_off`; `::test_driver_idle_and_unknown_stay_all_off_with_refusing_fans`; `test_sensor_actuator_mocks::test_binary_output_sink_can_reject_commands_without_changing_state`; Rueckgabewerte des ESP-Ausgabeadapters: `esp_idf_binary_output_sink_host` (12 Tests). |
| SIM-33-02 | Brueckenlogik: `begin()` nur mit drei initialisierten Ausgaengen, Enable zuletzt ein/zuerst aus, Mutual Exclusion, Richtungswechsel nur ueber All-off, Fehler an jedem Einzelbefehl, Verriegelung ohne Re-Arm, Best-effort-AUS im Faulted-Zustand: `test_shared_enable_bridge_sink` (22 Faelle). |
| SIM-33-03 | ESP-Adapter `EspIdfSharedEnableBridge`: Initialisierungsreihenfolge Enable (GPIO25) → RPWM (GPIO13) → LPWM (GPIO14), Fehler an jeder Stufe (Preset/Konfiguration) → Bruecke ungestartet, je Ausgang ein Best-effort-AUS, danach kein GPIO-Zugriff; `Unconfirmed` inert; Sequenzen/Konflikt/Schreibfehler auf Pin-Ebene: `esp_idf_shared_enable_bridge_host` (13 Tests). |
| SIM-33-04 | SSOT-Ableitung: GPIO13/14/25 und Polaritaet aus `application_role`/`active_level` (`TBD_HARDWARE` → `Unconfirmed`, `high`/`low` → `ActiveHigh`/`ActiveLow`, ungueltig/fehlend/doppelt/Rolle fehlt = Fehler); GPIO34/35 (R_IS/L_IS) werden nicht erzeugt; bisherige Konstanten unveraendert: `TRACE: python3 scripts/generate_board_profile_header.py --selftest` und `--check`. |
| SIM-33-05 | Composition-Guard: `main/` ruft nirgends `setForward(`/`setReverse(` auf, ausser der Bring-up-Probe `issue_29_bringup_probe.cpp` (eigene AllOff-Sinks) und genau dem manuellen Bring-up-only-Harness `issue_33_bridge_idle_harness.cpp` (Issue #33, Plan `docs/tasks/issue-33-bts7960-idle-bringup-plan.md`); `app_main` erzeugt und startet die Bruecke aus den generierten Pin-/Polaritaetskonstanten, ohne direkte Nutzung von `ActuatorPlanSinkDriver`/`ActuatorPlanner`, ADC oder R_IS/L_IS und ruft selbst keinen Richtungsbefehl auf (seit #218 erreicht die Bruecke den Planner ausschliesslich ueber die applikationseigene Kette, siehe `SIM-218-00`); der Harness ist vollstaendig in `APP_ISSUE_33_BRIDGE_IDLE_TEST` gekapselt, ohne Planner/Driver/eigene GPIO-Steuerung, nur im Bring-up-CMake-Block gelistet und nur unter dem Flag eingebunden: `test_peltier_composition_guard` (5 Testfaelle). |
| HW-33-01 | `NOT_RUN` (H1/H2): konkrete IBT-2-/BTS7960-Variante, 3,3-V-Logikvertraeglichkeit, gemeinsame Masse, Enable-Funktion und reale Polaritaet, Pulldowns real vorhanden. |
| HW-33-02 | `NOT_RUN` (H3): Boot/Reset/Brownout/Bootloader mit Richtungen und Enable aus (GPIO13/14/25 gegen Datenblatt/TRM und funktional). |
| HW-33-03 | `NOT_RUN` (H4): unbelasteter Adapterpfad; Sicherung, einmalige Temperatursicherung, Kuehlkoerper, funktionsgepruefter Aussenluefter, Pflichtsensoren. |
| HW-33-04 | `NOT_RUN` (H5): begrenzte Heiz-/Kuehl-Servicepulse im geschuetzten Service-/Bring-up-Modus, Abbruch, Nachlauf, reale Mindest-Auszeit/Totzeit, Sensorentfernung. |
| HW-33-05 | `NOT_RUN` (H6): Release-Kette ausserhalb von #33 (Aktor-Gate `Allowed`, Planner-/Regelschleifen-Komposition #35/#90, Luefterfehler nach oben). |
| SIM-218-00 | Composition-Guard (#218): `app_main` haengt die Aktorik ausschliesslich ueber den einen Aufruf `application.attachActuationPorts(...)` mit der benannten Konstante `kControlChainParametersUnconfiguredUntilIssue35` an, ausgeschlossen in den Builds der manuellen Ausgangs-Harnesses (#32/#33); die Sensorqualitaetskonfiguration ist bis #35 leer (`kSensorQualityConfigUnconfiguredUntilIssue35`); kein `main/`-File ausser der #29-Probe nutzt Orchestrator, Interlock oder Regler: `test_peltier_composition_guard`. |
| SIM-218-01 | Positive Kette ueber die echte `FermentationApplication`, den echten `ControlSensorEvidenceProducer` und den produktiven Evidenzbauer: expliziter Start (`Applied`) + frische Pflichtsensoren -> Regler -> Planner -> Aussenluefter EIN vor genau einer Bruecken-Richtung, mehr als ein aufeinanderfolgender Tick desselben committed Runs, Planner nimmt weitere Evaluationen an; STOP schaltet die Bruecke im Kommando selbst AUS, Aktivierung im selben Aufruf geloescht, Nachlauf endet, nichts schaltet erneut ein: `test_r1_control_chain_integration`. Alle Zahlenwerte sind Testfixtures (kein Produktwert, #35). |
| SIM-218-02 | Negativ: Kuehlkoerpersensor faellt aus (nicht `Valid`), keine frische Evidenz (nichts publiziert), Aussenluefter-EIN verweigert, unsicherer Persistenzzustand (`ReadFailed`, `BlockedIndeterminate`), Fault-Phase, Neustart (`begin()`) mit altem `Applied`: Peltier AUS/gesperrt, nie beide Richtungen, Richtung nie ohne Aussenluefter: `test_r1_control_chain_integration`. |
| SIM-218-03 | Produkt-Default und Lebensdauer: Regler-Parameter `Unconfigured` (mit/ohne Planner-Snapshot) -> kein Peltier, kein Aussenluefter; ohne Sensorqualitaetskonfiguration keine Evidenz, alle Sinks AUS; ohne `attachActuationPorts` kein Portzugriff und spaetes Anhaengen abgelehnt; endgueltiger Abbau (`begin()`-Wiederholung) beendet einen offenen Luefter-Nachlauf (beide Luefter und Bruecke AUS), der normale Lauf-STOP behaelt den Nachlauf: `test_r1_control_chain_integration`. Mutationen (Frische-Pflicht, Latch-Loeschung, finales Idle) lassen jeweils mindestens einen dieser Faelle fehlschlagen. |
| SIM-R1-S1 | Rohwertanzeige (R1 Trial-Plan S1): frische technische DS18B20-Werte erscheinen lokal als `RawUnqualified` (Label `roh/raw/crudo`), nie `Valid`, nie Evidenz; fehlend/fehlerhaft/aelter als 5 s nicht angezeigt (Ablauf ohne neue Probe); Web-Vertrag unveraendert: `test_raw_temperature_display`, `test_renderer_boundary`. |
| SIM-R1-S6 | Firmware-Temperaturschutz im Interlock: rohwertbasiert, Eingriffs-/Notgrenze, Trend, ungueltige Daten `Blocked`→Latch; `FaultCode 0x0601`, `thermalSafety` Pflicht fuer `Allowed` (Default fail-closed); Trip sperrt Peltier, sichtbar, Latch bis Neustart, Aussenluefter-Nachlauf planmaessig: `test_thermal_safety_supervisor`, `test_actuation_interlock`, `test_r1_control_chain_integration`. |
| SIM-R1-S2 | Regelbereitschaft: Start (Prepare **und** Confirm) nur mit Kette, gueltigen PI-/Planner-Parametern und `thermalSafety==Ok`; Zustandssprung Prepare→Confirm verweigert; Programmstart vor Command-Identitaet verweigert: `test_r1_control_chain_integration`. |
| SIM-R1-S3-S5 | Sensorqualitaet je Rolle; Planner-Writer (`Valid`/Clear, Revision, nicht bei aktivem Lauf, Persistenz, Werksreset); Trial-Profil (`Ki>0`), strikter Konsolenparser, Release-Guards (Trial nur im Bring-up-Flag, keine Lib kennt das Profil): `test_control_sensor_evidence`, `test_actuator_planner_writer`, `test_r1_trial_profile_and_commands`, `test_peltier_composition_guard`; Evidence [R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE](audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md). |
| SIM-35-01 | Request-Watchdog, Fall F1/F2 (V2-Plan Rev. 2, `d48eef9`): Publikationsausfall im aktivierten Lauf -> Peltier AUS, Planner-Grund `SafetyGateUnresolved`, kein Latch, Aussenluefter-Nachlauf laeuft und endet, Gate oeffnet bei frischer Evidenz wieder (kein Sticky); Ankunftsablehnung bei geschlossenem Gate setzt keinen Latch: `test_v2_p1_f1_publication_outage_gates_without_latch_and_reopens`, `test_v2_p2_f2_arrival_rejection_with_closed_gate_sets_no_latch` in `test_r1_control_chain_integration`. Status: ausgefuehrt (Host, `pio test -e native`, 2026-12-08), kein Pre-Ready, keine Hardware. |
| SIM-35-02 | Request-Watchdog, Fall F3/F4: laufender Trip ueber die echte Kette (Mechanismustest ueber Verzoegerung zwischen Publikation und `update()`, Produkt-Route R-a strukturell erreichbar, Groesse unbekannt): Latch, `StaleRequestWatchdog`, Idle, Peltier AUS, Aussenluefter-Nachlauf; frische Publikationen und Stop loeschen den Latch nicht: `test_v2_p3_f3_running_watchdog_trip_through_the_chain_and_f4_latch_persists`. Status: ausgefuehrt (Host, 2026-12-08). Kein Nachweis der Konformitaet des Reset-Vertrags (kein produktiver Aufrufer, B4), keiner Ack-Ausfuehrung, keines erneuten Boots in der Anwendung und keiner unabhaengigen Ueberwachung (W5). |
| SIM-35-03 | Akkumulator verwerfen (Planner-Ebene, Vertragssatz `ACTUATOR_TIMING.md`): ungueltiger Gate-Zustand und laufender Watchdog-Trip verwerfen die angesammelte Anforderung (nicht leer, Vorbedingung geprueft): `test_v2_w1_unresolved_gate_discards_the_accumulated_request_without_latch`, `test_v2_w1_running_watchdog_trip_discards_the_accumulated_request` in `test_actuator_planner`. Status: ausgefuehrt (Host, 2026-12-08); integriert nicht geprueft. |
| SIM-35-04 | Beobachtungen (kein Vertragssatz, kein Erfuellungsnachweis): `test_v2_obs_f1_lifecycle_inner_fan_and_recovery_are_unchanged_by_the_outage`, `test_v2_obs_f3_verdict_lifecycle_and_latch_across_run_end`: Lifecycle bleibt unveraendert, Interlock-Urteil des Ausloesetick ist noch `Allowed`, Latch ueberdauert das Laufende. Werte sind gepinnt, damit eine Aenderung sichtbar wird. |
| SIM-35-05 | M3, Ursachen im Tick: `test_multiple_faults_keep_each_clear_contract` in `test_actuation_interlock` und die F1–F4-Fixtures in `test_r1_control_chain_integration`. Priorität und Gate bleiben gleich, die feste Maske enthält auch nebenrangige Ursachen. F1 zeigt den Sensorfehler, F2 erzeugt keinen Watchdog-Code, F3 zeigt den Latch schon im Auslösetick und F4 hält ihn fest. |
| SIM-35-06 | M3, Anzeige und Ack: `test_m3_touch_ack_binds_the_successfully_rendered_episode` und `test_m3_ack_is_independent_and_watchdog_survives_until_rebuild` in `test_r1_control_chain_integration`. Touch prüft im produktiven Pfad sichtbare gegen aktuelle Episode auch bei Wegfall und Wiederkehr zwischen Refreshs, vor erfolgreichem Rendern sowie nach Renderfehler und Seitenwechsel. Ack pro Code, ohne Auswirkungen auf Gate, Lifecycle, Persistenz und Sink; Host-Neustart bleibt fail-closed. UI-Refresh, DE/EN/ES und stabile Allokationen in den gezielten UI-Suiten und im bestehenden Host-LVGL-Replay. |
| SIM-35-07 | M3, periodische Kettendiagnose: `test_t32_chain_lines_fit_the_buffer_at_the_maximum_combined_length` und die Raster-/Overflow-Tests in `test_r1_trial_profile_and_commands`. Maske mit Pflichtinformationen und NUL innerhalb je 256 B, gemeinsame Tick-Identität, `state=none`, `state=overflow` und `drv=unconfirmed`. Nur berechnete Host-Evidenz. |
| HW-R1-C0 | Stand 2026-12-05, S10 `ec686f4b…` (Source `a9c594a`): `C0_TECHNICAL_EVIDENCE=PARTIAL`, `C0_OWNER_ACCEPTANCE=ACCEPTED_WITH_DEVIATIONS` (kein vollständiger technischer C0-Nachweis). Realer Funktionsnachweis im belegten Umfang; `NOT_RUN`: vollständige Gate-Evidence P1 (`P1_OWNER_DECISION=ACCEPTED_WITH_DEVIATIONS`, [Ownerentscheid P1](audits/R1_C0_GATE_PACKAGE.md#ownerentscheid-p1-2026-12-05)), `Stale` am Display, Diagnose und Web während der Sensortrennung, §8.2-Ressourcenvergleich unter Bedienung/Web-Last (P21/P23). Offen: historische Whitescreens (`FOLLOW-UP`, Ursache nicht abschließend nachgewiesen), NVS-Abweichung, Hashänderung seit 2026-12-03, Rohprobe 112,125 °C, sporadischer Web-Sitzungsbefund, Ressourcen unter Web-Last. [Gerätenachweis](audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#s10c0--realer-gerätenachweis-2026-12-05), [Gatepaket §6](audits/R1_C0_GATE_PACKAGE.md#6-ergebnisprotokoll-s10). Prüfumfang: Display, Browser, Rollen, Fehler und Wiederkehr, Teilupdates, Ressourcen und Stabilität bei stromlosem Peltier-Leistungspfad. Historische Läufe: 2026-12-02 `NOT_PASS`; Wiederholung 2026-12-03 `NOT_PASS` (Whitescreen mit S8a nach Abziehen des Produktfühlers; G-T/G-C0 für jenen Lauf erteilt, [historische Evidence](audits/R1_SENSOR_DISPLAY_CONTROL_TRIAL_EVIDENCE.md#c0-gerätevergleich-nach-plan-8182)). `ACTUATOR_RELEASE=NO` |
| HW-R1-C1 | `NOT_RUN` (Gate G-P1 + G-C1 `NOT_GRANTED`): Programmstart mit C1-Parametern inkl. Thermalschutzkonfiguration, BTS7960-Logik ohne Leistungsversorgung, Luefter OUT1/OUT2, Aussenluefter-Nachlauf, Fail-closed bei Sensorverlust/Trip (→ #32). Nicht Teil des Abschlusses von PR #221 (Ownerentscheid 2026-12-05, [Plan-Nachtrag](tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)); offen weitergeführt in #32; auch der Abschluss von PR #224 (Diagnose A–C, Ownerentscheid 2026-12-07) ist kein Nachweis: Funktionsnachweis ausgegliedert, `NOT_RUN`. Gemeinsame Zuordnung #32/#33 und Zielbindung: [Gatepaket C1 §9/§1a](audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233) (Zeilenstatus unverändert). |
| HW-R1-C2 | `NOT_RUN` (Gate G-P2 + G-C2 `NOT_GRANTED`, `C2_PHYSICAL_PRECONDITIONS=NOT_VERIFIED`): beaufsichtigter Heiz-/Kuehlversuch mit unabhaengiger Hardware-Schutzebene **und** Firmware-Cutoff (→ #33/#34/#35). Summer entfaellt (`NOT_REQUIRED_R1`). Nicht Teil des Abschlusses von PR #221 ([Plan-Nachtrag](tasks/r1-sensor-display-and-control-trial-plan.md#nachtrag-2026-12-05--ownerentscheid-zum-scopeabschluss-von-pr-221)); offen weitergeführt in #33–#35. Gemeinsame Zuordnung #32/#33 und Zielbindung: [Gatepaket C1 §9/§1a](audits/R1_C1_GATE_PACKAGE.md#9-gemeinsame-evidenzzuordnung-3233) (Zeilenstatus unverändert). |
| SIM-222-01 | Home zeigt genau zwei rollengebundene Kacheln (Schrank, Produkt) mit Qualitaetszeile und eine Kuehlkoerper-Warnzeile ohne Wert, in DE/EN/ES, ohne und mit aktivem Lauf; Render-Key ohne Aktualisierung bei reinen Kuehlkoerperwerten: `test_temperature_display_validity`, `test_ui_steady_state_allocations`, `test_renderer_boundary` (#222, [Evidence](audits/issue222/EVIDENCE.md)). |
| SIM-222-02 | Jede erreichbare untere Tastenbeschriftung (55 Schluessel, DE/EN/ES) ist `SlotLabel` im festen Rechteck; Aktionen, Enabled-Zustand und Touch-Ziele unveraendert: `test_renderer_boundary`; Darstellung mit gebautem LVGL ohne Abschneiden, fehlgeschlagene Schrift-/Einzugs-/Textuebernahme wird verworfen und erneut gezeichnet: Host-Skript `docs/audits/issue222/replay-host-lvgl.py` ([Evidence](audits/issue222/EVIDENCE.md)). |
| SIM-222-03 | Jeder feste Text jeder Seite, jedes Zustands und jedes Pagerfensters in DE/EN/ES (1794 Eintraege) steht im versionierten Inventar; jeder Textschluessel ist gezeichnet, Tastenbeschriftung oder als nicht gezeichnet aufgefuehrt; jedes dynamische Feld (26, mit Quelle) ist deklariert und im ungünstigsten Fall seines Formats aus dem echten Renderer gemessen; mit gebautem LVGL liegt jeder Text vollstaendig in seinem Rechteck (Schrift, Zeilenzahl, Tinte, kein verlorenes Pixel; bei Nutzerdaten bleibt die Beschriftung sichtbar); jeder Frame ohne Ueberlappung zweier Textzeilen und mit unveraenderten Touch-Zielen; Loeschen-Overlay nur mit Warnung; Host-Pool vor/nach C4 verglichen: `test_renderer_boundary` (`fixed_text_inventory.inc`, `dynamic_text_fields.inc`, `dynamic_field_worst_cases.inc`), Host-Skript `docs/audits/issue222/replay-host-lvgl.py` (#222 C4, [Evidence](audits/issue222/EVIDENCE.md)). |
| HW-222-01 / HW-222-02 | Lauf 1 (2026-12-06, Image `9ac9fc8`): `FAIL`/offen (abgeschnittene feste Texte, `PERSIST_CHANGED` beim ersten Boot, Heartbeat-Abstand 3980 ms). Lauf 2 (2026-12-06, Image `e0743ac`, SHA-256 `646e771b…`, unveraenderter Aufbau aus Lauf 1 statt des geforderten aktorlosen Teststands, vom Owner als isolierter Teststand bezeichnet = Abweichung vom Auftrag, keine Geraete- oder Aktorfreigabe, `ACTUATOR_RELEASE=NO`): Flash und Ruheboots ohne die beobachteten Abbruchkriterien, `nvs`/`state_store` ueber Flash und Boots unveraendert, groesster Heartbeat-Abstand 1090 ms; WLAN-Seite DE/ES mit Fotos vollstaendig; uebrige Seiten nur kurze Owner-Beobachtung (ES) oder `NOT_RUN` (DE-Seiten, Overlay, Editor, Meldungen, Fehler-/Lauf-/Recovery-Seiten); nicht bewertete Abweichungen: Heap-Tiefststand 15248 B, Stack-Reserve 5536 B. Technisch `PARTIAL`; vom Owner als `ACCEPTED_WITH_DEVIATIONS` akzeptiert (2026-12-06; keine Geraete- oder Aktorfreigabe) ([Ablauf, Checkliste, Protokoll](audits/issue222/HW222_ABNAHME.md) §10). |
| HW-33-06 | `PASS` (2026-11-19, Bring-up-Image PR-HEAD `0fb91d155ca5cb742cd78d3f958347f66e40019b`, SHA-256 `ae4f2ca0807825af6fa50ee332fb25cce01f688a4e275f4029fdd11fe4493ef2`, Evidence `docs/audits/ISSUE33_BRIDGE_IDLE_EVIDENCE.md`, Plan-SHA `6d3b8c2f976bb80c543ec6968037e79a14fbceff`): unbelasteter Leerlauf-Brueckentest, Peltier und Verbraucher abgeklemmt, 12 V Ownerangabe; UART `bridge forward`/`bridge off`/`bridge reverse`/`bridge off`; **Owner-Multimeter** zwischen den zwei Ausgangsklemmen: forward ≈ +12 V, reverse ≈ −12 V, danach je ≈ 0 V; Software-Timeout (10 s) fuer beide Richtungen im Log belegt; Boot `bridge_ready=YES`, keine Automatik, kein Reset/Panic/WDT. `ESP-IDF`-Hosttest `esp_idf_shared_enable_bridge_host` 13/13 PASS. **Grenzen:** `ON_COMMANDED`/`OFF_COMMANDED` sind Befehlslogs; ≈ 0 V im hochohmigen OFF-Zustand ist kein Abschaltnachweis; kein Belastungs-/Sensor-/Peltier-Safety-Nachweis; `HW-33-01`–`-05` bleiben `NOT_RUN`, `REAL_PELTIER_TEST=NOT_RUN`, `ACTUATOR_RELEASE=NO`. |

### Issue #19 – lokaler Werksreset (R1-Pflicht, hardwarefrei)

Native Simulationen fuer den lokalen Werksreset-Ablauf (Plan
`docs/tasks/issue-19-journals-retention-backup-import-plan.md`, Abschnitt 4,
Ownerfreigabe `6fbf130`). Sie sind **kein** Hardwarenachweis; die physischen
Eintraege stehen auf `NOT_RUN`. Journal, Laufhistorie, Bereinigung, Laufexport
sowie Backup/Import sind **nicht** Teil dieser Nachweise. Ihre aktuelle
Releasezuordnung steht in `SPECIFICATION_REVIEW.md`; die urspruenglichen
Planbedingungen bleiben historische Referenz, kein neues R1-B0/O-BI-Gate.

| ID | Nachweis |
|---|---|
| SIM-19-R01 | Ablauf-Zustandsautomat: ohne Ownerparameter nicht verfuegbar, Stufen nur der Reihe nach, Abbruch in jeder Stufe wirkungslos, Dauer erst bei durchgehendem Kontakt erreicht, Loslassen/rueckwaerts laufende Zeit setzt zurueck, Variante A wartet auf verifizierte PIN, B nie: `test_factory_reset_flow::test_flow_without_configured_hold_is_unavailable_and_has_no_default`; `::test_flow_requires_every_stage_in_order_and_cancel_resets`; `::test_flow_hold_needs_continuous_contact_for_the_full_duration`; `::test_flow_variant_a_waits_for_a_verified_pin_and_b_never_does`. |
| SIM-19-R02 | Anwendungseinstieg: Vorbedingungen unter dem `ApplicationCallSerializer`; ein laufender Prozess blockiert Beginn und Ausfuehrung (Resetkern wird nicht aufgerufen); im nicht vom Recoverykern zugelassenen Zustand ohne geladene Runtime nicht angeboten (S1: zugelassener Fall siehe SIM-19-S1-*); Variante A nur mit lokaler Service-Lease (`SIM-19-A-*`), Variante B unabhaengig davon: `test_factory_reset_flow::test_a_running_process_blocks_the_flow_and_the_core_is_not_called`; `::test_a_configuration_without_runtime_is_reported_unavailable`; `::test_application_flow_is_unavailable_until_the_owner_parameter_is_set`. |
| SIM-19-R03 | Abbruch aendert nichts: kein Resetkern-Aufruf, keine Epochenaenderung, kein Netzwerk-/HTTP-Stopp: `test_factory_reset_flow::test_cancel_at_every_stage_changes_no_reset_state`. Auth-Writes der PIN-Pruefung sind hier nicht betroffen (Variante A nutzt die vorhandene Lease, keine zweite PIN-Pruefung); vorhandene PIN-/Lockout-Regressionen unveraendert: `test_authentication_records::test_lockout_is_persisted_and_skips_kdf_while_active_and_after_reboot`, `::test_credential_change_reports_denial_and_lockout_separately`. |
| SIM-19-R04 | Vollstaendiger Ablauf (Ablauf B): Resetkern, Epoche +1, danach Netzwerk-Stopp, dann HTTP-Stopp, alter Netzwerkmodus verworfen, kein Neustart mit alten Daten, Touchkalibrierung unveraendert: `test_factory_reset_flow::test_full_flow_runs_the_core_then_ends_network_then_http`; vorhandene Regressionen: `test_configuration_recovery_service::test_factory_reset_advances_epoch_and_preserves_touch_key`, `::test_factory_reset_preserves_real_touch_calibration_record`, `test_web_application_routes::test_composed_dispatcher_factory_reset_revokes_old_sessions`, `test_issue144_run_identity::test_application_reset_hands_off_existing_run_store_to_new_epoch`, `::test_application_reconstructs_reset_handoff_after_run_write_cut`. |
| SIM-19-R05 | Netzwerk/HTTP strikt KISS: HTTP-Stopp laeuft nicht unter dem Application-Guard (ein auf den Guard wartender Handler blockiert nicht; Mutationsprobe schlaegt fehl): `test_factory_reset_flow::test_http_is_stopped_outside_the_application_gate`. Nicht bestaetigter Netzwerk- oder HTTP-Stopp wird nie als Erfolg gemeldet, keine Neuprovisionierung: `::test_unconfirmed_network_stop_is_never_reported_as_success`; `::test_unconfirmed_http_stop_is_never_reported_as_success`; Ergebnisabbildung: `::test_outcome_never_reports_success_for_an_unconfirmed_network_stop`. |
| SIM-19-R06 | Nur lokal: der Resetschritt ist keine Alternative des gemeinsamen UI-Command-Variants (`static_assert` in `test_factory_reset_flow`); keine HTTP-Route erreicht Ablauf oder Kern: `test_web_application_routes::test_no_http_route_reaches_the_local_factory_reset`. |
| SIM-19-R07 | Zwei Zugaenge, ein Ablauf (O-R1 = B+) ueber den echten Touch-Adapter: "PIN vergessen?" auf der PIN-Seite (ueber den echten Weg `Einstellungen -> Service (PIN)` bei gesperrtem Servicebereich erreichbar, ohne PIN-Eingabe, auch waehrend einer PIN-Sperre), `SAFE_BOOT`-Eintrag, Hold-Ziel nur bei durchgehendem Kontakt, Zurueck/Abbruch beendet den Ablauf, ohne Ownerparameter nirgends angeboten: `test_press_dispatcher::test_forgot_pin_entry_runs_the_whole_flow_through_touch`; `::test_safe_boot_entry_and_every_exit_end_the_flow_without_a_reset`; `::test_touch_forgot_pin_in_lockout_and_cancel_change_nothing`; `::test_touch_forgot_pin_is_disabled_without_the_factory_reset_owner`; Variante B bleibt von der Service-Lease unabhaengig: `test_factory_reset_flow::test_variant_b_ignores_the_service_lease`. |
| SIM-19-R08 | Review-Fix B1: der Release-/No-Contact-Pfad erreicht den Ablauf in der **echten Schleifenentscheidung** (`touchLoopAction`, von der Firmware-Schleife und vom Test gemeinsam genutzt): Teil-Hold -> Loslassen -> lange Pause -> kurzer erneuter Kontakt loest **nicht** aus (keine Epochenerhoehung, kein Netzwerk-/HTTP-Stopp); Verschieben vom Halteziel und Abbrechen setzen zurueck; erst 5000 ms neuer ununterbrochener Kontakt loesen aus: `test_press_dispatcher::test_interrupted_hold_never_survives_a_pause_in_the_real_loop_decision` (Mutationsprobe: ohne Release-Zweig schlaegt der Test fehl). |
| SIM-19-A-01 | Variante A (Issue #19 A, Plan `issue-19-factory-reset-a-plan.md`): aktive Lease im validierten `STANDBY` -> `pinProtectedAvailable`; Ablauf beginnt in `Warning`, vollstaendig bis `Finished`, genau ein Kernaufruf, Epoche +1, Netzwerk- vor HTTP-Stopp: `test_factory_reset_flow::test_variant_a_full_flow_runs_the_core_once`. |
| SIM-19-A-02 | Ohne Lease (Sign-out, falsche PIN, Timeout) wird A nie begonnen, `pinProtectedAvailable` ist falsch, B bleibt verfuegbar: `test_factory_reset_flow::test_variant_a_is_refused_without_a_service_lease`. |
| SIM-19-A-03 | Lease endet vor dem Kernaufruf (Sign-out, Timeout, Lauf gestartet) in jeder Stufe bis Hold: Flow `Idle` per `cancel()`, kein Kernaufruf, keine Epochen- oder Netzwerk-/HTTP-Aenderung: `test_factory_reset_flow::test_variant_a_lease_loss_discards_the_flow_at_every_stage`. Der `Rejected`-Zweig fuer fehlende Lease im `Executing`-Zweig ist reine Verteidigungstiefe unter demselben Guard und nativ nicht getrennt erreichbar (Lease-Pruefung und Wiedervalidierung laufen unter einem Guard ohne Zwischenzustand). |
| SIM-19-A-03b | Lease-Ersatz: alter A-Ablauf wird beim Ende und bei der Neuvergabe verworfen; alte Bestaetigung/alter Hold loesen nichts aus, ein neuer Beginn laeuft normal (Sign-out- und Timeout-Pfad): `test_factory_reset_flow::test_variant_a_flow_is_not_inherited_by_a_new_lease`. |
| SIM-19-A-04 | Abbruch in der Warnstufe und unterbrochener Hold (Abgleiten, Loslassen, Neukontakt) ueber den echten Touch-Adapter ohne Reset-Write: `test_press_dispatcher::test_touch_pin_protected_reset_cancel_and_interrupted_hold_change_nothing`. |
| SIM-19-A-05 | UI ueber den echten Touch-Adapter (D-A1 = A): entsperrte Service-Seite Slot 2 "Werksreset" -> Warnung -> Bestaetigung -> Hold -> `Completed`, Lease bleibt ueber den Dialog durch Aktivitaet erhalten; `recovery`-Slot bleibt Lauf-Recovery und startet nie den Reset, gesperrte Seite zeigt wieder "Status": `test_press_dispatcher::test_touch_service_page_runs_the_pin_protected_reset`; `::test_touch_recovery_slot_and_locked_service_page_never_start_the_reset`. |
| SIM-19-S1-01 | S1 (Ownerentscheid S1 = B, Plan Rev. 8 `aa665f1`): Konfiguration ohne Runtime, vom Recoverykern als `ResetEligibleNoRuntime` zugelassen (Graph-Records fehlen, gueltiges Bootstrap): Eintrag wird angeboten; kompletter Ablauf B; Epoche +1; Ergebnis `CompletedRestartRequired`; Betrieb bleibt bis zum Neustart gesperrt; simulierter Neustart bootet normal (`ready()`) auf der neuen Epoche: `test_factory_reset_flow::test_s1_eligible_no_runtime_offers_runs_and_requires_a_restart`. |
| SIM-19-S1-02 | Nicht zugelassene Zustaende werden nie angeboten und aendern nichts: Wurzel-Lesefehler (globaler Scanblocker), beschaedigtes Bootstrap: `test_factory_reset_flow::test_s1_not_admitted_states_are_never_offered_and_change_nothing`; **echter offener Run-Epochen-Handoff** (gueltiges initialisiertes Bootstrap, fehlender Graph, der Kern latcht `ResetEligibleNoRuntime`, Handoff `Pending` bzw. `Committed` aus dem Kern selbst erzeugt): weder `recoveryEntry` noch `available`, `beginFactoryReset` und ein erzwungener Hold-Tick lehnen ab, keine Store-Writes, keine Epochenaenderung: `::test_s1_an_open_run_epoch_handoff_is_never_offered_and_changes_nothing` (Mutationsprobe: ohne die Handoff-Pruefung schlaegt er fehl). Identitaetskollision ist durch den Kern abgedeckt (`isResetEligibleNoRuntimeGraph`; `test_configuration_graph_store::test_different_bytes_under_same_document_revision_fail_closed`, `::test_equal_root_sequence_with_different_bytes_has_no_tiebreak`). |
| SIM-19-S1-03 | Keine Aktorwirkung. **Abweichung von der Plan-Testformulierung ("null Enable-Aufrufe der Mock-Senken ueber den gesamten Ablauf"):** `FermentationApplication` und `app_main` besitzen keine Aktorsenken (Senken nur im `ActuatorPlanSinkDriver`, den ausser dem Bring-up-Probe nur der Orchestrator verwendet), die Reset-Quellen koennen sie daher nicht aufrufen. Gleichwertige Testgrenze: (a) Architektur-Evidence per Quellpruefung – die Reset-Pfad-Dateien enthalten keine Senken-/Enable-Symbole, Senken sind in `fermentation_app` nur ueber den Driver erreichbar: `test_factory_reset_flow::test_s1_reset_path_sources_have_no_actuator_sink_dependency`; (b) der echte Pfad Orchestrator -> Planner -> `ActuatorPlanSinkDriver` -> `MockBidirectionalActuatorSink`/`MockBinaryOutputSink` wird vor, waehrend (im HTTP-Stopp) und nach dem echten S1-Ablauf getickt, mit dem Gate des echten Interlocks fuer den S1-Zustand und dem Laufzustand/der Start-Evidenz der Anwendung in diesem Moment: kein `setForward(true)`/`setReverse(true)`/`setEnabled(true)` in den Journalen, die Start-Evidenz der Anwendung bleibt `false`: `::test_s1_no_actuator_enable_before_during_and_after_the_reset`; (c) Interlock: `test_actuation_interlock::test_reset_eligible_no_runtime_never_allows_actuation`. Die Kopplung der Senken an den Ablauf selbst ist erst mit einer produktiven Aktorkomposition (spaetere Issues) moeglich; kein neuer Produktpfad wurde erfunden. |
| SIM-19-S1-04 | Stromausfall an **jedem** Write des Resets, vor und nach dem Commit: nach Neustart exakt alter (weiter zugelassen, Retry gelingt) oder neuer Zustand (normaler Boot setzt fort), nie gemischt: `test_factory_reset_flow::test_s1_a_power_cut_at_every_write_leaves_old_or_new_never_mixed`. |
| SIM-19-S1-05 | Nie gestartete Netzwerk-/HTTP-Adapter: kein Start, idempotente `stop()`-Aufrufe, Ergebnis `CompletedRestartRequired` statt `CompletedNetworkNotConfirmed`; ein wirklich gescheiterter Stopp bleibt nicht bestaetigt: `test_factory_reset_flow::test_s1_never_started_network_and_http_do_not_make_the_result_unconfirmed`; `::test_s1_a_really_failed_stop_is_still_unconfirmed`. |
| SIM-19-S1-06 | Restricted-Startseite ohne Runtime: nur Slot 0 kommt hinzu, alle uebrigen Slots entsprechen dem Bestandsvertrag: `test_press_dispatcher::test_restricted_no_runtime_home_adds_only_the_reset_entry`. |
| HW-19-R01 | `PASS` (P3c, 2026-10-11, mit vom Owner akzeptierter Abweichung: `stack_hwm_bytes` 5 432 B < Planziel 6 144 B, Heap-Minimum 4 084 B als Messbefund; Ownerentscheid in Evidence 3e; historisch `FAIL` im P3-Lauf unten) (Hardware-Folgeissue #192, Geraet `f859ef6`, quellgleich zu `main` `21082de`, 2026-10-10; `docs/audits/ISSUE192_FACTORY_RESET_HW_20261010_EVIDENCE.md`): Touchweg, Warnung/Confirm/Hold-Anzeige, Hold-Abbruch vor 5000 ms und Daten unveraendert per Ownerbeobachtung belegt; der **volle 5000-ms-Hold fuehrt zu `A stack overflow in task main` und anschliessendem Bootloop**, Ergebnis/Persistenz/Ersteinrichtung nicht belegt. Offline-Diagnose (Evidence 3b): Backtraces gegen das mit `HW-188-A01` hashgleiche `f859ef6`-ELF dekodiert; der Backtrace zeigt nur die Erkennung im Kontextwechsel, die ueberlaufende Callsite und der erreichte Persistenzzustand sind `NOT_RESOLVED`; Stack-Budget-Problem im Handoff-Pfad ist Hypothese; Der Fix ist nach freigegebener Plan Revision 3 (`43a65d3`) in PR #200 software-seitig umgesetzt (Host-Tests und statischer Stacknachweis, Evidence 3c; Review akzeptiert); Geraeterecovery mit G5 ausgefuehrt (App-only-Flash `b9564e6` ohne Erase, stabiler Boot, `stack_hwm_bytes=11800`, Display normal und Einstellungen zurueckgestellt laut Ownerbeobachtung `PASS_OWNER_OBSERVED`, Evidence 3d; G5/P3b `PASS`, interner Handoff-Pfad `NOT_RESOLVED`; **nur P3b-Recovery-Nachweis, kein Reset-Nachweis**, `FAIL` bis P3c); **P3c ausgefuehrt** (G2-R3, 2026-10-11, Evidence 3e): ein 5000-ms-Reset am Geraet `b9564e6`, Ergebnis «Werksreset durchgefuehrt», Sprache English -> Deutsch, WLAN zurueckgesetzt, Touch ohne Neukalibrierung, Folgeboot stabil (Ownerbeobachtung; kein Panic/Stack Overflow/WDT/OOM im UART-Log), aber **`stack_hwm_bytes` nach dem Reset 5 432 B < Ziel 6 144 B** (Plan 4.5/5.2; vorher 11 576 B) und Heap-Minimum 4 084 B; der Owner hat die Abweichung akzeptiert (`PASS` mit akzeptierter Abweichung, Messwerte und Ziel unveraendert dokumentiert); PIN-Ruecksetzung nicht berichtet, Programme/Grenzen nicht verglichen. Kein zusaetzlicher Hardwaretest allein wegen der Ressourcenwerte. Aktoren AUS am realen Geraet (physisch getrennt). |
| HW-19-R02 | `NOT_RUN` (in P3c nur Teilaspekte beobachtet, Evidence 3e: WLAN-Stopp im UART-Log, Geraet danach per Ping/TCP 80 nicht erreichbar; Rueckgaben nicht belegt): tatsaechliches Verhalten von `esp_wifi_stop()` und `httpd_stop()` (ehrliche Rueckgabe, Abschluss von AP und HTTP), Powercut mitten im Reset auf echtem Flash. |
| HW-19-R03 | `BLOCKED` (Hardware-Folgeissue #192; kein sicherer `SAFE_BOOT`-/NoRuntime-Einstieg benannt, G4 nicht erteilt; der Bootloop aus HW-19-R01 ist durch G5/P3b behoben, Evidence 3d): Werksreset aus `SAFE_BOOT` am Geraet **einschliesslich des NoRuntime-Falls** (`ResetEligibleNoRuntime`, software-seitig umgesetzt, `SIM-19-S1-01..06`); Hardwarenachweis steht aus. |

### Issue #188 A – lokaler Service-PIN-Einstieg (hardwarefrei)

Native Simulationen fuer den Weg `Einstellungen -> Service (PIN) -> PIN-Eingabe
-> geschuetzte Service-Seite` (Plan
`docs/tasks/issue-188-service-pin-entry-plan.md`, Revision 4, Ownerfreigabe
`389e2b2`). Sie sind **kein** Hardwarenachweis. Touchfaelle laufen ueber den
echten Hit-Test und `processWorkspaceTouch` mit Koordinaten aus dem gerenderten
Screen, nicht ueber `setPage(Pin)`. Der unabhaengige Doku-Befund #188 B
(`SIM-26-21`/`SIM-26-65`) ist hiervon getrennt.

**Hinweis zu Issue #188 B (Ownerentscheid 2026-10-10):** Die Trace-Referenzen
`SIM-26-21` und `SIM-26-65` verwiesen auf einen in `test_run_persistence_coordinator`
nicht vorhandenen Test; der Test liegt in
`test/test_actuation_interlock/test_actuation_interlock.cpp` und wurde dort
korrigiert referenziert. Die Korrektur erfolgt im Zuge von Issue #192, ohne neue
Tests und ohne Nachtests (Owner-Verzicht). Es wird keine zusaetzliche Coverage
behauptet: Die beiden Interlock-Tests belegen die Gate-Ebene (kein `Allowed` vor
dem Recovery-Apply bzw. bei `FallbackSelectionRequired`); fuer die
UI-/Command-Aussagen "nur die bestaetigte ResumeFallback-Aktion",
"Back/Home/Quittieren mutieren nichts" und "`RecoveryPending` aus
`resumeFallback()` bleibt `DecisionOnly`" existiert kein dedizierter Test.

| ID | Nachweis |
|---|---|
| SIM-188-A01 | `Service (PIN)` ist immer ein Ziel ohne Sperrgrund: ohne lokale Freigabe zur PIN-Eingabe, mit Freigabe zur Service-Seite; Oeffnen erteilt nichts: `test_local_touch_ui::test_settings_service_and_device_name_rows_state_when_disabled`; `::test_settings_rows_are_in_the_decided_order_and_open_their_pages`; `::test_standby_slot_three_opens_settings_and_service_lives_below_it`; `test_press_dispatcher::test_touch_service_row_without_lease_opens_the_pin_entry`; `test_renderer_boundary::test_settings_disabled_rows_show_their_reason`. |
| SIM-188-A02 | Application-Grenze: nur eine korrekte PIN im validierten `STANDBY` vergibt die lokale Freigabe; falsche PIN, Sperre (auch nach Neustart, persistiert), fehlende Provisionierung (ohne KDF), Lauf, `Fault`, `SafeBoot`, `RecoveryEvaluation`, offene Recovery und `ServiceRequired` bei weiterhin `Standby` werden vor KDF und Auth-Write abgewiesen; ein waehrend der Pruefung gestarteter Lauf ergibt keine Freigabe: `test_press_dispatcher::test_local_service_pin_grants_the_lease_only_after_a_correct_pin`; `::test_local_service_lockout_holds_during_the_wait_and_after_restart`; `::test_local_service_pin_without_provisioning_runs_no_kdf`; `::test_local_service_pin_is_refused_outside_validated_standby`; `::test_local_service_pin_refuses_a_run_started_during_the_check`; `::test_local_service_lease_ends_on_service_required_and_recovery`. |
| SIM-188-A03 | Nebenlaeufigkeit, fail-closed: Werksreset waehrend blockierter PIN-KDF haengt nicht und vergibt keine Freigabe (`Unavailable`); geschlossenes Auth-Gate ergibt `Unavailable` ohne KDF; Domain-Austausch bei gleicher Epoche und Bootstrap-Sequenz ergibt ueber die Trust-Generation keine Freigabe: `test_web_application_routes::test_local_pin_check_and_factory_reset_neither_hang_nor_grant_access`; `::test_local_pin_check_after_gate_close_is_unavailable_without_kdf`; `::test_local_pin_check_refuses_access_after_a_same_epoch_reinit`. **Abweichung von Plan 6.1a:** "Reset scheitert waehrend blockierter Pruefung" ist ohne zaehlenden Store-Fault-Seam nicht deterministisch herstellbar (jede PIN-Pruefung schreibt); abgedeckt sequenziell: `::test_local_pin_check_after_a_failed_reset_still_authorizes`. |
| SIM-188-A04 | Lebensdauer der lokalen Freigabe: 10 Minuten Inaktivitaet (Aktivitaet verlaengert, nach Ablauf nie wiederbelebt), `Abmelden`, Verlassen von `STANDBY`, Neuinitialisierung der Authentifizierung beenden sie; ein Netzwerk-Trust-Wechsel beendet sie nicht: `test_press_dispatcher::test_local_service_lease_ends_after_ten_minutes_without_activity`; `::test_local_service_sign_out_ends_the_lease`; `::test_local_service_lease_ends_for_good_when_standby_is_left`; `::test_local_service_lease_ends_on_authentication_reinitialisation`; `test_web_application_routes::test_existing_local_lease_survives_a_network_trust_boundary`. |
| SIM-188-A05 | Touch-Ende-zu-Ende: korrekte PIN fuehrt zur geschuetzten Service-Seite mit `Abmelden` und unveraendertem `Wiederherstellung`-Slot (Lauf-Recovery), Zurueck zu `Einstellungen`; falsche PIN und Sperre lassen den Bereich gesperrt; der Weg `Status -> Diagnose -> Service` verlangt die PIN und kehrt ohne doppelte Service-Seite zurueck; eine abgelaufene Freigabe sperrt die offene Service-Seite: `test_press_dispatcher::test_touch_correct_pin_opens_the_protected_service_page`; `::test_touch_wrong_pin_and_lockout_keep_the_service_area_locked`; `::test_touch_diagnostics_route_needs_the_pin_and_returns_to_service`; `::test_touch_expired_lease_locks_the_open_service_page`. |
| SIM-188-A06 | "PIN vergessen?" ohne Eingabe, auch waehrend einer PIN-Sperre, nur bei `factoryReset.available`; Warnung -> Abbruch ohne Reset-, Bootstrap-, Konfigurations- oder Auth-Mutation (legitime Sperr-Writes davor ausgenommen), kein Netzwerk-/HTTP-Stopp: `test_press_dispatcher::test_touch_forgot_pin_in_lockout_and_cancel_change_nothing`; `::test_touch_forgot_pin_is_disabled_without_the_factory_reset_owner`. |
| SIM-188-A07 | PIN-Seite: exakte Hit-Zonen des Ziffernfelds im Tastaturraster, die Eingabezeile zeigt nur die Maske, alle neuen Texte in allen Locales, begrenzt und ueberlappungsfrei; PIN-Seite (leer und teilweise) und freigegebene Service-Seite sind stationaer ohne Allokation, eine Ziffer erzwingt genau ein Neuzeichnen: `test_renderer_boundary::test_pin_page_has_exact_pad_hit_zones_and_shows_only_a_mask`; `::test_s10_text_keys_exist_in_all_locales`; `::test_s10_pages_are_bounded_deterministic_and_do_not_overlap`; `::test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason`; `test_ui_steady_state_allocations::test_pin_and_released_service_pages_steady_state_allocate_nothing`. |
| HW-188-A01 | `AUSGEFUEHRT 2026-10-09` auf dem Owner-ESP32 (`f859ef6`, `esp32_release`, ohne Erase, ohne Werksreset, ohne Powercut, `ACTUATOR_RELEASE=NO`): Bedienweg, falsche/richtige PIN, Sperre nach drei Fehlversuchen, "PIN vergessen?" -> Abbrechen, Abmelden; keine Reset-/Panic-/Watchdog-/Brownout-Signatur. Gemessen (G2, 1-s-Herzschlagraster): synchrone PIN-Pruefung ohne Web-Anmeldung bis 3510 ms, mit gleichzeitiger Web-Anmeldung bis 4930 ms, groesste Herzschlagluecke 5190 ms (ueber dem 5-s-Task-Watchdog, ohne `task_wdt`-Meldung); der Owner bewertet die Blockade als vertretbar. Inaktivitaetsablauf auf Hardware `NOT_RUN`, vom Owner ohne diesen Test akzeptiert (SIM-188-A* deckt ihn ab). Evidence `docs/audits/ISSUE_188_A_HW_G2_20261009_EVIDENCE.md`. Keine Mergefreigabe. |

### Issue #28 D1 – lokale Touch-Diagnoseseite (nur lesend, hardwareunabhaengig)

Plan: `docs/tasks/issue-28-readonly-diagnostics-first-slice-plan.md` (freigegebene Plan-SHA `81f1804`). Die Seite `Status -> Diagnose` zeigt neun feste Zeilen (Resetursache, Fehlercode, Zustand, je Temperaturrolle eine Rollen-/Qualitaets-/Alterszeile und eine Wertezeile); Fenster aus drei Zeilen, der vorhandene Pager verschiebt um eine Zeile. Kein Web-Umfang, keine neue Persistenz, keine Aktion.

| ID | Pruefung |
|---|---|
| SIM-28-D1-01 | Resetursache: alle 17 `ResetCause`-Werte werden auf einen definierten Text abgebildet (`Sdio/Usb/Jtag/Efuse/Other` teilen einen Text), fehlende Ursache zeigt `nicht verfuegbar`, Fehlercode `keiner`/Hexcode, in DE/EN/ES: `test_renderer_boundary::test_diagnostics_fixed_rows_show_reset_cause_fault_and_state`. |
| SIM-28-D1-02 | Isoliert sichtbare Wertezeile (Fensterposition 4, 6, 8): Kurzrolle **und** Qualitaetstext des richtigen Sensors in derselben Zeile, drei Rollen x `Valid/Stale/Failed` x volle/leere/Extremwerte (`-127`, `85.0`), `Stale/Failed` in Text und Zahlen im Warnton, leere Werte `--.-` (nie `0`), fehlende Sensorrolle `nicht verfuegbar`, Rollenzeile mit Langform, Qualitaet und Alter (`--` wenn unbekannt), DE/EN/ES: `test_renderer_boundary::test_diagnostics_value_rows_are_self_contained_when_isolated`. |
| SIM-28-D1-03 | Layout: in jedem Fenster, jeder Sprache und fuer die laengsten Texte bleiben alle Textrechtecke im 304-px-Raster, ueberlappungsfrei und innerhalb des konservativen 7-px-je-Zeichen-Budgets: `test_renderer_boundary::test_diagnostics_rows_stay_within_the_304px_budget_in_every_window`. |
| SIM-28-D1-04 | Alle neuen Textschluessel existieren in DE/EN/ES; Textpackgroesse 227: `test_renderer_boundary::test_diagnostics_text_keys_exist_in_all_locales`, `test_local_touch_ui::test_fermentation_text_packs_are_complete_static_tables`. |
| SIM-28-D1-05 | Erreichbarkeit in Standby und im aktiven Lauf (`Home -> Status -> Diagnose`), Pager verschiebt um genau eine Zeile ueber neun Zeilen mit Raendern, Zeilendruck und Paging erzeugen keine Aktion/Intent/Transition, der bestehende `Diagnose -> Service`-Zugang ist unveraendert: `test_local_touch_ui::test_diagnostics_page_scrolls_by_one_row_and_creates_no_intent`. |
| SIM-28-D1-06 | Kein Platzhalter mehr (die Service-Seite zeigt seit PR #239 die Zeile `Sensoren`): `test_renderer_boundary::test_service_page_offers_the_sensor_row_in_all_locales_and_keeps_owner_reason`; begrenzte Befehlszahl und Ueberlappungsfreiheit der Diagnoseseite: `test_content_pages_are_bounded_deterministic_and_do_not_overlap`; Steady-State ohne Redraw allokationsfrei (bestehende Invariante): `test_ui_steady_state_allocations`. |
| SIM-28-D1-07 | Zustandszeile zeigt den etablierten Prozesszustand: `SafeBoot` immer als `process-state-safe-boot` (ready und not ready, auch bei `Unavailable`/`Restricted`), laufende Zustaende (`Fermenting`, `Standby`, `Fault`) mit ihrem Text, ohne etablierten Zustand (`Unavailable`, Default `Boot`, auch bei `Restricted` ohne `ready`, z. B. `ServiceRequired` ohne Runtime-Lease) nur `nicht bereit`/`nicht verfuegbar`, nie `Boot` als Zustand, DE/EN/ES: `test_renderer_boundary::test_diagnostics_state_row_shows_the_established_process_state`. |
| SIM-28-D1-08 | Zahlenformat der Wertefelder: eine Nachkommastelle unter 99.95, darueber ohne Nachkommastelle bis 999.5 (`100`, `-100`, `-127`, `999`), darueber und fuer sehr grosse endliche Werte (`1e16`, `1e100`) die Marker `+OVF`/`-OVF`, `-0.04` als `0.0`, leere und nicht endliche Werte `--.-`; nie eine abgeschnittene Zahl, jedes Feld im festen Rechteck (7-px-Budget), DE/EN/ES: `test_renderer_boundary::test_diagnostics_numbers_are_never_truncated_and_fit_the_field`. |
| SIM-28-S1-01 | Lokale Sensorverwaltung, Zustandsmatrix der lesenden Sicht: nicht konfiguriert, nicht lesbar, ungueltiger/zu grosser Datensatz, Enumeration nicht verfuegbar, Bus nicht erreichbar, Buskonflikt/Overflow, ROM nicht erkannt, Produktfuehler nicht angeschlossen (kein Fehler), erkannt; die drei Identitaetsebenen (gespeichert, enumeriert, verwendet) bleiben getrennt, kein Zusammenfuehren, keine Qualitaet einer anderen ROM: `test_sensor_admin::test_state_matrix_distinguishes_every_missing_unassigned_and_invalid_case` (Zuordnungs-, Bus- und Nutzungsebene unabhaengig, auch ohne Datensatz; Einzelbus mit mehreren ROMs = Konflikt; Anfangsreport des Samplers kein Busfehler), `test_unassigned_detected_roms_are_identifiable_in_every_record_state`, `test_used_identity_stays_visible_without_a_record_or_a_free_slot`, `test_stored_enumerated_and_used_identity_stay_separate`, `test_product_entries_never_take_over_another_probes_identity`; Anzeige: `test_renderer_boundary::test_sensor_list_without_a_record_shows_bus_and_used_identity`, `test_sensor_list_names_unassigned_roms_with_a_full_registration`, `test_sensor_list_marks_a_single_bus_with_several_devices_as_conflict`, `test_sensor_list_does_not_report_a_bus_fault_before_the_first_cycle`, `test_sensor_list_attributes_quality_only_to_the_matching_identity`, `test_a_transient_result_is_not_hidden_by_the_blocking_reason`. Synthetische Daten, keine Messung. |
| SIM-28-S1-02 | Kandidat ist die feste Kapazitaetsform des vorhandenen Datensatzes; Validierung ist die kanonische (doppelte ROM, ROM 0, ungueltige CRC, Offset ausserhalb Grenze, nicht endlich, fehlende Rolle); Offset gehoert zur ROM-Identitaet (anderes ROM = Offset 0, gespeichertes ROM behaelt seinen); Erstzuordnung beider fester Rollen; Produktfuehler hinzufuegen/entfernen innerhalb Kapazitaet vier, Wiederhinzufuegen ohne alten Offset: `test_sensor_admin::test_candidate_round_trips_the_one_canonical_record`, `test_candidate_validity_reuses_the_canonical_validation`, `test_offset_follows_the_rom_identity_never_another_one`, `test_first_assignment_carries_both_fixed_roles_with_a_rom_row_each`, `test_stored_product_cannot_change_its_rom_only_offset_or_removal`, `test_added_product_gets_offset_zero_and_respects_the_capacity`, `test_diff_compares_by_identity_and_reports_each_kind`; zulaessiges Delta (rein): `test_delta_allows_only_observed_identities_and_one_changed_entry`, `test_delta_never_carries_an_old_offset_to_a_new_identity`, `test_delta_for_the_first_assignment_and_unrepairable_records`. |
| SIM-28-S1-03 | Workspace: Lesesicht ohne PIN, Bearbeiten gesperrt mit benanntem Grund (Geraetegrund `Sensorschreiben nicht freigegeben` zuerst), Kandidat -> Vorschau -> Bestaetigen, Abbruch und Zurueck verwerfen den Kandidaten, Kandidat verfaellt bei neuer Sitzung, verlorenem Service, Revisionswechsel, Lauf, Schreibfreigabe weg; eine neue Anmeldung autorisiert keinen alten Kandidaten; Ergebnisrueckmeldung je Urteil: `test_sensor_admin::test_service_page_opens_the_read_view_without_a_pin`, `test_edit_is_blocked_with_a_named_reason_and_the_device_reason_first`, `test_device_path_without_write_release_never_opens_a_candidate`, `test_edit_preview_commit_emits_the_bound_command`, `test_offset_keypad_edits_the_candidate_and_rejects_out_of_range_values`, `test_abort_and_back_drop_the_candidate_without_any_command`, `test_session_service_state_and_revision_changes_drop_the_candidate`, `test_a_reopened_session_does_not_authorize_the_old_candidate`, `test_owner_verdicts_end_the_edit_and_show_the_result`, `test_remove_and_add_flows_lead_to_the_preview`, `test_removal_is_bound_to_the_chosen_identity_and_back_drops_it`, `test_leaving_the_edit_flow_drops_candidate_keypad_and_back_targets`, `test_a_result_is_shown_once_and_then_the_blocking_reason_returns`, `test_invalid_record_and_detected_entries_are_read_only`, `test_the_first_assignment_preview_lists_both_changes`. |
| SIM-28-S1-04 | Ende zu Ende ueber den echten Touchpfad, den echten ConfigurationService und das simulierte Persistenzbackend (nur Native, synthetische Daten): Commit und Neu-Laden (ROM-Wechsel mit Offset 0, Offset ueber Tastenfeld, Erstzuordnung auf leerem Store, Produktfuehler hinzufuegen/entfernen), Abbruch ohne Aenderung (Revision und Journalkopf unveraendert), ungueltige/inkonsistente Kandidaten ohne Aenderung abgelehnt, Quelle spiegelt Zustand/Sitzung/Enumeration: `test_press_dispatcher::test_sensor_source_reflects_owner_state_session_and_enumeration`, `test_sensor_read_view_needs_no_pin_and_edit_needs_the_lease`, `test_sensor_edit_commit_and_reload_with_the_real_configuration_service`, `test_sensor_offset_edit_through_the_keypad_commits_and_persists`, `test_sensor_first_assignment_of_both_fixed_roles_commits_on_an_empty_store`, `test_sensor_abort_leaves_configuration_and_revision_untouched`, `test_sensor_invalid_and_inconsistent_candidates_are_rejected_without_change`, `test_sensor_product_probes_can_be_added_and_removed_within_capacity`, `test_sensor_capacity_limit_has_no_fifth_probe`. |
| SIM-28-S1-05 | Erzwingung an der Application-Grenze auch bei direktem Befehl ohne Workspace: Abmeldung, Lease-Ablauf, Neuanmeldung (neue Sitzung), Lauf/Recovery/ServiceRequired -> keine Konfigurationsaenderung; Revisionswechsel zwischen Oeffnen und Bestaetigen; fehlende Revision; ohne Anmeldung; Geraetepfad ohne Schreibfreigabe bleibt lesend (`WriteNotAuthorized`); Identitaetswechsel nach dem Boot wird als `weicht ab` ausgewiesen, nicht angeglichen: `test_press_dispatcher::test_sensor_session_end_expiry_and_new_login_reject_old_candidates`, `test_sensor_state_and_revision_changes_are_refused_by_the_application`, `test_sensor_device_path_without_write_release_stays_read_only`, `test_sensor_direct_command_without_any_login_is_refused`, `test_sensor_identity_change_after_boot_is_visible_and_not_aligned`; Delta und Busbeobachtung unter dem Serializer (unerkannte/falsche Bus-Identitaet, geaenderte Beobachtung zwischen Vorschau und Bestaetigung, Altoffset-Uebertrag, Erhalt unveraenderter Identitaeten ohne Anwesenheit, Erstzuordnung): `test_sensor_application_enforces_the_delta_and_the_bus_observation`. |
| SIM-28-S1-06 | Keine neuen Allokationen im Steady State der Sensorseiten (Liste, Bearbeiten, Vorschau; auch die Validierung des Datensatzes in der Projektion), ein Pagerschritt ist genau ein Redraw: `test_ui_steady_state_allocations::test_sensor_pages_steady_state_allocate_nothing`. Alle neuen Texte in DE/EN/ES, ueberlappungsfrei, im Rechteck (versionierte #222-Inventare, LVGL-Host-Replay): `test_renderer_boundary::test_issue222_every_text_command_is_in_the_versioned_inventory`, `test_issue222_bottom_slot_labels_cover_the_versioned_list`. |
| HW-28-D1-01 | `AUSGEFUEHRT 2026-10-25` auf dem Owner-ESP32 (Produktimage `7edf0c22…`, Produktcode `ad8b075`): Browser-Smoke `PASS`; Touch-Smoke Punkte 1–4 und 6 `PASS` (Owner-Verdikte, DE-Fotos), Darstellung EN/ES nur Owner-Aussage ohne Fotos, `Spannungsstoerung`/`Subtension` `NOT_OBSERVABLE`; Restore `state_store`/App/Boot hash-gleich `P0`; Kontrollboot der Original-Firmware (normaler EN-Reset, Owner: Display/Touch normal, UART ohne Panic/Watchdog/Fehler, danach Boot/App/`state_store` weiterhin byteidentisch `P0`) `PASS`. Kein Nachweis fuer Sensor-/Aktorhardware, D9 oder RAM-Reserve. Details: `docs/audits/PR210_D1_SMOKE_RESULT_20261025.md`. |

### Issue #27 – Web-Startseite der angemeldeten Shell (hardwarefrei)

Nativ nur als Text-/Vertragstest (kein JS-Runner in der Toolchain); ausfuehrende
Browsertests sind `NOT_RUN`.

| ID | Pruefung |
|---|---|
| SIM-27-W-01 | Shell-Struktur: kein `JSON.stringify(p`/`<pre`/`innerHTML`; `connection`, `mode`, `temps`, `alerts`, `board` je einmal; `viewport`, genau ein `@media(min-width:40rem)`, Mindesthoehe der Bedienflaechen; Aktionsbuttons, `let Q=` und `const A=` unveraendert; kein neuer Endpunkt, drei Read-only-Abrufe, 5-s-Takt: `test_web_application_routes::test_dashboard_shell_structure_and_responsive_contract`. |
| SIM-27-W-02 | Jeder Textschluessel genau einmal als de/en/es-Wertearray (`key:["de","en","es"]`), englischer Rueckfall, Warntext des deaktivierten Passwortschutzes unveraendert: `::test_dashboard_shell_texts_are_complete_in_all_locales`. |
| SIM-27-W-03 | Drift-Schutz ueber die oeffentlichen Codec-Encoder (Enum-Bereich 0..15): 7 `homeMode`, 3 Rollen, 3 Qualitaeten; jedes Token hat in jeder Sprache ein Label (`valid` bewusst nicht); Schweregrad-Klassen im Shell-Stylesheet: `::test_dashboard_shell_labels_cover_every_codec_token`. |
| SIM-27-W-04 | Feldvertrag: Standby ueber den echten Application-Pfad; die uebrigen Modi sind im Fixture nicht ueber den echten Pfad erreichbar (kein Programm ohne Commissioning-Werte startbar) und werden ueber konstruierte Snapshots nachgewiesen: `::test_dashboard_feed_fields_in_standby_and_constructed_states`. |
| SIM-27-W-05 | Fehlende/stale Daten (Codec: leere Liste, fehlende Rolle, `valid:false` ohne Wert) und Reihenfolge-/Zeitstempelregel als Positionsvergleich im Shell-Text (Generation vor dem ersten `fetch`; Guard nach dem `await` vor jeder Wirkung in Erfolgs- und Fehlerpfad; `LT=t0`; Altersschwelle 15 s vor dem `fetch`; `P`/`LP` getrennt, `ui()` liest `LP` nie): `::test_dashboard_missing_and_stale_data_contract`; `::test_dashboard_ordering_guard_and_age_contract_in_the_shell_text`; aktualisierter Fehlerpfad-Pin `::test_shell_action_availability_and_confirmation_binding_contract`. **Dynamisch `NOT_RUN`:** (1) langsamer alter Erfolg nach schnellerem neuem Erfolg, (2) verspaeteter Fehler nach neuerem Erfolg, (3) haengende Anfrage ueber 15 s. |
| SIM-27-W-06 | Grenzen: Shell <= 11456 B in allen Zustaenden, authentifiziert 11312 B mit Reserve >= 128 B (inklusive 19 B Sequenzreserve); Provisioning-Shell, JSON-Budgets, Session/CSRF/Replay-Tests unveraendert gruen: `::test_shell_stays_within_the_limit_in_all_states`; `::test_unprovisioned_shell_shows_the_setup_form_within_the_size_limit`. |
| SIM-27-R-01 | Laufdetail-Projektion: Name und Quelle aus dem eingefrorenen Lauf, kein Name bei fehlender/manueller Quelle, Ziel ueber den Control-Context-Resolver (Fermenting 38, Cooling/CoolHolding Kuehlziel, sonst keins), alle vier Abschlussmodi: `test_run_detail_projection::test_name_and_source_come_from_the_frozen_run_source`; `::test_missing_and_manual_sources_have_no_program_name`; `::test_target_follows_the_control_context_resolver`; `::test_all_four_completion_modes_are_projected`. |
| SIM-27-R-02 | Phasenzeit: exakt oder unbekannt (fehlende Zeit, Ruecklauf, falsches Tag, unklare Grenzen), Rest nie unter 0, Stunden ohne Umbruch, Remaining-Art je Phase, Sekunden nicht semantisch: `::test_phase_time_is_exact_or_unknown`; `::test_remaining_kind_per_phase`; `::test_phase_seconds_do_not_change_the_semantic_snapshot`. |
| SIM-27-R-03 | `/status`-Codec: `run:null` im Standby, Feldvertrag und Reihenfolge, nullbare Felder, alle Quell-/Abschluss-Tokens, Worst-Case-Body <= 3072 B, uebergrosser Name schlaegt fail-closed ohne Ausgabe fehl: `::test_status_codec_emits_nullable_run_object`; `::test_worst_case_status_body_fits_and_oversized_name_fails_closed`. |
| SIM-27-R-04 | Allokationsfenster des Worst-Case-Encodes ueber `operator new` **und** cJSON-Hooks (Anzahl, angeforderte Bytes, groesster Block, maximal lebende Bytes; cJSON vollstaendig freigegeben; Host-Messung, kein ESP32-Heapbeweis): `::test_status_encoding_allocations_cover_cjson_and_operator_new`. Gesamter Handler `GET /api/v1/status` (Snapshot, Encode, Antwortuebernahme, Standby und Lauf mit 96-B-Name, kalt/warm): `test_web_application_routes::test_status_handler_allocation_window_covers_snapshot_encode_and_response`. UI-Steady-State mit 96-Byte-Namen bleibt allokationsfrei und ohne Redraw durch Phasensekunden: `test_ui_steady_state_allocations::test_active_run_with_long_program_name_allocates_nothing`. |
| SIM-27-R-05 | Bindung Shell und API: jedes vom Codec geschriebene Laufmitglied wird von der Shell gelesen, jedes Token (4 Abschlussmodi, 15 Phasen, Remaining-Arten, Quellart) hat ein Label in allen Sprachen: `test_web_application_routes::test_shell_run_information_is_bound_to_the_status_codec`; ausfuehrender JS-Test `scripts/test_web_shell_polling.mjs` (48 Faelle, Fake-Fetch). |
| SIM-27-S-01 | Application-Accessor `deviceInfoView`: Name, Zone, Lokalzeit (14:03 CEST, keine Zeit ohne trusted UTC), Verbindungszustand; Moduskonsistenz (Lifecycle ≠ konfigurierter Modus → `unavailable`, Transition → `disconnected`, Stop → `unavailable`): `test_web_application_routes::test_device_info_view_reports_name_zone_local_time_and_connection`; `::test_device_info_connection_requires_the_configured_network_mode`; Mapping aller 7 Lifecycle-Zustaende `test_device_ui_contracts::test_network_lifecycle_state_maps_to_header_status`. |
| SIM-27-S-02 | `/status` fuegt `deviceName`, `networkState`, `clock` additiv hinzu; nullbare Teile, genau drei Zustandstokens, Jahr ausserhalb 0..9999 und fehlende Zone → `clock:null`, 96-B-Name/64-B-Zone im Rahmen, keine SoftAP-Passwoerter/-Adressen: `::test_status_endpoint_adds_device_info_without_network_secrets`; `::test_status_codec_device_info_tokens_and_unavailable_parts`. Maximaler Grenzfall (96 Steuerzeichen-Bytes, Body 1889 B, cJSON freigegeben): `test_run_detail_projection::test_status_with_maximum_device_info_stays_bounded_and_is_released`. |
| SIM-27-S-03 | Bindung Shell und API: jedes geschriebene Mitglied wird gelesen, jedes Token hat ein Label in allen drei Sprachen, Netzwerkwoerter sind eigene Schluessel (nicht `online`/`offline`), keine Browseruhr: `::test_shell_device_info_is_bound_to_the_status_codec`. Ausfuehrender JS-Test (56 Faelle, Fake-Fetch): Name als Text, Modus und Zustand getrennt, AP nie als „Online“, unbekannt/fehlend nie als gueltig, alle sieben `homeMode`-Werte ohne Aenderung der Aktionssperren (`PR207 ...`). Shell-Grenze 11264 B (authentifiziert 11016 B, Reserve 248 B). |
| SIM-27-L-01 | Sprachwahl Dashboard-Shell (ausfuehrender JS-Test `scripts/test_web_shell_polling.mjs`, Fake-DOM, 74 Faelle): Vorschlag aus `navigator.language` (de/en/es, `fr`/leer/`constructor` → `en`), gespeicherter gueltiger Code hat Vorrang, ungueltige/manipulierte Werte (`xx`, `DE`, `constructor`, `__proto__`, leer, Zahl) werden ignoriert, Wechsel de/es/en setzt `<html lang>`, Login-/Passwort-/Abmelden-/Auth-Texte, Verbindungstext, Zeilen und Aktionsknoepfe neu und sendet keinen Request, Reload (gleicher Speicher) stellt die Wahl wieder her, zwei Speicher bleiben unabhaengig, ungueltige Auswahl → `en` und es wird nur ein validierter Code geschrieben. |
| SIM-27-L-02 | Fehlender, blockierter oder beim Schreiben werfender `localStorage`: keine Exception, Wechsel bleibt fuer die Seite wirksam. Aktive Bestaetigung bleibt beim Wechsel erhalten (`K`, `KC`, `disabled` unveraendert, kein Request, „Sicher?“/„Seguro?“ neu gerendert, zweiter Klick sendet genau einmal); alle sieben `homeMode`-Werte: Aktionssperren und `P` unveraendert. Mutationsgegenproben (ungeschuetztes Schreiben, alte `ui()`-Regel, fehlende Validierung) schlagen fehl. |
| SIM-27-L-03 | Setup-Shell (JS-Test): Vorschlag, gespeicherter Code, Validierung, Wechsel setzt alle Texte `a,b,c,e,x,y,g` aus der eigenen Tabelle in jeder Sprache, nur validierte Codes werden gespeichert, fehlender/blockierter Speicher ohne Exception, die Wahl aus der Setup-Shell gilt in der Dashboard-Shell (gemeinsamer Schluessel). Eine sichtbare Ergebnis-/Fehlermeldung (`y`, `ok`, `na`, `ic`, `ap`, `rc`, `fl`) behaelt beim Wechsel DE → ES → EN ihre Art und wird aus der Sprachtabelle neu gerendert (ohne Meldung bleibt `#m` leer), Formularzustand (Sichtbarkeit, Felder, Bestaetigung) unveraendert und kein weiterer Request; eine noch ausstehende Antwort erscheint in der zum Antwortzeitpunkt gewaehlten Sprache. |
| SIM-27-L-04 | Native Vertragstests `test_web_application_routes::test_language_selector_is_in_every_shell_state_without_server_state` (genau ein Auswahlfeld mit drei Optionen vor `<h1>` in Setup-, Anonym-, Login- und Passwort-aus-Shell, nur `localStorage.lang`, kein `sessionStorage`/`document.cookie`, kein Sprach-Cookie in der Antwort), `::test_language_choice_never_reaches_the_api_or_the_polling_contract`, bestehende Locale-/Budget-/Golden-Tests (Shell 11312 B, Reserve 144 B, Kopf <= 1536 B mit maximaler Sequenz, eingefrorener Generator byteweise inklusive Setup-Shell). |
| HW-27-R01 | Gate H-RAM-1 ausgefuehrt 2026-10-19 (aktorfreies Board, ein Client, Mess-Overlay M, gescriptetes Replay und echter headless Chromium, Standby): begrenzter positiver Teilnachweis, keine beobachteten OOM-/UI-Skip-/Reset-Ereignisse, Erholung ca. 99 %, Rueckfall auf a9a1156 verifiziert ([Evidence](audits/PR206_H_RAM_1_EVIDENCE_20261019.md)). **S4 (aktiver Lauf mit `run`) `NOT_RUN`**, `RAM_PASS=NOT_PROVEN` fuer das vollstaendige Laufprofil, Produktimage P nicht hardwarequalifiziert, Mehrclient/Touch/Langzeit nicht geprueft; ein ungeloester Client-Timeout als FOLLOW-UP Transportstabilitaet. |
| HW-27-W01 | `NOT_RUN`: Browser-/Layoutpruefung der Startseite (Mobil/Desktop) und Heap-/Ressourcenmessung der 11312-B-Shell auf dem Geraet. |

### Ebene 3: Build- und statische Integrationstests

Mindestens:

- `native`, `esp32_bringup` und `esp32_release` bauen reproduzierbar
- reale Zielkonfiguration verwendet 4 MB Flash
- keine PSRAM-Abhaengigkeit
- dokumentierter Partitionsplan ohne Release-1-Web-OTA
- Firmware- und Ressourcenbericht
- Factory-Konfiguration und Schemaversionen
- Deutsch, Spanisch und Englisch
- konfiguriertes Branding, Sprach-/Theme-Pakete und gezielt erzeugte Fontassets
  innerhalb des 4-MB- und ohne-PSRAM-Budgets
- Web- und lokale UI-Ressourcen
- keine eingebetteten Geheimnisse
- keine produktiv verwendeten `TBD`-Werte
- keine unbestaetigten Pins, Controller oder Designwerte als freigegebene
  Werte; nicht gemessene Pegel werden nicht als PASS behauptet
- Zukunftsfunktionen bleiben deaktiviert

Ein Build ist keine Hardwarefreigabe.

### Ebene 4: Hardwareabnahme ohne vorgeschriebenes Spannungsmess-Gate

Vor einer thermischen Belastung:

```text
ELECTRICAL_LEVEL_MEASUREMENT=NOT_REQUIRED_WAIVED
SSOT_CONFORMANCE=<PASS/PENDING/NOT_APPLICABLE>
FUNCTIONAL_HARDWARE_VERIFICATION=<PASS/PENDING/NOT_APPLICABLE>
ADAPTER_SAFETY_VERIFICATION=<PASS/PENDING/NOT_APPLICABLE>
THERMAL_COMMISSIONING=<PASS/PENDING/NOT_APPLICABLE>
MULTIMETER_REQUIRED_FOR_R1_ACCEPTANCE=NO
BOOT_LEVEL_MEASUREMENT_REQUIRED=NO
GPIO_VOLTAGE_MEASUREMENT_REQUIRED=NO
```

Die Felder werden nur für den jeweiligen Scope geführt. Der #32-Scope führt
kein separates `ADAPTER_SAFETY_VERIFICATION`; der produktionsnahe
MOSFET-/Lüfter-/Summer-Adapterpfad (Summer: R1 entfällt, Ownerentscheid 2026-11-20 D7) gehört vollständig in
`FUNCTIONAL_HARDWARE_VERIFICATION`. Das separate Adapter-Safety-Feld ist dem
#33-H-Brückenvertrag vorbehalten. `THERMAL_COMMISSIONING` bleibt ein späteres
Commissioning-Gate und ist kein Ersatz für die funktionale Hardwareprüfung.

- GPIO-Zuordnung gegen die SSOT sowie funktionale Kanal-/Verbraucherwirkung
- funktionales Boot-, Reset-, Brownout- und Bootloaderverhalten ohne
  unkontrollierten relevanten Verbraucherbetrieb
- sichere H-Bruecken- und MOSFET-Zustaende
- BTS7960-Pulldowns/fail-low Beschaltung, boot default disabled, Mutual
  Exclusion, Break-before-make und fail-closed Fehlerpfad
- drei DS18B20 mit ROM-Zuordnung
- 1-Wire-Bustopologie und Produkt-Hot-Plug
- Displaycontroller, Touchcontroller, Rotation und Kalibrierung
- Raw-Touch-Kalibrierungsrecovery im 10-Sekunden-Fenster getrennt von
  PIN-unabhaengigem Vollreset; keine physische Bedienannahme
- Innen- und Aussenluefter
- Summer (R1: entfaellt, `NOT_REQUIRED_R1` – Ownerentscheid 2026-11-20 D7)
- R_IS/L_IS sind für R1 nicht angeschlossen, nicht gemessen und nicht
  implementiert; sie sind kein Akzeptanzkriterium, kein Required Test und kein
  DoD-Gate. Eine spätere Verwendung erfordert ein eigenes Issue, einen
  vollständigen Plan und ein eigenes Owner-Gate (`FUTURE_RELEASE`).
- PIN-unabhaengiger lokaler Vollreset ohne Aktorwirkung
- UART-Flash- und Recoveryweg

### Ebene 5: Thermische Inbetriebnahme

Mit leerem Schrank und definierten Testmassen:

- Aufheizen, Abkuehlen und Halten
- Temperaturverteilung
- Produkt-Luft-Differenz
- Kuehlkoerper- und Luefterreaktion
- PI-Parameter je Sensorrolle und Richtung
- Zielband, Qualifikation und Gnadenzeit
- Luftbegrenzungen
- Mindestimpuls, Mindestzeiten und Totzeit
- Sicherheits-Eingriffs- und harte Notgrenzen
- fehlende thermische Reaktion
- thermisches Modell fuer Unterbrechungen, sofern verwendet
- Temperatursicherung: Rating, Montageort und thermische Wirksamkeit

### Ebene 6: Praktische Fermentationslaeufe

Erst nach bestandenen Software-, Hardware- und thermischen Gates:

- Joghurt mild
- Joghurt stichfest
- Milchkefir
- Wasserkefir

Bewertet werden Bedienung, Vorheizen, Zielqualifikation, produkt- und
luftgefuehrter Betrieb, Temperaturverlauf, Abschluss, Kuehlen und Halten. Ein
gelungenes Produkt ersetzt keine technische Sicherheitspruefung.

## Automatische Pruefungen je relevantem PR

1. native Unit-Tests
2. simulierte Prozess- und Fehlerablaeufe
3. Konfigurations- und Schemavalidierung
4. Persistenz-, Transaktions-, Rueckfall- und Migrationspruefungen
5. PlatformIO-Builds
6. Geheimnis- und lokale-Konfigurationspruefung
7. Pruefung auf produktive `TBD`- oder unbestaetigte Hardwarewerte
8. Groessenbericht fuer Firmware und statische Ressourcen

Ein fehlgeschlagener Sicherheits-, Persistenz-, Recovery- oder Kernfunktionstest
blockiert den Merge und das Release.

## Release-Gates

### Gate 0: Spezifikation und Rueckverfolgbarkeit

Vor Implementierungsfreigabe:

- verbindliche Anforderung oder Entscheidung vorhanden
- zugehoerige Testidee vorhanden
- Hardware-, Inbetriebnahme- und Budget-TBDs sichtbar
- Reviewkorrekturen von PR #38 in aktuelle kanonische Fachquellen integriert
- keine sicherheitskritische Annahme als bestaetigte Tatsache

### Gate 1: Softwarekern

Vor realem Aktorbetrieb:

- Zustandsmaschine nativ getestet
- Bootreihenfolge und `SAFE_BOOT` getestet
- `COMPLETED`-Wiederherstellung getestet
- Sensor- und Fehlerlogik getestet
- Aktorfreigabelogik getestet
- Mindestzeiten, Totzeit und Watchdog getestet
- Persistenz, Transaktionsmarker und Rueckfall getestet
- kritischer Schreibfehler sperrt Aktoren; #17-Status und RAM/FSM bleiben bis
  `Applied` unknown-safe, ohne neuen persistenten Safety-Latch
- der bestehende #23-Current-Boot-Watchdog-Latch wird nur ueber den
  vorhandenen expliziten Resetpfad mit frischer Evidenz geloescht
- Recoveryangebot, Resume und Fresh Start bleiben vor `Applied`/FSM/frischer
  Evidenz `Unresolved`; ein Fresh Start wird über die echte Application-Bridge
  bis zur `ActuationInterlock`-Permission nachgewiesen. Die automatische
  #124-Current-`FERMENTING`-Recovery bleibt bis zu derselben frischen
  Aktivierungsevidenz aktorfrei
- normale Config-Ablehnungen mit gueltigem Operational-Runtime erzeugen keinen
  Safety-Fault; echte Producer-/Integrity-/Indeterminate-Signale bleiben
  fail-closed
- `C2-Legacy/#18`: Ausfallintervall, alte Zeitunsicherheit und gewichtete
  Charge-Recovery sind kein #24-R1-Gate
- kein Aktortest aus `SAFE_BOOT` erreichbar
- alle sicherheitsrelevanten automatischen Tests bestanden

### Gate 2A: Hardware- und Adapterfreigabe ohne Peltier

Vor Anschluss beziehungsweise Bestromung des Peltiers:

- GPIOs gegen die SSOT zugeordnet und reale Kanal-/Verbraucherfunktion
  funktional bestaetigt
- Boot-, Reset- und Bootloaderverhalten funktional fail-closed bestaetigt
- BTS7960 ohne Peltier geprueft
- Pull-down-/fail-low Beschaltung als vorhandener Aufbau dokumentiert
- boot default disabled, Mutual Exclusion, Break-before-make und fail-closed
  Adapterpfad nachgewiesen; beide Richtungen koennen nie gleichzeitig aktiv sein
- Richtung und Polaritaet werden erst im begrenzten, abgesicherten
  Peltier-Servicepuls funktional bestimmt
- Schrankluft- und Kuehlkoerpersensor bestaetigt
- Aussenluefter und Nachlauf bestaetigt
- 7,5-A-Ueberstromsicherung installiert
- Kuehlkoerper und Waermetauscher montiert
- Servicebericht bis zu diesem Gate gespeichert

### Gate 2B: Erster realer Peltier-Puls

Vor **jedem ersten bestromten Peltier-Puls** muessen zusaetzlich erfuellt sein:

- einmalige Temperatursicherung installiert
- Temperatursicherung auf Durchgang geprueft
- Montageort dokumentiert
- Rating innerhalb der aktuellen Inbetriebnahmerevision freigegeben
- Aussenluefter unmittelbar zuvor erfolgreich getestet
- Pflichtsensoren aktuell `VALID`
- kein Fehler, keine Verriegelung und kein `SAFE_BOOT`
- validiertes `STANDBY` und PIN-geschuetzter Serviceablauf
- Leistung und Dauer firmwarefest begrenzt
- grosser jederzeit wirksamer Abbruch

Fehlt eine dieser Voraussetzungen, bleibt das Peltier spannungslos. Die
Temperatursicherung darf nicht erst nach ersten Pulsen nachgeruestet werden.

Nach dem Heizpuls folgen Peltier AUS, Nachlauf, Mindest-Ausschaltzeit und Totzeit,
bevor ein begrenzter Kuehlpuls erlaubt ist.

### Gate 3: Thermische Inbetriebnahme

Vor echten Fermentationslaeufen:

- leerer Schrank sowie kleine und grosse Testmasse vermessen
- Heizen, Kuehlen und Richtungswechsel abgestimmt
- Luftbegrenzungen festgelegt
- Sicherheits-Eingriffs- und harte Notgrenzen validiert
- Temperaturverteilung und kritischste Stellen bestimmt
- Temperatursicherung thermisch bewertet und dokumentiert
- keine unbekannte sicherheitsrelevante thermische Abweichung

### Browserabnahme: bekannte Nebenressource und funktionale Fehler

Der bekannte `GET /favicon.ico` mit Status `404` (#204) wird in kuenftigen
R1-Browsernachweisen als `KNOWN_OPTIONAL_RESOURCE_404` separat aufgezeichnet;
er ist allein kein R1-Releasefehler und verlangt keine Favicon-Implementierung.
Die Ausnahme gilt nur fuer diese bekannte Methode/Pfad/Status-Kombination.
Unbekannte URL-Pfade duerfen regulaer 404 liefern und sind keine behaupteten
Produktfunktionen. Erwartete Negativtests werden mit ihrem konkreten Orakel
bewertet. Ein unerwarteter Fehler von Shell/Login, Status, benoetigten Assets,
Konfigurations- oder Laufcommands bleibt ein funktionaler Befund; keine
pauschale 4xx-/404-Allowlist und keine Abschwaechung von Auth/CSRF/Replay.

Historische Browser-Stopps, FAIL/PARTIAL/NOT_RUN und das PR209-D9-Ergebnis
werden nicht nachtraeglich geaendert. Vor Wiederverwendung alter Runner oder
Testplaene muss deren konkreter Vertrag auf diese Regel geprueft werden;
Runner-/Testcode wird in diesem Dokumentationsauftrag nicht geaendert.

### Gate 4: Dauer- und Belastungstest

Vor Release 1:

- mindestens sieben zusammenhaengende Tage
- keine unerklaerten Resets, Watchdogs oder Brownouts
- keine unerlaubte Aktorfreigabe
- keine relevante fortschreitende RAM-Leckage
- Ressourcen und tatsaechlich vorhandene R1-Daten innerhalb nachgewiesener Budgets
- kritische Persistenz und Sperren nach Unterbrechung wiederherstellbar
- echte Web-, Touch-/Display-, WLAN-, Sensor- und Regellast parallel stabil;
  zusaetzliche Lauf-/Diagnose-/Serviceberichtsexporte, Journal/Historie,
  Bereinigung und Archiv sind keine R1-Abnahmepflicht
- aktuelle Fehler-/Resetdiagnose und vorhandene Run-/Recoverydaten geprueft;
  kein Journal-PASS fuer einen nicht implementierten Dienst

### Gate 5: Releasekandidat

- Standardprogramme praktisch geprueft
- lokale und Webbedienung geprueft
- Stromunterbrechungs- und Recoveryablaeufe geprueft
- aktuelle Diagnose und vorhandene verbindliche R1-Bedienung geprueft;
  R2-vorgemerkte Exporte/Backup/Import und Zusatz-Dashboards sind kein R1-Gate
- bekannte Abweichungen bewertet
- keine offene unbekannte Sicherheitsursache
- alle sicherheits- und kernfunktionsrelevanten Tests `PASS`

## Verpflichtende Fehlerinjektionen

### Sensoren

- Schrankluftfuehler in Standby, Vorheizen, Fermentation und Kuehlen ausfallen lassen
- Produktfuehler entfernen, Fallback und Rueckkehr pruefen
- Kuehlkoerpersensor im Peltierbetrieb ausfallen lassen
- CRC-Fehler, Busunterbrechung, `STALE` und unrealistische Spruenge
- widerspruechliche Produkt-, Luft- und Kuehlkoerperwerte

### Aktoren und Thermik

- veraltete Regelanforderung
- gleichzeitige Richtungsanforderung
- kurze und dauerhafte Gegenanforderung
- Mindest-Ausschaltzeit und Totzeit
- Aussen- und Innenluefterfehler
- fehlende thermische Peltierreaktion
- Sicherheits-Eingriffsgrenze und harte Notgrenze
- Abbruch eines Servicepulses
- E5/#35/Future: Peltier-Test ohne bestaetigte Temperatursicherung muss
  blockiert werden
- Aktortest aus `SAFE_BOOT` muss blockiert werden

### Versorgung, Zeit und Boot

- Unterbrechung in jeder wesentlichen Phase
- Brownout und wiederholte Brownouts
- Watchdog-Trip und erneuter Boot: RAM-Latch ist nicht persistent, Boot bleibt
  trotzdem all-off und revalidiert vollstaendig
- Neustart mit persistiertem `COMPLETED`
- keine automatische Charge-Recovery, kein gewichteter/NTP-basierter R1-
  Fortschritt
- WLAN-Ausfall bei weiterlaufendem sicheren Prozess

### Persistenz und Speicher

- neuesten Kontrollpunkt beschaedigen
- neueste Konfigurationsrevision beschaedigen
- Rueckfallrevision pruefen
- Unterbrechung waehrend kritischem Schreibvorgang
- kritischen Schreibfehler bei aktiver Aktoranforderung injizieren und sofortige
  Sperre vor einem weiteren Aktorbefehl nachweisen
- unvollstaendigen Transaktionsmarker hinterlassen
- kritischen Speicher nicht lesbar oder nicht schreibbar simulieren
- #17-Cutpoints vor `PreparedHead`, nach `PreparedHead`/Slot und nach
  `CommittedHead` injizieren; Teiltransaktionen bleiben unknown-safe
- `Success` ohne zweiten Readback sowie `CommitOutcomeUnknown` mit allen drei
  vorhandenen `writeExact()`-Aufloesungen pruefen
- Future: Historienspeicher bis zur Bereinigung fuellen (kein R1-Gate)
- nichtkritischen RAM-Fehler erzeugen; Produkt-Exportfehler erst im R2-Ausbau

### Bedienung und Berechtigungen

- Quittieren ohne Fehlerreset
- Resetversuch bei bestehender Ursache
- Servicefunktion ohne PIN
- Aktortest waehrend Lauf und `SAFE_BOOT`
- konfliktierende Display- und Webaktion
- alle Stopoptionen
- Service-PIN- und Vollreset-Tests gehoeren zu den spaeteren Service-/Hardware-
  Gates, nicht zum #24-R1-`ActuationInterlock`

## R1-Web-Restumfang (PR #209, Software-Nachweise)

Die folgenden Nachweise sind nativ/Fake-DOM; Browser/Geraet bleiben NOT_PROVEN.

| ID | Nachweis |
|---|---|
| SIM-27-A-01 | Asset-CRC, oeffentliche bytegleiche Antwort in allen Authzustaenden, Cache nur exakt, GET-only, alte/falsche URL/Query/Unterpfad verworfen: `test_asset_route_crc_cache_and_public_bytes`; echter IDF-Adapterhost fuer Cache-/Sendefehlervertrag. |
| SIM-27-A-02 | Getrennte Shell-/Setup-/Asset-Grenze und +1, JSON ohne Anhang, Reserven mit Maximal-Sequenz, finales Asset plus 1024 B <= 16384 B: `test_independent_shell_and_asset_boundaries`, `test_new_handler_allocation_windows_and_final_budgets`. |
| SIM-27-N-01 | Ausgefuehrtes Produktionsscript in getrennten VM-Skripten: vorhandene Polling-/Single-Flight-/Locale-Faelle plus Navigation, 16 geordnete Meldungen, Zeilenaktionen/ID, Stale/Busy/erledigt und Fragment-Allowlist: `scripts/test_web_shell_polling.mjs`. |
| SIM-27-P-01 | Detail-API Session/Methode/Body/ID, 400/404/503, 96-B-Name/Escaping, null/startable, max. Revision, vier Completion-Tokenbindungen: `test_program_detail_route_contract_and_session_gate`, `test_program_detail_projection_bounds_nulls_and_completion_binding`; JS fuer Eingaben, Revisions- und Bestaetigungsbindung. |
| SIM-27-S-01 | Geschlossene Settings-Dekodierung, Q2-Negativtest, getrennte 480-/1024-B-Budgets: `test_settings_decode_closed_schema_and_separate_run_budget`; alle Preview-/Commit-Status: `test_settings_all_preview_and_commit_outcomes`. |
| SIM-27-S-02 | Gates ohne Application-Aufruf, Replay ohne Zweitmutation, Payload-Konflikt, Store-Manifest WebInterface/3 und Touch/2, NoChange/stale/Laufsperre ohne neues Manifest, Netzwerk unveraendert und Session gueltig: `test_settings_route_gate_replay_origin_and_network_characterization`. |
| SIM-27-S-03 | JS DE/EN/ES, nameEditable/Stale/Busy, nur Name schreibbar; unbestimmtes Ergebnis sperrt Sequenz, zeigt Pruefhinweis und laedt Status/Settings neu. D9 bleibt separat autorisiert. |

## Hardware-Abnahme

Jeder relevante Hardwarestand dokumentiert mindestens:

1. Hardwarekennung und Platinenrevision
2. Verdrahtungsreferenz und Fotos
3. Versorgungsspannungen
4. GPIO-/SSOT-Zuordnung, funktionale Kanalwirkung und Bootverhalten
5. BTS7960-Pulldowns/fail-low, Enable, Richtungen, Adapterinterlock und
   Abschaltung
6. Innen- und Aussenluefter inklusive Nachlauf
7. Summer (R1: entfaellt, `NOT_REQUIRED_R1` – Ownerentscheid 2026-11-20 D7)
8. drei DS18B20 mit Rolle und ROM-Adresse
9. Bustopologie und Produkt-Hot-Plug
10. Display, Touch und Kalibrierung
11. 7,5-A-Sicherung und Leitungsquerschnitte
12. Temperatursicherung vor dem ersten Puls: Typ, Rating, Montageort und
    Durchgangspruefung
13. Peltierstrom, Heiz- und Kuehlrichtung
14. begrenzter Heiztest
15. Mindest-Ausschaltzeit und Totzeit
16. begrenzter Kuehltest
17. thermische Reaktion
18. gespeicherter Servicebericht
19. Abweichungen und Freigabestatus

Eine Aenderung an Leistungspfad, Sensorbussen, Lueftern, Temperatursicherung,
Controllerboard oder Peltier kann eine neue Teil- oder Vollabnahme verlangen.

## Siebentaegiger Dauer- und Belastungstest

Belastungsprofil:

- kontinuierliche Sensorerfassung
- Displaybetrieb und wiederholte Bedienung
- parallele Webzugriffe und Live-Aktualisierung
- vorhandene verbindliche R1-Web-/Touchbedienung wiederholt unter realer Last;
  kein vorausgesetzter Produkt-Lauf-/Diagnose-/Serviceberichtsexport
- periodische kritische Laufkontrollpunkte; Historienbereinigung ist Future
- mehrere Heiz-, Kuehl- und Richtungswechsel
- WLAN- und NTP-Ausfall
- mindestens eine kontrollierte Stromunterbrechung
- Meldungen, Quittierungen und Diagnoseabrufe

Aufzuzeichnen:

- freier und niedrigster Heap
- Main-/HTTPD-/relevante Task-Stackreserven
- groesster zusammenhaengender Block
- Task-, Watchdog- und Resetereignisse
- Sensor- und Busfehler
- Regler- und Aktorereignisse
- Flashbelegung der vorhandenen R1-Daten; Historienbelegung erst im spaeteren Ausbau
- kritische Schreibfehler; Historienbereinigungen erst im spaeteren Ausbau
- funktionale Webfehler; Exportfehler erst bei spaeterer Produktimplementierung
- Temperaturstabilitaet und Richtungswechsel

Der Test besteht nur ohne unerlaubte Aktorfreigabe, unerklaerten Reset,
unbehandelten Watchdog, relevante RAM-Leckage, verlorene kritische Persistenz
oder unbekannte Sicherheitsabweichung.

## Testnachweis

Jeder formelle Test enthaelt:

```text
Test-ID
Titel
Anforderung / Entscheidung / Fehlercode
Testebene
Voraussetzungen
Hardwareversion
Firmwareversion und Commit
Konfigurations- und Tuningrevision
Testdaten und Referenzgeraete
Testschritte
erwartetes Ergebnis
gemessenes Ergebnis
Logs, Exporte, Bilder oder Servicebericht
PASS / FAILED / BLOCKED / NOT_RUN
Abweichungen
verantwortliche Person
Datum und Zeitbasis
```

Test-ID-Gruppen:

```text
UT-xxx    Native Unit-Tests
SIM-xxx   Simulation und Zustandsmaschine
BLD-xxx   Build und statische Integration
HW-xxx    Hardware und elektrische Abnahme
TH-xxx    Thermische Inbetriebnahme
FI-xxx    Fehlerinjektion
END-xxx   Dauer- und Belastungstest
FER-xxx   Praktische Fermentationslaeufe
REL-xxx   Release-Gates
```

`PASS_WITH_WARNINGS` kann in Serviceberichten vorkommen, ersetzt bei einem
formellen Gate aber kein `PASS`, wenn die Warnung eine Gate-Anforderung betrifft.

## RES-01: Shell-Heap und UI-Unterbrechung (PR #203)

Native Nachweise und reale ESP-IDF-Linux-Adaptertests bleiben von Hardwarebeweisen
getrennt. Die geprüfte Softwarebasis und vollständige Befehle stehen im
RES-01-Softwarebericht; ein PASS dieser Tests ist keine OOM-/Hardwarefreigabe.
Ownerentscheid 18.10.2026: G1′ ist keine verpflichtende PR-#203-Abnahme mehr,
Vorbereitung vor Ausführung storniert. Der historische Quell-/Testbezeichner
`PROVISIONAL_PENDING_G1` begründet keine fortbestehende Hardware-Gatepflicht.

| ID | Nachweis |
|---|---|
| SIM-27-H-01 | Fake-Größter-Block und ABI-abgeleitete vorläufige Schwelle (`PROVISIONAL_PENDING_G1`): unter/exakt auf Schwelle, Hysterese mit Resume-Marge, Wiederaufnahme, Skipzähler und höchstens eine Logfreigabe je 10 s. |
| SIM-27-H-02 | Alle UI-Seiten/de-en-es/Zustände sowie sämtliche bestehenden Rendererfälle (Keyboards, lange Inhalte, Dialoge, Pager, QR, Pressfeedback) überschreiten die strukturelle DrawCommand-Schranke nicht und behalten die einmal reservierte Kapazität. |
| SIM-27-H-03 | Echte gemeinsame Pre-Snapshot-/Touch-Entscheidung A/B: Hold beginnen, Low-Memory-Skip bei gehaltenem Finger, >5 s nach Resume kein Reset/Epochenwechsel/Netzwerk-/HTTP-Stopp; erst frisches NoContact nach Skip plus neuer Kontakt, <5 s kein Reset, bei 5 s genau ein Reset. Fehlende/fehlerhafte/veraltete Release-Evidence entsperrt nicht; wiederholter Skip invalidiert eine zuvor beobachtete Release. SIM-19-R08 einschließlich Verschieben/Loslassen/Abbruch bleibt grün. |
| SIM-27-H-04 | Allokationsgezählter Skip verändert Snapshot/Präsentationskopie/Renderkey nicht, auch bei HeaderNetwork; Resume übernimmt aktuellen Zustand und fordert genau den notwendigen Redraw an. |
| SIM-27-H-05 | Zusammengesetzte Shell/Provisioning-Shell stimmt byteweise mit eingefrorenem vorherigem Generator überein; alle Authzustände, Anmeldung und de/en/es-Script bleiben erhalten, Gesamtgrenze 8192 B. |
| SIM-27-H-06 | Native Längenfehlerinjektion durch echten handleShell: bereits gesetzter Anhang plus Überlänge -> vollständiger 503-JSON-Body/Content-Type/Status ohne Anhang. Wiederverwendete Antwort mit Anhang -> JSON/Fehler ohne Suffix. Produktgrenze unverändert. |
| SIM-27-H-07 | Realer gepinnter IDF-Adapter auf Linux/Loopback: Kopf/Anhang-Reihenfolge, leerer Kopf, genau ein Terminator, suffixlose Antwort unverändert; injizierter Fehler in Kopf/Anhang/Terminator wird als erster Fehler zurückgegeben, keine weiteren Sendeschritte. Vollständige 503-Bytes/Status/Content-Type ohne HTML/JS. |

Aktueller PR-Slice gemäß [RES-01-Plan](tasks/issue-27-res01-heap-hardening-plan.md):
vorhandene positive F1-/C0-Evidence, F4-Implementierung/native Skip-/Hold-Regressionen
und einmaligen B0–B4-Funktionsnachweis wiederverwenden. Eine Person bedient lokal
oder über einen Webclient; keine Pflicht zu Mehrclient-Stress oder systematischer
Gleichzeitbedienung. Interne Speicher-Konkurrenz bleibt möglich.

F4 unverändert vorläufig: **13312 B Skip / 16640 B Resume**, aktueller Status
`F4_THRESHOLD=PROVISIONAL`. Isoliertes b, vollständige transiente Peaks sowie
Hardware-Skip→Hold/Pfad-Coverage **NOT_PROVEN**; kein empirischer Endwert,
kein allgemeiner OOM-Schutz. Fehlende G1′-Coverage allein ist kein PR-Mergeblocker.
D3 akzeptiert die begrenzte TOCTOU-/kumulative OOM-/Reset-Restgefahr; reale Fehler
werden nicht nachträglich zu PASS erklärt. Historische G1-/G1P-FAILs bleiben FAIL,
G1′ bleibt NOT_RUN / NOT_PROVEN. G0-R3-Heapminimum und lange GETs bleiben Befunde,
keine neuen nachträglichen Grenzwerte.

B0–B4 bleibt **funktional PASS_PARTIAL / formal HOLD**, `G2_WEB=HOLD`, mit seinen
Recorder-/Timinggrenzen. Vollständiges R1-U mit D9/Programmstart, U2R/R_ref,
Regelungs-/Sensor-/Aktorqualifikation bleibt **separate spätere Inbetriebnahme**,
nicht durch diesen PR als bestanden erklärt. P-A/P-A2/P-B und weitere F4-Messungen
nur freiwillige Diagnose mit eigener Freigabe; kein neuer Test aus diesem Entscheid.
Konkrete verbleibende PR-Blocker und FOLLOW-UPs stehen in Plan §9, keine parallele
Gate-Liste hier. `PR203_FINAL_GO=HOLD` bis unabhängiger Plan-/Fix-Verification,
`ACTUATOR_RELEASE=NO`; keine Hardwareaktion oder automatische Folgephase.

## Akzeptierte Entscheidungen

- [x] sechs Testebenen
- [x] automatische native, simulierte, Persistenz- und ESP32-Buildtests
- [x] sicherheits- und kernfunktionsrelevante Tests muessen bestanden sein
- [x] verpflichtende Fehlerinjektionen
- [x] dokumentierte Abnahme jedes relevanten Hardwarestands
- [x] Temperatursicherung vor dem ersten realen Peltier-Puls
- [x] `SAFE_BOOT` bleibt aktorfrei
- [x] Boot bewertet aktuelle Producer-/Persistenzintegritaet vor dem
      Resume-Angebot; es gibt keine allgemeine persistente Verriegelung
- [x] `C2-Legacy/#18`: Ausfallzeit wird als Intervall dokumentiert, ist aber
      kein #24-R1-Safety-Gate
- [x] `COMPLETED` wird nach Neustart wiederhergestellt
- [x] kritischer Persistenzfehler sperrt Aktoren und haelt den bestehenden
      #17-Coordinator unknown-safe; kein neuer RAM-/Persistenz-Latch
- [x] der #23-Current-Boot-Watchdog-Latch bleibt bis zum bestehenden
      expliziten Resetpfad aktiv und wird mit frischer Evidenz geloescht
- [x] `E4/E5/Future`: physischer Vollreset, Service-Gate und PIN-Regeln sind
      kein #24-R1-Safety-Clear
- [x] mindestens siebentaegiger Dauer- und Belastungstest
- [x] formeller versionierter Testnachweis
