#include "Camera/EdrathInteriorTransitionVolume.h"
#include "Camera/EdrathDualCameraComponent.h"
#include "Core/EdrathAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AEdrathInteriorTransitionVolume::AEdrathInteriorTransitionVolume()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    InteriorBoundsBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteriorBoundsBox"));
    RootComponent = InteriorBoundsBox;
    InteriorBoundsBox->SetBoxExtent(FVector(600.0f, 600.0f, 350.0f));
    InteriorBoundsBox->SetCollisionProfileName(TEXT("Trigger"));

    DoorwayEntryArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("DoorwayEntryArrow"));
    DoorwayEntryArrow->SetupAttachment(RootComponent);
    DoorwayEntryArrow->ArrowColor = FColor::Cyan;
    DoorwayEntryArrow->ArrowSize = 1.5f;
    DoorwayEntryArrow->bTreatAsASprite = true;
}

void AEdrathInteriorTransitionVolume::BeginPlay()
{
    Super::BeginPlay();
    if (InteriorBoundsBox)
    {
        InteriorBoundsBox->OnComponentBeginOverlap.AddDynamic(this, &AEdrathInteriorTransitionVolume::OnInteriorOverlapBegin);
        InteriorBoundsBox->OnComponentEndOverlap.AddDynamic(this, &AEdrathInteriorTransitionVolume::OnInteriorOverlapEnd);
    }

    CacheRoofMeshes();
    CurrentRoofOpacity = 1.0f;
    TargetRoofOpacity = 1.0f;
    bIsFadingRoof = false;
    ApplyRoofMaterialOpacity(1.0f);
    SetActorTickEnabled(false);
}

void AEdrathInteriorTransitionVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (InteriorBoundsBox)
    {
        InteriorBoundsBox->OnComponentBeginOverlap.RemoveDynamic(this, &AEdrathInteriorTransitionVolume::OnInteriorOverlapBegin);
        InteriorBoundsBox->OnComponentEndOverlap.RemoveDynamic(this, &AEdrathInteriorTransitionVolume::OnInteriorOverlapEnd);
    }
    CachedRoofMeshes.Empty();
    Super::EndPlay(EndPlayReason);
}

void AEdrathInteriorTransitionVolume::CacheRoofMeshes()
{
    CachedRoofMeshes.Reset();
    for (AActor* RoofActor : RoofActorsToToggle)
    {
        if (!RoofActor)
        {
            continue;
        }
        TArray<UMeshComponent*> MeshComponents;
        RoofActor->GetComponents<UMeshComponent>(MeshComponents);
        for (UMeshComponent* Mesh : MeshComponents)
        {
            if (Mesh)
            {
                CachedRoofMeshes.Add(Mesh);
            }
        }
    }
}

void AEdrathInteriorTransitionVolume::OnInteriorOverlapBegin(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*,
    int32, bool, const FHitResult&)
{
    if (!OtherActor || bPlayerInside)
    {
        return;
    }

    if (UEdrathDualCameraComponent* DualCamera = OtherActor->FindComponentByClass<UEdrathDualCameraComponent>())
    {
        bPlayerInside = true;
        DualCamera->SetCameraPerspective(EEdrathCameraMode::InteriorThirdPerson, this);
        InteriorEntryTimestampSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

        if (GetWorld() && GetWorld()->GetGameInstance())
        {
            if (UEdrathAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathAudioSubsystem>())
            {
                Audio->SetCameraPerspectiveAudioMode(EEdrathCameraMode::InteriorThirdPerson);
            }
        }

        // Initiate smooth dithered roof fade-out
        TargetRoofOpacity = 0.0f;
        bIsFadingRoof = true;
        SetActorTickEnabled(true);

        OnInteriorTransitionStateChanged.Broadcast(true, this);
    }
}

