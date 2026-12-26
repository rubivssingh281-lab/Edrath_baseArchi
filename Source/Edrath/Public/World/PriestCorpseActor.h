#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Core/EdrathInteractableInterface.h"
#include "PriestCorpseActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class AMemoryReconstructionAnchor;
class AAct1PreAlphaSliceDirector;
class UEdrathNarrativeSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPriestTwistRevealedSignature, class APriestCorpseActor*, PriestCorpse);

/**
 * Priest Corpse Forensic Actor - Zone 5 Local Crypt
 * Represents the skeletal remains of the settlement priest, dead for 114 years.
 * Inspecting the corpse and activating Memory Reconstruction shatters the settlement's
 * 7-day loop by exposing that the priest's living voice was a preserved memory echo.
 */
UCLASS()
class EDRATH_API APriestCorpseActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    APriestCorpseActor();

    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<UStaticMeshComponent> SarcophagusMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<UStaticMeshComponent> SkeletalMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<USphereComponent> InteractionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Crypt|Forensics")
    FGameplayTag CorpseEvidenceTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Crypt|Forensics")
    FGameplayTag MemoryAnchorTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Crypt|Forensics")
    FName MemoryOwnerName = TEXT("SettlementPriest");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Crypt|Forensics")
    int32 YearsDeceased = 114;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Crypt|State")
    bool bCorpseInspected = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Crypt|State")
    bool bMemoryReconstructed = false;

    UPROPERTY(BlueprintAssignable, Category = "Edrath|Crypt|Events")
    FOnPriestTwistRevealedSignature OnPriestTwistRevealed;

    UFUNCTION(BlueprintCallable, Category = "Edrath|Crypt")
    bool InspectCorpse(AActor* Inspector);

    UFUNCTION(BlueprintCallable, Category = "Edrath|Crypt")
    bool ReconstructMemory(AActor* Reconstructor);

    UFUNCTION(BlueprintPure, Category = "Edrath|Crypt")
    bool HasBrokenSettlementLoop() const { return bMemoryReconstructed; }

    UFUNCTION(BlueprintPure, Category = "Edrath|Crypt")
    bool IsCorpseInspected() const { return bCorpseInspected; }

    UFUNCTION(BlueprintPure, Category = "Edrath|Crypt")
    int32 GetYearsDeceased() const { return YearsDeceased; }

    /** Returns localized summary text of the priest crypt investigation stage. */
    UFUNCTION(BlueprintPure, Category = "Edrath|Crypt")
    FText GetTwistSummaryText() const;

    UFUNCTION(BlueprintCallable, Category = "Edrath|Crypt")
    void BindToDirector(AAct1PreAlphaSliceDirector* InDirector);

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

private:
    UPROPERTY()
    TWeakObjectPtr<AAct1PreAlphaSliceDirector> BoundDirector;

    UEdrathNarrativeSubsystem* GetNarrativeSubsystem() const;
};
