#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/Character.h"
#include "Core/EdrathTypes.h"
#include "Core/EdrathAudioSubsystem.h"
#include "KaelCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UEdrathDualCameraComponent;
class UBlackClockComponent;
class UEdrathEchoCombatComponent;
class UKaelModularRigComponent;
class UKaelTerrainAdaptationComponent;
class UKaelInteractionScannerComponent;

UCLASS()
class EDRATH_API AKaelCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AKaelCharacter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void Landed(const FHitResult& Hit) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UStaticMeshComponent> SternumBlackClockMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UEdrathDualCameraComponent> DualCameraComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UBlackClockComponent> BlackClockComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UEdrathEchoCombatComponent> EchoCombatComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UKaelModularRigComponent> ModularRigComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UKaelTerrainAdaptationComponent> TerrainAdaptationComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael")
    TObjectPtr<UKaelInteractionScannerComponent> InteractionScannerComponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael")
    EEdrathRegion CurrentRegion = EEdrathRegion::Veyl;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael")
    EKaelLifeEchoArchetype EquippedLifeEchoArchetype = EKaelLifeEchoArchetype::ForgottenSoldier_Act1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael|Attributes")
    float MaxHealth = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael|Attributes")
    float CurrentHealth = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael|Attributes")
    float MaxStamina = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael|Attributes")
    float CurrentStamina = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael|Attributes")
    float MaxPoise = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael|Attributes")
    float CurrentPoise = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Edrath|Kael|Attributes")
    bool bIsStaggered = false;

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Attributes")
    void ApplyDamage(float DamageAmount);

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Attributes")
    bool ApplyPoiseDamage(float PoiseDamageAmount, bool bFromEchoStrike = false);

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Attributes")
    void RestorePoise(float Amount);

    UFUNCTION(BlueprintPure, Category="Edrath|Kael|Attributes")
    bool IsStaggered() const { return bIsStaggered; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Attributes")
    void RestoreHealth(float HealAmount);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael|Attributes")
    float StaminaRegenPerSecond = 24.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael|Attributes")
    float StaminaRegenDelaySeconds = 0.85f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Kael|Combat")
    float ComboChainWindowSeconds = 1.25f;

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Attributes")
    void RestoreStamina(float Amount);

    UFUNCTION(BlueprintPure, Category="Edrath|Kael|Attributes")
    float GetStaminaRatio() const { return MaxStamina > 0.0f ? FMath::Clamp(CurrentStamina / MaxStamina, 0.0f, 1.0f) : 0.0f; }

    UFUNCTION(BlueprintPure, Category="Edrath|Kael|Combat")
    int32 GetCurrentComboStep() const { return CurrentComboStep; }

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Attributes")
    bool ConsumeStamina(float StaminaAmount);

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael")
    void PerformPrimaryAttack();

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Combat")
    bool PerformDodge();

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Combat")
    bool PerformParry();

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Combat")
    bool PerformEchoStrike(float SecondsAgo = 3.0f);

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael")
    bool ActivateBlackClockShift();

    UFUNCTION(BlueprintCallable, Category="Edrath|Kael|Audio")
    bool TriggerLocomotionFootstepAudio(bool bIsLeftFoot, EEdrathLocomotionGait Gait, float MinGroundSpeed = 0.0f);

    /** Returns combined locomotion speed scale accounting for terrain slope and active weather hazards. */
    UFUNCTION(BlueprintPure, Category="Edrath|Kael|Movement")
    float GetEffectiveMovementSpeedScale() const;

    UFUNCTION(BlueprintPure, Category="Edrath|Kael")
    UKaelModularRigComponent* GetModularRigComponent() const { return ModularRigComponent; }

    UFUNCTION(BlueprintPure, Category="Edrath|Kael")
    UKaelTerrainAdaptationComponent* GetTerrainAdaptationComponent() const { return TerrainAdaptationComponent; }

    UFUNCTION(BlueprintPure, Category="Edrath|Kael")
    UKaelInteractionScannerComponent* GetInteractionScannerComponent() const { return InteractionScannerComponent; }

private:
    void UpdateTickDormancy();

    float TimeSinceStaminaSpend = 10.0f;
    float StaggerRecoveryTimer = 0.0f;
    int32 CurrentComboStep = 0;
    double LastAttackTimestampSeconds = -10.0;
};
