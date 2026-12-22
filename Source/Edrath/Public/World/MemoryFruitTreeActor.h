#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EdrathTypes.h"
#include "Core/EdrathInteractableInterface.h"
#include "MemoryFruitTreeActor.generated.h"

class AActor;
class UStaticMeshComponent;
class ULevelStreamingDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMemoryFruitHarvested, EKaelLifeEchoArchetype, EchoArchetype, AActor*, MemoryArea);

UCLASS()
class EDRATH_API AMemoryFruitTreeActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    AMemoryFruitTreeActor();
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Hollowgreen")
    TObjectPtr<UStaticMeshComponent> TreeMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Hollowgreen")
    EKaelLifeEchoArchetype MemoryEchoArchetype = EKaelLifeEchoArchetype::PlaguedHealer_Act3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Hollowgreen")
    FGameplayTag ForestMutationTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Hollowgreen")
    FName MemoryLevelPackage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Hollowgreen")
    TSubclassOf<AActor> MemoryAreaActorClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Hollowgreen")
    float MemoryAreaStreamingRadius = 4500.0f;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Hollowgreen")
    FOnMemoryFruitHarvested OnMemoryFruitHarvested;

    UFUNCTION(BlueprintCallable, Category="Edrath|Hollowgreen")
    AActor* HarvestMemoryFruit(AActor* Harvester);

    UFUNCTION(BlueprintCallable, Category="Edrath|Hollowgreen")
    void ModifyMemoryAnchor(FGameplayTag AnchorTag, FText MutationDescription);

    /** Destroys any dynamically spawned memory area actor cleanly upon teardown or realm reset. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Hollowgreen")
    void ClearSpawnedMemoryArea();

    UFUNCTION(BlueprintPure, Category="Edrath|Hollowgreen")
    bool HasBeenHarvested() const { return bHasBeenHarvested; }

    UFUNCTION(BlueprintPure, Category="Edrath|Hollowgreen")
    EKaelLifeEchoArchetype GetMemoryEchoArchetype() const { return MemoryEchoArchetype; }

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

private:
    UPROPERTY()
    TObjectPtr<AActor> SpawnedMemoryArea;

    UPROPERTY()
    TObjectPtr<ULevelStreamingDynamic> StreamedMemoryLevel;

    bool bHasBeenHarvested = false;
};
