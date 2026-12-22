#include "World/Act6UnwrittenSeaDirector.h"
#include "Character/KaelCharacter.h"
#include "Character/FirstArchivistBossCharacter.h"
#include "World/UnwrittenIslandSpawner.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Core/EdrathGameModeBase.h"
#include "Core/EdrathGameplayTags.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

AAct6UnwrittenSeaDirector::AAct6UnwrittenSeaDirector()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AAct6UnwrittenSeaDirector::InitializeAct6(AKaelCharacter* InKael, AUnwrittenIslandSpawner* InIslandSpawner)
{
    KaelCharacter = InKael;
    IslandSpawner = InIslandSpawner;

    if (KaelCharacter)
    {
        KaelCharacter->CurrentRegion = EEdrathRegion::UnwrittenSea;
    }

    SetState(EAct6UnwrittenSeaState::SailingSkyOcean);
    AEdrathGameModeBase::SyncCampaignActForWorld(GetWorld(), 6, EEdrathRegion::UnwrittenSea);

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* NarrativeSys = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            NarrativeSys->AddOrMutateEvidence(
                EdrathGameplayTags::StoryAct6UnwrittenSeaSailed,
                FText::FromString(TEXT("Kael embarked upon The Unwritten Sea, navigating islands materialized from paths never taken.")),
                false
            );
        }
    }
}

bool AAct6UnwrittenSeaDirector::ConfrontFormerSelf(EKaelLifeEchoArchetype EchoArchetype)
{
    if (ConfrontedFormerSelves.Contains(EchoArchetype))
    {
        return false;
    }

    ConfrontedFormerSelves.Add(EchoArchetype);

    if (IslandSpawner)
    {
        IslandSpawner->RefreshDistanceCulling();
    }

    SetState(EAct6UnwrittenSeaState::ConfrontingFormerSelves);
    return true;
}

bool AAct6UnwrittenSeaDirector::InitiateFirstArchivistBattle(AFirstArchivistBossCharacter* InBoss)
{
    if (!InBoss)
    {
        return false;
    }

    if (BossArchivist && BossArchivist != InBoss)
    {
        BossArchivist->OnBossDefeated.RemoveDynamic(this, &AAct6UnwrittenSeaDirector::HandleBossArchivistDefeated);
    }

    BossArchivist = InBoss;
    BossArchivist->OnBossDefeated.AddUniqueDynamic(this, &AAct6UnwrittenSeaDirector::HandleBossArchivistDefeated);
    SetState(EAct6UnwrittenSeaState::FirstArchivistBattle);
    return true;
}

void AAct6UnwrittenSeaDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (BossArchivist)
    {
        BossArchivist->OnBossDefeated.RemoveDynamic(this, &AAct6UnwrittenSeaDirector::HandleBossArchivistDefeated);
    }
    Super::EndPlay(EndPlayReason);
}

void AAct6UnwrittenSeaDirector::HandleBossArchivistDefeated()
{
    RecordArchivistDefeated();
}

bool AAct6UnwrittenSeaDirector::RecordArchivistDefeated()
{
    if (bArchivistDefeated)
    {
        return false;
    }

    bArchivistDefeated = true;

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* NarrativeSys = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            NarrativeSys->AddOrMutateEvidence(
                EdrathGameplayTags::StoryAct6FirstArchivistDefeated,
                FText::FromString(TEXT("The First Archivist has been defeated. Reality-pruning safeguards dissolve in real time.")),
                true // Core Twist 4
            );

            NarrativeSys->AddOrMutateEvidence(
                EdrathGameplayTags::StoryAct6TrueIdentityRevealed,
                FText::FromString(TEXT("Twist 6 Revealed: Kael was the architect of the Conscious Archive's failsafe before awakening on the battlefield.")),
                true // Core Twist 6
            );
        }
    }

    SetState(EAct6UnwrittenSeaState::DecidingFinalPhilosophy);
    OnArchivistDefeated.Broadcast();
    return true;
}

EEdrathEndingType AAct6UnwrittenSeaDirector::SelectFinalEnding(EEdrathEndingType SelectedPhilosophy)
{
    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* NarrativeSys = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            ResolvedEnding = NarrativeSys->EvaluateFinalEnding(SelectedPhilosophy);
        }
        else
        {
            ResolvedEnding = SelectedPhilosophy;
        }
        if (UEdrathTelemetrySubsystem* Telemetry = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathTelemetrySubsystem>())
        {
            Telemetry->RecordEndingSelection(ResolvedEnding);
        }
    }
    else
    {
        ResolvedEnding = SelectedPhilosophy;
    }

    SetState(EAct6UnwrittenSeaState::Act6Completed);
    OnFinalEndingResolved.Broadcast(ResolvedEnding);
    return ResolvedEnding;
}

void AAct6UnwrittenSeaDirector::SetState(EAct6UnwrittenSeaState NewState)
{
    if (CurrentState != NewState)
    {
        CurrentState = NewState;
        OnAct6StateChanged.Broadcast(CurrentState);
    }
}

bool AAct6UnwrittenSeaDirector::IsFourthEndingUnlocked() const
{
    if (const UWorld* World = GetWorld())
    {
        if (const UGameInstance* GI = World->GetGameInstance())
        {
            if (const UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
            {
                return Narrative->HasUnlockedFourthPath();
            }
        }
    }
    return false;
}
