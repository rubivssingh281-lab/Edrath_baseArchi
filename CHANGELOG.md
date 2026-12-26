# Changelog

All notable changes to **Edrath: The World That Forgot Tomorrow** are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Planned
- Nanite asset ingestion for Veyl gothic cathedral ruins and Hollowgreen root structures.

## [0.33.0] - 2026-12-26

### Added & Integrated (Phase 39 Weather Acoustic Recovery, AI Assist Lifecycle, Modal Input Lock & Act 1/Quest Polish)
- **Weather & Companion AI Lifecycle (`UEdrathWeatherSubsystem`, `AEdrathCompanionAIController`)**:
  - Extended `UEdrathWeatherSubsystem::SetActiveWeather` to restore `ExteriorOpenField` acoustics across `AshenChronalStorm`, `HollowgreenSporeRain`, and `ClearChronalSky`, and added `ResetToClearSky()`, `IsSevereWeatherActive()`, and `GetEnvironmentalInstabilityRate()`.
  - Cleared expired `AssistTargetActor` references upon combat-support timeout in `AEdrathCompanionAIController::Tick`, and added `SyncFollowBehaviorFromWorldWeather()`, `ResetSuspicion()`, and `HasAssistTarget()`.
- **Modal Input Locking & World Quest Actors (`AEdrathPlayerController`, `ABuriedFutureGraveActor`, `ALastHonestKingMonumentActor`, `ADyingSoldierActor`, `APriestCorpseActor`, `AKaelHouseInteriorActor`)**:
  - Blocked movement, look, combat, and interaction triggers when a modal HUD overlay is active (`IsGameplayInputBlockedByModalOverlay()`) while automatically pausing/resuming `UKaelInteractionScannerComponent`.
  - Replaced hardcoded `ABuriedFutureGraveActor` interaction default with configurable `bDefaultAnchorLovingFather`, and added localized outcome summaries and checkpoint reset helpers across `ABuriedFutureGraveActor`, `ALastHonestKingMonumentActor`, `ADyingSoldierActor`, `APriestCorpseActor`, and `AKaelHouseInteriorActor`.
- **Verification**:
  - Added `FEdrathStage17WeatherAIManagersAndWorldActorsTest` (`58` unique UE automation suites).

## [0.32.0] - 2026-12-23

### Added & Integrated (Phase 38 Combat Feedback Timing, Forensics Bulk Analysis, Touch Reactivity & World Side-Quest Polish)
- **Combat Feedback & Forensics (`UEdrathCombatFeedbackSubsystem`, `UEdrathForensicSubsystem`)**:
  - Added `GetRemainingHitStopSeconds()`, `HasActiveActorHitStop()`, `ClearActorHitStop()`, and `ResetHitStopState()` on `UEdrathCombatFeedbackSubsystem`.
  - Added `GetSynthesizedBreakthroughClueCount()`, `MarkAllCluesAnalyzed()`, and `GetInvestigationCompletionRatio()` on `UEdrathForensicSubsystem`.
- **Touch Controls & Procedural World Actors (`UEdrathTouchControlsWidget`, `AHouseWithOneMoreRoomActor`, `AAct1GorgeBridgeActor`, `ATombSarcophagusActor`, `AWeddingAltarActor`, `AVillageVotingShrineActor`)**:
  - Bound `UEdrathTouchControlsWidget` live to `UEdrathPlatformSubsystem::OnPlatformTierChanged` with `RemoveDynamic` teardown cleanup, checked `AreTouchControlsEnabled()`, and added `SetTouchControlsOpacity()`.
  - Added `EndPlay`/`ClearSpawnedRooms()`/`GetRoomProgressRatio()` to `AHouseWithOneMoreRoomActor`, `IsPlayerNearChasm()`/`ShiftBridgeWithClock()` to `AAct1GorgeBridgeActor`, and `GetBoundLivingNpc()`/`ResetTombDisturbance()` to `ATombSarcophagusActor`.
  - Added localized outcome summaries (`GetWeddingOutcomeSummaryText`, `GetVoteSummaryText`, `IsMayorCorruptExposed`, `DidResurrectDeceased`) to `AWeddingAltarActor` and `AVillageVotingShrineActor`.
- **Verification**:
  - Added `FEdrathStage16CombatFeedbackForensicsTouchAndWorldTest` (`57` unique UE automation suites).

## [0.31.0] - 2026-12-22

### Added & Integrated (Phase 37 Late-Game Act 4–6 Progression, Eco Platform Mode, Forensics/Dialogue Polish & Rig Holstering)
- **Act 4–6 Directors & Nhal Faction Politics (`AAct4NhalDirector`, `ANhalFactionManager`, `AAct5CrownOfWinterDirector`, `AAct6UnwrittenSeaDirector`)**:
  - Fixed `AAct4NhalDirector::ResolveCompanionBetrayal` state guard (`bBetrayalChoiceCommitted`) so non-reconciled betrayal choices cannot be overwritten, and added `GetAct4CompletionRatio()`, `GetFactionStandingMargin()`, and `GetDominantFactionTag()`.
  - Added `GetAct5CompletionRatio()`, `DidCommitDestroyArchive()`, `GetAct6CompletionRatio()`, `HasConfrontedFormerSelf()`, and `IsFourthEndingUnlocked()`.
- **Platform Eco Mode, Acoustic Filters & Rig/Terrain Utilities (`UEdrathPlatformSubsystem`, `UEdrathAudioSubsystem`, `UKaelModularRigComponent`, `UEdrathTerrainSubsystem`)**:
  - Added `SetEcoBatteryMode`, `IsEcoBatteryModeActive`, and `AreTouchControlsEnabled` to `UEdrathPlatformSubsystem`, plus `GetActiveLowPassCutoffHz()`, `GetActiveReverbWetDryMix()`, and `IsTemporalFlangeActive()` to `UEdrathAudioSubsystem`.
  - Added `ToggleWeaponHolster()`, `IsWeaponHolstered()`, and `HasOutfitPresetForArchetype()` on `UKaelModularRigComponent`, plus `GetSurfaceNoiseAttenuationScale()` on `UEdrathTerrainSubsystem`.
- **Forensics, Dialogue & World Actors (`UForensicContradictionWidget`, `UMemoryDialogueWidget`, `AMemoryFruitTreeActor`, `ADragonMemoryHoardActor`)**:
  - Added `GetUnresolvedRuleCount()`, `HasMatchingContradictionRule()`, and `ResetContradictionProgress()` on `UForensicContradictionWidget`, and choice/chapter getters (`GetChoiceCount()`, `GetSelectedChoiceCount()`) on `UMemoryDialogueWidget`.
  - Added `EndPlay` / `ClearSpawnedMemoryArea()` lifecycle cleanup on `AMemoryFruitTreeActor` and `GetHoardOutcomeSummaryText()` on `ADragonMemoryHoardActor`.
- **Verification**:
  - Added `FEdrathStage15LateGameDirectorsPlatformAndUIExtensionTest` (`56` unique UE automation suites).

## [0.30.0] - 2026-12-19

### Added & Integrated (Phase 36 Scanner Dormancy, World Timeline Events, Campaign Progress & Forensic/Save Polish)
- **Interaction & VRAM Telemetry (`UKaelInteractionScannerComponent`, `UEdrathHardwareOptimizationSubsystem`)**:
  - Added `SetScanningPaused`, `ClearFocusedInteractable`, `SetInteractionScanRadius`, and adaptive tick dormancy to `UKaelInteractionScannerComponent`.
  - Exposed `GetTotalVRAMAllocatedMB()`, `GetVRAMHeadroomMB()`, and `IsVRAMOverBudget()` Blueprint queries on `UEdrathHardwareOptimizationSubsystem`.
- **World Loops, NPCs & Campaign Directors (`APossibilityShiftActor`, `ATimeLoopSettlementManager`, `AAshenNPCCharacter`, `ASettlementVillagerCharacter`, `Act1`–`Act3` Directors, `AEdrathGameModeBase`)**:
  - Added `OnTimelineStateApplied`/`GetRegisteredShiftActorCount`/`IsInRejectedTimeline` on `APossibilityShiftActor` and `OnSettlementDayAdvanced`/`OnSettlementLoopBroken`/`GetLoopProgressRatio` on `ATimeLoopSettlementManager`.
  - Added `OnAshenMemoryRewritten`/`HasMemoryBeenRewritten`/`RestoreOriginalLivingMemory` on `AAshenNPCCharacter`, `ResetCycleTalkState`/`IsAwareLoopBroken` on `ASettlementVillagerCharacter`, and `BeliefBuildingActor::SetExistenceBeliefThreshold`.
  - Fixed `AAct3HollowgreenDirector::RegisterEchoDiscovery` calling `SetLifeEchoArchetype`, and added `GetAct1CompletionRatio`, `GetAct2CompletionRatio`, `GetAct3CompletionRatio`, and `AEdrathGameModeBase::GetCampaignProgressRatio`.
- **Reticle, Forensic Ledger & Save UX (`UEdrathReticleWidget`, `UForensicLedgerWidget`, `UEdrathSaveSubsystem`)**:
  - Added `AddReticleSpreadImpulse`/`GetActivePromptSummary`/`IsTelegraphVisible`, `GetMutatedCluesCount`/`SelectFirstFilteredEvidence`, and `GetActiveSaveSummaryText`/`RestoreSaveSlotIfValid`.
