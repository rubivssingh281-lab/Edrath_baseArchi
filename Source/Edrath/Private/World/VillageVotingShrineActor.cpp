#include "World/VillageVotingShrineActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Narrative/EdrathQuestSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

AVillageVotingShrineActor::AVillageVotingShrineActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    BallotUrnMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallotUrnMesh"));
    BallotUrnMesh->SetupAttachment(SceneRoot);

    LedgerPedestalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LedgerPedestalMesh"));
    LedgerPedestalMesh->SetupAttachment(SceneRoot);

    InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
    InteractionSphere->SetupAttachment(SceneRoot);
    InteractionSphere->SetSphereRadius(220.0f);
    InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));
}

bool AVillageVotingShrineActor::InspectVotingLedger()
{
    bLedgerInspected = true;
    return true;
}

bool AVillageVotingShrineActor::CastFinalVote(bool bResurrectDeceased, bool bExposeMayorCorruption)
{
    if (bVoteResolved)
    {
        return false;
    }

    bVoteResolved = true;
    bResurrectedDeceased = bResurrectDeceased;
    bMayorCorruptionExposed = bExposeMayorCorruption;

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathQuestSubsystem* QuestSys = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathQuestSubsystem>())
        {
            QuestSys->ResolveVillageVotesOnDead(bResurrectDeceased, bExposeMayorCorruption);
        }
    }

    OnVoteResolved.Broadcast(bResurrectDeceased, bExposeMayorCorruption);
    return true;
}

FText AVillageVotingShrineActor::GetVoteSummaryText() const
{
    if (!bVoteResolved)
    {
        return NSLOCTEXT("Edrath", "VoteUnresolvedSummary", "Unresolved: Annual Ballot Pending");
    }
    if (bResurrectedDeceased)
    {
        return NSLOCTEXT("Edrath", "VoteResurrectSummary", "Deceased Citizen Restored at Cost of Living Villager");
    }
    return bMayorCorruptionExposed
        ? NSLOCTEXT("Edrath", "VoteExposedSummary", "Rigged Ballot Exposed: Mayor's Corruption Uncovered")
        : NSLOCTEXT("Edrath", "VotePreservedSummary", "Order Preserved: Rigged Vote Sealed");
}

bool AVillageVotingShrineActor::CanInteract_Implementation(AActor* Interactor) const
{
    return Interactor != nullptr && !bVoteResolved;
}

FText AVillageVotingShrineActor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
    if (bVoteResolved)
    {
        return NSLOCTEXT("Edrath", "VotingShrineResolved", "Village Vote Resolved");
    }
    if (!bLedgerInspected)
    {
        return NSLOCTEXT("Edrath", "VotingShrineInspect", "[E] Inspect Voting Ledger");
    }
    return NSLOCTEXT("Edrath", "VotingShrineVote", "[E] Cast Final Ballot");
}

FText AVillageVotingShrineActor::GetInteractionTargetName_Implementation() const
{
    return NSLOCTEXT("Edrath", "VotingShrineName", "Village Voting Shrine");
}

bool AVillageVotingShrineActor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    if (!CanInteract_Implementation(Interactor))
    {
        return false;
    }
    if (!bLedgerInspected)
    {
        return InspectVotingLedger();
    }
    return CastFinalVote(bDefaultResurrectDeceased, bDefaultExposeMayorCorruption);
}
