#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/EdrathTypes.h"
#include "GameplayTagContainer.h"
#include "Interfaces/IHttpRequest.h"
#include "EdrathTelemetrySubsystem.generated.h"

/**
 * Categorization for recorded telemetry events.
 */
UENUM(BlueprintType)
enum class ETelemetryEventType : uint8
{
    NarrativeChoice,
    MemoryMutation,
    ClockInstability,
    EndingReached,
    CrashBreadcrumb
};

/**
 * A single structured telemetry data payload record.
 */
USTRUCT(BlueprintType)
struct FEdrathTelemetryEvent
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Telemetry")
    ETelemetryEventType EventType = ETelemetryEventType::NarrativeChoice;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Telemetry")
    FString EventName;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Telemetry")
    FString PayloadJson;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Telemetry")
    float TimestampSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Telemetry")
    FGuid SessionId;
};

/**
 * Ring buffer breadcrumb record for native crash dump symbolication.
 */
USTRUCT(BlueprintType)
struct FEdrathCrashBreadcrumb
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Crash")
    FString Category;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Crash")
    FString Message;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|Crash")
    float TimestampSeconds = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTelemetryBatchDispatchedSignature, int32, EventsDispatchedCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnTelemetryHttpCompletedSignature, bool, bSuccess, int32, HttpStatusCode, int32, EventsCount);

/**
 * UEdrathTelemetrySubsystem
 * Asynchronous GameInstance subsystem that aggregates gameplay telemetry (narrative branches,
 * memory mutations, clock instability events, ending selections) and Sentry-compatible
 * crash breadcrumbs without blocking the main game thread.
 */
UCLASS()
class EDRATH_API UEdrathTelemetrySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Records a player narrative branching choice. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    void RecordNarrativeChoice(FGameplayTag QuestTag, const FString& ChoiceKey);

    /** Records a witness or living NPC memory mutation. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    void RecordMemoryMutation(FGuid NpcId, FGameplayTag MemoryTag, int32 MutationVersion);

    /** Records Black Clock temporal instability event at world coordinates for heatmap generation. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    void RecordClockInstabilityEvent(EEdrathRegion Region, float InstabilityAmount, const FVector& Epicenter);

    /** Records the ultimate story ending selected by the player. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    void RecordEndingSelection(EEdrathEndingType ChosenEnding);

    /** Records an in-memory breadcrumb log for Sentry crash diagnostics. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry|Crash")
    void RecordBreadcrumb(const FString& Category, const FString& Message);

    /** Flushes the event buffer into a serialized JSON payload string ready for async HTTP dispatch. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    FString FlushAndSerializeTelemetryBatch();

    /** Configures remote HTTP telemetry ingestion endpoint and authentication credentials. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry|HTTP")
    void ConfigureTelemetryService(
        const FString& InBaseUrl,
        const FString& InPlayerId,
        const FString& InApiToken,
        const FString& InPlayerScopeToken = TEXT(""));

    /** Validates telemetry service URL scheme and blocks SSRF cloud metadata endpoints. */
    UFUNCTION(BlueprintPure, Category="Edrath|Telemetry|HTTP")
    bool IsTelemetryUrlSafe(const FString& Url) const;

    /** Flushes queued events asynchronously to POST /api/v1/telemetry/{player_id}/batches. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry|HTTP")
    bool DispatchTelemetryBatchAsync();

    /** Serializes queued telemetry events safely to disk (Saved/Telemetry/) during shutdown. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    FString FlushTelemetrySpoolToDisk(const FString& OptionalFilePath = TEXT(""));

    /** Scans Saved/Telemetry/ on startup, atomically claims valid spools, and replays HTTP batches. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry|HTTP")
    int32 ReplayPendingTelemetrySpoolsAsync(const FString& OptionalSpoolDir = TEXT(""));

    /** Clears all queued telemetry events. */
    UFUNCTION(BlueprintCallable, Category="Edrath|Telemetry")
    void ClearQueue();

    /** Returns count of pending queued telemetry events. */
    UFUNCTION(BlueprintPure, Category="Edrath|Telemetry")
    int32 GetQueuedEventCount() const { return EventQueue.Num(); }

    /** Returns count of recorded breadcrumbs in ring buffer. */
    UFUNCTION(BlueprintPure, Category="Edrath|Telemetry")
    int32 GetBreadcrumbCount() const { return BreadcrumbRingBuffer.Num(); }

    /** Returns the unique session GUID for current run. */
    UFUNCTION(BlueprintPure, Category="Edrath|Telemetry")
    FGuid GetSessionId() const { return CurrentSessionId; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Telemetry|HTTP")
    FString TelemetryBaseUrl = TEXT("http://127.0.0.1:8000");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Telemetry|HTTP")
    FString ActivePlayerId = TEXT("kael_save_01");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Telemetry|HTTP")
    FString ApiAuthToken = TEXT("edrath-dev-local-token");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|Telemetry|HTTP")
    FString PlayerScopeToken;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Telemetry")
    FOnTelemetryBatchDispatchedSignature OnTelemetryBatchDispatched;

    UPROPERTY(BlueprintAssignable, Category="Edrath|Telemetry|HTTP")
    FOnTelemetryHttpCompletedSignature OnTelemetryHttpCompleted;

protected:
    UPROPERTY(EditDefaultsOnly, Category="Edrath|Telemetry|Config")
    int32 MaxQueueCapacity = 256;

    UPROPERTY(EditDefaultsOnly, Category="Edrath|Telemetry|Config")
    int32 MaxBreadcrumbCapacity = 64;

private:
    static FString EventTypeToWireName(ETelemetryEventType Type);
    void EnqueueEvent(ETelemetryEventType Type, const FString& Name, const FString& Payload);

    TArray<FEdrathTelemetryEvent> EventQueue;
    TArray<FEdrathCrashBreadcrumb> BreadcrumbRingBuffer;
    TArray<TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>> PendingHttpRequests;
    FGuid CurrentSessionId;
};
