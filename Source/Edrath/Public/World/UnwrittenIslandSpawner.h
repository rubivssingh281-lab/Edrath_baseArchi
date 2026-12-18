#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "UnwrittenIslandSpawner.generated.h"

class AActor;
class UHierarchicalInstancedStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPossibilityIslandDiscovered, FGameplayTag, SourcePossibilityTag);

USTRUCT(BlueprintType)
struct FUnwrittenIslandInstance
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|UnwrittenSea")
    FGameplayTag SourcePossibilityTag;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|UnwrittenSea")
    TObjectPtr<AActor> IslandActor = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|UnwrittenSea")
    FVector WorldLocation = FVector::ZeroVector;
};

UCLASS()
class EDRATH_API AUnwrittenIslandSpawner : public AActor
{
    GENERATED_BODY()

public:
    AUnwrittenIslandSpawner();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|UnwrittenSea")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> IslandInstanceComponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|UnwrittenSea")
    TSubclassOf<AActor> MaterializedIslandClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|UnwrittenSea")
    float IslandSpacing = 1600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|UnwrittenSea")
    float IslandCullDistance = 6500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|UnwrittenSea")
    int32 MaxVisibleIslands = 6;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|UnwrittenSea")
    TObjectPtr<AActor> CullingReferenceActor;

    UFUNCTION(BlueprintCallable, Category="Edrath|UnwrittenSea")
    int32 MaterializeUnchosenPossibilities();

    UFUNCTION(BlueprintCallable, Category="Edrath|UnwrittenSea")
    void RefreshDistanceCulling();

    UFUNCTION(BlueprintCallable, Category="Edrath|UnwrittenSea")
    void ClearMaterializedIslands();

    /** Marks a materialized unchosen-possibility island discovered and prunes its unresolved world tag. */
    UFUNCTION(BlueprintCallable, Category="Edrath|UnwrittenSea")
    bool DiscoverPossibilityIsland(FGameplayTag PossibilityTag);

    /** Returns count of currently visible (non-distance-culled) possibility islands. */
    UFUNCTION(BlueprintPure, Category="Edrath|UnwrittenSea")
    int32 GetVisibleIslandCount() const;

    UFUNCTION(BlueprintPure, Category="Edrath|UnwrittenSea")
    TArray<FUnwrittenIslandInstance> GetMaterializedIslands() const { return MaterializedIslands; }

    UPROPERTY(BlueprintAssignable, Category="Edrath|UnwrittenSea")
    FOnPossibilityIslandDiscovered OnPossibilityIslandDiscovered;

private:
    void UpdateTickDormancy();
    UPROPERTY()
    TArray<FUnwrittenIslandInstance> MaterializedIslands;

    UPROPERTY()
    TArray<TObjectPtr<AActor>> SpawnedIslandActors;

    TArray<TPair<float, int32>> CachedSortPairs;
    FVector LastCullingRefLocation = FVector::ZeroVector;
    bool bHasLastCullingLocation = false;
};
