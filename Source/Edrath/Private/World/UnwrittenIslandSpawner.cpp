#include "World/UnwrittenIslandSpawner.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AUnwrittenIslandSpawner::AUnwrittenIslandSpawner()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickInterval = 0.25f; // 4 Hz spatial culling keeps frame pacing flat
    IslandInstanceComponent = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("IslandInstances"));
    RootComponent = IslandInstanceComponent;
    IslandInstanceComponent->SetCullDistances(0, 6500);
}

void AUnwrittenIslandSpawner::BeginPlay()
{
    Super::BeginPlay();
    if (!CullingReferenceActor && GetWorld())
    {
        CullingReferenceActor = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    }
    MaterializeUnchosenPossibilities();
    UpdateTickDormancy();
}

void AUnwrittenIslandSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ClearMaterializedIslands();
    CachedSortPairs.Empty();
    Super::EndPlay(EndPlayReason);
}

void AUnwrittenIslandSpawner::UpdateTickDormancy()
{
    SetActorTickEnabled(!MaterializedIslands.IsEmpty());
}

void AUnwrittenIslandSpawner::ClearMaterializedIslands()
{
    for (AActor* IslandActor : SpawnedIslandActors)
    {
        if (IslandActor)
        {
            IslandActor->Destroy();
        }
    }
    SpawnedIslandActors.Reset();
    MaterializedIslands.Reset();
    CachedSortPairs.Reset();
    bHasLastCullingLocation = false;
    UpdateTickDormancy();
}

bool AUnwrittenIslandSpawner::DiscoverPossibilityIsland(FGameplayTag PossibilityTag)
{
    if (!PossibilityTag.IsValid())
    {
        return false;
    }

    int32 FoundIndex = INDEX_NONE;
    for (int32 Index = 0; Index < MaterializedIslands.Num(); ++Index)
    {
        if (MaterializedIslands[Index].SourcePossibilityTag == PossibilityTag)
        {
            FoundIndex = Index;
            break;
        }
    }

    if (FoundIndex == INDEX_NONE)
    {
        return false;
    }

    if (AActor* IslandActor = MaterializedIslands[FoundIndex].IslandActor)
    {
        SpawnedIslandActors.Remove(IslandActor);
        IslandActor->Destroy();
    }
    MaterializedIslands.RemoveAt(FoundIndex);
    CachedSortPairs.Reset();

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            Narrative->RemoveUnchosenPossibilityTag(PossibilityTag);
        }
    }

    OnPossibilityIslandDiscovered.Broadcast(PossibilityTag);
    RefreshDistanceCulling();
    UpdateTickDormancy();
    return true;
}

int32 AUnwrittenIslandSpawner::GetVisibleIslandCount() const
{
    int32 VisibleCount = 0;
    for (const FUnwrittenIslandInstance& Instance : MaterializedIslands)
    {
        if (Instance.IslandActor && !Instance.IslandActor->IsHidden())
        {
            ++VisibleCount;
        }
    }
    return VisibleCount;
}

int32 AUnwrittenIslandSpawner::MaterializeUnchosenPossibilities()
{
    if (!GetWorld() || !GetWorld()->GetGameInstance() || !MaterializedIslandClass)
    {
        return 0;
    }

    UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>();
    if (!Narrative)
    {
        return 0;
    }

    const TArray<FGameplayTag> PossibilityTags = Narrative->GetUnchosenPossibilityTags();
    for (int32 Index = MaterializedIslands.Num(); Index < PossibilityTags.Num(); ++Index)
    {
        const FGameplayTag PossibilityTag = PossibilityTags[Index];
        const FVector Location = GetActorLocation() + FVector((Index + 1) * IslandSpacing, 0.0f, 0.0f);
        AActor* Island = GetWorld()->SpawnActor<AActor>(MaterializedIslandClass, Location, GetActorRotation());
        if (Island)
        {
            Island->Tags.AddUnique(FName(TEXT("UnchosenPossibilityIsland")));
            Island->Tags.AddUnique(PossibilityTag.GetTagName());
            FUnwrittenIslandInstance Instance;
            Instance.SourcePossibilityTag = PossibilityTag;
            Instance.IslandActor = Island;
            Instance.WorldLocation = Location;
            MaterializedIslands.Add(Instance);
            SpawnedIslandActors.Add(Island);
        }
    }

    bHasLastCullingLocation = false;
    RefreshDistanceCulling();
    UpdateTickDormancy();
    return MaterializedIslands.Num();
}

void AUnwrittenIslandSpawner::RefreshDistanceCulling()
{
    const int32 NumIslands = MaterializedIslands.Num();
    if (NumIslands == 0)
    {
        return;
    }

    const FVector ReferenceLocation = CullingReferenceActor
        ? CullingReferenceActor->GetActorLocation()
        : GetActorLocation();
    LastCullingRefLocation = ReferenceLocation;
    bHasLastCullingLocation = true;

    const float MaxCullDistSq = FMath::Square(FMath::Max(0.0f, IslandCullDistance));
    CachedSortPairs.Reset();
    CachedSortPairs.Reserve(NumIslands);

    for (int32 Index = 0; Index < NumIslands; ++Index)
    {
        const float DistSq = FVector::DistSquared(MaterializedIslands[Index].WorldLocation, ReferenceLocation);
        CachedSortPairs.Emplace(DistSq, Index);
    }

    CachedSortPairs.Sort([](const TPair<float, int32>& Left, const TPair<float, int32>& Right)
    {
        return Left.Key < Right.Key;
    });

    const int32 BoundedMaxVisible = FMath::Max(0, MaxVisibleIslands);
    for (int32 Rank = 0; Rank < NumIslands; ++Rank)
    {
        const TPair<float, int32>& Entry = CachedSortPairs[Rank];
        const bool bShouldBeVisible = (Rank < BoundedMaxVisible) && (Entry.Key <= MaxCullDistSq);
        if (AActor* Island = MaterializedIslands[Entry.Value].IslandActor)
        {
            if (Island->IsHidden() == bShouldBeVisible)
            {
                Island->SetActorHiddenInGame(!bShouldBeVisible);
                Island->SetActorEnableCollision(bShouldBeVisible);
            }
        }
    }
}

void AUnwrittenIslandSpawner::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (MaterializedIslands.IsEmpty())
    {
        return;
    }

    const FVector ReferenceLocation = CullingReferenceActor
        ? CullingReferenceActor->GetActorLocation()
        : GetActorLocation();
    if (!bHasLastCullingLocation || FVector::DistSquared(ReferenceLocation, LastCullingRefLocation) >= 2500.0f)
    {
        RefreshDistanceCulling();
    }
}
