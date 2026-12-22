#include "World/MemoryFruitTreeActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AMemoryFruitTreeActor::AMemoryFruitTreeActor()
{
    PrimaryActorTick.bCanEverTick = false;
    TreeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TreeMesh"));
    RootComponent = TreeMesh;
}

void AMemoryFruitTreeActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ClearSpawnedMemoryArea();
    Super::EndPlay(EndPlayReason);
}

void AMemoryFruitTreeActor::ClearSpawnedMemoryArea()
{
    if (SpawnedMemoryArea)
    {
        SpawnedMemoryArea->Destroy();
        SpawnedMemoryArea = nullptr;
    }
    if (StreamedMemoryLevel)
    {
        StreamedMemoryLevel->SetIsRequestingUnloadAndRemoval(true);
        StreamedMemoryLevel = nullptr;
    }
}

AActor* AMemoryFruitTreeActor::HarvestMemoryFruit(AActor* Harvester)
{
    if (bHasBeenHarvested || !Harvester || !GetWorld())
    {
        return nullptr;
    }

    bHasBeenHarvested = true;
    TreeMesh->SetVisibility(false, true);
    TreeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    if (MemoryAreaActorClass)
    {
        const FTransform SpawnTransform(GetActorRotation(), GetActorLocation() + FVector(0.0f, 0.0f, 120.0f));
        SpawnedMemoryArea = GetWorld()->SpawnActorDeferred<AActor>(MemoryAreaActorClass, SpawnTransform);
        if (SpawnedMemoryArea)
        {
            SpawnedMemoryArea->FinishSpawning(SpawnTransform);
        }
    }
    else if (!MemoryLevelPackage.IsNone())
    {
        bool bLoaded = false;
        StreamedMemoryLevel = ULevelStreamingDynamic::LoadLevelInstance(
            GetWorld(), MemoryLevelPackage.ToString(), GetActorLocation(), GetActorRotation(), bLoaded);
        if (!bLoaded)
        {
            StreamedMemoryLevel = nullptr;
        }
    }

    OnMemoryFruitHarvested.Broadcast(MemoryEchoArchetype, SpawnedMemoryArea);
    return SpawnedMemoryArea;
}

void AMemoryFruitTreeActor::ModifyMemoryAnchor(FGameplayTag AnchorTag, FText MutationDescription)
{
    if (!AnchorTag.IsValid() || !GetWorld() || !GetWorld()->GetGameInstance())
    {
        return;
    }

    if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
    {
        Narrative->RecordForestMutation(AnchorTag, MoveTemp(MutationDescription));
        if (ForestMutationTag.IsValid() && ForestMutationTag != AnchorTag)
        {
            Narrative->RecordForestMutation(ForestMutationTag, FText::FromString(TEXT("A Hollowgreen memory anchor altered the parent forest.")));
        }
    }
}

bool AMemoryFruitTreeActor::CanInteract_Implementation(AActor* Interactor) const
{
    return Interactor != nullptr && !bHasBeenHarvested;
}

FText AMemoryFruitTreeActor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
    if (bHasBeenHarvested)
    {
        return NSLOCTEXT("Edrath", "FruitTreeHarvestedPrompt", "Luminous Fruit Harvested");
    }
    return NSLOCTEXT("Edrath", "FruitTreeHarvestPrompt", "[E] Harvest Memory Fruit");
}

FText AMemoryFruitTreeActor::GetInteractionTargetName_Implementation() const
{
    return NSLOCTEXT("Edrath", "FruitTreeTargetName", "Hollowgreen Memory Fruit Tree");
}

bool AMemoryFruitTreeActor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    if (!CanInteract_Implementation(Interactor))
    {
        return false;
    }
    HarvestMemoryFruit(Interactor);
    return bHasBeenHarvested;
}
