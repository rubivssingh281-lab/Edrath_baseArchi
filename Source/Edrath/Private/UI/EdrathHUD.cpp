#include "UI/EdrathHUD.h"
#include "UI/BlackClockWidget.h"
#include "UI/ForensicLedgerWidget.h"
#include "UI/MemoryDialogueWidget.h"
#include "UI/EdrathReticleWidget.h"
#include "UI/EchoCombatBufferWidget.h"
#include "UI/ForensicContradictionWidget.h"
#include "UI/EdrathTouchControlsWidget.h"
#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"

AEdrathHUD::AEdrathHUD()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AEdrathHUD::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC = GetOwningPlayerController();
    if (!PC)
    {
        return;
    }

    // 1. Persistent Black Clock Status
    if (BlackClockWidgetClass)
    {
        BlackClockWidget = CreateWidget<UBlackClockWidget>(PC, BlackClockWidgetClass);
        if (BlackClockWidget)
        {
            BlackClockWidget->AddToViewport(10);
        }
    }

    // 2. Dual-Perspective Reticle & Inspection Prompt
    if (ReticleWidgetClass)
    {
        ReticleWidget = CreateWidget<UEdrathReticleWidget>(PC, ReticleWidgetClass);
        if (ReticleWidget)
        {
            ReticleWidget->AddToViewport(5);
        }
    }

    // 3. Echo Combat Action & 120-Frame Timeline Buffer
    if (EchoBufferWidgetClass)
    {
        EchoBufferWidget = CreateWidget<UEchoCombatBufferWidget>(PC, EchoBufferWidgetClass);
        if (EchoBufferWidget)
        {
            EchoBufferWidget->AddToViewport(12);
        }
    }

    // 4. Mobile / Touch Control Overlay
    if (TouchControlsWidgetClass)
    {
        TouchControlsWidget = CreateWidget<UEdrathTouchControlsWidget>(PC, TouchControlsWidgetClass);
        if (TouchControlsWidget)
        {
            TouchControlsWidget->AddToViewport(15);
        }
    }

    // 5. Forensic Ledger Inspection Panel
    if (ForensicLedgerWidgetClass)
    {
        ForensicLedgerWidget = CreateWidget<UForensicLedgerWidget>(PC, ForensicLedgerWidgetClass);
        if (ForensicLedgerWidget)
        {
            ForensicLedgerWidget->AddToViewport(20);
            ForensicLedgerWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    // 6. Forensic Contradiction Deduction Board
    if (ContradictionWidgetClass)
    {
        ContradictionWidget = CreateWidget<UForensicContradictionWidget>(PC, ContradictionWidgetClass);
        if (ContradictionWidget)
        {
            ContradictionWidget->AddToViewport(25);
            ContradictionWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    // 7. Memory Echo Dialogue & Investigation
    if (MemoryDialogueWidgetClass)
    {
        MemoryDialogueWidget = CreateWidget<UMemoryDialogueWidget>(PC, MemoryDialogueWidgetClass);
        if (MemoryDialogueWidget)
        {
            MemoryDialogueWidget->AddToViewport(30);
            MemoryDialogueWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

void AEdrathHUD::ToggleForensicLedger()
{
    if (bIsLedgerOpen)
    {
        CloseForensicLedger();
    }
    else
    {
        OpenForensicLedger();
    }
}

void AEdrathHUD::OpenForensicLedger()
{
    if (!ForensicLedgerWidget)
    {
        return;
    }

    ForensicLedgerWidget->RefreshEvidenceList();
    ForensicLedgerWidget->SetVisibility(ESlateVisibility::Visible);
    bIsLedgerOpen = true;
    SyncModalInputMode(ForensicLedgerWidget);
}

void AEdrathHUD::CloseForensicLedger()
{
    if (!ForensicLedgerWidget)
    {
        return;
    }

    ForensicLedgerWidget->SetVisibility(ESlateVisibility::Collapsed);
    bIsLedgerOpen = false;
    SyncModalInputMode();
}

void AEdrathHUD::ToggleContradictionBoard()
{
    if (bIsContradictionBoardOpen)
    {
        CloseContradictionBoard();
    }
    else
    {
        OpenContradictionBoard();
    }
}

void AEdrathHUD::OpenContradictionBoard()
{
    if (!ContradictionWidget)
    {
        return;
    }

    ContradictionWidget->SetVisibility(ESlateVisibility::Visible);
    bIsContradictionBoardOpen = true;
    SyncModalInputMode(ContradictionWidget);
}

void AEdrathHUD::CloseContradictionBoard()
{
    if (!ContradictionWidget)
    {
        return;
    }

    ContradictionWidget->SetVisibility(ESlateVisibility::Collapsed);
    bIsContradictionBoardOpen = false;
    SyncModalInputMode();
}

void AEdrathHUD::OpenMemoryDialogue(
    const FText& SpeakerName,
    const FText& DialogueText,
    const TArray<FText>& Choices)
{
    if (!MemoryDialogueWidget)
    {
        return;
    }

    MemoryDialogueWidget->DisplayDialogue(SpeakerName, DialogueText, Choices);
    SyncModalInputMode(MemoryDialogueWidget);
}

bool AEdrathHUD::OpenCompanionDialogueFromCloud(
    FName CharacterId,
    const FText& OpeningPrompt,
    const TArray<FText>& Choices,
    int32 Chapter,
    const FString& TimelineState,
    bool bSyncChoicesToMemoryApi)
{
    if (!MemoryDialogueWidget && MemoryDialogueWidgetClass)
    {
        if (APlayerController* PC = GetOwningPlayerController())
        {
            MemoryDialogueWidget = CreateWidget<UMemoryDialogueWidget>(PC, MemoryDialogueWidgetClass);
            if (MemoryDialogueWidget)
            {
                MemoryDialogueWidget->AddToViewport(30);
            }
        }
    }

    if (!MemoryDialogueWidget)
    {
        return false;
    }

    MemoryDialogueWidget->SetDialogueSessionContext(CharacterId, Chapter, TimelineState, bSyncChoicesToMemoryApi);

    FEdrathRestoredMemoryContext RestoredContext;
    bool bHasCachedMemory = false;
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
        {
            bHasCachedMemory = MemoryBridge->GetCachedCharacterContext(CharacterId, RestoredContext);
            if (!bHasCachedMemory)
            {
                MemoryBridge->FetchCharacterMemoryContextAsync(CharacterId);
            }
        }
    }

    if (bHasCachedMemory)
    {
        MemoryDialogueWidget->PopulateFromRestoredMemory(RestoredContext, OpeningPrompt, Choices);
    }
    else
    {
        MemoryDialogueWidget->DisplayDialogue(FText::FromName(CharacterId), OpeningPrompt, Choices);
    }

    SyncModalInputMode(MemoryDialogueWidget);
    return true;
}

void AEdrathHUD::CloseMemoryDialogue()
{
    if (!MemoryDialogueWidget)
    {
        return;
    }

    MemoryDialogueWidget->Dismiss();
    SyncModalInputMode();
}

int32 AEdrathHUD::DismissAllOverlays()
{
    int32 DismissedCount = 0;
    if (bIsLedgerOpen)
    {
        CloseForensicLedger();
        ++DismissedCount;
    }
    if (bIsContradictionBoardOpen)
    {
        CloseContradictionBoard();
        ++DismissedCount;
    }
    if (IsMemoryDialogueOpen())
    {
        CloseMemoryDialogue();
        ++DismissedCount;
    }
    return DismissedCount;
}

bool AEdrathHUD::IsMemoryDialogueOpen() const
{
    return MemoryDialogueWidget != nullptr && MemoryDialogueWidget->IsDialogueActive();
}

bool AEdrathHUD::IsAnyModalOverlayOpen() const
{
    return bIsLedgerOpen || bIsContradictionBoardOpen || IsMemoryDialogueOpen();
}

void AEdrathHUD::SyncModalInputMode(UUserWidget* PreferredFocusWidget) const
{
    APlayerController* PC = GetOwningPlayerController();
    if (!PC)
    {
        return;
    }

    UUserWidget* FocusTarget = PreferredFocusWidget;
    if (!FocusTarget || !IsAnyModalOverlayOpen())
    {
        if (IsMemoryDialogueOpen())
        {
            FocusTarget = MemoryDialogueWidget;
        }
        else if (bIsContradictionBoardOpen)
        {
            FocusTarget = ContradictionWidget;
        }
        else if (bIsLedgerOpen)
        {
            FocusTarget = ForensicLedgerWidget;
        }
        else
        {
            FocusTarget = nullptr;
        }
    }

    if (FocusTarget)
    {
        FInputModeGameAndUI InputMode;
        InputMode.SetWidgetToFocus(FocusTarget->TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = true;
    }
    else
    {
        FInputModeGameOnly InputMode;
        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }
}

void AEdrathHUD::SetReticlePerspectiveMode(EEdrathCameraMode NewCameraMode)
{
    if (ReticleWidget)
    {
        ReticleWidget->SetCameraPerspectiveMode(NewCameraMode);
    }
}

void AEdrathHUD::UpdateWeatherHazardHUD(EEdrathWeatherType WeatherType, float FrostIntensity, float SporeToxicity)
{
    CachedWeatherType = WeatherType;
    CachedFrostIntensity = FMath::Clamp(FrostIntensity, 0.0f, 1.0f);
    CachedSporeToxicity = FMath::Max(0.0f, SporeToxicity);
}

void AEdrathHUD::UpdatePoiseAndStaggerHUD(float CurrentPoise, float MaxPoise, bool bIsStaggered)
{
    const float SafeMax = FMath::Max(1.0f, MaxPoise);
    CachedPoiseRatio = FMath::Clamp(CurrentPoise / SafeMax, 0.0f, 1.0f);
    bStaggerAlertActive = bIsStaggered;
}

void AEdrathHUD::TriggerChronalImpactVignette(EEdrathImpactSeverity Severity, float Intensity)
{
    LastImpactVignetteIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
    if (Severity == EEdrathImpactSeverity::PoiseShatter)
    {
        bStaggerAlertActive = true;
    }
}

void AEdrathHUD::UpdateComboChainHUD(int32 ComboStep, float WindowRatio)
{
    CachedComboStep = FMath::Clamp(ComboStep, 0, 3);
    CachedComboWindowRatio = (CachedComboStep > 0) ? FMath::Clamp(WindowRatio, 0.0f, 1.0f) : 0.0f;
    if (OnComboChainHUDUpdated.IsBound())
    {
        OnComboChainHUDUpdated.Broadcast(CachedComboStep, CachedComboWindowRatio);
    }
}

void AEdrathHUD::UpdateBossEncounterHUD(
    const FText& BossDisplayName,
    float HealthRatio,
    float SecondaryRatio,
    bool bEncounterActive)
{
    CachedBossDisplayName = BossDisplayName;
    CachedBossHealthRatio = FMath::Clamp(HealthRatio, 0.0f, 1.0f);
    CachedBossSecondaryRatio = FMath::Clamp(SecondaryRatio, 0.0f, 1.0f);
    bBossEncounterHUDActive = bEncounterActive && (CachedBossHealthRatio > 0.0f);

    if (OnBossEncounterHUDUpdated.IsBound())
    {
        OnBossEncounterHUDUpdated.Broadcast(
            CachedBossDisplayName,
            CachedBossHealthRatio,
            CachedBossSecondaryRatio);
    }
}

void AEdrathHUD::ClearBossEncounterHUD()
{
    bBossEncounterHUDActive = false;
    CachedBossHealthRatio = 0.0f;
    CachedBossSecondaryRatio = 0.0f;
    CachedBossDisplayName = FText::GetEmpty();

    if (OnBossEncounterHUDUpdated.IsBound())
    {
        OnBossEncounterHUDUpdated.Broadcast(CachedBossDisplayName, 0.0f, 0.0f);
    }
}