- **Verification**:
  - Added `FEdrathStage14CampaignDirectorsNPCsAndWidgetsTest` (`55` unique UE automation suites).

## [0.29.0] - 2026-12-18

### Added & Integrated (Phase 35 Quest Journal Queries, Live Widget Delegates, Audio/Weather Integration & Shader VFX)
- **Quest Journal & Unwritten Sea Discovery (`UEdrathQuestSubsystem`, `AUnwrittenIslandSpawner`)**:
  - Added `OnQuestStarted`, `GetActiveQuestTags()`, `GetResolvedQuestCount()`, `GetTotalTrackedQuestCount()`, `GetQuestCompletionRatio()`, and `IsMayorVoteExposed()` to `UEdrathQuestSubsystem`.
  - Added `DiscoverPossibilityIsland()`, `GetVisibleIslandCount()`, and `OnPossibilityIslandDiscovered` to `AUnwrittenIslandSpawner` for interactive Act VI island pruning.
- **Live Widget & Audio/Weather Synchronization (`UBlackClockWidget`, `UEchoCombatBufferWidget`, `UBlackClockComponent`, `AKaelCharacter`)**:
  - Bound `OnClockStabilityChanged` in `UBlackClockWidget`, fixed stale `GetActionHistoryBufferSize()` call in `UEchoCombatBufferWidget::BindToBlackClock`, and wired live `OnEchoGhostSpawned`/`OnTimelineStateShifted` listeners with full `RemoveDynamic` `NativeDestruct` cleanup.
  - Extracted `UBlackClockComponent::SyncTimelineSubsystems()` to fire `UEdrathAudioSubsystem::HandleTimelineStateAudioShift`, and added `AKaelCharacter::GetEffectiveMovementSpeedScale()` combining slope and weather hazard multipliers.
- **Companion Pacification & HLSL/MPC VisualFX (`AEdrathCompanionCharacter`, `Shaders/*.usf`, `UEdrathVisualFXSubsystem`)**:
  - Added `GetMarriageRestorationProgressRatio()`, `OnMarriageMemoryProgressUpdated`, `IsAtHighBetrayalRisk()`, and `ReceivePacificationGift()` to `AEdrathCompanionCharacter`.
  - Added branchless `CalculateEchoChronalRipple` (`Shaders/MemoryEchoGhost.usf`), `CalculatePossibilityCrackleEdge` (`Shaders/PossibilityDissolve.usf`), and `CombatBattleWearAlpha` MPC channel (`SetCombatBattleWearIntensity`) in `UEdrathVisualFXSubsystem`.
- **Verification**:
  - Added `FEdrathStage13QuestWidgetAudioCompanionAndVFXTest` (`54` unique UE automation suites).

## [0.28.0] - 2026-12-17

### Added & Integrated (Phase 34 Chained Melee Combat, Boss Poise Counterplay, Interior Acoustics & Boss/Combo HUD)
- **Combat Loop & Stamina Recovery (`AKaelCharacter`, `UEdrathEchoCombatComponent`)**:
  - Replaced single-hit primary attack with a 3-step chained combo (`1 -> 2 -> 3` escalating damage `1.0x -> 1.2x -> 1.55x` & poise damage), added forward `PerformMeleeSwordSweep` hit detection against `IEdrathChronalCombatInterface` targets, timed stamina regeneration + stagger recovery in `AKaelCharacter::Tick`, and idle tick dormancy across `UEdrathEchoCombatComponent` and `AKaelCharacter`.
- **Black Clock & Boss Encounter Counterplay (`UBlackClockComponent`, `ABattlefieldWraithCharacter`, `AMaevraPursuerBossCharacter`, `AFirstArchivistBossCharacter`)**:
  - Added `UBlackClockComponent::ExitMemoryReconstruction()`, VisualFX synchronization during Memory Reconstruction, `GetClockStabilityRatio()`, and `OnClockStabilityChanged` delegates.
  - Added Wraith poise-shatter counterplay and stagger punish (`1.5x`), wired `MaevraPursuerBossCharacter` poise breaks into `ShieldShattered_Kneeling`, and added `FirstArchivistBossCharacter` poise stagger (`1.5x` punish window) plus `StoryAct6FirstArchivistDefeated` narrative persistence.
- **Interior Acoustics, Terrain IK & HUD Synchronization (`AEdrathInteriorTransitionVolume`, `UKaelTerrainAdaptationComponent`, `AEdrathHUD`)**:
  - Integrated `UEdrathAudioSubsystem` interior/exterior acoustic shifts and `GetSimulatedElapsedExteriorDays()`, added airborne `IsFalling()` IK suppression + `OnSurfaceTypeChanged` + `GetSlopeMovementSpeedScale()`, and added `AEdrathHUD` combo chain and boss encounter tracking synced from Kael's combat actions.
- **Verification**:
  - Added `FEdrathStage12CombatBossAndTerrainSystemsTest` (`53` unique UE automation suites).

## [0.27.0] - 2026-12-14

### Added & Integrated (Phase 33 GitHub Copilot Customization Stack, Tick Dormancy & MemoryAPI Typing/Observability)
- **GitHub Copilot Workspace & Automation Stack (`Phase 33`)**:
  - Expanded `.github/copilot-instructions.md` and added path-scoped `.github/instructions/{ue5-cpp,memory-api,hlsl-shaders}.instructions.md`.
  - Added `.github/workflows/copilot-setup-steps.yml`, 2 custom Copilot agents (`edrath-architect-reviewer`, `memory-api-engineer`), 3 reusable prompt files (`.github/prompts/*.prompt.md`), and `.github/dependabot.yml`.
- **UE 5.5+ Runtime & Structural Refactors (`Source/Edrath/`)**:
  - Added adaptive tick dormancy (`WakeCameraTick` / `UpdateTickDormancy`) to `UEdrathDualCameraComponent` and `AEdrathCompanionAIController`, wired into `AEdrathPlayerController::ProcessMoveInput` and `UEdrathSaveSubsystem::ApplySaveToWorld`.
  - Unified `AKaelCharacter::TriggerLocomotionFootstepAudio`, hooked `AKaelCharacter::Landed`, and extracted `UEdrathSaveSubsystem::ResolvePlayerKael()`.
- **MemoryAPI Metrics, OpenAPI Metadata & Typing (`Services/MemoryAPI/`)**:
  - Added `edrath_memory_http_rate_limited_total` Prometheus metric exposition, `OPENAPI_TAGS` and `summary`/`description` metadata in `app/main.py`, strict `[tool.mypy]` configuration in `pyproject.toml`, and PEP 561 `app/py.typed`.
- **Verification & Integrity Checks**:
  - Added Check #11 to `Scripts/ValidateProjectIntegrity.ps1` and `.github/workflows/ue5-syntax-and-test-check.yml` to enforce `.github/copilot-instructions.md` and YAML `applyTo` frontmatter schemas.
  - Added `FEdrathDualCameraCompanionDormancyAndAudioTest` (`52` unique UE automation suites) and `test_openapi_metadata_and_tags_exposed`.

## [0.26.0] - 2026-12-10

### Added & Integrated (Phase 32 Complete Delegate Hygiene, Forensics/Nhal Coupling, Bi-Temporal Timeline-Diff & Save Integrity)
- **UE5 Lifecycle, Forensics & Regional Polish (`Phase 32`)**:
  - Added `EndPlay` `RemoveDynamic` delegate cleanup across `AForensicClueActor`, `AAct1BattlefieldLevelScriptActor`, and `ADyingSoldierActor`, eliminating lingering runtime dynamic delegate subscriptions across `Source/Edrath/Private`.
  - Connected `UEdrathForensicSubsystem::CommitBreakthrough` to `UEdrathMemoryBridgeSubsystem`, auto-marked inspected ledger clues via `UForensicLedgerWidget`, and added `GetAnalyzedClueCount`, `ResetForensicMatrix`, and `UForensicContradictionWidget::GetBreakthroughCompletionRatio`.
  - Wired `ANhalFactionManager::RestoreNhalCitizen` Twist 3 evidence/telemetry notifications and `ClearSpawnedCompanionEchoes`, and added tick dormancy plus `ClearMaterializedIslands` / `EndPlay` cleanup to `AUnwrittenIslandSpawner`.
- **Bi-Temporal Timeline Diff & Paginated Dialogue History (`Services/MemoryAPI/` & UE5 Bridge)**:
  - Added `GET /api/v1/memory/{player_id}/timeline-diff` (`TimelineDiffResponse` classifying `ADDED`, `CHANGED`, and `REMOVED` chapter deltas) and offset-paginated `GET /api/v1/memory/{player_id}/turns` (`DialogueTurnListResponse`) guarded by `VerifiedPlayerId`.
  - Added `FEdrathTimelineDiffEntry`, `FetchTimelineDiffAsync`/`ParseTimelineDiffJson`, and `UEdrathSaveSubsystem` CRC-32C snapshot integrity checks (`ComputeSaveSnapshotDigest`, `IsSaveSnapshotValid`).
- **Verification & Static Quality Gates**:
  - Hardened `Scripts/ValidateProjectIntegrity.ps1` Check #5 across all non-test `.cpp` `AddDynamic`/`AddUniqueDynamic` bindings and added `FEdrathDelegateCleanupForensicsAndTimelineDiffTest` (`51` unique UE automation suites).

## [0.25.0] - 2026-12-05

