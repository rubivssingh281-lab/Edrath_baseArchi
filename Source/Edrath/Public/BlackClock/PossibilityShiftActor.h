#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EdrathTypes.h"
#include "PossibilityShiftActor.generated.h"

class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftActorTimelineChanged, ETimelineState, NewState);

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

    UFUNCTION(BlueprintPure, Category="Edrath|PossibilityShift")
    bool IsInRejectedTimeline() const { return CurrentState == ETimelineState::RejectedTimeline; }

    UPROPERTY(BlueprintAssignable, Category="Edrath|PossibilityShift")
    FOnShiftActorTimelineChanged OnTimelineStateApplied;

    /** Returns live weak registry of PossibilityShiftActors to avoid world-wide GetAllActorsOfClass scans. */
    static const TArray<TWeakObjectPtr<APossibilityShiftActor>>& GetRegisteredShiftActors();

    /** Returns total live PossibilityShiftActors currently registered across the world. */
    UFUNCTION(BlueprintPure, Category="Edrath|PossibilityShift")
    static int32 GetRegisteredShiftActorCount();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    ETimelineState CurrentState = ETimelineState::PresentTimeline;
};
