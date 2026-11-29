#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/EdrathInteractableInterface.h"
#include "AshenNPCCharacter.generated.h"

class USphereComponent;
class UEdrathNarrativeSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAshenNpcSpokenSignature, class AAshenNPCCharacter*, Npc, AActor*, Interactor, const FText&, CurrentMemoryLine);

/**
 * AAshenNPCCharacter
 * Shadowless inhabitant of Act 3/4's Ashen Expanse whose identity mutates when onlookers
 * overwrite their remembered past inside UEdrathNarrativeSubsystem & the Bi-Temporal Memory API.
 */
UCLASS()
class EDRATH_API AAshenNPCCharacter : public ACharacter, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    AAshenNPCCharacter();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Components")
    TObjectPtr<USphereComponent> InteractionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|AshenExpanse")
    FName CharacterIdentifier = TEXT("AshenWitness");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|AshenExpanse")
    FGuid LivingNpcId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|AshenExpanse")
    FText InitialMemoryDescription = FText::FromString(
        TEXT("I remember nothing of my shadow, yet travelers whisper new names over my embers."));

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|AshenExpanse")
    FText ActiveMemoryDescription;

    UPROPERTY(BlueprintAssignable, Category="Edrath|AshenExpanse|Events")
    FOnAshenNpcSpokenSignature OnAshenNpcSpoken;

    UFUNCTION(BlueprintCallable, Category="Edrath|AshenExpanse")
    void RewriteLivingMemory(const FText& NewMemoryDescription, bool bSyncToCloud = false);

    UFUNCTION(BlueprintPure, Category="Edrath|AshenExpanse")
    FText GetCurrentLivingMemory() const;

    UFUNCTION()
    void HandleLivingNpcMemoryMutated(FGuid MutatedNpcId, FText NewMemoryDescription);

    // IEdrathInteractableInterface
    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

private:
    UEdrathNarrativeSubsystem* GetNarrativeSubsystem() const;
};