### Added & Integrated (Phase 31 Request-Safe Memory Summary, Telemetry Replay & UE Client Sync)
- **MemoryAPI Request Controls & Save-Slot Summary (`Services/MemoryAPI/`)**:
  - Added bounded per-client-IP sliding-window rate limiting for `/api/` requests, returning RFC 9457 `429` responses with `Retry-After`, and `X-Request-Id` tracing that preserves caller-provided IDs or generates one when absent.
  - Added `GET /api/v1/memory/{player_id}/summary` with character, dialogue, world-fact, player-detail, active/historical graph-edge, telemetry-event, and wipe-epoch counts.
- **UE5 Memory, Telemetry & Settlement Integration**:
  - Added `FEdrathPlayerMemorySummary`, async summary fetching and JSON parsing, and QuickSave telemetry auto-dispatch.
  - Added settlement day helpers and hardened boot-time telemetry spool replay with atomic `.uploading` claims and `.corrupt` quarantine; idled Battlefield Wraith ticks outside stagger/dissolve and cleaned up Kael House delegates in `EndPlay`.
- **Verification**:
  - Added `FEdrathTelemetryReplayTickDormancyAndSummaryTest`, bringing the project to 50 unique UE automation suites, and CI checks for non-empty, unique suites plus MemoryAPI database-artifact hygiene.

## [0.24.0] - 2026-12-04

### Added & Integrated (Phase 30 Complete World Interactables, Portable Cloud Import, Wipe-Epoch Concurrency Guard & Shutdown Telemetry Spooling)
- **Final World Scanner Interactables (`Phase 30`)**:
  - Implemented `IEdrathInteractableInterface` across `ATombSarcophagusActor` (Ashen Expanse), `AMemoryFruitTreeActor` (Act 3 Hollowgreen), and `AAct1GorgeBridgeActor` (Act 1 Zone 2 Black Clock bridge with `EndPlay` overlap cleanup).
- **Campaign Restore API & Async Race Guard (`Services/MemoryAPI/`)**:
  - Added `POST /api/v1/memory/{player_id}/import` (`CampaignImportRequest`, `CampaignImportResponse`) preserving historical bi-temporal intervals and preventing loyalty double-counting on full save-slot portability (`tests/test_memory_api.py`, `15 passed`).
  - Added SQL-backed `PlayerSlotEpoch` tracking (`player_slot_epochs`) so in-flight `BackgroundTasks` turn extractors captured before `DELETE /api/v1/memory/{player_id}` abort cleanly without writing orphaned `TemporalMemoryEdge` rows after a wipe.
- **UE5 Cloud Portability Client & Graceful Telemetry Spooling**:
  - Added `UEdrathMemoryBridgeSubsystem::ExportCampaignMemoryAsync`, `ImportCampaignMemoryJsonAsync`, `WipeCloudSaveSlotAsync`, strict `BuildImportRequestJsonFromExport` (stripping read-only fields), and offline `RestoreCampaignFromExportJson` (hydrating `CachedCharacterContexts` + `UEdrathNarrativeSubsystem`) alongside shared HTTP/JSON helpers.
  - Added `UEdrathTelemetrySubsystem::FlushTelemetrySpoolToDisk` invoked during `UEdrathGameInstance::Shutdown` when queued events remain.
- **Verification**:
  - Added `FEdrathWorldInteractablesAndCloudPortabilityTest` (`Edrath.PreAlpha.WorldInteractablesAndCloudPortability`), bringing unique UE Automation suites to 49 with zero integrity errors.

## [0.23.0] - 2026-12-03

### Added & Integrated (Phase 29 Complete Story Interactables, HUD Dialogue/QuickSave UX & Campaign Export/Wipe APIs)
- **Full Story & Side-Quest Scanner Parity (`Phase 29`)**:
  - Implemented `IEdrathInteractableInterface` across the remaining 5 story and side-quest world actors (`ADyingSoldierActor`, `APriestCorpseActor`, `AWeddingAltarActor`, `AVillageVotingShrineActor`, and `ALastHonestKingMonumentActor`), bringing `UKaelInteractionScannerComponent` coverage to 100% across all zones and side-quests.
- **HUD Cloud-Dialogue & QuickSave/UI Controller Flow**:
  - Added `AEdrathHUD::OpenCompanionDialogueFromCloud`, `AEdrathHUD::DismissAllOverlays`, `AEdrathHUD::IsMemoryDialogueOpen`, `AEdrathHUD::IsAnyModalOverlayOpen`, and unified `SyncModalInputMode` to connect cached cloud memory (`UEdrathMemoryBridgeSubsystem`) with `UMemoryDialogueWidget` and stacked UI focus transitions.
  - Added `AEdrathPlayerController::QuickSaveAndSyncCloud`, `QuickLoadLatestCheckpoint`, `DismissActiveOverlays`, and Enhanced Input bindings (`QuickSaveAction`, `QuickLoadAction`, `DismissOverlayAction`).
- **Portable Campaign Export & Save-Slot Wipe REST Endpoints (`Services/MemoryAPI/`)**:
  - Added `GET /api/v1/memory/{player_id}/export` (`CampaignExportResponse`) exporting all character states, chronological dialogue turns, world facts, player details, bi-temporal graph edges (`include_historical`), and telemetry counts.
  - Added `DELETE /api/v1/memory/{player_id}` (`PlayerWipeResponse`) performing atomic, BOLA-enforced multi-table deletion across all 6 persisted tables (`tests/test_memory_api.py`, `14 passed`).
- **Verification**:
  - Added `FEdrathStoryInteractablesAndHudQuickSaveTest` (`Edrath.PreAlpha.StoryInteractablesAndHudQuickSave`), bringing unique UE Automation suites to 48 with zero integrity errors.

## [0.22.0] - 2026-12-02

### Added & Integrated (Phases 27–28 Full Campaign Continuity, Companion Agency & Observability)
- **Companion Interaction & Multi-Act Continuum (`Phase 27`)**:
  - Upgraded `AEdrathCompanionCharacter` (`Ilyra`, `Orren`, `Senn`, `Maevra`) with `IEdrathInteractableInterface`, `ConverseWithCompanion`, dynamic `UEdrathNarrativeSubsystem::AdjustCompanionRelationship` sync, cloud memory fetch hook, and `OnCompanionSpoken` notifications.
  - Added shared `AEdrathGameModeBase::SyncCampaignActForWorld` across `Act2VeylCourtDirector` through `Act6UnwrittenSeaDirector`, wired `AFirstArchivistBossCharacter` (`bCanEverTick = false`, `PoiseShatter` hit-stop & boss defeat delegate subscription in `Act6UnwrittenSeaDirector` with `EndPlay` cleanup), and created `Content/Maps/Campaign_Acts2_6/L_Campaign_Acts2_6_Manifest.json`.
  - Added `FEdrathCompanionInteractAndCampaignActsTest` verifying full Act 2–6 progression, companion negotiation sync, and ending telemetry emission.
- **Service Observability (`Phase 28`)**:
  - Added `RuntimeMetrics` (`Services/MemoryAPI/app/core/metrics.py`), Prometheus exposition `GET /metrics` (RED HTTP counters, latency average, and `embed_text_cached` hit/miss telemetry), versioned `/readyz`, and `tests/test_observability.py`.

## [0.21.0] - 2026-11-30

### Optimized (Full-Stack Performance, Security & GPU Efficiency Pass)
- **FastAPI Backend (`Services/MemoryAPI/`)**:
  - Added `@lru_cache(maxsize=2048)` (`embed_text_cached`) and `Counter`/precomputed-IDF BM25 scoring in `app/services/hybrid_rag.py` and `MemoryService.query_hybrid_memory`, eliminating redundant per-query hashing and $O(Q \cdot L)$ scans.
  - Replaced full-table telemetry fetches in `fetch_telemetry_summary` with SQL push-down `GROUP BY` / `COUNT(DISTINCT)` aggregations and targeted type filtering.
  - Added `PRAGMA cache_size=-16000;` & `PRAGMA temp_store=MEMORY;`, `GZipMiddleware(minimum_size=512)`, `X-Process-Time-Ms` / `nosniff` / `no-store` middleware, global RFC 9457 `500` handler, and strict Ruff `UP,PERF,SIM,I` linting.
- **UE5 Runtime, Network DRY & GPU Shaders**:
  - Extracted shared SSRF URL defense (`FEdrathNetworkUtils` rejecting credentials-in-URL, `0.0.0.0`, and `169.254.*`) + `Accept-Encoding: gzip` + pre-reserved non-shrinking ring buffers (`EventQueue`, `ActionHistoryBuffer`).
  - Eliminated idle frame ticking via event-driven tick dormancy (`ABeliefBuildingActor`, `AEdrathInteriorTransitionVolume` + cached `CachedRoofMeshes` + `EndPlay` overlap unbinding, `UBlackClockComponent` + zero-scan weak `APossibilityShiftActor` registry, `AUnwrittenIslandSpawner` movement-threshold `DistSquared` culling, `UKaelTerrainAdaptationComponent` 30 Hz interval + subsystem cache, `AAct1PreAlphaSliceDirector` 10 Hz cadence).
  - Optimized HLSL shaders (`PossibilityDissolve.usf`, `MemoryEchoGhost.usf`, `PackedRGBACustomizer.usf`) to remove SIMD warp-divergent dynamic `if` branching and transcendental `pow()` calls.
  - Added `FEdrathSystemOptimizationRegressionTest` in `EdrathPreAlphaAutomationTest.cpp`.

