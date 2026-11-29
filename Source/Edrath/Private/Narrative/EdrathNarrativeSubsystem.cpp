#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameplayTagsManager.h"

void UEdrathNarrativeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    const TArray<FName> CoreCompanions{TEXT("Ilyra"), TEXT("Orren"), TEXT("Senn"), TEXT("Maevra")};
    for (const FName& Name : CoreCompanions)
    {
        FCompanionRelationshipState State;
        State.CompanionID = Name;
        State.Loyalty = Name == TEXT("Maevra") ? 25.0f : 55.0f;
        CompanionStates.Add(Name, State);
    }
}

void UEdrathNarrativeSubsystem::AdvanceSettlementDay()
{
    ++CurrentSettlementDay;
    if (!bAct1LoopBroken && CurrentSettlementDay > 7)
    {
        CurrentSettlementDay = 1;
        ++SettlementLoopResetCount;
        OnSettlementLoopReset.Broadcast(SettlementLoopResetCount);
    }
}

void UEdrathNarrativeSubsystem::BreakAct1SettlementLoop()
{
    bAct1LoopBroken = true;
}

void UEdrathNarrativeSubsystem::SetCitizenBeliefWeight(FGameplayTag BuildingTag, float NewWeight)
{
    const float ClampedWeight = FMath::Clamp(NewWeight, 0.0f, 1.0f);
    BuildingBeliefWeights.Add(BuildingTag, ClampedWeight);
    OnBeliefWeightChanged.Broadcast(BuildingTag, ClampedWeight);
}

float UEdrathNarrativeSubsystem::GetCitizenBeliefWeight(FGameplayTag BuildingTag) const
{
    if (const float* Weight = BuildingBeliefWeights.Find(BuildingTag))
    {
        return *Weight;
    }
    return 1.0f;
}

void UEdrathNarrativeSubsystem::RecordRecoveredMemory(FGameplayTag MemoryTag, FName TrueOwnerNPC)
{
    MemoryTrueOwnerRegistry.Add(MemoryTag, TrueOwnerNPC);
}

void UEdrathNarrativeSubsystem::AddOrMutateEvidence(FGameplayTag EvidenceTag, FText NewDescription, bool bIsTwistClue)
{
    FEdrathEvidenceRecord& Record = EvidenceRegistry.FindOrAdd(EvidenceTag);
    if (Record.EvidenceTag.IsValid())
    {
        ++Record.MutationVersion;
    }
    else
    {
        Record.EvidenceTag = EvidenceTag;
        Record.MutationVersion = 1;
    }
    Record.CurrentDescription = MoveTemp(NewDescription);
    Record.bIsForeshadowingTwistClue = bIsTwistClue;

    if (bAutoSyncNarrativeToMemoryApi && EvidenceTag.IsValid())
    {
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
            {
                MemoryBridge->SyncWorldFactToCloudAsync(
                    EvidenceTag,
                    Record.CurrentDescription.ToString(),
                    Record.MutationVersion,
                    EEdrathRegion::Veyl);
            }
        }
    }
}

void UEdrathNarrativeSubsystem::RecordForestMutation(FGameplayTag MutationTag, FText MutationDescription)
{
    int32& MutationVersion = ForestMutationVersions.FindOrAdd(MutationTag);
    ++MutationVersion;
    AddOrMutateEvidence(MutationTag, MoveTemp(MutationDescription), true);
    OnForestMutationChanged.Broadcast(MutationTag, MutationVersion);
}

int32 UEdrathNarrativeSubsystem::GetForestMutationVersion(FGameplayTag MutationTag) const
{
    return ForestMutationVersions.FindRef(MutationTag);
}

void UEdrathNarrativeSubsystem::RegisterLivingNpcMemory(FGuid LivingNpcId, FText InitialMemoryDescription)
{
    if (LivingNpcId.IsValid())
    {
        LivingNpcMemoryRegistry.FindOrAdd(LivingNpcId) = MoveTemp(InitialMemoryDescription);
    }
}

void UEdrathNarrativeSubsystem::MutateLivingNpcMemory(FGuid LivingNpcId, FText NewMemoryDescription)
{
    if (LivingNpcId.IsValid())
    {
        LivingNpcMemoryRegistry.Add(LivingNpcId, NewMemoryDescription);
        OnLivingNpcMemoryMutated.Broadcast(LivingNpcId, NewMemoryDescription);
    }
}

