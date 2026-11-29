#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "HttpModule.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void UEdrathMemoryBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    CachedCharacterContexts.Empty();
    PendingRequests.Empty();
}

void UEdrathMemoryBridgeSubsystem::Deinitialize()
{
    for (TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>& Req : PendingRequests)
    {
        if (Req.IsValid())
        {
            Req->OnProcessRequestComplete().Unbind();
            Req->CancelRequest();
        }
    }
    PendingRequests.Empty();
    CachedCharacterContexts.Empty();

    Super::Deinitialize();
}

void UEdrathMemoryBridgeSubsystem::ConfigureServiceConnection(
    const FString& InBaseUrl,
    const FString& InPlayerId,
    const FString& InApiToken)
{
    if (IsServiceUrlSafe(InBaseUrl))
    {
        ServiceBaseUrl = InBaseUrl;
        while (ServiceBaseUrl.EndsWith(TEXT("/")))
        {
            ServiceBaseUrl.LeftChopInline(1);
        }
    }
    if (!InPlayerId.IsEmpty())
    {
        ActivePlayerId = InPlayerId;
    }
    if (!InApiToken.IsEmpty())
    {
        ApiAuthToken = InApiToken;
    }
}

bool UEdrathMemoryBridgeSubsystem::IsServiceUrlSafe(const FString& Url) const
{
    const bool bValidScheme = Url.StartsWith(TEXT("http://")) || Url.StartsWith(TEXT("https://"));
    if (!bValidScheme)
    {
        return false;
    }

    // Block SSRF cloud metadata and link-local probe destinations
    if (Url.Contains(TEXT("169.254.169.254")) || Url.Contains(TEXT("metadata.google.internal")))
    {
        return false;
    }

    return true;
}

FString UEdrathMemoryBridgeSubsystem::RegionToString(EEdrathRegion Region)
{
    switch (Region)
    {
        case EEdrathRegion::Veyl:           return TEXT("Veyl");
        case EEdrathRegion::Hollowgreen:    return TEXT("Hollowgreen");
        case EEdrathRegion::AshenExpanse:   return TEXT("AshenExpanse");
        case EEdrathRegion::Nhal:           return TEXT("Nhal");
        case EEdrathRegion::CrownOfWinter:  return TEXT("CrownOfWinter");
        case EEdrathRegion::UnwrittenSea:   return TEXT("UnwrittenSea");
        default:                            return TEXT("Veyl");
    }
}

FString UEdrathMemoryBridgeSubsystem::BuildTurnRequestJson(
    FName CharacterId,
    const FString& Speaker,
    const FString& Utterance,
    float LoyaltyDelta,
    float SuspicionDelta,
    int32 Chapter,
    const FString& TimelineState) const
{
    TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
    RootObj->SetStringField(TEXT("character_id"), CharacterId.ToString());
    RootObj->SetStringField(TEXT("speaker"), Speaker);
    RootObj->SetStringField(TEXT("utterance"), Utterance);
    RootObj->SetNumberField(TEXT("loyalty_delta"), FMath::Clamp(LoyaltyDelta, -100.0f, 100.0f));
    RootObj->SetNumberField(TEXT("suspicion_delta"), FMath::Clamp(SuspicionDelta, -100.0f, 100.0f));
    RootObj->SetNumberField(TEXT("chapter"), FMath::Clamp(Chapter, 1, 1000));
    RootObj->SetStringField(TEXT("timeline_state"), TimelineState.IsEmpty() ? TEXT("PresentTimeline") : TimelineState);

    FString OutputJson;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
    FJsonSerializer::Serialize(RootObj, Writer);
    return OutputJson;
}

