#include "BlackClock/BlackClockComponent.h"
#include "BlackClock/EchoCombatComponent.h"
#include "BlackClock/PossibilityShiftActor.h"
#include "Character/KaelCharacter.h"
#include "Core/EdrathHardwareOptimizationSubsystem.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Core/EdrathVisualFXSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

UBlackClockComponent::UBlackClockComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    ActionHistoryBuffer.Reserve(MaxBufferFrames);
}

void UBlackClockComponent::UpdateTickDormancy()
{
    const bool bNeedsTick = (ActiveTimelineState == ETimelineState::RejectedTimeline) ||
        (CurrentClockStability < MaxClockStability);
    SetComponentTickEnabled(bNeedsTick);
}

void UBlackClockComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (ActiveTimelineState == ETimelineState::PresentTimeline)
    {
        const float PrevStability = CurrentClockStability;
        CurrentClockStability = FMath::Min(MaxClockStability, CurrentClockStability + StabilityRegenPerSecond * DeltaTime);
        if (!FMath::IsNearlyEqual(PrevStability, CurrentClockStability))
        {
            OnClockStabilityChanged.Broadcast(CurrentClockStability, MaxClockStability);
        }
        UpdateTickDormancy();
    }
    else if (ActiveTimelineState == ETimelineState::RejectedTimeline)
    {
        const float PrevStability = CurrentClockStability;
        CurrentClockStability = FMath::Max(0.0f, CurrentClockStability - 2.5f * DeltaTime);
        if (!FMath::IsNearlyEqual(PrevStability, CurrentClockStability))
        {
            OnClockStabilityChanged.Broadcast(CurrentClockStability, MaxClockStability);
        }
        if (CurrentClockStability <= 0.0f)
        {
            const AKaelCharacter* KaelOwner = Cast<AKaelCharacter>(GetOwner());
            const EEdrathRegion ActiveRegion = KaelOwner ? KaelOwner->CurrentRegion : EEdrathRegion::Veyl;
            TogglePossibilityShift(ActiveRegion);
        }
    }
}

bool UBlackClockComponent::TogglePossibilityShift(EEdrathRegion CurrentRegion)
{
    AActor* Owner = GetOwner();
    if (!Owner || !GetWorld())
    {
        return false;
    }
    if (ActiveTimelineState == ETimelineState::PresentTimeline)
    {
        if (CurrentClockStability < PossibilityShiftStabilityCost)
        {
            return false;
        }
        CurrentClockStability -= PossibilityShiftStabilityCost;
        ActiveTimelineState = ETimelineState::RejectedTimeline;
        if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
        {
            if (UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>())
            {
                Narrative->RegisterBlackClockActivation(CurrentRegion, 5.0f);
            }
            if (UEdrathTelemetrySubsystem* Telemetry = GameInstance->GetSubsystem<UEdrathTelemetrySubsystem>())
            {
                Telemetry->RecordClockInstabilityEvent(CurrentRegion, 5.0f, Owner->GetActorLocation());
            }
        }
    }
    else
    {
        ActiveTimelineState = ETimelineState::PresentTimeline;
    }
    if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
    {
        if (UEdrathHardwareOptimizationSubsystem* HardwareOptimization =
            GameInstance->GetSubsystem<UEdrathHardwareOptimizationSubsystem>())
        {
            HardwareOptimization->OptimizeTimelineMemoryFootprint(ActiveTimelineState);
        }
        if (UEdrathVisualFXSubsystem* VisualFX = GameInstance->GetSubsystem<UEdrathVisualFXSubsystem>())
        {
            VisualFX->ApplyTimelineStateVFX(ActiveTimelineState);
            VisualFX->UpdateClockInstabilityDesaturation(MaxClockStability > 0.0f ? (CurrentClockStability / MaxClockStability) : 1.0f);
        }
    }

    const FVector OwnerLoc = Owner->GetActorLocation();
    const float MaxRadiusSq = FMath::Square(FMath::Max(0.0f, PossibilityWaveMaxRadius));
    const TArray<TWeakObjectPtr<APossibilityShiftActor>>& RegisteredActors = APossibilityShiftActor::GetRegisteredShiftActors();
    if (!RegisteredActors.IsEmpty())
    {
        for (const TWeakObjectPtr<APossibilityShiftActor>& ShiftPtr : RegisteredActors)
        {
            if (APossibilityShiftActor* ShiftActor = ShiftPtr.Get())
            {
                if (ShiftActor->GetWorld() == GetWorld() &&
                    FVector::DistSquared(OwnerLoc, ShiftActor->GetActorLocation()) <= MaxRadiusSq)
                {
                    ShiftActor->ApplyTimelineState(ActiveTimelineState);
                }
            }
        }
    }
    else
    {
        TArray<AActor*> ShiftActors;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), APossibilityShiftActor::StaticClass(), ShiftActors);
        for (AActor* Actor : ShiftActors)
        {
            if (APossibilityShiftActor* ShiftActor = Cast<APossibilityShiftActor>(Actor))
            {
                if (FVector::DistSquared(OwnerLoc, ShiftActor->GetActorLocation()) <= MaxRadiusSq)
                {
                    ShiftActor->ApplyTimelineState(ActiveTimelineState);
                }
            }
        }
    }
    UpdateTickDormancy();
    OnClockStabilityChanged.Broadcast(CurrentClockStability, MaxClockStability);
    OnTimelineStateShifted.Broadcast(ActiveTimelineState, OwnerLoc, PossibilityWaveMaxRadius);
    return true;
}