FText UEdrathNarrativeSubsystem::GetLivingNpcMemory(FGuid LivingNpcId) const
{
    if (const FText* Memory = LivingNpcMemoryRegistry.Find(LivingNpcId))
    {
        return *Memory;
    }
    return FText::GetEmpty();
}

void UEdrathNarrativeSubsystem::AddUnchosenPossibilityTag(FGameplayTag PossibilityTag)
{
    if (PossibilityTag.IsValid())
    {
        UnchosenPossibilityTags.AddUnique(PossibilityTag);
    }
}

void UEdrathNarrativeSubsystem::RemoveUnchosenPossibilityTag(FGameplayTag PossibilityTag)
{
    UnchosenPossibilityTags.Remove(PossibilityTag);
}

void UEdrathNarrativeSubsystem::RegisterBlackClockActivation(EEdrathRegion Region, float InstabilityDelta)
{
    ++ClockUsagePrunedFuturesCount;
    float& Instability = RegionalInstabilityMap.FindOrAdd(Region);
    Instability = FMath::Clamp(Instability + InstabilityDelta, 0.0f, 100.0f);
}

void UEdrathNarrativeSubsystem::AdvanceExteriorTimeDays(int32 SimulatedDays)
{
    TotalExteriorDaysElapsed += FMath::Max(0, SimulatedDays);
}

TArray<FEdrathEvidenceRecord> UEdrathNarrativeSubsystem::GetAllEvidenceRecords() const
{
    TArray<FEdrathEvidenceRecord> OutRecords;
    EvidenceRegistry.GenerateValueArray(OutRecords);
    return OutRecords;
}

void UEdrathNarrativeSubsystem::RestoreEvidenceRecords(const TArray<FEdrathEvidenceRecord>& InRecords)
{
    EvidenceRegistry.Empty();
    for (const FEdrathEvidenceRecord& Record : InRecords)
    {
        if (Record.EvidenceTag.IsValid())
        {
            EvidenceRegistry.Add(Record.EvidenceTag, Record);
        }
    }
}

void UEdrathNarrativeSubsystem::RestoreSettlementLoopState(int32 Day, bool bBroken)
{
    CurrentSettlementDay = FMath::Clamp(Day, 1, 7);
    bAct1LoopBroken = bBroken;
}

void UEdrathNarrativeSubsystem::RestoreBuildingBeliefWeights(const TMap<FGameplayTag, float>& InWeights)
{
    BuildingBeliefWeights = InWeights;
    for (const TPair<FGameplayTag, float>& Pair : BuildingBeliefWeights)
    {
        OnBeliefWeightChanged.Broadcast(Pair.Key, Pair.Value);
    }
}

bool UEdrathNarrativeSubsystem::HasUnlockedFourthPath() const
{
    return GetDiscoveredTwistClueCount() >= 6;
}

int32 UEdrathNarrativeSubsystem::GetDiscoveredTwistClueCount() const
{
    int32 ClueCount = 0;
    for (const TPair<FGameplayTag, FEdrathEvidenceRecord>& Pair : EvidenceRegistry)
    {
        ClueCount += Pair.Value.bIsForeshadowingTwistClue ? 1 : 0;
    }
    return ClueCount;
}

EEdrathEndingType UEdrathNarrativeSubsystem::EvaluateFinalEnding(EEdrathEndingType PlayerSelectedPhilosophy) const
{
    if (PlayerSelectedPhilosophy == EEdrathEndingType::UncomfortableTruth && !HasUnlockedFourthPath())
    {
        return EEdrathEndingType::MortalWorld;
    }
    return PlayerSelectedPhilosophy;
}