## [0.20.0] - 2026-11-30

### Added & Fixed (Phases 24–25 Interactables, Live HTTP Telemetry & Validator Hardening)
- **Full World & Black Clock Interaction Parity (`Phase 24`)**:
  - Implemented `IEdrathInteractableInterface` across `AMemoryReconstructionAnchor`, `AMemoryAnchorActor`, and `AHouseWithOneMoreRoomActor`, hooking reconstructed memories and final chamber unlocks into `UEdrathNarrativeSubsystem` and `UEdrathTelemetrySubsystem`.
- **End-to-End Escape-Safe Telemetry HTTP & Analytics Pipeline (`Phase 25`)**:
  - Upgraded `UEdrathTelemetrySubsystem` to serialize payloads safely via Unreal `FJsonSerializer`, enforce SSRF filtering (`IsTelemetryUrlSafe`), and asynchronously dispatch session telemetry batches (`DispatchTelemetryBatchAsync`) with `Deinitialize()` cancellation.
  - Added `TelemetryEventRecord`, `POST /api/v1/telemetry/{player_id}/batches`, and `GET /api/v1/telemetry/{player_id}/summary` in `Services/MemoryAPI/` aggregating choice counts, ending distributions, and per-region Black Clock instability hotspots (`tests/test_telemetry_api.py`).
  - Extended `AEdrathGameModeBase` (`TransitionToAct`, `SaveCampaignCheckpoint`) and `UEdrathQuestSubsystem` (`ResolveQuest` telemetry emission).
  - Hardened `Scripts/ValidateProjectIntegrity.ps1` (automation test collision detection + `Services/MemoryAPI/` DB artifact hygiene) — surfacing and deduplicating a pre-existing duplicate `FEdrathHUDAndForensicUIVerificationTest` definition in `EdrathPreAlphaAutomationTest.cpp`.

## [0.19.0] - 2026-11-29

### Added & Integrated (Phases 22–23 Complete Memory-World-CI Loop)
- **Narrative & Dialogue Memory Closed Loop (`Phase 22`)**:
  - Upgraded `UEdrathNarrativeSubsystem` with `AdjustCompanionRelationship`, `ApplyRestoredCloudMemory`, `BuildCharacterDialoguePromptContext`, `OnCompanionRelationshipChanged`, and opt-in `bAutoSyncNarrativeToMemoryApi` cloud synchronization for evidence & companion stances.
  - Upgraded `UMemoryDialogueWidget` with `SetDialogueSessionContext` and `PopulateFromRestoredMemory` so dialogue choices recall restored rolling summaries, active bi-temporal graph facts, and asynchronously log turns back to the Memory REST API.
  - Completed `AAshenNPCCharacter` with `IEdrathInteractableInterface`, dynamic `LivingNpcId` registration, `OnLivingNpcMemoryMutated` subscription + `EndPlay` cleanup, and `RewriteLivingMemory`.
- **Atomic Save-Snapshot Sync, Rootless Containers & Full-Stack CI (`Phase 23`)**:
  - Added `POST /api/v1/memory/{player_id}/sync-snapshot` and `POST /api/v1/memory/{player_id}/session-token` endpoints in `Services/MemoryAPI/`, matched by `UEdrathSaveSubsystem::BuildSaveSnapshotJson` / `SyncSaveSnapshotToMemoryCloud` and `UEdrathMemoryBridgeSubsystem::SyncSaveSnapshotJsonAsync`.
  - Added non-root BuildKit `Services/MemoryAPI/Dockerfile`, `.dockerignore`, and `docker-compose.yml` (SQLite WAL default + optional `pgvector/pgvector:pg17` profile).
  - Upgraded `.github/workflows/ue5-syntax-and-test-check.yml` with an automated `validate-memory-api` job (`uv`, `ruff`, `pytest`) alongside new UE5 E2E tests (`FEdrathNarrativeMemoryClosedLoopTest`, `FEdrathAshenNpcAndSaveBridgeTest`).

## [0.18.0] - 2026-11-29

### Added & Optimized
- **Bi-Temporal Knowledge Graph + Hybrid BM25/Dense RRF Retrieval (`Services/MemoryAPI/`)**:
  - Added `TemporalMemoryEdge` ORM model (`temporal_memory_edges`) tracking both **Valid Time** (`valid_from_chapter`, `valid_to_chapter`, `valid_at`, `invalidated_at`) and **Transaction Time** (`tx_recorded_at`) scoped by `timeline_state` (`PresentTimeline`, `RejectedTimeline`), delivering non-destructive contradiction resolution instead of overwriting history.
  - Added deterministic 128-dim L2-normalized semantic vectorizer + BM25 lexical matcher + Reciprocal Rank Fusion (`rank_with_hybrid_rrf`, $k=60$, $w_{\text{vec}}=0.55, w_{\text{lex}}=0.45$) in `Services/MemoryAPI/app/services/hybrid_rag.py`.
  - Exposed `PUT /api/v1/memory/{player_id}/graph-facts` and `GET /api/v1/memory/{player_id}/query` (supporting `as_of_chapter`, `timeline_state`, `include_historical`, `top_k`) plus non-blocking `BackgroundTasks` triple extraction on `POST /turns` (committing the turn Unit of Work prior to task execution to prevent SQLite WAL lock contention).
  - Hardened `/readyz` to use dependency-injected `AsyncSession` (`get_db`), added `PRAGMA busy_timeout=5000`, and introduced HMAC-SHA256 player-scoped capability tokens (`X-Player-Token` via `mint_player_scope_token` / `verify_player_scope_token`) returning HTTP `403` on cross-player BOLA access.
- **UE5 Bi-Temporal Bridge Upgrade (`UEdrathMemoryBridgeSubsystem`)**:
  - Added `FEdrathTemporalGraphEdge`, `FEdrathHybridMemoryHit`, `SyncTemporalGraphFactAsync`, `QueryBiTemporalMemoryAsync`, `BuildTemporalGraphFactJson`, `ParseHybridMemoryQueryJson`, `OnHybridMemoryQueried`, optional `X-Player-Token` header forwarding, and `FEdrathBiTemporalGraphAndRRFTest`.

## [0.17.0] - 2026-11-29

### Added
- **Persistent Character & World Memory REST API (`Services/MemoryAPI/`)**:
  - Built FastAPI + SQLAlchemy 2.0 Async microservice storing persistent cross-session story turns (`DialogueTurnRecord`), per-character relationship stances and compacted rolling summaries (`CharacterMemoryState`), versioned canon world truths (`WorldFactRecord`), and explicit player details (`PlayerDetailRecord`) on SQLite WAL / async PostgreSQL-compatible schema.
  - Enforced constant-time `X-API-Key` / Bearer verification, `player_id` BOLA query isolation, `Idempotency-Key` deduplication on turn creation, monotonic `mutation_version` checks on world facts, strict Pydantic v2 DTOs (`ConfigDict(extra="forbid", strict=True)`), and RFC 9457 `application/problem+json` error responses.
  - Verified live via `pytest` (`pytest-asyncio` + `httpx.AsyncClient`) and `ruff`.
- **UE5 REST Client Bridge (`UEdrathMemoryBridgeSubsystem`)**:
  - Enabled `"HTTP"`, `"Json"`, and `"JsonUtilities"` modules in `Source/Edrath/Edrath.Build.cs`.
  - Implemented `UEdrathMemoryBridgeSubsystem` (`Source/Edrath/Public/Narrative/EdrathMemoryBridgeSubsystem.h`, `Source/Edrath/Private/Narrative/EdrathMemoryBridgeSubsystem.cpp`) for non-blocking cross-session dialogue persistence, world fact syncing, player detail storage, and full JSON context restoration with SSRF URL filtering and shutdown request cancellation.
  - Added `FEdrathMemoryBridgeSerializationAndSyncTest` in `EdrathPreAlphaAutomationTest.cpp`.

## [0.16.0] - 2026-11-28

### Added (Phases 16–19 Major Systems Expansion)
- **Unified World Interaction Interface & Scanner** (`Phase 16`):
  - Implemented `IEdrathInteractableInterface` (`Source/Edrath/Public/Core/EdrathInteractableInterface.h`) and `UKaelInteractionScannerComponent` (`Source/Edrath/Public/Character/KaelInteractionScannerComponent.h`, `Source/Edrath/Private/Character/KaelInteractionScannerComponent.cpp`) scoring candidates by proximity + forward alignment and driving `AEdrathHUD` / `UEdrathReticleWidget` inspection prompts.
  - Bound `IEdrathInteractableInterface` to `AForensicClueActor`, `ASettlementVillagerCharacter`, `ABuriedFutureGraveActor`, `ADragonMemoryHoardActor`, and wired `InteractionScannerComponent` onto `AKaelCharacter`.
- **Full Keyboard, Gamepad & Touch Input Pipeline** (`Phase 17`):
  - Expanded `AEdrathPlayerController` (`Source/Edrath/Public/Core/EdrathPlayerController.h`, `Source/Edrath/Private/Core/EdrathPlayerController.cpp`) with perspective-normalized planar movement (`ExteriorBirdsEye` yaw vs. `InteriorThirdPerson`), camera look/zoom/45-degree yaw snapping (`GetExteriorYawDegrees`), sword slash, dodge, parry, Echo Strike, Possibility Shift, `[E]` Interact, Ledger/Contradiction toggles, and `UEdrathTouchControlsWidget` delegation with `EndPlay` cleanup.
