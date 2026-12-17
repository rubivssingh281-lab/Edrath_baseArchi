#include "BlackClock/EchoCombatComponent.h"
#include "BlackClock/EdrathCombatFeedbackSubsystem.h"
#include "Core/EdrathChronalCombatInterface.h"
#include "Character/KaelCharacter.h"
#include "BlackClock/BlackClockComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"

UEdrathEchoCombatComponent::UEdrathEchoCombatComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickInterval = 0.0f;
}

void UEdrathEchoCombatComponent::UpdateTickDormancy()
{
    SetComponentTickEnabled(CurrentState != ECombatActionState::Idle);
}

void UEdrathEchoCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (CurrentState != ECombatActionState::Idle)
    {
        StateTimeRemaining -= DeltaTime;
        if (StateTimeRemaining <= 0.0f)
        {
            SetCombatState(ECombatActionState::Idle, 0.0f);
        }
    }
    UpdateTickDormancy();
}

void UEdrathEchoCombatComponent::SetCombatState(ECombatActionState NewState, float Duration)
{
    CurrentState = NewState;
    StateTimeRemaining = Duration;
    UpdateTickDormancy();

    if (OnCombatActionStateChanged.IsBound())
    {
        OnCombatActionStateChanged.Broadcast(CurrentState);
    }
}

bool UEdrathEchoCombatComponent::ExecuteAttackCombo(int32 ComboIndex, float BaseDamage)
{
    if (CurrentState == ECombatActionState::Dodging || CurrentState == ECombatActionState::Staggered)
    {
        return false;
    }

    if (AKaelCharacter* Kael = Cast<AKaelCharacter>(GetOwner()))
    {
        if (!Kael->ConsumeStamina(AttackStaminaCost))
        {
            return false;
        }

        const int32 ClampedStep = FMath::Clamp(ComboIndex, 1, 3);
        const float StepDamageMultipliers[3] = { 1.0f, 1.20f, 1.55f };
        const float StepPoiseDamages[3] = { 25.0f, 35.0f, 55.0f };
        const float EffectiveDamage = FMath::Max(0.0f, BaseDamage) * StepDamageMultipliers[ClampedStep - 1];
        const float EffectivePoise = StepPoiseDamages[ClampedStep - 1];

        const FName SectionName = FName(*FString::Printf(TEXT("Slash_Combo_%02d"), ClampedStep));
        if (Kael->BlackClockComponent)
        {
            Kael->BlackClockComponent->RecordCombatFrame(SectionName, EffectiveDamage);
        }

        SetCombatState(ECombatActionState::Attacking, 0.45f);
        PerformMeleeSwordSweep(EffectiveDamage, EffectivePoise, ClampedStep);
        return true;
    }

    return false;
}

int32 UEdrathEchoCombatComponent::PerformMeleeSwordSweep(
    float BaseDamage,
    float BasePoiseDamage,
    int32 ComboStep,
    float SweepRadius,
    float ReachDistance)
{
    LastMeleeHitCount = 0;
    AActor* OwnerActor = GetOwner();
    UWorld* World = GetWorld();
    if (!OwnerActor || !World)
    {
        return 0;
    }

    const FVector Start = OwnerActor->GetActorLocation();
    const FVector End = Start + (OwnerActor->GetActorForwardVector() * ReachDistance);
    TArray<FHitResult> HitResults;
    const FCollisionShape SweepShape = FCollisionShape::MakeSphere(SweepRadius);
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(EdrathMeleeSwordSweep), false, OwnerActor);

    if (World->SweepMultiByChannel(HitResults, Start, End, FQuat::Identity, ECC_Pawn, SweepShape, Params))
    {
        TSet<AActor*> HitActors;
        for (const FHitResult& Hit : HitResults)
        {
            AActor* TargetActor = Hit.GetActor();
            if (TargetActor && TargetActor != OwnerActor && !HitActors.Contains(TargetActor))
            {
                HitActors.Add(TargetActor);
                const float DamageDealt = DeliverChronalStrikeToTarget(TargetActor, BaseDamage, BasePoiseDamage, false);
                ++LastMeleeHitCount;
                if (OnMeleeSwordSweepHit.IsBound())
                {
                    OnMeleeSwordSweepHit.Broadcast(TargetActor, DamageDealt, ComboStep);
                }
            }
        }
    }

    return LastMeleeHitCount;
}