FEdrathEpilogueDossier UEdrathNarrativeSubsystem::CompileEpilogueDossier(EEdrathEndingType PlayerSelectedPhilosophy) const
{
    FEdrathEpilogueDossier Dossier;
    Dossier.DiscoveredTwistClueCount = GetDiscoveredTwistClueCount();
    Dossier.bFourthPathTruthUnlocked = HasUnlockedFourthPath();
    Dossier.ResolvedEnding = EvaluateFinalEnding(PlayerSelectedPhilosophy);
    Dossier.TotalPrunedFutures = ClockUsagePrunedFuturesCount;
    Dossier.MaterializedUnwrittenIslandsCount = UnchosenPossibilityTags.Num();

    for (const TPair<FName, FCompanionRelationshipState>& Pair : CompanionStates)
    {
        if (Pair.Value.bHasTurnedHostileInNhal)
        {
            ++Dossier.HostileDefectedCompanions;
        }
        else if (Pair.Value.Loyalty >= 50.0f)
        {
            ++Dossier.ReconciledCompanions;
        }
    }

    switch (Dossier.ResolvedEnding)
    {
        case EEdrathEndingType::PreservedWorld:
            Dossier.EndingHeadline = FText::FromString(TEXT("Ending A: The Preserved World"));
            Dossier.WorldConsequenceSummary = FText::Format(
                NSLOCTEXT("EdrathEnding", "PreservedFmt", "The Conscious Archive remains standing across {0} pruned futures. Cities endure in curated serenity while rebellious timelines fade."),
                FText::AsNumber(Dossier.TotalPrunedFutures));
            break;

        case EEdrathEndingType::UnwrittenWorld:
            Dossier.EndingHeadline = FText::FromString(TEXT("Ending B: The Unwritten World"));
            Dossier.WorldConsequenceSummary = FText::Format(
                NSLOCTEXT("EdrathEnding", "UnwrittenFmt", "The Archive shattered, flooding reality with {0} unchosen islands and resurrecting erased Nhal lineages into chaotic freedom."),
                FText::AsNumber(Dossier.MaterializedUnwrittenIslandsCount));
            break;

        case EEdrathEndingType::UncomfortableTruth:
            Dossier.EndingHeadline = FText::FromString(TEXT("Ending D: The Uncomfortable Truth"));
            Dossier.WorldConsequenceSummary = FText::Format(
                NSLOCTEXT("EdrathEnding", "TruthFmt", "Armed with all {0} twist truths, Kael decentralized the Archive's authority across humanity. With {1} loyal allies, tomorrow is raw and contested."),
                FText::AsNumber(Dossier.DiscoveredTwistClueCount),
                FText::AsNumber(Dossier.ReconciledCompanions));
            break;

        case EEdrathEndingType::MortalWorld:
        default:
            Dossier.EndingHeadline = FText::FromString(TEXT("Ending C: The Mortal World"));
            Dossier.WorldConsequenceSummary = FText::FromString(
                TEXT("The Black Clock falls silent. Time flows irreversibly once more, leaving the dead at rest and tomorrow genuinely unknown."));
            break;
    }

    return Dossier;
}

FCompanionRelationshipState UEdrathNarrativeSubsystem::AdjustCompanionRelationship(
    FName CompanionId,
    float LoyaltyDelta,
    float SuspicionDelta,
    const FString& TurnReason)
{
    FCompanionRelationshipState& State = CompanionStates.FindOrAdd(CompanionId);
    State.CompanionID = CompanionId;
    State.Loyalty = FMath::Clamp(State.Loyalty + LoyaltyDelta, 0.0f, 100.0f);
    State.SuspicionOfKael = FMath::Clamp(State.SuspicionOfKael + SuspicionDelta, 0.0f, 100.0f);
    State.bHasTurnedHostileInNhal = (State.SuspicionOfKael >= 85.0f);
    State.bWithholdingCriticalTruth = (State.Loyalty < 70.0f || State.SuspicionOfKael >= 35.0f);

    OnCompanionRelationshipChanged.Broadcast(CompanionId, State);

    if (bAutoSyncNarrativeToMemoryApi && !CompanionId.IsNone())
    {
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
            {
                const FString Utterance = TurnReason.IsEmpty()
                    ? FString::Printf(TEXT("Relationship shifted (Loyalty %.0f, Suspicion %.0f)"), State.Loyalty, State.SuspicionOfKael)
                    : TurnReason;
                MemoryBridge->RecordCharacterConversationTurnAsync(
                    CompanionId,
                    TEXT("Kael"),
                    Utterance,
                    LoyaltyDelta,
                    SuspicionDelta,
                    TEXT(""),
                    ActiveNarrativeChapter,
                    TEXT("PresentTimeline"));

                const FString Stance = State.bHasTurnedHostileInNhal
                    ? TEXT("HostileDefecting")
                    : (State.Loyalty >= 75.0f ? TEXT("Devoted") : TEXT("GuardedAlly"));
                MemoryBridge->SyncTemporalGraphFactAsync(
                    CompanionId.ToString(),
                    TEXT("COMPANION_STANCE"),
                    Stance,
                    Utterance,
                    ActiveNarrativeChapter,
                    TEXT("PresentTimeline"),
                    1.0f);
            }
        }
    }

    return State;
}

