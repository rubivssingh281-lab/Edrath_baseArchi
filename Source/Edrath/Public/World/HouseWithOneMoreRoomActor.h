#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EdrathInteractableInterface.h"
#include "HouseWithOneMoreRoomActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHouseRoomMaterializedSignature, int32, TotalRoomCount, bool, bAtrocityRoomUnlocked);

/**
 * AHouseWithOneMoreRoomActor
 * Procedurally appends forgotten architectural chambers as the homeowner's suppressed
 * atrocities are recollected across Side Quest: The House with One More Room.
 */
UCLASS()
class EDRATH_API AHouseWithOneMoreRoomActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    AHouseWithOneMoreRoomActor();
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|SideQuests")
    TArray<TSubclassOf<AActor>> ProceduralRoomClasses;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|SideQuests")
    FVector RoomExtensionOffset = FVector(800.0f, 0.0f, 0.0f);

    UPROPERTY(BlueprintAssignable, Category="Edrath|SideQuests")
    FOnHouseRoomMaterializedSignature OnHouseRoomMaterialized;

    UFUNCTION(BlueprintCallable, Category="Edrath|SideQuests")
    AActor* OnOwnerRememberedSpawnNextRoom();

    UFUNCTION(BlueprintPure, Category="Edrath|SideQuests")
    int32 GetSpawnedRoomCount() const { return SpawnedRooms.Num(); }

    UFUNCTION(BlueprintCallable, Category="Edrath|SideQuests")
    bool UnlockFinalAtrocityRoom();

    UFUNCTION(BlueprintPure, Category="Edrath|SideQuests")
    bool IsFinalAtrocityRoomUnlocked() const { return bFinalAtrocityRoomUnlocked; }

    /** Destroys all procedurally spawned expansion chambers cleanly on teardown or reset. */
    UFUNCTION(BlueprintCallable, Category="Edrath|SideQuests")
    void ClearSpawnedRooms();

    /** Normalized room manifestation progress [0.0 .. 1.0] against configured room classes. */
    UFUNCTION(BlueprintPure, Category="Edrath|SideQuests")
    float GetRoomProgressRatio() const;

    // IEdrathInteractableInterface
    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

private:
    UPROPERTY()
    TArray<TObjectPtr<AActor>> SpawnedRooms;
    bool bFinalAtrocityRoomUnlocked = false;
};