void AEdrathInteriorTransitionVolume::OnInteriorOverlapEnd(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32)
{
    if (!OtherActor || !bPlayerInside)
    {
        return;
    }

    if (UEdrathDualCameraComponent* DualCamera = OtherActor->FindComponentByClass<UEdrathDualCameraComponent>())
    {
        bPlayerInside = false;
        DualCamera->SetCameraPerspective(EEdrathCameraMode::ExteriorBirdsEye, this);

        // Initiate smooth dithered roof fade-in: immediately unhide actors so fade is visible
        for (AActor* RoofActor : RoofActorsToToggle)
        {
            if (RoofActor)
            {
                RoofActor->SetActorHiddenInGame(false);
            }
        }

        TargetRoofOpacity = 1.0f;
        bIsFadingRoof = true;
        SetActorTickEnabled(true);

        if (GetWorld() && GetWorld()->GetGameInstance())
        {
            if (UEdrathAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathAudioSubsystem>())
            {
                Audio->SetCameraPerspectiveAudioMode(EEdrathCameraMode::ExteriorBirdsEye);
            }

            // Crown of Winter Simulated Exterior Time Advancement
            if (bIsCrownOfWinterTimeDilatedInterior)
            {
                const int32 ExteriorDays = GetSimulatedElapsedExteriorDays();
                if (ExteriorDays > 0)
                {
                    if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
                    {
                        Narrative->AdvanceExteriorTimeDays(ExteriorDays);
                    }
                }
            }
        }

        OnInteriorTransitionStateChanged.Broadcast(false, this);
    }
}

int32 AEdrathInteriorTransitionVolume::GetSimulatedElapsedExteriorDays() const
{
    if (!bIsCrownOfWinterTimeDilatedInterior || !GetWorld())
    {
        return 0;
    }
    const double SecondsSpentInside = FMath::Max(0.0, GetWorld()->GetTimeSeconds() - InteriorEntryTimestampSeconds);
    return FMath::RoundToInt(SecondsSpentInside * SimulatedDaysPerInteriorSecond);
}

void AEdrathInteriorTransitionVolume::ApplyRoofMaterialOpacity(float Opacity)
{
    if (CachedRoofMeshes.IsEmpty() && !RoofActorsToToggle.IsEmpty())
    {
        CacheRoofMeshes();
    }

    for (const TWeakObjectPtr<UMeshComponent>& MeshPtr : CachedRoofMeshes)
    {
        if (UMeshComponent* Mesh = MeshPtr.Get())
        {
            Mesh->SetScalarParameterValueOnMaterials(RoofOpacityMaterialParamName, Opacity);
        }
    }
}

void AEdrathInteriorTransitionVolume::UpdateRoofFade(float DeltaTime)
{
    if (!bIsFadingRoof)
    {
        SetActorTickEnabled(false);
        return;
    }

    const float Step = DeltaTime / FMath::Max(0.01f, RoofFadeDuration);
    if (CurrentRoofOpacity < TargetRoofOpacity)
    {
        CurrentRoofOpacity = FMath::Min(CurrentRoofOpacity + Step, TargetRoofOpacity);
    }
    else
    {
        CurrentRoofOpacity = FMath::Max(CurrentRoofOpacity - Step, TargetRoofOpacity);
    }

    ApplyRoofMaterialOpacity(CurrentRoofOpacity);

    // When fully faded out, hide actors to save render passes and halt idle tick
    if (FMath::IsNearlyEqual(CurrentRoofOpacity, 0.0f, 0.01f))
    {
        for (AActor* RoofActor : RoofActorsToToggle)
        {
            if (RoofActor)
            {
                RoofActor->SetActorHiddenInGame(true);
            }
        }
        bIsFadingRoof = false;
        SetActorTickEnabled(false);
    }
    else if (FMath::IsNearlyEqual(CurrentRoofOpacity, 1.0f, 0.01f))
    {
        bIsFadingRoof = false;
        SetActorTickEnabled(false);
    }
}

void AEdrathInteriorTransitionVolume::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateRoofFade(DeltaTime);
}
