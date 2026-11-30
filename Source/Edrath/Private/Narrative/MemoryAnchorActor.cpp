#include "Narrative/MemoryAnchorActor.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AMemoryAnchorActor::AMemoryAnchorActor()
{
    PrimaryActorTick.bCanEverTick = false;
    AnchorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AnchorMesh"));
    RootComponent = AnchorMesh;
    CurrentMemoryDescription = FText::FromString(TEXT("Unresolved temporal memory echo."));
}

bool AMemoryAnchorActor::AlterAnchor(AActor* InstigatorActor, FText NewDescription)
{
    if (bIsAnchorAltered || !InstigatorActor || !GetWorld())
    {
        return false;
    }

    bIsAnchorAltered = true;
    CurrentMemoryDescription = MoveTemp(NewDescription);

    if (UGameInstance* GI = GetWorld()->GetGameInstance())
    {
        int32 MutationVersion = 1;
        if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            if (AnchorTag.IsValid())
            {
                Narrative->RecordForestMutation(AnchorTag, CurrentMemoryDescription);
                MutationVersion = Narrative->GetForestMutationVersion(AnchorTag);
            }
        }
        if (UEdrathTelemetrySubsystem* Telemetry = GI->GetSubsystem<UEdrathTelemetrySubsystem>())
        {
            Telemetry->RecordMemoryMutation(FGuid(), AnchorTag, MutationVersion);
        }
    }

    OnMemoryAnchorAltered.Broadcast(AnchorTag, CurrentMemoryDescription, InstigatorActor);
    return true;
}

bool AMemoryAnchorActor::CanInteract_Implementation(AActor* Interactor) const
{
    return IsValid(Interactor) && !bIsAnchorAltered;
}

FText AMemoryAnchorActor::GetInteractionPrompt_Implementation(AActor*) const
{
    return FText::Format(
        NSLOCTEXT("EdrathInteraction", "AlterMemoryAnchorPrompt", "[E] Rewrite Memory Anchor ({0})"),
        GetInteractionTargetName_Implementation());
}

FText AMemoryAnchorActor::GetInteractionTargetName_Implementation() const
{
    return AnchorTag.IsValid()
        ? FText::FromName(AnchorTag.GetTagName())
        : FText::FromString(TEXT("Hollowgreen Memory Anchor"));
}

bool AMemoryAnchorActor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    return AlterAnchor(Interactor, RewrittenOutcomeDescription);
}
