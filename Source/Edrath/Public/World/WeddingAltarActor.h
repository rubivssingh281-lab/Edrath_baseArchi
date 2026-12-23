#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Core/EdrathInteractableInterface.h"
#include "WeddingAltarActor.generated.h"

class UStaticMeshComponent;
class USphereComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeddingTimelineResolved, bool, bTimelinesMerged);

/**
 * AWeddingAltarActor
 * Implements the interactive world altar for Quest.WeddingNotHappened (The Wedding That Hasn't Happened).
 * Manages the wedding ritual grounds where two strangers remember 40 years of marriage.
 * Resolves the choice: merging timelines (erasing their current families) vs severing the memory echo.
 */
UCLASS()
class EDRATH_API AWeddingAltarActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    AWeddingAltarActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<UStaticMeshComponent> AltarMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<USphereComponent> InteractionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Quests")
    TArray<TObjectPtr<AActor>> CurrentLivingFamilyActors;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Quests")
    TObjectPtr<AActor> GroomActor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Quests")
    TObjectPtr<AActor> BrideActor;

    /** Resolves the wedding quest: true = merge timelines (erasing families), false = sever memory echo */
    UFUNCTION(BlueprintCallable, Category="Edrath|Quests")
    bool ExecuteWeddingChoice(bool bMergeTimelines);

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    bool IsWeddingResolved() const { return bIsResolved; }

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    bool WereTimelinesMerged() const { return bMergedTimelines; }

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    bool IsAltarInspected() const { return bAltarInspected; }

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    int32 GetLivingFamilyCount() const { return CurrentLivingFamilyActors.Num(); }

    /** Returns localized summary text describing the wedding altar's resolution state. */
    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    FText GetWeddingOutcomeSummaryText() const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Quests")
    bool bDefaultMergeTimelines = false;

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Quests")
    FOnWeddingTimelineResolved OnWeddingTimelineResolved;

private:
    bool bAltarInspected = false;
    bool bIsResolved = false;
    bool bMergedTimelines = false;
};