bool UEdrathEchoCombatComponent::ExecuteDodgeRoll(float InDodgeDuration)
{
    if (CurrentState == ECombatActionState::Staggered)
    {
        return false;
    }

    if (AKaelCharacter* Kael = Cast<AKaelCharacter>(GetOwner()))
    {
        if (!Kael->ConsumeStamina(DodgeStaminaCost))
        {
            return false;
        }

        SetCombatState(ECombatActionState::Dodging, FMath::Max(0.2f, InDodgeDuration));
        return true;
    }

    return false;
}

bool UEdrathEchoCombatComponent::ExecuteParry(float InParryWindow)
{
    if (CurrentState != ECombatActionState::Idle)
    {
        return false;
    }

    if (AKaelCharacter* Kael = Cast<AKaelCharacter>(GetOwner()))
    {
        if (!Kael->ConsumeStamina(10.0f))
        {
            return false;
        }

        ParryStartTimestampSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
        SetCombatState(ECombatActionState::Parrying, FMath::Clamp(InParryWindow, 0.15f, 0.4f));
        return true;
    }

    return false;
}

bool UEdrathEchoCombatComponent::CheckAndResolveIncomingHit(float IncomingDamage, AActor* Attacker)
{
    if (IsInvulnerable())
    {
        return false;
    }

    if (IsInParryWindow())
    {
        SetCombatState(ECombatActionState::Idle, 0.0f);

        const float CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
        float StabilityReward = ParryStabilityReward;
        bLastParryWasPerfect = false;

        if (UWorld* World = GetWorld())
        {
            if (UGameInstance* GI = World->GetGameInstance())
            {
                if (UEdrathCombatFeedbackSubsystem* Feedback = GI->GetSubsystem<UEdrathCombatFeedbackSubsystem>())
                {
                    bLastParryWasPerfect = Feedback->EvaluatePerfectParryWindow(ParryStartTimestampSeconds, CurrentTime);
                    StabilityReward = Feedback->GetParryClockStabilityReward(bLastParryWasPerfect);
                    const EEdrathImpactSeverity Severity = bLastParryWasPerfect
                        ? EEdrathImpactSeverity::PerfectParry
                        : EEdrathImpactSeverity::HeavyStrike;
                    const FEdrathHitStopProfile Profile = Feedback->TriggerHitStop(Severity, CurrentTime);
                    Feedback->ApplyPerActorHitStopDilation(GetOwner(), Profile.TimeDilationScale, Profile.DurationSeconds);
                    Feedback->ApplyPerActorHitStopDilation(Attacker, Profile.TimeDilationScale, Profile.DurationSeconds);
                }
            }
        }

        // Award stability reward to owner's Black Clock if present
        if (AActor* OwnerActor = GetOwner())
        {
            if (UBlackClockComponent* ClockComp = OwnerActor->FindComponentByClass<UBlackClockComponent>())
            {
                ClockComp->RestoreStability(StabilityReward);
            }
        }

        if (OnSuccessfulParry.IsBound())
        {
            OnSuccessfulParry.Broadcast();
        }
        return false;
    }

    return true;
}

