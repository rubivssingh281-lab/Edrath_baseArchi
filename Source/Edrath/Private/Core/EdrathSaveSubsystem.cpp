#include "Core/EdrathSaveSubsystem.h"
#include "Character/KaelCharacter.h"
#include "BlackClock/BlackClockComponent.h"
#include "Camera/EdrathDualCameraComponent.h"
#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Narrative/EdrathForensicSubsystem.h"
#include "World/EdrathWeatherSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void UEdrathSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ActiveSaveData = NewObject<UEdrathSaveGame>(this);
}

bool UEdrathSaveSubsystem::DoesSaveSlotExist(const FString& SlotName, int32 UserIndex) const
{
    return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

bool UEdrathSaveSubsystem::DeleteSaveSlot(const FString& SlotName, int32 UserIndex)
{
    return UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);
}

bool UEdrathSaveSubsystem::SaveGameToSlot(const FString& SlotName, int32 UserIndex)
{
    UEdrathSaveGame* SaveObj = Cast<UEdrathSaveGame>(UGameplayStatics::CreateSaveGameObject(UEdrathSaveGame::StaticClass()));
    if (!SaveObj)
    {
        if (OnSaveGameCompleted.IsBound())
        {
            OnSaveGameCompleted.Broadcast(false, SlotName);
        }
        return false;
    }

    SaveObj->SaveSlotName = SlotName;
    SaveObj->UserIndex = UserIndex;
    SaveObj->SaveTimestamp = FDateTime::UtcNow();

    PopulateSaveFromWorld(SaveObj);

    const bool bSuccess = UGameplayStatics::SaveGameToSlot(SaveObj, SlotName, UserIndex);
    if (bSuccess)
    {
        ActiveSaveData = SaveObj;
        if (bAutoSyncSavesToMemoryCloud)
        {
            SyncSaveSnapshotToMemoryCloud(SaveObj);
        }
    }

    if (OnSaveGameCompleted.IsBound())
    {
        OnSaveGameCompleted.Broadcast(bSuccess, SlotName);
    }

    return bSuccess;
}

bool UEdrathSaveSubsystem::LoadGameFromSlot(const FString& SlotName, int32 UserIndex)
{
    if (!DoesSaveSlotExist(SlotName, UserIndex))
    {
        if (OnLoadGameCompleted.IsBound())
        {
            OnLoadGameCompleted.Broadcast(false, SlotName);
        }
        return false;
    }

    USaveGame* LoadedBase = UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex);
    UEdrathSaveGame* LoadedSave = Cast<UEdrathSaveGame>(LoadedBase);
    if (!LoadedSave)
    {
        if (OnLoadGameCompleted.IsBound())
        {
            OnLoadGameCompleted.Broadcast(false, SlotName);
        }
        return false;
    }

    ActiveSaveData = LoadedSave;
    ApplySaveToWorld(LoadedSave);

    if (OnLoadGameCompleted.IsBound())
    {
        OnLoadGameCompleted.Broadcast(true, SlotName);
    }

    return true;
}

AKaelCharacter* UEdrathSaveSubsystem::ResolvePlayerKael() const
{
    UWorld* World = GetWorld();
    return World ? Cast<AKaelCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
}

void UEdrathSaveSubsystem::PopulateSaveFromWorld(UEdrathSaveGame* SaveObject)
{
    if (!SaveObject)
    {
        return;
    }

    if (AKaelCharacter* Kael = ResolvePlayerKael())
    {
        SaveObject->PlayerWorldPosition = Kael->GetActorLocation();
        SaveObject->PlayerWorldRotation = Kael->GetActorRotation();
        SaveObject->PlayerHealth = Kael->CurrentHealth;
        SaveObject->PlayerMaxHealth = Kael->MaxHealth;
        SaveObject->CurrentRegion = Kael->CurrentRegion;

        if (Kael->BlackClockComponent)
        {
            SaveObject->ClockStability = Kael->BlackClockComponent->GetClockStability();
        }
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            SaveObject->CurrentSettlementLoopDay = Narrative->GetCurrentSettlementLoopDay();
            SaveObject->bAct1LoopBroken = Narrative->IsSettlementLoopBroken();
            SaveObject->RegionalInstabilityMap = Narrative->GetRegionalInstabilityMap();
            SaveObject->EvidenceRegistry = Narrative->GetAllEvidenceRecords();
            SaveObject->CompanionRelationshipMap = Narrative->GetCompanionStates();
            SaveObject->UnchosenPossibilityTags = Narrative->GetUnchosenPossibilityTags();
            SaveObject->ClockUsagePrunedFuturesCount = Narrative->GetPrunedFuturesCount();
            SaveObject->bUnlockedFourthPath = Narrative->HasUnlockedFourthPath();
            SaveObject->BuildingBeliefWeights = Narrative->GetBuildingBeliefWeights();
            SaveObject->ForestMutationVersions = Narrative->GetForestMutationVersions();
            SaveObject->TotalExteriorDaysElapsed = Narrative->GetTotalSimulatedExteriorDays();
        }

        if (UEdrathForensicSubsystem* Forensics = GI->GetSubsystem<UEdrathForensicSubsystem>())
        {
            Forensics->SerializeToSaveGame(SaveObject);
        }

        if (UEdrathWeatherSubsystem* Weather = GI->GetSubsystem<UEdrathWeatherSubsystem>())
        {
            SaveObject->ActiveWeatherType = Weather->GetActiveWeatherType();
        }
    }
}

