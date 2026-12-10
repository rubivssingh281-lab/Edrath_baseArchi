#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "Core/EdrathTypes.h"
#include "Interfaces/IHttpRequest.h"
#include "EdrathMemoryBridgeSubsystem.generated.h"

/**
 * FEdrathRestoredDialogueTurn
 * Represents a single persisted conversation turn retrieved across sessions from the REST API.
 */
USTRUCT(BlueprintType)
struct FEdrathRestoredDialogueTurn
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString Speaker;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString Utterance;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    float LoyaltyDelta = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    float SuspicionDelta = 0.0f;
};

/**
 * FEdrathRestoredWorldFact
 * Represents an established world truth restored from persistent REST storage.
 */
USTRUCT(BlueprintType)
struct FEdrathRestoredWorldFact
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString FactTag;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString Statement;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 MutationVersion = 1;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString Region;
};

/**
 * FEdrathRestoredPlayerDetail
 * Represents explicit personal details or promises shared by the player across sessions.
 */
USTRUCT(BlueprintType)
struct FEdrathRestoredPlayerDetail
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString DetailKey;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString DetailValue;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString Category;
};

/**
 * FEdrathTemporalGraphEdge
 * Bi-temporal narrative relationship edge matching FastAPI TemporalGraphEdgeResponse.
 */
USTRUCT(BlueprintType)
struct FEdrathTemporalGraphEdge
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString Subject;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString Predicate;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString ObjectValue;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString FactSummary;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString TimelineState = TEXT("PresentTimeline");

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    int32 ValidFromChapter = 1;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    int32 ValidToChapter = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    float Confidence = 1.0f;
};

/**
 * FEdrathHybridMemoryHit
 * Ranked recall hit returned by FastAPI Hybrid BM25 + Dense Vector Reciprocal Rank Fusion.
 */
USTRUCT(BlueprintType)
struct FEdrathHybridMemoryHit
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString SourceType;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString Identifier;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString Content;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    float RrfScore = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    float VectorScore = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    float LexicalScore = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    int32 Chapter = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString TimelineState;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    bool bIsActive = true;
};

/**
 * FEdrathRestoredMemoryContext
 * Aggregated cross-session character memory packet returned by GET /api/v1/memory/{player_id}/context/{character_id}.
 */
USTRUCT(BlueprintType)
struct FEdrathRestoredMemoryContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString PlayerId;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FName CharacterId = NAME_None;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    float Loyalty = 50.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    float Suspicion = 10.0f;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString EmotionalStance = TEXT("Neutral");

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString RollingSummary;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    TArray<FEdrathRestoredDialogueTurn> RecentTurns;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    TArray<FEdrathRestoredWorldFact> WorldFacts;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    TArray<FEdrathRestoredPlayerDetail> PlayerDetails;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    TArray<FEdrathTemporalGraphEdge> ActiveGraphEdges;
};

/**
 * FEdrathPlayerMemorySummary
 * Lightweight slot summary counts returned by GET /api/v1/memory/{player_id}/summary.
 */
USTRUCT(BlueprintType)
struct FEdrathPlayerMemorySummary
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    FString PlayerId;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 CharacterStatesCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 DialogueTurnsCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 WorldFactsCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 PlayerDetailsCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    int32 ActiveGraphEdgesCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    int32 HistoricalGraphEdgesCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 TelemetryEventsCount = 0;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI")
    int32 WipeEpoch = 0;
};

/**
 * FEdrathTimelineDiffEntry
 * Single chapter-to-chapter timeline evolution item returned by GET /timeline-diff.
 */
USTRUCT(BlueprintType)
struct FEdrathTimelineDiffEntry
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString Subject;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString Predicate;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString TimelineState = TEXT("PresentTimeline");

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString ChangeType;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString BeforeObject;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString AfterObject;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString BeforeSummary;

    UPROPERTY(BlueprintReadOnly, Category="Edrath|MemoryAPI|Graph")
    FString AfterSummary;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMemoryContextRestoredSignature, FName, CharacterId, bool, bSuccess, const FEdrathRestoredMemoryContext&, Context);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMemorySyncCompletedSignature, bool, bSuccess, int32, HttpStatusCode, const FString&, OperationName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHybridMemoryQueriedSignature, const FString&, QueryText, bool, bSuccess, const TArray<FEdrathHybridMemoryHit>&, Hits);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCampaignExportReceivedSignature, bool, bSuccess, const FString&, ExportJson);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCloudSaveWipedSignature, bool, bSuccess, int32, HttpStatusCode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerMemorySummaryReceivedSignature, bool, bSuccess, const FEdrathPlayerMemorySummary&, Summary);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnTimelineDiffReceivedSignature, int32, FromChapter, int32, ToChapter, bool, bSuccess, const TArray<FEdrathTimelineDiffEntry>&, DiffEntries);

