#include "Character/EdrathCompanionCharacter.h"
#include "Core/EdrathGameplayTags.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AEdrathCompanionCharacter::AEdrathCompanionCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AEdrathCompanionCharacter::BeginPlay()
{
    Super::BeginPlay();
    RelationshipState.CompanionID = CompanionID;
}

void AEdrathCompanionCharacter::SetAutonomousState(float NewLoyalty, float NewSuspicion, bool bNewWithholdingTruth)
{
    RelationshipState.CompanionID = CompanionID;
    RelationshipState.Loyalty = FMath::Clamp(NewLoyalty, 0.0f, 100.0f);
    RelationshipState.SuspicionOfKael = FMath::Clamp(NewSuspicion, 0.0f, 100.0f);
    RelationshipState.bWithholdingCriticalTruth = bNewWithholdingTruth;
    RelationshipState.bHasTurnedHostileInNhal = RelationshipState.Loyalty <= 0.0f;
}

void AEdrathCompanionCharacter::SyncRelationshipToNarrativeAndTelemetry(const FString& EventNote)
{
    if (CompanionID.IsNone() || !GetWorld() || !GetWorld()->GetGameInstance())
    {
        return;
    }
    UGameInstance* GI = GetWorld()->GetGameInstance();
    if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
    {
        TMap<FName, FCompanionRelationshipState> States = Narrative->GetCompanionStates();
        const FCompanionRelationshipState* Prev = States.Find(CompanionID);
        const float PrevLoyalty = Prev ? Prev->Loyalty : 50.0f;
        const float PrevSuspicion = Prev ? Prev->SuspicionOfKael : 10.0f;
        Narrative->AdjustCompanionRelationship(
            CompanionID,
            RelationshipState.Loyalty - PrevLoyalty,
            RelationshipState.SuspicionOfKael - PrevSuspicion,
            EventNote);
    }
    if (UEdrathTelemetrySubsystem* Telemetry = GI->GetSubsystem<UEdrathTelemetrySubsystem>())
    {
        Telemetry->RecordBreadcrumb(TEXT("Companion"), FString::Printf(TEXT("%s: %s"), *CompanionID.ToString(), *EventNote));
    }
}

bool AEdrathCompanionCharacter::ResolveIlyraOutcome(EIlyraResolution NewResolution)
{
    if (CompanionID != TEXT("Ilyra") || NewResolution == EIlyraResolution::None ||
        IlyraResolutionState != EIlyraResolution::None)
    {
        return false;
    }

    IlyraResolutionState = NewResolution;
    if (NewResolution == EIlyraResolution::Reconciliation)
    {
        SetAutonomousState(85.0f, 20.0f, false);
    }
    else if (NewResolution == EIlyraResolution::Imprisonment)
    {
        SetAutonomousState(35.0f, 65.0f, true);
    }
    else
    {
        SetAutonomousState(0.0f, 100.0f, false);
    }
    OnIlyraResolutionChanged.Broadcast(IlyraResolutionState);
    SyncRelationshipToNarrativeAndTelemetry(TEXT("Resolved Ilyra Act outcome"));
    return true;
}

bool AEdrathCompanionCharacter::GenerateIlyraBladeNotchClue()
{
    if (CompanionID != TEXT("Ilyra") || !GetWorld() || !GetWorld()->GetGameInstance())
    {
        return false;
    }
    if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
    {
        Narrative->AddOrMutateEvidence(
            EdrathGameplayTags::Twist2,
            FText::FromString(TEXT("Execution wounds carry the notch pattern of Ilyra's blade.")),
            true);
        return true;
    }
    return false;
}

bool AEdrathCompanionCharacter::AssistMemoryReconstruction(FGameplayTag MemoryTag, FText OverwrittenDescription)
{
    if (CompanionID != TEXT("Orren") || !MemoryTag.IsValid() || !GetWorld() || !GetWorld()->GetGameInstance())
    {
        return false;
    }
    if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
    {
        Narrative->AddOrMutateEvidence(MemoryTag, MoveTemp(OverwrittenDescription), true);
        bHasOverwrittenHistoricalEvidence = true;
        return true;
    }
    return false;
}

void AEdrathCompanionCharacter::TriggerForesightWarning(float WarningSeconds)
{
    if (CompanionID != TEXT("Senn"))
    {
        return;
    }
    LastForesightWarningSeconds = FMath::Clamp(WarningSeconds, 0.0f, 5.0f);
    OnSennForesightWarning.Broadcast(LastForesightWarningSeconds);
}

void AEdrathCompanionCharacter::SetActVIChoiceKnowledge(FText ChoiceKnowledge)
{
    if (CompanionID == TEXT("Senn"))
    {
        ActVIChoiceKnowledge = MoveTemp(ChoiceKnowledge);
        bKnowsActVIChoice = !ActVIChoiceKnowledge.IsEmpty();
    }
}