void UEdrathSaveSubsystem::ApplySaveToWorld(const UEdrathSaveGame* SaveObject)
{
    if (!SaveObject)
    {
        return;
    }

    if (AKaelCharacter* Kael = ResolvePlayerKael())
    {
        Kael->SetActorLocationAndRotation(SaveObject->PlayerWorldPosition, SaveObject->PlayerWorldRotation, false, nullptr, ETeleportType::TeleportPhysics);
        Kael->CurrentHealth = SaveObject->PlayerHealth;
        Kael->MaxHealth = SaveObject->PlayerMaxHealth;
        Kael->CurrentRegion = SaveObject->CurrentRegion;

        if (Kael->BlackClockComponent)
        {
            Kael->BlackClockComponent->SetClockStability(SaveObject->ClockStability);
        }

        if (Kael->DualCameraComponent)
        {
            Kael->DualCameraComponent->WakeCameraTick();
        }
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            Narrative->RestoreSettlementLoopState(SaveObject->CurrentSettlementLoopDay, SaveObject->bAct1LoopBroken);
            Narrative->SetRegionalInstabilityMap(SaveObject->RegionalInstabilityMap);
            Narrative->RestoreEvidenceRecords(SaveObject->EvidenceRegistry);
            Narrative->SetCompanionStates(SaveObject->CompanionRelationshipMap);
            Narrative->RestoreUnchosenPossibilityTags(SaveObject->UnchosenPossibilityTags);
            Narrative->RestorePrunedFuturesCount(SaveObject->ClockUsagePrunedFuturesCount);
            Narrative->RestoreBuildingBeliefWeights(SaveObject->BuildingBeliefWeights);
            Narrative->RestoreForestMutationVersions(SaveObject->ForestMutationVersions);
            Narrative->RestoreExteriorTimeDays(SaveObject->TotalExteriorDaysElapsed);
        }

        if (UEdrathForensicSubsystem* Forensics = GI->GetSubsystem<UEdrathForensicSubsystem>())
        {
            Forensics->DeserializeFromSaveGame(SaveObject);
        }

        if (UEdrathWeatherSubsystem* Weather = GI->GetSubsystem<UEdrathWeatherSubsystem>())
        {
            Weather->SetActiveWeather(SaveObject->ActiveWeatherType);
        }
    }
}

FString UEdrathSaveSubsystem::BuildSaveSnapshotJson(const UEdrathSaveGame* SaveObject) const
{
    const UEdrathSaveGame* SourceSave = SaveObject ? SaveObject : ActiveSaveData.Get();
    if (!SourceSave)
    {
        return FString();
    }

    TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
    int32 ActiveChapter = 1;
    if (UGameInstance* GI = GetGameInstance())
    {
        if (const UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            ActiveChapter = FMath::Max(1, Narrative->ActiveNarrativeChapter);
        }
    }

    RootObj->SetNumberField(TEXT("chapter"), ActiveChapter);
    RootObj->SetStringField(TEXT("timeline_state"), TEXT("PresentTimeline"));
    RootObj->SetNumberField(TEXT("settlement_day"), FMath::Clamp(SourceSave->CurrentSettlementLoopDay, 1, 7));
    RootObj->SetBoolField(TEXT("loop_broken"), SourceSave->bAct1LoopBroken);
    RootObj->SetNumberField(TEXT("pruned_futures_count"), FMath::Max(0, SourceSave->ClockUsagePrunedFuturesCount));

    TArray<TSharedPtr<FJsonValue>> CompanionsArr;
    for (const TPair<FName, FCompanionRelationshipState>& Pair : SourceSave->CompanionRelationshipMap)
    {
        TSharedRef<FJsonObject> CompObj = MakeShared<FJsonObject>();
        CompObj->SetStringField(TEXT("character_id"), Pair.Key.ToString());
        CompObj->SetNumberField(TEXT("loyalty"), FMath::Clamp(Pair.Value.Loyalty, 0.0f, 100.0f));
        CompObj->SetNumberField(TEXT("suspicion"), FMath::Clamp(Pair.Value.SuspicionOfKael, 0.0f, 100.0f));
        const FString Stance = Pair.Value.bHasTurnedHostileInNhal
            ? TEXT("HostileDefecting")
            : (Pair.Value.Loyalty >= 75.0f ? TEXT("Devoted") : TEXT("GuardedAlly"));
        CompObj->SetStringField(TEXT("emotional_stance"), Stance);
        CompanionsArr.Add(MakeShared<FJsonValueObject>(CompObj));
    }
    RootObj->SetArrayField(TEXT("companions"), CompanionsArr);

    TArray<TSharedPtr<FJsonValue>> FactsArr;
    for (const FEdrathEvidenceRecord& Record : SourceSave->EvidenceRegistry)
    {
        if (!Record.EvidenceTag.IsValid())
        {
            continue;
        }
        TSharedRef<FJsonObject> FactObj = MakeShared<FJsonObject>();
        FactObj->SetStringField(TEXT("fact_tag"), Record.EvidenceTag.ToString());
        FactObj->SetStringField(TEXT("statement"), Record.CurrentDescription.ToString());
        FactObj->SetNumberField(TEXT("mutation_version"), FMath::Max(1, Record.MutationVersion));
        FactObj->SetStringField(TEXT("region"), TEXT("Veyl"));
        FactsArr.Add(MakeShared<FJsonValueObject>(FactObj));
    }
    RootObj->SetArrayField(TEXT("world_facts"), FactsArr);

    TArray<TSharedPtr<FJsonValue>> EdgesArr;
    TSharedRef<FJsonObject> LoopEdge = MakeShared<FJsonObject>();
    LoopEdge->SetStringField(TEXT("subject"), TEXT("Act1Settlement"));
    LoopEdge->SetStringField(TEXT("predicate"), TEXT("LOOP_STATUS"));
    LoopEdge->SetStringField(TEXT("object_value"), SourceSave->bAct1LoopBroken ? TEXT("Broken") : TEXT("ActiveLoop"));
    LoopEdge->SetStringField(
        TEXT("fact_summary"),
        FString::Printf(
            TEXT("Settlement day %d; 7-day loop %s."),
            SourceSave->CurrentSettlementLoopDay,
            SourceSave->bAct1LoopBroken ? TEXT("broken") : TEXT("intact")));
    LoopEdge->SetNumberField(TEXT("chapter"), ActiveChapter);
    LoopEdge->SetStringField(TEXT("timeline_state"), TEXT("PresentTimeline"));
    LoopEdge->SetNumberField(TEXT("confidence"), 1.0);
    EdgesArr.Add(MakeShared<FJsonValueObject>(LoopEdge));
    RootObj->SetArrayField(TEXT("graph_edges"), EdgesArr);

    FString OutputJson;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
    FJsonSerializer::Serialize(RootObj, Writer);
    return OutputJson;
}

