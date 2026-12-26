#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Core/EdrathInteractableInterface.h"
#include "LastHonestKingMonumentActor.generated.h"

class UStaticMeshComponent;
class USphereComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLastHonestKingResolvedSignature, bool, bExposedTrueCriminal);

/**
 * ALastHonestKingMonumentActor
 * Implements the royal plaza monolith for Quest.LastHonestKing (The Last Honest King).
 * The monarch publicly took the blame for atrocities committed by an erased general.
 * Resolves the choice: exposing the erased war criminal (clearing king, reigniting civil war)
 * vs preserving the false confession to sustain national peace.
 */
UCLASS()
class EDRATH_API ALastHonestKingMonumentActor : public AActor, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    ALastHonestKingMonumentActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<UStaticMeshComponent> MonumentMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<UStaticMeshComponent> ConfessionPlaqueMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Quests")
    TObjectPtr<USphereComponent> InteractionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Quests")
    TObjectPtr<AActor> KingCharacterActor;

    /** Forensically inspects the plaque to uncover traces of an erased name under the king's signature. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Quests")
    bool InspectConfessionPlaque();

    /** Resolves the royal confession: true = expose erased criminal (causes war), false = preserve peace */
    UFUNCTION(BlueprintCallable, Category="Edrath|Quests")
    bool ResolveRoyalConfession(bool bExposeTrueCriminal);

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    bool IsPlaqueInspected() const { return bPlaqueInspected; }

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    bool IsMonumentResolved() const { return bIsResolved; }

    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    bool WasTrueCriminalExposed() const { return bTrueCriminalExposed; }

    /** Returns localized summary text describing the royal confession's political outcome. */
    UFUNCTION(BlueprintPure, Category="Edrath|Quests")
    FText GetMonumentOutcomeSummaryText() const;

    /** Resets plaque inspection and confession state on checkpoint reload. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Quests")
    void ResetMonumentState();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Quests")
    bool bDefaultExposeTrueCriminal = true;

    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Quests")
    FOnLastHonestKingResolvedSignature OnMonumentResolved;

private:
    bool bPlaqueInspected = false;
    bool bIsResolved = false;
    bool bTrueCriminalExposed = false;
};