int32 UEdrathEchoCombatComponent::PerformGhostStrikePhysicsSweep(const FEchoActionFrame& EchoFrame, float SweepRadius, float ReachDistance)
{
    LastGhostHitCount = 0;
    if (!GetWorld())
    {
        return 0;
    }

    const FVector Start = EchoFrame.WorldPosition;
    const FVector End = Start + (EchoFrame.WorldRotation.Vector() * ReachDistance);
    TArray<FHitResult> HitResults;
    FCollisionShape SweepShape = FCollisionShape::MakeSphere(SweepRadius);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EchoGhostSweep), false, GetOwner());

    const bool bHit = GetWorld()->SweepMultiByChannel(
        HitResults,
        Start,
        End,
        FQuat::Identity,
        ECC_Pawn,
        SweepShape,
        Params
    );

    if (bHit)
    {
        const float DamageToDeal = EchoFrame.BaseDamage * 0.85f;
        UEdrathCombatFeedbackSubsystem* Feedback = nullptr;
        if (UGameInstance* GI = GetWorld()->GetGameInstance())
        {
            Feedback = GI->GetSubsystem<UEdrathCombatFeedbackSubsystem>();
        }
        const float CurrentTime = GetWorld()->GetTimeSeconds();

        TSet<AActor*> ProcessedActors;
        for (const FHitResult& Hit : HitResults)
        {
            AActor* HitActor = Hit.GetActor();
            if (HitActor && HitActor != GetOwner() && !ProcessedActors.Contains(HitActor))
            {
                ProcessedActors.Add(HitActor);
                LastGhostHitCount++;
                if (Feedback)
                {
                    const FEdrathHitStopProfile Profile = Feedback->TriggerHitStop(EEdrathImpactSeverity::EchoResonance, CurrentTime);
                    Feedback->ApplyPerActorHitStopDilation(HitActor, Profile.TimeDilationScale, Profile.DurationSeconds);
                }
                if (HitActor->Implements<UEdrathChronalCombatInterface>())
                {
                    IEdrathChronalCombatInterface::Execute_ReceiveChronalHit(
                        HitActor,
                        DamageToDeal,
                        DamageToDeal * 0.85f,
                        true,
                        GetOwner(),
                        Hit.ImpactPoint);
                }
                if (OnEchoGhostSweepHit.IsBound())
                {
                    OnEchoGhostSweepHit.Broadcast(HitActor, DamageToDeal);
                }
            }
        }
    }

    return LastGhostHitCount;
}

float UEdrathEchoCombatComponent::DeliverChronalStrikeToTarget(AActor* TargetActor, float BaseDamage, float BasePoiseDamage, bool bIsEchoStrike)
{
    if (!IsValid(TargetActor) || TargetActor == GetOwner())
    {
        return 0.0f;
    }

    if (UWorld* World = GetWorld())
    {
        if (UGameInstance* GI = World->GetGameInstance())
        {
            if (UEdrathCombatFeedbackSubsystem* Feedback = GI->GetSubsystem<UEdrathCombatFeedbackSubsystem>())
            {
                const EEdrathImpactSeverity Severity = bIsEchoStrike
                    ? EEdrathImpactSeverity::EchoResonance
                    : (BaseDamage >= 30.0f ? EEdrathImpactSeverity::HeavyStrike : EEdrathImpactSeverity::LightSlash);
                const FEdrathHitStopProfile Profile = Feedback->TriggerHitStop(Severity, World->GetTimeSeconds());
                Feedback->ApplyPerActorHitStopDilation(TargetActor, Profile.TimeDilationScale, Profile.DurationSeconds);
            }
        }
    }

    if (TargetActor->Implements<UEdrathChronalCombatInterface>())
    {
        return IEdrathChronalCombatInterface::Execute_ReceiveChronalHit(
            TargetActor,
            BaseDamage,
            BasePoiseDamage,
            bIsEchoStrike,
            GetOwner(),
            TargetActor->GetActorLocation());
    }

    return 0.0f;
}

void UEdrathEchoCombatComponent::SpawnVisualGhostStrike(const FEchoActionFrame& EchoFrame)
{
    LastGhostStrike = EchoFrame;
    PerformGhostStrikePhysicsSweep(EchoFrame);

    if (OnVisualGhostStrikeRequested.IsBound())
    {
        OnVisualGhostStrikeRequested.Broadcast(LastGhostStrike);
    }
}