- **Chronal Combat Contract & Act II Boss Encounter** (`Phase 18`):
  - Implemented `IEdrathChronalCombatInterface` (`Source/Edrath/Public/Core/EdrathChronalCombatInterface.h`) across `ABattlefieldWraithCharacter`, `AFirstArchivistBossCharacter`, and `UEdrathEchoCombatComponent` (including deduplicated ghost sweep target hits and `DeliverChronalStrikeToTarget`).
  - Implemented `AMaevraPursuerBossCharacter` (`Source/Edrath/Public/Character/MaevraPursuerBossCharacter.h`, `Source/Edrath/Private/Character/MaevraPursuerBossCharacter.cpp`) featuring Act II alchemical barriers, poise shatter transitions, and `[E]` recruitment via the erased-marriage Black Clock pact.
- **Shader/MPC VisualFX Subsystem & Epilogue Dossier Synthesizer** (`Phase 19`):
  - Implemented `UEdrathVisualFXSubsystem` (`Source/Edrath/Public/Core/EdrathVisualFXSubsystem.h`, `Source/Edrath/Private/Core/EdrathVisualFXSubsystem.cpp`) driving interpolated shader parameters (`TimelineDissolveAlpha`, `ChromaticGlitchIntensity`, `FrostGlazeMask`, `SporeHazeMask`, `ChronalRippleIntensity`, `ClockInstabilityDesaturation`) synced to `UEdrathWeatherSubsystem`, `UEdrathCombatFeedbackSubsystem`, `UBlackClockComponent`, and `UForensicContradictionWidget`.
  - Added `FEdrathEpilogueDossier` and `CompileEpilogueDossier` in `UEdrathNarrativeSubsystem` evaluating twist unlocks, companion outcomes, pruned futures, and ending philosophy resolution.
- **Automated Verification Suites (4 New Suites)**:
  - Added `FEdrathInteractionInterfaceAndScannerTest`, `FEdrathPlayerControllerAndTouchPipelineTest`, `FEdrathChronalCombatAndMaevraEncounterTest`, and `FEdrathVisualFXAndEpilogueDossierTest`.

## [0.15.0] - 2026-11-27

### Fixed & Improved (Architectural Integrity & Lifecycle Pass)
- **Safe Per-Actor Hit-Stop Timer Management**:
  - Updated `UEdrathCombatFeedbackSubsystem` (`Source/Edrath/Public/BlackClock/EdrathCombatFeedbackSubsystem.h`, `Source/Edrath/Private/BlackClock/EdrathCombatFeedbackSubsystem.cpp`) to track `ActiveActorHitStopTimers` per `TWeakObjectPtr<AActor>`, preventing overlapping multi-hit freeze frames from truncating each other and restoring `CustomTimeDilation = 1.0f` during `Deinitialize()`.
- **Lossless Cross-Subsystem Save/Load Fidelity**:
  - Consolidated `EEdrathClueInvestigationStatus` and `FEdrathClueMatrixNode` into `Core/EdrathTypes.h` to eliminate circular header dependencies while enabling full clue node serialization (`Region`, `ObservationNotes`, `Status`, `bIsContradictionResolved`, `LinkedBreakthroughTag`) inside `UEdrathSaveGame`.
  - Extended `UEdrathSaveGame`, `UEdrathNarrativeSubsystem`, `UBlackClockComponent`, and `UEdrathSaveSubsystem` so `ApplySaveToWorld` restores `ClockStability`, `UnchosenPossibilityTags`, `ClockUsagePrunedFuturesCount`, `BuildingBeliefWeights`, `ForestMutationVersions`, and `TotalExteriorDaysElapsed` alongside `ForensicSubsystem` and `WeatherSubsystem`.
- **UE 5.5+ IWYU Header & Reflection Compliance**:
  - Added `#include "NativeGameplayTags.h"` to `Source/Edrath/Public/Core/EdrathGameplayTags.h` for explicit `UE_DECLARE_GAMEPLAY_TAG_EXTERN` builds.
  - Added `#include "Engine/HitResult.h"` before `*.generated.h` across all public headers exposing `FHitResult` and `#include "CollisionShape.h"` where `FCollisionShape` is constructed.
- **Delegate Lifecycle Hygiene & Closed-Loop Subsystem Coupling**:
  - Added `EndPlay` / `NativeDestruct` `RemoveDynamic` cleanup and `AddUniqueDynamic` guards to `ASettlementVillagerCharacter`, `ABeliefBuildingActor`, `AAct1PreAlphaSliceDirector`, and `UEdrathTouchControlsWidget`.
  - Wired `UEdrathDualCameraComponent::SetCameraPerspective` to atomically update `UEdrathAudioSubsystem` and `AEdrathHUD`, `UEdrathWeatherSubsystem` to react automatically to `UEdrathHardwareOptimizationSubsystem::OnThermalMitigationApplied`, `UBlackClockComponent` to record instability telemetry, and `UForensicContradictionWidget` to sync breakthroughs directly into `UEdrathForensicSubsystem`.
- **Integrity Validator & CI Gate**:
  - Added `Scripts/ValidateProjectIntegrity.ps1` and expanded `.github/workflows/ue5-syntax-and-test-check.yml` to enforce IWYU headers, include resolution, LF line endings, delegate hygiene, and zero placeholder markers.
  - Added 3 verification suites in `EdrathPreAlphaAutomationTest.cpp`: `FEdrathHitStopTimerOverwriteAndCleanupTest`, `FEdrathFullStateSaveLoadFidelityTest`, and `FEdrathClosedLoopCouplingAndLifecycleTest`.

## [0.14.0] - 2026-11-25

### Added
- **Per-Actor Hit-Stop Dilation & Echo Combat Integration**:
  - Added `ApplyPerActorHitStopDilation` to `UEdrathCombatFeedbackSubsystem` using localized `CustomTimeDilation` with timer-based restoration so camera orbit and ambient weather remain fluid during impacts.
  - Wired `UEdrathEchoCombatComponent` (`ExecuteParry`, `CheckAndResolveIncomingHit`, `PerformGhostStrikePhysicsSweep`) to evaluate Perfect Chronal Parries ($140\,\text{ms}$ window), award Black Clock stability, and trigger per-actor hit-stop freeze frames.
- **Character Poise, Dodge Slide Audio & HUD Coupling**:
  - Extended `AKaelCharacter` with `MaxPoise`, `CurrentPoise`, `bIsStaggered`, `ApplyPoiseDamage`, `RestorePoise`, and dodge-roll slide Foley routing via `UEdrathAudioSubsystem`.
  - Extended `AEdrathHUD` with `UpdateWeatherHazardHUD`, `UpdatePoiseAndStaggerHUD`, and `TriggerChronalImpactVignette`.
- **Companion Weather Adaptation & Poise-Shatter Assist**:
  - Extended `AEdrathCompanionAIController` with `AdaptFollowBehaviorToWeather` (tightening follow distance in low-visibility storms/fog) and `ReactToEnemyPoiseShatter` for synchronized follow-up attacks.
- **Automated Verification Suites (4 New Suites)**:
  - Added `FEdrathPerActorHitStopAndParryIntegrationTest`, `FEdrathKaelPoiseAndDodgeAudioIntegrationTest`, `FEdrathHUDWeatherAndPoiseFeedbackTest`, and `FEdrathCompanionWeatherAndPoiseAssistTest`.

## [0.13.0] - 2026-11-25

### Added
- **Combat Impact, Hit-Stop & Poise Shatter Subsystem**:
  - Implemented `UEdrathCombatFeedbackSubsystem` (`Source/Edrath/Public/BlackClock/EdrathCombatFeedbackSubsystem.h`, `Source/Edrath/Private/BlackClock/EdrathCombatFeedbackSubsystem.cpp`) managing deterministic hit-stop freeze frames (`LightSlash`, `HeavyStrike`, `EchoResonance`, `PerfectParry`, `PoiseShatter`), camera shake intensity envelopes, and 120ms refractory damping to prevent multi-hit Echo Strike frame stutter.
  - Implemented `EvaluatePoiseBreak` combining Echo Strike ($1.35\times$) and Parry Counter ($2.0\times$) poise damage multipliers with extended stagger windows ($2.40\,\text{s}$ on Echo Shatter).
  - Implemented 140ms Perfect Chronal Parry evaluation rewarding $+20.0$ Black Clock stability and triggering `TimelineDistortion` audio feedback.
- **Cross-Subsystem Save/Load Integration**:
  - Extended `UEdrathSaveGame` (`Source/Edrath/Public/Core/EdrathSaveGame.h`) with `ActiveWeatherType` persistence.
  - Wired `UEdrathSaveSubsystem` (`Source/Edrath/Private/Core/EdrathSaveSubsystem.cpp`) to serialize and restore `UEdrathForensicSubsystem` clue matrices/breakthroughs and `UEdrathWeatherSubsystem` regional weather states.
- **Automated Verification Suites (2 New Suites)**:
  - Added `FEdrathCombatFeedbackAndHitStopTest` verifying hit-stop active windows, refractory damping, poise shatter multipliers, and perfect parry timing.
  - Added `FEdrathFullSubsystemSaveLoadIntegrationTest` verifying end-to-end `UEdrathSaveSubsystem` roundtrips across forensic clues, breakthroughs, and regional weather.

