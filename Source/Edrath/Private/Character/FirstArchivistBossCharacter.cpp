#include "Character/FirstArchivistBossCharacter.h"
#include "BlackClock/EdrathCombatFeedbackSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/EdrathGameplayTags.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

AFirstArchivistBossCharacter::AFirstArchivistBossCharacter()
{
    PrimaryActorTick.bCanEverTick = false;

    TimeArchiveCrownMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TimeArchiveCrownMesh"));
    TimeArchiveCrownMesh->SetupAttachment(GetMesh(), TEXT("head"));

    ChronoBladeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChronoBladeMesh"));
    ChronoBladeMesh->SetupAttachment(GetMesh(), TEXT("hand_r_weapon"));
}

void AFirstArchivistBossCharacter::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaxHealth;
    ShieldStability = 100.0f;
    CurrentPoise = MaxPoise;
    bIsStaggered = false;
    StaggerExpireTimestampSeconds = -1.0;
    CurrentPhase = EArchivistBossPhase::Phase1_EchoProjection;
}

void AFirstArchivistBossCharacter::RecoverArchivistPoise()
{
    CurrentPoise = MaxPoise;
    bIsStaggered = false;
    StaggerExpireTimestampSeconds = -1.0;
}

float AFirstArchivistBossCharacter::ApplyBossDamage(float DamageAmount, bool bIsEchoStrike)
{
    if (CurrentPhase == EArchivistBossPhase::Defeated)
    {
        return 0.0f;
    }

    // Phase 2: Crystalline Shield absorbs normal damage; requires Echo Strikes to break
    if (CurrentPhase == EArchivistBossPhase::Phase2_CrystallineShield && ShieldStability > 0.0f)
    {
        if (bIsEchoStrike)
        {
            ShatterCrystallineShield(DamageAmount * 1.5f);
            return DamageAmount * 0.5f;
        }
        return 0.0f; // Immune to standard attacks while shield is intact
    }

    const float ActualDamage = FMath::Min(CurrentHealth, DamageAmount);
    CurrentHealth -= ActualDamage;

    // Check Phase Transitions
    const float HealthRatio = GetHealthRatio();
    if (CurrentHealth <= 0.0f)
    {
        AdvancePhase(EArchivistBossPhase::Defeated);
    }
    else if (HealthRatio <= 0.35f && CurrentPhase == EArchivistBossPhase::Phase2_CrystallineShield)
    {
        AdvancePhase(EArchivistBossPhase::Phase3_PossibilityCollapse);
    }
    else if (HealthRatio <= 0.70f && CurrentPhase == EArchivistBossPhase::Phase1_EchoProjection)
    {
        AdvancePhase(EArchivistBossPhase::Phase2_CrystallineShield);
    }

    return ActualDamage;
}

bool AFirstArchivistBossCharacter::ShatterCrystallineShield(float StaggerValue)
{
    if (CurrentPhase != EArchivistBossPhase::Phase2_CrystallineShield || ShieldStability <= 0.0f)
    {
        return false;
    }

    ShieldStability = FMath::Max(0.0f, ShieldStability - StaggerValue);
    if (ShieldStability <= 0.0f)
    {
        if (const UWorld* World = GetWorld())
        {
            if (UGameInstance* GI = World->GetGameInstance())
            {
                if (UEdrathCombatFeedbackSubsystem* Feedback = GI->GetSubsystem<UEdrathCombatFeedbackSubsystem>())
                {
                    Feedback->TriggerHitStop(EEdrathImpactSeverity::PoiseShatter, World->GetTimeSeconds());
                    Feedback->ApplyPerActorHitStopDilation(this, 0.25f, 0.09f);
                }
            }
        }
        OnShieldBroken.Broadcast();
    }
    return true;
}

void AFirstArchivistBossCharacter::AdvancePhase(EArchivistBossPhase NewPhase)
{
    if (CurrentPhase != NewPhase)
    {
        CurrentPhase = NewPhase;
        if (CurrentPhase == EArchivistBossPhase::Phase2_CrystallineShield)
        {
            ShieldStability = 100.0f;
        }
        else if (CurrentPhase == EArchivistBossPhase::Defeated)
        {
            CurrentHealth = 0.0f;
            bIsStaggered = false;
            if (const UWorld* World = GetWorld())
            {
                if (UGameInstance* GI = World->GetGameInstance())
                {
                    if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
                    {
                        Narrative->AddOrMutateEvidence(
                            EdrathGameplayTags::StoryAct6FirstArchivistDefeated,
                            FText::FromString(TEXT("The First Archivist defeated atop the Unwritten Sea.")),
                            true);
                    }
                    if (UEdrathTelemetrySubsystem* Telemetry = GI->GetSubsystem<UEdrathTelemetrySubsystem>())
                    {
                        Telemetry->RecordBreadcrumb(TEXT("BossEncounter"), TEXT("First Archivist defeated."));
                    }
                }
            }
            OnBossDefeated.Broadcast();
        }
        OnPhaseChanged.Broadcast(CurrentPhase);
    }
}

float AFirstArchivistBossCharacter::ReceiveChronalHit_Implementation(
    float DamageAmount,
    float PoiseDamage,
    bool bIsEchoStrike,
    AActor*,
    const FVector&)
{
    if (CurrentPhase == EArchivistBossPhase::Defeated)
    {
        return 0.0f;
    }

    const double NowSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    if (bIsStaggered && StaggerExpireTimestampSeconds >= 0.0 && NowSeconds > StaggerExpireTimestampSeconds)
    {
        RecoverArchivistPoise();
    }

    const bool bApplyStaggerBonus = bIsStaggered && !IsShieldActive();
    const float EffectiveDamage = bApplyStaggerBonus ? (DamageAmount * 1.5f) : DamageAmount;
    const float AppliedDamage = ApplyBossDamage(EffectiveDamage, bIsEchoStrike);

    if (!IsShieldActive() && !bIsStaggered && PoiseDamage > 0.0f && CurrentPhase != EArchivistBossPhase::Defeated)
    {
        bool bJustBroke = false;
        float StaggerDuration = 2.0f;
        if (UWorld* World = GetWorld())
        {
            if (UGameInstance* GI = World->GetGameInstance())
            {
                if (UEdrathCombatFeedbackSubsystem* Feedback = GI->GetSubsystem<UEdrathCombatFeedbackSubsystem>())
                {
                    const FEdrathPoiseEvaluationResult PoiseResult = Feedback->EvaluatePoiseBreak(
                        CurrentPoise, PoiseDamage, false, bIsEchoStrike, static_cast<float>(NowSeconds));
                    CurrentPoise = PoiseResult.RemainingPoise;
                    bJustBroke = PoiseResult.bPoiseBroken;
                    if (bJustBroke)
                    {
                        StaggerDuration = FMath::Max(1.0f, PoiseResult.StaggerDurationSeconds);
                    }
                }
                else
                {
                    CurrentPoise = FMath::Max(0.0f, CurrentPoise - PoiseDamage);
                    bJustBroke = (CurrentPoise <= 0.0f);
                }
            }
        }
        else
        {
            CurrentPoise = FMath::Max(0.0f, CurrentPoise - PoiseDamage);
            bJustBroke = (CurrentPoise <= 0.0f);
        }

        if (bJustBroke)
        {
            bIsStaggered = true;
            StaggerExpireTimestampSeconds = NowSeconds + StaggerDuration;
            OnArchivistStaggered.Broadcast(StaggerDuration);
        }
    }

    return AppliedDamage;
}