bool UEdrathNarrativeSubsystem::ApplyRestoredCloudMemory(const FEdrathRestoredMemoryContext& RestoredContext)
{
    if (RestoredContext.CharacterId.IsNone())
    {
        return false;
    }

    FCompanionRelationshipState& State = CompanionStates.FindOrAdd(RestoredContext.CharacterId);
    State.CompanionID = RestoredContext.CharacterId;
    State.Loyalty = FMath::Clamp(RestoredContext.Loyalty, 0.0f, 100.0f);
    State.SuspicionOfKael = FMath::Clamp(RestoredContext.Suspicion, 0.0f, 100.0f);
    State.bHasTurnedHostileInNhal = (State.SuspicionOfKael >= 85.0f || RestoredContext.EmotionalStance.Equals(TEXT("HostileDefecting"), ESearchCase::IgnoreCase));
    State.bWithholdingCriticalTruth = (State.Loyalty < 70.0f || State.SuspicionOfKael >= 35.0f);

    for (const FEdrathRestoredWorldFact& Fact : RestoredContext.WorldFacts)
    {
        const FGameplayTag Tag = UGameplayTagsManager::Get().RequestGameplayTag(FName(*Fact.FactTag), false);
        if (Tag.IsValid())
        {
            const FEdrathEvidenceRecord* Existing = EvidenceRegistry.Find(Tag);
            if (!Existing || Fact.MutationVersion > Existing->MutationVersion)
            {
                FEdrathEvidenceRecord& Record = EvidenceRegistry.FindOrAdd(Tag);
                Record.EvidenceTag = Tag;
                Record.CurrentDescription = FText::FromString(Fact.Statement);
                Record.MutationVersion = Fact.MutationVersion;
                Record.bIsForeshadowingTwistClue = Fact.FactTag.Contains(TEXT("Twist"), ESearchCase::IgnoreCase);
            }
        }
    }

    RestoredCloudContexts.Add(RestoredContext.CharacterId, RestoredContext);
    OnCompanionRelationshipChanged.Broadcast(RestoredContext.CharacterId, State);
    return true;
}

FString UEdrathNarrativeSubsystem::BuildCharacterDialoguePromptContext(
    FName CharacterId,
    const FString& PlayerInput) const
{
    TArray<FString> Lines;
    if (const FCompanionRelationshipState* State = CompanionStates.Find(CharacterId))
    {
        Lines.Add(FString::Printf(
            TEXT("[Character=%s Loyalty=%.1f Suspicion=%.1f Hostile=%s Chapter=%d]"),
            *CharacterId.ToString(),
            State->Loyalty,
            State->SuspicionOfKael,
            State->bHasTurnedHostileInNhal ? TEXT("true") : TEXT("false"),
            ActiveNarrativeChapter));
    }
    else
    {
        Lines.Add(FString::Printf(TEXT("[Character=%s Chapter=%d]"), *CharacterId.ToString(), ActiveNarrativeChapter));
    }

    if (const FEdrathRestoredMemoryContext* Cloud = RestoredCloudContexts.Find(CharacterId))
    {
        if (!Cloud->RollingSummary.IsEmpty())
        {
            Lines.Add(FString::Printf(TEXT("StorySummary: %s"), *Cloud->RollingSummary));
        }
        for (const FEdrathTemporalGraphEdge& Edge : Cloud->ActiveGraphEdges)
        {
            Lines.Add(FString::Printf(
                TEXT("Fact[%s Ch.%d]: %s %s %s (%s)"),
                *Edge.TimelineState,
                Edge.ValidFromChapter,
                *Edge.Subject,
                *Edge.Predicate,
                *Edge.ObjectValue,
                *Edge.FactSummary));
        }
        for (const FEdrathRestoredPlayerDetail& Detail : Cloud->PlayerDetails)
        {
            Lines.Add(FString::Printf(TEXT("PlayerDetail[%s]: %s"), *Detail.DetailKey, *Detail.DetailValue));
        }
        for (const FEdrathRestoredDialogueTurn& Turn : Cloud->RecentTurns)
        {
            Lines.Add(FString::Printf(TEXT("RecentTurn %s: %s"), *Turn.Speaker, *Turn.Utterance));
        }
    }

    if (!PlayerInput.IsEmpty())
    {
        Lines.Add(FString::Printf(TEXT("PlayerInput: %s"), *PlayerInput));
    }

    return FString::Join(Lines, TEXT("\n"));
}
