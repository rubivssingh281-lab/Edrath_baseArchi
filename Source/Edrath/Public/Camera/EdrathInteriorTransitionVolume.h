#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/HitResult.h"
#include "EdrathInteriorTransitionVolume.generated.h"

class UBoxComponent;
class UArrowComponent;
class UMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteriorTransitionStateChanged, bool, bIsInterior, AActor*, TransitionVolume);

/**
 * AEdrathInteriorTransitionVolume
 * Handles trigger detection for interior crypts, houses, and dungeons.
 * Smoothly blends camera perspective, manages dithered roof culling fade,
 * and tracks Crown of Winter exterior simulated time dilation.
 */
UCLASS()
class EDRATH_API AEdrathInteriorTransitionVolume : public AActor
{
    GENERATED_BODY()

public:
    AEdrathInteriorTransitionVolume();
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Interior")
    TObjectPtr<UBoxComponent> InteriorBoundsBox;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Interior")
    TObjectPtr<UArrowComponent> DoorwayEntryArrow;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Interior")
    TArray<TObjectPtr<AActor>> RoofActorsToToggle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Interior")
    bool bIsCrownOfWinterTimeDilatedInterior = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Interior")
    float SimulatedDaysPerInteriorSecond = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Interior|RoofFade")
    float RoofFadeDuration = 0.45f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Interior|RoofFade")
    FName RoofOpacityMaterialParamName = TEXT("RoofDitherOpacity");

    UFUNCTION(BlueprintPure, Category="Edrath|Interior")
    bool IsPlayerInside() const { return bPlayerInside; }

    UFUNCTION(BlueprintPure, Category="Edrath|Interior")
    float GetCurrentRoofOpacity() const { return CurrentRoofOpacity; }

    /** Computes live simulated Crown of Winter exterior days elapsed while the player remains inside. */
    UFUNCTION(BlueprintPure, Category="Edrath|Interior")
    int32 GetSimulatedElapsedExteriorDays() const;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Interior")
    FOnInteriorTransitionStateChanged OnInteriorTransitionStateChanged;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION()
    void OnInteriorOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnInteriorOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex);

private:
    void CacheRoofMeshes();
    void UpdateRoofFade(float DeltaTime);
    void ApplyRoofMaterialOpacity(float Opacity);

    TArray<TWeakObjectPtr<UMeshComponent>> CachedRoofMeshes;
    double InteriorEntryTimestampSeconds = 0.0;
    bool bPlayerInside = false;

    float CurrentRoofOpacity = 1.0f;
    float TargetRoofOpacity = 1.0f;
    bool bIsFadingRoof = false;
};
