#include "BlackClock/PossibilityShiftActor.h"
#include "Components/StaticMeshComponent.h"

namespace
{
    TArray<TWeakObjectPtr<APossibilityShiftActor>> GRegisteredShiftActors;
}

APossibilityShiftActor::APossibilityShiftActor()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;
    PresentTimelineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PresentTimelineMesh"));
    PresentTimelineMesh->SetupAttachment(SceneRoot);
    RejectedTimelineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RejectedTimelineMesh"));
    RejectedTimelineMesh->SetupAttachment(SceneRoot);
}

const TArray<TWeakObjectPtr<APossibilityShiftActor>>& APossibilityShiftActor::GetRegisteredShiftActors()
{
    return GRegisteredShiftActors;
}

int32 APossibilityShiftActor::GetRegisteredShiftActorCount()
{
    int32 LiveCount = 0;
    for (const TWeakObjectPtr<APossibilityShiftActor>& Ptr : GRegisteredShiftActors)
    {
        if (Ptr.IsValid())
        {
            ++LiveCount;
        }
    }
    return LiveCount;
}

void APossibilityShiftActor::BeginPlay()
{
    Super::BeginPlay();
    GRegisteredShiftActors.AddUnique(this);
    ApplyTimelineState(ETimelineState::PresentTimeline);
}

void APossibilityShiftActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GRegisteredShiftActors.RemoveSingleSwap(this);
    GRegisteredShiftActors.RemoveAllSwap([](const TWeakObjectPtr<APossibilityShiftActor>& Ptr)
    {
        return !Ptr.IsValid();
    });
    Super::EndPlay(EndPlayReason);
}

void APossibilityShiftActor::ApplyTimelineState(ETimelineState NewState)
{
    CurrentState = NewState;
    const bool bRejected = NewState == ETimelineState::RejectedTimeline;
    PresentTimelineMesh->SetVisibility(!bRejected, true);
    PresentTimelineMesh->SetCollisionEnabled(bRejected ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
    RejectedTimelineMesh->SetVisibility(bRejected, true);
    RejectedTimelineMesh->SetCollisionEnabled(bRejected ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    OnTimelineStateApplied.Broadcast(CurrentState);
}
