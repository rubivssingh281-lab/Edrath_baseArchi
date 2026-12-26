#include "World/LastHonestKingMonumentActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Narrative/EdrathQuestSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

ALastHonestKingMonumentActor::ALastHonestKingMonumentActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    MonumentMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MonumentMesh"));
    MonumentMesh->SetupAttachment(SceneRoot);

    ConfessionPlaqueMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ConfessionPlaqueMesh"));
    ConfessionPlaqueMesh->SetupAttachment(SceneRoot);

    InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
    InteractionSphere->SetupAttachment(SceneRoot);
    InteractionSphere->SetSphereRadius(240.0f);
    InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));
}

bool ALastHonestKingMonumentActor::InspectConfessionPlaque()
{
    bPlaqueInspected = true;
    return true;
}

bool ALastHonestKingMonumentActor::ResolveRoyalConfession(bool bExposeTrueCriminal)
{
    if (bIsResolved)
    {
        return false;
    }

    bIsResolved = true;
    bTrueCriminalExposed = bExposeTrueCriminal;

    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathQuestSubsystem* QuestSys = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathQuestSubsystem>())
        {
            QuestSys->ResolveLastHonestKing(bExposeTrueCriminal);
        }
    }

    OnMonumentResolved.Broadcast(bExposeTrueCriminal);
    return true;
}

bool ALastHonestKingMonumentActor::CanInteract_Implementation(AActor* Interactor) const
{
    return Interactor != nullptr && !bIsResolved;
}

FText ALastHonestKingMonumentActor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
    if (bIsResolved)
    {
        return NSLOCTEXT("Edrath", "KingMonumentResolved", "Royal Confession Resolved");
    }
    if (!bPlaqueInspected)
    {
        return NSLOCTEXT("Edrath", "KingMonumentInspect", "[E] Inspect Royal Confession Plaque");
    }
    return bDefaultExposeTrueCriminal
        ? NSLOCTEXT("Edrath", "KingMonumentExpose", "[E] Expose True Criminal")
        : NSLOCTEXT("Edrath", "KingMonumentPreserve", "[E] Preserve Royal Peace");
}

FText ALastHonestKingMonumentActor::GetInteractionTargetName_Implementation() const
{
    return NSLOCTEXT("Edrath", "KingMonumentName", "Monument of the Last Honest King");
}

bool ALastHonestKingMonumentActor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    if (!CanInteract_Implementation(Interactor))
    {
        return false;
    }
    if (!bPlaqueInspected)
    {
        return InspectConfessionPlaque();
    }
    return ResolveRoyalConfession(bDefaultExposeTrueCriminal);
}

FText ALastHonestKingMonumentActor::GetMonumentOutcomeSummaryText() const
{
    if (!bIsResolved)
    {
        return bPlaqueInspected
            ? NSLOCTEXT("Edrath", "MonumentInspectedSummary", "Erased Signature Discovered Beneath King's Oath")
            : NSLOCTEXT("Edrath", "MonumentUnresolvedSummary", "Unresolved: Royal Confession Sealed");
    }
    return bTrueCriminalExposed
        ? NSLOCTEXT("Edrath", "MonumentExposedSummary", "Erased General Exposed: Civil War Reignited")
        : NSLOCTEXT("Edrath", "MonumentPeaceSummary", "False Confession Upheld: National Peace Preserved");
}

void ALastHonestKingMonumentActor::ResetMonumentState()
{
    bPlaqueInspected = false;
    bIsResolved = false;
    bTrueCriminalExposed = false;
}