bool UBlackClockComponent::EnterMemoryReconstruction(FGameplayTag MemoryAnchorTag, FName OriginalMemoryOwnerNPC)
{
    if (!GetWorld() || !GetWorld()->GetGameInstance())
    {
        return false;
    }
    ActiveTimelineState = ETimelineState::MemoryReconstruction;
    if (UEdrathNarrativeSubsystem* Narrative = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>())
    {
        Narrative->RecordRecoveredMemory(MemoryAnchorTag, OriginalMemoryOwnerNPC);
    }
    if (UEdrathHardwareOptimizationSubsystem* HardwareOptimization =
        GetWorld()->GetGameInstance()->GetSubsystem<UEdrathHardwareOptimizationSubsystem>())
    {
        HardwareOptimization->OptimizeTimelineMemoryFootprint(ActiveTimelineState);
    }
    if (UEdrathVisualFXSubsystem* VisualFX = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathVisualFXSubsystem>())
    {
        VisualFX->ApplyTimelineStateVFX(ActiveTimelineState);
    }
    UpdateTickDormancy();
    OnTimelineStateShifted.Broadcast(ActiveTimelineState, GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, PossibilityWaveMaxRadius);
    return true;
}

bool UBlackClockComponent::ExitMemoryReconstruction()
{
    if (ActiveTimelineState != ETimelineState::MemoryReconstruction)
    {
        return false;
    }

    ActiveTimelineState = ETimelineState::PresentTimeline;
    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        if (UEdrathHardwareOptimizationSubsystem* HardwareOptimization =
            GetWorld()->GetGameInstance()->GetSubsystem<UEdrathHardwareOptimizationSubsystem>())
        {
            HardwareOptimization->OptimizeTimelineMemoryFootprint(ActiveTimelineState);
        }
        if (UEdrathVisualFXSubsystem* VisualFX = GetWorld()->GetGameInstance()->GetSubsystem<UEdrathVisualFXSubsystem>())
        {
            VisualFX->ApplyTimelineStateVFX(ActiveTimelineState);
        }
    }

    UpdateTickDormancy();
    OnTimelineStateShifted.Broadcast(
        ActiveTimelineState,
        GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector,
        PossibilityWaveMaxRadius);
    return true;
}

void UBlackClockComponent::RecordCombatFrame(FName MontageSection, float BaseDamage)
{
    if (!GetOwner() || !GetWorld())
    {
        return;
    }
    FEchoActionFrame Frame;
    Frame.WorldPosition = GetOwner()->GetActorLocation();
    Frame.WorldRotation = GetOwner()->GetActorRotation();
    Frame.ActionMontageSection = MontageSection;
    Frame.BaseDamage = BaseDamage;
    Frame.TimestampSeconds = GetWorld()->GetTimeSeconds();
    if (ActionHistoryBuffer.Num() >= MaxBufferFrames)
    {
        ActionHistoryBuffer.RemoveAt(0, 1, EAllowShrinking::No);
    }
    ActionHistoryBuffer.Add(MoveTemp(Frame));
}

