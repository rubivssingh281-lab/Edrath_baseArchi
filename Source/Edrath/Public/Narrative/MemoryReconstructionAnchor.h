#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Core/EdrathInteractableInterface.h"
#include "MemoryReconstructionAnchor.generated.h"

class UBlackClockComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnReconstructionActivatedSignature, FGameplayTag, MemoryTag, FName, OwnerNPC, AActor*, Instigator);

/**
 * AMemoryReconstructionAnchor
 * Black Clock investigation node implementing IEdrathInteractableInterface for Kael's scanner.
 * Triggers memory reconstruction and persists recovered evidence & telemetry breadcrumbs.
 */
UCLASS()
class EDRATH_API AMemoryReconstructionAnchor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    AMemoryReconstructionAnchor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Memory")
    TObjectPtr<UStaticMeshComponent> AnchorMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Memory")
    FGameplayTag MemoryAnchorTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Memory")
    FName OriginalMemoryOwnerNPC = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Memory")
    FText DisplayTitle = FText::FromString(TEXT("Temporal Memory Echo"));

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Memory")
    FText RecoveredMemorySummary = FText::FromString(TEXT("Reconstructed memory trace."));

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Memory")
    bool bAllowReplay = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Memory")
    bool bHasBeenReconstructed = false;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Memory")
    FOnReconstructionActivatedSignature OnReconstructionActivated;

    UFUNCTION(BlueprintCallable, Category="Edrath|Memory")
    bool ActivateMemoryReconstruction(AActor* ActivatingActor);

    // IEdrathInteractableInterface
    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;
};
