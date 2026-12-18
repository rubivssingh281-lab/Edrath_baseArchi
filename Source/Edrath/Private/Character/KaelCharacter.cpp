#include "Character/KaelCharacter.h"
#include "BlackClock/BlackClockComponent.h"
#include "BlackClock/EchoCombatComponent.h"
#include "BlackClock/EdrathCombatFeedbackSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Camera/EdrathDualCameraComponent.h"
#include "Character/KaelModularRigComponent.h"
#include "Character/KaelTerrainAdaptationComponent.h"
#include "Character/KaelInteractionScannerComponent.h"
#include "Core/EdrathAudioSubsystem.h"
#include "World/EdrathWeatherSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UI/EdrathHUD.h"

AKaelCharacter::AKaelCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    SternumBlackClockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SternumBlackClockMesh"));
    SternumBlackClockMesh->SetupAttachment(GetMesh(), TEXT("bone_chest_clock"));
    DualCameraComponent = CreateDefaultSubobject<UEdrathDualCameraComponent>(TEXT("DualCameraComponent"));
    BlackClockComponent = CreateDefaultSubobject<UBlackClockComponent>(TEXT("BlackClockComponent"));
    EchoCombatComponent = CreateDefaultSubobject<UEdrathEchoCombatComponent>(TEXT("EchoCombatComponent"));
    ModularRigComponent = CreateDefaultSubobject<UKaelModularRigComponent>(TEXT("ModularRigComponent"));
    TerrainAdaptationComponent = CreateDefaultSubobject<UKaelTerrainAdaptationComponent>(TEXT("TerrainAdaptationComponent"));
    InteractionScannerComponent = CreateDefaultSubobject<UKaelInteractionScannerComponent>(TEXT("InteractionScannerComponent"));
}

void AKaelCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (DualCameraComponent)
    {
        DualCameraComponent->InitializeCameraRig(CameraBoom, FollowCamera, this);
    }
    if (ModularRigComponent)
    {
        ModularRigComponent->InitializeModularRig(GetMesh());
    }
    if (TerrainAdaptationComponent)
    {
        TerrainAdaptationComponent->InitializeTerrainAdaptation(this, GetMesh());
    }
    UpdateTickDormancy();
}

void AKaelCharacter::UpdateTickDormancy()
{
    const bool bNeedsTick = (CurrentStamina < MaxStamina) || bIsStaggered || (CurrentComboStep > 0);
    SetActorTickEnabled(bNeedsTick);
}

void AKaelCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    TimeSinceStaminaSpend += DeltaTime;
    if (CurrentStamina < MaxStamina && TimeSinceStaminaSpend >= StaminaRegenDelaySeconds)
    {
        CurrentStamina = FMath::Min(MaxStamina, CurrentStamina + (StaminaRegenPerSecond * DeltaTime));
    }

    if (bIsStaggered)
    {
        StaggerRecoveryTimer -= DeltaTime;
        if (StaggerRecoveryTimer <= 0.0f)
        {
            RestorePoise(MaxPoise);
        }
    }

    if (CurrentComboStep > 0 && GetWorld())
    {
        const double ElapsedSinceAttack = GetWorld()->GetTimeSeconds() - LastAttackTimestampSeconds;
        if (ElapsedSinceAttack > ComboChainWindowSeconds)
        {
            CurrentComboStep = 0;
            if (const APlayerController* PC = Cast<APlayerController>(GetController()))
            {
                if (AEdrathHUD* HUD = Cast<AEdrathHUD>(PC->GetHUD()))
                {
                    HUD->UpdateComboChainHUD(0, 0.0f);
                }
            }
        }
    }

    UpdateTickDormancy();
}

void AKaelCharacter::Landed(const FHitResult& Hit)
{
    Super::Landed(Hit);
    TriggerLocomotionFootstepAudio(true, EEdrathLocomotionGait::Sprint, 450.0f);
    if (DualCameraComponent)
    {
        DualCameraComponent->WakeCameraTick();
    }
}

