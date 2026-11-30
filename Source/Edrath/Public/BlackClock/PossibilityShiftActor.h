#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EdrathTypes.h"
#include "PossibilityShiftActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class EDRATH_API APossibilityShiftActor : public AActor
{
    GENERATED_BODY()

public:
    APossibilityShiftActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|PossibilityShift")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|PossibilityShift")
    TObjectPtr<UStaticMeshComponent> PresentTimelineMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|PossibilityShift")
    TObjectPtr<UStaticMeshComponent> RejectedTimelineMesh;

    UFUNCTION(BlueprintCallable, Category="Edrath|PossibilityShift")
    virtual void ApplyTimelineState(ETimelineState NewState);

    UFUNCTION(BlueprintPure, Category="Edrath|PossibilityShift")
    ETimelineState GetCurrentActorTimelineState() const { return CurrentState; }

    /** Returns live weak registry of PossibilityShiftActors to avoid world-wide GetAllActorsOfClass scans. */
    static const TArray<TWeakObjectPtr<APossibilityShiftActor>>& GetRegisteredShiftActors();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    ETimelineState CurrentState = ETimelineState::PresentTimeline;
};