## [0.12.0] - 2026-11-23

### Added
- **Velocity-Modulated Locomotion Audio & Refractory Filtering**:
  - Enhanced `UEdrathAudioSubsystem` with `CalculateGaitVolumeMultiplier` dynamically attenuating footstep volume from sneak (0.25x-0.45x) to sprint (1.20x-1.55x) and dodge roll (1.40x).
  - Added timestamp refractory gate (85ms per foot bone) suppressing rapid footstep spam to eliminate audio bus clipping and phase cancellation during high-velocity dodge rolls.
  - Added tactical dodge roll slide Foley routing with high-friction drag sound tags (`Footstep_Slide_Stone`, `Footstep_Slide_Mud`, `Footstep_Slide_Snow`, `Footstep_Slide_Ash`).
- **Dynamic Regional Weather & Environmental Hazard Subsystem**:
  - Implemented `UEdrathWeatherSubsystem` (`Source/Edrath/Public/World/EdrathWeatherSubsystem.h`, `Source/Edrath/Private/World/EdrathWeatherSubsystem.cpp`) managing canonical atmospheric conditions across all 6 Acts (`ClearChronalSky`, `AshenChronalStorm`, `VeylPossibilityFog`, `HollowgreenSporeRain`, `NhalGeothermalSteam`, `CrownBlizzard`, `UnwrittenChronalSurge`).
  - Environmental hazard simulation: dynamic visibility distance, chronal instability drain, frost glaze intensity, and movement penalties.
  - Thermal Throttling Coupling: adapts Niagara particle spawn rates between Nominal (1.0x) and Critical (0.25x) under thermal mitigation via `UEdrathHardwareOptimizationSubsystem`.
- **Forensic Clue Matrix & Save State Serialization**:
  - Implemented `UEdrathForensicSubsystem` (`Source/Edrath/Public/Narrative/EdrathForensicSubsystem.h`, `Source/Edrath/Private/Narrative/EdrathForensicSubsystem.cpp`) tracking clue lifecycle stages (`Undiscovered`, `Discovered`, `AnalyzedInLedger`, `LinkedToContradiction`, `SynthesizedBreakthrough`).
  - Serializes clue discovery masks and breakthrough tags directly into `UEdrathSaveGame`.
- **Automated Verification Suites (3 New Suites)**:
  - Extended `FEdrathAudioSubsystemPerspectiveAndSurfaceTest` verifying gait volume scaling, refractory window filtering, and slide Foley.
  - Added `FEdrathWeatherAndEnvironmentalHazardTest` verifying regional weather hazards and thermal particle throttling.
  - Added `FEdrathForensicSubsystemClueMatrixTest` verifying clue registration, duplicate rejection, ledger analysis, breakthrough commitment, and save state serialization roundtrips.

## [0.11.0] - 2026-11-23

### Added
- **Interactive Reality-Altering Side Quest World Actors**:
  - Implemented `AWeddingAltarActor` (`Source/Edrath/Public/World/WeddingAltarActor.h`, `Source/Edrath/Private/World/WeddingAltarActor.cpp`) governing `Quest.WeddingNotHappened`: handles wedding party echoes, current living family state, and the tragic choice between timeline merging and echo severing.
  - Implemented `ABuriedFutureGraveActor` (`Source/Edrath/Public/World/BuriedFutureGraveActor.h`, `Source/Edrath/Private/World/BuriedFutureGraveActor.cpp`) governing `Quest.BuriedFuture`: unearthing the farmer's future corpse dated 30 years ahead and mutating family memory anchor continuity.
  - Implemented `AVillageVotingShrineActor` (`Source/Edrath/Public/World/VillageVotingShrineActor.h`, `Source/Edrath/Private/World/VillageVotingShrineActor.cpp`) governing `Quest.VillageVotesOnDead`: ballot urn inspection, exposing the corrupt mayor's rigged swap of his accuser.
  - Implemented `ADragonMemoryHoardActor` (`Source/Edrath/Public/World/DragonMemoryHoardActor.h`, `Source/Edrath/Private/World/DragonMemoryHoardActor.cpp`) governing `Quest.DragonNoFire`: crystallized memory hoard interaction, choosing between returning stolen memories to citizens and awakening the apocalyptic dragon.
  - Implemented `ALastHonestKingMonumentActor` (`Source/Edrath/Public/World/LastHonestKingMonumentActor.h`, `Source/Edrath/Private/World/LastHonestKingMonumentActor.cpp`) governing `Quest.LastHonestKing`: royal confession plaque inspection, revealing the erased perpetrator versus preserving peace.
- **Dual-Perspective Acoustic Subsystem & Black Clock Psychoacoustics**:
  - Implemented `UEdrathAudioSubsystem` (`Source/Edrath/Public/Core/EdrathAudioSubsystem.h`, `Source/Edrath/Private/Core/EdrathAudioSubsystem.cpp`) managing dynamic environmental acoustic profiles (`ExteriorOpenField`, `InteriorClaustrophobicCrypt`, `TimelineDistortion`, `ConsciousArchive`, `DeepSubterranean`) responding dynamically to camera perspective transitions and timeline distortion state.
  - Spatialized Black Clock Sternum Ticking: dynamic heart-rate tempo acceleration from 60 BPM (resting) up to 200 BPM with pitch warping and distortion disturbances under critical instability.
  - Surface-Aware Footstep Routing: physical material audio routing from `UEdrathTerrainSubsystem` with left/right foot acoustic humanization across all `EEdrathSurfaceType` terrains.
- **Automated Verification Suite Expansion (2 New Suites)**:
  - Added `FEdrathSideQuestsWorldActorsVerificationTest` verifying state transitions and narrative resolutions for all 5 side quest physical world actors.
  - Added `FEdrathAudioSubsystemPerspectiveAndSurfaceTest` verifying acoustic filtering, Black Clock tempo scaling, and surface footstep routing.

## [0.10.0] - 2026-11-20

### Added
- **Act 4 Subterranean Metropolis of Nhal Orchestration**:
  - Implemented `AAct4NhalDirector` (`Source/Edrath/Public/World/Act4NhalDirector.h`, `Source/Edrath/Private/World/Act4NhalDirector.cpp`) managing faction mediation between Restorationists and Revanchists, future-dead companion echo manifestations, dead child prophecy, ally betrayal defusal, and Twist 3 ledger revelation.
- **Act 5 The Crown of Winter & Conscious Archive**:
  - Implemented `AAct5CrownOfWinterDirector` (`Source/Edrath/Public/World/Act5CrownOfWinterDirector.h`, `Source/Edrath/Private/World/Act5CrownOfWinterDirector.cpp`) orchestrating mountain traversal, time-dilated chamber exterior aging simulation (`SimulateInteriorTimeDilation`), Conscious Archive infiltration, dialogue where the machine asks to die (`Story.Act5.ArchiveRequest`), and ontological stance commitment.
- **Act 6 The Unwritten Sea & The First Archivist Climax Boss**:
  - Implemented `AAct6UnwrittenSeaDirector` (`Source/Edrath/Public/World/Act6UnwrittenSeaDirector.h`, `Source/Edrath/Private/World/Act6UnwrittenSeaDirector.cpp`) coordinating sky-ocean navigation, dynamic island materialization of unchosen paths via `AUnwrittenIslandSpawner`, former selves confrontation, and evaluation of the 4 Endings.
  - Implemented `AFirstArchivistBossCharacter` (`Source/Edrath/Public/Character/FirstArchivistBossCharacter.h`, `Source/Edrath/Private/Character/FirstArchivistBossCharacter.cpp`) featuring 3-phase combat, crystalline time-archive armor, timeline shield shatter mechanics via Black Clock Echo strikes, and possibility collapse novae.
- **Autonomous Companion AI Controller**:
  - Implemented `AEdrathCompanionAIController` (`Source/Edrath/Public/Character/EdrathCompanionAIController.h`, `Source/Edrath/Private/Character/EdrathCompanionAIController.cpp`) adapting companion follow behaviors, combat support anticipation from Senn's 0.8s foresight warnings, and suspicion escalation leading to defection under excessive Black Clock usage.
- **Automated Verification Suite Expansion (4 New Suites)**:
  - Added `FEdrathAct4NhalSubterraneanMetropolisTest` verifying faction mediation, dead child prophecy, companion betrayal resolution, and Twist 3 ledger discovery.
  - Added `FEdrathAct5CrownOfWinterConsciousArchiveTest` verifying time dilation math, Conscious Archive infiltration, dialogue request, and ontological commitment.
  - Added `FEdrathAct6UnwrittenSeaAndFirstArchivistTest` verifying sky ocean traversal, former selves confrontation, multi-phase First Archivist boss battle, and ending resolution.
  - Added `FEdrathCompanionAutonomousAIControllerTest` verifying companion follow mode, foresight reaction, and Black Clock suspicion escalation.

## [0.9.0] - 2026-11-17

