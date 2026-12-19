#include "World/TimeLoopSettlementManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

ATimeLoopSettlementManager::ATimeLoopSettlementManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ATimeLoopSettlementManager::BeginPlay()
{
    Super::BeginPlay();
    ResolveNarrativeSubsystem();
}

UEdrathNarrativeSubsystem* ATimeLoopSettlementManager::ResolveNarrativeSubsystem() const
{
    if (!NarrativeSubsystem.IsValid() && GetWorld() && GetWorld()->GetGameInstance())
    {
        NarrativeSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>();
    }
    return NarrativeSubsystem.Get();
}

void ATimeLoopSettlementManager::AdvanceSettlementDay()
{
    if (UEdrathNarrativeSubsystem* Narrative = ResolveNarrativeSubsystem())
    {
        Narrative->AdvanceSettlementDay();
        OnSettlementDayAdvanced.Broadcast(GetCurrentSettlementDay(), GetRemainingLoopDays());
    }
}

void ATimeLoopSettlementManager::BreakSettlementLoop()
{
    if (UEdrathNarrativeSubsystem* Narrative = ResolveNarrativeSubsystem())
    {
        Narrative->BreakAct1SettlementLoop();
        OnSettlementLoopBroken.Broadcast();
    }
}

bool ATimeLoopSettlementManager::IsLoopBroken() const
{
    const UEdrathNarrativeSubsystem* Narrative = ResolveNarrativeSubsystem();
    return Narrative && Narrative->IsSettlementLoopBroken();
}

int32 ATimeLoopSettlementManager::GetCurrentSettlementDay() const
{
    const UEdrathNarrativeSubsystem* Narrative = ResolveNarrativeSubsystem();
    return Narrative ? Narrative->GetCurrentSettlementLoopDay() : 1;
}

int32 ATimeLoopSettlementManager::GetRemainingLoopDays() const
{
    if (IsLoopBroken())
    {
        return 0;
    }
    return FMath::Max(0, 7 - GetCurrentSettlementDay());
}

float ATimeLoopSettlementManager::GetLoopProgressRatio() const
{
    if (IsLoopBroken())
    {
        return 1.0f;
    }
    return FMath::Clamp(static_cast<float>(GetCurrentSettlementDay()) / 7.0f, 0.0f, 1.0f);
}