FString UEdrathMemoryBridgeSubsystem::BuildTemporalGraphFactJson(
    const FString& Subject,
    const FString& Predicate,
    const FString& ObjectValue,
    const FString& FactSummary,
    int32 Chapter,
    const FString& TimelineState,
    float Confidence) const
{
    TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
    RootObj->SetStringField(TEXT("subject"), Subject);
    RootObj->SetStringField(TEXT("predicate"), Predicate);
    RootObj->SetStringField(TEXT("object_value"), ObjectValue);
    RootObj->SetStringField(TEXT("fact_summary"), FactSummary);
    RootObj->SetNumberField(TEXT("chapter"), FMath::Clamp(Chapter, 1, 1000));
    RootObj->SetStringField(TEXT("timeline_state"), TimelineState.IsEmpty() ? TEXT("PresentTimeline") : TimelineState);
    RootObj->SetNumberField(TEXT("confidence"), FMath::Clamp(Confidence, 0.0f, 1.0f));

    FString OutputJson;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
    FJsonSerializer::Serialize(RootObj, Writer);
    return OutputJson;
}

FString UEdrathMemoryBridgeSubsystem::BuildWorldFactRequestJson(
    FGameplayTag FactTag,
    const FString& Statement,
    int32 MutationVersion,
    EEdrathRegion Region) const
{
    TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
    RootObj->SetStringField(TEXT("fact_tag"), FactTag.IsValid() ? FactTag.ToString() : TEXT("World.Fact.Unknown"));
    RootObj->SetStringField(TEXT("statement"), Statement);
    RootObj->SetNumberField(TEXT("mutation_version"), FMath::Max(1, MutationVersion));
    RootObj->SetStringField(TEXT("region"), RegionToString(Region));

    FString OutputJson;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
    FJsonSerializer::Serialize(RootObj, Writer);
    return OutputJson;
}

FString UEdrathMemoryBridgeSubsystem::BuildPlayerDetailRequestJson(
    const FString& DetailKey,
    const FString& DetailValue,
    const FString& Category) const
{
    TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
    RootObj->SetStringField(TEXT("detail_key"), DetailKey);
    RootObj->SetStringField(TEXT("detail_value"), DetailValue);
    RootObj->SetStringField(TEXT("category"), Category);

    FString OutputJson;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
    FJsonSerializer::Serialize(RootObj, Writer);
    return OutputJson;
}

TSharedRef<IHttpRequest, ESPMode::ThreadSafe> UEdrathMemoryBridgeSubsystem::CreateAuthenticatedRequest(
    const FString& Verb,
    const FString& RoutePath) const
{
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(FString::Printf(TEXT("%s%s"), *ServiceBaseUrl, *RoutePath));
    Request->SetVerb(Verb);
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetHeader(TEXT("X-API-Key"), ApiAuthToken);
    if (!PlayerScopeToken.IsEmpty())
    {
        Request->SetHeader(TEXT("X-Player-Token"), PlayerScopeToken);
    }
    Request->SetTimeout(10.0f);
    return Request;
}