### Added
- **Rendering Pipeline, VRAM Budgets & Thermal Adaptation**:
  - Implemented dynamic thermal mitigation in `UEdrathHardwareOptimizationSubsystem` (`Nominal`, `Fair`, `Serious`, `Critical`) adjusting frame limits (`t.MaxFPS`), dynamic resolution scaling, and shadow distance to preserve mobile/laptop thermal envelopes.
  - Implemented `RecoverEmergencyVRAM()` routine shedding texture mips over budget (`r.Streaming.PurgeOverbudgetMips 1`), clamping directional virtual shadow map resolution bias, and calling `GEngine->TrimMemory()`.
  - Configured Unreal Engine 5.5 Pipeline State Object (PSO) precaching (`r.PSOPrecache=1`, `r.PSOPrecache.Validation=1`) in `Config/DefaultEngine.ini` to eliminate runtime transition hitching.
  - Configured asynchronous loading threads (`s.AsyncLoadingThreadEnabled=1`, `s.EventDrivenLoaderEnabled=1`) and aggressive garbage collection clustering (`gc.TimeBetweenPurgingPendingKillObjects=30`).
  - Added Vulkan pipeline cache and mobile memory compaction overrides in `Config/Android/AndroidEngine.ini`.
- **Act 3 Hollowgreen Physical Memory Realms & World Mutation Anchors**:
  - Implemented `AMemoryAnchorActor` (`Source/Edrath/Public/Narrative/MemoryAnchorActor.h`, `Source/Edrath/Private/Narrative/MemoryAnchorActor.cpp`) supporting physical interactive memory anchors in Hollowgreen memory sub-levels that trigger `UEdrathNarrativeSubsystem::RecordForestMutation()`.
  - Implemented `AAct3HollowgreenDirector` (`Source/Edrath/Public/World/Act3HollowgreenDirector.h`, `Source/Edrath/Private/World/Act3HollowgreenDirector.cpp`) orchestrating Act III (*The Forest of Your Other Lives*): discovery of the three alternate life echoes (`PlaguedHealer_Act3`, `TyrantConqueror_Act3`, `SimpleFarmer_Act3`), modular outfit preset synchronization, and the dramatic confrontation with Ilyra unlocking the loop attempt truth (`Story.Act3.LoopAttemptsRevealed`).
- **Comprehensive Automation Test Suite Expansion**:
  - Added `FEdrathAct3HollowgreenMemoryRealmTest` in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp` validating memory fruit harvesting, memory anchor alteration, forest mutation tracking, alternate life echo discovery, and Ilyra loop confrontation.
  - Added `FEdrathEnginePerformanceOptimizationTest` in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp` verifying emergency VRAM recovery thresholds, thermal mitigation state machine transitions, and PSO precache detection.

## [0.8.0] - 2026-11-15

### Added
- **Act 2 Kingdom of Veyl Royal Court & Belief Building Dissolve**:
  - Enhanced `ABeliefBuildingActor` (`Source/Edrath/Public/World/BeliefBuildingActor.h`, `Source/Edrath/Private/World/BeliefBuildingActor.cpp`) with continuous dynamic material dissolve parameter modulation (`DissolveAlpha`, `EdgeWidth`, `EdgeColor`) and collision threshold fading driven by collective citizen belief weight.
  - Implemented `AAct2VeylCourtDirector` (`Source/Edrath/Public/World/Act2VeylCourtDirector.h`, `Source/Edrath/Private/World/Act2VeylCourtDirector.cpp`) orchestrating Act II (*The Kingdom of Borrowed Faces*): Queen Serath royal court bargain, the three identical-face murder investigations (`Beggar`, `General`, `UnbornChild`), and Prince Aemon's erased memory truth revelation.
  - Added `FEdrathAct2VeylCourtInvestigationTest` in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp`.
- **Asynchronous Telemetry & Sentry Crash Diagnostics Architecture**:
  - Implemented `UEdrathTelemetrySubsystem` (`Source/Edrath/Public/Core/EdrathTelemetrySubsystem.h`, `Source/Edrath/Private/Core/EdrathTelemetrySubsystem.cpp`) supporting non-blocking queueing of narrative choices, memory mutations, regional clock instability heatmaps, ending distribution selections, and Sentry-compatible crash breadcrumb ring buffering.
  - Added `[Sentry.SentrySettings]` configuration block in `Config/DefaultEngine.ini`.
  - Added `FEdrathTelemetryAndCrashReportingTest` in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp`.

## [0.7.0] - 2026-11-15

### Added
- **Camera Movement & Terrain Slope Pitch Adaptation Polish**:
  - Implemented configurable camera translation and rotation lag in `UEdrathDualCameraComponent` (`bEnableCameraLag = true`, `CameraLagSpeed = 10.0f`, `bEnableCameraRotationLag = true`, `CameraRotationLagSpeed = 12.0f`) to prevent jarring snaps across bumpy terrain.
  - Implemented forward-predictive terrain slope pitch adaptation (`bEnableTerrainSlopeAdaptation = true`, `TerrainPitchCompensationScale = 0.35f`, `MaxTerrainPitchDeltaDegrees = 12.0f`) to keep the character centered and path ahead visible on steep inclines and declines.
  - Implemented quantized snap orbit yaw controls (`SnapExteriorYaw`) for 45-degree tactical increments.
  - Implemented dynamic camera impulse dampening (`PlayCameraImpulse`, `UpdateCameraImpulse`) for heavy attacks and landings.
- **Character Body Modular Rig Architecture Polish**:
  - Upgraded `UKaelModularRigComponent` (`Source/Edrath/Public/Character/KaelModularRigComponent.h`, `Source/Edrath/Private/Character/KaelModularRigComponent.cpp`) with full modular skeletal mesh slots (`Head`, `Torso`, `Arms`, `Legs`, `Cloak`) dynamically bound to the master body mesh via `SetLeaderPoseComponent`.
  - Added static mesh equipment socket management for `hand_r_weapon`, `hand_l_relic`, and `spine_03_holster` adhering to `Documentation/3D_Modeling_and_Art_Pipeline_Guide.md`.
  - Implemented `FKaelModularOutfitDefinition` presets for switching Kael's wardrobe across Life-Echo archetypes (`ForgottenSoldier_Act1`, `RoyalAssassin_Act2`, etc.).
  - Wired `UKaelModularRigComponent` directly into `AKaelCharacter` lifecycle and constructor.
- **Map Terrain & Foot IK Grounding Architecture**:
  - Implemented `UEdrathTerrainSubsystem` (`Source/Edrath/Public/World/EdrathTerrainSubsystem.h`, `Source/Edrath/Private/World/EdrathTerrainSubsystem.cpp`) providing surface classification (`EEdrathSurfaceType`: Stone, Dirt/Mud, Ashen Sand, Corpses, Snow, Water, Wood), slope calculation, surface-dependent friction scaling, and footstep audio/VFX routing.
  - Implemented `UKaelTerrainAdaptationComponent` (`Source/Edrath/Public/Character/KaelTerrainAdaptationComponent.h`, `Source/Edrath/Private/Character/KaelTerrainAdaptationComponent.cpp`) performing dual-foot raycasting to calculate smooth pelvis drops and foot orientation rotations for natural grounding on uneven hills, steps, and rubble.
  - Added `PhysicsCore` dependency to `Source/Edrath/Edrath.Build.cs`.
- **Comprehensive Automation Test Suite Extension**:
  - Added `FEdrathCameraTerrainElevationAndMotionTest` verifying camera lag, quantized snap yaw, and terrain adaptation.
  - Added `FEdrathModularRigAndTerrainIKTest` validating modular rig leader pose initialization, archetype swapping, equipment mounting, foot IK offsets, and physical material friction/audio routing.

## [0.6.0] - 2026-11-13

### Added
- **Phase 1: Dual-Perspective Camera & Transition Polish**:
  - Implemented dynamic collision sweep probe (`ProbeSphereRadius = 18.0f`) on `ECC_Camera` inside `UEdrathDualCameraComponent` to eliminate clipping into ceilings and door frames.
  - Implemented smooth doorway threshold alignment via spherical quaternion interpolation (`FQuat::Slerp`) and cubic ease-in-out alpha blending.
  - Implemented smooth dithered opacity fade (`RoofFadeDuration = 0.45f`, `RoofDitherOpacity`) in `AEdrathInteriorTransitionVolume`, replacing binary mesh popping.
- **Phase 2: Echo Combat & Timeline Sub-Frame Interpolation**:
  - Implemented continuous sub-frame linear (`FMath::Lerp`) and orientation (`FQuat::Slerp`) Hermite interpolation in `UBlackClockComponent::InterpolateFrameAtTime` across the 120-frame combat history buffer.
  - Implemented multi-hit sphere sweep physics collision detection (`PerformGhostStrikePhysicsSweep`) dealing echo temporal damage in `UEdrathEchoCombatComponent`.
  - Added parry window stability reward callback restoring Black Clock temporal energy upon successful defensive deflects.
- **Phase 3: Forensic Evidence & Contradiction Deduction Engine**:
  - Implemented dynamic visual chromatic aberration dispatch (`OnBreakthroughVisualFX`) and clue slot management (`ClearSlotA`, `ClearSlotB`) in `UForensicContradictionWidget`.
  - Enhanced `Shaders/MemoryEchoGhost.usf` with dynamic chromatic aberration glitch spikes for narrative breakthrough moments.
- **Phase 4: Pre-Alpha Act 1 Five-Zone Continuity Polish**:
  - Implemented discrete zone completion query predicates (`IsZone1Cleared` through `IsZone5Cleared`, `IsPreAlphaCompleted`) in `AAct1PreAlphaSliceDirector`.
  - Synchronized Zone 2 Collapsed Gorge Bridge reality swap with `Shaders/PossibilityDissolve.usf`.
