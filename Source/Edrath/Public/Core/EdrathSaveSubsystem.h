#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/EdrathSaveGame.h"
#include "EdrathSaveSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSaveGameCompleted, bool, bSuccess, const FString&, SlotName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLoadGameCompleted, bool, bSuccess, const FString&, SlotName);

UCLASS()
class EDRATH_API UEdrathSaveSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintCallable, Category="Edrath|SaveSystem")
    bool SaveGameToSlot(const FString& SlotName = TEXT("Edrath_AutoSave"), int32 UserIndex = 0);

    UFUNCTION(BlueprintCallable, Category="Edrath|SaveSystem")
    bool LoadGameFromSlot(const FString& SlotName = TEXT("Edrath_AutoSave"), int32 UserIndex = 0);

    UFUNCTION(BlueprintPure, Category="Edrath|SaveSystem")
    bool DoesSaveSlotExist(const FString& SlotName = TEXT("Edrath_AutoSave"), int32 UserIndex = 0) const;

    UFUNCTION(BlueprintCallable, Category="Edrath|SaveSystem")
    bool DeleteSaveSlot(const FString& SlotName = TEXT("Edrath_AutoSave"), int32 UserIndex = 0);

    UFUNCTION(BlueprintPure, Category="Edrath|SaveSystem")
    UEdrathSaveGame* GetActiveSaveData() const { return ActiveSaveData; }

    /** Serializes active save state (companions, evidence, loop state) for atomic REST cloud sync. */
    UFUNCTION(BlueprintPure, Category="Edrath|SaveSystem|MemorySync")
    FString BuildSaveSnapshotJson(const UEdrathSaveGame* SaveObject = nullptr) const;

    /** Pushes the active or supplied save snapshot asynchronously to the FastAPI Memory Service. */
    UFUNCTION(BlueprintCallable, Category="Edrath|SaveSystem|MemorySync")
    bool SyncSaveSnapshotToMemoryCloud(const UEdrathSaveGame* SaveObject = nullptr);

    /** Computes deterministic CRC-32C integrity digest over the serialized save snapshot JSON. */
    UFUNCTION(BlueprintPure, Category="Edrath|SaveSystem|MemorySync")
    FString ComputeSaveSnapshotDigest(const UEdrathSaveGame* SaveObject = nullptr) const;

    /** Verifies save bounds (loop day 1..7, pruned count >= 0) and serializable snapshot JSON. */
    UFUNCTION(BlueprintPure, Category="Edrath|SaveSystem|MemorySync")
    bool IsSaveSnapshotValid(const UEdrathSaveGame* SaveObject = nullptr) const;

    /** Formats a human-readable slot summary ("Day X/7 | Stability Y% | Clues N") for save/load UI. */
    UFUNCTION(BlueprintPure, Category="Edrath|SaveSystem|MemorySync")
    FText GetActiveSaveSummaryText(const UEdrathSaveGame* SaveObject = nullptr) const;

    /** Loads a save slot only if it exists and passes invariant snapshot validation. */
    UFUNCTION(BlueprintCallable, Category="Edrath|SaveSystem")
    bool RestoreSaveSlotIfValid(const FString& SlotName = TEXT("Edrath_AutoSave"), int32 UserIndex = 0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|SaveSystem|MemorySync")
    bool bAutoSyncSavesToMemoryCloud = false;

    UPROPERTY(BlueprintAssignable, Category="Edrath|SaveSystem")
    FOnSaveGameCompleted OnSaveGameCompleted;

    UPROPERTY(BlueprintAssignable, Category="Edrath|SaveSystem")
    FOnLoadGameCompleted OnLoadGameCompleted;

private:
    UPROPERTY()
    TObjectPtr<UEdrathSaveGame> ActiveSaveData;

    void PopulateSaveFromWorld(UEdrathSaveGame* SaveObject);
    void ApplySaveToWorld(const UEdrathSaveGame* SaveObject);
    AKaelCharacter* ResolvePlayerKael() const;
};
