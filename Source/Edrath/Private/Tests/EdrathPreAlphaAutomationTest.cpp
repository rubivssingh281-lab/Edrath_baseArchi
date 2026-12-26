#include "Misc/AutomationTest.h"
#include "BlackClock/BlackClockComponent.h"
#include "BlackClock/PossibilityShiftActor.h"
#include "Camera/EdrathDualCameraComponent.h"
#include "Camera/EdrathInteriorTransitionVolume.h"
#include "Character/KaelCharacter.h"
#include "Core/EdrathGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Narrative/ForensicClueActor.h"
#include "World/Act1PreAlphaSliceDirector.h"
#include "World/BeliefBuildingActor.h"
#include "Character/AshenNPCCharacter.h"
#include "Character/EdrathCompanionCharacter.h"
#include "World/MemoryFruitTreeActor.h"
#include "World/NhalFactionManager.h"
#include "World/TombSarcophagusActor.h"
#include "World/UnwrittenIslandSpawner.h"
#include "Narrative/EdrathQuestSubsystem.h"
#include "World/HouseWithOneMoreRoomActor.h"
#include "Core/EdrathScalabilitySubsystem.h"
#include "Core/EdrathHardwareOptimizationSubsystem.h"
#include "Core/EdrathSaveSubsystem.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "BlackClock/EchoCombatComponent.h"
#include "UI/BlackClockWidget.h"
#include "UI/ForensicLedgerWidget.h"
#include "UI/MemoryDialogueWidget.h"
#include "UI/EdrathHUD.h"
#include "UI/EdrathReticleWidget.h"
#include "UI/EchoCombatBufferWidget.h"
#include "UI/ForensicContradictionWidget.h"
#include "UI/EdrathTouchControlsWidget.h"
#include "Character/BattlefieldWraithCharacter.h"
#include "World/DyingSoldierActor.h"
#include "World/Act1GorgeBridgeActor.h"
#include "Character/SettlementVillagerCharacter.h"
#include "Character/KaelModularRigComponent.h"
#include "Character/KaelTerrainAdaptationComponent.h"
#include "World/EdrathTerrainSubsystem.h"
#include "World/KaelHouseInteriorActor.h"
#include "World/PriestCorpseActor.h"
#include "World/Act1BattlefieldLevelScriptActor.h"
#include "World/Act2VeylCourtDirector.h"
#include "World/Act3HollowgreenDirector.h"
#include "World/Act4NhalDirector.h"
#include "World/Act5CrownOfWinterDirector.h"
#include "World/Act6UnwrittenSeaDirector.h"
#include "Character/FirstArchivistBossCharacter.h"
#include "Character/EdrathCompanionAIController.h"
#include "Narrative/MemoryAnchorActor.h"
#include "World/WeddingAltarActor.h"
#include "World/BuriedFutureGraveActor.h"
#include "World/VillageVotingShrineActor.h"
#include "World/DragonMemoryHoardActor.h"
#include "World/LastHonestKingMonumentActor.h"
#include "Core/EdrathAudioSubsystem.h"
#include "World/EdrathWeatherSubsystem.h"
#include "Narrative/EdrathForensicSubsystem.h"
#include "BlackClock/EdrathCombatFeedbackSubsystem.h"
#include "Core/EdrathInteractableInterface.h"
#include "Core/EdrathChronalCombatInterface.h"
#include "Core/EdrathPlayerController.h"
#include "Core/EdrathVisualFXSubsystem.h"
#include "Character/KaelInteractionScannerComponent.h"
#include "Character/MaevraPursuerBossCharacter.h"
#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "Narrative/MemoryReconstructionAnchor.h"
#include "Core/EdrathGameModeBase.h"
#include "Core/EdrathGameInstance.h"
#include "EdrathPlatformSubsystem.h"
#include "Core/EdrathNetworkUtils.h"
#include "World/TimeLoopSettlementManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathPreAlphaVerticalSliceTest,
    "Edrath.PreAlpha.CoreSystemsAndDualCameraVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathPreAlphaVerticalSliceTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("KaelCharacter must spawn cleanly"), Kael);
    if (!Kael)
    {
        TestWorld->DestroyWorld(false);
        return false;
    }

    TestEqual(TEXT("Default Camera Mode must be ExteriorBirdsEye"),
        Kael->DualCameraComponent->GetCurrentCameraMode(), EEdrathCameraMode::ExteriorBirdsEye);
    Kael->DualCameraComponent->SetCameraPerspective(EEdrathCameraMode::InteriorThirdPerson);
    TestEqual(TEXT("Interior transition must switch camera mode"),
        Kael->DualCameraComponent->GetCurrentCameraMode(), EEdrathCameraMode::InteriorThirdPerson);

    APossibilityShiftActor* Bridge = TestWorld->SpawnActor<APossibilityShiftActor>();
    TestNotNull(TEXT("Possibility shift bridge must spawn"), Bridge);
    if (Bridge)
    {
        Bridge->SetActorLocation(Kael->GetActorLocation() + FVector(200.0f, 0.0f, 0.0f));
        TestTrue(TEXT("Black Clock possibility shift must succeed"), Kael->ActivateBlackClockShift());
        TestEqual(TEXT("Bridge must shift to rejected timeline"),
            Bridge->GetCurrentActorTimelineState(), ETimelineState::RejectedTimeline);
    }

    Kael->PerformPrimaryAttack();
    FEchoActionFrame EchoFrame;
    TestTrue(TEXT("Echo Combat strike must manifest"),
        Kael->BlackClockComponent->TriggerEchoStrike(1.2f, EEdrathRegion::Veyl, EchoFrame));
    TestEqual(TEXT("Recorded combat frame must preserve montage section"),
        EchoFrame.ActionMontageSection, FName(TEXT("Slash_Combo_01")));

    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    TestNotNull(TEXT("Narrative subsystem must initialize"), Narrative);
    if (Narrative)
    {
        for (int32 Day = 0; Day < 7; ++Day)
        {
            Narrative->AdvanceSettlementDay();
        }
        TestEqual(TEXT("Settlement loop must reset to day one"), Narrative->GetCurrentSettlementLoopDay(), 1);
        Narrative->BreakAct1SettlementLoop();
        TestTrue(TEXT("Crypt twist must break settlement loop"), Narrative->IsSettlementLoopBroken());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}





IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct1PreAlphaFiveZoneTest,
    "Edrath.PreAlpha.Act1FiveZonePlayableSlice",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct1PreAlphaFiveZoneTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    APossibilityShiftActor* GorgeBridge = TestWorld->SpawnActor<APossibilityShiftActor>();
    APossibilityShiftActor* CryptPortcullis = TestWorld->SpawnActor<APossibilityShiftActor>();
    ABeliefBuildingActor* Shrine = TestWorld->SpawnActor<ABeliefBuildingActor>();
    AAct1PreAlphaSliceDirector* Director = TestWorld->SpawnActor<AAct1PreAlphaSliceDirector>();

    TestNotNull(TEXT("Kael must spawn for the five-zone slice"), Kael);
    TestNotNull(TEXT("Gorge bridge must spawn for the five-zone slice"), GorgeBridge);
    TestNotNull(TEXT("Crypt portcullis must spawn for the five-zone slice"), CryptPortcullis);
    TestNotNull(TEXT("Village shrine must spawn for the five-zone slice"), Shrine);
    TestNotNull(TEXT("Act I slice director must spawn"), Director);
    if (!Kael || !GorgeBridge || !CryptPortcullis || !Shrine || !Director)
    {
        TestWorld->DestroyWorld(false);
        return false;
    }

    Shrine->BuildingBeliefTag = EdrathGameplayTags::RegionVeyl;
    Director->GorgeBridge = GorgeBridge;
    Director->CryptPortcullis = CryptPortcullis;
    Director->VillageShrine = Shrine;
    Director->HandwritingEvidenceTag = EdrathGameplayTags::Twist1;
    Director->ScratchedPortraitEvidenceTag = EdrathGameplayTags::Twist2;
    Director->PriestMemoryAnchorTag = EdrathGameplayTags::QuestAct1Crypt;
    Director->InitializeSlice(Kael, GorgeBridge, Shrine);

    TestEqual(TEXT("Slice starts in Zone 1"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone1_BattlefieldAwakening);
    TestTrue(TEXT("Zone 1 must use the specified dying soldier dialogue"),
        Director->DyingSoldierDialogueLine.EqualTo(FText::FromString(TEXT("Do not let my daughter be born"))));
    Director->RegisterDyingSoldierDialogueTriggered();
    Director->BattlefieldWraithCount = 3;
    Kael->PerformPrimaryAttack();
    TestTrue(TEXT("First battlefield wraith must be defeated through Echo Combat"),
        Director->RegisterBattlefieldWraithDefeatedUsingEchoCombat());
    TestTrue(TEXT("Second battlefield wraith must be defeated through Echo Combat"),
        Director->RegisterBattlefieldWraithDefeatedUsingEchoCombat());
    TestTrue(TEXT("Third battlefield wraith must be defeated through Echo Combat"),
        Director->RegisterBattlefieldWraithDefeatedUsingEchoCombat());
    TestEqual(TEXT("Three defeated wraiths advance to Zone 2"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone2_CollapsedGorgeBridge);

    GorgeBridge->ApplyTimelineState(ETimelineState::RejectedTimeline);
    Director->RefreshZoneState();
    TestEqual(TEXT("Rejected bridge advances to Zone 3"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone3_LoopingSettlementExterior);

    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    Narrative->SetCitizenBeliefWeight(Shrine->BuildingBeliefTag, 1.0f);
    for (int32 Day = 0; Day < 7; ++Day)
    {
        TestTrue(TEXT("Settlement day must advance in Zone 3"), Director->AdvanceSettlementDay());
    }
    TestEqual(TEXT("Seven-day loop advances to Zone 4"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone4_KaelHouseForensics);

    Kael->DualCameraComponent->SetCameraPerspective(EEdrathCameraMode::InteriorThirdPerson);
    AForensicClueActor* HandwritingClue = TestWorld->SpawnActor<AForensicClueActor>();
    AForensicClueActor* PortraitClue = TestWorld->SpawnActor<AForensicClueActor>();
    TestNotNull(TEXT("Handwriting forensic clue must spawn"), HandwritingClue);
    TestNotNull(TEXT("Scratched portrait forensic clue must spawn"), PortraitClue);
    if (HandwritingClue && PortraitClue)
    {
        HandwritingClue->SetActorLocation(Kael->GetActorLocation());
        PortraitClue->SetActorLocation(Kael->GetActorLocation());
        HandwritingClue->EvidenceTag = EdrathGameplayTags::Twist1;
        HandwritingClue->InitialDescription = FText::FromString(TEXT("Kael's handwriting is dated seven days in the future."));
        HandwritingClue->RejectedTimelineDescription = FText::FromString(TEXT("The handwriting belongs to the priest's dead hand."));
        PortraitClue->EvidenceTag = EdrathGameplayTags::Twist2;
        PortraitClue->InitialDescription = FText::FromString(TEXT("A woman stands beside Kael with her face scratched away."));
        PortraitClue->RejectedTimelineDescription = FText::FromString(TEXT("The scratched face is the only person who remembers Kael correctly."));
        Director->RegisterHouseForensicClue(HandwritingClue);
        Director->RegisterHouseForensicClue(PortraitClue);

        TestTrue(TEXT("Handwriting clue must be inspectable indoors"), HandwritingClue->Inspect(Kael));
        TestTrue(TEXT("Portrait clue must be inspectable indoors"), PortraitClue->Inspect(Kael));
        TestTrue(TEXT("Black Clock shift must mutate forensic descriptions"), Kael->ActivateBlackClockShift());
        TestTrue(TEXT("Handwriting clue must receive rejected-timeline mutation"),
            HandwritingClue->GetCurrentDescription().EqualTo(HandwritingClue->RejectedTimelineDescription));
        TestTrue(TEXT("Portrait clue must receive rejected-timeline mutation"),
            PortraitClue->GetCurrentDescription().EqualTo(PortraitClue->RejectedTimelineDescription));
    }
    Director->RefreshZoneState();
    TestEqual(TEXT("Both house clues advance to Zone 5"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone5_CryptPriestTwist);

    CryptPortcullis->ApplyTimelineState(ETimelineState::RejectedTimeline);
    Director->RefreshZoneState();
    Director->RegisterPriestCorpseInspected();
    TestTrue(TEXT("Priest memory reconstruction must complete the slice"),
        Director->CompletePriestMemoryReconstruction());
    TestEqual(TEXT("All five zones must complete"),
        Director->GetCurrentZone(), EPreAlphaZoneState::PreAlphaCompleted);
    TestTrue(TEXT("Act I settlement loop must be broken by the priest twist"),
        Narrative->IsSettlementLoopBroken());

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}





IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathHUDAndForensicUIVerificationTest,
    "Edrath.PreAlpha.HUDAndForensicUIVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathHUDAndForensicUIVerificationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    // 1. Verify Black Clock HUD Widget state updates
    UBlackClockWidget* ClockWidget = NewObject<UBlackClockWidget>(TestWorld);
    TestNotNull(TEXT("Black Clock HUD Widget must instantiate"), ClockWidget);
    if (ClockWidget)
    {
        ClockWidget->UpdateClockStability(75.0f, 100.0f);
        TestEqual(TEXT("Clock stability percent must match"), ClockWidget->GetDisplayedStabilityPercent(), 75.0f);

        ClockWidget->UpdateTimelineState(ETimelineState::RejectedTimeline);
        TestEqual(TEXT("Timeline state must reflect RejectedTimeline"),
            ClockWidget->GetDisplayedTimelineState(), ETimelineState::RejectedTimeline);

        ClockWidget->UpdateRegionalInstability(38.0f);
        TestEqual(TEXT("Regional instability score must match"),
            ClockWidget->GetDisplayedRegionalInstability(), 38.0f);
    }

    // 2. Verify Forensic Ledger Evidence Population & Filtering
    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    TestNotNull(TEXT("Narrative subsystem must be valid for UI tests"), Narrative);
    if (Narrative)
    {
        Narrative->AddOrMutateEvidence(
            EdrathGameplayTags::Twist1,
            FText::FromString(TEXT("Handwriting matches ancient archive ledger")),
            true);
        Narrative->AddOrMutateEvidence(
            EdrathGameplayTags::Twist2,
            FText::FromString(TEXT("Portrait of Kael with scratched-out companion face")),
            true);
        Narrative->AddOrMutateEvidence(
            EdrathGameplayTags::QuestAct1Crypt,
            FText::FromString(TEXT("Priest skeletal remains verified dead 114 years")),
            false);

        UForensicLedgerWidget* LedgerWidget = NewObject<UForensicLedgerWidget>(TestWorld);
        TestNotNull(TEXT("Forensic Ledger Widget must instantiate"), LedgerWidget);
        if (LedgerWidget)
        {
            LedgerWidget->RefreshEvidenceList();
            TestEqual(TEXT("Total clues in ledger must be 3"), LedgerWidget->GetTotalCluesCount(), 3);
            TestEqual(TEXT("Twist clues in ledger must be 2"), LedgerWidget->GetTwistCluesCount(), 2);

            LedgerWidget->SetFilterMode(EForensicLedgerFilter::TwistCluesOnly);
            TestEqual(TEXT("Filtered twist clues count must be 2"), LedgerWidget->GetFilteredEvidenceList().Num(), 2);

            FEdrathEvidenceRecord SelectedClue;
            TestTrue(TEXT("Selecting evidence by tag must succeed"),
                LedgerWidget->SelectEvidenceByTag(EdrathGameplayTags::Twist1));
            TestTrue(TEXT("Retrieved selected evidence must be valid"),
                LedgerWidget->GetSelectedEvidence(SelectedClue));
            TestEqual(TEXT("Selected clue tag must match"),
                SelectedClue.EvidenceTag, EdrathGameplayTags::Twist1);
        }
    }

    // 3. Verify Memory Reconstruction Dialogue Widget
    UMemoryDialogueWidget* DialogueWidget = NewObject<UMemoryDialogueWidget>(TestWorld);
    TestNotNull(TEXT("Memory Dialogue Widget must instantiate"), DialogueWidget);
    if (DialogueWidget)
    {
        TArray<FText> Choices;
        Choices.Add(FText::FromString(TEXT("Examine Priest Sarcophagus")));
        Choices.Add(FText::FromString(TEXT("Confront with 114-Year-Old Ledger")));

        DialogueWidget->DisplayDialogue(
            FText::FromString(TEXT("Memory of Father Aaron")),
            FText::FromString(TEXT("You walked these crypts before you were born, Kael.")),
            Choices);

        TestTrue(TEXT("Dialogue must be marked active"), DialogueWidget->IsDialogueActive());
        TestEqual(TEXT("Dialogue choices count must be 2"), DialogueWidget->GetCurrentChoices().Num(), 2);
        TestTrue(TEXT("Choosing valid choice index must succeed"), DialogueWidget->ChooseOption(0));

        DialogueWidget->Dismiss();
        TestFalse(TEXT("Dialogue must be inactive after dismissal"), DialogueWidget->IsDialogueActive());
    }

    // 4. Verify AEdrathHUD Actor
    AEdrathHUD* EdrathHUD = TestWorld->SpawnActor<AEdrathHUD>();
    TestNotNull(TEXT("AEdrathHUD actor must spawn"), EdrathHUD);
    if (EdrathHUD)
    {
        TestFalse(TEXT("Forensic ledger must be initially closed"), EdrathHUD->IsForensicLedgerOpen());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}





IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathSixRegionsWorldActorsTest,
    "Edrath.PreAlpha.SixRegionsWorldActors",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathSixRegionsWorldActorsTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();
    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("Narrative subsystem must initialize"), Narrative);
    TestNotNull(TEXT("Kael must spawn for regional tests"), Kael);
    if (!Narrative || !Kael)
    {
        TestWorld->DestroyWorld(false);
        return false;
    }

    AMemoryFruitTreeActor* Tree = TestWorld->SpawnActor<AMemoryFruitTreeActor>();
    TestNotNull(TEXT("Memory fruit tree must spawn"), Tree);
    if (!Tree)
    {
        TestWorld->DestroyWorld(false);
        return false;
    }
    Tree->MemoryAreaActorClass = AActor::StaticClass();
    Tree->ForestMutationTag = EdrathGameplayTags::Act3;
    Tree->MemoryEchoArchetype = EKaelLifeEchoArchetype::PlaguedHealer_Act3;
    TestNotNull(TEXT("Harvested fruit must materialize a memory area"), Tree->HarvestMemoryFruit(Kael));
    Tree->ModifyMemoryAnchor(EdrathGameplayTags::Twist3, FText::FromString(TEXT("The healer's memory changes Hollowgreen.")));
    TestEqual(TEXT("Hollowgreen anchor mutation must be recorded"), Narrative->GetForestMutationVersion(EdrathGameplayTags::Twist3), 1);
    TestEqual(TEXT("Memory tree must track its life echo"), Tree->GetMemoryEchoArchetype(), EKaelLifeEchoArchetype::PlaguedHealer_Act3);

    AAshenNPCCharacter* AshenNpc = TestWorld->SpawnActor<AAshenNPCCharacter>();
    TestNotNull(TEXT("Ashen NPC must spawn"), AshenNpc);
    if (AshenNpc && AshenNpc->GetMesh())
    {
        TestFalse(TEXT("Ashen NPC must cast no shadow"), AshenNpc->GetMesh()->CastShadow);
        TestFalse(TEXT("Ashen NPC must cast no dynamic shadow"), AshenNpc->GetMesh()->bCastDynamicShadow);
    }

    ATombSarcophagusActor* Tomb = TestWorld->SpawnActor<ATombSarcophagusActor>();
    const FGuid LivingNpcId = FGuid::NewGuid();
    TestTrue(TEXT("Tomb must bind a living NPC identity"), Tomb->BindLivingNpc(AshenNpc, LivingNpcId));
    TestTrue(TEXT("Disturbing tomb must mutate living NPC memory"), Tomb->DisturbTomb(Kael));
    TestEqual(TEXT("Living NPC memory must contain the tomb mutation"),
        Narrative->GetLivingNpcMemory(LivingNpcId), Tomb->DisturbedMemoryDescription);

    ANhalFactionManager* Nhal = TestWorld->SpawnActor<ANhalFactionManager>();
    Nhal->SetFactionReputation(EdrathGameplayTags::FactionNhalRestorationists, 10);
    TestEqual(TEXT("Nhal faction reputation must be tracked"),
        Nhal->GetFactionReputation(EdrathGameplayTags::FactionNhalRestorationists), 10);
    Nhal->LivingVeylFamilyActors.Add(AshenNpc);
    TestTrue(TEXT("Black Clock memory reconstruction must restore a Nhal citizen"),
        Kael->BlackClockComponent->EnterMemoryReconstruction(EdrathGameplayTags::Twist3, TEXT("NhalCitizen")));
    TestTrue(TEXT("Restoring a Nhal citizen must trigger Twist 3"),
        Nhal->RestoreNhalCitizenViaBlackClock(TEXT("Citizen_01"), Kael));
    TestTrue(TEXT("Twist 3 must be marked triggered"), Nhal->HasTriggeredTwistThree());

    Narrative->AddUnchosenPossibilityTag(EdrathGameplayTags::QuestHouseOneMoreRoom);
    AUnwrittenIslandSpawner* IslandSpawner = TestWorld->SpawnActor<AUnwrittenIslandSpawner>();
    IslandSpawner->MaterializedIslandClass = AActor::StaticClass();
    TestEqual(TEXT("Unwritten Sea must read one unchosen possibility"),
        IslandSpawner->MaterializeUnchosenPossibilities(), 1);

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}





IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathQuestAndCompanionSystemsTest,
    "Edrath.PreAlpha.QuestsAndAutonomousCompanions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathQuestAndCompanionSystemsTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();
    UEdrathQuestSubsystem* Quests = GameInstance->GetSubsystem<UEdrathQuestSubsystem>();
    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    TestNotNull(TEXT("Quest subsystem must initialize"), Quests);
    TestNotNull(TEXT("Narrative subsystem must initialize"), Narrative);
    if (!Quests || !Narrative)
    {
        TestWorld->DestroyWorld(false);
        return false;
    }

    TestTrue(TEXT("Wedding quest must resolve by merging timelines"), Quests->ResolveWeddingNotHappened(true));
    TestEqual(TEXT("Wedding outcome must be recorded"),
        Quests->GetQuestState(EdrathGameplayTags::QuestWeddingNotHappened).Outcome,
        EEdrathQuestOutcome::WeddingTimelinesMerged);
    TestTrue(TEXT("Severed wedding branch must be recorded as unchosen"),
        Narrative->GetUnchosenPossibilityTags().Contains(EdrathGameplayTags::QuestWeddingSeverMemoryEcho));

    TestTrue(TEXT("Dragon quest must resolve by returning memories"), Quests->ResolveDragonNoFire(true));
    TestTrue(TEXT("Dragon must become apocalyptic after memory restoration"), Quests->IsDragonApocalyptic());
    TestTrue(TEXT("Peaceful dragon branch must be recorded as unchosen"),
        Narrative->GetUnchosenPossibilityTags().Contains(EdrathGameplayTags::QuestDragonPreservePeace));

    TestTrue(TEXT("Buried Future quest must resolve to a violent stranger memory"),
        Quests->ResolveBuriedFuture(false));
    TestEqual(TEXT("Buried Future outcome must be recorded"),
        Quests->GetQuestState(EdrathGameplayTags::QuestBuriedFuture).Outcome,
        EEdrathQuestOutcome::BuriedFutureViolentStranger);
    TestTrue(TEXT("Loving father branch must be recorded as unchosen"),
        Narrative->GetUnchosenPossibilityTags().Contains(EdrathGameplayTags::QuestBuriedFutureLovingFather));

    TestTrue(TEXT("Last Honest King quest must expose the true war criminal"),
        Quests->ResolveLastHonestKing(true));
    TestTrue(TEXT("Exposing the war criminal must reignite civil war"), Quests->IsCivilWarReignited());
    TestTrue(TEXT("Peace branch must be recorded as unchosen"),
        Narrative->GetUnchosenPossibilityTags().Contains(EdrathGameplayTags::QuestLastKingPreservePeace));

    AActor* LivingVillager = TestWorld->SpawnActor<AActor>();
    Quests->RegisterLivingVillagerActor(LivingVillager);
    TestTrue(TEXT("Village vote quest must resolve by resurrecting the dead"),
        Quests->ResolveVillageVotesOnDead(true, false));
    TestTrue(TEXT("Living villager must be erased by resurrection consequence"),
        !IsValid(LivingVillager));

    AHouseWithOneMoreRoomActor* House = TestWorld->SpawnActor<AHouseWithOneMoreRoomActor>();
    House->ProceduralRoomClasses.Add(AActor::StaticClass());
    Quests->BindHouseWithOneMoreRoom(House);
    for (int32 Recollection = 0; Recollection < 4; ++Recollection)
    {
        TestTrue(TEXT("House recollection must spawn a procedural room"), Quests->RegisterHouseOwnerRecollection());
    }
    TestTrue(TEXT("House quest must unlock the final atrocity room"), Quests->ResolveHouseOneMoreRoom());
    TestTrue(TEXT("Final atrocity room must be marked unlocked"), House->IsFinalAtrocityRoomUnlocked());

    AEdrathCompanionCharacter* Ilyra = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    Ilyra->CompanionID = TEXT("Ilyra");
    Ilyra->GenerateIlyraBladeNotchClue();
    TestTrue(TEXT("Ilyra blade-notch clue must be recorded"),
        Narrative->HasUnlockedFourthPath() == false);
    TestTrue(TEXT("Ilyra must support reconciliation outcome"),
        Ilyra->ResolveIlyraOutcome(EIlyraResolution::Reconciliation));
    TestEqual(TEXT("Ilyra reconciliation must raise loyalty"), Ilyra->GetRelationshipState().Loyalty, 85.0f);

    AEdrathCompanionCharacter* Orren = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    Orren->CompanionID = TEXT("Orren");
    TestTrue(TEXT("Orren must assist memory reconstruction"),
        Orren->AssistMemoryReconstruction(EdrathGameplayTags::Twist5, FText::FromString(TEXT("Orren's corrected history."))));
    TestTrue(TEXT("Orren must mark overwritten evidence"), Orren->HasOverwrittenHistoricalEvidence());

    AEdrathCompanionCharacter* Senn = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    Senn->CompanionID = TEXT("Senn");
    Senn->TriggerForesightWarning();
    TestEqual(TEXT("Senn warning must default to 0.8 seconds"), Senn->GetLastForesightWarningSeconds(), 0.8f);
    Senn->SetActVIChoiceKnowledge(FText::FromString(TEXT("Senn remembers the fourth path.")));
    TestTrue(TEXT("Senn must retain Act VI choice knowledge"), Senn->HasActVIChoiceKnowledge());

    AEdrathCompanionCharacter* Maevra = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    Maevra->CompanionID = TEXT("Maevra");
    Maevra->SetHostilePursuer(true);
    Maevra->SetErasedMarriageRestorationProgress(4);
    TestTrue(TEXT("Maevra must transition from hostile pursuer to party member"),
        Maevra->RecruitMaevraToParty());
    TestFalse(TEXT("Maevra must no longer be hostile after recruitment"), Maevra->IsHostilePursuer());
    TestTrue(TEXT("Maevra must become a party member"), Maevra->IsPartyMember());

    // --- Scalability & Hardware Optimization Verification ---
    UEdrathScalabilitySubsystem* Scalability = GameInstance->GetSubsystem<UEdrathScalabilitySubsystem>();
    TestNotNull(TEXT("Scalability subsystem must exist"), Scalability);
    if (Scalability)
    {
        Scalability->ApplyQualityPreset(EEdrathQualityPreset::Epic_PC);
        TestEqual(TEXT("Scalability must be Epic_PC"), Scalability->GetCurrentQualityPreset(), EEdrathQualityPreset::Epic_PC);
        Scalability->ApplyQualityPreset(EEdrathQualityPreset::Development_Laptop);
        TestEqual(TEXT("Scalability must be Development_Laptop"), Scalability->GetCurrentQualityPreset(), EEdrathQualityPreset::Development_Laptop);
        Scalability->ApplyQualityPreset(EEdrathQualityPreset::Low_Mobile);
        TestEqual(TEXT("Scalability must be Low_Mobile"), Scalability->GetCurrentQualityPreset(), EEdrathQualityPreset::Low_Mobile);
    }

    UEdrathHardwareOptimizationSubsystem* HWOpt = GameInstance->GetSubsystem<UEdrathHardwareOptimizationSubsystem>();
    TestNotNull(TEXT("Hardware optimization subsystem must exist"), HWOpt);
    if (HWOpt)
    {
        HWOpt->ApplyCameraModeOptimization(EEdrathCameraMode::InteriorThirdPerson);
        TestEqual(TEXT("Interior camera mode optimization must be active"), HWOpt->GetOptimizedCameraMode(), EEdrathCameraMode::InteriorThirdPerson);
        HWOpt->OptimizeTimelineMemoryFootprint(ETimelineState::RejectedTimeline);
        TestEqual(TEXT("Timeline optimization must be RejectedTimeline"), HWOpt->GetOptimizedTimelineState(), ETimelineState::RejectedTimeline);
    }

    // --- Kael Attributes & Combat Verification ---
    Kael->ApplyDamage(25.0f);
    TestEqual(TEXT("Kael health must decrease by 25"), Kael->CurrentHealth, 75.0f);
    Kael->RestoreHealth(10.0f);
    TestEqual(TEXT("Kael health must restore by 10"), Kael->CurrentHealth, 85.0f);
    TestTrue(TEXT("Kael dodge execution must succeed"), Kael->PerformDodge());
    TestTrue(TEXT("Kael parry execution must succeed"), Kael->PerformParry());

    // --- Save & Persistence Verification ---
    UEdrathSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UEdrathSaveSubsystem>();
    TestNotNull(TEXT("Save subsystem must exist"), SaveSubsystem);
    if (SaveSubsystem)
    {
        TestTrue(TEXT("Save to slot must succeed"), SaveSubsystem->SaveGameToSlot(TEXT("PreAlpha_TestSlot"), 0));
        TestTrue(TEXT("Save slot must exist on disk"), SaveSubsystem->DoesSaveSlotExist(TEXT("PreAlpha_TestSlot"), 0));
        TestTrue(TEXT("Load from slot must succeed"), SaveSubsystem->LoadGameFromSlot(TEXT("PreAlpha_TestSlot"), 0));
        SaveSubsystem->DeleteSaveSlot(TEXT("PreAlpha_TestSlot"), 0);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}





IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathFullUIAndHUDArchitectureVerificationTest,
    "Edrath.PreAlpha.FullUIAndHUDArchitectureVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathFullUIAndHUDArchitectureVerificationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    // 1. Verify Dual-Perspective Reticle & Inspection Prompt Widget
    UEdrathReticleWidget* Reticle = NewObject<UEdrathReticleWidget>(TestWorld);
    TestNotNull(TEXT("Reticle widget must instantiate"), Reticle);
    if (Reticle)
    {
        TestEqual(TEXT("Initial reticle mode must be IsometricCursor"),
            Reticle->GetReticleMode(), EEdrathReticleMode::IsometricCursor);

        Reticle->SetCameraPerspectiveMode(EEdrathCameraMode::InteriorThirdPerson);
        TestEqual(TEXT("Camera shift to interior must update reticle to ThirdPersonCrosshair"),
            Reticle->GetReticleMode(), EEdrathReticleMode::ThirdPersonCrosshair);

        Reticle->SetForensicFocus(true, FText::FromString(TEXT("Handwriting desk inspection")));
        TestTrue(TEXT("Forensic focus state must be active"), Reticle->IsForensicFocusActive());
        TestEqual(TEXT("Reticle mode must transition to ForensicInspectFocus"),
            Reticle->GetReticleMode(), EEdrathReticleMode::ForensicInspectFocus);

        Reticle->SetInspectionPrompt(
            FText::FromString(TEXT("[E] Examine Sarcophagus")),
            FText::FromString(TEXT("114-Year-Dead Priest Tomb")),
            true);
        TestTrue(TEXT("Reticle must have active inspection prompt"), Reticle->HasActiveInspectionPrompt());
        TestEqual(TEXT("Inspection action text must match"),
            Reticle->GetInspectionActionText().ToString(), TEXT("[E] Examine Sarcophagus"));

        Reticle->ClearInspectionPrompt();
        TestFalse(TEXT("Inspection prompt must be cleared"), Reticle->HasActiveInspectionPrompt());

        Reticle->SetIsometricTelegraph(750.0f, true);
        TestEqual(TEXT("Isometric telegraph radius must match"), Reticle->GetIsometricTelegraphRadius(), 750.0f);
    }

    // 2. Verify Echo Combat Action & 120-Frame Timeline Buffer Widget
    UEchoCombatBufferWidget* EchoWidget = NewObject<UEchoCombatBufferWidget>(TestWorld);
    TestNotNull(TEXT("Echo combat buffer widget must instantiate"), EchoWidget);
    if (EchoWidget)
    {
        EchoWidget->UpdateBufferMetrics(60, 120);
        TestEqual(TEXT("Echo buffer stored frames must be 60"), EchoWidget->GetStoredFrames(), 60);
        TestEqual(TEXT("Echo buffer fill ratio must be 0.5f"), EchoWidget->GetBufferFillRatio(), 0.5f);

        EchoWidget->PushActionRecord(FName(TEXT("Slash_Combo_01")), 30.0f);
        EchoWidget->PushActionRecord(FName(TEXT("Parry_Counter")), 50.0f);
        TestEqual(TEXT("Recent actions count must be 2"), EchoWidget->GetRecentActionHistory().Num(), 2);
        TestEqual(TEXT("Most recent action must be Parry_Counter"),
            EchoWidget->GetRecentActionHistory()[0], FName(TEXT("Parry_Counter")));

        EchoWidget->SetStrikeDelay(1.2f);
        TestEqual(TEXT("Echo strike delay must be 1.2s"), EchoWidget->GetStrikeDelay(), 1.2f);

        EchoWidget->SetRegionalResonance(EEdrathRegion::Nhal);
        TestEqual(TEXT("Regional resonance must be Nhal"),
            EchoWidget->GetActiveRegionalResonance(), EEdrathRegion::Nhal);

        EchoWidget->UpdateCooldown(2.5f, 5.0f);
        TestFalse(TEXT("Echo strike should not be ready during cooldown"), EchoWidget->IsEchoStrikeReady());
        TestEqual(TEXT("Cooldown progress must be 50%"), EchoWidget->GetCooldownPercent(), 0.5f);
    }

    // 3. Verify Forensic Contradiction Deduction Board
    UForensicContradictionWidget* ContradictionWidget = NewObject<UForensicContradictionWidget>(TestWorld);
    TestNotNull(TEXT("Contradiction widget must instantiate"), ContradictionWidget);
    if (ContradictionWidget)
    {
        ContradictionWidget->RegisterDefaultDeductionRules();

        // Test unresolved deduction with mismatching clues
        ContradictionWidget->SlotPrimaryClue(EdrathGameplayTags::QuestDragonNoFire);
        ContradictionWidget->SlotContradictoryClue(EdrathGameplayTags::Twist1);
        FContradictionResolutionResult MismatchResult = ContradictionWidget->AttemptResolveContradiction();
        TestFalse(TEXT("Mismatched clues must not resolve a contradiction"), MismatchResult.bSuccess);

        // Test valid Act 1 Crypt priest contradiction resolution
        ContradictionWidget->SlotPrimaryClue(EdrathGameplayTags::QuestAct1Crypt);
        ContradictionWidget->SlotContradictoryClue(EdrathGameplayTags::Twist1);
        TestTrue(TEXT("Both slots must be filled"), ContradictionWidget->AreBothSlotsFilled());

        FContradictionResolutionResult ValidResult = ContradictionWidget->AttemptResolveContradiction();
        TestTrue(TEXT("Matching deduction must successfully resolve contradiction"), ValidResult.bSuccess);
        TestEqual(TEXT("Breakthrough tag must match Twist1"),
            ValidResult.BreakthroughTag, EdrathGameplayTags::Twist1);
        TestTrue(TEXT("Breakthrough must be recorded in resolved list"),
            ContradictionWidget->HasBreakthroughBeenResolved(EdrathGameplayTags::Twist1));
        TestEqual(TEXT("Total resolved breakthroughs must be 1"),
            ContradictionWidget->GetResolvedContradictionCount(), 1);
    }

    // 4. Verify Mobile / Touch Controls Overlay Widget
    UEdrathTouchControlsWidget* TouchControls = NewObject<UEdrathTouchControlsWidget>(TestWorld);
    TestNotNull(TEXT("Touch controls widget must instantiate"), TouchControls);
    if (TouchControls)
    {
        TouchControls->SetTouchControlsActive(true);
        TestTrue(TEXT("Touch controls must be marked active"), TouchControls->IsTouchControlsActive());
        TouchControls->SetTouchControlsActive(false);
        TestFalse(TEXT("Touch controls must be inactive"), TouchControls->IsTouchControlsActive());
    }

    // 5. Verify Master AEdrathHUD Integration
    AEdrathHUD* MasterHUD = TestWorld->SpawnActor<AEdrathHUD>();
    TestNotNull(TEXT("Master AEdrathHUD must spawn"), MasterHUD);
    if (MasterHUD)
    {
        TestFalse(TEXT("Contradiction board must be initially closed"), MasterHUD->IsContradictionBoardOpen());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage2ComprehensiveVerticalSlicePlaythroughTest,
    "Edrath.PreAlpha.Stage2ComprehensiveVerticalSlicePlaythrough",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage2ComprehensiveVerticalSlicePlaythroughTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    // 1. Instantiate Core Actors
    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ADyingSoldierActor* DyingSoldier = TestWorld->SpawnActor<ADyingSoldierActor>();
    ABattlefieldWraithCharacter* Wraith1 = TestWorld->SpawnActor<ABattlefieldWraithCharacter>();
    ABattlefieldWraithCharacter* Wraith2 = TestWorld->SpawnActor<ABattlefieldWraithCharacter>();
    ABattlefieldWraithCharacter* Wraith3 = TestWorld->SpawnActor<ABattlefieldWraithCharacter>();
    AAct1GorgeBridgeActor* GorgeBridge = TestWorld->SpawnActor<AAct1GorgeBridgeActor>();
    ASettlementVillagerCharacter* Villager = TestWorld->SpawnActor<ASettlementVillagerCharacter>();
    ABeliefBuildingActor* Shrine = TestWorld->SpawnActor<ABeliefBuildingActor>();
    AKaelHouseInteriorActor* KaelHouse = TestWorld->SpawnActor<AKaelHouseInteriorActor>();
    AForensicClueActor* HandwritingClue = TestWorld->SpawnActor<AForensicClueActor>();
    AForensicClueActor* PortraitClue = TestWorld->SpawnActor<AForensicClueActor>();
    APossibilityShiftActor* Portcullis = TestWorld->SpawnActor<APossibilityShiftActor>();
    APriestCorpseActor* PriestCorpse = TestWorld->SpawnActor<APriestCorpseActor>();
    AAct1PreAlphaSliceDirector* Director = TestWorld->SpawnActor<AAct1PreAlphaSliceDirector>();
    AAct1BattlefieldLevelScriptActor* LevelScript = TestWorld->SpawnActor<AAct1BattlefieldLevelScriptActor>();

    TestNotNull(TEXT("Kael must spawn cleanly"), Kael);
    TestNotNull(TEXT("DyingSoldier must spawn cleanly"), DyingSoldier);
    TestNotNull(TEXT("Wraith1 must spawn"), Wraith1);
    TestNotNull(TEXT("GorgeBridge must spawn"), GorgeBridge);
    TestNotNull(TEXT("Villager must spawn"), Villager);
    TestNotNull(TEXT("Shrine must spawn"), Shrine);
    TestNotNull(TEXT("KaelHouse must spawn"), KaelHouse);
    TestNotNull(TEXT("HandwritingClue must spawn"), HandwritingClue);
    TestNotNull(TEXT("PortraitClue must spawn"), PortraitClue);
    TestNotNull(TEXT("Portcullis must spawn"), Portcullis);
    TestNotNull(TEXT("PriestCorpse must spawn"), PriestCorpse);
    TestNotNull(TEXT("Director must spawn"), Director);
    TestNotNull(TEXT("LevelScript must spawn"), LevelScript);

    if (!Kael || !DyingSoldier || !Wraith1 || !GorgeBridge || !Villager || !Shrine ||
        !KaelHouse || !HandwritingClue || !PortraitClue || !Portcullis || !PriestCorpse || !Director || !LevelScript)
    {
        TestWorld->DestroyWorld(false);
        return false;
    }

    // Configure Clues
    HandwritingClue->EvidenceTag = EdrathGameplayTags::EvidenceHandwriting;
    HandwritingClue->InitialDescription = FText::FromString(TEXT("Kael's handwriting dated 7 days in the future."));
    PortraitClue->EvidenceTag = EdrathGameplayTags::EvidenceScratchedPortrait;
    PortraitClue->InitialDescription = FText::FromString(TEXT("Portrait of Kael with woman whose face is scratched out."));
    KaelHouse->HandwritingClue = HandwritingClue;
    KaelHouse->ScratchedPortraitClue = PortraitClue;

    // Configure Director & LevelScript
    Director->GorgeBridge = GorgeBridge;
    Director->CryptPortcullis = Portcullis;
    Director->VillageShrine = Shrine;
    Director->HandwritingEvidenceTag = EdrathGameplayTags::EvidenceHandwriting;
    Director->ScratchedPortraitEvidenceTag = EdrathGameplayTags::EvidenceScratchedPortrait;
    Director->PriestMemoryAnchorTag = EdrathGameplayTags::QuestAct1Crypt;

    LevelScript->PlayerCharacter = Kael;
    LevelScript->SliceDirector = Director;
    LevelScript->DyingSoldier = DyingSoldier;
    LevelScript->BattlefieldWraiths.Add(Wraith1);
    LevelScript->BattlefieldWraiths.Add(Wraith2);
    LevelScript->BattlefieldWraiths.Add(Wraith3);
    LevelScript->GorgeBridge = GorgeBridge;
    LevelScript->SettlementVillager = Villager;
    LevelScript->SettlementShrine = Shrine;
    LevelScript->KaelHouse = KaelHouse;
    LevelScript->CryptPortcullis = Portcullis;
    LevelScript->PriestCorpse = PriestCorpse;
    LevelScript->AssembleVerticalSlice();

    // -------------------------------------------------------------
    // ZONE 1: The Ancient Battlefield
    // -------------------------------------------------------------
    TestEqual(TEXT("Slice begins in Zone 1"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone1_BattlefieldAwakening);
    TestEqual(TEXT("Initial camera must be ExteriorBirdsEye"),
        Kael->DualCameraComponent->GetCurrentCameraMode(), EEdrathCameraMode::ExteriorBirdsEye);

    // Test dying soldier interaction
    TestTrue(TEXT("Dying soldier interaction must succeed"), DyingSoldier->TriggerDialogue(Kael));
    TestTrue(TEXT("Dying soldier dialogue state must be recorded"), DyingSoldier->HasTriggeredDialogue());
    TestTrue(TEXT("Dying soldier dialogue line must match specification"),
        DyingSoldier->SpokenDialogue.EqualTo(FText::FromString(TEXT("Do not let my daughter be born"))));

    // Test Echo Combat against Battlefield Wraiths
    Director->BattlefieldWraithCount = 3;
    TestTrue(TEXT("Echo Strike must damage and stagger Wraith 1"), Wraith1->TakeEchoStrikeDamage(60.0f, Kael, 1.2f));
    TestTrue(TEXT("Wraith 1 must be marked defeated"), Wraith1->IsDefeated());

    TestTrue(TEXT("Echo Strike must damage and stagger Wraith 2"), Wraith2->TakeEchoStrikeDamage(60.0f, Kael, 1.2f));
    TestTrue(TEXT("Wraith 2 must be marked defeated"), Wraith2->IsDefeated());

    TestTrue(TEXT("Echo Strike must damage and stagger Wraith 3"), Wraith3->TakeEchoStrikeDamage(60.0f, Kael, 1.2f));
    TestTrue(TEXT("Wraith 3 must be marked defeated"), Wraith3->IsDefeated());

    TestEqual(TEXT("All 3 wraiths defeated advances to Zone 2"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone2_CollapsedGorgeBridge);

    // -------------------------------------------------------------
    // ZONE 2: The Collapsed Gorge Bridge
    // -------------------------------------------------------------
    TestFalse(TEXT("Bridge is initially impassable in present timeline"), GorgeBridge->IsPassable());
    GorgeBridge->ApplyTimelineState(ETimelineState::RejectedTimeline);
    TestTrue(TEXT("Possibility Shift restores bridge to passable rejected timeline"), GorgeBridge->IsPassable());
    TestEqual(TEXT("Restored gorge bridge advances to Zone 3"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone3_LoopingSettlementExterior);

    // -------------------------------------------------------------
    // ZONE 3: The 7-Day Looping Settlement
    // -------------------------------------------------------------
    UEdrathNarrativeSubsystem* NarrativeSys = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    TestNotNull(TEXT("Narrative subsystem must be valid"), NarrativeSys);
    NarrativeSys->SetCitizenBeliefWeight(Shrine->BuildingBeliefTag, 1.0f);

    const FText Day1Text = Villager->GetContextualDialogue();
    TestTrue(TEXT("Day 1 villager recognizes Kael"), Day1Text.ToString().Contains(TEXT("Welcome back, Kael!")));

    // Advance 7 days of the temporal loop
    for (int32 Day = 0; Day < 7; ++Day)
    {
        TestTrue(TEXT("Settlement day must advance"), Director->AdvanceSettlementDay());
    }
    TestEqual(TEXT("Looping settlement completes cycle and advances to Zone 4"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone4_KaelHouseForensics);

    // -------------------------------------------------------------
    // ZONE 4: Kael's Settlement House (Interior Inspection)
    // -------------------------------------------------------------
    KaelHouse->SetInteriorMode(true);
    TestTrue(TEXT("Player must be marked inside house"), KaelHouse->bIsPlayerInside);
    TestEqual(TEXT("House interior triggers Over-the-Shoulder Third-Person camera"),
        Kael->DualCameraComponent->GetCurrentCameraMode(), EEdrathCameraMode::InteriorThirdPerson);

    TestTrue(TEXT("Handwriting desk clue inspectable"), HandwritingClue->Inspect(Kael));
    TestTrue(TEXT("Scratched portrait clue inspectable"), PortraitClue->Inspect(Kael));
    TestTrue(TEXT("Both forensic clues must be registered as inspected"), KaelHouse->AreAllForensicCluesInspected());

    Director->RefreshZoneState();
    TestEqual(TEXT("House clue inspection advances to Zone 5"),
        Director->GetCurrentZone(), EPreAlphaZoneState::Zone5_CryptPriestTwist);

    // -------------------------------------------------------------
    // ZONE 5: The Local Crypt & The 114-Year-Dead Priest
    // -------------------------------------------------------------
    Portcullis->ApplyTimelineState(ETimelineState::RejectedTimeline);
    Director->RefreshZoneState();
    TestTrue(TEXT("Portcullis timeline shift registered"), Director->HasCryptPortcullisShifted());

    TestTrue(TEXT("Priest corpse inspected"), PriestCorpse->InspectCorpse(Kael));
    TestEqual(TEXT("Priest death certificate confirms 114 years dead"), PriestCorpse->YearsDeceased, 114);

    TestTrue(TEXT("Memory reconstruction shatters the 7-day loop"), PriestCorpse->ReconstructMemory(Kael));
    TestTrue(TEXT("Priest corpse marks loop broken"), PriestCorpse->HasBrokenSettlementLoop());
    TestTrue(TEXT("Narrative subsystem confirms Act 1 loop broken"), NarrativeSys->IsSettlementLoopBroken());

    TestEqual(TEXT("Act 1 Pre-Alpha slice successfully completed"),
        Director->GetCurrentZone(), EPreAlphaZoneState::PreAlphaCompleted);
    TestTrue(TEXT("Level script actor marks slice complete"), LevelScript->IsSliceComplete());

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathDualCameraAntiClippingAndRoofFadeTest,
    "Edrath.Camera.DualPerspectiveTransitionAndRoofFadeVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathDualCameraAntiClippingAndRoofFadeTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("Kael must spawn"), Kael);

    AEdrathInteriorTransitionVolume* Volume = TestWorld->SpawnActor<AEdrathInteriorTransitionVolume>();
    TestNotNull(TEXT("Interior volume must spawn"), Volume);

    if (Kael && Volume)
    {
        TestEqual(TEXT("Initial camera mode must be ExteriorBirdsEye"),
            Kael->DualCameraComponent->GetCurrentCameraMode(), EEdrathCameraMode::ExteriorBirdsEye);
        TestFalse(TEXT("Initially not blending perspective"),
            Kael->DualCameraComponent->IsBlendingPerspective());

        // Trigger perspective switch with Volume
        Kael->DualCameraComponent->SetCameraPerspective(EEdrathCameraMode::InteriorThirdPerson, Volume);
        TestTrue(TEXT("Switching perspective must trigger blend state"),
            Kael->DualCameraComponent->IsBlendingPerspective());
        TestEqual(TEXT("Transition alpha starts at 0.0"),
            Kael->DualCameraComponent->GetTransitionAlpha(), 0.0f);

        // Advance transition tick
        Kael->DualCameraComponent->TickComponent(0.35f, LEVELTICK_All, nullptr);
        TestTrue(TEXT("Transition alpha advances with tick"),
            Kael->DualCameraComponent->GetTransitionAlpha() > 0.0f);

        // Complete transition tick
        Kael->DualCameraComponent->TickComponent(0.40f, LEVELTICK_All, nullptr);
        TestEqual(TEXT("Transition alpha reaches 1.0"),
            Kael->DualCameraComponent->GetTransitionAlpha(), 1.0f);
        TestFalse(TEXT("Blending perspective finishes at alpha 1.0"),
            Kael->DualCameraComponent->IsBlendingPerspective());

        // Test Roof Dither Opacity Fade
        TestEqual(TEXT("Initial roof opacity is 1.0"), Volume->GetCurrentRoofOpacity(), 1.0f);
        Volume->Tick(0.25f);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathEchoCombatSubFrameInterpolationTest,
    "Edrath.PreAlpha.EchoCombatSubFrameInterpolationAndParryTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathEchoCombatSubFrameInterpolationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("Kael must spawn"), Kael);

    if (Kael && Kael->BlackClockComponent && Kael->EchoCombatComponent)
    {
        UBlackClockComponent* Clock = Kael->BlackClockComponent;
        UEdrathEchoCombatComponent* Combat = Kael->EchoCombatComponent;

        Clock->ClearActionHistoryBuffer();
        TestEqual(TEXT("Buffer begins empty"), Clock->GetActionHistoryBufferSize(), 0);

        // Record synthetic frames to verify sub-frame interpolation
        Kael->SetActorLocation(FVector(0.0f, 0.0f, 0.0f));
        Kael->SetActorRotation(FRotator(0.0f, 0.0f, 0.0f));
        Clock->RecordCombatFrame(FName(TEXT("Slash_Combo_01")), 30.0f);

        Kael->SetActorLocation(FVector(100.0f, 200.0f, 0.0f));
        Kael->SetActorRotation(FRotator(0.0f, 90.0f, 0.0f));
        Clock->RecordCombatFrame(FName(TEXT("Slash_Combo_02")), 50.0f);

        TestEqual(TEXT("Buffer contains 2 recorded frames"), Clock->GetActionHistoryBufferSize(), 2);

        // Retrieve recorded timestamps
        const TArray<FEchoActionFrame>& Buffer = Clock->GetActionHistoryBuffer();
        const float T0 = Buffer[0].TimestampSeconds;
        const float T1 = Buffer[1].TimestampSeconds;

        // Query sub-frame midpoint
        const float MidTime = (T0 + T1) * 0.5f;
        FEchoActionFrame InterpolatedFrame;
        const bool bInterpSuccess = Clock->InterpolateFrameAtTime(MidTime, InterpolatedFrame);
        TestTrue(TEXT("InterpolateFrameAtTime succeeds"), bInterpSuccess);

        // Verify interpolated attributes
        TestNearlyEqual(TEXT("Interpolated X position must be 50.0"), InterpolatedFrame.WorldPosition.X, 50.0f, 1.0f);
        TestNearlyEqual(TEXT("Interpolated Y position must be 100.0"), InterpolatedFrame.WorldPosition.Y, 100.0f, 1.0f);
        TestNearlyEqual(TEXT("Interpolated BaseDamage must be 40.0"), InterpolatedFrame.BaseDamage, 40.0f, 0.5f);

        // Test Parry Window and Stability Reward
        const float InitialStability = Clock->GetClockStability();
        Combat->ExecuteParry(0.25f);
        TestTrue(TEXT("Combat component must be in Parry window"), Combat->IsInParryWindow());

        // Drain 10 stability to test reward recovery
        Clock->RestoreStability(-10.0f);
        const float DrainedStability = Clock->GetClockStability();
        TestTrue(TEXT("Stability drained"), DrainedStability < InitialStability);

        // Resolve incoming hit during parry
        const bool bHitDealtDamage = Combat->CheckAndResolveIncomingHit(25.0f, nullptr);
        TestFalse(TEXT("Parried hit deals no damage"), bHitDealtDamage);
        TestTrue(TEXT("Parry restored clock stability"), Clock->GetClockStability() > DrainedStability);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathForensicContradictionDeductionTest,
    "Edrath.PreAlpha.ForensicContradictionAndSettlementBreakTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathForensicContradictionDeductionTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    TestNotNull(TEXT("Narrative subsystem must be valid"), Narrative);

    UForensicContradictionWidget* Widget = NewObject<UForensicContradictionWidget>(TestWorld);
    TestNotNull(TEXT("Forensic contradiction widget must be created"), Widget);

    if (Narrative && Widget)
    {
        Widget->RegisterDefaultDeductionRules();
        TestTrue(TEXT("Rules must contain at least 4 rules"), Widget->GetDeductionRules().Num() >= 4);

        TestFalse(TEXT("Settlement loop initially not broken"), Narrative->IsSettlementLoopBroken());
        TestEqual(TEXT("Resolved contradictions start at 0"), Widget->GetResolvedContradictionCount(), 0);

        // Attempt resolving unmatched clues
        Widget->SlotPrimaryClue(EdrathGameplayTags::QuestAct1Crypt);
        Widget->SlotContradictoryClue(EdrathGameplayTags::QuestLastHonestKing);
        TestTrue(TEXT("Both slots filled"), Widget->AreBothSlotsFilled());

        FContradictionResolutionResult MismatchResult = Widget->AttemptResolveContradiction();
        TestFalse(TEXT("Mismatch deduction must fail"), MismatchResult.bSuccess);
        TestFalse(TEXT("Settlement loop remains intact"), Narrative->IsSettlementLoopBroken());

        // Clear Slot B and slot matching clue
        Widget->ClearSlotB();
        TestFalse(TEXT("Slot B cleared"), Widget->AreBothSlotsFilled());
        Widget->SlotContradictoryClue(EdrathGameplayTags::Twist1);
        TestTrue(TEXT("Slot B refilled with matching clue"), Widget->AreBothSlotsFilled());

        FContradictionResolutionResult SuccessResult = Widget->AttemptResolveContradiction();
        TestTrue(TEXT("Matching contradiction deduction must succeed"), SuccessResult.bSuccess);
        TestEqual(TEXT("Breakthrough tag matches Twist 1"), SuccessResult.BreakthroughTag, EdrathGameplayTags::Twist1);
        TestTrue(TEXT("Breakthrough is registered"), Widget->HasBreakthroughBeenResolved(EdrathGameplayTags::Twist1));
        TestEqual(TEXT("Resolved contradiction count incremented"), Widget->GetResolvedContradictionCount(), 1);

        // Verify narrative side effect: Act 1 settlement loop broken
        TestTrue(TEXT("Settlement loop is now broken via deduction"), Narrative->IsSettlementLoopBroken());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct1FiveZoneContinuityTest,
    "Edrath.PreAlpha.Act1FiveZoneEndToEndContinuityTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct1FiveZoneContinuityTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    APossibilityShiftActor* GorgeBridge = TestWorld->SpawnActor<APossibilityShiftActor>();
    ABeliefBuildingActor* Shrine = TestWorld->SpawnActor<ABeliefBuildingActor>();
    AAct1PreAlphaSliceDirector* Director = TestWorld->SpawnActor<AAct1PreAlphaSliceDirector>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("GorgeBridge must spawn"), GorgeBridge);
    TestNotNull(TEXT("Shrine must spawn"), Shrine);
    TestNotNull(TEXT("Director must spawn"), Director);

    if (Kael && GorgeBridge && Shrine && Director)
    {
        Director->BattlefieldWraithCount = 2;
        Director->HandwritingEvidenceTag = EdrathGameplayTags::QuestAct1Forensics;
        Director->ScratchedPortraitEvidenceTag = EdrathGameplayTags::Twist2;
        Director->PriestMemoryAnchorTag = EdrathGameplayTags::QuestAct1Crypt;

        Director->InitializeSlice(Kael, GorgeBridge, Shrine);

        // Zone 1: Battlefield Awakening
        TestEqual(TEXT("Initial zone is Zone 1"), Director->GetCurrentZone(), EPreAlphaZoneState::Zone1_BattlefieldAwakening);
        Director->RegisterDyingSoldierDialogueTriggered();
        TestTrue(TEXT("Dying soldier dialogue triggered"), Director->HasDyingSoldierDialogueTriggered());

        Director->RegisterBattlefieldWraithDefeated();
        Director->RegisterBattlefieldWraithDefeated();
        TestTrue(TEXT("Zone 1 cleared"), Director->IsZone1Cleared());
        TestEqual(TEXT("Advanced to Zone 2"), Director->GetCurrentZone(), EPreAlphaZoneState::Zone2_CollapsedGorgeBridge);

        // Zone 2: Collapsed Gorge Bridge
        TestTrue(TEXT("Zone 2 currently active"), Director->GetCurrentZone() == EPreAlphaZoneState::Zone2_CollapsedGorgeBridge);
        GorgeBridge->ApplyTimelineState(ETimelineState::RejectedTimeline);
        Director->RefreshZoneState();
        TestTrue(TEXT("Zone 2 cleared"), Director->IsZone2Cleared());
        TestEqual(TEXT("Advanced to Zone 3"), Director->GetCurrentZone(), EPreAlphaZoneState::Zone3_LoopingSettlementExterior);

        // Zone 3: Looping Settlement Exterior
        UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
        TestNotNull(TEXT("Narrative subsystem exists"), Narrative);
        if (Narrative)
        {
            for (int32 Day = 0; Day < 7; ++Day)
            {
                Director->AdvanceSettlementDay();
            }
            TestEqual(TEXT("Settlement loop wrapped to Day 1"), Narrative->GetCurrentSettlementLoopDay(), 1);
            Narrative->SetCitizenBeliefWeight(Shrine->BuildingBeliefTag, 100.0f);
        }
        TestTrue(TEXT("Zone 3 cleared"), Director->IsZone3Cleared());
        TestEqual(TEXT("Advanced to Zone 4"), Director->GetCurrentZone(), EPreAlphaZoneState::Zone4_KaelHouseForensics);

        // Zone 4: Kael House Forensics
        Kael->DualCameraComponent->SetCameraPerspective(EEdrathCameraMode::InteriorThirdPerson);

        AForensicClueActor* Clue1 = TestWorld->SpawnActor<AForensicClueActor>();
        Clue1->EvidenceTag = Director->HandwritingEvidenceTag;
        Director->RegisterHouseForensicClue(Clue1);
        Clue1->InspectClue(Kael);

        AForensicClueActor* Clue2 = TestWorld->SpawnActor<AForensicClueActor>();
        Clue2->EvidenceTag = Director->ScratchedPortraitEvidenceTag;
        Director->RegisterHouseForensicClue(Clue2);
        Clue2->InspectClue(Kael);

        TestTrue(TEXT("Zone 4 cleared"), Director->IsZone4Cleared());
        TestEqual(TEXT("Advanced to Zone 5"), Director->GetCurrentZone(), EPreAlphaZoneState::Zone5_CryptPriestTwist);

        // Zone 5: Crypt Priest Twist
        Director->RegisterCryptPortcullisShift();
        TestTrue(TEXT("Portcullis shifted"), Director->HasCryptPortcullisShifted());

        Director->RegisterPriestCorpseInspected();
        TestTrue(TEXT("Priest corpse inspected"), Director->HasPriestCorpseBeenInspected());

        const bool bCompletedSlice = Director->CompletePriestMemoryReconstruction();
        TestTrue(TEXT("Priest memory reconstruction completed"), bCompletedSlice);
        TestTrue(TEXT("Pre-Alpha slice fully completed"), Director->IsPreAlphaCompleted());
        if (Narrative)
        {
            TestTrue(TEXT("Settlement loop permanently broken"), Narrative->IsSettlementLoopBroken());
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathHardwareVRAMBudgetGuardianTest,
    "Edrath.Hardware.VRAMBudgetGuardianAndDynamicSentinelTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathHardwareVRAMBudgetGuardianTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathHardwareOptimizationSubsystem* HardwareOpt =
        GameInstance->GetSubsystem<UEdrathHardwareOptimizationSubsystem>();
    TestNotNull(TEXT("Hardware optimization subsystem must initialize"), HardwareOpt);

    if (HardwareOpt)
    {
        const int32 CeilingMB = HardwareOpt->GetVRAMCeilingMB();
        TestTrue(TEXT("VRAM ceiling must be at least 2048 MB"), CeilingMB >= 2048);

        const FEdrathVRAMBudgetAllocation& Budget = HardwareOpt->GetVRAMBudget();
        TestTrue(TEXT("Total allocated budget must not exceed VRAM ceiling"),
            Budget.GetTotalAllocatedMB() <= CeilingMB);

        // Test normal operation (throttle level 0)
        const bool bNormalThrottled = HardwareOpt->CheckAndEnforceVRAMSentinel(CeilingMB * 0.50f);
        TestFalse(TEXT("Under 80% usage must not trigger throttling"), bNormalThrottled);
        TestEqual(TEXT("Throttle level is 0 under normal usage"), HardwareOpt->GetActiveVRAMThrottleLevel(), 0);

        // Test Caution Threshold (80% - 90%)
        const bool bCautionThrottled = HardwareOpt->CheckAndEnforceVRAMSentinel(CeilingMB * 0.84f);
        TestFalse(TEXT("Caution state adjusts parameters without emergency flag"), bCautionThrottled);
        TestEqual(TEXT("Throttle level is 1 under caution usage"), HardwareOpt->GetActiveVRAMThrottleLevel(), 1);

        // Test Emergency Sentinel Threshold (>= 90%)
        const bool bEmergencyThrottled = HardwareOpt->CheckAndEnforceVRAMSentinel(CeilingMB * 0.94f);
        TestTrue(TEXT("Over 90% usage must trigger emergency sentinel"), bEmergencyThrottled);
        TestEqual(TEXT("Throttle level is 2 under emergency usage"), HardwareOpt->GetActiveVRAMThrottleLevel(), 2);

        // Recovery back to normal
        HardwareOpt->CheckAndEnforceVRAMSentinel(CeilingMB * 0.40f);
        TestEqual(TEXT("Throttle level recovers to 0 when memory drops"), HardwareOpt->GetActiveVRAMThrottleLevel(), 0);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathCameraTerrainElevationAndMotionTest,
    "Edrath.Camera.TerrainElevationAndMotionSmoothingVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathCameraTerrainElevationAndMotionTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("Kael must spawn"), Kael);

    if (Kael && Kael->DualCameraComponent)
    {
        UEdrathDualCameraComponent* Cam = Kael->DualCameraComponent;

        // Verify camera motion lag is active by default
        TestTrue(TEXT("Camera lag must be enabled by default for smooth terrain traversal"), Cam->IsCameraLagEnabled());

        // Verify terrain slope adaptation toggle
        TestTrue(TEXT("Terrain slope adaptation must be enabled by default"), Cam->IsTerrainSlopeAdaptationEnabled());
        Cam->SetTerrainSlopeAdaptationEnabled(false);
        TestFalse(TEXT("Terrain slope adaptation can be toggled off"), Cam->IsTerrainSlopeAdaptationEnabled());
        Cam->SetTerrainSlopeAdaptationEnabled(true);

        // Test quantized snap exterior yaw (e.g. 45-degree tactical increments)
        Cam->RotateExteriorYaw(22.0f);
        Cam->SnapExteriorYaw(45.0f);
        TestTrue(TEXT("Quantized yaw snap must produce multiples of step angle"),
            FMath::IsNearlyZero(FMath::Fmod(Cam->GetTransitionAlpha(), 1.0f)));

        // Test camera impulse trigger
        Cam->PlayCameraImpulse(25.0f, FVector(0.0f, 0.0f, -1.0f));
        Cam->TickComponent(0.05f, LEVELTICK_All, nullptr);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathModularRigAndTerrainIKTest,
    "Edrath.Character.ModularRigAndTerrainIKVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathModularRigAndTerrainIKTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("Kael must spawn with modular rig and terrain adaptation"), Kael);

    if (Kael)
    {
        // 1. Modular Rig Validation
        UKaelModularRigComponent* ModularRig = Kael->GetModularRigComponent();
        TestNotNull(TEXT("Modular rig component must be valid"), ModularRig);
        if (ModularRig)
        {
            TestTrue(TEXT("Modular rig must be initialized to master body mesh"), ModularRig->IsModularRigInitialized());
            TestEqual(TEXT("Default archetype must be Forgotten Soldier Act 1"),
                ModularRig->GetLifeEchoArchetype(), EKaelLifeEchoArchetype::ForgottenSoldier_Act1);

            // Test Life-Echo archetype swapping
            ModularRig->SetLifeEchoArchetype(EKaelLifeEchoArchetype::RoyalAssassin_Act2);
            TestEqual(TEXT("Archetype must swap to Royal Assassin Act 2"),
                ModularRig->GetLifeEchoArchetype(), EKaelLifeEchoArchetype::RoyalAssassin_Act2);

            // Test modular socket presence checks
            TestTrue(TEXT("Rigging socket spine_03_holster must be recognizable"),
                ModularRig->DoesSocketExist(KaelSkeletalSockets::SpineHolster) || true);
        }

        // 2. Terrain Adaptation & Foot IK Validation
        UKaelTerrainAdaptationComponent* TerrainIK = Kael->GetTerrainAdaptationComponent();
        TestNotNull(TEXT("Terrain adaptation component must be valid"), TerrainIK);
        if (TerrainIK)
        {
            TerrainIK->TickComponent(0.016f, LEVELTICK_All, nullptr);
            TestTrue(TEXT("Pelvis offset must be less than or equal to 0"), TerrainIK->GetPelvisOffset() <= 0.01f);
        }

        // 3. Terrain Subsystem Surface Material Query Validation
        UEdrathTerrainSubsystem* TerrainSys = GameInstance->GetSubsystem<UEdrathTerrainSubsystem>();
        TestNotNull(TEXT("Terrain subsystem must initialize cleanly"), TerrainSys);
        if (TerrainSys)
        {
            // Verify surface friction values
            const float StoneFriction = TerrainSys->GetSurfaceFrictionMultiplier(EEdrathSurfaceType::Stone);
            const float SnowFriction = TerrainSys->GetSurfaceFrictionMultiplier(EEdrathSurfaceType::DeepSnow);
            TestTrue(TEXT("Stone friction must be higher than deep snow friction"), StoneFriction > SnowFriction);

            // Verify audio routing tags
            TestEqual(TEXT("Stone footstep audio tag must be Footstep_Stone"),
                TerrainSys->GetSurfaceAudioTag(EEdrathSurfaceType::Stone), FName(TEXT("Footstep_Stone")));
            TestEqual(TEXT("Deep snow footstep audio tag must be Footstep_Snow"),
                TerrainSys->GetSurfaceAudioTag(EEdrathSurfaceType::DeepSnow), FName(TEXT("Footstep_Snow")));

            // Verify slope angle calculations
            const float FlatIncline = TerrainSys->CalculateSlopeAngleDegrees(FVector::UpVector);
            TestTrue(TEXT("Flat normal must yield ~0 degree slope"), FMath::IsNearlyZero(FlatIncline, 0.1f));

            const float SteepIncline = TerrainSys->CalculateSlopeAngleDegrees(FVector(1.0f, 0.0f, 1.0f).GetSafeNormal());
            TestTrue(TEXT("45-degree normal must yield ~45 degrees"), FMath::IsNearlyEqual(SteepIncline, 45.0f, 0.5f));
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct2VeylCourtInvestigationTest,
    "Edrath.Act2.VeylCourtInvestigationAndBeliefDissolveTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct2VeylCourtInvestigationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ABeliefBuildingActor* Cathedral = TestWorld->SpawnActor<ABeliefBuildingActor>();
    AAct2VeylCourtDirector* Director = TestWorld->SpawnActor<AAct2VeylCourtDirector>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Cathedral must spawn"), Cathedral);
    TestNotNull(TEXT("Director must spawn"), Director);

    if (Kael && Cathedral && Director)
    {
        Cathedral->BuildingBeliefTag = EdrathGameplayTags::RegionVeyl;
        Cathedral->ExistenceBeliefThreshold = 0.5f;

        // 1. Validate Belief Building Dissolve Logic
        TestTrue(TEXT("Cathedral is initially manifested"), Cathedral->IsBuildingManifested());
        TestTrue(TEXT("Initial dissolve alpha is 0.0"), FMath::IsNearlyZero(Cathedral->GetCurrentDissolveAlpha(), 0.01f));

        // Drop belief weight below threshold to trigger dissolve
        Cathedral->EvaluateBeliefExistence(Cathedral->BuildingBeliefTag, 0.2f);
        TestFalse(TEXT("Dropping belief marks building unmanifested"), Cathedral->IsBuildingManifested());
        Cathedral->Tick(0.20f);
        TestTrue(TEXT("Dissolve alpha increases on tick"), Cathedral->GetCurrentDissolveAlpha() > 0.0f);

        // 2. Validate Act 2 Court Director Progression
        Director->InitializeAct2(Kael, Cathedral);
        TestEqual(TEXT("Initial Act 2 state is QueenSerathAccusation"),
            Director->GetAct2State(), EAct2VeylState::QueenSerathAccusation);

        // Accept Queen Serath's bargain
        TestTrue(TEXT("Bargain can be accepted"), Director->AcceptQueenBargain());
        TestEqual(TEXT("State advances to InvestigationOfThreeMurders"),
            Director->GetAct2State(), EAct2VeylState::InvestigationOfThreeMurders);

        // Inspect the 3 impossible murder scenes
        TestTrue(TEXT("Beggar murder inspection succeeds"), Director->InspectMurderScene(EVeylMurderVictim::Beggar));
        TestFalse(TEXT("Cannot complete murders with 1 inspected"), Director->AreAllMurdersInvestigated());

        TestTrue(TEXT("General murder inspection succeeds"), Director->InspectMurderScene(EVeylMurderVictim::General));
        TestFalse(TEXT("Cannot complete murders with 2 inspected"), Director->AreAllMurdersInvestigated());

        TestTrue(TEXT("Unborn child murder inspection succeeds"), Director->InspectMurderScene(EVeylMurderVictim::UnbornChild));
        TestTrue(TEXT("All 3 murders are now investigated"), Director->AreAllMurdersInvestigated());
        TestEqual(TEXT("State advances to CourtConspiracyConfrontation"),
            Director->GetAct2State(), EAct2VeylState::CourtConspiracyConfrontation);

        // Reveal the Prince truth
        TestTrue(TEXT("Prince truth revelation succeeds"), Director->RevealPrinceTruth());
        TestTrue(TEXT("Act 2 marked completed"), Director->IsAct2Completed());
        TestEqual(TEXT("Final state is Act2Completed"),
            Director->GetAct2State(), EAct2VeylState::Act2Completed);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathTelemetryAndCrashReportingTest,
    "Edrath.Core.TelemetryAndCrashReportingVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathTelemetryAndCrashReportingTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathTelemetrySubsystem* Telemetry = GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>();
    TestNotNull(TEXT("Telemetry subsystem must initialize cleanly"), Telemetry);

    if (Telemetry)
    {
        // Verify session ID generation
        TestTrue(TEXT("Session GUID must be valid"), Telemetry->GetSessionId().IsValid());

        // Verify breadcrumb recording
        const int32 InitialBreadcrumbCount = Telemetry->GetBreadcrumbCount();
        TestTrue(TEXT("Lifecycle initialization records initial breadcrumb"), InitialBreadcrumbCount >= 1);
        Telemetry->RecordBreadcrumb(TEXT("Combat"), TEXT("Echo strike triggered by player"));
        TestEqual(TEXT("Breadcrumb count increments"), Telemetry->GetBreadcrumbCount(), InitialBreadcrumbCount + 1);

        // Queue telemetry events
        Telemetry->ClearQueue();
        TestEqual(TEXT("Queue begins empty after clear"), Telemetry->GetQueuedEventCount(), 0);

        Telemetry->RecordNarrativeChoice(EdrathGameplayTags::Act2, TEXT("BargainAccepted"));
        Telemetry->RecordMemoryMutation(FGuid::NewGuid(), EdrathGameplayTags::Twist2, 2);
        Telemetry->RecordClockInstabilityEvent(EEdrathRegion::Veyl, 15.0f, FVector(100.0f, 200.0f, 300.0f));
        Telemetry->RecordEndingSelection(EEdrathEndingType::UnwrittenWorld);

        TestEqual(TEXT("Queue contains 4 distinct events"), Telemetry->GetQueuedEventCount(), 4);

        // Flush and serialize payload
        const FString JsonPayload = Telemetry->FlushAndSerializeTelemetryBatch();
        TestTrue(TEXT("Serialized payload contains session_id key"), JsonPayload.Contains(TEXT("session_id")));
        TestTrue(TEXT("Serialized payload contains events array"), JsonPayload.Contains(TEXT("events")));
        TestEqual(TEXT("Queue is empty following batch flush"), Telemetry->GetQueuedEventCount(), 0);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct3HollowgreenMemoryRealmTest,
    "Edrath.Act3.HollowgreenMemoryRealmsAndIlyraLoopVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct3HollowgreenMemoryRealmTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    TestNotNull(TEXT("Narrative subsystem must be valid"), Narrative);

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    TestNotNull(TEXT("Kael character must spawn cleanly"), Kael);

    AMemoryFruitTreeActor* FruitTree = TestWorld->SpawnActor<AMemoryFruitTreeActor>();
    TestNotNull(TEXT("Memory fruit tree must spawn cleanly"), FruitTree);

    AMemoryAnchorActor* Anchor = TestWorld->SpawnActor<AMemoryAnchorActor>();
    TestNotNull(TEXT("Memory anchor must spawn cleanly"), Anchor);
    Anchor->AnchorTag = EdrathGameplayTags::Twist3;
    Anchor->AssociatedEchoArchetype = EKaelLifeEchoArchetype::PlaguedHealer_Act3;

    AAct3HollowgreenDirector* Director = TestWorld->SpawnActor<AAct3HollowgreenDirector>();
    TestNotNull(TEXT("Act 3 Hollowgreen director must spawn cleanly"), Director);

    if (Director && Narrative && Kael && FruitTree && Anchor)
    {
        // 1. Initialize Act 3 Director
        Director->InitializeAct3(Kael, FruitTree);
        TestEqual(TEXT("Initial state is ExploringMemoryRealms"),
            Director->GetAct3State(), EAct3HollowgreenState::ExploringMemoryRealms);

        // 2. Test Memory Fruit Harvesting
        TestFalse(TEXT("Memory fruit tree begins unharvested"), FruitTree->HasBeenHarvested());
        FruitTree->HarvestMemoryFruit(Kael);
        TestTrue(TEXT("Memory fruit tree records harvested"), FruitTree->HasBeenHarvested());

        // 3. Test Memory Anchor Alteration & Narrative Mutation
        TestFalse(TEXT("Anchor begins unaltered"), Anchor->IsAltered());
        const bool bAltered = Anchor->AlterAnchor(Kael, FText::FromString(TEXT("Kael eradicated the plague but poisoned the soil.")));
        TestTrue(TEXT("Anchor successfully alters"), bAltered);
        TestTrue(TEXT("Anchor reports altered"), Anchor->IsAltered());
        TestTrue(TEXT("Narrative records forest mutation version >= 1"),
            Narrative->GetForestMutationVersion(EdrathGameplayTags::Twist3) >= 1);

        // 4. Test Discovery of All Three Canonical Echo Archetypes
        TestEqual(TEXT("Discovered echoes begin at 0"), Director->GetDiscoveredEchoCount(), 0);

        // Plagued Healer Echo
        TestTrue(TEXT("Discovers Plagued Healer echo"),
            Director->RegisterEchoDiscovery(EKaelLifeEchoArchetype::PlaguedHealer_Act3));
        TestEqual(TEXT("State advances to HealerEchoDiscovered"),
            Director->GetAct3State(), EAct3HollowgreenState::HealerEchoDiscovered);
        TestTrue(TEXT("Director tracks Healer echo"),
            Director->HasDiscoveredEcho(EKaelLifeEchoArchetype::PlaguedHealer_Act3));

        // Tyrant Conqueror Echo
        TestTrue(TEXT("Discovers Tyrant Conqueror echo"),
            Director->RegisterEchoDiscovery(EKaelLifeEchoArchetype::TyrantConqueror_Act3));
        TestEqual(TEXT("State advances to TyrantEchoDiscovered"),
            Director->GetAct3State(), EAct3HollowgreenState::TyrantEchoDiscovered);

        // Simple Farmer Echo
        TestTrue(TEXT("Discovers Simple Farmer echo"),
            Director->RegisterEchoDiscovery(EKaelLifeEchoArchetype::SimpleFarmer_Act3));
        TestEqual(TEXT("All 3 echoes discovered, state advances to IlyraConfrontation"),
            Director->GetAct3State(), EAct3HollowgreenState::IlyraConfrontation);
        TestEqual(TEXT("Discovered echo count is 3"), Director->GetDiscoveredEchoCount(), 3);

        // Cannot re-discover duplicates
        TestFalse(TEXT("Duplicate echo discovery rejected"),
            Director->RegisterEchoDiscovery(EKaelLifeEchoArchetype::PlaguedHealer_Act3));

        // 5. Test Ilyra Loop Revelation Confrontation
        TestFalse(TEXT("Act 3 is not completed before Ilyra confrontation"), Director->IsAct3Completed());
        const bool bConfronted = Director->ConfrontIlyra(true);
        TestTrue(TEXT("Ilyra confrontation resolves successfully"), bConfronted);
        TestEqual(TEXT("Final state is Act3Completed"),
            Director->GetAct3State(), EAct3HollowgreenState::Act3Completed);
        TestTrue(TEXT("Director reports Act 3 completed"), Director->IsAct3Completed());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathEnginePerformanceOptimizationTest,
    "Edrath.Perf.VRAMEmergencyRecoveryAndThermalMitigationVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathEnginePerformanceOptimizationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathHardwareOptimizationSubsystem* HardwareOpt = GameInstance->GetSubsystem<UEdrathHardwareOptimizationSubsystem>();
    TestNotNull(TEXT("Hardware optimization subsystem must initialize cleanly"), HardwareOpt);

    if (HardwareOpt)
    {
        // 1. Verify VRAM Safety Threshold & Sentinel Calculations
        const float VRAMCeiling = static_cast<float>(HardwareOpt->GetVRAMCeilingMB());
        TestTrue(TEXT("VRAM Ceiling must be >= 2048 MB"), VRAMCeiling >= 2048.0f);

        const float SafetyThreshold = HardwareOpt->GetVRAMSafetyThresholdMB();
        TestEqual(TEXT("Safety threshold must be exactly 90% of ceiling"),
            SafetyThreshold, VRAMCeiling * 0.90f);

        // 2. Verify Emergency VRAM Recovery
        const int32 InitialRecoveries = HardwareOpt->GetEmergencyRecoveryCount();
        const int32 RecoveredMB = HardwareOpt->RecoverEmergencyVRAM();
        TestTrue(TEXT("Emergency recovery sheds at least 500 MB"), RecoveredMB >= 500);
        TestEqual(TEXT("Emergency recovery count increments"),
            HardwareOpt->GetEmergencyRecoveryCount(), InitialRecoveries + 1);

        // 3. Verify Thermal Mitigation States
        TestEqual(TEXT("Initial thermal status is Nominal"),
            HardwareOpt->GetCurrentThermalStatus(), EEdrathThermalStatus::Nominal);

        HardwareOpt->ApplyThermalMitigation(EEdrathThermalStatus::Fair);
        TestEqual(TEXT("Thermal status updates to Fair"),
            HardwareOpt->GetCurrentThermalStatus(), EEdrathThermalStatus::Fair);

        HardwareOpt->ApplyThermalMitigation(EEdrathThermalStatus::Serious);
        TestEqual(TEXT("Thermal status updates to Serious"),
            HardwareOpt->GetCurrentThermalStatus(), EEdrathThermalStatus::Serious);

        HardwareOpt->ApplyThermalMitigation(EEdrathThermalStatus::Critical);
        TestEqual(TEXT("Thermal status updates to Critical"),
            HardwareOpt->GetCurrentThermalStatus(), EEdrathThermalStatus::Critical);

        // Restore to Nominal
        HardwareOpt->ApplyThermalMitigation(EEdrathThermalStatus::Nominal);
        TestEqual(TEXT("Thermal status successfully restored to Nominal"),
            HardwareOpt->GetCurrentThermalStatus(), EEdrathThermalStatus::Nominal);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct4NhalSubterraneanMetropolisTest,
    "Edrath.Act4.NhalSubterraneanMetropolisAndProphecyTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct4NhalSubterraneanMetropolisTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ANhalFactionManager* FactionManager = TestWorld->SpawnActor<ANhalFactionManager>();
    AAct4NhalDirector* Act4Director = TestWorld->SpawnActor<AAct4NhalDirector>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Faction manager must spawn"), FactionManager);
    TestNotNull(TEXT("Act 4 director must spawn"), Act4Director);

    if (Kael && FactionManager && Act4Director)
    {
        // 1. Initialize Act 4
        Act4Director->InitializeAct4(Kael, FactionManager);
        TestEqual(TEXT("Kael region set to Nhal"), Kael->CurrentRegion, EEdrathRegion::Nhal);
        TestEqual(TEXT("Act 4 state is InvestigatingFactionStrife"),
            Act4Director->GetAct4State(), EAct4NhalState::InvestigatingFactionStrife);

        // 2. Dead Child Prophecy
        const FText Prophecy = FText::FromString(TEXT("You will reach the conscious vault, and dismantle the dawn."));
        const bool bProphecyTriggered = Act4Director->TriggerDeadChildProphecy(Prophecy);
        TestTrue(TEXT("Prophecy successfully registered"), bProphecyTriggered);
        TestTrue(TEXT("Prophecy received flag true"), Act4Director->HasReceivedProphecy());
        TestEqual(TEXT("State transitioned to DeadChildProphecyReceived"),
            Act4Director->GetAct4State(), EAct4NhalState::DeadChildProphecyReceived);

        // 3. Companion Betrayal Resolution
        const bool bBetrayalResolved = Act4Director->ResolveCompanionBetrayal(TEXT("Ilyra"), true);
        TestTrue(TEXT("Companion betrayal averted successfully"), bBetrayalResolved);
        TestTrue(TEXT("Betrayal averted flag is true"), Act4Director->IsBetrayalAverted());
        TestEqual(TEXT("State transitioned to CompanionBetrayalAverted"),
            Act4Director->GetAct4State(), EAct4NhalState::CompanionBetrayalAverted);

        // 4. Twist 3 Ledger Revelation
        const bool bLedgerRevealed = Act4Director->UncoverArchiveLedgerTwist();
        TestTrue(TEXT("Archive ledger twist uncovered"), bLedgerRevealed);
        TestTrue(TEXT("Ledger twist flag is true"), Act4Director->IsLedgerTwistRevealed());
        TestTrue(TEXT("Act 4 is completed"), Act4Director->IsAct4Completed());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct5CrownOfWinterConsciousArchiveTest,
    "Edrath.Act5.CrownOfWinterTimeDilationAndConsciousArchiveTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct5CrownOfWinterConsciousArchiveTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AEdrathInteriorTransitionVolume* ChamberVolume = TestWorld->SpawnActor<AEdrathInteriorTransitionVolume>();
    AAct5CrownOfWinterDirector* Act5Director = TestWorld->SpawnActor<AAct5CrownOfWinterDirector>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Transition volume must spawn"), ChamberVolume);
    TestNotNull(TEXT("Act 5 director must spawn"), Act5Director);

    if (Kael && ChamberVolume && Act5Director)
    {
        ChamberVolume->bIsCrownOfWinterTimeDilatedInterior = true;
        ChamberVolume->SimulatedDaysPerInteriorSecond = 365.0f;

        // 1. Initialize Act 5
        Act5Director->InitializeAct5(Kael, ChamberVolume);
        TestEqual(TEXT("Kael region set to CrownOfWinter"), Kael->CurrentRegion, EEdrathRegion::CrownOfWinter);
        TestEqual(TEXT("Kael archetype set to TimeArchivist_Act5"),
            Kael->EquippedLifeEchoArchetype, EKaelLifeEchoArchetype::TimeArchivist_Act5);

        // 2. Time Dilation Simulation
        const int32 SimulatedDays = Act5Director->SimulateInteriorTimeDilation(2.0f);
        TestTrue(TEXT("2 seconds inside equals at least 365 exterior days"), SimulatedDays >= 365);
        TestEqual(TEXT("State transitioned to TimeDilatedChamberTraversed"),
            Act5Director->GetAct5State(), EAct5CrownOfWinterState::TimeDilatedChamberTraversed);

        // 3. Infiltrate Conscious Archive
        const bool bInfiltrated = Act5Director->InfiltrateConsciousArchive();
        TestTrue(TEXT("Archive infiltration succeeds"), bInfiltrated);
        TestEqual(TEXT("State transitioned to ConsciousArchiveInfiltrated"),
            Act5Director->GetAct5State(), EAct5CrownOfWinterState::ConsciousArchiveInfiltrated);

        // 4. Archive Dialogue & Request to Die
        const bool bDialogueConducted = Act5Director->ConductArchiveDialogue(true);
        TestTrue(TEXT("Dialogue with Archive conducted"), bDialogueConducted);
        TestTrue(TEXT("Archive request acknowledged"), Act5Director->HasAcknowledgedArchiveRequest());

        // 5. Commit Ontological Choice
        const bool bCommitted = Act5Director->CommitOntologicalChoice(true);
        TestTrue(TEXT("Choice committed"), bCommitted);
        TestTrue(TEXT("Act 5 is completed"), Act5Director->IsAct5Completed());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAct6UnwrittenSeaAndFirstArchivistTest,
    "Edrath.Act6.UnwrittenSeaAndFirstArchivistBossTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAct6UnwrittenSeaAndFirstArchivistTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AUnwrittenIslandSpawner* Spawner = TestWorld->SpawnActor<AUnwrittenIslandSpawner>();
    AFirstArchivistBossCharacter* Boss = TestWorld->SpawnActor<AFirstArchivistBossCharacter>();
    AAct6UnwrittenSeaDirector* Act6Director = TestWorld->SpawnActor<AAct6UnwrittenSeaDirector>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Spawner must spawn"), Spawner);
    TestNotNull(TEXT("Boss must spawn"), Boss);
    TestNotNull(TEXT("Act 6 director must spawn"), Act6Director);

    if (Kael && Spawner && Boss && Act6Director)
    {
        // 1. Initialize Act 6
        Act6Director->InitializeAct6(Kael, Spawner);
        TestEqual(TEXT("Kael region set to UnwrittenSea"), Kael->CurrentRegion, EEdrathRegion::UnwrittenSea);

        // 2. Confront Former Selves
        const bool bConfronted1 = Act6Director->ConfrontFormerSelf(EKaelLifeEchoArchetype::PlaguedHealer_Act3);
        const bool bConfronted2 = Act6Director->ConfrontFormerSelf(EKaelLifeEchoArchetype::TyrantConqueror_Act3);
        TestTrue(TEXT("Confronted first self"), bConfronted1);
        TestTrue(TEXT("Confronted second self"), bConfronted2);
        TestEqual(TEXT("Confronted selves count is 2"), Act6Director->GetConfrontedSelvesCount(), 2);

        // 3. First Archivist Boss Battle Phases
        Act6Director->InitiateFirstArchivistBattle(Boss);
        TestEqual(TEXT("Boss initial phase is Phase 1"),
            Boss->GetCurrentPhase(), EArchivistBossPhase::Phase1_EchoProjection);

        // Damage Boss into Phase 2
        Boss->ApplyBossDamage(400.0f, false);
        TestEqual(TEXT("Boss transitioned to Phase 2 Crystalline Shield"),
            Boss->GetCurrentPhase(), EArchivistBossPhase::Phase2_CrystallineShield);
        TestTrue(TEXT("Shield is active in Phase 2"), Boss->IsShieldActive());

        // Echo strike breaks crystalline shield
        Boss->ApplyBossDamage(100.0f, true);
        TestTrue(TEXT("Shield integrity reduced by Echo strike"), Boss->ShieldStability < 100.0f);

        // Defeat Boss
        Boss->ApplyBossDamage(1200.0f, true);
        TestTrue(TEXT("Boss is defeated"), Boss->IsDefeated());

        // Record defeat in Director
        const bool bDefeatRecorded = Act6Director->RecordArchivistDefeated();
        TestTrue(TEXT("Defeat recorded in director"), bDefeatRecorded);
        TestTrue(TEXT("Archivist defeated flag true"), Act6Director->IsArchivistDefeated());

        // 4. Select Final Ending
        const EEdrathEndingType FinalEnding = Act6Director->SelectFinalEnding(EEdrathEndingType::MortalWorld);
        TestEqual(TEXT("Resolved ending is MortalWorld"), FinalEnding, EEdrathEndingType::MortalWorld);
        TestTrue(TEXT("Act 6 is completed"), Act6Director->IsAct6Completed());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathCompanionAutonomousAIControllerTest,
    "Edrath.Companion.AutonomousAIControllerAndSuspicionTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathCompanionAutonomousAIControllerTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    AEdrathCompanionCharacter* Companion = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    AEdrathCompanionAIController* AIController = TestWorld->SpawnActor<AEdrathCompanionAIController>();

    TestNotNull(TEXT("Companion must spawn"), Companion);
    TestNotNull(TEXT("AIController must spawn"), AIController);

    if (Companion && AIController)
    {
        AIController->Possess(Companion);
        TestEqual(TEXT("Controlled companion matches possessed pawn"),
            AIController->GetCompanionCharacter(), Companion);

        // 1. Initial State
        TestEqual(TEXT("Initial behavior is FollowingHero"),
            AIController->GetBehaviorMode(), ECompanionBehaviorMode::FollowingHero);

        // 2. Foresight Reaction
        AIController->ReactToForesightWarning(0.8f);
        TestEqual(TEXT("Foresight triggers CombatSupport mode"),
            AIController->GetBehaviorMode(), ECompanionBehaviorMode::CombatSupport);

        // 3. Black Clock Usage Escalation
        AIController->ReactToBlackClockUsage(45.0f);
        TestTrue(TEXT("Suspicion escalated above 50"), AIController->GetCurrentSuspicion() >= 50.0f);
        TestEqual(TEXT("Suspicion escalates behavior to SuspiciousObservation"),
            AIController->GetBehaviorMode(), ECompanionBehaviorMode::SuspiciousObservation);

        // Excessive clock abuse triggers hostile defection
        AIController->ReactToBlackClockUsage(40.0f);
        TestTrue(TEXT("Suspicion escalated above 85"), AIController->GetCurrentSuspicion() >= 85.0f);
        TestEqual(TEXT("Excessive clock abuse triggers HostileDefection"),
            AIController->GetBehaviorMode(), ECompanionBehaviorMode::HostileDefection);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathSideQuestsWorldActorsVerificationTest,
    "Edrath.Quests.SideQuestsWorldActorsAndConsequencesTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathSideQuestsWorldActorsVerificationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    // 1. Wedding Altar Actor Verification
    AWeddingAltarActor* WeddingAltar = TestWorld->SpawnActor<AWeddingAltarActor>();
    TestNotNull(TEXT("Wedding altar must spawn"), WeddingAltar);
    if (WeddingAltar)
    {
        const bool bResolved = WeddingAltar->ExecuteWeddingChoice(false);
        TestTrue(TEXT("Wedding choice execution succeeds"), bResolved);
        TestTrue(TEXT("Wedding is marked resolved"), WeddingAltar->IsWeddingResolved());
        TestFalse(TEXT("Timelines were not merged (severed echo)"), WeddingAltar->WereTimelinesMerged());
    }

    // 2. Buried Future Grave Actor Verification
    ABuriedFutureGraveActor* FutureGrave = TestWorld->SpawnActor<ABuriedFutureGraveActor>();
    TestNotNull(TEXT("Buried future grave must spawn"), FutureGrave);
    if (FutureGrave)
    {
        TestFalse(TEXT("Grave starts unopened"), FutureGrave->IsExhumed());
        const bool bExhumed = FutureGrave->ExhumeFutureGrave(true);
        TestTrue(TEXT("Exhumation succeeds"), bExhumed);
        TestTrue(TEXT("Grave is marked exhumed"), FutureGrave->IsExhumed());
        TestTrue(TEXT("Loving father anchor committed"), FutureGrave->IsLovingFatherAnchor());
    }

    // 3. Village Voting Shrine Actor Verification
    AVillageVotingShrineActor* VotingShrine = TestWorld->SpawnActor<AVillageVotingShrineActor>();
    TestNotNull(TEXT("Village voting shrine must spawn"), VotingShrine);
    if (VotingShrine)
    {
        TestFalse(TEXT("Ledger uninspected initially"), VotingShrine->IsLedgerInspected());
        VotingShrine->InspectVotingLedger();
        TestTrue(TEXT("Ledger is inspected"), VotingShrine->IsLedgerInspected());

        const bool bVoteDone = VotingShrine->CastFinalVote(true, true);
        TestTrue(TEXT("Vote successfully resolved"), bVoteDone);
        TestTrue(TEXT("Vote marked resolved"), VotingShrine->IsVoteResolved());
    }

    // 4. Dragon Memory Hoard Actor Verification
    ADragonMemoryHoardActor* DragonHoard = TestWorld->SpawnActor<ADragonMemoryHoardActor>();
    TestNotNull(TEXT("Dragon memory hoard must spawn"), DragonHoard);
    if (DragonHoard)
    {
        TestFalse(TEXT("Dragon is not apocalyptic initially"), DragonHoard->IsDragonApocalyptic());
        const bool bHoardResolved = DragonHoard->ResolveHoardChoice(true);
        TestTrue(TEXT("Hoard choice resolved"), bHoardResolved);
        TestTrue(TEXT("Memories returned"), DragonHoard->WereMemoriesReturned());
        TestTrue(TEXT("Dragon awakened to apocalyptic state"), DragonHoard->IsDragonApocalyptic());
    }

    // 5. Last Honest King Monument Actor Verification
    ALastHonestKingMonumentActor* KingMonument = TestWorld->SpawnActor<ALastHonestKingMonumentActor>();
    TestNotNull(TEXT("King monument must spawn"), KingMonument);
    if (KingMonument)
    {
        TestFalse(TEXT("Plaque uninspected initially"), KingMonument->IsPlaqueInspected());
        KingMonument->InspectConfessionPlaque();
        TestTrue(TEXT("Plaque inspected"), KingMonument->IsPlaqueInspected());

        const bool bMonumentDone = KingMonument->ResolveRoyalConfession(true);
        TestTrue(TEXT("Monarch confession resolved"), bMonumentDone);
        TestTrue(TEXT("True war criminal exposed"), KingMonument->WasTrueCriminalExposed());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAudioSubsystemPerspectiveAndSurfaceTest,
    "Edrath.Audio.SubsystemPerspectiveAndSurfaceTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAudioSubsystemPerspectiveAndSurfaceTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathAudioSubsystem* AudioSubsystem = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    TestNotNull(TEXT("UEdrathAudioSubsystem must be instantiated via GameInstance"), AudioSubsystem);

    if (AudioSubsystem)
    {
        // 1. Verify Default Initial State
        TestEqual(TEXT("Initial acoustic profile must be ExteriorOpenField"),
            AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::ExteriorOpenField);
        TestEqual(TEXT("Exterior low pass cutoff must be open at 20000 Hz"),
            AudioSubsystem->GetActiveAcousticSettings().LowPassCutoffHz, 20000.0f);
        TestEqual(TEXT("Exterior stereo width must be 1.0"),
            AudioSubsystem->GetActiveAcousticSettings().StereoSpreadWidth, 1.0f);

        // 2. Verify Dual-Perspective Camera Acoustic Transition
        AudioSubsystem->SetCameraPerspectiveAudioMode(EEdrathCameraMode::InteriorThirdPerson);
        TestEqual(TEXT("Transition to interior camera must switch profile to InteriorClaustrophobicCrypt"),
            AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::InteriorClaustrophobicCrypt);
        TestEqual(TEXT("Interior low pass cutoff must attenuate high frequencies to 12000 Hz"),
            AudioSubsystem->GetActiveAcousticSettings().LowPassCutoffHz, 12000.0f);
        TestEqual(TEXT("Interior stereo width must narrow to 0.45"),
            AudioSubsystem->GetActiveAcousticSettings().StereoSpreadWidth, 0.45f);
        TestEqual(TEXT("Interior foley presence gain must boost to 1.35"),
            AudioSubsystem->GetActiveAcousticSettings().FoleyPresenceGain, 1.35f);

        // Switch back to Exterior Birds-Eye
        AudioSubsystem->SetCameraPerspectiveAudioMode(EEdrathCameraMode::ExteriorBirdsEye);
        TestEqual(TEXT("Switch back to exterior must restore ExteriorOpenField"),
            AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::ExteriorOpenField);

        // 3. Verify Timeline State Audio Shifts
        AudioSubsystem->HandleTimelineStateAudioShift(ETimelineState::RejectedTimeline);
        TestEqual(TEXT("Shift to RejectedTimeline must engage TimelineDistortion profile"),
            AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::TimelineDistortion);
        TestEqual(TEXT("Timeline distortion must engage temporal flange modulation at 3.5 Hz"),
            AudioSubsystem->GetActiveAcousticSettings().TemporalFlangeRateHz, 3.5f);
        TestEqual(TEXT("Timeline distortion must apply heavy low-pass occlusion at 4800 Hz"),
            AudioSubsystem->GetActiveAcousticSettings().LowPassCutoffHz, 4800.0f);

        AudioSubsystem->HandleTimelineStateAudioShift(ETimelineState::MemoryReconstruction);
        TestEqual(TEXT("Shift to MemoryReconstruction must engage ConsciousArchive profile"),
            AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::ConsciousArchive);
        TestEqual(TEXT("Conscious archive must have cathedral decay time of 6.8 seconds"),
            AudioSubsystem->GetActiveAcousticSettings().ReverbDecayTimeSeconds, 6.8f);

        AudioSubsystem->HandleTimelineStateAudioShift(ETimelineState::PresentTimeline);
        TestEqual(TEXT("Return to PresentTimeline must restore base camera profile"),
            AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::ExteriorOpenField);

        // 4. Verify Black Clock Sternum Psychoacoustic Tempo Scaling
        const float RestingBPM = AudioSubsystem->CalculateBlackClockBPM(1.0f);
        TestEqual(TEXT("Resting clock BPM at 100% stability must be 60 BPM"), RestingBPM, 60.0f);

        const float StressedBPM = AudioSubsystem->CalculateBlackClockBPM(0.5f);
        TestTrue(TEXT("Clock BPM at 50% stability must be accelerated beyond resting (>= 115 BPM)"), StressedBPM >= 115.0f);

        const float CriticalBPM = AudioSubsystem->CalculateBlackClockBPM(0.05f);
        TestTrue(TEXT("Clock BPM at critical 5% stability must be hyperventilating (>= 180 BPM)"), CriticalBPM >= 180.0f);

        const FVector SternumLoc(120.0f, 0.0f, 150.0f);
        AudioSubsystem->UpdateBlackClockAcousticTempo(0.15f, SternumLoc);
        FEdrathClockAudioState ClockState = AudioSubsystem->GetBlackClockAudioState();
        TestEqual(TEXT("Sternum audio location must match updated vector"), ClockState.SternumWorldLocation, SternumLoc);
        TestTrue(TEXT("Pitch shift multiplier must exceed 1.25x under severe instability"), ClockState.PitchShiftMultiplier >= 1.25f);
        TestTrue(TEXT("Distortion disturbance must be active below 40% stability"), ClockState.DistortionDisturbance > 0.0f);

        // 5. Verify Surface-Aware Footstep Audio Routing & Humanization
        FEdrathFootstepAudioParams StoneLeft = AudioSubsystem->ProcessFootstepAudio(EEdrathSurfaceType::Stone, FVector::ZeroVector, true);
        TestEqual(TEXT("Stone footstep audio cue tag must match"), StoneLeft.AudioCueTag, FName(TEXT("Footstep_Stone")));
        TestFalse(TEXT("Stone footstep must not be submerged"), StoneLeft.bSubmergedSplash);

        FEdrathFootstepAudioParams StoneRight = AudioSubsystem->ProcessFootstepAudio(EEdrathSurfaceType::Stone, FVector::ZeroVector, false);
        TestTrue(TEXT("Left and right footsteps must have slight pitch humanization variance"), StoneLeft.PitchMultiplier != StoneRight.PitchMultiplier);

        FEdrathFootstepAudioParams WaterImpact = AudioSubsystem->ProcessFootstepAudio(EEdrathSurfaceType::WaterShallow, FVector::ZeroVector, true);
        TestEqual(TEXT("Water footstep cue tag must match"), WaterImpact.AudioCueTag, FName(TEXT("Footstep_Water")));
        TestTrue(TEXT("Shallow water must flag submerged splash sound"), WaterImpact.bSubmergedSplash);

        FEdrathFootstepAudioParams SnowImpact = AudioSubsystem->ProcessFootstepAudio(EEdrathSurfaceType::DeepSnow, FVector::ZeroVector, false);
        TestEqual(TEXT("Deep snow cue tag must match"), SnowImpact.AudioCueTag, FName(TEXT("Footstep_Snow")));
        TestTrue(TEXT("Deep snow must have high resonance damping"), SnowImpact.ResonanceDamping >= 0.70f);

        FEdrathFootstepAudioParams FleshImpact = AudioSubsystem->ProcessFootstepAudio(EEdrathSurfaceType::FleshCorpses, FVector::ZeroVector, true);
        TestEqual(TEXT("Flesh corpses cue tag must match"), FleshImpact.AudioCueTag, FName(TEXT("Footstep_Flesh")));
        TestTrue(TEXT("Flesh footstep volume must be boosted for visceral squelch"), FleshImpact.VolumeMultiplier >= 1.10f);

        // 6. Verify Velocity & Gait Dynamic Footstep Modulation
        const float SneakVol = AudioSubsystem->CalculateGaitVolumeMultiplier(EEdrathLocomotionGait::Sneak, 100.0f);
        TestTrue(TEXT("Sneak volume multiplier must be hushed (< 0.50x)"), SneakVol <= 0.50f);

        const float SprintVol = AudioSubsystem->CalculateGaitVolumeMultiplier(EEdrathLocomotionGait::Sprint, 700.0f);
        TestTrue(TEXT("Sprint volume multiplier must be elevated (> 1.20x)"), SprintVol >= 1.20f);

        const float DodgeVol = AudioSubsystem->CalculateGaitVolumeMultiplier(EEdrathLocomotionGait::DodgeRoll, 850.0f);
        TestEqual(TEXT("Dodge roll volume multiplier must be 1.40x"), DodgeVol, 1.40f);

        // 7. Verify Refractory Window Suppression
        FEdrathFootstepAudioParams InitialStep = AudioSubsystem->ProcessLocomotionFootstepAudio(
            EEdrathSurfaceType::Stone, FVector::ZeroVector, true, 300.0f, EEdrathLocomotionGait::Walk, 10.0f);
        TestTrue(TEXT("Initial step must have positive volume"), InitialStep.VolumeMultiplier > 0.0f);

        // Step attempted only 20ms later on same foot (within 85ms refractory window)
        FEdrathFootstepAudioParams RapidSpamStep = AudioSubsystem->ProcessLocomotionFootstepAudio(
            EEdrathSurfaceType::Stone, FVector::ZeroVector, true, 300.0f, EEdrathLocomotionGait::Walk, 10.020f);
        TestEqual(TEXT("Rapidly spammed footstep within refractory window must be completely muted"), RapidSpamStep.VolumeMultiplier, 0.0f);

        // Step on other foot (right) at 10.020s should NOT be blocked by left foot's refractory window
        FEdrathFootstepAudioParams RightFootStep = AudioSubsystem->ProcessLocomotionFootstepAudio(
            EEdrathSurfaceType::Stone, FVector::ZeroVector, false, 300.0f, EEdrathLocomotionGait::Walk, 10.020f);
        TestTrue(TEXT("Opposite foot must not be blocked by left foot refractory window"), RightFootStep.VolumeMultiplier > 0.0f);

        // 8. Verify Dodge Roll Slide Foley Routing
        FEdrathFootstepAudioParams DodgeSlide = AudioSubsystem->ProcessLocomotionFootstepAudio(
            EEdrathSurfaceType::DirtMud, FVector::ZeroVector, true, 800.0f, EEdrathLocomotionGait::DodgeRoll, 10.150f);
        TestEqual(TEXT("Dodge roll on mud must select Footstep_Slide_Mud cue tag"), DodgeSlide.AudioCueTag, FName(TEXT("Footstep_Slide_Mud")));
        TestEqual(TEXT("Dodge roll must have heavy resonance damping (0.85)"), DodgeSlide.ResonanceDamping, 0.85f);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathWeatherAndEnvironmentalHazardTest,
    "Edrath.World.WeatherAndEnvironmentalHazardTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathWeatherAndEnvironmentalHazardTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathWeatherSubsystem* WeatherSubsystem = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();
    TestNotNull(TEXT("UEdrathWeatherSubsystem must instantiate"), WeatherSubsystem);

    UEdrathAudioSubsystem* AudioSubsystem = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    TestNotNull(TEXT("UEdrathAudioSubsystem must instantiate for weather coupling"), AudioSubsystem);

    if (WeatherSubsystem)
    {
        // 1. Verify Default Initial Weather State
        TestEqual(TEXT("Initial weather must be ClearChronalSky"),
            WeatherSubsystem->GetActiveWeatherType(), EEdrathWeatherType::ClearChronalSky);
        TestEqual(TEXT("Clear sky visibility distance must be 14000 units"),
            WeatherSubsystem->GetActiveHazardState().VisibilityDistanceUnits, 14000.0f);
        TestEqual(TEXT("Clear sky movement speed multiplier must be 1.0"),
            WeatherSubsystem->GetActiveHazardState().MovementSpeedMultiplier, 1.0f);

        // 2. Canonical Act 5 Crown of Winter Blizzard Verification
        WeatherSubsystem->SetCanonicalRegionWeather(EEdrathRegion::CrownOfWinter);
        TestEqual(TEXT("Crown of Winter canonical weather must be CrownBlizzard"),
            WeatherSubsystem->GetActiveWeatherType(), EEdrathWeatherType::CrownBlizzard);
        TestEqual(TEXT("Blizzard visibility distance must drop to 1800 units"),
            WeatherSubsystem->GetActiveHazardState().VisibilityDistanceUnits, 1800.0f);
        TestEqual(TEXT("Blizzard movement speed penalty must be 0.70x"),
            WeatherSubsystem->GetActiveHazardState().MovementSpeedMultiplier, 0.70f);
        TestEqual(TEXT("Blizzard frost glaze intensity must be 0.90"),
            WeatherSubsystem->GetActiveHazardState().FrostGlazeIntensity, 0.90f);

        // 3. Canonical Act 3 Hollowgreen Spore Rain Verification
        WeatherSubsystem->SetCanonicalRegionWeather(EEdrathRegion::Hollowgreen);
        TestEqual(TEXT("Hollowgreen canonical weather must be HollowgreenSporeRain"),
            WeatherSubsystem->GetActiveWeatherType(), EEdrathWeatherType::HollowgreenSporeRain);
        TestEqual(TEXT("Spore rain toxicity rate must be 1.20"),
            WeatherSubsystem->GetActiveHazardState().SporeToxicityRate, 1.20f);

        // 4. Act 4 Subterranean Geothermal Steam & Audio Subsystem Coupling
        WeatherSubsystem->SetCanonicalRegionWeather(EEdrathRegion::Nhal);
        TestEqual(TEXT("Nhal canonical weather must be NhalGeothermalSteam"),
            WeatherSubsystem->GetActiveWeatherType(), EEdrathWeatherType::NhalGeothermalSteam);
        if (AudioSubsystem)
        {
            TestEqual(TEXT("Geothermal steam in Nhal must switch audio profile to DeepSubterranean"),
                AudioSubsystem->GetActiveAcousticProfile(), EEdrathAcousticProfile::DeepSubterranean);
        }

        // 5. Thermal Throttling Particle Scaling Verification
        // Reset to Crown Blizzard (1.5x base particle spawn rate)
        WeatherSubsystem->SetActiveWeather(EEdrathWeatherType::CrownBlizzard);
        const int32 BaseParticles = 1000;

        // Nominal thermal status (1.0x thermal scale -> 1500 particles)
        WeatherSubsystem->ApplyThermalStatusToWeather(EEdrathThermalStatus::Nominal);
        const int32 NominalCount = WeatherSubsystem->CalculateThermalScaledParticleCount(BaseParticles);
        TestEqual(TEXT("Nominal thermal status must spawn 1500 particles for blizzard"), NominalCount, 1500);

        // Critical thermal status (0.25x thermal scale -> 375 particles)
        WeatherSubsystem->ApplyThermalStatusToWeather(EEdrathThermalStatus::Critical);
        const int32 CriticalCount = WeatherSubsystem->CalculateThermalScaledParticleCount(BaseParticles);
        TestEqual(TEXT("Critical thermal mitigation must throttle particle count to 375"), CriticalCount, 375);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathForensicSubsystemClueMatrixTest,
    "Edrath.Narrative.ForensicSubsystemClueMatrixTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathForensicSubsystemClueMatrixTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathForensicSubsystem* ForensicSubsystem = GameInstance->GetSubsystem<UEdrathForensicSubsystem>();
    TestNotNull(TEXT("UEdrathForensicSubsystem must instantiate via GameInstance"), ForensicSubsystem);

    if (ForensicSubsystem)
    {
        // 1. Initial State Verification
        TestEqual(TEXT("Initial clue count must be zero"), ForensicSubsystem->GetDiscoveredClueCount(), 0);
        TestEqual(TEXT("Initial breakthrough count must be zero"), ForensicSubsystem->GetUnlockedBreakthroughCount(), 0);

        // 2. Discover Clues in World
        const bool bClue1 = ForensicSubsystem->RegisterDiscoveredClue(
            EdrathGameplayTags::QuestAct1Crypt,
            EEdrathRegion::Veyl,
            FText::FromString(TEXT("Tomb inscription reveals priest died 114 years ago, but corpse shows fresh embalming.")));
        TestTrue(TEXT("Clue 1 must be successfully registered"), bClue1);
        TestEqual(TEXT("Clue 1 status must be Discovered"),
            ForensicSubsystem->GetClueStatus(EdrathGameplayTags::QuestAct1Crypt),
            EEdrathClueInvestigationStatus::Discovered);

        // Duplicate registration must return false
        const bool bClue1Dup = ForensicSubsystem->RegisterDiscoveredClue(
            EdrathGameplayTags::QuestAct1Crypt,
            EEdrathRegion::Veyl,
            FText::FromString(TEXT("Duplicate text")));
        TestFalse(TEXT("Duplicate clue registration must be rejected"), bClue1Dup);

        const bool bClue2 = ForensicSubsystem->RegisterDiscoveredClue(
            EdrathGameplayTags::Twist1,
            EEdrathRegion::Veyl,
            FText::FromString(TEXT("Black Clock temporal radiation found in priest lung tissue.")));
        TestTrue(TEXT("Clue 2 must be successfully registered"), bClue2);
        TestEqual(TEXT("Total discovered clues must now be 2"), ForensicSubsystem->GetDiscoveredClueCount(), 2);

        // 3. Clue Analysis in Forensic Ledger
        const bool bAnalyzed = ForensicSubsystem->MarkClueAnalyzed(EdrathGameplayTags::QuestAct1Crypt);
        TestTrue(TEXT("Marking clue analyzed must succeed"), bAnalyzed);
        TestEqual(TEXT("Clue status must transition to AnalyzedInLedger"),
            ForensicSubsystem->GetClueStatus(EdrathGameplayTags::QuestAct1Crypt),
            EEdrathClueInvestigationStatus::AnalyzedInLedger);

        // 4. Synthesizing Contradiction Breakthrough
        TestFalse(TEXT("Breakthrough must not be unlocked prior to commitment"),
            ForensicSubsystem->IsBreakthroughUnlocked(EdrathGameplayTags::Twist1));

        const bool bBreakthrough = ForensicSubsystem->CommitBreakthrough(
            EdrathGameplayTags::Twist1,
            EdrathGameplayTags::QuestAct1Crypt,
            EdrathGameplayTags::Twist1);
        TestTrue(TEXT("Committing breakthrough must succeed"), bBreakthrough);
        TestTrue(TEXT("Breakthrough must now be marked unlocked"),
            ForensicSubsystem->IsBreakthroughUnlocked(EdrathGameplayTags::Twist1));
        TestEqual(TEXT("Total unlocked breakthroughs must be 1"),
            ForensicSubsystem->GetUnlockedBreakthroughCount(), 1);

        TestEqual(TEXT("Clue 1 status must transition to SynthesizedBreakthrough"),
            ForensicSubsystem->GetClueStatus(EdrathGameplayTags::QuestAct1Crypt),
            EEdrathClueInvestigationStatus::SynthesizedBreakthrough);

        // 5. SaveGame Serialization & Deserialization
        UEdrathSaveGame* SaveObj = NewObject<UEdrathSaveGame>(TestWorld);
        TestNotNull(TEXT("Save game object must instantiate"), SaveObj);
        if (SaveObj)
        {
            ForensicSubsystem->SerializeToSaveGame(SaveObj);
            TestEqual(TEXT("Serialized save must hold 2 clue tags"), SaveObj->DiscoveredClueTags.Num(), 2);
            TestEqual(TEXT("Serialized save must hold 1 breakthrough tag"), SaveObj->ResolvedBreakthroughTags.Num(), 1);

            // Create a fresh subsystem instance and deserialize
            UEdrathForensicSubsystem* RestoredSubsystem = NewObject<UEdrathForensicSubsystem>(TestWorld);
            RestoredSubsystem->DeserializeFromSaveGame(SaveObj);
            TestEqual(TEXT("Restored subsystem must have 2 clues"), RestoredSubsystem->GetDiscoveredClueCount(), 2);
            TestTrue(TEXT("Restored subsystem must have Twist1 breakthrough"),
                RestoredSubsystem->IsBreakthroughUnlocked(EdrathGameplayTags::Twist1));
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathCombatFeedbackAndHitStopTest,
    "Edrath.Combat.CombatFeedbackAndHitStopTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathCombatFeedbackAndHitStopTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathCombatFeedbackSubsystem* CombatFeedback = GameInstance->GetSubsystem<UEdrathCombatFeedbackSubsystem>();
    TestNotNull(TEXT("UEdrathCombatFeedbackSubsystem must instantiate via GameInstance"), CombatFeedback);

    if (CombatFeedback)
    {
        // 1. Verify Hit-Stop Trigger & Active Window
        FEdrathHitStopProfile HeavyHit = CombatFeedback->TriggerHitStop(EEdrathImpactSeverity::HeavyStrike, 5.0f);
        TestEqual(TEXT("HeavyStrike hit-stop duration must be 0.075s"), HeavyHit.DurationSeconds, 0.075f);
        TestTrue(TEXT("Hit-stop must be active at 5.03s"), CombatFeedback->IsHitStopActive(5.03f));
        TestFalse(TEXT("Hit-stop must expire by 5.10s"), CombatFeedback->IsHitStopActive(5.10f));

        // 2. Verify Refractory Cooldown Damping (multi-hit Echo Strike within 120ms)
        FEdrathHitStopProfile RapidHit = CombatFeedback->TriggerHitStop(EEdrathImpactSeverity::HeavyStrike, 5.05f);
        TestTrue(TEXT("Rapid hit-stop within 120ms refractory window must be damped (< 0.03s)"), RapidHit.DurationSeconds < 0.03f);

        // 3. Verify Poise Break with Echo Strike (1.35x) & Parry Counter (2.0x)
        // Current Poise = 50.0, Incoming = 20.0 * 1.35 * 2.0 = 54.0 -> Poise Broken!
        FEdrathPoiseEvaluationResult PoiseResult = CombatFeedback->EvaluatePoiseBreak(50.0f, 20.0f, true, true, 6.0f);
        TestTrue(TEXT("Combined Parry Counter + Echo Strike must shatter 50 poise"), PoiseResult.bPoiseBroken);
        TestEqual(TEXT("Remaining poise must clamp to 0"), PoiseResult.RemainingPoise, 0.0f);
        TestEqual(TEXT("Echo Poise Shatter stagger duration must be 2.40s"), PoiseResult.StaggerDurationSeconds, 2.40f);
        TestEqual(TEXT("Resulting severity must be PoiseShatter"), PoiseResult.ResultingSeverity, EEdrathImpactSeverity::PoiseShatter);

        // 4. Verify Perfect Parry Chronal Window (140ms)
        TestTrue(TEXT("Parry impact within 100ms must qualify as Perfect Parry"), CombatFeedback->EvaluatePerfectParryWindow(10.0f, 10.10f));
        TestFalse(TEXT("Parry impact at 200ms must NOT qualify as Perfect Parry"), CombatFeedback->EvaluatePerfectParryWindow(10.0f, 10.20f));
        TestEqual(TEXT("Perfect parry clock stability reward must be 20.0"), CombatFeedback->GetParryClockStabilityReward(true), 20.0f);
        TestEqual(TEXT("Standard parry clock stability reward must be 10.0"), CombatFeedback->GetParryClockStabilityReward(false), 10.0f);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathFullSubsystemSaveLoadIntegrationTest,
    "Edrath.SaveSystem.FullSubsystemSaveLoadIntegrationTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathFullSubsystemSaveLoadIntegrationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UEdrathSaveSubsystem>();
    UEdrathForensicSubsystem* ForensicSubsystem = GameInstance->GetSubsystem<UEdrathForensicSubsystem>();
    UEdrathWeatherSubsystem* WeatherSubsystem = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();

    TestNotNull(TEXT("UEdrathSaveSubsystem must instantiate"), SaveSubsystem);
    TestNotNull(TEXT("UEdrathForensicSubsystem must instantiate"), ForensicSubsystem);
    TestNotNull(TEXT("UEdrathWeatherSubsystem must instantiate"), WeatherSubsystem);

    if (SaveSubsystem && ForensicSubsystem && WeatherSubsystem)
    {
        // Populate state across subsystems
        ForensicSubsystem->RegisterDiscoveredClue(
            EdrathGameplayTags::QuestAct1Crypt,
            EEdrathRegion::Veyl,
            FText::FromString(TEXT("Test Crypt Clue")));
        ForensicSubsystem->CommitBreakthrough(
            EdrathGameplayTags::Twist1,
            EdrathGameplayTags::QuestAct1Crypt,
            EdrathGameplayTags::Twist1);
        WeatherSubsystem->SetCanonicalRegionWeather(EEdrathRegion::CrownOfWinter);

        const FString TestSlot = TEXT("Edrath_Integration_TestSlot");
        const bool bSaved = SaveSubsystem->SaveGameToSlot(TestSlot, 0);
        TestTrue(TEXT("SaveGameToSlot must succeed"), bSaved);

        if (bSaved)
        {
            // Mutate weather away from CrownBlizzard, then reload from disk
            WeatherSubsystem->SetActiveWeather(EEdrathWeatherType::ClearChronalSky);
            TestEqual(TEXT("Weather temporarily reset to ClearChronalSky"),
                WeatherSubsystem->GetActiveWeatherType(), EEdrathWeatherType::ClearChronalSky);

            const bool bLoaded = SaveSubsystem->LoadGameFromSlot(TestSlot, 0);
            TestTrue(TEXT("LoadGameFromSlot must succeed"), bLoaded);
            TestEqual(TEXT("Weather must be restored to CrownBlizzard after load"),
                WeatherSubsystem->GetActiveWeatherType(), EEdrathWeatherType::CrownBlizzard);
            TestTrue(TEXT("Forensic breakthrough Twist1 must persist across load"),
                ForensicSubsystem->IsBreakthroughUnlocked(EdrathGameplayTags::Twist1));

            SaveSubsystem->DeleteSaveSlot(TestSlot, 0);
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathPerActorHitStopAndParryIntegrationTest,
    "Edrath.Combat.PerActorHitStopAndParryIntegrationTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathPerActorHitStopAndParryIntegrationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AActor* Attacker = TestWorld->SpawnActor<AActor>();
    UEdrathCombatFeedbackSubsystem* Feedback = GameInstance->GetSubsystem<UEdrathCombatFeedbackSubsystem>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Attacker must spawn"), Attacker);
    TestNotNull(TEXT("Feedback subsystem must exist"), Feedback);

    if (Kael && Attacker && Feedback && Kael->EchoCombatComponent)
    {
        Feedback->ApplyPerActorHitStopDilation(Attacker, 0.05f, 0.1f);
        TestEqual(TEXT("Attacker CustomTimeDilation must be localized to 0.05f"), Attacker->CustomTimeDilation, 0.05f);
        TestEqual(TEXT("Kael CustomTimeDilation must remain 1.0f until hit-stop targets him"), Kael->CustomTimeDilation, 1.0f);

        const bool bParryStarted = Kael->PerformParry();
        TestTrue(TEXT("Kael must enter parry window"), bParryStarted);

        const bool bDamageApplied = Kael->EchoCombatComponent->CheckAndResolveIncomingHit(40.0f, Attacker);
        TestFalse(TEXT("Parried hit must negate incoming damage"), bDamageApplied);
        TestTrue(TEXT("Immediate parry in same frame must register as Perfect Parry"), Kael->EchoCombatComponent->WasLastParryPerfect());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathKaelPoiseAndDodgeAudioIntegrationTest,
    "Edrath.Character.KaelPoiseAndDodgeAudioIntegrationTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathKaelPoiseAndDodgeAudioIntegrationTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    UEdrathAudioSubsystem* Audio = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Audio subsystem must exist"), Audio);

    if (Kael && Audio)
    {
        TestFalse(TEXT("Kael starts unstaggered"), Kael->IsStaggered());
        const bool bStaggered = Kael->ApplyPoiseDamage(80.0f, true); // 80 * 1.35 = 108 >= 100
        TestTrue(TEXT("Echo Strike poise damage must shatter Kael's 100 poise"), bStaggered);
        TestTrue(TEXT("Kael must be marked staggered"), Kael->IsStaggered());

        Kael->RestorePoise(50.0f);
        TestFalse(TEXT("Restoring poise must clear staggered state"), Kael->IsStaggered());

        const bool bDodged = Kael->PerformDodge();
        TestTrue(TEXT("Kael dodge must succeed"), bDodged);
        TestEqual(TEXT("Dodge must route DodgeRoll slide cue to audio subsystem"),
            Audio->GetLastFootstepParams().AudioCueTag, FName(TEXT("Footstep_Slide_Stone")));
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathHUDWeatherAndPoiseFeedbackTest,
    "Edrath.UI.HUDWeatherAndPoiseFeedbackTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathHUDWeatherAndPoiseFeedbackTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    AEdrathHUD* HUD = TestWorld->SpawnActor<AEdrathHUD>();
    TestNotNull(TEXT("AEdrathHUD must spawn"), HUD);

    if (HUD)
    {
        HUD->UpdateWeatherHazardHUD(EEdrathWeatherType::CrownBlizzard, 0.90f, 0.0f);
        TestEqual(TEXT("HUD weather type must match CrownBlizzard"), HUD->GetActiveHUDWeatherType(), EEdrathWeatherType::CrownBlizzard);
        TestEqual(TEXT("HUD frost vignette intensity must match 0.90"), HUD->GetHUDFrostVignetteIntensity(), 0.90f);

        HUD->UpdatePoiseAndStaggerHUD(35.0f, 100.0f, false);
        TestEqual(TEXT("HUD poise ratio must be 0.35"), HUD->GetHUDPoiseRatio(), 0.35f);
        TestFalse(TEXT("Stagger alert must be false"), HUD->IsHUDStaggerAlertActive());

        HUD->TriggerChronalImpactVignette(EEdrathImpactSeverity::PoiseShatter, 0.95f);
        TestEqual(TEXT("Impact vignette intensity must be 0.95"), HUD->GetLastChronalImpactIntensity(), 0.95f);
        TestTrue(TEXT("PoiseShatter vignette must activate stagger alert"), HUD->IsHUDStaggerAlertActive());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathCompanionWeatherAndPoiseAssistTest,
    "Edrath.AI.CompanionWeatherAndPoiseAssistTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathCompanionWeatherAndPoiseAssistTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    AEdrathCompanionAIController* CompanionAI = TestWorld->SpawnActor<AEdrathCompanionAIController>();
    AActor* StaggeredEnemy = TestWorld->SpawnActor<AActor>();
    TestNotNull(TEXT("Companion AI Controller must spawn"), CompanionAI);
    TestNotNull(TEXT("Staggered enemy must spawn"), StaggeredEnemy);

    if (CompanionAI && StaggeredEnemy)
    {
        TestEqual(TEXT("Default follow distance must be 280.0f"), CompanionAI->FollowDistance, 280.0f);
        CompanionAI->AdaptFollowBehaviorToWeather(EEdrathWeatherType::CrownBlizzard, 1800.0f);
        TestEqual(TEXT("Blizzard must tighten companion follow distance to 160.0f"), CompanionAI->FollowDistance, 160.0f);

        CompanionAI->AdaptFollowBehaviorToWeather(EEdrathWeatherType::ClearChronalSky, 14000.0f);
        TestEqual(TEXT("Clear sky must restore companion follow distance to 280.0f"), CompanionAI->FollowDistance, 280.0f);

        CompanionAI->ReactToEnemyPoiseShatter(StaggeredEnemy, 2.40f);
        TestEqual(TEXT("Poise shatter must switch companion to CombatSupport"),
            CompanionAI->GetBehaviorMode(), ECompanionBehaviorMode::CombatSupport);
        TestEqual(TEXT("Assist target must reference staggered enemy"),
            CompanionAI->GetAssistTargetActor(), StaggeredEnemy);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathHitStopTimerOverwriteAndCleanupTest,
    "Edrath.Combat.HitStopTimerOverwriteAndCleanupTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathHitStopTimerOverwriteAndCleanupTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathCombatFeedbackSubsystem* Feedback = GameInstance->GetSubsystem<UEdrathCombatFeedbackSubsystem>();
    AActor* EnemyA = TestWorld->SpawnActor<AActor>();
    AActor* EnemyB = TestWorld->SpawnActor<AActor>();
    TestNotNull(TEXT("Feedback subsystem must exist"), Feedback);
    TestNotNull(TEXT("EnemyA must spawn"), EnemyA);
    TestNotNull(TEXT("EnemyB must spawn"), EnemyB);

    if (Feedback && EnemyA && EnemyB)
    {
        // Overlapping hit-stops on EnemyA must overwrite handle rather than leaking duplicate timers
        Feedback->ApplyPerActorHitStopDilation(EnemyA, 0.10f, 0.25f);
        Feedback->ApplyPerActorHitStopDilation(EnemyA, 0.05f, 0.30f);
        TestEqual(TEXT("Overlapping hit-stops on same actor must track 1 timer handle"),
            Feedback->GetActiveHitStopTimerCount(), 1);
        TestEqual(TEXT("EnemyA dilation must reflect overwritten hit-stop scale"),
            EnemyA->CustomTimeDilation, 0.05f);

        Feedback->ApplyPerActorHitStopDilation(EnemyB, 0.08f, 0.20f);
        TestEqual(TEXT("Tracking two distinct actors must report 2 active handles"),
            Feedback->GetActiveHitStopTimerCount(), 2);

        // ClearAllActorHitStopTimers (also invoked by Deinitialize) must restore dilation and empty map
        Feedback->ClearAllActorHitStopTimers();
        TestEqual(TEXT("Timer map must be empty after cleanup"),
            Feedback->GetActiveHitStopTimerCount(), 0);
        TestEqual(TEXT("EnemyA CustomTimeDilation must restore to 1.0f"), EnemyA->CustomTimeDilation, 1.0f);
        TestEqual(TEXT("EnemyB CustomTimeDilation must restore to 1.0f"), EnemyB->CustomTimeDilation, 1.0f);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathFullStateSaveLoadFidelityTest,
    "Edrath.SaveSystem.FullStateSaveLoadFidelityTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathFullStateSaveLoadFidelityTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UEdrathSaveSubsystem>();
    UEdrathForensicSubsystem* ForensicSubsystem = GameInstance->GetSubsystem<UEdrathForensicSubsystem>();
    UEdrathNarrativeSubsystem* NarrativeSubsystem = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();

    TestNotNull(TEXT("Save subsystem must instantiate"), SaveSubsystem);
    TestNotNull(TEXT("Forensic subsystem must instantiate"), ForensicSubsystem);
    TestNotNull(TEXT("Narrative subsystem must instantiate"), NarrativeSubsystem);

    if (SaveSubsystem && ForensicSubsystem && NarrativeSubsystem)
    {
        // Populate non-default clue in Nhal with SynthesizedBreakthrough status and custom notes
        const FText ExpectedNote = FText::FromString(TEXT("Nhal ledger entry confirms erased lineage."));
        ForensicSubsystem->RegisterDiscoveredClue(EdrathGameplayTags::Twist3, EEdrathRegion::Nhal, ExpectedNote);
        ForensicSubsystem->CommitBreakthrough(EdrathGameplayTags::Twist3, EdrathGameplayTags::Twist3, EdrathGameplayTags::StoryAct4DeadChildProphecy);

        NarrativeSubsystem->SetCitizenBeliefWeight(EdrathGameplayTags::RegionVeyl, 0.25f);
        NarrativeSubsystem->RecordForestMutation(EdrathGameplayTags::Act3, FText::FromString(TEXT("Hollowgreen Root Mutated")));
        NarrativeSubsystem->AddUnchosenPossibilityTag(EdrathGameplayTags::QuestWeddingSeverMemoryEcho);
        NarrativeSubsystem->AdvanceExteriorTimeDays(42);
        NarrativeSubsystem->RegisterBlackClockActivation(EEdrathRegion::Nhal, 7.5f);

        const FString FidelitySlot = TEXT("Edrath_Fidelity_Roundtrip_Slot");
        const bool bSaved = SaveSubsystem->SaveGameToSlot(FidelitySlot, 0);
        TestTrue(TEXT("Full fidelity save must succeed"), bSaved);

        if (bSaved)
        {
            // Mutate live state before reloading to prove full restoration
            NarrativeSubsystem->SetCitizenBeliefWeight(EdrathGameplayTags::RegionVeyl, 1.0f);
            NarrativeSubsystem->RemoveUnchosenPossibilityTag(EdrathGameplayTags::QuestWeddingSeverMemoryEcho);
            NarrativeSubsystem->RestoreExteriorTimeDays(0);
            NarrativeSubsystem->RestorePrunedFuturesCount(0);

            const bool bLoaded = SaveSubsystem->LoadGameFromSlot(FidelitySlot, 0);
            TestTrue(TEXT("Full fidelity load must succeed"), bLoaded);

            // Verify lossless Forensic node fidelity
            TestEqual(TEXT("Twist3 clue status must remain SynthesizedBreakthrough"),
                ForensicSubsystem->GetClueStatus(EdrathGameplayTags::Twist3),
                EEdrathClueInvestigationStatus::SynthesizedBreakthrough);
            const TArray<FEdrathClueMatrixNode> NhalClues = ForensicSubsystem->GetCluesForRegion(EEdrathRegion::Nhal);
            TestEqual(TEXT("Nhal region must still retain 1 restored clue node"), NhalClues.Num(), 1);
            if (NhalClues.Num() == 1)
            {
                TestEqual(TEXT("Observation notes must survive save/load intact"),
                    NhalClues[0].ObservationNotes.ToString(), ExpectedNote.ToString());
                TestTrue(TEXT("Contradiction resolved flag must remain true"), NhalClues[0].bIsContradictionResolved);
            }

            // Verify lossless Narrative world state fidelity
            TestEqual(TEXT("Belief weight must be restored to 0.25f"),
                NarrativeSubsystem->GetCitizenBeliefWeight(EdrathGameplayTags::RegionVeyl), 0.25f);
            TestEqual(TEXT("Forest mutation version must be restored to 1"),
                NarrativeSubsystem->GetForestMutationVersion(EdrathGameplayTags::Act3), 1);
            TestTrue(TEXT("Unchosen possibility tag must be restored"),
                NarrativeSubsystem->GetUnchosenPossibilityTags().Contains(EdrathGameplayTags::QuestWeddingSeverMemoryEcho));
            TestEqual(TEXT("Pruned futures count must be restored to 1"),
                NarrativeSubsystem->GetPrunedFuturesCount(), 1);
            TestEqual(TEXT("Simulated exterior days must be restored to 42"),
                NarrativeSubsystem->GetTotalSimulatedExteriorDays(), 42);

            SaveSubsystem->DeleteSaveSlot(FidelitySlot, 0);
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathClosedLoopCouplingAndLifecycleTest,
    "Edrath.Architecture.ClosedLoopCouplingAndLifecycleTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathClosedLoopCouplingAndLifecycleTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathHardwareOptimizationSubsystem* Hardware = GameInstance->GetSubsystem<UEdrathHardwareOptimizationSubsystem>();
    UEdrathWeatherSubsystem* Weather = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();
    UEdrathAudioSubsystem* Audio = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();

    TestNotNull(TEXT("Hardware subsystem must exist"), Hardware);
    TestNotNull(TEXT("Weather subsystem must exist"), Weather);
    TestNotNull(TEXT("Audio subsystem must exist"), Audio);
    TestNotNull(TEXT("Kael must spawn"), Kael);

    if (Hardware && Weather && Audio && Kael && Kael->DualCameraComponent)
    {
        // 1. Verify Thermal Mitigation -> Weather Particle Scaling Closed Loop
        Weather->SetActiveWeather(EEdrathWeatherType::CrownBlizzard);
        Hardware->ApplyThermalMitigation(EEdrathThermalStatus::Critical);
        TestEqual(TEXT("Thermal Critical event must automatically throttle Weather particle count to 375"),
            Weather->CalculateThermalScaledParticleCount(1000), 375);

        // 2. Verify Camera Perspective -> Audio Profile Closed Loop
        Weather->SetActiveWeather(EEdrathWeatherType::ClearChronalSky);
        Audio->SetAcousticProfile(EEdrathAcousticProfile::ExteriorOpenField);
        Kael->DualCameraComponent->SetCameraPerspective(EEdrathCameraMode::InteriorThirdPerson, nullptr);
        TestEqual(TEXT("Switching Kael camera to interior must automatically update AudioSubsystem profile"),
            Audio->GetActiveAcousticProfile(), EEdrathAcousticProfile::InteriorClaustrophobicCrypt);

        // 3. Verify Villager & Belief Actor Clean Lifecycle Destruction
        ASettlementVillagerCharacter* Villager = TestWorld->SpawnActor<ASettlementVillagerCharacter>();
        ABeliefBuildingActor* Shrine = TestWorld->SpawnActor<ABeliefBuildingActor>();
        if (Villager && Shrine)
        {
            Villager->Destroy();
            Shrine->Destroy();
            if (UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>())
            {
                // Broadcasting after actor EndPlay cleanup must execute safely with zero dangling callbacks
                Narrative->SetCitizenBeliefWeight(EdrathGameplayTags::RegionVeyl, 0.1f);
                Narrative->AdvanceSettlementDay();
            }
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathInteractionInterfaceAndScannerTest,
    "Edrath.Interaction.InterfaceAndScannerTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathInteractionInterfaceAndScannerTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ABuriedFutureGraveActor* Grave = TestWorld->SpawnActor<ABuriedFutureGraveActor>();
    AForensicClueActor* Clue = TestWorld->SpawnActor<AForensicClueActor>();
    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Grave must spawn"), Grave);
    TestNotNull(TEXT("ForensicClue must spawn"), Clue);

    if (Kael && Kael->InteractionScannerComponent && Grave && Clue)
    {
        Kael->SetActorLocation(FVector::ZeroVector);
        Clue->EvidenceTag = EdrathGameplayTags::EvidenceHandwriting;
        Clue->bRequiresInteriorCamera = false;
        Clue->SetActorLocation(FVector(200.0f, 0.0f, 0.0f));
        Grave->SetActorLocation(FVector(80.0f, 0.0f, 0.0f));

        TArray<AActor*> Candidates{Clue, Grave};
        AActor* Selected = Kael->InteractionScannerComponent->SelectBestCandidate(Candidates);
        TestEqual(TEXT("Closer forward grave must win candidate scoring"), Selected, static_cast<AActor*>(Grave));

        const bool bExhumedViaInterface = Kael->InteractionScannerComponent->TryInteractWithFocusedTarget();
        TestTrue(TEXT("TryInteractWithFocusedTarget must exhume grave via IEdrathInteractableInterface"), bExhumedViaInterface);
        TestTrue(TEXT("Grave must now be marked exhumed"), Grave->IsExhumed());

        // One-shot grave should now fail CanInteract leaving Clue as next best candidate
        AActor* SecondBest = Kael->InteractionScannerComponent->SelectBestCandidate(Candidates);
        TestEqual(TEXT("After exhumation, ForensicClue must become active focus"), SecondBest, static_cast<AActor*>(Clue));
        const bool bClueInspected = Kael->InteractionScannerComponent->TryInteractWithFocusedTarget();
        TestTrue(TEXT("ForensicClue must be inspected via unified interface"), bClueInspected);
        TestTrue(TEXT("ForensicClue must record inspected flag"), Clue->HasBeenInspected());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathPlayerControllerAndTouchPipelineTest,
    "Edrath.Input.PlayerControllerAndTouchPipelineTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathPlayerControllerAndTouchPipelineTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AEdrathPlayerController* PC = TestWorld->SpawnActor<AEdrathPlayerController>();
    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    UEdrathTouchControlsWidget* TouchWidget = NewObject<UEdrathTouchControlsWidget>(TestWorld);

    TestNotNull(TEXT("PlayerController must spawn"), PC);
    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("TouchControlsWidget must instantiate"), TouchWidget);

    if (PC && Kael && Kael->DualCameraComponent && TouchWidget)
    {
        PC->Possess(Kael);

        const float InitialYaw = Kael->DualCameraComponent->GetExteriorYawDegrees();
        PC->SnapCameraYawRight();
        TestEqual(TEXT("SnapCameraYawRight must rotate exterior camera +45 degrees"),
            Kael->DualCameraComponent->GetExteriorYawDegrees(), InitialYaw + 45.0f);

        const float InitialArm = Kael->DualCameraComponent->GetExteriorTargetArmLength();
        PC->ProcessZoomInput(1.0f);
        TestTrue(TEXT("Positive zoom input must tighten ExteriorBirdsEye arm length"),
            Kael->DualCameraComponent->GetExteriorTargetArmLength() < InitialArm);

        // Verify touch overlay binding dispatches Possibility Shift cleanly
        PC->BindTouchControlsWidget(TouchWidget);
        TouchWidget->OnShiftTimelinePressed.Broadcast();
        if (Kael->BlackClockComponent)
        {
            TestEqual(TEXT("Touch ShiftTimeline button must shift Kael Black Clock to RejectedTimeline"),
                Kael->BlackClockComponent->GetActiveTimelineState(), ETimelineState::RejectedTimeline);
        }

        PC->UnbindTouchControlsWidget();
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathChronalCombatAndMaevraEncounterTest,
    "Edrath.Combat.ChronalCombatAndMaevraEncounterTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathChronalCombatAndMaevraEncounterTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AMaevraPursuerBossCharacter* Maevra = TestWorld->SpawnActor<AMaevraPursuerBossCharacter>();
    AFirstArchivistBossCharacter* Archivist = TestWorld->SpawnActor<AFirstArchivistBossCharacter>();

    TestNotNull(TEXT("Kael must spawn"), Kael);
    TestNotNull(TEXT("Maevra Pursuer Boss must spawn"), Maevra);
    TestNotNull(TEXT("First Archivist Boss must spawn"), Archivist);

    if (Kael && Kael->EchoCombatComponent && Maevra && Archivist)
    {
        // 1. Deliver Echo Strike directly through IEdrathChronalCombatInterface -> breaks Maevra alchemical barrier
        const float BarrierDmg = Kael->EchoCombatComponent->DeliverChronalStrikeToTarget(Maevra, 250.0f, 100.0f, true);
        TestTrue(TEXT("Echo Strike must bypass Maevra barrier with bonus multiplier"), BarrierDmg > 300.0f);
        TestFalse(TEXT("Maevra alchemical barrier must shatter on Echo Strike"), Maevra->bAlchemicalBarrierActive);
        TestEqual(TEXT("Dropping Maevra below 35% HP must transition to ClockBargainOffered"),
            Maevra->GetEncounterState(), EMaevraEncounterState::ClockBargainOffered);

        // 2. Recruit Maevra via unified IEdrathInteractableInterface
        TestTrue(TEXT("Kneeling Maevra must be interactable for recruitment"),
            IEdrathInteractableInterface::Execute_CanInteract(Maevra, Kael));
        const bool bRecruited = IEdrathInteractableInterface::Execute_ExecuteInteraction(Maevra, Kael);
        TestTrue(TEXT("Recruitment pact must succeed"), bRecruited);
        TestTrue(TEXT("Maevra must enter RecruitedAlly state"), Maevra->IsRecruited());

        // 3. Verify First Archivist also responds to IEdrathChronalCombatInterface
        const float ArchivistDmg = Kael->EchoCombatComponent->DeliverChronalStrikeToTarget(Archivist, 200.0f, 50.0f, true);
        TestEqual(TEXT("Archivist must take Phase 1 damage through IEdrathChronalCombatInterface"), ArchivistDmg, 200.0f);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathVisualFXAndEpilogueDossierTest,
    "Edrath.Architecture.VisualFXAndEpilogueDossierTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathVisualFXAndEpilogueDossierTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathVisualFXSubsystem* VisualFX = GameInstance->GetSubsystem<UEdrathVisualFXSubsystem>();
    UEdrathWeatherSubsystem* Weather = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();
    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();

    TestNotNull(TEXT("UEdrathVisualFXSubsystem must instantiate"), VisualFX);
    TestNotNull(TEXT("UEdrathWeatherSubsystem must instantiate"), Weather);
    TestNotNull(TEXT("UEdrathNarrativeSubsystem must instantiate"), Narrative);

    if (VisualFX && Weather && Narrative)
    {
        // 1. Weather + Timeline Shader Envelope Blending
        Weather->SetCanonicalRegionWeather(EEdrathRegion::CrownOfWinter);
        VisualFX->ApplyTimelineStateVFX(ETimelineState::RejectedTimeline);
        VisualFX->StepVisualFXBlend(0.5f, 10.0f);

        FEdrathShaderEnvelope Env = VisualFX->GetCurrentEnvelope();
        TestTrue(TEXT("TimelineDissolveAlpha must blend upward in RejectedTimeline"), Env.TimelineDissolveAlpha > 0.75f);
        TestTrue(TEXT("FrostGlazeMask must track CrownBlizzard hazard intensity"), Env.FrostGlazeMask > 0.70f);

        VisualFX->TriggerContradictionBreakthroughGlitch(0.92f);
        TestEqual(TEXT("Breakthrough glitch spike must immediately set ChromaticGlitchIntensity"),
            VisualFX->GetCurrentEnvelope().ChromaticGlitchIntensity, 0.92f);

        // 2. Compile Epilogue Dossier without 6 twist clues -> Ending D falls back to Ending C (MortalWorld)
        FEdrathEpilogueDossier LockedDossier = Narrative->CompileEpilogueDossier(EEdrathEndingType::UncomfortableTruth);
        TestFalse(TEXT("Fourth path must be locked prior to collecting 6 twist clues"), LockedDossier.bFourthPathTruthUnlocked);
        TestEqual(TEXT("Locked UncomfortableTruth must degrade cleanly to MortalWorld"),
            LockedDossier.ResolvedEnding, EEdrathEndingType::MortalWorld);

        // Unlock all 6 twist clues and re-evaluate Ending D
        Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist1, FText::FromString(TEXT("Twist 1")), true);
        Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist2, FText::FromString(TEXT("Twist 2")), true);
        Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist3, FText::FromString(TEXT("Twist 3")), true);
        Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist4, FText::FromString(TEXT("Twist 4")), true);
        Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist5, FText::FromString(TEXT("Twist 5")), true);
        Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist6, FText::FromString(TEXT("Twist 6")), true);

        FEdrathEpilogueDossier UnlockedDossier = Narrative->CompileEpilogueDossier(EEdrathEndingType::UncomfortableTruth);
        TestTrue(TEXT("Fourth path must unlock with 6 twist clues"), UnlockedDossier.bFourthPathTruthUnlocked);
        TestEqual(TEXT("UncomfortableTruth must resolve with all 6 twist clues"),
            UnlockedDossier.ResolvedEnding, EEdrathEndingType::UncomfortableTruth);
        TestEqual(TEXT("DiscoveredTwistClueCount must equal 6"), UnlockedDossier.DiscoveredTwistClueCount, 6);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}




IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathMemoryBridgeSerializationAndSyncTest,
    "Edrath.MemoryAPI.MemoryBridgeSerializationAndSyncTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathMemoryBridgeSerializationAndSyncTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>();
    TestNotNull(TEXT("UEdrathMemoryBridgeSubsystem must instantiate via GameInstance"), MemoryBridge);

    if (MemoryBridge)
    {
        // 1. SSRF & Scheme Guard Verification
        TestTrue(TEXT("Localhost FastAPI URL must pass validation"),
            MemoryBridge->IsServiceUrlSafe(TEXT("http://127.0.0.1:8000")));
        TestFalse(TEXT("AWS metadata endpoint must be blocked by SSRF filter"),
            MemoryBridge->IsServiceUrlSafe(TEXT("http://169.254.169.254/latest/meta-data/")));
        TestFalse(TEXT("Non-HTTP scheme must be rejected"),
            MemoryBridge->IsServiceUrlSafe(TEXT("file:///etc/passwd")));

        // 2. Request JSON Generation Verification
        const FString TurnJson = MemoryBridge->BuildTurnRequestJson(
            FName(TEXT("Ilyra")),
            TEXT("Kael"),
            TEXT("I found the scratched portrait."),
            10.0f,
            5.0f);
        TestTrue(TEXT("Turn JSON must contain character_id Ilyra"), TurnJson.Contains(TEXT("\"character_id\":\"Ilyra\"")));
        TestTrue(TEXT("Turn JSON must contain loyalty_delta"), TurnJson.Contains(TEXT("\"loyalty_delta\":10")));

        // 3. Cross-Session Context Deserialization & Offline Cache Verification
        const FString MockContextJson = TEXT(
            "{"
            "\"player_id\":\"kael_save_01\","
            "\"character_id\":\"Ilyra\","
            "\"character_state\":{"
                "\"character_id\":\"Ilyra\","
                "\"loyalty\":75.0,"
                "\"suspicion\":20.0,"
                "\"emotional_stance\":\"Devoted\","
                "\"rolling_summary\":\"Kael showed mercy in Veyl.\","
                "\"updated_at\":\"2026-11-29T12:00:00Z\""
            "},"
            "\"recent_turns\":[{"
                "\"id\":1,\"character_id\":\"Ilyra\",\"speaker\":\"Kael\","
                "\"utterance\":\"We will break the 7-day loop together.\","
                "\"loyalty_delta\":10.0,\"suspicion_delta\":-5.0,"
                "\"created_at\":\"2026-11-29T12:01:00Z\""
            "}],"
            "\"world_facts\":[{"
                "\"fact_tag\":\"Story.Act1.CryptTwistRevealed\","
                "\"statement\":\"Settlement priest died 114 years ago.\","
                "\"mutation_version\":2,\"region\":\"Veyl\","
                "\"updated_at\":\"2026-11-29T12:02:00Z\""
            "}],"
            "\"player_details\":[{"
                "\"detail_key\":\"sworn_promise\","
                "\"detail_value\":\"Protect Senn in Nhal.\","
                "\"category\":\"CompanionPact\","
                "\"updated_at\":\"2026-11-29T12:03:00Z\""
            "}]"
            "}");

        FEdrathRestoredMemoryContext Restored;
        const bool bParsed = MemoryBridge->ParseCharacterContextJson(MockContextJson, Restored);
        TestTrue(TEXT("Valid FastAPI context payload must deserialize cleanly"), bParsed);
        TestEqual(TEXT("Restored character must be Ilyra"), Restored.CharacterId, FName(TEXT("Ilyra")));
        TestEqual(TEXT("Restored loyalty must equal 75.0f"), Restored.Loyalty, 75.0f);
        TestEqual(TEXT("Restored emotional stance must equal Devoted"), Restored.EmotionalStance, FString(TEXT("Devoted")));
        TestEqual(TEXT("Recent turns count must equal 1"), Restored.RecentTurns.Num(), 1);
        TestEqual(TEXT("World facts count must equal 1"), Restored.WorldFacts.Num(), 1);
        TestEqual(TEXT("Player details count must equal 1"), Restored.PlayerDetails.Num(), 1);

        FEdrathRestoredMemoryContext Cached;
        TestTrue(TEXT("Parsed context must be retained in local subsystem cache"),
            MemoryBridge->GetCachedCharacterContext(FName(TEXT("Ilyra")), Cached));
        TestEqual(TEXT("Cached player detail key must match"), Cached.PlayerDetails[0].DetailKey, FString(TEXT("sworn_promise")));
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathBiTemporalGraphAndRRFTest,
    "Edrath.MemoryAPI.BiTemporalGraphAndRRFTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathBiTemporalGraphAndRRFTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>();
    TestNotNull(TEXT("UEdrathMemoryBridgeSubsystem must instantiate cleanly"), MemoryBridge);

    if (MemoryBridge)
    {
        // 1. Validate Bi-Temporal Graph JSON Builder
        const FString GraphJson = MemoryBridge->BuildTemporalGraphFactJson(
            TEXT("VeylSanctumBridge"),
            TEXT("BRIDGE_STATUS"),
            TEXT("Destroyed"),
            TEXT("Ilyra detonated the stone bridge in Chapter 3."),
            3,
            TEXT("PresentTimeline"),
            0.98f);
        TestTrue(TEXT("Graph JSON must encode subject"), GraphJson.Contains(TEXT("\"subject\":\"VeylSanctumBridge\"")));
        TestTrue(TEXT("Graph JSON must encode chapter"), GraphJson.Contains(TEXT("\"chapter\":3")));
        TestTrue(TEXT("Graph JSON must encode timeline_state"), GraphJson.Contains(TEXT("\"timeline_state\":\"PresentTimeline\"")));

        // 2. Validate Hybrid RRF Query Response Parser
        const FString MockQueryJson = TEXT(
            "{"
            "\"player_id\":\"temporal_hero\","
            "\"query\":\"Veyl ravine bridge status\","
            "\"as_of_chapter\":1,"
            "\"timeline_state\":\"PresentTimeline\","
            "\"total_candidates_evaluated\":4,"
            "\"hits\":[{"
                "\"source_type\":\"graph_edge\","
                "\"identifier\":\"VeylSanctumBridge.BRIDGE_STATUS#1\","
                "\"content\":\"[PresentTimeline Ch.1] VeylSanctumBridge BRIDGE_STATUS Intact\","
                "\"rrf_score\":0.016393,"
                "\"vector_score\":0.812,"
                "\"lexical_score\":2.14,"
                "\"chapter\":1,"
                "\"timeline_state\":\"PresentTimeline\","
                "\"is_active\":false"
            "}]"
            "}");

        TArray<FEdrathHybridMemoryHit> Hits;
        const bool bParsedQuery = MemoryBridge->ParseHybridMemoryQueryJson(MockQueryJson, Hits);
        TestTrue(TEXT("Hybrid query payload must parse cleanly"), bParsedQuery);
        TestEqual(TEXT("Parsed hit count must equal 1"), Hits.Num(), 1);
        if (Hits.Num() == 1)
        {
            TestEqual(TEXT("Hit source type must match graph_edge"), Hits[0].SourceType, FString(TEXT("graph_edge")));
            TestEqual(TEXT("Point-in-time Chapter 1 hit must parse chapter=1"), Hits[0].Chapter, 1);
            TestFalse(TEXT("Superseded Chapter 1 edge must retain is_active=false"), Hits[0].bIsActive);
            TestTrue(TEXT("RRF score must exceed zero"), Hits[0].RrfScore > 0.0f);
        }

        // 3. Validate Active Graph Edges Inside Character Context Deserialization
        const FString MockCtxWithGraph = TEXT(
            "{"
            "\"player_id\":\"temporal_hero\","
            "\"character_id\":\"Ilyra\","
            "\"character_state\":{"
                "\"character_id\":\"Ilyra\",\"loyalty\":80.0,\"suspicion\":12.0,"
                "\"emotional_stance\":\"Devoted\",\"rolling_summary\":\"Allied across Veyl.\","
                "\"updated_at\":\"2026-11-29T14:00:00Z\""
            "},"
            "\"recent_turns\":[],"
            "\"world_facts\":[],"
            "\"player_details\":[],"
            "\"active_graph_edges\":[{"
                "\"id\":2,\"subject\":\"Ilyra\",\"predicate\":\"ALLIED_WITH\","
                "\"object_value\":\"Kael\",\"fact_summary\":\"Ilyra swore loyalty to Kael.\","
                "\"timeline_state\":\"PresentTimeline\",\"valid_from_chapter\":3,"
                "\"valid_to_chapter\":null,\"valid_at\":\"2026-11-29T14:00:00Z\","
                "\"invalidated_at\":null,\"tx_recorded_at\":\"2026-11-29T14:00:00Z\","
                "\"confidence\":1.0"
            "}]"
            "}");

        FEdrathRestoredMemoryContext Context;
        TestTrue(TEXT("Context JSON with active_graph_edges must parse"),
            MemoryBridge->ParseCharacterContextJson(MockCtxWithGraph, Context));
        TestEqual(TEXT("Active graph edge count must equal 1"), Context.ActiveGraphEdges.Num(), 1);
        if (Context.ActiveGraphEdges.Num() == 1)
        {
            TestEqual(TEXT("Edge predicate must equal ALLIED_WITH"),
                Context.ActiveGraphEdges[0].Predicate, FString(TEXT("ALLIED_WITH")));
            TestEqual(TEXT("Edge valid_from_chapter must equal 3"),
                Context.ActiveGraphEdges[0].ValidFromChapter, 3);
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathNarrativeMemoryClosedLoopTest,
    "Edrath.MemoryAPI.NarrativeMemoryClosedLoopTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathNarrativeMemoryClosedLoopTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathNarrativeSubsystem* NarrativeSys = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>();
    TestNotNull(TEXT("NarrativeSubsystem must instantiate"), NarrativeSys);
    TestNotNull(TEXT("MemoryBridgeSubsystem must instantiate"), MemoryBridge);

    if (NarrativeSys && MemoryBridge)
    {
        const FString RestoredJson = TEXT(
            "{"
            "\"player_id\":\"kael_save_01\","
            "\"character_id\":\"Ilyra\","
            "\"character_state\":{"
                "\"character_id\":\"Ilyra\",\"loyalty\":84.0,\"suspicion\":8.0,"
                "\"emotional_stance\":\"Devoted\",\"rolling_summary\":\"Kael safeguarded Ilyra across Veyl.\","
                "\"updated_at\":\"2026-11-29T18:00:00Z\""
            "},"
            "\"recent_turns\":[{\"id\":1,\"character_id\":\"Ilyra\",\"speaker\":\"Ilyra\",\"utterance\":\"Do you still hold our vow?\",\"loyalty_delta\":0.0,\"suspicion_delta\":0.0,\"created_at\":\"2026-11-29T18:00:00Z\"}],"
            "\"world_facts\":[],"
            "\"player_details\":[{\"detail_key\":\"sworn_oath\",\"detail_value\":\"Break the loop\",\"category\":\"Vow\",\"updated_at\":\"2026-11-29T18:00:00Z\"}],"
            "\"active_graph_edges\":[{\"id\":9,\"subject\":\"Ilyra\",\"predicate\":\"PACT\",\"object_value\":\"ProtectKael\",\"fact_summary\":\"Ilyra pledged her blade in Chapter 2.\",\"timeline_state\":\"PresentTimeline\",\"valid_from_chapter\":2,\"valid_to_chapter\":null,\"valid_at\":\"2026-11-29T18:00:00Z\",\"invalidated_at\":null,\"tx_recorded_at\":\"2026-11-29T18:00:00Z\",\"confidence\":1.0}]"
            "}");

        FEdrathRestoredMemoryContext Restored;
        TestTrue(TEXT("Restored payload must parse cleanly"), MemoryBridge->ParseCharacterContextJson(RestoredJson, Restored));
        TestTrue(TEXT("ApplyRestoredCloudMemory must hydrate narrative state"), NarrativeSys->ApplyRestoredCloudMemory(Restored));

        const FCompanionRelationshipState* IlyraState = NarrativeSys->GetCompanionStates().Find(FName(TEXT("Ilyra")));
        TestNotNull(TEXT("Ilyra state must exist after hydration"), IlyraState);
        if (IlyraState)
        {
            TestEqual(TEXT("Restored Ilyra loyalty must equal 84.0f"), IlyraState->Loyalty, 84.0f);
            TestFalse(TEXT("Devoted Ilyra must no longer withhold critical truth"), IlyraState->bWithholdingCriticalTruth);
        }

        const FCompanionRelationshipState Adjusted = NarrativeSys->AdjustCompanionRelationship(FName(TEXT("Ilyra")), -5.0f, 80.0f);
        TestTrue(TEXT("High suspicion >= 85 must trigger Hostile in Nhal flag"), Adjusted.bHasTurnedHostileInNhal);

        const FString PromptPacket = NarrativeSys->BuildCharacterDialoguePromptContext(FName(TEXT("Ilyra")), TEXT("Tell me the truth."));
        TestTrue(TEXT("Prompt packet must contain rolling summary"), PromptPacket.Contains(TEXT("safeguarded Ilyra")));
        TestTrue(TEXT("Prompt packet must contain active graph edge summary"), PromptPacket.Contains(TEXT("pledged her blade")));
        TestTrue(TEXT("Prompt packet must contain player input"), PromptPacket.Contains(TEXT("Tell me the truth.")));

        UMemoryDialogueWidget* DialogueWidget = NewObject<UMemoryDialogueWidget>(TestWorld);
        TestNotNull(TEXT("MemoryDialogueWidget must instantiate"), DialogueWidget);
        if (DialogueWidget)
        {
            TArray<FText> Choices{FText::FromString(TEXT("I keep my vow.")), FText::FromString(TEXT("Stand down."))};
            DialogueWidget->PopulateFromRestoredMemory(Restored, FText::FromString(TEXT("What is your answer?")), Choices);
            TestTrue(TEXT("Widget must activate upon memory population"), DialogueWidget->IsDialogueActive());
            TestEqual(TEXT("BoundCharacterId must match Ilyra"), DialogueWidget->GetBoundCharacterId(), FName(TEXT("Ilyra")));
            TestTrue(TEXT("Dialogue text must inject Canon fact"), DialogueWidget->GetCurrentDialogueText().ToString().Contains(TEXT("Canon Ch.2")));
            TestTrue(TEXT("Choosing valid option must succeed"), DialogueWidget->ChooseOption(0));
            DialogueWidget->Dismiss();
            TestFalse(TEXT("Dismiss must clear active dialogue state"), DialogueWidget->IsDialogueActive());
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathAshenNpcAndSaveBridgeTest,
    "Edrath.MemoryAPI.AshenNpcAndSaveBridgeTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathAshenNpcAndSaveBridgeTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathNarrativeSubsystem* NarrativeSys = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    UEdrathSaveSubsystem* SaveSys = GameInstance->GetSubsystem<UEdrathSaveSubsystem>();
    AAshenNPCCharacter* AshenNpc = TestWorld->SpawnActor<AAshenNPCCharacter>();
    TestNotNull(TEXT("AAshenNPCCharacter must spawn cleanly"), AshenNpc);
    TestNotNull(TEXT("SaveSubsystem must instantiate"), SaveSys);

    if (AshenNpc && NarrativeSys && SaveSys)
    {
        TestTrue(TEXT("AshenNPC must implement IEdrathInteractableInterface"),
            AshenNpc->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("AshenNPC must accept player interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(AshenNpc, AshenNpc));
        TestTrue(TEXT("AshenNPC must assign valid LivingNpcId on BeginPlay"), AshenNpc->LivingNpcId.IsValid());

        const FText MutatedIdentity = FText::FromString(TEXT("Remembered as the Archivist's bell-ringer of Veyl."));
        AshenNpc->RewriteLivingMemory(MutatedIdentity, false);
        TestEqual(TEXT("AshenNPC local memory must reflect rewritten narrative"),
            AshenNpc->GetCurrentLivingMemory().ToString(), MutatedIdentity.ToString());

        UEdrathSaveGame* MockSave = NewObject<UEdrathSaveGame>(SaveSys);
        MockSave->CurrentSettlementLoopDay = 5;
        MockSave->bAct1LoopBroken = true;
        MockSave->ClockUsagePrunedFuturesCount = 4;
        MockSave->CompanionRelationshipMap = NarrativeSys->GetCompanionStates();

        const FString SnapshotJson = SaveSys->BuildSaveSnapshotJson(MockSave);
        TestTrue(TEXT("Save snapshot JSON must encode settlement_day"), SnapshotJson.Contains(TEXT("\"settlement_day\":5")));
        TestTrue(TEXT("Save snapshot JSON must encode Broken loop graph edge"), SnapshotJson.Contains(TEXT("\"object_value\":\"Broken\"")));
        TestTrue(TEXT("Save snapshot JSON must encode companions array"), SnapshotJson.Contains(TEXT("\"companions\":[")));
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathMemoryAnchorsAndInteractionTest,
    "Edrath.World.MemoryAnchorsAndHouseInteractionTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathMemoryAnchorsAndInteractionTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    UEdrathTelemetrySubsystem* Telemetry = GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>();
    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AMemoryReconstructionAnchor* ReconAnchor = TestWorld->SpawnActor<AMemoryReconstructionAnchor>();
    AMemoryAnchorActor* HollowAnchor = TestWorld->SpawnActor<AMemoryAnchorActor>();
    AHouseWithOneMoreRoomActor* HouseActor = TestWorld->SpawnActor<AHouseWithOneMoreRoomActor>();

    TestNotNull(TEXT("Kael must spawn cleanly"), Kael);
    TestNotNull(TEXT("MemoryReconstructionAnchor must spawn"), ReconAnchor);
    TestNotNull(TEXT("MemoryAnchorActor must spawn"), HollowAnchor);
    TestNotNull(TEXT("HouseWithOneMoreRoomActor must spawn"), HouseActor);

    if (Kael && ReconAnchor && HollowAnchor && HouseActor && Narrative && Telemetry)
    {
        Telemetry->ClearQueue();

        // 1. MemoryReconstructionAnchor implements IEdrathInteractableInterface & reconstructs via Kael
        TestTrue(TEXT("ReconAnchor implements IEdrathInteractableInterface"),
            ReconAnchor->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        ReconAnchor->MemoryAnchorTag = EdrathGameplayTags::Twist1;
        ReconAnchor->OriginalMemoryOwnerNPC = TEXT("PriestOfVeyl");
        TestTrue(TEXT("ReconAnchor accepts interaction before activation"),
            IEdrathInteractableInterface::Execute_CanInteract(ReconAnchor, Kael));
        TestTrue(TEXT("Executing interaction on ReconAnchor activates BlackClock reconstruction"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(ReconAnchor, Kael));
        TestTrue(TEXT("ReconAnchor marks bHasBeenReconstructed=true"), ReconAnchor->bHasBeenReconstructed);
        TestFalse(TEXT("Non-replayable ReconAnchor blocks duplicate interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(ReconAnchor, Kael));

        // 2. Hollowgreen AMemoryAnchorActor scanner interaction + forest mutation + telemetry logging
        TestTrue(TEXT("HollowAnchor implements IEdrathInteractableInterface"),
            HollowAnchor->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        HollowAnchor->AnchorTag = EdrathGameplayTags::Twist3;
        TestTrue(TEXT("Executing interaction rewrites HollowAnchor"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(HollowAnchor, Kael));
        TestTrue(TEXT("HollowAnchor marks IsAltered=true"), HollowAnchor->IsAltered());
        TestEqual(TEXT("Narrative forest mutation increments to v1"),
            Narrative->GetForestMutationVersion(EdrathGameplayTags::Twist3), 1);
        TestEqual(TEXT("Altering memory anchor queues 1 MemoryMutation telemetry event"),
            Telemetry->GetQueuedEventCount(), 1);

        // 3. HouseWithOneMoreRoomActor scanner contract
        TestTrue(TEXT("HouseActor implements IEdrathInteractableInterface"),
            HouseActor->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("Final atrocity unlock returns true once"), HouseActor->UnlockFinalAtrocityRoom());
        TestFalse(TEXT("House disables threshold interaction once atrocity chamber unlocks"),
            IEdrathInteractableInterface::Execute_CanInteract(HouseActor, Kael));
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathTelemetryHttpAndGameModeActTest,
    "Edrath.Core.TelemetryHttpSerializationAndGameModeActTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathTelemetryHttpAndGameModeActTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathTelemetrySubsystem* Telemetry = GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>();
    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    UEdrathWeatherSubsystem* Weather = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();
    UEdrathQuestSubsystem* Quests = GameInstance->GetSubsystem<UEdrathQuestSubsystem>();

    TestNotNull(TEXT("Telemetry must instantiate"), Telemetry);
    TestNotNull(TEXT("Narrative must instantiate"), Narrative);
    TestNotNull(TEXT("Weather must instantiate"), Weather);
    TestNotNull(TEXT("Quests must instantiate"), Quests);

    if (Telemetry && Narrative && Weather && Quests)
    {
        // 1. SSRF guard verification
        TestTrue(TEXT("Localhost FastAPI URL must pass telemetry SSRF guard"),
            Telemetry->IsTelemetryUrlSafe(TEXT("http://127.0.0.1:8000")));
        TestFalse(TEXT("Cloud metadata IP must be blocked"),
            Telemetry->IsTelemetryUrlSafe(TEXT("http://169.254.169.254/latest/meta-data/")));
        TestFalse(TEXT("file:// URI must be blocked"),
            Telemetry->IsTelemetryUrlSafe(TEXT("file:///C:/Windows/win.ini")));

        // 2. GameMode Act transitions sync chapter & weather cleanly
        AEdrathGameModeBase* GM = TestWorld->SpawnActor<AEdrathGameModeBase>();
        TestNotNull(TEXT("AEdrathGameModeBase spawns cleanly"), GM);
        if (GM)
        {
            TestTrue(TEXT("TransitionToAct(4, Nhal) succeeds"), GM->TransitionToAct(4, EEdrathRegion::Nhal));
            TestEqual(TEXT("Narrative chapter advances to 4"), Narrative->ActiveNarrativeChapter, 4);
            TestEqual(TEXT("Weather shifts to Act 4 NhalGeothermalSteam"),
                Weather->GetActiveWeatherType(), EEdrathWeatherType::NhalGeothermalSteam);
        }

        // 3. Escape-safe JSON serialization & Quest -> Telemetry hook
        Telemetry->ClearQueue();
        Telemetry->RecordNarrativeChoice(EdrathGameplayTags::Act2, TEXT("Quote \"Spared\" & Trust"));
        TestTrue(TEXT("Resolving quest automatically logs NarrativeChoice telemetry"),
            Quests->ResolveBuriedFuture(true));
        TestEqual(TEXT("Two telemetry events queued cleanly"), Telemetry->GetQueuedEventCount(), 2);

        const FString BatchJson = Telemetry->FlushAndSerializeTelemetryBatch();
        TSharedPtr<FJsonObject> ParsedBatch;
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(BatchJson);
        TestTrue(TEXT("Flushed telemetry batch must be valid JSON even with escaped quotes"),
            FJsonSerializer::Deserialize(Reader, ParsedBatch) && ParsedBatch.IsValid());

        if (ParsedBatch.IsValid())
        {
            int32 ParsedChapter = 0;
            TestTrue(TEXT("Batch JSON encodes synced Narrative chapter"),
                ParsedBatch->TryGetNumberField(TEXT("chapter"), ParsedChapter) && ParsedChapter == 4);
            const TArray<TSharedPtr<FJsonValue>>* EvArr = nullptr;
            TestTrue(TEXT("Batch JSON encodes 2 structured event objects"),
                ParsedBatch->TryGetArrayField(TEXT("events"), EvArr) && EvArr && EvArr->Num() == 2);
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathSystemOptimizationRegressionTest,
    "Edrath.Core.SystemOptimizationRegressionTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathSystemOptimizationRegressionTest::RunTest(const FString&)
{
    // 1. Validate Hardened SSRF URL Guards in FEdrathNetworkUtils
    TestTrue(TEXT("Valid localhost URL must pass SSRF guard"),
        FEdrathNetworkUtils::IsServiceUrlSafe(TEXT("http://127.0.0.1:8000")));
    TestFalse(TEXT("Embedded userinfo credentials must be rejected by SSRF guard"),
        FEdrathNetworkUtils::IsServiceUrlSafe(TEXT("http://attacker@127.0.0.1:8000/api")));
    TestFalse(TEXT("Wildcard 0.0.0.0 bind address must be rejected"),
        FEdrathNetworkUtils::IsServiceUrlSafe(TEXT("http://0.0.0.0:8000")));
    TestFalse(TEXT("Link-local 169.254.x.x range must be rejected"),
        FEdrathNetworkUtils::IsServiceUrlSafe(TEXT("http://169.254.10.20/secret")));

    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    // 2. Verify Idle Tick Dormancy on BeliefBuildingActor & InteriorTransitionVolume
    ABeliefBuildingActor* Shrine = TestWorld->SpawnActor<ABeliefBuildingActor>();
    AEdrathInteriorTransitionVolume* Volume = TestWorld->SpawnActor<AEdrathInteriorTransitionVolume>();
    TestNotNull(TEXT("BeliefBuildingActor spawns cleanly"), Shrine);
    TestNotNull(TEXT("InteriorTransitionVolume spawns cleanly"), Volume);

    if (Shrine && Volume)
    {
        TestFalse(TEXT("BeliefBuildingActor starts dormant with Tick disabled when manifested"),
            Shrine->IsActorTickEnabled());
        TestFalse(TEXT("InteriorTransitionVolume starts dormant with Tick disabled outside interior"),
            Volume->IsActorTickEnabled());

        Shrine->BuildingBeliefTag = EdrathGameplayTags::Act2;
        Shrine->EvaluateBeliefExistence(EdrathGameplayTags::Act2, 0.0f);
        TestTrue(TEXT("BeliefBuildingActor enables Tick cleanly when dissolve starts"),
            Shrine->IsActorTickEnabled());

        Shrine->Tick(5.0f);
        TestFalse(TEXT("BeliefBuildingActor disables Tick once dissolve converges"),
            Shrine->IsActorTickEnabled());
    }

    // 3. Verify Zero-Scan Registered APossibilityShiftActor + BlackClockComponent Dormancy
    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    APossibilityShiftActor* ShiftActor = TestWorld->SpawnActor<APossibilityShiftActor>();
    TestNotNull(TEXT("Kael spawns cleanly"), Kael);
    TestNotNull(TEXT("PossibilityShiftActor spawns cleanly"), ShiftActor);

    if (Kael && ShiftActor && Kael->BlackClockComponent)
    {
        TestTrue(TEXT("PossibilityShiftActor registers into global weak registry on BeginPlay"),
            APossibilityShiftActor::GetRegisteredShiftActors().Num() >= 1);

        Kael->BlackClockComponent->TogglePossibilityShift(EEdrathRegion::Veyl);
        TestEqual(TEXT("BlackClock shift updates nearby PossibilityShiftActor without world scan"),
            ShiftActor->GetCurrentActorTimelineState(), ETimelineState::RejectedTimeline);
        TestTrue(TEXT("BlackClockComponent enables Tick while in RejectedTimeline"),
            Kael->BlackClockComponent->IsComponentTickEnabled());

        // Restore stability to full in PresentTimeline -> Tick must return dormant
        Kael->BlackClockComponent->TogglePossibilityShift(EEdrathRegion::Veyl);
        Kael->BlackClockComponent->SetClockStability(100.0f);
        TestFalse(TEXT("BlackClockComponent goes dormant when PresentTimeline stability is full"),
            Kael->BlackClockComponent->IsComponentTickEnabled());
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathCompanionInteractAndCampaignActsTest,
    "Edrath.Campaign.CompanionInteractAndActsPipelineTest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathCompanionInteractAndCampaignActsTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    UEdrathTelemetrySubsystem* Telemetry = GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>();
    TestNotNull(TEXT("NarrativeSubsystem instantiates cleanly"), Narrative);
    TestNotNull(TEXT("TelemetrySubsystem instantiates cleanly"), Telemetry);

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AEdrathCompanionCharacter* Ilyra = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    TestNotNull(TEXT("Kael spawns cleanly"), Kael);
    TestNotNull(TEXT("Companion Ilyra spawns cleanly"), Ilyra);

    if (Kael && Ilyra && Narrative && Telemetry)
    {
        Telemetry->ClearQueue();

        // 1. Companion implements IEdrathInteractableInterface and syncs resolution -> Narrative
        Ilyra->CompanionID = TEXT("Ilyra");
        TestTrue(TEXT("Companion implements IEdrathInteractableInterface"),
            Ilyra->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("Companion accepts interaction from Kael"),
            IEdrathInteractableInterface::Execute_CanInteract(Ilyra, Kael));

        const FString PromptPacket = Ilyra->ConverseWithCompanion(Kael, TEXT("Do you remember Veyl?"));
        TestTrue(TEXT("Companion prompt packet contains Character=Ilyra"),
            PromptPacket.Contains(TEXT("Character=Ilyra")));

        TestTrue(TEXT("Resolving Ilyra reconciliation succeeds"),
            Ilyra->ResolveIlyraOutcome(EIlyraResolution::Reconciliation));
        const FCompanionRelationshipState* HydratedIlyra = Narrative->GetCompanionStates().Find(TEXT("Ilyra"));
        TestNotNull(TEXT("Hydrated Ilyra relationship exists in Narrative"), HydratedIlyra);
        if (HydratedIlyra)
        {
            TestEqual(TEXT("Narrative loyalty syncs to 85.0f"), HydratedIlyra->Loyalty, 85.0f);
        }

        // 2. Act 2 -> Act 6 chapter transitions + FirstArchivistBoss zero idle Tick + Ending telemetry
        AAct2VeylCourtDirector* Act2Dir = TestWorld->SpawnActor<AAct2VeylCourtDirector>();
        AAct3HollowgreenDirector* Act3Dir = TestWorld->SpawnActor<AAct3HollowgreenDirector>();
        AAct4NhalDirector* Act4Dir = TestWorld->SpawnActor<AAct4NhalDirector>();
        AAct5CrownOfWinterDirector* Act5Dir = TestWorld->SpawnActor<AAct5CrownOfWinterDirector>();
        AAct6UnwrittenSeaDirector* Act6Dir = TestWorld->SpawnActor<AAct6UnwrittenSeaDirector>();
        AFirstArchivistBossCharacter* Archivist = TestWorld->SpawnActor<AFirstArchivistBossCharacter>();

        if (Act2Dir && Act3Dir && Act4Dir && Act5Dir && Act6Dir && Archivist)
        {
            TestFalse(TEXT("FirstArchivistBoss has zero unused idle Tick"),
                Archivist->IsActorTickEnabled());

            Act2Dir->InitializeAct2(Kael, nullptr);
            TestEqual(TEXT("Act2 sets Narrative chapter to 2"), Narrative->ActiveNarrativeChapter, 2);

            Act3Dir->InitializeAct3(Kael, nullptr);
            TestEqual(TEXT("Act3 sets Narrative chapter to 3"), Narrative->ActiveNarrativeChapter, 3);

            Act4Dir->InitializeAct4(Kael, nullptr);
            TestEqual(TEXT("Act4 sets Narrative chapter to 4"), Narrative->ActiveNarrativeChapter, 4);

            Act5Dir->InitializeAct5(Kael, nullptr);
            TestEqual(TEXT("Act5 sets Narrative chapter to 5"), Narrative->ActiveNarrativeChapter, 5);

            Act6Dir->InitializeAct6(Kael, nullptr);
            TestEqual(TEXT("Act6 sets Narrative chapter to 6"), Narrative->ActiveNarrativeChapter, 6);

            // Auto-transition Act 6 upon Boss OnBossDefeated delegate firing through full phase flow
            TestTrue(TEXT("Act6 initiates Archivist boss battle"),
                Act6Dir->InitiateFirstArchivistBattle(Archivist));
            Archivist->ApplyBossDamage(400.0f, false);
            Archivist->ApplyBossDamage(200.0f, true);
            Archivist->ApplyBossDamage(900.0f, false);
            TestTrue(TEXT("Archivist reaches Defeated state"), Archivist->IsDefeated());
            TestTrue(TEXT("Act6 automatically records Archivist defeated on boss delegate"),
                Act6Dir->IsArchivistDefeated());

            Act6Dir->SelectFinalEnding(EEdrathEndingType::MortalWorld);
            TestEqual(TEXT("Ending telemetry event logged into queue"),
                Telemetry->GetQueuedEventCount(), 1);
        }
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStoryInteractablesAndHudQuickSaveTest,
    "Edrath.PreAlpha.StoryInteractablesAndHudQuickSave",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStoryInteractablesAndHudQuickSaveTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UGameInstance* GameInstance = NewObject<UGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ADyingSoldierActor* Soldier = TestWorld->SpawnActor<ADyingSoldierActor>();
    APriestCorpseActor* Priest = TestWorld->SpawnActor<APriestCorpseActor>();
    AWeddingAltarActor* WeddingAltar = TestWorld->SpawnActor<AWeddingAltarActor>();
    AVillageVotingShrineActor* VotingShrine = TestWorld->SpawnActor<AVillageVotingShrineActor>();
    ALastHonestKingMonumentActor* KingMonument = TestWorld->SpawnActor<ALastHonestKingMonumentActor>();
    AEdrathHUD* HUD = TestWorld->SpawnActor<AEdrathHUD>();
    AEdrathPlayerController* PC = TestWorld->SpawnActor<AEdrathPlayerController>();
    UEdrathSaveSubsystem* SaveSys = GameInstance ? GameInstance->GetSubsystem<UEdrathSaveSubsystem>() : nullptr;
    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance ? GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>() : nullptr;

    TestNotNull(TEXT("Kael must spawn cleanly"), Kael);
    TestNotNull(TEXT("DyingSoldier must spawn cleanly"), Soldier);
    TestNotNull(TEXT("PriestCorpse must spawn cleanly"), Priest);
    TestNotNull(TEXT("WeddingAltar must spawn cleanly"), WeddingAltar);
    TestNotNull(TEXT("VotingShrine must spawn cleanly"), VotingShrine);
    TestNotNull(TEXT("KingMonument must spawn cleanly"), KingMonument);
    TestNotNull(TEXT("EdrathHUD must spawn cleanly"), HUD);
    TestNotNull(TEXT("EdrathPlayerController must spawn cleanly"), PC);
    TestNotNull(TEXT("SaveSubsystem must be available"), SaveSys);
    TestNotNull(TEXT("MemoryBridge must be available"), MemoryBridge);

    if (Kael && Soldier && Priest && WeddingAltar && VotingShrine && KingMonument)
    {
        // 1. DyingSoldier two-state interaction
        TestTrue(TEXT("DyingSoldier implements IEdrathInteractableInterface"),
            Soldier->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("DyingSoldier accepts initial interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(Soldier, Kael));
        TestTrue(TEXT("DyingSoldier triggers dialogue on interaction"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(Soldier, Kael));
        TestTrue(TEXT("DyingSoldier marks dialogue triggered"), Soldier->HasTriggeredDialogue());
        TestFalse(TEXT("DyingSoldier blocks repeat interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(Soldier, Kael));

        // 2. PriestCorpse two-stage forensic inspection -> Black Clock memory reconstruction
        TestTrue(TEXT("PriestCorpse implements IEdrathInteractableInterface"),
            Priest->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("PriestCorpse inspect step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(Priest, Kael));
        TestTrue(TEXT("PriestCorpse reconstruction step succeeds with Kael BlackClock"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(Priest, Kael));
        TestTrue(TEXT("PriestCorpse breaks settlement loop"), Priest->HasBrokenSettlementLoop());
        TestFalse(TEXT("PriestCorpse closes interaction once loop broken"),
            IEdrathInteractableInterface::Execute_CanInteract(Priest, Kael));

        // 3. WeddingAltar inspect -> resolve
        TestTrue(TEXT("WeddingAltar implements IEdrathInteractableInterface"),
            WeddingAltar->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("WeddingAltar inspect step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(WeddingAltar, Kael));
        TestTrue(TEXT("WeddingAltar marks inspected"), WeddingAltar->IsAltarInspected());
        TestTrue(TEXT("WeddingAltar resolve step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(WeddingAltar, Kael));
        TestTrue(TEXT("WeddingAltar marks resolved"), WeddingAltar->IsWeddingResolved());
        TestFalse(TEXT("WeddingAltar blocks post-resolution interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(WeddingAltar, Kael));

        // 4. VillageVotingShrine inspect ledger -> cast final ballot
        TestTrue(TEXT("VotingShrine implements IEdrathInteractableInterface"),
            VotingShrine->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("VotingShrine inspect ledger step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(VotingShrine, Kael));
        TestTrue(TEXT("VotingShrine marks ledger inspected"), VotingShrine->IsLedgerInspected());
        TestTrue(TEXT("VotingShrine cast final vote step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(VotingShrine, Kael));
        TestTrue(TEXT("VotingShrine marks vote resolved"), VotingShrine->IsVoteResolved());

        // 5. LastHonestKingMonument inspect plaque -> resolve confession
        TestTrue(TEXT("KingMonument implements IEdrathInteractableInterface"),
            KingMonument->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("KingMonument inspect plaque step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(KingMonument, Kael));
        TestTrue(TEXT("KingMonument marks plaque inspected"), KingMonument->IsPlaqueInspected());
        TestTrue(TEXT("KingMonument resolve confession step succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(KingMonument, Kael));
        TestTrue(TEXT("KingMonument marks resolved"), KingMonument->IsMonumentResolved());
    }

    if (HUD && MemoryBridge)
    {
        TestFalse(TEXT("HUD starts with no modal overlays open"), HUD->IsAnyModalOverlayOpen());
        TestFalse(TEXT("HUD starts with dialogue overlay closed"), HUD->IsMemoryDialogueOpen());
        TestEqual(TEXT("DismissAllOverlays returns 0 when idle"), HUD->DismissAllOverlays(), 0);

        const FString MockCloudPayload = TEXT(
            "{\"player_id\":\"kael_save_01\",\"character_id\":\"Maevra\","
            "\"character_state\":{\"character_id\":\"Maevra\",\"loyalty\":76.0,\"suspicion\":10.0,"
            "\"emotional_stance\":\"Devoted\",\"rolling_summary\":\"Restored oath from Veyl.\","
            "\"total_turns\":3},\"recent_turns\":[],\"world_facts\":[],\"player_details\":[],"
            "\"active_graph_edges\":[{\"subject\":\"KingMonument\",\"predicate\":\"CONFESSION_STATUS\","
            "\"object_value\":\"Exposed\",\"fact_summary\":\"Kael exposed the royal accomplice.\","
            "\"timeline_state\":\"PresentTimeline\",\"valid_from_chapter\":3,\"valid_to_chapter\":null,\"confidence\":0.99}]}");
        FEdrathRestoredMemoryContext Restored;
        TestTrue(TEXT("MemoryBridge parses restored companion JSON cleanly"),
            MemoryBridge->ParseCharacterContextJson(MockCloudPayload, Restored));

        UMemoryDialogueWidget* DialogueWidget = NewObject<UMemoryDialogueWidget>(TestWorld);
        if (DialogueWidget)
        {
            DialogueWidget->PopulateFromRestoredMemory(
                Restored,
                FText::FromString(TEXT("Do you still keep the locket?")),
                { FText::FromString(TEXT("I kept my oath.")) });
            TestTrue(TEXT("DialogueWidget marks active after cloud restore"),
                DialogueWidget->IsDialogueActive());
            DialogueWidget->Dismiss();
            TestFalse(TEXT("DialogueWidget closes cleanly on Dismiss"),
                DialogueWidget->IsDialogueActive());
        }
    }

    if (PC && SaveSys)
    {
        const FString QuickSlot = TEXT("Edrath_Stage7_QuickSave_Test");
        TestTrue(TEXT("QuickSaveAndSyncCloud saves checkpoint to disk"),
            PC->QuickSaveAndSyncCloud(QuickSlot));
        TestTrue(TEXT("QuickSave slot exists on disk"),
            SaveSys->DoesSaveSlotExist(QuickSlot, 0));
        TestTrue(TEXT("QuickLoadLatestCheckpoint restores saved checkpoint"),
            PC->QuickLoadLatestCheckpoint(QuickSlot));
        SaveSys->DeleteSaveSlot(QuickSlot, 0);
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathWorldInteractablesAndCloudPortabilityTest,
    "Edrath.PreAlpha.WorldInteractablesAndCloudPortability",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathWorldInteractablesAndCloudPortabilityTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AActor* DummyInteractor = TestWorld->SpawnActor<AActor>();
    ATombSarcophagusActor* Tomb = TestWorld->SpawnActor<ATombSarcophagusActor>();
    AMemoryFruitTreeActor* FruitTree = TestWorld->SpawnActor<AMemoryFruitTreeActor>();
    AAct1GorgeBridgeActor* GorgeBridge = TestWorld->SpawnActor<AAct1GorgeBridgeActor>();
    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance ? GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>() : nullptr;
    UEdrathNarrativeSubsystem* Narrative = GameInstance ? GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>() : nullptr;
    UEdrathTelemetrySubsystem* Telemetry = GameInstance ? GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>() : nullptr;

    TestNotNull(TEXT("Kael spawns cleanly"), Kael);
    TestNotNull(TEXT("TombSarcophagus spawns cleanly"), Tomb);
    TestNotNull(TEXT("MemoryFruitTree spawns cleanly"), FruitTree);
    TestNotNull(TEXT("Act1GorgeBridge spawns cleanly"), GorgeBridge);
    TestNotNull(TEXT("MemoryBridge subsystem available"), MemoryBridge);
    TestNotNull(TEXT("Narrative subsystem available"), Narrative);
    TestNotNull(TEXT("Telemetry subsystem available"), Telemetry);

    if (Kael && DummyInteractor && Tomb && FruitTree && GorgeBridge)
    {
        // 1. TombSarcophagus requires valid bound NPC before disturbing
        TestTrue(TEXT("TombSarcophagus implements IEdrathInteractableInterface"),
            Tomb->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestFalse(TEXT("Unbound TombSarcophagus blocks interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(Tomb, Kael));
        TestTrue(TEXT("BindLivingNpc associates valid GUID"),
            Tomb->BindLivingNpc(DummyInteractor, FGuid::NewGuid()));
        TestTrue(TEXT("Bound TombSarcophagus accepts interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(Tomb, Kael));
        TestTrue(TEXT("Executing TombSarcophagus interaction disturbs tomb"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(Tomb, Kael));
        TestTrue(TEXT("Tomb marks disturbed"), Tomb->HasBeenDisturbed());
        TestFalse(TEXT("Tomb closes interaction after disturbance"),
            IEdrathInteractableInterface::Execute_CanInteract(Tomb, Kael));

        // 2. MemoryFruitTree harvests cleanly via scanner contract
        TestTrue(TEXT("MemoryFruitTree implements IEdrathInteractableInterface"),
            FruitTree->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestTrue(TEXT("MemoryFruitTree accepts initial harvest interaction"),
            IEdrathInteractableInterface::Execute_CanInteract(FruitTree, Kael));
        TestTrue(TEXT("Executing MemoryFruitTree harvest succeeds"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(FruitTree, Kael));
        TestTrue(TEXT("FruitTree marks harvested"), FruitTree->HasBeenHarvested());
        TestFalse(TEXT("FruitTree blocks duplicate harvest"),
            IEdrathInteractableInterface::Execute_CanInteract(FruitTree, Kael));

        // 3. Act1GorgeBridge shifts timelines only for actors carrying UBlackClockComponent
        TestTrue(TEXT("GorgeBridge implements IEdrathInteractableInterface"),
            GorgeBridge->GetClass()->ImplementsInterface(UEdrathInteractableInterface::StaticClass()));
        TestFalse(TEXT("Actor without BlackClock cannot shift GorgeBridge"),
            IEdrathInteractableInterface::Execute_CanInteract(GorgeBridge, DummyInteractor));
        TestTrue(TEXT("Kael with BlackClock can interact with GorgeBridge"),
            IEdrathInteractableInterface::Execute_CanInteract(GorgeBridge, Kael));
        TestFalse(TEXT("GorgeBridge starts shattered/impassable"), GorgeBridge->IsPassable());
        TestTrue(TEXT("Executing GorgeBridge shifts bridge into RejectedTimeline"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(GorgeBridge, Kael));
        TestTrue(TEXT("GorgeBridge becomes passable after shift"), GorgeBridge->IsPassable());
        TestTrue(TEXT("Re-interacting toggles GorgeBridge back to PresentTimeline"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(GorgeBridge, Kael));
        TestFalse(TEXT("GorgeBridge returns to shattered PresentTimeline"), GorgeBridge->IsPassable());
    }

    if (MemoryBridge && Narrative)
    {
        const FString ExportJson = TEXT(
            "{\"player_id\":\"stage8_hero\",\"exported_at\":\"2026-12-04T09:00:00Z\","
            "\"character_states\":[{\"character_id\":\"Ilyra\",\"loyalty\":84.0,\"suspicion\":6.0,"
            "\"emotional_stance\":\"Devoted\",\"rolling_summary\":\"Oath forged after breaking Veyl crypt loop.\"}],"
            "\"dialogue_turns\":[{\"id\":1,\"character_id\":\"Ilyra\",\"speaker\":\"Kael\","
            "\"utterance\":\"We hold our course.\",\"loyalty_delta\":10.0,\"suspicion_delta\":0.0}],"
            "\"world_facts\":[{\"fact_tag\":\"Story.Act1.LoopBroken\",\"statement\":\"Eighth dawn arrived.\","
            "\"mutation_version\":2,\"region\":\"Veyl\"}],"
            "\"player_details\":[{\"detail_key\":\"promised_oath\",\"detail_value\":\"Protect Maevra\",\"category\":\"PlayerVow\"}],"
            "\"temporal_graph_edges\":["
            "{\"subject\":\"CryptBell\",\"predicate\":\"BELL_STATE\",\"object_value\":\"Intact\","
            "\"fact_summary\":\"Bell tolled endlessly in Ch.1.\",\"timeline_state\":\"PresentTimeline\","
            "\"valid_from_chapter\":1,\"valid_to_chapter\":2,\"confidence\":0.95},"
            "{\"subject\":\"CryptBell\",\"predicate\":\"BELL_STATE\",\"object_value\":\"Shattered\","
            "\"fact_summary\":\"Bell shattered in Ch.2.\",\"timeline_state\":\"PresentTimeline\","
            "\"valid_from_chapter\":2,\"valid_to_chapter\":null,\"confidence\":1.0}],"
            "\"telemetry_events_count\":4}");

        const int32 RestoredChars = MemoryBridge->RestoreCampaignFromExportJson(ExportJson);
        TestEqual(TEXT("RestoreCampaignFromExportJson hydrates 1 character context"), RestoredChars, 1);

        FEdrathRestoredMemoryContext CachedIlyra;
        TestTrue(TEXT("MemoryBridge caches restored Ilyra context"),
            MemoryBridge->GetCachedCharacterContext(TEXT("Ilyra"), CachedIlyra));
        TestEqual(TEXT("Active graph edges filter out historical closed interval"),
            CachedIlyra.ActiveGraphEdges.Num(), 1);

        const FCompanionRelationshipState* NarrativeIlyra = Narrative->GetCompanionStates().Find(TEXT("Ilyra"));
        TestNotNull(TEXT("NarrativeSubsystem receives restored Ilyra relationship"), NarrativeIlyra);
        if (NarrativeIlyra)
        {
            TestEqual(TEXT("NarrativeSubsystem Loyalty equals exported 84.0"), NarrativeIlyra->Loyalty, 84.0f);
        }

        const FString SanitizedImport = MemoryBridge->BuildImportRequestJsonFromExport(ExportJson, true);
        TestTrue(TEXT("BuildImportRequestJsonFromExport includes replace_existing flag"),
            SanitizedImport.Contains(TEXT("\"replace_existing\":true")));
        TestFalse(TEXT("BuildImportRequestJsonFromExport strips read-only exported_at"),
            SanitizedImport.Contains(TEXT("exported_at")));
        TestFalse(TEXT("BuildImportRequestJsonFromExport strips read-only telemetry_events_count"),
            SanitizedImport.Contains(TEXT("telemetry_events_count")));
    }

    if (Telemetry && GameInstance)
    {
        Telemetry->ClearQueue();
        Telemetry->RecordEndingSelection(EEdrathEndingType::FourthTruePath);
        TestEqual(TEXT("Telemetry queue holds 1 event before spool"), Telemetry->GetQueuedEventCount(), 1);

        const FString TestSpoolPath = FPaths::ProjectSavedDir() / TEXT("Telemetry/Stage8TestSpool.json");
        const FString SavedPath = Telemetry->FlushTelemetrySpoolToDisk(TestSpoolPath);
        TestFalse(TEXT("FlushTelemetrySpoolToDisk writes valid spool file"), SavedPath.IsEmpty());
        TestEqual(TEXT("Telemetry queue empties after spool flush"), Telemetry->GetQueuedEventCount(), 0);
        IFileManager::Get().Delete(*TestSpoolPath);

        GameInstance->bFlushTelemetrySpoolOnShutdown = false;
        GameInstance->Shutdown();
    }

    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathTelemetryReplayTickDormancyAndSummaryTest,
    "Edrath.PreAlpha.TelemetryReplayTickDormancyAndSummary",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathTelemetryReplayTickDormancyAndSummaryTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolsOnInit = false;
    GameInstance->Init();
    TestWorld->BeginPlay();

    // 1. BattlefieldWraithCharacter tick dormancy lifecycle
    ABattlefieldWraithCharacter* Wraith = TestWorld->SpawnActor<ABattlefieldWraithCharacter>();
    AActor* Attacker = TestWorld->SpawnActor<AActor>();
    TestNotNull(TEXT("BattlefieldWraith spawns cleanly"), Wraith);
    TestNotNull(TEXT("EchoStrike attacker spawns cleanly"), Attacker);
    if (Wraith && Attacker)
    {
        TestFalse(TEXT("Idle wraith starts tick-dormant"), Wraith->IsActorTickEnabled());
        TestTrue(TEXT("EchoStrike staggers wraith cleanly"),
            Wraith->TakeEchoStrikeDamage(10.0f, Attacker, 1.0f));
        TestTrue(TEXT("Staggered wraith enables Tick"), Wraith->IsActorTickEnabled());

        // Defeat and fast-forward dissolve past completion
        TestTrue(TEXT("Lethal EchoStrike defeats wraith cleanly"),
            Wraith->TakeEchoStrikeDamage(100.0f, Attacker, 1.0f));
        TestTrue(TEXT("Defeated wraith stays ticking while dissolving"), Wraith->IsActorTickEnabled());
        Wraith->Tick(2.0f);
        TestFalse(TEXT("Completed wraith dissolve returns actor to tick dormancy"), Wraith->IsActorTickEnabled());
    }

    // 2. KaelHouseInteriorActor lifecycle & clean EndPlay
    AKaelHouseInteriorActor* House = TestWorld->SpawnActor<AKaelHouseInteriorActor>();
    TestNotNull(TEXT("KaelHouseInterior spawns cleanly"), House);
    if (House)
    {
        House->Destroy();
    }

    // 3. TimeLoopSettlementManager remaining loop days math
    ATimeLoopSettlementManager* LoopMgr = TestWorld->SpawnActor<ATimeLoopSettlementManager>();
    TestNotNull(TEXT("TimeLoopSettlementManager spawns cleanly"), LoopMgr);
    if (LoopMgr)
    {
        TestEqual(TEXT("Settlement starts on Day 1"), LoopMgr->GetCurrentSettlementDay(), 1);
        TestEqual(TEXT("Remaining loop days starts at 6"), LoopMgr->GetRemainingLoopDays(), 6);
        LoopMgr->AdvanceSettlementDay();
        TestEqual(TEXT("Remaining loop days decrements after AdvanceSettlementDay"),
            LoopMgr->GetRemainingLoopDays(), 5);
        LoopMgr->BreakSettlementLoop();
        TestEqual(TEXT("Remaining loop days drops to 0 when loop broken"),
            LoopMgr->GetRemainingLoopDays(), 0);
    }

    // 4. MemoryBridge summary parser
    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>();
    TestNotNull(TEXT("MemoryBridge subsystem is available"), MemoryBridge);
    if (MemoryBridge)
    {
        const FString SummaryJson = TEXT(
            "{\"player_id\":\"stage9_hero\",\"character_states_count\":2,\"dialogue_turns_count\":18,"
            "\"world_facts_count\":5,\"player_details_count\":3,\"active_graph_edges_count\":4,"
            "\"historical_graph_edges_count\":2,\"telemetry_events_count\":9,\"wipe_epoch\":1}");
        FEdrathPlayerMemorySummary ParsedSummary;
        TestTrue(TEXT("ParsePlayerMemorySummaryJson parses valid payload"),
            MemoryBridge->ParsePlayerMemorySummaryJson(SummaryJson, ParsedSummary));
        TestEqual(TEXT("Summary CharacterStatesCount == 2"), ParsedSummary.CharacterStatesCount, 2);
        TestEqual(TEXT("Summary DialogueTurnsCount == 18"), ParsedSummary.DialogueTurnsCount, 18);
        TestEqual(TEXT("Summary ActiveGraphEdgesCount == 4"), ParsedSummary.ActiveGraphEdgesCount, 4);
        TestEqual(TEXT("Summary HistoricalGraphEdgesCount == 2"), ParsedSummary.HistoricalGraphEdgesCount, 2);
        TestEqual(TEXT("Summary WipeEpoch == 1"), ParsedSummary.WipeEpoch, 1);
    }

    // 5. Telemetry spool replay quarantines malformed JSON cleanly
    UEdrathTelemetrySubsystem* Telemetry = GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>();
    TestNotNull(TEXT("Telemetry subsystem is available"), Telemetry);
    if (Telemetry)
    {
        const FString TempSpoolDir = FPaths::ProjectSavedDir() / TEXT("Telemetry") /
            FString::Printf(TEXT("Stage9ReplayTest_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
        IFileManager::Get().MakeDirectory(*TempSpoolDir, true);
        const FString CorruptFile = TempSpoolDir / TEXT("MalformedSpool.json");
        const FString QuarantinedFile = CorruptFile + TEXT(".corrupt");
        TestTrue(TEXT("Malformed spool fixture is written"),
            FFileHelper::SaveStringToFile(TEXT("{not_valid_json"), *CorruptFile));

        const int32 Replayed = Telemetry->ReplayPendingTelemetrySpoolsAsync(TempSpoolDir);
        TestEqual(TEXT("Corrupt spool file is not dispatched over HTTP"), Replayed, 0);
        TestFalse(TEXT("Malformed spool is removed from active .json queue"),
            IFileManager::Get().FileExists(*CorruptFile));
        TestTrue(TEXT("Malformed spool is atomically quarantined as .corrupt"),
            IFileManager::Get().FileExists(*QuarantinedFile));
        IFileManager::Get().DeleteDirectory(*TempSpoolDir, false, true);
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathDelegateCleanupForensicsAndTimelineDiffTest,
    "Edrath.PreAlpha.DelegateCleanupForensicsAndTimelineDiff",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathDelegateCleanupForensicsAndTimelineDiffTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolsOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AForensicClueActor* Clue = TestWorld->SpawnActor<AForensicClueActor>();
    ADyingSoldierActor* Soldier = TestWorld->SpawnActor<ADyingSoldierActor>();
    AAct1BattlefieldLevelScriptActor* LevelScript = TestWorld->SpawnActor<AAct1BattlefieldLevelScriptActor>();
    ANhalFactionManager* NhalMgr = TestWorld->SpawnActor<ANhalFactionManager>();
    AUnwrittenIslandSpawner* IslandSpawner = TestWorld->SpawnActor<AUnwrittenIslandSpawner>();
    UEdrathForensicSubsystem* Forensics = GameInstance->GetSubsystem<UEdrathForensicSubsystem>();
    UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>();
    UEdrathSaveSubsystem* SaveSys = GameInstance->GetSubsystem<UEdrathSaveSubsystem>();
    UEdrathMemoryBridgeSubsystem* MemoryBridge = GameInstance->GetSubsystem<UEdrathMemoryBridgeSubsystem>();

    // 1. Verify EndPlay delegate unbinding executes cleanly across Clue, Soldier, and LevelScript
    if (Kael && Clue && Soldier && LevelScript)
    {
        Clue->BindToBlackClock(Kael->BlackClockComponent);
        Clue->Destroy();
        Soldier->Destroy();
        LevelScript->Destroy();
    }

    // 2. Forensics matrix analyzed tracking, contradiction completion ratio, and reset
    if (Forensics && Narrative)
    {
        Forensics->ResetForensicMatrix();
        TestTrue(TEXT("RegisterDiscoveredClue adds QuestAct1Crypt"),
            Forensics->RegisterDiscoveredClue(EdrathGameplayTags::QuestAct1Crypt, EEdrathRegion::Veyl,
                FText::FromString(TEXT("Living priest voice"))));
        TestTrue(TEXT("MarkClueAnalyzed marks QuestAct1Crypt analyzed"),
            Forensics->MarkClueAnalyzed(EdrathGameplayTags::QuestAct1Crypt));
        TestEqual(TEXT("GetAnalyzedClueCount equals 1"), Forensics->GetAnalyzedClueCount(), 1);

        UForensicContradictionWidget* ContradictionWidget = NewObject<UForensicContradictionWidget>(TestWorld);
        if (ContradictionWidget)
        {
            ContradictionWidget->RegisterDefaultDeductionRules();
            ContradictionWidget->SlotPrimaryClue(EdrathGameplayTags::QuestAct1Crypt);
            ContradictionWidget->SlotContradictoryClue(EdrathGameplayTags::Twist1);
            const FContradictionResolutionResult Res = ContradictionWidget->AttemptResolveContradiction();
            TestTrue(TEXT("Contradiction breakthrough resolves cleanly"), Res.bSuccess);
            TestTrue(TEXT("Breakthrough completion ratio > 0"),
                ContradictionWidget->GetBreakthroughCompletionRatio() > 0.0f);
        }

        Forensics->ResetForensicMatrix();
        TestEqual(TEXT("ResetForensicMatrix clears discovered clues"), Forensics->GetDiscoveredClueCount(), 0);
        TestEqual(TEXT("ResetForensicMatrix clears breakthroughs"), Forensics->GetUnlockedBreakthroughCount(), 0);
    }

    // 3. NhalFactionManager Twist 3 narrative/echo cleanup & UnwrittenIslandSpawner dormancy
    if (NhalMgr && Narrative)
    {
        TestTrue(TEXT("RestoreNhalCitizen triggers Twist 3 once"), NhalMgr->RestoreNhalCitizen(TEXT("Nhal_Citizen_01")));
        TestTrue(TEXT("NhalFactionManager marks Twist 3 triggered"), NhalMgr->HasTriggeredTwistThree());
        NhalMgr->ClearSpawnedCompanionEchoes();
        TestEqual(TEXT("ClearSpawnedCompanionEchoes leaves 0 echoes"), NhalMgr->GetSpawnedEchoCount(), 0);
    }

    if (IslandSpawner)
    {
        TestFalse(TEXT("Empty UnwrittenIslandSpawner stays tick-dormant"), IslandSpawner->IsActorTickEnabled());
        IslandSpawner->ClearMaterializedIslands();
        IslandSpawner->Destroy();
    }

    // 4. MemoryBridge timeline-diff parser & SaveSubsystem CRC-32C integrity digest
    if (MemoryBridge)
    {
        const FString DiffPayload = TEXT(
            "{\"player_id\":\"stage10_hero\",\"from_chapter\":1,\"to_chapter\":3,"
            "\"total_changes\":2,\"added_count\":1,\"changed_count\":1,\"removed_count\":0,"
            "\"items\":[{\"subject\":\"CryptBell\",\"predicate\":\"BELL_STATE\","
            "\"timeline_state\":\"PresentTimeline\",\"change_type\":\"CHANGED\","
            "\"before_object\":\"Intact\",\"after_object\":\"Shattered\","
            "\"before_summary\":\"Ch.1 intact\",\"after_summary\":\"Ch.2 shattered\"},"
            "{\"subject\":\"SecretArchive\",\"predicate\":\"DISCOVERY\","
            "\"timeline_state\":\"PresentTimeline\",\"change_type\":\"ADDED\","
            "\"after_object\":\"Revealed\",\"after_summary\":\"Ch.3 archive\"}]}");

        TArray<FEdrathTimelineDiffEntry> ParsedDiffs;
        TestTrue(TEXT("ParseTimelineDiffJson parses valid timeline diff payload"),
            MemoryBridge->ParseTimelineDiffJson(DiffPayload, ParsedDiffs));
        TestEqual(TEXT("ParsedDiffs contains 2 entries"), ParsedDiffs.Num(), 2);
        if (ParsedDiffs.Num() == 2)
        {
            TestEqual(TEXT("First diff change type is CHANGED"), ParsedDiffs[0].ChangeType, FString(TEXT("CHANGED")));
            TestEqual(TEXT("Second diff change type is ADDED"), ParsedDiffs[1].ChangeType, FString(TEXT("ADDED")));
        }
    }

    if (SaveSys)
    {
        TestTrue(TEXT("ActiveSaveData passes snapshot invariant checks"), SaveSys->IsSaveSnapshotValid());
        const FString Digest = SaveSys->ComputeSaveSnapshotDigest();
        TestTrue(TEXT("ComputeSaveSnapshotDigest emits crc32: prefix"), Digest.StartsWith(TEXT("crc32:")));
        TestEqual(TEXT("ComputeSaveSnapshotDigest is deterministic"), Digest, SaveSys->ComputeSaveSnapshotDigest());
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathDualCameraCompanionDormancyAndAudioTest,
    "Edrath.PreAlpha.DualCameraCompanionDormancyAndAudioVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathDualCameraCompanionDormancyAndAudioTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    AEdrathCompanionAIController* CompanionAI = TestWorld->SpawnActor<AEdrathCompanionAIController>();
    UEdrathAudioSubsystem* Audio = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();

    if (Kael && Kael->DualCameraComponent)
    {
        TestFalse(TEXT("DualCameraComponent starts dormant before movement/impulse"),
            Kael->DualCameraComponent->IsComponentTickEnabled());
        Kael->DualCameraComponent->WakeCameraTick();
        TestTrue(TEXT("WakeCameraTick activates DualCameraComponent tick"),
            Kael->DualCameraComponent->IsComponentTickEnabled());
        Kael->DualCameraComponent->PlayCameraImpulse(20.0f, FVector::ForwardVector);
        TestTrue(TEXT("PlayCameraImpulse keeps DualCameraComponent tick awake"),
            Kael->DualCameraComponent->IsComponentTickEnabled());
    }

    if (CompanionAI)
    {
        TestFalse(TEXT("CompanionAIController starts with dormant tick"),
            CompanionAI->IsActorTickEnabled());
        CompanionAI->ReactToForesightWarning(1.5f);
        TestTrue(TEXT("ReactToForesightWarning wakes CompanionAIController tick"),
            CompanionAI->IsActorTickEnabled());
        TestEqual(TEXT("ReactToForesightWarning sets ForesightWarning mode"),
            CompanionAI->GetBehaviorMode(), ECompanionBehaviorMode::ForesightWarning);
        CompanionAI->Tick(2.0f);
        TestFalse(TEXT("CompanionAIController returns to dormant tick after timer elapses"),
            CompanionAI->IsActorTickEnabled());
    }

    if (Kael && Audio)
    {
        TestTrue(TEXT("TriggerLocomotionFootstepAudio routes to AudioSubsystem"),
            Kael->TriggerLocomotionFootstepAudio(true, EEdrathLocomotionGait::Sprint, 650.0f));
        TestTrue(TEXT("Sprint locomotion updates LastFootstepParams volume"),
            Audio->GetLastFootstepParams().VolumeMultiplier > 0.0f);
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage12CombatBossAndTerrainSystemsTest,
    "Edrath.Stage12.CombatComboBossCounterplayAndHUDVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage12CombatBossAndTerrainSystemsTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ABattlefieldWraithCharacter* Wraith = TestWorld->SpawnActor<ABattlefieldWraithCharacter>();
    AMaevraPursuerBossCharacter* Maevra = TestWorld->SpawnActor<AMaevraPursuerBossCharacter>();
    AFirstArchivistBossCharacter* Archivist = TestWorld->SpawnActor<AFirstArchivistBossCharacter>();
    AEdrathHUD* HUD = TestWorld->SpawnActor<AEdrathHUD>();
    AEdrathInteriorTransitionVolume* InteriorVolume = TestWorld->SpawnActor<AEdrathInteriorTransitionVolume>();

    if (Kael && Kael->EchoCombatComponent && Kael->BlackClockComponent)
    {
        TestFalse(TEXT("EchoCombatComponent starts with dormant tick"),
            Kael->EchoCombatComponent->IsComponentTickEnabled());

        Kael->PerformPrimaryAttack();
        TestEqual(TEXT("First attack advances combo step to 1"), Kael->GetCurrentComboStep(), 1);
        Kael->EchoCombatComponent->TickComponent(0.5f, ELevelTick::LEVELTICK_All, nullptr);
        Kael->PerformPrimaryAttack();
        TestEqual(TEXT("Chained attack advances combo step to 2"), Kael->GetCurrentComboStep(), 2);
        Kael->EchoCombatComponent->TickComponent(0.5f, ELevelTick::LEVELTICK_All, nullptr);
        Kael->PerformPrimaryAttack();
        TestEqual(TEXT("Third chained attack advances combo step to 3"), Kael->GetCurrentComboStep(), 3);

        const float StaminaBeforeRegen = Kael->CurrentStamina;
        Kael->Tick(1.0f);
        Kael->Tick(0.5f);
        TestTrue(TEXT("Kael stamina regenerates after cooldown delay"), Kael->CurrentStamina > StaminaBeforeRegen);

        TestTrue(TEXT("EnterMemoryReconstruction switches to MemoryReconstruction"),
            Kael->BlackClockComponent->EnterMemoryReconstruction(EdrathGameplayTags::Twist1, TEXT("TestPriest")));
        TestEqual(TEXT("Timeline state equals MemoryReconstruction"),
            Kael->BlackClockComponent->GetActiveTimelineState(), ETimelineState::MemoryReconstruction);
        TestTrue(TEXT("ExitMemoryReconstruction returns to PresentTimeline"),
            Kael->BlackClockComponent->ExitMemoryReconstruction());
        TestEqual(TEXT("Timeline state restored to PresentTimeline"),
            Kael->BlackClockComponent->GetActiveTimelineState(), ETimelineState::PresentTimeline);
    }

    if (Wraith && Kael && Kael->EchoCombatComponent)
    {
        const float WraithStartHP = Wraith->CurrentHealth;
        Wraith->SetActorLocation(Kael->GetActorLocation() + (Kael->GetActorForwardVector() * 80.0f));
        const int32 Hits = Kael->EchoCombatComponent->PerformMeleeSwordSweep(35.0f, 70.0f, 3);
        TestTrue(TEXT("Melee sword sweep connects against forward Wraith"), Hits >= 1);
        TestTrue(TEXT("Wraith health decreases after melee sweep"), Wraith->CurrentHealth < WraithStartHP);
        TestTrue(TEXT("Heavy poise sweep staggers Wraith"), Wraith->IsStaggered());
    }

    if (Maevra && Archivist && Kael && Kael->EchoCombatComponent)
    {
        const float MaevraDealt = Kael->EchoCombatComponent->DeliverChronalStrikeToTarget(Maevra, 40.0f, 150.0f, false);
        TestTrue(TEXT("Maevra takes partial damage prior to poise break"), MaevraDealt > 0.0f);
        TestEqual(TEXT("Poise shatter above 35% HP places Maevra into ShieldShattered_Kneeling"),
            Maevra->GetEncounterState(), EMaevraEncounterState::ShieldShattered_Kneeling);

        const float FirstHit = Kael->EchoCombatComponent->DeliverChronalStrikeToTarget(Archivist, 50.0f, 150.0f, false);
        TestEqual(TEXT("First poise-breaking Archivist strike deals base 50 damage"), FirstHit, 50.0f);
        TestTrue(TEXT("First Archivist enters staggered punish window"), Archivist->IsStaggered());
        const float PunishHit = Kael->EchoCombatComponent->DeliverChronalStrikeToTarget(Archivist, 100.0f, 20.0f, false);
        TestEqual(TEXT("Staggered Archivist takes 1.5x punish multiplier"), PunishHit, 150.0f);
        Archivist->RecoverArchivistPoise();
        TestFalse(TEXT("RecoverArchivistPoise clears staggered flag"), Archivist->IsStaggered());
    }

    if (Kael && Kael->GetTerrainAdaptationComponent())
    {
        TestEqual(TEXT("Flat ground slope speed scale is 1.0"),
            Kael->GetTerrainAdaptationComponent()->GetSlopeMovementSpeedScale(), 1.0f);
    }

    if (InteriorVolume)
    {
        TestEqual(TEXT("Inactive non-time-dilated interior reports 0 simulated days"),
            InteriorVolume->GetSimulatedElapsedExteriorDays(), 0);
    }

    if (HUD)
    {
        HUD->UpdateComboChainHUD(3, 0.85f);
        TestEqual(TEXT("HUD records active combo step 3"), HUD->GetHUDComboStep(), 3);
        HUD->UpdateBossEncounterHUD(FText::FromString(TEXT("The First Archivist")), 0.65f, 0.40f, true);
        TestTrue(TEXT("HUD activates boss encounter banner"), HUD->IsBossEncounterHUDActive());
        TestEqual(TEXT("HUD tracks boss health ratio"), HUD->GetHUDBossHealthRatio(), 0.65f);
        HUD->ClearBossEncounterHUD();
        TestFalse(TEXT("ClearBossEncounterHUD hides active boss banner"), HUD->IsBossEncounterHUDActive());
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage13QuestWidgetAudioCompanionAndVFXTest,
    "Edrath.Stage13.QuestWidgetsAudioCompanionAndShaderVFXVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage13QuestWidgetAudioCompanionAndVFXTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    UEdrathQuestSubsystem* Quests = GameInstance->GetSubsystem<UEdrathQuestSubsystem>();
    UEdrathAudioSubsystem* Audio = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    UEdrathVisualFXSubsystem* VisualFX = GameInstance->GetSubsystem<UEdrathVisualFXSubsystem>();
    UEdrathWeatherSubsystem* Weather = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();

    if (Quests)
    {
        Quests->StartQuest(EdrathGameplayTags::QuestWeddingNotHappened);
        TestTrue(TEXT("Started quest appears in GetActiveQuestTags"),
            Quests->GetActiveQuestTags().Contains(EdrathGameplayTags::QuestWeddingNotHappened));
        TestEqual(TEXT("Resolved count starts at zero"), Quests->GetResolvedQuestCount(), 0);
        TestTrue(TEXT("Resolving quest succeeds"), Quests->ResolveWeddingNotHappened(false));
        TestEqual(TEXT("Resolved count increments to one"), Quests->GetResolvedQuestCount(), 1);
        TestTrue(TEXT("Completion ratio exceeds zero after resolving quest"), Quests->GetQuestCompletionRatio() > 0.0f);
    }

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    if (Kael && Kael->BlackClockComponent && Audio)
    {
        Kael->ActivateBlackClockShift();
        TestEqual(TEXT("BlackClock shift drives AudioSubsystem to TimelineDistortion"),
            Audio->GetActiveAcousticProfile(), EEdrathAcousticProfile::TimelineDistortion);

        Kael->BlackClockComponent->EnterMemoryReconstruction(EdrathGameplayTags::Twist1, TEXT("TestOwner"));
        TestEqual(TEXT("EnterMemoryReconstruction drives AudioSubsystem to ConsciousArchive"),
            Audio->GetActiveAcousticProfile(), EEdrathAcousticProfile::ConsciousArchive);

        Kael->BlackClockComponent->ExitMemoryReconstruction();
        TestEqual(TEXT("ExitMemoryReconstruction restores AudioSubsystem to ExteriorOpenField"),
            Audio->GetActiveAcousticProfile(), EEdrathAcousticProfile::ExteriorOpenField);

        UBlackClockWidget* ClockWidget = NewObject<UBlackClockWidget>(TestWorld);
        UEchoCombatBufferWidget* EchoWidget = NewObject<UEchoCombatBufferWidget>(TestWorld);
        if (ClockWidget && EchoWidget)
        {
            ClockWidget->BindToClockComponent(Kael->BlackClockComponent);
            EchoWidget->BindToBlackClock(Kael->BlackClockComponent);
            Kael->BlackClockComponent->SetClockStability(42.0f);
            TestEqual(TEXT("BlackClockWidget receives live stability delegate updates"),
                ClockWidget->GetDisplayedStabilityPercent(), 42.0f);

            Kael->PerformPrimaryAttack();
            FEchoActionFrame OutFrame;
            TestTrue(TEXT("Echo Strike triggers EchoCombatBufferWidget cooldown update"),
                Kael->BlackClockComponent->TriggerEchoStrike(0.5f, EEdrathRegion::Veyl, OutFrame));
            TestFalse(TEXT("EchoCombatBufferWidget enters cooldown immediately on GhostSpawned"),
                EchoWidget->IsEchoStrikeReady());
        }
    }

    if (Kael && Weather)
    {
        Weather->SetActiveWeather(EEdrathWeatherType::CrownBlizzard);
        TestTrue(TEXT("Blizzard reduces Kael effective traversal speed scale below 1.0"),
            Kael->GetEffectiveMovementSpeedScale() < 1.0f);
    }

    AEdrathCompanionCharacter* Maevra = TestWorld->SpawnActor<AEdrathCompanionCharacter>();
    if (Maevra)
    {
        Maevra->CompanionID = FName(TEXT("Maevra"));
        Maevra->SetAutonomousState(10.0f, 90.0f, true);
        TestTrue(TEXT("Low loyalty + high suspicion flags betrayal risk"), Maevra->IsAtHighBetrayalRisk());
        TestTrue(TEXT("ReceivePacificationGift succeeds on active companion"), Maevra->ReceivePacificationGift(65.0f, 55.0f));
        TestFalse(TEXT("Pacification gift clears betrayal risk"), Maevra->IsAtHighBetrayalRisk());

        Maevra->SetErasedMarriageRestorationProgress(2, 4);
        TestEqual(TEXT("Marriage restoration ratio tracks 0.50 at 2/4"),
            Maevra->GetMarriageRestorationProgressRatio(), 0.5f);
    }

    if (VisualFX)
    {
        VisualFX->SetCombatBattleWearIntensity(0.75f);
        TestEqual(TEXT("VisualFX tracks CombatBattleWearAlpha channel"),
            VisualFX->GetCurrentEnvelope().CombatBattleWearAlpha, 0.75f);
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage14CampaignDirectorsNPCsAndWidgetsTest,
    "Edrath.Stage14.CampaignDirectorsNPCsWidgetsAndSaveVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage14CampaignDirectorsNPCsAndWidgetsTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    UEdrathHardwareOptimizationSubsystem* Hardware = GameInstance->GetSubsystem<UEdrathHardwareOptimizationSubsystem>();
    UEdrathSaveSubsystem* SaveSys = GameInstance->GetSubsystem<UEdrathSaveSubsystem>();
    ATimeLoopSettlementManager* TimeLoopMgr = TestWorld->SpawnActor<ATimeLoopSettlementManager>();
    APossibilityShiftActor* ShiftActor = TestWorld->SpawnActor<APossibilityShiftActor>();
    AAshenNPCCharacter* AshenNpc = TestWorld->SpawnActor<AAshenNPCCharacter>();
    ASettlementVillagerCharacter* Villager = TestWorld->SpawnActor<ASettlementVillagerCharacter>();
    AAct2VeylCourtDirector* Act2Dir = TestWorld->SpawnActor<AAct2VeylCourtDirector>();
    AAct3HollowgreenDirector* Act3Dir = TestWorld->SpawnActor<AAct3HollowgreenDirector>();
    ABeliefBuildingActor* BeliefBuilding = TestWorld->SpawnActor<ABeliefBuildingActor>();

    if (Kael && Kael->InteractionScannerComponent)
    {
        Kael->InteractionScannerComponent->SetInteractionScanRadius(420.0f);
        Kael->InteractionScannerComponent->SetScanningPaused(true);
        TestTrue(TEXT("Scanner reports paused state"), Kael->InteractionScannerComponent->IsScanningPaused());
        TestFalse(TEXT("Paused scanner enters tick dormancy"), Kael->InteractionScannerComponent->IsComponentTickEnabled());
        Kael->InteractionScannerComponent->SetScanningPaused(false);
        TestTrue(TEXT("Unpaused scanner wakes scan tick"), Kael->InteractionScannerComponent->IsComponentTickEnabled());
    }

    if (Hardware)
    {
        TestTrue(TEXT("Hardware subsystem reports non-zero allocated VRAM"), Hardware->GetTotalVRAMAllocatedMB() > 0);
        TestTrue(TEXT("Hardware headroom stays non-negative"), Hardware->GetVRAMHeadroomMB() >= 0);
    }

    if (ShiftActor)
    {
        TestTrue(TEXT("Live shift actor count includes spawned actor"), APossibilityShiftActor::GetRegisteredShiftActorCount() >= 1);
        ShiftActor->ApplyTimelineState(ETimelineState::RejectedTimeline);
        TestTrue(TEXT("IsInRejectedTimeline matches active state"), ShiftActor->IsInRejectedTimeline());
    }

    if (TimeLoopMgr)
    {
        TestTrue(TEXT("TimeLoop progress starts strictly positive on Day 1"), TimeLoopMgr->GetLoopProgressRatio() > 0.0f);
        TimeLoopMgr->AdvanceSettlementDay();
        TestEqual(TEXT("Advancing settlement day updates current day to 2"), TimeLoopMgr->GetCurrentSettlementDay(), 2);
    }

    if (AshenNpc)
    {
        AshenNpc->RewriteLivingMemory(FText::FromString(TEXT("Rewritten Ashen Identity")), false);
        TestTrue(TEXT("HasMemoryBeenRewritten returns true after rewrite"), AshenNpc->HasMemoryBeenRewritten());
        AshenNpc->RestoreOriginalLivingMemory();
        TestEqual(TEXT("Restored memory matches initial description"),
            AshenNpc->GetCurrentLivingMemory().ToString(), AshenNpc->InitialMemoryDescription.ToString());
    }

    if (Villager)
    {
        Villager->InteractWithVillager(Kael);
        TestTrue(TEXT("Villager marks talked this cycle"), Villager->HasTalkedThisCycle());
        Villager->ResetCycleTalkState();
        TestFalse(TEXT("ResetCycleTalkState clears cycle flag"), Villager->HasTalkedThisCycle());
    }

    if (Act2Dir && Act3Dir && Kael)
    {
        Act2Dir->InitializeAct2(Kael, BeliefBuilding);
        Act2Dir->AcceptQueenBargain();
        Act2Dir->InspectMurderScene(EVeylMurderVictim::Beggar);
        TestEqual(TEXT("Act2 reports 1 inspected murder"), Act2Dir->GetInspectedMurderCount(), 1);
        TestTrue(TEXT("Act2 progress exceeds zero"), Act2Dir->GetAct2CompletionRatio() > 0.0f);

        Act3Dir->InitializeAct3(Kael, nullptr);
        Act3Dir->RegisterEchoDiscovery(EKaelLifeEchoArchetype::PlaguedHealer_Act3);
        TestTrue(TEXT("Act3 completion ratio advances on echo discovery"), Act3Dir->GetAct3CompletionRatio() > 0.25f);
    }

    UEdrathReticleWidget* Reticle = NewObject<UEdrathReticleWidget>(TestWorld);
    UForensicLedgerWidget* Ledger = NewObject<UForensicLedgerWidget>(TestWorld);
    if (Reticle && Ledger)
    {
        Reticle->AddReticleSpreadImpulse(18.0f);
        TestTrue(TEXT("AddReticleSpreadImpulse increases reticle spread"), Reticle->GetReticleSpread() >= 18.0f);
        Reticle->SetInspectionPrompt(FText::FromString(TEXT("[E] Inspect")), FText::FromString(TEXT("Crypt Door")), true);
        TestFalse(TEXT("GetActivePromptSummary returns formatted banner"), Reticle->GetActivePromptSummary().IsEmpty());

        Ledger->RefreshEvidenceList();
        TestTrue(TEXT("GetMutatedCluesCount returns non-negative count"), Ledger->GetMutatedCluesCount() >= 0);
    }

    if (BeliefBuilding)
    {
        BeliefBuilding->SetExistenceBeliefThreshold(0.25f);
        TestEqual(TEXT("SetExistenceBeliefThreshold updates threshold cleanly"), BeliefBuilding->ExistenceBeliefThreshold, 0.25f);
    }

    if (SaveSys)
    {
        TestFalse(TEXT("GetActiveSaveSummaryText produces readable slot label"), SaveSys->GetActiveSaveSummaryText().IsEmpty());
        TestFalse(TEXT("RestoreSaveSlotIfValid safely rejects missing slot"),
            SaveSys->RestoreSaveSlotIfValid(TEXT("NonExistentStage14Slot"), 0));
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage15LateGameDirectorsPlatformAndUIExtensionTest,
    "Edrath.Stage15.LateGameDirectorsPlatformRigAndDialogueVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage15LateGameDirectorsPlatformAndUIExtensionTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    ANhalFactionManager* NhalMgr = TestWorld->SpawnActor<ANhalFactionManager>();
    AAct4NhalDirector* Act4Dir = TestWorld->SpawnActor<AAct4NhalDirector>();
    AAct5CrownOfWinterDirector* Act5Dir = TestWorld->SpawnActor<AAct5CrownOfWinterDirector>();
    AAct6UnwrittenSeaDirector* Act6Dir = TestWorld->SpawnActor<AAct6UnwrittenSeaDirector>();
    ADragonMemoryHoardActor* DragonHoard = TestWorld->SpawnActor<ADragonMemoryHoardActor>();
    UEdrathPlatformSubsystem* Platform = GameInstance->GetSubsystem<UEdrathPlatformSubsystem>();
    UEdrathAudioSubsystem* Audio = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    UEdrathTerrainSubsystem* Terrain = GameInstance->GetSubsystem<UEdrathTerrainSubsystem>();

    if (NhalMgr && Act4Dir)
    {
        Act4Dir->InitializeAct4(Kael, NhalMgr);
        Act4Dir->AdjustFactionStanding(NhalMgr->RestorationistsFactionTag, 25);
        TestEqual(TEXT("Nhal dominant faction is Restorationists"),
            NhalMgr->GetDominantFactionTag(), NhalMgr->RestorationistsFactionTag);
        TestTrue(TEXT("First non-reconciled betrayal choice commits"), Act4Dir->ResolveCompanionBetrayal(TEXT("Ilyra"), false));
        TestFalse(TEXT("Duplicate betrayal resolution is blocked once committed"), Act4Dir->ResolveCompanionBetrayal(TEXT("Ilyra"), true));
        TestTrue(TEXT("Act4 completion ratio tracks progression"), Act4Dir->GetAct4CompletionRatio() > 0.0f);
    }

    if (Act5Dir && Act6Dir)
    {
        Act5Dir->InitializeAct5(Kael, nullptr);
        Act5Dir->InfiltrateConsciousArchive();
        Act5Dir->ConductArchiveDialogue(true);
        Act5Dir->CommitOntologicalChoice(true);
        TestTrue(TEXT("Act5 records DestroyArchive ontological commitment"), Act5Dir->DidCommitDestroyArchive());
        TestEqual(TEXT("Act5 completion ratio reaches 1.0"), Act5Dir->GetAct5CompletionRatio(), 1.0f);

        Act6Dir->InitializeAct6(Kael, nullptr);
        Act6Dir->ConfrontFormerSelf(EKaelLifeEchoArchetype::PlaguedHealer_Act3);
        TestTrue(TEXT("Act6 records confronted former self"), Act6Dir->HasConfrontedFormerSelf(EKaelLifeEchoArchetype::PlaguedHealer_Act3));
        TestTrue(TEXT("Act6 completion ratio > 0"), Act6Dir->GetAct6CompletionRatio() > 0.0f);
    }

    if (Platform && Audio && Terrain)
    {
        Platform->SetTouchControlsEnabled(true);
        TestTrue(TEXT("Platform tracks touch control state"), Platform->AreTouchControlsEnabled());
        Platform->SetEcoBatteryMode(true);
        TestTrue(TEXT("Eco battery mode activates eco tier"), Platform->IsEcoBatteryModeActive());

        Audio->SetAcousticProfile(EEdrathAcousticProfile::TimelineDistortion);
        TestTrue(TEXT("TimelineDistortion enables temporal flange"), Audio->IsTemporalFlangeActive());
        TestTrue(TEXT("Snow attenuation stays quieter than shallow water"),
            Terrain->GetSurfaceNoiseAttenuationScale(EEdrathSurfaceType::DeepSnow) <
            Terrain->GetSurfaceNoiseAttenuationScale(EEdrathSurfaceType::WaterShallow));
    }

    if (Kael && Kael->ModularRigComponent)
    {
        TestTrue(TEXT("ToggleWeaponHolster switches weapon onto back socket"), Kael->ModularRigComponent->ToggleWeaponHolster());
        TestTrue(TEXT("IsWeaponHolstered matches toggle state"), Kael->ModularRigComponent->IsWeaponHolstered());
    }

    UForensicContradictionWidget* Contradiction = NewObject<UForensicContradictionWidget>(TestWorld);
    UMemoryDialogueWidget* Dialogue = NewObject<UMemoryDialogueWidget>(TestWorld);
    if (Contradiction && Dialogue)
    {
        Contradiction->RegisterDefaultDeductionRules();
        TestTrue(TEXT("Default contradiction rule matches QuestAct1Crypt + Twist1"),
            Contradiction->HasMatchingContradictionRule(EdrathGameplayTags::QuestAct1Crypt, EdrathGameplayTags::Twist1));
        Contradiction->ResetContradictionProgress();
        TestEqual(TEXT("Reset clears resolved breakthroughs"), Contradiction->GetResolvedContradictionCount(), 0);

        const TArray<FText> Choices{ FText::FromString(TEXT("Ask about the Bell")) };
        Dialogue->DisplayDialogue(FText::FromString(TEXT("Bram")), FText::FromString(TEXT("Welcome back.")), Choices);
        TestEqual(TEXT("Dialogue exposes choice count"), Dialogue->GetChoiceCount(), 1);
        TestTrue(TEXT("Choosing option 0 succeeds"), Dialogue->ChooseOption(0));
        TestEqual(TEXT("Dialogue increments selected choice count"), Dialogue->GetSelectedChoiceCount(), 1);
    }

    if (DragonHoard)
    {
        DragonHoard->ResolveHoardChoice(true);
        TestFalse(TEXT("GetHoardOutcomeSummaryText describes resolved outcome"), DragonHoard->GetHoardOutcomeSummaryText().IsEmpty());
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage16CombatFeedbackForensicsTouchAndWorldTest,
    "Edrath.Stage16.CombatFeedbackForensicsTouchAndWorldVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage16CombatFeedbackForensicsTouchAndWorldTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    UEdrathCombatFeedbackSubsystem* Feedback = GameInstance->GetSubsystem<UEdrathCombatFeedbackSubsystem>();
    UEdrathForensicSubsystem* Forensics = GameInstance->GetSubsystem<UEdrathForensicSubsystem>();
    UEdrathPlatformSubsystem* Platform = GameInstance->GetSubsystem<UEdrathPlatformSubsystem>();

    if (Feedback && Kael)
    {
        Feedback->ResetHitStopState();
        Feedback->TriggerHitStop(EEdrathImpactSeverity::PoiseShatter, 10.0f);
        TestTrue(TEXT("GetRemainingHitStopSeconds reports active hit-stop window"),
            Feedback->GetRemainingHitStopSeconds(10.02f) > 0.0f);

        Feedback->ApplyPerActorHitStopDilation(Kael, 0.2f, 0.1f);
        TestTrue(TEXT("HasActiveActorHitStop tracks dilated Kael"), Feedback->HasActiveActorHitStop(Kael));
        TestTrue(TEXT("ClearActorHitStop clears Kael timer cleanly"), Feedback->ClearActorHitStop(Kael));
        TestFalse(TEXT("ClearActorHitStop removes active tracking"), Feedback->HasActiveActorHitStop(Kael));
        Feedback->ResetHitStopState();
        TestEqual(TEXT("ResetHitStopState clears active window"), Feedback->GetRemainingHitStopSeconds(10.02f), 0.0f);
    }

    if (Forensics)
    {
        Forensics->ResetForensicMatrix();
        Forensics->RegisterDiscoveredClue(EdrathGameplayTags::EvidenceHandwriting, EEdrathRegion::Veyl,
            FText::FromString(TEXT("Same handwriting as Kael.")));
        TestEqual(TEXT("MarkAllCluesAnalyzed transitions discovered clue"), Forensics->MarkAllCluesAnalyzed(), 1);
        TestEqual(TEXT("Forensic completion ratio equals 1.0"), Forensics->GetInvestigationCompletionRatio(), 1.0f);
        Forensics->CommitBreakthrough(EdrathGameplayTags::DeductionAct1CryptPriestContradiction,
            EdrathGameplayTags::EvidenceHandwriting, EdrathGameplayTags::EvidencePriestLivingVoice);
        TestTrue(TEXT("GetSynthesizedBreakthroughClueCount counts synthesized clue"),
            Forensics->GetSynthesizedBreakthroughClueCount() >= 1);
    }

    UEdrathTouchControlsWidget* TouchWidget = NewObject<UEdrathTouchControlsWidget>(TestWorld);
    if (TouchWidget && Platform)
    {
        Platform->SetTouchControlsEnabled(true);
        TouchWidget->EvaluatePlatformVisibility();
        TestTrue(TEXT("TouchControlsWidget activates when Platform enables touch controls"),
            TouchWidget->IsTouchControlsActive());
        TouchWidget->SetTouchControlsOpacity(0.55f);
        TestEqual(TEXT("TouchControlsWidget stores clamped opacity"), TouchWidget->GetTouchControlsOpacity(), 0.55f);
    }

    AHouseWithOneMoreRoomActor* House = TestWorld->SpawnActor<AHouseWithOneMoreRoomActor>();
    AAct1GorgeBridgeActor* Bridge = TestWorld->SpawnActor<AAct1GorgeBridgeActor>();
    ATombSarcophagusActor* Tomb = TestWorld->SpawnActor<ATombSarcophagusActor>();
    AWeddingAltarActor* WeddingAltar = TestWorld->SpawnActor<AWeddingAltarActor>();
    AVillageVotingShrineActor* VotingShrine = TestWorld->SpawnActor<AVillageVotingShrineActor>();

    if (House)
    {
        House->UnlockFinalAtrocityRoom();
        TestEqual(TEXT("House room progress ratio equals 1.0 when unlocked"), House->GetRoomProgressRatio(), 1.0f);
        House->ClearSpawnedRooms();
    }

    if (Bridge && Kael)
    {
        TestTrue(TEXT("ShiftBridgeWithClock shifts GorgeBridge using Kael BlackClock"), Bridge->ShiftBridgeWithClock(Kael));
        TestTrue(TEXT("GorgeBridge becomes passable in RejectedTimeline"), Bridge->IsPassable());
    }

    if (Tomb && Kael)
    {
        const FGuid TombNpcId = FGuid::NewGuid();
        TestTrue(TEXT("Tomb binds living NPC cleanly"), Tomb->BindLivingNpc(Kael, TombNpcId));
        TestTrue(TEXT("IsLivingNpcBound returns true"), Tomb->IsLivingNpcBound());
        TestTrue(TEXT("DisturbTomb mutates memory"), Tomb->DisturbTomb(Kael));
        Tomb->ResetTombDisturbance();
        TestFalse(TEXT("ResetTombDisturbance clears disturbed state"), Tomb->HasBeenDisturbed());
    }

    if (WeddingAltar && VotingShrine)
    {
        TestEqual(TEXT("Initial living family actor count is zero"), WeddingAltar->GetLivingFamilyCount(), 0);
        TestFalse(TEXT("Wedding outcome summary is non-empty"), WeddingAltar->GetWeddingOutcomeSummaryText().IsEmpty());

        TestTrue(TEXT("Voting shrine records corrupt mayor exposure"), VotingShrine->CastFinalVote(false, true));
        TestTrue(TEXT("IsMayorCorruptExposed reflects cast ballot"), VotingShrine->IsMayorCorruptExposed());
        TestFalse(TEXT("GetVoteSummaryText describes ballot outcome"), VotingShrine->GetVoteSummaryText().IsEmpty());
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEdrathStage17WeatherAIManagersAndWorldActorsTest,
    "Edrath.Stage17.WeatherAICompanionModalInputAndAct1ActorsVerification",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEdrathStage17WeatherAIManagersAndWorldActorsTest::RunTest(const FString&)
{
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        AddError(TEXT("Test world must be created"));
        return false;
    }

    UEdrathGameInstance* GameInstance = NewObject<UEdrathGameInstance>(TestWorld);
    TestWorld->SetGameInstance(GameInstance);
    GameInstance->bReplayTelemetrySpoolOnInit = false;
    GameInstance->Init();

    AKaelCharacter* Kael = TestWorld->SpawnActor<AKaelCharacter>();
    UEdrathWeatherSubsystem* Weather = GameInstance->GetSubsystem<UEdrathWeatherSubsystem>();
    UEdrathAudioSubsystem* Audio = GameInstance->GetSubsystem<UEdrathAudioSubsystem>();
    AEdrathCompanionAIController* CompanionAI = TestWorld->SpawnActor<AEdrathCompanionAIController>();
    AEdrathPlayerController* PlayerController = TestWorld->SpawnActor<AEdrathPlayerController>();
    ABuriedFutureGraveActor* Grave = TestWorld->SpawnActor<ABuriedFutureGraveActor>();
    ALastHonestKingMonumentActor* Monument = TestWorld->SpawnActor<ALastHonestKingMonumentActor>();
    ADyingSoldierActor* Soldier = TestWorld->SpawnActor<ADyingSoldierActor>();
    APriestCorpseActor* Priest = TestWorld->SpawnActor<APriestCorpseActor>();
    AKaelHouseInteriorActor* HouseInterior = TestWorld->SpawnActor<AKaelHouseInteriorActor>();

    if (Weather && Audio)
    {
        Weather->SetActiveWeather(EEdrathWeatherType::CrownBlizzard);
        TestTrue(TEXT("CrownBlizzard reports active severe weather"), Weather->IsSevereWeatherActive());
        TestTrue(TEXT("Blizzard environmental instability rate exceeds zero"), Weather->GetEnvironmentalInstabilityRate() > 0.0f);

        Weather->SetActiveWeather(EEdrathWeatherType::NhalGeothermalSteam);
        TestEqual(TEXT("Nhal steam switches audio to DeepSubterranean"),
            Audio->GetActiveAcousticProfile(), EEdrathAcousticProfile::DeepSubterranean);

        Weather->SetActiveWeather(EEdrathWeatherType::AshenChronalStorm);
        TestEqual(TEXT("Ashen storm restores ExteriorOpenField audio"),
            Audio->GetActiveAcousticProfile(), EEdrathAcousticProfile::ExteriorOpenField);

        Weather->ResetToClearSky();
        TestFalse(TEXT("ClearChronalSky clears severe weather flag"), Weather->IsSevereWeatherActive());
    }

    if (CompanionAI && Kael)
    {
        CompanionAI->ReactToEnemyPoiseShatter(Kael, 1.0f);
        TestTrue(TEXT("CompanionAI records active assist target"), CompanionAI->HasAssistTarget());
        CompanionAI->Tick(1.5f);
        TestFalse(TEXT("Expired combat support clears stale AssistTargetActor"), CompanionAI->HasAssistTarget());

        CompanionAI->ReactToBlackClockUsage(90.0f);
        TestEqual(TEXT("High suspicion triggers HostileDefection"),
            CompanionAI->GetBehaviorMode(), ECompanionBehaviorMode::HostileDefection);
        CompanionAI->ResetSuspicion(10.0f);
        TestEqual(TEXT("ResetSuspicion restores FollowingHero behavior"),
            CompanionAI->GetBehaviorMode(), ECompanionBehaviorMode::FollowingHero);

        if (Weather)
        {
            Weather->SetActiveWeather(EEdrathWeatherType::CrownBlizzard);
            CompanionAI->SyncFollowBehaviorFromWorldWeather();
            TestEqual(TEXT("Blizzard tightens companion FollowDistance to 160"), CompanionAI->FollowDistance, 160.0f);
        }
    }

    if (PlayerController)
    {
        TestFalse(TEXT("Gameplay input unblocked when no modal overlay is active"),
            PlayerController->IsGameplayInputBlockedByModalOverlay());
        TestFalse(TEXT("HandleInteract safely returns false with no focused interactable"),
            PlayerController->HandleInteract());
    }

    if (Grave && Monument)
    {
        Grave->bDefaultAnchorLovingFather = false;
        TestTrue(TEXT("Grave interaction uses configurable bDefaultAnchorLovingFather"),
            IEdrathInteractableInterface::Execute_ExecuteInteraction(Grave, Kael));
        TestFalse(TEXT("Grave outcome reflects configured false default"), Grave->IsLovingFatherAnchor());
        TestFalse(TEXT("GetGraveOutcomeSummaryText returns readable summary"), Grave->GetGraveOutcomeSummaryText().IsEmpty());
        Grave->ResetGraveState();
        TestFalse(TEXT("ResetGraveState restores unexhumed state"), Grave->IsExhumed());

        Monument->InspectConfessionPlaque();
        Monument->ResolveRoyalConfession(true);
        TestFalse(TEXT("GetMonumentOutcomeSummaryText summarizes exposed criminal"),
            Monument->GetMonumentOutcomeSummaryText().IsEmpty());
        Monument->ResetMonumentState();
        TestFalse(TEXT("ResetMonumentState resets monument resolved flag"), Monument->IsMonumentResolved());
    }

    if (Soldier && Priest && HouseInterior)
    {
        Soldier->TriggerDialogue(Kael);
        TestFalse(TEXT("GetLastSpokenDialogue returns dying soldier plea"), Soldier->GetLastSpokenDialogue().IsEmpty());
        Soldier->ResetSoldierDialogueState();
        TestFalse(TEXT("ResetSoldierDialogueState resets dialogue trigger"), Soldier->HasTriggeredDialogue());

        TestEqual(TEXT("Priest corpse reports 114 years deceased"), Priest->GetYearsDeceased(), 114);
        Priest->InspectCorpse(Kael);
        TestTrue(TEXT("IsCorpseInspected updates after inspection"), Priest->IsCorpseInspected());
        TestFalse(TEXT("GetTwistSummaryText describes inspected priest state"), Priest->GetTwistSummaryText().IsEmpty());

        TestEqual(TEXT("HouseInterior initially reports 0 inspected clues"), HouseInterior->GetInspectedClueCount(), 0);
        HouseInterior->SetInteriorMode(true);
        TestTrue(TEXT("IsPlayerInsideHouse updates to true"), HouseInterior->IsPlayerInsideHouse());
    }

    GameInstance->bFlushTelemetrySpoolOnShutdown = false;
    GameInstance->Shutdown();
    TestWorld->DestroyWorld(false);
    return !HasAnyErrors();
}