- **Phase 5: 8GB VRAM Guardian & Rendering Polish**:
  - Implemented multi-tiered dynamic VRAM sentinel in `UEdrathHardwareOptimizationSubsystem`: Level 1 Caution at 80% and Level 2 Emergency Throttling at 90% (7.2 GB ceiling).
  - Throttles texture streaming pool (`r.Streaming.PoolSize`), Nanite pool, and VSM physical pages to protect the RTX 5070 8GB laptop hardware envelope.
- **Phase 6: Comprehensive Automation & Invariant Validation**:
  - Added full automation test suites in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp`:
    - `FEdrathDualCameraAntiClippingAndRoofFadeTest`
    - `FEdrathEchoCombatSubFrameInterpolationTest`
    - `FEdrathForensicContradictionDeductionTest`
    - `FEdrathAct1FiveZoneContinuityTest`
    - `FEdrathHardwareVRAMBudgetGuardianTest`

## [0.5.0] - 2026-11-11

### Added
- **Stage 2 Pre-Alpha Playable Vertical Slice (*The Man Who Was Never Born*)**:
  - **Zone 1: Ancient Battlefield Awakening**:
    - Implemented `ABattlefieldWraithCharacter` (`Source/Edrath/Public/Character/BattlefieldWraithCharacter.h`, `Source/Edrath/Private/Character/BattlefieldWraithCharacter.cpp`) featuring dual timeline phase shield and vulnerability to Kael's 120-frame Echo Strikes (`TriggerEchoStrike(1.2f)`).
    - Implemented `ADyingSoldierActor` (`Source/Edrath/Public/World/DyingSoldierActor.h`, `Source/Edrath/Private/World/DyingSoldierActor.cpp`) broadcasting the iconic dialogue (*"Do not let my daughter be born"*) and registering initial forensic evidence.
  - **Zone 2: Collapsed Gorge Bridge**:
    - Implemented `AAct1GorgeBridgeActor` (`Source/Edrath/Public/World/Act1GorgeBridgeActor.h`, `Source/Edrath/Private/World/Act1GorgeBridgeActor.cpp`) with proximity chasm detection and Possibility Shift restoration from shattered ruins to an intact monolithic stone archway.
  - **Zone 3: 7-Day Looping Settlement**:
    - Implemented `ASettlementVillagerCharacter` (`Source/Edrath/Public/Character/SettlementVillagerCharacter.h`, `Source/Edrath/Private/Character/SettlementVillagerCharacter.cpp`) reacting dynamically to `OnSettlementLoopReset` with contextual amnesia dialogue branches across Days 1–6, Day 7 dread, and broken loop liberation.
  - **Zone 4: Kael's Settlement House (Interior Inspection)**:
    - Implemented `AKaelHouseInteriorActor` (`Source/Edrath/Public/World/KaelHouseInteriorActor.h`, `Source/Edrath/Private/World/KaelHouseInteriorActor.cpp`) handling real-time exterior roof hiding, seamless OTS third-person camera transitions, and forensic desk handwriting and scratched woman portrait clues.
  - **Zone 5: Local Crypt & The 114-Year-Dead Priest**:
    - Implemented `APriestCorpseActor` (`Source/Edrath/Public/World/PriestCorpseActor.h`, `Source/Edrath/Private/World/PriestCorpseActor.cpp`) combining skeletal sarcophagus forensic inspection with `AMemoryReconstructionAnchor` to shatter the 7-day settlement loop and expose the priest's memory echo.
  - **Master Level Script & World Partition Orchestration**:
    - Implemented `AAct1BattlefieldLevelScriptActor` (`Source/Edrath/Public/World/Act1BattlefieldLevelScriptActor.h`, `Source/Edrath/Private/World/Act1BattlefieldLevelScriptActor.cpp`) binding all 5 zones, director, and completion state.
    - Added level manifest (`Content/Maps/PreAlpha_Act1/L_PreAlpha_Act1_Manifest.json`) and World Partition Data Layers (`DataLayer_PresentTimeline.json`, `DataLayer_RejectedTimeline.json`, `DataLayer_MemoryEcho.json`).
  - **Automated Verification Test**:
    - Added `FEdrathStage2ComprehensiveVerticalSlicePlaythroughTest` in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp` validating all 5 zones end-to-end.

## [0.4.0] - 2026-11-10

### Added
- **Dynamic Dual-Perspective Reticle & Inspection Prompt HUD**:
  - Implemented `UEdrathReticleWidget` (`Source/Edrath/Public/UI/EdrathReticleWidget.h`, `Source/Edrath/Private/UI/EdrathReticleWidget.cpp`) providing seamless switching between Isometric ground cursor/telegraphing and Over-the-Shoulder Third-Person crosshair.
  - Added forensic examination focus detection and distance-scaled interact prompts (`[E] Inspect`).
- **Echo Combat Action & 120-Frame Timeline Buffer HUD**:
  - Implemented `UEchoCombatBufferWidget` (`Source/Edrath/Public/UI/EchoCombatBufferWidget.h`, `Source/Edrath/Private/UI/EchoCombatBufferWidget.cpp`) visualizing the 120-frame circular combat recording buffer.
  - Added recent combat action montage history, Echo Strike projection delay slider (`TriggerEchoStrike(1.2f)`), cooldown wheel, and regional resonance theme coloring (Veyl, Hollowgreen, Nhal, etc.).
- **Forensic Contradiction Deduction Board**:
  - Implemented `UForensicContradictionWidget` (`Source/Edrath/Public/UI/ForensicContradictionWidget.h`, `Source/Edrath/Private/UI/ForensicContradictionWidget.cpp`) enabling clue cross-referencing and contradiction resolution.
  - Registered default deduction rules for Act 1 Crypt priest revelation and Ilyra executioner blade mystery.
- **Master HUD Architecture & Mobile Touch Controls**:
  - Implemented `UEdrathTouchControlsWidget` (`Source/Edrath/Public/UI/EdrathTouchControlsWidget.h`, `Source/Edrath/Private/UI/EdrathTouchControlsWidget.cpp`) for on-screen touch actions on mobile platforms.
  - Expanded `AEdrathHUD` to orchestrate all UI widgets, input mode switching, and viewport layers.
  - Added comprehensive `FEdrathFullUIAndHUDArchitectureVerificationTest` in `Source/Edrath/Private/Tests/EdrathPreAlphaAutomationTest.cpp`.

## [0.3.0] - 2026-11-06

### Added
- **Mobile-First Engine Pipeline**:
  - Created `Config/Android/AndroidEngine.ini` stripping heavy PC features (Lumen, Nanite, VSM) in favor of CSM and ASTC texture streaming for mobile TBDR GPUs.
  - Configured `Config/DefaultGame.ini` with Android packaging metadata (ARM64, Vulkan, ASTC, SensorLandscape, SDK 34).
  - Added mobile touch control bindings in `Config/DefaultInput.ini` with virtual joystick integration.
- **Hardware Profile for RTX 5070 (8GB VRAM) & Ryzen 250 (16GB RAM)**:
  - Tuned `Config/DefaultEngine.ini` with VRAM safety caps (`r.Streaming.PoolSize=2560`, `r.Shadow.Virtual.MaxPhysicalPages=1536`).
  - Added CPU worker throttle (`r.ShaderCompiler.MaxShaderJobs=6`, `MaxShaderMemory=1536`) to protect 16GB system RAM from thrashing.
  - Capped Derived Data Cache (`MaxCacheSizeGB=32`) to protect 512GB SSD storage.
  - Added custom `[Windows_Laptop_RTX5070 DeviceProfile]` in `Config/DefaultDeviceProfiles.ini`.
- **Cross-Platform C++ Architecture**:
  - Implemented `UEdrathPlatformSubsystem` (`Source/Edrath/Public/EdrathPlatformSubsystem.h`) for automatic runtime mobile vs. PC hardware detection, dynamic device tier scaling, and touch control activation.
- **512GB SSD Space Management**:
  - Added `Scripts/CleanBuildArtifacts.ps1` and `Scripts/CleanBuildArtifacts.sh` for one-click purging of transient cooked packages and shader caches.

## [0.2.0] - 2026-11-04

### Added
- **Laptop Hardware Readiness & Device Profiles**:
  - Added dedicated scalability profiles (`Windows_Laptop_Battery`, `Windows_Laptop_Balanced`, `Windows_Laptop_Performance`) in `Config/DefaultDeviceProfiles.ini`.
  - Enabled UE 5.5 `ModelingToolsEditorMode`, `GeometryScripting`, and `ControlRig` inside `Edrath.uproject`.
- **Custom HLSL Shaders**:
  - Virtual shader path mounting (`/Project/Shaders`) in `Source/Edrath/EdrathModule.cpp`.
  - Added reality shaders: `PossibilityDissolve.usf`, `MemoryEchoGhost.usf`, and `PackedRGBACustomizer.usf`.
- **DevOps & Tooling**:
  - 1-Click environment setup scripts for Windows, macOS, and Linux in `Scripts/SetupLaptopEnvironment.*`.
  - Comprehensive 3D Modeling, Nanite polycount budgets, and skeletal socket pipeline guide.

## [0.1.0] - 2026-10-31

### Added
- **Core Architecture Base**:
  - Initialized `Source/EdrathCore` foundational C++ subsystems.
  - Implemented Black Clock reality-shifting managers and dynamic dual-perspective camera controller (isometric exterior to third-person interior).
  - Forensic Evidence Ledger and Memory Echo investigation state machines.
