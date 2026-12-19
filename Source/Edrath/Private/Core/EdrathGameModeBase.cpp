#include "Core/EdrathGameModeBase.h"
#include "Character/KaelCharacter.h"
#include "Core/EdrathPlayerController.h"
#include "Core/EdrathSaveSubsystem.h"
#include "Core/EdrathTelemetrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "UI/EdrathHUD.h"
#include "World/EdrathWeatherSubsystem.h"

AEdrathGameModeBase::AEdrathGameModeBase()
{
    DefaultPawnClass = AKaelCharacter::StaticClass();
    PlayerControllerClass = AEdrathPlayerController::StaticClass();
    HUDClass = AEdrathHUD::StaticClass();
}

bool AEdrathGameModeBase::TransitionToAct(int32 NewActNumber, EEdrathRegion PrimaryRegion)
{
    CurrentActNumber = FMath::Clamp(NewActNumber, 1, 6);
    ActivePrimaryRegion = PrimaryRegion;

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            Narrative->ActiveNarrativeChapter = CurrentActNumber;
        }

        if (UEdrathWeatherSubsystem* Weather = GI->GetSubsystem<UEdrathWeatherSubsystem>())
        {
            EEdrathWeatherType ActWeather = EEdrathWeatherType::ClearChronalSky;
            switch (CurrentActNumber)
            {
                case 1: ActWeather = EEdrathWeatherType::AshenChronalStorm; break;
                case 2: ActWeather = EEdrathWeatherType::VeylPossibilityFog; break;
                case 3: ActWeather = EEdrathWeatherType::HollowgreenSporeRain; break;
                case 4: ActWeather = EEdrathWeatherType::NhalGeothermalSteam; break;
                case 5: ActWeather = EEdrathWeatherType::CrownBlizzard; break;
                case 6: ActWeather = EEdrathWeatherType::UnwrittenChronalSurge; break;
                default: break;
            }
            Weather->SetActiveWeather(ActWeather);
        }

        if (UEdrathTelemetrySubsystem* Telemetry = GI->GetSubsystem<UEdrathTelemetrySubsystem>())
        {
            Telemetry->RecordBreadcrumb(
                TEXT("Campaign"),
                FString::Printf(TEXT("Transitioned to Act %d (Region %d)"),
                    CurrentActNumber, static_cast<uint8>(ActivePrimaryRegion)));
        }
    }

    OnActTransitioned.Broadcast(CurrentActNumber, ActivePrimaryRegion);
    return true;
}

bool AEdrathGameModeBase::SaveCampaignCheckpoint(const FString& SlotName)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UEdrathSaveSubsystem* SaveSys = GI->GetSubsystem<UEdrathSaveSubsystem>())
        {
            const bool bSaved = SaveSys->SaveGameToSlot(SlotName, 0);
            if (bSaved)
            {
                LastCheckpointSlotName = SlotName;
            }
            return bSaved;
        }
    }
    return false;
}

void AEdrathGameModeBase::SyncCampaignActForWorld(UWorld* World, int32 ActNumber, EEdrathRegion PrimaryRegion)
{
    if (!World)
    {
        return;
    }

    if (AEdrathGameModeBase* GM = Cast<AEdrathGameModeBase>(World->GetAuthGameMode()))
    {
        GM->TransitionToAct(ActNumber, PrimaryRegion);
        return;
    }

    const int32 ClampedAct = FMath::Clamp(ActNumber, 1, 6);
    if (UGameInstance* GI = World->GetGameInstance())
    {
        if (UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            Narrative->ActiveNarrativeChapter = ClampedAct;
        }
        if (UEdrathWeatherSubsystem* Weather = GI->GetSubsystem<UEdrathWeatherSubsystem>())
        {
            Weather->SetCanonicalRegionWeather(PrimaryRegion);
        }
    }
}
