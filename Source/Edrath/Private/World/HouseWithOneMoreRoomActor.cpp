#include "World/HouseWithOneMoreRoomActor.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathQuestSubsystem.h"

AHouseWithOneMoreRoomActor::AHouseWithOneMoreRoomActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

AActor* AHouseWithOneMoreRoomActor::OnOwnerRememberedSpawnNextRoom()
{
    const int32 RoomIndex = SpawnedRooms.Num();
    if (!GetWorld() || !ProceduralRoomClasses.IsValidIndex(RoomIndex) || !ProceduralRoomClasses[RoomIndex])
    {
        return nullptr;
    }
    const FVector SpawnLocation = GetActorLocation() + RoomExtensionOffset * static_cast<float>(RoomIndex + 1);
    AActor* Room = GetWorld()->SpawnActor<AActor>(ProceduralRoomClasses[RoomIndex], SpawnLocation, GetActorRotation());
    if (Room)
    {
        SpawnedRooms.Add(Room);
        OnHouseRoomMaterialized.Broadcast(SpawnedRooms.Num(), bFinalAtrocityRoomUnlocked);
    }
    return Room;
}

bool AHouseWithOneMoreRoomActor::UnlockFinalAtrocityRoom()
{
    if (bFinalAtrocityRoomUnlocked)
    {
        return false;
    }
    bFinalAtrocityRoomUnlocked = true;

    if (const UWorld* World = GetWorld())
    {
        if (UGameInstance* GI = World->GetGameInstance())
        {
            if (UEdrathTelemetrySubsystem* Telemetry = GI->GetSubsystem<UEdrathTelemetrySubsystem>())
            {
                Telemetry->RecordBreadcrumb(
                    TEXT("SideQuest"),
                    TEXT("HouseWithOneMoreRoom final atrocity chamber unlocked."));
            }
        }
    }

    OnHouseRoomMaterialized.Broadcast(SpawnedRooms.Num(), true);
    return true;
}

bool AHouseWithOneMoreRoomActor::CanInteract_Implementation(AActor* Interactor) const
{
    return IsValid(Interactor) && !bFinalAtrocityRoomUnlocked;
}

FText AHouseWithOneMoreRoomActor::GetInteractionPrompt_Implementation(AActor*) const
{
    return NSLOCTEXT("EdrathInteraction", "HouseThresholdPrompt", "[E] Probe Suppressed Room Threshold");
}

FText AHouseWithOneMoreRoomActor::GetInteractionTargetName_Implementation() const
{
    return NSLOCTEXT("EdrathInteraction", "HouseTargetName", "Suppressed Wing Threshold");
}

bool AHouseWithOneMoreRoomActor::ExecuteInteraction_Implementation(AActor*)
{
    if (const UWorld* World = GetWorld())
    {
        if (UGameInstance* GI = World->GetGameInstance())
        {
            if (UEdrathQuestSubsystem* Quests = GI->GetSubsystem<UEdrathQuestSubsystem>())
            {
                Quests->BindHouseWithOneMoreRoom(this);
                return Quests->RegisterHouseOwnerRecollection();
            }
        }
    }
    return OnOwnerRememberedSpawnNextRoom() != nullptr;
}
