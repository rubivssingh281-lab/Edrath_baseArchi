#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/EdrathTypes.h"
#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "EdrathNarrativeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSettlementLoopReset, int32, TotalLoopResets);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBeliefWeightChanged, FGameplayTag, BuildingTag, float, NewBeliefWeight);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnForestMutationChanged, FGameplayTag, MutationTag, int32, MutationVersion);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLivingNpcMemoryMutated, FGuid, LivingNpcId, FText, NewMemoryDescription);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCompanionRelationshipChanged, FName, CompanionId, const FCompanionRelationshipState&, NewState);

UCLASS()
class EDRATH_API UEdrathNarrativeSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Act1")
    void AdvanceSettlementDay();

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Act1")
    void BreakAct1SettlementLoop();

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Act1")
    int32 GetCurrentSettlementLoopDay() const { return CurrentSettlementDay; }

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Act1")
    bool IsSettlementLoopBroken() const { return bAct1LoopBroken; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Act2")
    void SetCitizenBeliefWeight(FGameplayTag BuildingTag, float NewWeight);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Act2")
    float GetCitizenBeliefWeight(FGameplayTag BuildingTag) const;

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Evidence")
    void RecordRecoveredMemory(FGameplayTag MemoryTag, FName TrueOwnerNPC);

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Evidence")
    void AddOrMutateEvidence(FGameplayTag EvidenceTag, FText NewDescription, bool bIsTwistClue);

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Hollowgreen")
    void RecordForestMutation(FGameplayTag MutationTag, FText MutationDescription);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Hollowgreen")
    int32 GetForestMutationVersion(FGameplayTag MutationTag) const;

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|AshenExpanse")
    void RegisterLivingNpcMemory(FGuid LivingNpcId, FText InitialMemoryDescription);

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|AshenExpanse")
    void MutateLivingNpcMemory(FGuid LivingNpcId, FText NewMemoryDescription);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|AshenExpanse")
    FText GetLivingNpcMemory(FGuid LivingNpcId) const;

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|UnwrittenSea")
    void AddUnchosenPossibilityTag(FGameplayTag PossibilityTag);

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|UnwrittenSea")
    void RemoveUnchosenPossibilityTag(FGameplayTag PossibilityTag);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|UnwrittenSea")
    TArray<FGameplayTag> GetUnchosenPossibilityTags() const { return UnchosenPossibilityTags; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Instability")
    void RegisterBlackClockActivation(EEdrathRegion Region, float InstabilityDelta);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Instability")
    int32 GetPrunedFuturesCount() const { return ClockUsagePrunedFuturesCount; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Act5")
    void AdvanceExteriorTimeDays(int32 SimulatedDays);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Act5")
    int32 GetTotalSimulatedExteriorDays() const { return TotalExteriorDaysElapsed; }

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|State")
    const TMap<EEdrathRegion, float>& GetRegionalInstabilityMap() const { return RegionalInstabilityMap; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void SetRegionalInstabilityMap(const TMap<EEdrathRegion, float>& InMap) { RegionalInstabilityMap = InMap; }

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|State")
    TArray<FEdrathEvidenceRecord> GetAllEvidenceRecords() const;

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestoreEvidenceRecords(const TArray<FEdrathEvidenceRecord>& InRecords);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|State")
    const TMap<FName, FCompanionRelationshipState>& GetCompanionStates() const { return CompanionStates; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void SetCompanionStates(const TMap<FName, FCompanionRelationshipState>& InStates) { CompanionStates = InStates; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestoreSettlementLoopState(int32 Day, bool bBroken);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|State")
    const TMap<FGameplayTag, float>& GetBuildingBeliefWeights() const { return BuildingBeliefWeights; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestoreBuildingBeliefWeights(const TMap<FGameplayTag, float>& InWeights);

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|State")
    const TMap<FGameplayTag, int32>& GetForestMutationVersions() const { return ForestMutationVersions; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestoreForestMutationVersions(const TMap<FGameplayTag, int32>& InVersions) { ForestMutationVersions = InVersions; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestoreUnchosenPossibilityTags(const TArray<FGameplayTag>& InTags) { UnchosenPossibilityTags = InTags; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestorePrunedFuturesCount(int32 InCount) { ClockUsagePrunedFuturesCount = FMath::Max(0, InCount); }

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|State")
    void RestoreExteriorTimeDays(int32 InDays) { TotalExteriorDaysElapsed = FMath::Max(0, InDays); }

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Endings")
    bool HasUnlockedFourthPath() const;

    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|Endings")
    int32 GetDiscoveredTwistClueCount() const;

    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Endings")
    EEdrathEndingType EvaluateFinalEnding(EEdrathEndingType PlayerSelectedPhilosophy) const;

    /** Compiles a full narrative consequence dossier evaluating endings, companions, twists, and pruned timelines. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Endings")
    FEdrathEpilogueDossier CompileEpilogueDossier(EEdrathEndingType PlayerSelectedPhilosophy) const;

    /** Mutates a companion's loyalty/suspicion bounds and optionally pushes a temporal stance edge to cloud memory. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|Companions")
    FCompanionRelationshipState AdjustCompanionRelationship(
        FName CompanionId,
        float LoyaltyDelta,
        float SuspicionDelta,
        const FString& TurnReason = TEXT(""));

    /** Hydrates local narrative state from a FastAPI cross-session memory restoration payload. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Narrative|MemorySync")
    bool ApplyRestoredCloudMemory(const FEdrathRestoredMemoryContext& RestoredContext);

    /** Formats companion stance, rolling summary, and active graph facts into a roleplay prompt packet. */
    UFUNCTION(BlueprintPure, Category="Edrath|Narrative|MemorySync")
    FString BuildCharacterDialoguePromptContext(FName CharacterId, const FString& PlayerInput) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Narrative|MemorySync")
    bool bAutoSyncNarrativeToMemoryApi = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Narrative|MemorySync")
    int32 ActiveNarrativeChapter = 1;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Narrative")
    FOnSettlementLoopReset OnSettlementLoopReset;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Narrative")
    FOnBeliefWeightChanged OnBeliefWeightChanged;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Narrative|Hollowgreen")
    FOnForestMutationChanged OnForestMutationChanged;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Narrative|AshenExpanse")
    FOnLivingNpcMemoryMutated OnLivingNpcMemoryMutated;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Narrative|Companions")
    FOnCompanionRelationshipChanged OnCompanionRelationshipChanged;

private:
    int32 CurrentSettlementDay = 1;
    int32 SettlementLoopResetCount = 0;
    bool bAct1LoopBroken = false;
    int32 ClockUsagePrunedFuturesCount = 0;
    int32 TotalExteriorDaysElapsed = 0;
    TMap<FGameplayTag, float> BuildingBeliefWeights;
    TMap<FGameplayTag, FName> MemoryTrueOwnerRegistry;
    TMap<FGameplayTag, FEdrathEvidenceRecord> EvidenceRegistry;
    TMap<FGameplayTag, int32> ForestMutationVersions;
    TMap<FGuid, FText> LivingNpcMemoryRegistry;
    TArray<FGameplayTag> UnchosenPossibilityTags;
    TMap<EEdrathRegion, float> RegionalInstabilityMap;
    TMap<FName, FCompanionRelationshipState> CompanionStates;
    TMap<FName, FEdrathRestoredMemoryContext> RestoredCloudContexts;
};
