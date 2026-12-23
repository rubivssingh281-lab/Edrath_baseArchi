#include "World/Act1GorgeBridgeActor.h"
#include "World/Act1PreAlphaSliceDirector.h"
#include "BlackClock/BlackClockComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AAct1GorgeBridgeActor::AAct1GorgeBridgeActor()
{
    ProximityTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ProximityTrigger"));
    ProximityTrigger->SetupAttachment(RootComponent);
    ProximityTrigger->InitBoxExtent(FVector(300.0f, 400.0f, 200.0f));
    ProximityTrigger->SetCollisionProfileName(TEXT("Trigger"));

    bPlayerNearChasm = false;
}

void AAct1GorgeBridgeActor::BeginPlay()
{
    Super::BeginPlay();

    if (ProximityTrigger)
    {
        ProximityTrigger->OnComponentBeginOverlap.AddDynamic(this, &AAct1GorgeBridgeActor::HandleProximityBeginOverlap);
        ProximityTrigger->OnComponentEndOverlap.AddDynamic(this, &AAct1GorgeBridgeActor::HandleProximityEndOverlap);
    }

    if (!BoundDirector.IsValid() && GetWorld())
    {
        AActor* FoundDirector = UGameplayStatics::GetActorOfClass(GetWorld(), AAct1PreAlphaSliceDirector::StaticClass());
        if (FoundDirector)
        {
            BindToDirector(Cast<AAct1PreAlphaSliceDirector>(FoundDirector));
        }
    }
}

void AAct1GorgeBridgeActor::ApplyTimelineState(ETimelineState NewState)
{
    Super::ApplyTimelineState(NewState);

    OnBridgeTimelineShifted.Broadcast(this, NewState);

    if (BoundDirector.IsValid())
    {
        BoundDirector->RefreshZoneState();
    }
}

void AAct1GorgeBridgeActor::HandleProximityBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    if (OtherActor && OtherActor == PlayerPawn)
    {
        bPlayerNearChasm = true;
    }
}

void AAct1GorgeBridgeActor::HandleProximityEndOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex)
{
    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    if (OtherActor && OtherActor == PlayerPawn)
    {
        bPlayerNearChasm = false;
    }
}

void AAct1GorgeBridgeActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (ProximityTrigger)
    {
        ProximityTrigger->OnComponentBeginOverlap.RemoveDynamic(this, &AAct1GorgeBridgeActor::HandleProximityBeginOverlap);
        ProximityTrigger->OnComponentEndOverlap.RemoveDynamic(this, &AAct1GorgeBridgeActor::HandleProximityEndOverlap);
    }
    Super::EndPlay(EndPlayReason);
}

void AAct1GorgeBridgeActor::BindToDirector(AAct1PreAlphaSliceDirector* InDirector)
{
    BoundDirector = InDirector;
}

bool AAct1GorgeBridgeActor::CanInteract_Implementation(AActor* Interactor) const
{
    return Interactor != nullptr && Interactor->FindComponentByClass<UBlackClockComponent>() != nullptr;
}

FText AAct1GorgeBridgeActor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
    if (!CanInteract_Implementation(Interactor))
    {
        return NSLOCTEXT("Edrath", "BridgeNeedsClockPrompt", "Requires Black Clock Resonance");
    }
    return IsPassable()
        ? NSLOCTEXT("Edrath", "BridgeReturnPresentPrompt", "[E] Collapse Bridge to Present Timeline")
        : NSLOCTEXT("Edrath", "BridgeShiftRejectedPrompt", "[E] Restore Gorge Bridge (Black Clock)");
}

FText AAct1GorgeBridgeActor::GetInteractionTargetName_Implementation() const
{
    return NSLOCTEXT("Edrath", "BridgeTargetName", "Shattered Gorge Bridge");
}

bool AAct1GorgeBridgeActor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    return ShiftBridgeWithClock(Interactor);
}

bool AAct1GorgeBridgeActor::ShiftBridgeWithClock(AActor* Interactor)
{
    if (!CanInteract_Implementation(Interactor))
    {
        return false;
    }

    UBlackClockComponent* BlackClock = Interactor->FindComponentByClass<UBlackClockComponent>();
    if (!BlackClock || !BlackClock->TogglePossibilityShift(EEdrathRegion::Veyl))
    {
        return false;
    }

    const ETimelineState TargetState = BlackClock->GetActiveTimelineState();
    if (GetCurrentActorTimelineState() != TargetState)
    {
        ApplyTimelineState(TargetState);
    }
    return true;
}
