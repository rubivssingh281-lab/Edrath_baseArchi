#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/EdrathInteractableInterface.h"
#include "Core/EdrathTypes.h"
#include "EdrathCompanionCharacter.generated.h"

UENUM(BlueprintType)
enum class EIlyraResolution : uint8
{
    None,
    Reconciliation,
    Imprisonment,
    LethalConfrontation
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIlyraResolutionChanged, EIlyraResolution, Resolution);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSennForesightWarning, float, WarningSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCompanionSpokenSignature, FName, CompanionID, AActor*, Interactor, const FString&, PromptPacket);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMarriageMemoryProgressUpdated, int32, RecoveredCount, int32, RequiredCount);

UCLASS()
class EDRATH_API AEdrathCompanionCharacter : public ACharacter, public IEdrathInteractableInterface
{
    GENERATED_BODY()

public:
    AEdrathCompanionCharacter();

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion")
    void SetAutonomousState(float NewLoyalty, float NewSuspicion, bool bNewWithholdingTruth);

    UFUNCTION(BlueprintPure, Category="Edrath|Companion")
    FCompanionRelationshipState GetRelationshipState() const { return RelationshipState; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Ilyra")
    bool ResolveIlyraOutcome(EIlyraResolution NewResolution);

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Ilyra")
    bool GenerateIlyraBladeNotchClue();

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Ilyra")
    EIlyraResolution GetIlyraResolution() const { return IlyraResolutionState; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Orren")
    bool AssistMemoryReconstruction(FGameplayTag MemoryTag, FText OverwrittenDescription);

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Orren")
    bool HasOverwrittenHistoricalEvidence() const { return bHasOverwrittenHistoricalEvidence; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Senn")
    void TriggerForesightWarning(float WarningSeconds = 0.8f);

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Senn")
    float GetLastForesightWarningSeconds() const { return LastForesightWarningSeconds; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Senn")
    void SetActVIChoiceKnowledge(FText ChoiceKnowledge);

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Senn")
    bool HasActVIChoiceKnowledge() const { return bKnowsActVIChoice; }

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Senn")
    FText GetActVIChoiceKnowledge() const { return ActVIChoiceKnowledge; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Maevra")
    void SetHostilePursuer(bool bNewHostilePursuer);

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Maevra")
    bool RecruitMaevraToParty();

    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Maevra")
    void SetErasedMarriageRestorationProgress(int32 RecoveredMemoryCount, int32 RequiredMemoryCount = 4);

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Maevra")
    bool IsHostilePursuer() const { return bIsHostilePursuer; }

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Maevra")
    bool IsPartyMember() const { return bIsPartyMember; }

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Maevra")
    int32 GetRecoveredMarriageMemoryCount() const { return RecoveredMarriageMemoryCount; }

    UFUNCTION(BlueprintPure, Category="Edrath|Companion|Maevra")
    float GetMarriageRestorationProgressRatio() const { return RequiredMarriageMemoryCount > 0 ? FMath::Clamp(static_cast<float>(RecoveredMarriageMemoryCount) / static_cast<float>(RequiredMarriageMemoryCount), 0.0f, 1.0f) : 0.0f; }

    /** Returns true when low loyalty or high suspicion threatens companion defection in Nhal. */
    UFUNCTION(BlueprintPure, Category="Edrath|Companion")
    bool IsAtHighBetrayalRisk() const;

    /** Repairs damaged companion trust through a restorative token or shared vulnerability act. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Companion")
    bool ReceivePacificationGift(float LoyaltyBoost, float SuspicionReduction);

    /** Initiates context-aware companion conversation assembled from persistent narrative & cloud memory. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Companion|Dialogue")
    FString ConverseWithCompanion(AActor* Interactor, const FString& PlayerGreeting = TEXT("What do you remember?"));

    // IEdrathInteractableInterface
    virtual bool CanInteract_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
    virtual FText GetInteractionTargetName_Implementation() const override;
    virtual bool ExecuteInteraction_Implementation(AActor* Interactor) override;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Companion|Ilyra")
    FOnIlyraResolutionChanged OnIlyraResolutionChanged;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Companion|Senn")
    FOnSennForesightWarning OnSennForesightWarning;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Companion|Dialogue")
    FOnCompanionSpokenSignature OnCompanionSpoken;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Companion|Maevra")
    FOnMarriageMemoryProgressUpdated OnMarriageMemoryProgressUpdated;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Companion")
    FName CompanionID = NAME_None;

protected:
    virtual void BeginPlay() override;

private:
    void SyncRelationshipToNarrativeAndTelemetry(const FString& EventNote);
    FCompanionRelationshipState RelationshipState;
    EIlyraResolution IlyraResolutionState = EIlyraResolution::None;
    bool bHasOverwrittenHistoricalEvidence = false;
    float LastForesightWarningSeconds = 0.0f;
    bool bKnowsActVIChoice = false;
    FText ActVIChoiceKnowledge;
    bool bIsHostilePursuer = false;
    bool bIsPartyMember = false;
    int32 RecoveredMarriageMemoryCount = 0;
    int32 RequiredMarriageMemoryCount = 4;
};
