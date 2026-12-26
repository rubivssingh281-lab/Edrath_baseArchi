#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "Core/EdrathInteractableInterface.h"
#include "DyingSoldierActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class AAct1PreAlphaSliceDirector;
class UEdrathNarrativeSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDyingSoldierInteractedSignature, AActor*, Interactor, const FText&, SpokenLine);

/**
 * Dying Soldier Narrative Actor - Zone 1 Ancient Battlefield
 * The dying soldier lying beside thousands of corpses who calls Kael by an unfamiliar name
 * and speaks the fateful plea: "Do not let my daughter be born".
 */
UCLASS()
class EDRATH_API ADyingSoldierActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    ADyingSoldierActor();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<UStaticMeshComponent> SoldierMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|Components")
    TObjectPtr<USphereComponent> InteractionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Dialogue")
    FText SpokenDialogue = FText::FromString(TEXT("Do not let my daughter be born"));

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Dialogue")
    FName SoldierIdentifier = TEXT("DyingSoldier_Act1");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edrath|Dialogue")
    FGameplayTag EvidenceTag;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Edrath|State")
    bool bHasTriggeredDialogue = false;

    UPROPERTY(BlueprintAssignable, Category = "Edrath|Events")
    FOnDyingSoldierInteractedSignature OnDyingSoldierInteracted;

    UFUNCTION(BlueprintCallable, Category = "Edrath|Dialogue")
    bool TriggerDialogue(AActor* Interactor);

    UFUNCTION(BlueprintPure, Category = "Edrath|Dialogue")
    bool HasTriggeredDialogue() const { return bHasTriggeredDialogue; }

    /** Returns the dying plea line spoken by the battlefield soldier. */
    UFUNCTION(BlueprintPure, Category = "Edrath|Dialogue")
    FText GetLastSpokenDialogue() const { return SpokenDialogue; }

    /** Resets dialogue state when restarting the battlefield slice or loading a prior save. */
    UFUNCTION(BlueprintCallable, Category = "Edrath|Dialogue")
    void ResetSoldierDialogueState() { bHasTriggeredDialogue = false; }

    UFUNCTION(BlueprintCallable, Category = "Edrath|Dialogue")
    void BindToDirector(AAct1PreAlphaSliceDirector* InDirector);

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

protected:
    UFUNCTION()
    void HandleSphereOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

private:
    UPROPERTY()
    TWeakObjectPtr<AAct1PreAlphaSliceDirector> BoundDirector;

    UEdrathNarrativeSubsystem* GetNarrativeSubsystem() const;
};