/**
 * UEdrathMemoryBridgeSubsystem
 * Non-blocking HTTP/JSON GameInstance subsystem synchronizing character conversation history,
 * companion emotional stances, world fact mutations, and player details with the FastAPI Memory Service.
 */
UCLASS()
class EDRATH_API UEdrathMemoryBridgeSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Configures endpoint URL, player identifier, and bearer/API-key token. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI")
    void ConfigureServiceConnection(const FString& InBaseUrl, const FString& InPlayerId, const FString& InApiToken);

    /** Validates service URL scheme and blocks SSRF cloud metadata endpoints. */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI")
    bool IsServiceUrlSafe(const FString& Url) const;

    /** Asynchronously posts a dialogue turn to persist conversation memory across sessions. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI")
    bool RecordCharacterConversationTurnAsync(
        FName CharacterId,
        const FString& Speaker,
        const FString& Utterance,
        float LoyaltyDelta = 0.0f,
        float SuspicionDelta = 0.0f,
        const FString& IdempotencyKey = TEXT(""),
        int32 Chapter = 1,
        const FString& TimelineState = TEXT("PresentTimeline"));

    /** Asynchronously syncs a canonical world fact and its mutation version. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI")
    bool SyncWorldFactToCloudAsync(FGameplayTag FactTag, const FString& Statement, int32 MutationVersion, EEdrathRegion Region);

    /** Asynchronously persists an explicit player profile detail or vow. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI")
    bool SavePlayerDetailAsync(const FString& DetailKey, const FString& DetailValue, const FString& Category = TEXT("PlayerProfile"));

    /** Asynchronously upserts a bi-temporal knowledge graph edge preserving prior chapter validity. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Graph")
    bool SyncTemporalGraphFactAsync(
        const FString& Subject,
        const FString& Predicate,
        const FString& ObjectValue,
        const FString& FactSummary,
        int32 Chapter = 1,
        const FString& TimelineState = TEXT("PresentTimeline"),
        float Confidence = 1.0f);

    /** Performs point-in-time bi-temporal + hybrid BM25/vector RRF memory search via GET /query. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Graph")
    bool QueryBiTemporalMemoryAsync(
        const FString& QueryText,
        int32 AsOfChapter = 0,
        const FString& TimelineStateFilter = TEXT(""),
        bool bIncludeHistorical = false,
        int32 TopK = 8);

    /** Fetches restored cross-session memory context (relationship + turns + world facts + player details). */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI")
    bool FetchCharacterMemoryContextAsync(FName CharacterId, int32 MaxTurns = 12);

    /** Dispatches an atomic save-state snapshot payload to POST /api/v1/memory/{player_id}/sync-snapshot. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Sync")
    bool SyncSaveSnapshotJsonAsync(const FString& SnapshotJson);

    /** Requests a complete portable campaign export JSON bundle via GET /api/v1/memory/{player_id}/export. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Portability")
    bool ExportCampaignMemoryAsync(bool bIncludeHistorical = true, int32 MaxTurns = 500);

    /** Uploads an exported or import-formatted campaign JSON bundle via POST /api/v1/memory/{player_id}/import. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Portability")
    bool ImportCampaignMemoryJsonAsync(const FString& CampaignJson, bool bReplaceExisting = true);

    /** Atomically wipes all cloud memory tables & telemetry via DELETE /api/v1/memory/{player_id}. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Portability")
    bool WipeCloudSaveSlotAsync();

    /** Converts a GET /export payload into strict CampaignImportRequest JSON (stripping read-only timestamps/IDs). */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI|Portability")
    FString BuildImportRequestJsonFromExport(const FString& ExportJson, bool bReplaceExisting = true) const;

    /** Hydrates NarrativeSubsystem & local cache offline directly from an exported campaign JSON bundle. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Portability")
    int32 RestoreCampaignFromExportJson(const FString& ExportJson);

    /** Requests O(log N) SQL count metrics and wipe_epoch via GET /api/v1/memory/{player_id}/summary. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI")
    bool FetchPlayerMemorySummaryAsync();

    /** Parses PlayerMemorySummaryResponse JSON into structured Unreal telemetry/summary fields. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Serialization")
    bool ParsePlayerMemorySummaryJson(const FString& JsonPayload, FEdrathPlayerMemorySummary& OutSummary) const;

    /** Fetches ADDED/CHANGED/REMOVED graph deltas between chapters via GET /api/v1/memory/{player_id}/timeline-diff. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Graph")
    bool FetchTimelineDiffAsync(int32 FromChapter = 1, int32 ToChapter = 2, const FString& TimelineStateFilter = TEXT(""));

    /** Parses TimelineDiffResponse JSON into structured chapter evolution entries. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Graph")
    bool ParseTimelineDiffJson(const FString& JsonPayload, TArray<FEdrathTimelineDiffEntry>& OutEntries) const;

    /** Builds deterministic strict JSON payload matching FastAPI DialogueTurnCreateRequest. */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI|Serialization")
    FString BuildTurnRequestJson(
        FName CharacterId,
        const FString& Speaker,
        const FString& Utterance,
        float LoyaltyDelta,
        float SuspicionDelta,
        int32 Chapter = 1,
        const FString& TimelineState = TEXT("PresentTimeline")) const;

    /** Builds deterministic strict JSON payload matching FastAPI TemporalGraphEdgeUpsertRequest. */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI|Serialization")
    FString BuildTemporalGraphFactJson(
        const FString& Subject,
        const FString& Predicate,
        const FString& ObjectValue,
        const FString& FactSummary,
        int32 Chapter = 1,
        const FString& TimelineState = TEXT("PresentTimeline"),
        float Confidence = 1.0f) const;

    /** Builds deterministic strict JSON payload matching FastAPI WorldFactUpsertRequest. */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI|Serialization")
    FString BuildWorldFactRequestJson(FGameplayTag FactTag, const FString& Statement, int32 MutationVersion, EEdrathRegion Region) const;

    /** Builds deterministic strict JSON payload matching FastAPI PlayerDetailUpsertRequest. */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI|Serialization")
    FString BuildPlayerDetailRequestJson(const FString& DetailKey, const FString& DetailValue, const FString& Category) const;

    /** Parses FastAPI CharacterContextResponse JSON into structured Unreal gameplay types and caches it. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Serialization")
    bool ParseCharacterContextJson(const FString& JsonPayload, FEdrathRestoredMemoryContext& OutContext);

    /** Parses FastAPI HybridMemoryQueryResponse JSON into RRF-ranked hit structs. */
    UFUNCTION(BlueprintCallable, Category="Edrath|MemoryAPI|Serialization")
    bool ParseHybridMemoryQueryJson(const FString& JsonPayload, TArray<FEdrathHybridMemoryHit>& OutHits) const;

    /** Retrieves cached restored memory context for a character if already fetched this session. */
    UFUNCTION(BlueprintPure, Category="Edrath|MemoryAPI")
    bool GetCachedCharacterContext(FName CharacterId, FEdrathRestoredMemoryContext& OutContext) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|MemoryAPI")
    FString ServiceBaseUrl = TEXT("http://127.0.0.1:8000");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|MemoryAPI")
    FString ActivePlayerId = TEXT("kael_save_01");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|MemoryAPI")
    FString ApiAuthToken = TEXT("edrath-dev-local-token");

    /** Optional HMAC-SHA256 player-scope token transmitted as X-Player-Token for BOLA isolation. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edrath|MemoryAPI")
    FString PlayerScopeToken;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI")
    FOnMemoryContextRestoredSignature OnMemoryContextRestored;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI")
    FOnMemorySyncCompletedSignature OnMemorySyncCompleted;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI|Graph")
    FOnHybridMemoryQueriedSignature OnHybridMemoryQueried;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI|Portability")
    FOnCampaignExportReceivedSignature OnCampaignExportReceived;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI|Portability")
    FOnCloudSaveWipedSignature OnCloudSaveWiped;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI")
    FOnPlayerMemorySummaryReceivedSignature OnPlayerMemorySummaryReceived;

    UPROPERTY(BlueprintAssignable, Category="Edrath|MemoryAPI|Graph")
    FOnTimelineDiffReceivedSignature OnTimelineDiffReceived;

private:
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> CreateAuthenticatedRequest(const FString& Verb, const FString& RoutePath) const;
    bool DispatchSyncOperationRequest(
        const FString& Verb,
        const FString& RoutePath,
        const FString& BodyJson,
        const FString& OperationName,
        const FString& IdempotencyKey = TEXT(""));
    static FString RegionToString(EEdrathRegion Region);

    UPROPERTY()
    TMap<FName, FEdrathRestoredMemoryContext> CachedCharacterContexts;

    TArray<TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>> PendingRequests;
};