void AKaelCharacter::ApplyDamage(float DamageAmount)
{
    CurrentHealth = FMath::Clamp(CurrentHealth - FMath::Max(0.0f, DamageAmount), 0.0f, MaxHealth);
}

bool AKaelCharacter::ApplyPoiseDamage(float PoiseDamageAmount, bool bFromEchoStrike)
{
    if (UWorld* World = GetWorld())
    {
        if (UGameInstance* GI = World->GetGameInstance())
        {
            if (UEdrathCombatFeedbackSubsystem* Feedback = GI->GetSubsystem<UEdrathCombatFeedbackSubsystem>())
            {
                const FEdrathPoiseEvaluationResult Result = Feedback->EvaluatePoiseBreak(
                    CurrentPoise,
                    PoiseDamageAmount,
                    false,
                    bFromEchoStrike,
                    World->GetTimeSeconds());

                CurrentPoise = Result.RemainingPoise;
                bIsStaggered = Result.bPoiseBroken;
                if (bIsStaggered)
                {
                    StaggerRecoveryTimer = FMath::Max(0.5f, Result.StaggerDurationSeconds);
                }
                if (const APlayerController* PC = Cast<APlayerController>(GetController()))
                {
                    if (AEdrathHUD* HUD = Cast<AEdrathHUD>(PC->GetHUD()))
                    {
                        HUD->UpdatePoiseAndStaggerHUD(CurrentPoise, MaxPoise, bIsStaggered);
                    }
                }
                UpdateTickDormancy();
                return bIsStaggered;
            }
        }
    }

    CurrentPoise = FMath::Clamp(CurrentPoise - FMath::Max(0.0f, PoiseDamageAmount), 0.0f, MaxPoise);
    bIsStaggered = (CurrentPoise <= 0.0f);
    if (bIsStaggered)
    {
        StaggerRecoveryTimer = 1.1f;
    }
    if (const APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (AEdrathHUD* HUD = Cast<AEdrathHUD>(PC->GetHUD()))
        {
            HUD->UpdatePoiseAndStaggerHUD(CurrentPoise, MaxPoise, bIsStaggered);
        }
    }
    UpdateTickDormancy();
    return bIsStaggered;
}

void AKaelCharacter::RestorePoise(float Amount)
{
    CurrentPoise = FMath::Clamp(CurrentPoise + FMath::Max(0.0f, Amount), 0.0f, MaxPoise);
    if (CurrentPoise > 0.0f)
    {
        bIsStaggered = false;
        StaggerRecoveryTimer = 0.0f;
    }
    if (const APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (AEdrathHUD* HUD = Cast<AEdrathHUD>(PC->GetHUD()))
        {
            HUD->UpdatePoiseAndStaggerHUD(CurrentPoise, MaxPoise, bIsStaggered);
        }
    }
    UpdateTickDormancy();
}

void AKaelCharacter::RestoreStamina(float Amount)
{
    CurrentStamina = FMath::Clamp(CurrentStamina + FMath::Max(0.0f, Amount), 0.0f, MaxStamina);
    UpdateTickDormancy();
}

void AKaelCharacter::RestoreHealth(float HealAmount)
{
    CurrentHealth = FMath::Clamp(CurrentHealth + FMath::Max(0.0f, HealAmount), 0.0f, MaxHealth);
}

bool AKaelCharacter::ConsumeStamina(float StaminaAmount)
{
    if (CurrentStamina >= StaminaAmount)
    {
        CurrentStamina -= StaminaAmount;
        TimeSinceStaminaSpend = 0.0f;
        UpdateTickDormancy();
        return true;
    }
    return false;
}

