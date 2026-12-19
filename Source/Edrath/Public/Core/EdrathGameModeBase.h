#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/EdrathTypes.h"
#include "EdrathGameModeBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnActTransitionedSignature, int32, NewActNumber, EEdrathRegion, PrimaryRegion);

/**
 * AEdrathGameModeBase establishes default game classes and coordinates Act 1-6 campaign
 * transitions across Narrative, Weather, Save, and Telemetry subsystems:
 * - DefaultPawn: AKaelCharacter
 * - PlayerController: AEdrathPlayerController
 * - HUD: AEdrathHUD
 */
UCLASS()
class EDRATH_API AEdrathGameModeBase : public AGameModeBase
{
    GENERATED_BODY()

public:
    AEdrathGameModeBase();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Campaign")
    int32 CurrentActNumber = 1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Campaign")
    EEdrathRegion ActivePrimaryRegion = EEdrathRegion::Veyl;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Campaign")
    FOnActTransitionedSignature OnActTransitioned;

    /** Advances campaign Act, updating Narrative chapter, regional weather, and telemetry trace. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Campaign")
    bool TransitionToAct(int32 NewActNumber, EEdrathRegion PrimaryRegion);

    /** Persists a named checkpoint locally and dispatches an atomic snapshot if enabled. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Campaign")
    bool SaveCampaignCheckpoint(const FString& SlotName = TEXT("Edrath_ActCheckpoint"));

    /** Normalized campaign progression across Acts 1-6 [0.0 .. 1.0]. */
    UFUNCTION(BlueprintPure, Category="Edrath|Campaign")
    float GetCampaignProgressRatio() const { return FMath::Clamp(static_cast<float>(CurrentActNumber) / 6.0f, 0.0f, 1.0f); }

    /** Returns true once at least one checkpoint save succeeded in this session. */
    UFUNCTION(BlueprintPure, Category="Edrath|Campaign")
    bool HasSavedCheckpoint() const { return !LastCheckpointSlotName.IsEmpty(); }

    /** Returns the slot name of the latest successful checkpoint save. */
    UFUNCTION(BlueprintPure, Category="Edrath|Campaign")
    FString GetLastCheckpointSlotName() const { return LastCheckpointSlotName; }

    /** DRY helper invoked by Act Directors to keep Narrative chapter, Weather & AuthGameMode synced. */
    static void SyncCampaignActForWorld(UWorld* World, int32 ActNumber, EEdrathRegion PrimaryRegion);

private:
    FString LastCheckpointSlotName;
};