bool UEdrathMemoryBridgeSubsystem::RecordCharacterConversationTurnAsync(
    FName CharacterId,
    const FString& Speaker,
    const FString& Utterance,
    float LoyaltyDelta,
    float SuspicionDelta,
    const FString& IdempotencyKey,
    int32 Chapter,
    const FString& TimelineState)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || CharacterId.IsNone() || Utterance.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/turns"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("POST"), Route);
    if (!IdempotencyKey.IsEmpty())
    {
        Request->SetHeader(TEXT("Idempotency-Key"), IdempotencyKey);
    }
    Request->SetContentAsString(BuildTurnRequestJson(
        CharacterId, Speaker, Utterance, LoyaltyDelta, SuspicionDelta, Chapter, TimelineState));

    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, TEXT("RecordTurn"));
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::SyncWorldFactToCloudAsync(
    FGameplayTag FactTag,
    const FString& Statement,
    int32 MutationVersion,
    EEdrathRegion Region)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || !FactTag.IsValid() || Statement.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/world-facts"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("PUT"), Route);
    Request->SetContentAsString(BuildWorldFactRequestJson(FactTag, Statement, MutationVersion, Region));

    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, TEXT("SyncWorldFact"));
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::SavePlayerDetailAsync(
    const FString& DetailKey,
    const FString& DetailValue,
    const FString& Category)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || DetailKey.IsEmpty() || DetailValue.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/player-details"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("PUT"), Route);
    Request->SetContentAsString(BuildPlayerDetailRequestJson(DetailKey, DetailValue, Category));

    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, TEXT("SavePlayerDetail"));
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::SyncTemporalGraphFactAsync(
    const FString& Subject,
    const FString& Predicate,
    const FString& ObjectValue,
    const FString& FactSummary,
    int32 Chapter,
    const FString& TimelineState,
    float Confidence)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || Subject.IsEmpty() || Predicate.IsEmpty() || ObjectValue.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/graph-facts"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("PUT"), Route);
    Request->SetContentAsString(BuildTemporalGraphFactJson(
        Subject, Predicate, ObjectValue, FactSummary, Chapter, TimelineState, Confidence));

    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, TEXT("SyncTemporalGraphFact"));
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::QueryBiTemporalMemoryAsync(
    const FString& QueryText,
    int32 AsOfChapter,
    const FString& TimelineStateFilter,
    bool bIncludeHistorical,
    int32 TopK)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || QueryText.IsEmpty())
    {
        return false;
    }

    FString Route = FString::Printf(
        TEXT("/api/v1/memory/%s/query?q=%s&top_k=%d"),
        *ActivePlayerId,
        *FGenericPlatformHttp::UrlEncode(QueryText),
        FMath::Clamp(TopK, 1, 50));

    if (AsOfChapter > 0)
    {
        Route += FString::Printf(TEXT("&as_of_chapter=%d"), AsOfChapter);
    }
    if (!TimelineStateFilter.IsEmpty())
    {
        Route += FString::Printf(TEXT("&timeline_state=%s"), *FGenericPlatformHttp::UrlEncode(TimelineStateFilter));
    }
    if (bIncludeHistorical)
    {
        Route += TEXT("&include_historical=true");
    }

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("GET"), Route);
    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);

    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, QueryText](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);

            TArray<FEdrathHybridMemoryHit> Hits;
            bool bSuccess = false;
            if (bConnectedSuccessfully && RespPtr.IsValid() && RespPtr->GetResponseCode() == 200)
            {
                bSuccess = WeakSelf->ParseHybridMemoryQueryJson(RespPtr->GetContentAsString(), Hits);
            }
            WeakSelf->OnHybridMemoryQueried.Broadcast(QueryText, bSuccess, Hits);
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::SyncSaveSnapshotJsonAsync(const FString& SnapshotJson)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || SnapshotJson.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/sync-snapshot"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("POST"), Route);
    Request->SetContentAsString(SnapshotJson);

    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, TEXT("SyncSaveSnapshot"));
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::FetchCharacterMemoryContextAsync(FName CharacterId, int32 MaxTurns)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || CharacterId.IsNone())
    {
        return false;
    }

    const int32 SafeMaxTurns = FMath::Clamp(MaxTurns, 1, 200);
    const FString Route = FString::Printf(
        TEXT("/api/v1/memory/%s/context/%s?max_turns=%d"),
        *ActivePlayerId,
        *CharacterId.ToString(),
        SafeMaxTurns);

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("GET"), Route);
    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);

    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, CharacterId](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);

            FEdrathRestoredMemoryContext Context;
            Context.CharacterId = CharacterId;
            bool bSuccess = false;

            if (bConnectedSuccessfully && RespPtr.IsValid() && RespPtr->GetResponseCode() == 200)
            {
                bSuccess = WeakSelf->ParseCharacterContextJson(RespPtr->GetContentAsString(), Context);
            }

            WeakSelf->OnMemoryContextRestored.Broadcast(CharacterId, bSuccess, Context);
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::ParseCharacterContextJson(
    const FString& JsonPayload,
    FEdrathRestoredMemoryContext& OutContext)
{
    TSharedPtr<FJsonObject> RootObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonPayload);
    if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
    {
        return false;
    }

    FString ParsedPlayerId;
    FString ParsedCharId;
    if (!RootObj->TryGetStringField(TEXT("player_id"), ParsedPlayerId) ||
        !RootObj->TryGetStringField(TEXT("character_id"), ParsedCharId))
    {
        return false;
    }

    OutContext = FEdrathRestoredMemoryContext();
    OutContext.PlayerId = ParsedPlayerId;
    OutContext.CharacterId = FName(*ParsedCharId);

    const TSharedPtr<FJsonObject>* StateObjPtr = nullptr;
    if (RootObj->TryGetObjectField(TEXT("character_state"), StateObjPtr) && StateObjPtr && StateObjPtr->IsValid())
    {
        const TSharedPtr<FJsonObject>& StateObj = *StateObjPtr;
        double LoyaltyVal = 50.0;
        double SuspicionVal = 10.0;
        StateObj->TryGetNumberField(TEXT("loyalty"), LoyaltyVal);
        StateObj->TryGetNumberField(TEXT("suspicion"), SuspicionVal);
        StateObj->TryGetStringField(TEXT("emotional_stance"), OutContext.EmotionalStance);
        StateObj->TryGetStringField(TEXT("rolling_summary"), OutContext.RollingSummary);
        OutContext.Loyalty = static_cast<float>(LoyaltyVal);
        OutContext.Suspicion = static_cast<float>(SuspicionVal);
    }

    const TArray<TSharedPtr<FJsonValue>>* TurnsArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("recent_turns"), TurnsArray) && TurnsArray)
    {
        for (const TSharedPtr<FJsonValue>& Val : *TurnsArray)
        {
            const TSharedPtr<FJsonObject> TurnObj = Val.IsValid() ? Val->AsObject() : nullptr;
            if (TurnObj.IsValid())
            {
                FEdrathRestoredDialogueTurn Turn;
                TurnObj->TryGetStringField(TEXT("speaker"), Turn.Speaker);
                TurnObj->TryGetStringField(TEXT("utterance"), Turn.Utterance);
                double LD = 0.0;
                double SD = 0.0;
                TurnObj->TryGetNumberField(TEXT("loyalty_delta"), LD);
                TurnObj->TryGetNumberField(TEXT("suspicion_delta"), SD);
                Turn.LoyaltyDelta = static_cast<float>(LD);
                Turn.SuspicionDelta = static_cast<float>(SD);
                OutContext.RecentTurns.Add(Turn);
            }
        }
    }

    const TArray<TSharedPtr<FJsonValue>>* FactsArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("world_facts"), FactsArray) && FactsArray)
    {
        for (const TSharedPtr<FJsonValue>& Val : *FactsArray)
        {
            const TSharedPtr<FJsonObject> FactObj = Val.IsValid() ? Val->AsObject() : nullptr;
            if (FactObj.IsValid())
            {
                FEdrathRestoredWorldFact Fact;
                FactObj->TryGetStringField(TEXT("fact_tag"), Fact.FactTag);
                FactObj->TryGetStringField(TEXT("statement"), Fact.Statement);
                FactObj->TryGetStringField(TEXT("region"), Fact.Region);
                int32 MutVer = 1;
                FactObj->TryGetNumberField(TEXT("mutation_version"), MutVer);
                Fact.MutationVersion = MutVer;
                OutContext.WorldFacts.Add(Fact);
            }
        }
    }

    const TArray<TSharedPtr<FJsonValue>>* DetailsArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("player_details"), DetailsArray) && DetailsArray)
    {
        for (const TSharedPtr<FJsonValue>& Val : *DetailsArray)
        {
            const TSharedPtr<FJsonObject> DetailObj = Val.IsValid() ? Val->AsObject() : nullptr;
            if (DetailObj.IsValid())
            {
                FEdrathRestoredPlayerDetail Detail;
                DetailObj->TryGetStringField(TEXT("detail_key"), Detail.DetailKey);
                DetailObj->TryGetStringField(TEXT("detail_value"), Detail.DetailValue);
                DetailObj->TryGetStringField(TEXT("category"), Detail.Category);
                OutContext.PlayerDetails.Add(Detail);
            }
        }
    }

    const TArray<TSharedPtr<FJsonValue>>* EdgesArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("active_graph_edges"), EdgesArray) && EdgesArray)
    {
        for (const TSharedPtr<FJsonValue>& Val : *EdgesArray)
        {
            const TSharedPtr<FJsonObject> EdgeObj = Val.IsValid() ? Val->AsObject() : nullptr;
            if (EdgeObj.IsValid())
            {
                FEdrathTemporalGraphEdge Edge;
                EdgeObj->TryGetStringField(TEXT("subject"), Edge.Subject);
                EdgeObj->TryGetStringField(TEXT("predicate"), Edge.Predicate);
                EdgeObj->TryGetStringField(TEXT("object_value"), Edge.ObjectValue);
                EdgeObj->TryGetStringField(TEXT("fact_summary"), Edge.FactSummary);
                EdgeObj->TryGetStringField(TEXT("timeline_state"), Edge.TimelineState);
                EdgeObj->TryGetNumberField(TEXT("valid_from_chapter"), Edge.ValidFromChapter);
                int32 ValidTo = 0;
                if (EdgeObj->TryGetNumberField(TEXT("valid_to_chapter"), ValidTo))
                {
                    Edge.ValidToChapter = ValidTo;
                }
                double ConfVal = 1.0;
                EdgeObj->TryGetNumberField(TEXT("confidence"), ConfVal);
                Edge.Confidence = static_cast<float>(ConfVal);
                OutContext.ActiveGraphEdges.Add(Edge);
            }
        }
    }

    CachedCharacterContexts.Add(OutContext.CharacterId, OutContext);
    return true;
}

