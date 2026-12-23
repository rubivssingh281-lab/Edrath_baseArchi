#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EdrathInteractableInterface.h"
#include "TombSarcophagusActor.generated.h"

class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTombDisturbed, FGuid, LivingNpcId);

UCLASS()
class EDRATH_API ATombSarcophagusActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    ATombSarcophagusActor();

    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|AshenExpanse")
    TObjectPtr<UStaticMeshComponent> SarcophagusMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|AshenExpanse")
    FGuid LivingNpcId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|AshenExpanse")
    FText DisturbedMemoryDescription = FText::FromString(TEXT("The living NPC remembers a death that never happened."));

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|AshenExpanse")
    FText DisturbedDialogue = FText::FromString(TEXT("I remember the tomb beneath the ash."));

    UPROPERTY(BlueprintAssignable, Category="Edrath|AshenExpanse")
    FOnTombDisturbed OnTombDisturbed;

    UFUNCTION(BlueprintCallable, Category="Edrath|AshenExpanse")
    bool BindLivingNpc(AActor* LivingNpc, FGuid InLivingNpcId);

    UFUNCTION(BlueprintCallable, Category="Edrath|AshenExpanse")
    bool DisturbTomb(AActor* DisturbingActor);

    UFUNCTION(BlueprintPure, Category="Edrath|AshenExpanse")
    bool HasBeenDisturbed() const { return bHasBeenDisturbed; }

    UFUNCTION(BlueprintPure, Category="Edrath|AshenExpanse")
    FText GetCurrentLivingNpcDialogue() const { return CurrentLivingNpcDialogue; }

    UFUNCTION(BlueprintPure, Category="Edrath|AshenExpanse")
    AActor* GetBoundLivingNpc() const { return LivingNpc.Get(); }

    UFUNCTION(BlueprintPure, Category="Edrath|AshenExpanse")
    bool IsLivingNpcBound() const { return LivingNpcId.IsValid(); }

    /** Resets disturbed tomb state when restoring an Ashen Expanse loop or checkpoint. */
    UFUNCTION(BlueprintCallable, Category="Edrath|AshenExpanse")
    void ResetTombDisturbance();

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

private:
    UPROPERTY()
    TWeakObjectPtr<AActor> LivingNpc;

    FText CurrentLivingNpcDialogue;
    bool bHasBeenDisturbed = false;
};
