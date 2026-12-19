#include "World/Act3HollowgreenDirector.h"
#include "Character/KaelCharacter.h"
#include "Character/KaelModularRigComponent.h"
#include "World/MemoryFruitTreeActor.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Core/EdrathGameModeBase.h"
#include "Core/EdrathGameplayTags.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

AAct3HollowgreenDirector::AAct3HollowgreenDirector()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AAct3HollowgreenDirector::InitializeAct3(AKaelCharacter* InKael, AMemoryFruitTreeActor* InMemoryTree)
{
    KaelCharacter = InKael;
    ActiveMemoryTree = InMemoryTree;

    AEdrathGameModeBase::SyncCampaignActForWorld(GetWorld(), 3, EEdrathRegion::Hollowgreen);
    SetState(EAct3HollowgreenState::ExploringMemoryRealms);

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            Narrative->RegisterBlackClockActivation(EEdrathRegion::Hollowgreen, 5.0f);
        }
    }
}

bool AAct3HollowgreenDirector::RegisterEchoDiscovery(EKaelLifeEchoArchetype EchoArchetype)
{
    if (CurrentState == EAct3HollowgreenState::ArrivalAtHollowgreen ||
        CurrentState == EAct3HollowgreenState::Act3Completed)
    {
        return false;
    }

    // Verify it is one of the three canonical Act 3 alternate life archetypes
    if (EchoArchetype != EKaelLifeEchoArchetype::PlaguedHealer_Act3 &&
        EchoArchetype != EKaelLifeEchoArchetype::TyrantConqueror_Act3 &&
        EchoArchetype != EKaelLifeEchoArchetype::SimpleFarmer_Act3)
    {
        return false;
    }

    if (!DiscoveredEchoes.Contains(EchoArchetype))
    {
        DiscoveredEchoes.Add(EchoArchetype);
        OnEchoDiscovered.Broadcast(EchoArchetype);

        // Equip matching modular outfit on Kael if rig component is available
        if (KaelCharacter)
        {
            if (UKaelModularRigComponent* RigComp = KaelCharacter->FindComponentByClass<UKaelModularRigComponent>())
            {
                RigComp->SetLifeEchoArchetype(EchoArchetype);
            }
        }

        // Advance state tracking
        if (EchoArchetype == EKaelLifeEchoArchetype::PlaguedHealer_Act3)
        {
            SetState(EAct3HollowgreenState::HealerEchoDiscovered);
        }
        else if (EchoArchetype == EKaelLifeEchoArchetype::TyrantConqueror_Act3)
        {
            SetState(EAct3HollowgreenState::TyrantEchoDiscovered);
        }
        else if (EchoArchetype == EKaelLifeEchoArchetype::SimpleFarmer_Act3)
        {
            SetState(EAct3HollowgreenState::FarmerEchoDiscovered);
        }

        // Once all 3 alternate life echoes are understood, trigger the Ilyra confrontation
        if (DiscoveredEchoes.Num() >= 3)
        {
            SetState(EAct3HollowgreenState::IlyraConfrontation);
        }

        return true;
    }

    return false;
}

bool AAct3HollowgreenDirector::ConfrontIlyra(bool bAcceptTruth)
{
    if (CurrentState != EAct3HollowgreenState::IlyraConfrontation || bIlyraConfronted)
    {
        return false;
    }

    bIlyraConfronted = true;

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            const FText ClueDescription = bAcceptTruth
                ? FText::FromString(TEXT("Kael's alternate lives were sequential attempts to stop the catastrophe. Ilyra killed Kael in Hollowgreen to prevent repeating his greatest mistake."))
                : FText::FromString(TEXT("Kael resists the truth of the loop iterations, escalating narrative instability across Hollowgreen."));

            Narrative->AddOrMutateEvidence(EdrathGameplayTags::Twist3, ClueDescription, true);
            Narrative->RegisterBlackClockActivation(EEdrathRegion::Hollowgreen, 15.0f);
            Narrative->AdjustCompanionRelationship(
                TEXT("Ilyra"),
                bAcceptTruth ? 15.0f : -20.0f,
                bAcceptTruth ? -10.0f : 25.0f,
                bAcceptTruth ? TEXT("Accepted Ilyra Hollowgreen truth") : TEXT("Resisted Hollowgreen truth"));
        }
        if (UEdrathTelemetrySubsystem* Telemetry = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathTelemetrySubsystem>())
        {
            Telemetry->RecordNarrativeChoice(
                EdrathGameplayTags::Twist3,
                bAcceptTruth ? TEXT("AcceptTruth") : TEXT("ResistTruth"));
        }
    }

    OnIlyraConfrontationCompleted.Broadcast(bAcceptTruth);
    SetState(EAct3HollowgreenState::Act3Completed);
    return true;
}

bool AAct3HollowgreenDirector::HasDiscoveredEcho(EKaelLifeEchoArchetype EchoArchetype) const
{
    return DiscoveredEchoes.Contains(EchoArchetype);
}

float AAct3HollowgreenDirector::GetAct3CompletionRatio() const
{
    if (CurrentState == EAct3HollowgreenState::Act3Completed)
    {
        return 1.0f;
    }
    if (CurrentState == EAct3HollowgreenState::ArrivalAtHollowgreen)
    {
        return 0.0f;
    }
    const float EchoFraction = FMath::Clamp(static_cast<float>(DiscoveredEchoes.Num()) / 3.0f, 0.0f, 1.0f) * 0.75f;
    const float StateFraction = (CurrentState == EAct3HollowgreenState::IlyraConfrontation) ? 0.15f : 0.10f;
    return FMath::Clamp(EchoFraction + StateFraction, 0.0f, 0.99f);
}

void AAct3HollowgreenDirector::SetState(EAct3HollowgreenState NewState)
{
    if (CurrentState != NewState)
    {
        CurrentState = NewState;
        OnStateChanged.Broadcast(NewState);
    }
}
