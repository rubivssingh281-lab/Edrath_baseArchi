#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimeLoopSettlementManager.generated.h"

class UEdrathNarrativeSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSettlementDayAdvanced, int32, CurrentDay, int32, RemainingDays);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSettlementLoopBrokenSignature);

UCLASS()
class EDRATH_API ATimeLoopSettlementManager : public AActor
{
    GENERATED_BODY()

public:
    ATimeLoopSettlementManager();

    UFUNCTION(BlueprintCallable, Category="Edrath|Act1")
    void AdvanceSettlementDay();

    UFUNCTION(BlueprintCallable, Category="Edrath|Act1")
    void BreakSettlementLoop();

    UFUNCTION(BlueprintPure, Category="Edrath|Act1")
    bool IsLoopBroken() const;

    UFUNCTION(BlueprintPure, Category="Edrath|Act1")
    int32 GetCurrentSettlementDay() const;

    UFUNCTION(BlueprintPure, Category="Edrath|Act1")
    int32 GetRemainingLoopDays() const;

    /** Normalized loop progression across the 7-day settlement cycle [0.0 .. 1.0]. */
    UFUNCTION(BlueprintPure, Category="Edrath|Act1")
    float GetLoopProgressRatio() const;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Act1")
    FOnSettlementDayAdvanced OnSettlementDayAdvanced;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Act1")
    FOnSettlementLoopBrokenSignature OnSettlementLoopBroken;

protected:
    virtual void BeginPlay() override;

private:
    UEdrathNarrativeSubsystem* ResolveNarrativeSubsystem() const;
    mutable TWeakObjectPtr<UEdrathNarrativeSubsystem> NarrativeSubsystem;
};