void AKaelCharacter::PerformPrimaryAttack()
{
    const double NowSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
    const bool bWithinComboWindow = (CurrentComboStep > 0) &&
        ((NowSeconds - LastAttackTimestampSeconds) <= ComboChainWindowSeconds);
    const int32 NextComboStep = bWithinComboWindow ? ((CurrentComboStep % 3) + 1) : 1;

    if (EchoCombatComponent)
    {
        if (EchoCombatComponent->ExecuteAttackCombo(NextComboStep, 35.0f))
        {
            CurrentComboStep = NextComboStep;
            LastAttackTimestampSeconds = NowSeconds;
            if (const APlayerController* PC = Cast<APlayerController>(GetController()))
            {
                if (AEdrathHUD* HUD = Cast<AEdrathHUD>(PC->GetHUD()))
                {
                    HUD->UpdateComboChainHUD(CurrentComboStep, 1.0f);
                }
            }
            UpdateTickDormancy();
        }
    }
    else if (BlackClockComponent)
    {
        CurrentComboStep = NextComboStep;
        LastAttackTimestampSeconds = NowSeconds;
        BlackClockComponent->RecordCombatFrame(
            FName(*FString::Printf(TEXT("Slash_Combo_%02d"), CurrentComboStep)),
            35.0f);
        UpdateTickDormancy();
    }
}

bool AKaelCharacter::PerformDodge()
{
    const bool bDodged = EchoCombatComponent && EchoCombatComponent->ExecuteDodgeRoll(0.45f);
    if (bDodged)
    {
        TriggerLocomotionFootstepAudio(true, EEdrathLocomotionGait::DodgeRoll, 800.0f);
    }
    return bDodged;
}

bool AKaelCharacter::TriggerLocomotionFootstepAudio(bool bIsLeftFoot, EEdrathLocomotionGait Gait, float MinGroundSpeed)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    UGameInstance* GI = World->GetGameInstance();
    if (!GI)
    {
        return false;
    }

    UEdrathAudioSubsystem* Audio = GI->GetSubsystem<UEdrathAudioSubsystem>();
    if (!Audio)
    {
        return false;
    }

    const EEdrathSurfaceType Surface = TerrainAdaptationComponent
        ? TerrainAdaptationComponent->GetCurrentSurfaceType()
        : EEdrathSurfaceType::Stone;
    const float GroundSpeed = FMath::Max(GetVelocity().Size2D(), MinGroundSpeed);
    Audio->ProcessLocomotionFootstepAudio(
        Surface,
        GetActorLocation(),
        bIsLeftFoot,
        GroundSpeed,
        Gait,
        World->GetTimeSeconds());
    return true;
}

bool AKaelCharacter::PerformParry()
{
    return EchoCombatComponent && EchoCombatComponent->ExecuteParry(0.25f);
}

bool AKaelCharacter::PerformEchoStrike(float SecondsAgo)
{
    if (!BlackClockComponent)
    {
        return false;
    }

    FEchoActionFrame EchoFrame;
    if (BlackClockComponent->TriggerEchoStrike(SecondsAgo, CurrentRegion, EchoFrame))
    {
        if (EchoCombatComponent)
        {
            EchoCombatComponent->SpawnVisualGhostStrike(EchoFrame);
        }
        return true;
    }
    return false;
}

bool AKaelCharacter::ActivateBlackClockShift()
{
    return BlackClockComponent && BlackClockComponent->TogglePossibilityShift(CurrentRegion);
}

float AKaelCharacter::GetEffectiveMovementSpeedScale() const
{
    const float SlopeScale = TerrainAdaptationComponent
        ? TerrainAdaptationComponent->GetSlopeMovementSpeedScale()
        : 1.0f;

    float WeatherScale = 1.0f;
    if (const UWorld* World = GetWorld())
    {
        if (const UGameInstance* GI = World->GetGameInstance())
        {
            if (const UEdrathWeatherSubsystem* Weather = GI->GetSubsystem<UEdrathWeatherSubsystem>())
            {
                WeatherScale = Weather->GetActiveHazardState().MovementSpeedMultiplier;
            }
        }
    }

    return FMath::Clamp(SlopeScale * WeatherScale, 0.35f, 1.25f);
}