bool UEdrathMemoryBridgeSubsystem::ParseHybridMemoryQueryJson(
    const FString& JsonPayload,
    TArray<FEdrathHybridMemoryHit>& OutHits) const
{
    OutHits.Reset();

    TSharedPtr<FJsonObject> RootObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonPayload);
    if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
    {
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* HitsArray = nullptr;
    if (!RootObj->TryGetArrayField(TEXT("hits"), HitsArray) || !HitsArray)
    {
        return false;
    }

    for (const TSharedPtr<FJsonValue>& Val : *HitsArray)
    {
        const TSharedPtr<FJsonObject> HitObj = Val.IsValid() ? Val->AsObject() : nullptr;
        if (!HitObj.IsValid())
        {
            continue;
        }

        FEdrathHybridMemoryHit Hit;
        HitObj->TryGetStringField(TEXT("source_type"), Hit.SourceType);
        HitObj->TryGetStringField(TEXT("identifier"), Hit.Identifier);
        HitObj->TryGetStringField(TEXT("content"), Hit.Content);

        double RrfVal = 0.0;
        double VecVal = 0.0;
        double LexVal = 0.0;
        HitObj->TryGetNumberField(TEXT("rrf_score"), RrfVal);
        HitObj->TryGetNumberField(TEXT("vector_score"), VecVal);
        HitObj->TryGetNumberField(TEXT("lexical_score"), LexVal);
        Hit.RrfScore = static_cast<float>(RrfVal);
        Hit.VectorScore = static_cast<float>(VecVal);
        Hit.LexicalScore = static_cast<float>(LexVal);

        int32 ChapterVal = 0;
        if (HitObj->TryGetNumberField(TEXT("chapter"), ChapterVal))
        {
            Hit.Chapter = ChapterVal;
        }
        HitObj->TryGetStringField(TEXT("timeline_state"), Hit.TimelineState);
        HitObj->TryGetBoolField(TEXT("is_active"), Hit.bIsActive);

        OutHits.Add(Hit);
    }

    return true;
}

bool UEdrathMemoryBridgeSubsystem::GetCachedCharacterContext(
    FName CharacterId,
    FEdrathRestoredMemoryContext& OutContext) const
{
    if (const FEdrathRestoredMemoryContext* Found = CachedCharacterContexts.Find(CharacterId))
    {
        OutContext = *Found;
        return true;
    }
    return false;
}