bool UBlackClockComponent::InterpolateFrameAtTime(float TargetTimestamp, FEchoActionFrame& OutFrame) const
{
    if (ActionHistoryBuffer.IsEmpty())
    {
        return false;
    }

    // Boundary edge cases: clamped to buffer bounds
    if (ActionHistoryBuffer.Num() == 1 || TargetTimestamp <= ActionHistoryBuffer[0].TimestampSeconds)
    {
        OutFrame = ActionHistoryBuffer[0];
        return true;
    }

    if (TargetTimestamp >= ActionHistoryBuffer.Last().TimestampSeconds)
    {
        OutFrame = ActionHistoryBuffer.Last();
        return true;
    }

    // Scan for bounding adjacent frames
    for (int32 Index = 0; Index < ActionHistoryBuffer.Num() - 1; ++Index)
    {
        const FEchoActionFrame& FrameA = ActionHistoryBuffer[Index];
        const FEchoActionFrame& FrameB = ActionHistoryBuffer[Index + 1];

        if (TargetTimestamp >= FrameA.TimestampSeconds && TargetTimestamp <= FrameB.TimestampSeconds)
        {
            const float TimeDelta = FrameB.TimestampSeconds - FrameA.TimestampSeconds;
            const float Alpha = (TimeDelta > KINDA_SMALL_NUMBER)
                ? FMath::Clamp((TargetTimestamp - FrameA.TimestampSeconds) / TimeDelta, 0.0f, 1.0f)
                : 0.0f;

            OutFrame.WorldPosition = FMath::Lerp(FrameA.WorldPosition, FrameB.WorldPosition, Alpha);
            OutFrame.WorldRotation = FQuat::Slerp(FrameA.WorldRotation.Quaternion(), FrameB.WorldRotation.Quaternion(), Alpha).Rotator();
            OutFrame.BaseDamage = FMath::Lerp(FrameA.BaseDamage, FrameB.BaseDamage, Alpha);
            OutFrame.ActionMontageSection = (Alpha < 0.5f) ? FrameA.ActionMontageSection : FrameB.ActionMontageSection;
            OutFrame.TimestampSeconds = TargetTimestamp;
            return true;
        }
    }

    OutFrame = ActionHistoryBuffer.Last();
    return true;
}

void UBlackClockComponent::RestoreStability(float Amount)
{
    CurrentClockStability = FMath::Clamp(CurrentClockStability + Amount, 0.0f, MaxClockStability);
    OnClockStabilityChanged.Broadcast(CurrentClockStability, MaxClockStability);
    UpdateTickDormancy();
}

void UBlackClockComponent::SetClockStability(float NewStability)
{
    CurrentClockStability = FMath::Clamp(NewStability, 0.0f, MaxClockStability);
    OnClockStabilityChanged.Broadcast(CurrentClockStability, MaxClockStability);
    UpdateTickDormancy();
}

bool UBlackClockComponent::TriggerEchoStrike(float SecondsAgo, EEdrathRegion CurrentRegion, FEchoActionFrame& OutEchoFrame)
{
    if (CurrentClockStability < EchoStrikeStabilityCost || ActionHistoryBuffer.IsEmpty() || !GetWorld())
    {
        return false;
    }
    const float TargetTimestamp = GetWorld()->GetTimeSeconds() - FMath::Max(0.0f, SecondsAgo);

    if (!InterpolateFrameAtTime(TargetTimestamp, OutEchoFrame))
    {
        return false;
    }

    CurrentClockStability -= EchoStrikeStabilityCost;
    OnClockStabilityChanged.Broadcast(CurrentClockStability, MaxClockStability);
    UpdateTickDormancy();

    if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GameInstance->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            Narrative->RegisterBlackClockActivation(CurrentRegion, 2.0f);
        }
    }
    OnEchoGhostSpawned.Broadcast(OutEchoFrame);
    if (GetOwner())
    {
        if (UEdrathEchoCombatComponent* EchoCombat = GetOwner()->FindComponentByClass<UEdrathEchoCombatComponent>())
        {
            EchoCombat->SpawnVisualGhostStrike(OutEchoFrame);
        }
    }
    return true;
}
