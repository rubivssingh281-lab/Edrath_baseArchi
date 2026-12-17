#include "Character/BattlefieldWraithCharacter.h"
#include "World/Act1PreAlphaSliceDirector.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Core/EdrathGameplayTags.h"

ABattlefieldWraithCharacter::ABattlefieldWraithCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    CurrentHealth = MaxHealth;
    CurrentPoise = MaxPoise;
    bIsStaggered = false;
    bIsDefeated = false;
    ActiveTimelinePhase = ETimelineState::PresentTimeline;
    bTimelinePhasedShieldActive = true;
    DissolveProgress = 0.0f;

    if (GetCapsuleComponent())
    {
        GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
        GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
    }

    if (GetCharacterMovement())
    {
        GetCharacterMovement()->MaxWalkSpeed = 350.0f;
        GetCharacterMovement()->bOrientRotationToMovement = true;
    }
}

void ABattlefieldWraithCharacter::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaxHealth;
    CurrentPoise = MaxPoise;

    if (!BoundDirector.IsValid() && GetWorld())
    {
        AActor* FoundDirector = UGameplayStatics::GetActorOfClass(GetWorld(), AAct1PreAlphaSliceDirector::StaticClass());
        if (FoundDirector)
        {
            BindToDirector(Cast<AAct1PreAlphaSliceDirector>(FoundDirector));
        }
    }

    UpdateTickDormancy();
}

void ABattlefieldWraithCharacter::UpdateTickDormancy()
{
    const bool bNeedsTick = bIsStaggered || (bIsDefeated && DissolveProgress < 1.0f);
    SetActorTickEnabled(bNeedsTick);
}

void ABattlefieldWraithCharacter::CompleteDefeatTransition(bool bWasEchoCombat, float ProjectionDelay)
{
    bIsDefeated = true;
    bIsStaggered = false;
    if (GetCapsuleComponent())
    {
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    OnWraithDefeated.Broadcast(this);
    if (BoundDirector.IsValid())
    {
        if (bWasEchoCombat)
        {
            BoundDirector->RegisterBattlefieldWraithDefeatedUsingEchoCombat(ProjectionDelay);
        }
        else
        {
            BoundDirector->RegisterBattlefieldWraithDefeated();
        }
    }
    UpdateTickDormancy();
}

void ABattlefieldWraithCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bIsStaggered)
    {
        StaggerRemainingTime -= DeltaSeconds;
        if (StaggerRemainingTime <= 0.0f)
        {
            bIsStaggered = false;
            CurrentPoise = MaxPoise;
            bTimelinePhasedShieldActive = (ActiveTimelinePhase == ETimelineState::PresentTimeline);
        }
    }

    if (bIsDefeated && DissolveProgress < 1.0f)
    {
        DissolveProgress = FMath::Clamp(DissolveProgress + DeltaSeconds * 1.5f, 0.0f, 1.0f);
        if (DissolveProgress >= 1.0f)
        {
            SetActorHiddenInGame(true);
            SetActorEnableCollision(false);
        }
    }

    UpdateTickDormancy();
}

bool ABattlefieldWraithCharacter::TakeSlashDamage(float InDamage, AActor* DamageCauser)
{
    if (bIsDefeated)
    {
        return false;
    }

    float EffectiveDamage = InDamage * BaseSlashVulnerabilityMultiplier;
    if (bIsStaggered)
    {
        EffectiveDamage *= 1.5f;
    }
    else if (bTimelinePhasedShieldActive)
    {
        // Shielded wraiths resist 60% of conventional direct slashes
        EffectiveDamage *= 0.4f;
    }

    CurrentHealth = FMath::Max(0.0f, CurrentHealth - EffectiveDamage);

    if (CurrentHealth <= 0.0f)
    {
        CompleteDefeatTransition(false, 0.0f);
    }

    return true;
}

bool ABattlefieldWraithCharacter::TakeEchoStrikeDamage(float InDamage, AActor* DamageCauser, float ProjectionDelay)
{
    if (bIsDefeated)
    {
        return false;
    }

    // Echo Strikes bypass the timeline phase shield and shatter wraith defenses
    const float CriticalDamage = InDamage * EchoStrikeVulnerabilityMultiplier;
    bTimelinePhasedShieldActive = false;
    bIsStaggered = true;
    StaggerRemainingTime = 2.5f;

    CurrentHealth = FMath::Max(0.0f, CurrentHealth - CriticalDamage);
    OnWraithStaggered.Broadcast(this, StaggerRemainingTime);

    if (CurrentHealth <= 0.0f)
    {
        CompleteDefeatTransition(true, ProjectionDelay);
    }
    else
    {
        UpdateTickDormancy();
    }

    return true;
}

void ABattlefieldWraithCharacter::ApplyTimelinePhaseShift(ETimelineState NewPhase)
{
    ActiveTimelinePhase = NewPhase;
    bTimelinePhasedShieldActive = (NewPhase == ETimelineState::PresentTimeline);
}

void ABattlefieldWraithCharacter::BindToDirector(AAct1PreAlphaSliceDirector* InDirector)
{
    BoundDirector = InDirector;
}

float ABattlefieldWraithCharacter::ReceiveChronalHit_Implementation(
    float DamageAmount,
    float PoiseDamage,
    bool bIsEchoStrike,
    AActor* InstigatorActor,
    const FVector&)
{
    const float PrevHealth = CurrentHealth;
    if (bIsEchoStrike)
    {
        CurrentPoise = 0.0f;
        TakeEchoStrikeDamage(DamageAmount, InstigatorActor, 1.2f);
    }
    else
    {
        if (!bIsStaggered && PoiseDamage > 0.0f)
        {
            CurrentPoise = FMath::Max(0.0f, CurrentPoise - PoiseDamage);
            if (CurrentPoise <= 0.0f)
            {
                bIsStaggered = true;
                bTimelinePhasedShieldActive = false;
                StaggerRemainingTime = 2.0f;
                OnWraithStaggered.Broadcast(this, StaggerRemainingTime);
                UpdateTickDormancy();
            }
        }
        TakeSlashDamage(DamageAmount, InstigatorActor);
    }
    return FMath::Max(0.0f, PrevHealth - CurrentHealth);
}
