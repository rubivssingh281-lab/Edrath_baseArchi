#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/EdrathTypes.h"
#include "World/EdrathWeatherSubsystem.h"
#include "BlackClock/EdrathCombatFeedbackSubsystem.h"
#include "EdrathHUD.generated.h"

class UBlackClockWidget;
class UForensicLedgerWidget;
class UMemoryDialogueWidget;
class UEdrathReticleWidget;
class UEchoCombatBufferWidget;
class UForensicContradictionWidget;
class UEdrathTouchControlsWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnComboChainHUDUpdated, int32, ComboStep, float, ComboWindowRatio);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnBossEncounterHUDUpdated, const FText&, BossName, float, HealthRatio, float, SecondaryRatio);

/**
 * AEdrathHUD manages the viewport UI elements for Edrath:
 * - Spawns and manages the persistent Black Clock status widget.
 * - Manages the dynamic Dual-Perspective Reticle & Inspection Prompt HUD.
 * - Displays the Echo Combat 120-frame circular buffer and action history.
 * - Toggles the Forensic Ledger inspection panel and Contradiction Board.
 * - Handles Memory Echo conversation and investigation overlays.
 * - Hosts mobile/touch virtual control overlays.
 */
UCLASS()
class EDRATH_API AEdrathHUD : public AHUD
{
    GENERATED_BODY()

public:
    AEdrathHUD();
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void ToggleForensicLedger();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void OpenForensicLedger();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void CloseForensicLedger();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void ToggleContradictionBoard();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void OpenContradictionBoard();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void CloseContradictionBoard();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void OpenMemoryDialogue(const FText& SpeakerName, const FText& DialogueText, const TArray<FText>& Choices);

    /** Opens companion dialogue pre-populated with cached cloud memory & temporal graph truths. */
    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Memory")
    bool OpenCompanionDialogueFromCloud(
        FName CharacterId,
        const FText& OpeningPrompt,
        const TArray<FText>& Choices,
        int32 Chapter = 1,
        const FString& TimelineState = TEXT("PresentTimeline"),
        bool bSyncChoicesToMemoryApi = true);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void CloseMemoryDialogue();

    /** Dismisses any open ledger, contradiction board, or dialogue overlay and restores GameOnly input. */
    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    int32 DismissAllOverlays();

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD")
    void SetReticlePerspectiveMode(EEdrathCameraMode NewCameraMode);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Atmosphere")
    void UpdateWeatherHazardHUD(EEdrathWeatherType WeatherType, float FrostIntensity, float SporeToxicity);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Combat")
    void UpdatePoiseAndStaggerHUD(float CurrentPoise, float MaxPoise, bool bIsStaggered);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Combat")
    void TriggerChronalImpactVignette(EEdrathImpactSeverity Severity, float Intensity);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Combat")
    void UpdateComboChainHUD(int32 ComboStep, float WindowRatio);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Boss")
    void UpdateBossEncounterHUD(const FText& BossDisplayName, float HealthRatio, float SecondaryRatio, bool bEncounterActive = true);

    UFUNCTION(BlueprintCallable, Category="Edrath|HUD|Boss")
    void ClearBossEncounterHUD();

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Combat")
    int32 GetHUDComboStep() const { return CachedComboStep; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Combat")
    float GetHUDComboWindowRatio() const { return CachedComboWindowRatio; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Boss")
    bool IsBossEncounterHUDActive() const { return bBossEncounterHUDActive; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Boss")
    FText GetHUDBossDisplayName() const { return CachedBossDisplayName; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Boss")
    float GetHUDBossHealthRatio() const { return CachedBossHealthRatio; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Boss")
    float GetHUDBossSecondaryRatio() const { return CachedBossSecondaryRatio; }

    UPROPERTY(BlueprintAssignable, Category="Edrath|HUD|Combat")
    FOnComboChainHUDUpdated OnComboChainHUDUpdated;

    UPROPERTY(BlueprintAssignable, Category="Edrath|HUD|Boss")
    FOnBossEncounterHUDUpdated OnBossEncounterHUDUpdated;

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Combat")
    float GetHUDPoiseRatio() const { return CachedPoiseRatio; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Combat")
    bool IsHUDStaggerAlertActive() const { return bStaggerAlertActive; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Atmosphere")
    float GetHUDFrostVignetteIntensity() const { return CachedFrostIntensity; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Atmosphere")
    float GetHUDSporeToxicityIntensity() const { return CachedSporeToxicity; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Atmosphere")
    EEdrathWeatherType GetActiveHUDWeatherType() const { return CachedWeatherType; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD|Combat")
    float GetLastChronalImpactIntensity() const { return LastImpactVignetteIntensity; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    bool IsForensicLedgerOpen() const { return bIsLedgerOpen; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    bool IsContradictionBoardOpen() const { return bIsContradictionBoardOpen; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    bool IsMemoryDialogueOpen() const;

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    bool IsAnyModalOverlayOpen() const;

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UBlackClockWidget* GetBlackClockWidget() const { return BlackClockWidget; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UForensicLedgerWidget* GetForensicLedgerWidget() const { return ForensicLedgerWidget; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UMemoryDialogueWidget* GetMemoryDialogueWidget() const { return MemoryDialogueWidget; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UEdrathReticleWidget* GetReticleWidget() const { return ReticleWidget; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UEchoCombatBufferWidget* GetEchoBufferWidget() const { return EchoBufferWidget; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UForensicContradictionWidget* GetContradictionWidget() const { return ContradictionWidget; }

    UFUNCTION(BlueprintPure, Category="Edrath|HUD")
    UEdrathTouchControlsWidget* GetTouchControlsWidget() const { return TouchControlsWidget; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UBlackClockWidget> BlackClockWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UForensicLedgerWidget> ForensicLedgerWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UMemoryDialogueWidget> MemoryDialogueWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UEdrathReticleWidget> ReticleWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UEchoCombatBufferWidget> EchoBufferWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UForensicContradictionWidget> ContradictionWidgetClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|HUD|Classes")
    TSubclassOf<UEdrathTouchControlsWidget> TouchControlsWidgetClass;

protected:
    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UBlackClockWidget> BlackClockWidget;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UForensicLedgerWidget> ForensicLedgerWidget;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UMemoryDialogueWidget> MemoryDialogueWidget;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UEdrathReticleWidget> ReticleWidget;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UEchoCombatBufferWidget> EchoBufferWidget;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UForensicContradictionWidget> ContradictionWidget;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|HUD")
    TObjectPtr<UEdrathTouchControlsWidget> TouchControlsWidget;

private:
    void SyncModalInputMode(UUserWidget* PreferredFocusWidget = nullptr) const;

    bool bIsLedgerOpen = false;
    bool bIsContradictionBoardOpen = false;
    float CachedPoiseRatio = 1.0f;
    bool bStaggerAlertActive = false;
    float CachedFrostIntensity = 0.0f;
    float CachedSporeToxicity = 0.0f;
    EEdrathWeatherType CachedWeatherType = EEdrathWeatherType::ClearChronalSky;
    float LastImpactVignetteIntensity = 0.0f;
    int32 CachedComboStep = 0;
    float CachedComboWindowRatio = 0.0f;
    bool bBossEncounterHUDActive = false;
    FText CachedBossDisplayName;
    float CachedBossHealthRatio = 1.0f;
    float CachedBossSecondaryRatio = 1.0f;
};
