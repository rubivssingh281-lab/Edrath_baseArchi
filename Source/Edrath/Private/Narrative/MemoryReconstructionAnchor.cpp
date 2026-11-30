#include "Narrative/MemoryReconstructionAnchor.h"
#include "BlackClock/BlackClockComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AMemoryReconstructionAnchor::AMemoryReconstructionAnchor()
{
    PrimaryActorTick.bCanEverTick = false;
    AnchorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AnchorMesh"));
    RootComponent = AnchorMesh;
}

bool AMemoryReconstructionAnchor::ActivateMemoryReconstruction(AActor* ActivatingActor)
{
    if (!ActivatingActor)
    {
        return false;
    }

    UBlackClockComponent* BlackClock = ActivatingActor->FindComponentByClass<UBlackClockComponent>();
    if (!BlackClock)
    {
        return false;
    }

    const bool bEntered = BlackClock->EnterMemoryReconstruction(MemoryAnchorTag, OriginalMemoryOwnerNPC);
    if (bEntered)
    {
        bHasBeenReconstructed = true;

        if (const UWorld* World = GetWorld())
        {
            if (UGameInstance* GI = World->GetGameInstance())
            {
                if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
                {
                    if (MemoryAnchorTag.IsValid())
                    {
                        Narrative->RecordRecoveredMemory(MemoryAnchorTag, OriginalMemoryOwnerNPC);
                        Narrative->AddOrMutateEvidence(MemoryAnchorTag, RecoveredMemorySummary, false);
                    }
                }
                if (UEdrathTelemetrySubsystem* Telemetry = GI->GetSubsystem<UEdrathTelemetrySubsystem>())
                {
                    Telemetry->RecordBreadcrumb(
                        TEXT("MemoryReconstruction"),
                        FString::Printf(TEXT("Reconstructed anchor %s owned by %s"),
                            *MemoryAnchorTag.ToString(), *OriginalMemoryOwnerNPC.ToString()));
                }
            }
        }

        OnReconstructionActivated.Broadcast(MemoryAnchorTag, OriginalMemoryOwnerNPC, ActivatingActor);
    }

    return bEntered;
}

bool AMemoryReconstructionAnchor::CanInteract_Implementation(AActor* Interactor) const
{
    return IsValid(Interactor) && (!bHasBeenReconstructed || bAllowReplay);
}

FText AMemoryReconstructionAnchor::GetInteractionPrompt_Implementation(AActor*) const
{
    return FText::Format(
        NSLOCTEXT("EdrathInteraction", "ReconstructAnchorPrompt", "[E] Reconstruct Memory ({0})"),
        DisplayTitle);
}

FText AMemoryReconstructionAnchor::GetInteractionTargetName_Implementation() const
{
    return DisplayTitle;
}

bool AMemoryReconstructionAnchor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    return ActivateMemoryReconstruction(Interactor);
}