bool UEdrathSaveSubsystem::SyncSaveSnapshotToMemoryCloud(const UEdrathSaveGame* SaveObject)
{
    const FString SnapshotJson = BuildSaveSnapshotJson(SaveObject);
    if (SnapshotJson.IsEmpty())
    {
        return false;
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
        {
            return MemoryBridge->SyncSaveSnapshotJsonAsync(SnapshotJson);
        }
    }
    return false;
}

FString UEdrathSaveSubsystem::ComputeSaveSnapshotDigest(const UEdrathSaveGame* SaveObject) const
{
    const FString SnapshotJson = BuildSaveSnapshotJson(SaveObject);
    if (SnapshotJson.IsEmpty())
    {
        return FString();
    }
    const uint32 Checksum = FCrc::StrCrc32(*SnapshotJson);
    return FString::Printf(TEXT("crc32:%08x"), Checksum);
}

bool UEdrathSaveSubsystem::IsSaveSnapshotValid(const UEdrathSaveGame* SaveObject) const
{
    const UEdrathSaveGame* TargetSave = SaveObject ? SaveObject : ActiveSaveData.Get();
    if (!TargetSave)
    {
        return false;
    }
    if (TargetSave->CurrentSettlementLoopDay < 1 || TargetSave->CurrentSettlementLoopDay > 7)
    {
        return false;
    }
    if (TargetSave->ClockUsagePrunedFuturesCount < 0)
    {
        return false;
    }
    return !BuildSaveSnapshotJson(TargetSave).IsEmpty();
}

FText UEdrathSaveSubsystem::GetActiveSaveSummaryText(const UEdrathSaveGame* SaveObject) const
{
    const UEdrathSaveGame* TargetSave = SaveObject ? SaveObject : ActiveSaveData.Get();
    if (!TargetSave)
    {
        return NSLOCTEXT("EdrathSave", "EmptySaveSlot", "Empty Chronal Save Slot");
    }

    return FText::Format(
        NSLOCTEXT("EdrathSave", "SaveSlotSummaryFmt", "Day {0}/7 | Stability {1}% | Pruned {2} | Clues {3}"),
        FText::AsNumber(TargetSave->CurrentSettlementLoopDay),
        FText::AsNumber(FMath::RoundToInt(TargetSave->ClockStability)),
        FText::AsNumber(TargetSave->ClockUsagePrunedFuturesCount),
        FText::AsNumber(TargetSave->EvidenceRegistry.Num()));
}

bool UEdrathSaveSubsystem::RestoreSaveSlotIfValid(const FString& SlotName, int32 UserIndex)
{
    if (!DoesSaveSlotExist(SlotName, UserIndex))
    {
        return false;
    }

    if (!LoadGameFromSlot(SlotName, UserIndex))
    {
        return false;
    }

    return IsSaveSnapshotValid(ActiveSaveData.Get());
}