void AEdrathCompanionCharacter::SetHostilePursuer(bool bNewHostilePursuer)
{
    if (CompanionID == TEXT("Maevra"))
    {
        bIsHostilePursuer = bNewHostilePursuer;
        if (bIsHostilePursuer)
        {
            bIsPartyMember = false;
            SetAutonomousState(15.0f, 80.0f, true);
        }
    }
}

bool AEdrathCompanionCharacter::RecruitMaevraToParty()
{
    if (CompanionID != TEXT("Maevra") || !bIsHostilePursuer ||
        RecoveredMarriageMemoryCount < RequiredMarriageMemoryCount)
    {
        return false;
    }
    bIsHostilePursuer = false;
    bIsPartyMember = true;
    SetAutonomousState(70.0f, 25.0f, false);
    SyncRelationshipToNarrativeAndTelemetry(TEXT("Maevra reconciled and joined party"));
    return true;
}

void AEdrathCompanionCharacter::SetErasedMarriageRestorationProgress(int32 RecoveredMemoryCount, int32 RequiredMemoryCount)
{
    if (CompanionID == TEXT("Maevra"))
    {
        RecoveredMarriageMemoryCount = FMath::Max(0, RecoveredMemoryCount);
        RequiredMarriageMemoryCount = FMath::Max(1, RequiredMemoryCount);
        OnMarriageMemoryProgressUpdated.Broadcast(RecoveredMarriageMemoryCount, RequiredMarriageMemoryCount);
    }
}

bool AEdrathCompanionCharacter::IsAtHighBetrayalRisk() const
{
    return RelationshipState.bHasTurnedHostileInNhal ||
           RelationshipState.SuspicionOfKael >= 85.0f ||
           RelationshipState.Loyalty <= 15.0f;
}

bool AEdrathCompanionCharacter::ReceivePacificationGift(float LoyaltyBoost, float SuspicionReduction)
{
    if (CompanionID.IsNone() || IlyraResolutionState == EIlyraResolution::LethalConfrontation)
    {
        return false;
    }

    const float NextLoyalty = FMath::Clamp(RelationshipState.Loyalty + FMath::Max(0.0f, LoyaltyBoost), 0.0f, 100.0f);
    const float NextSuspicion = FMath::Clamp(RelationshipState.SuspicionOfKael - FMath::Max(0.0f, SuspicionReduction), 0.0f, 100.0f);
    const bool bKeepTruthWithheld = RelationshipState.bWithholdingCriticalTruth && (NextLoyalty < 75.0f);
    SetAutonomousState(NextLoyalty, NextSuspicion, bKeepTruthWithheld);
    SyncRelationshipToNarrativeAndTelemetry(TEXT("Companion trust restored via pacification gift"));
    return true;
}

FString AEdrathCompanionCharacter::ConverseWithCompanion(AActor* Interactor, const FString& PlayerGreeting)
{
    FString PromptPacket;
    if (!CompanionID.IsNone() && GetWorld() && GetWorld()->GetGameInstance())
    {
        UGameInstance* GI = GetWorld()->GetGameInstance();
        if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            PromptPacket = Narrative->BuildCharacterDialoguePromptContext(CompanionID, PlayerGreeting);
            if (Narrative->bAutoSyncNarrativeToMemoryApi)
            {
                if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
                {
                    MemoryBridge->FetchCharacterMemoryContextAsync(CompanionID, 12);
                }
            }
        }
    }

    if (PromptPacket.IsEmpty())
    {
        PromptPacket = FString::Printf(
            TEXT("[Character=%s Loyalty=%.1f]\nPlayerInput: %s"),
            *CompanionID.ToString(),
            RelationshipState.Loyalty,
            *PlayerGreeting);
    }

    OnCompanionSpoken.Broadcast(CompanionID, Interactor, PromptPacket);
    return PromptPacket;
}

bool AEdrathCompanionCharacter::CanInteract_Implementation(AActor* Interactor) const
{
    return IsValid(Interactor) && !CompanionID.IsNone() && !bIsHostilePursuer;
}

FText AEdrathCompanionCharacter::GetInteractionPrompt_Implementation(AActor*) const
{
    return FText::Format(
        NSLOCTEXT("EdrathInteraction", "SpeakCompanionPrompt", "[E] Speak with Companion {0}"),
        FText::FromName(CompanionID));
}

FText AEdrathCompanionCharacter::GetInteractionTargetName_Implementation() const
{
    return FText::FromName(CompanionID);
}

bool AEdrathCompanionCharacter::ExecuteInteraction_Implementation(AActor* Interactor)
{
    ConverseWithCompanion(Interactor);
    return true;
}
