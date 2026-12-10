#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "Core/EdrathNetworkUtils.h"
#include "Engine/GameInstance.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Interfaces/IHttpResponse.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
    void ParseTurnObject(const TSharedPtr<FJsonObject>& TurnObj, FEdrathRestoredDialogueTurn& OutTurn)
    {
        if (!TurnObj.IsValid())
        {
            return;
        }
        TurnObj->TryGetStringField(TEXT("speaker"), OutTurn.Speaker);
        TurnObj->TryGetStringField(TEXT("utterance"), OutTurn.Utterance);
        double LD = 0.0;
        double SD = 0.0;
        TurnObj->TryGetNumberField(TEXT("loyalty_delta"), LD);
        TurnObj->TryGetNumberField(TEXT("suspicion_delta"), SD);
        OutTurn.LoyaltyDelta = static_cast<float>(LD);
        OutTurn.SuspicionDelta = static_cast<float>(SD);
    }

    void ParseWorldFactsFromRoot(const TSharedPtr<FJsonObject>& RootObj, TArray<FEdrathRestoredWorldFact>& OutFacts)
    {
        const TArray<TSharedPtr<FJsonValue>>* FactsArray = nullptr;
        if (!RootObj.IsValid() || !RootObj->TryGetArrayField(TEXT("world_facts"), FactsArray) || !FactsArray)
        {
            return;
        }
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
                OutFacts.Add(Fact);
            }
        }
    }

    void ParsePlayerDetailsFromRoot(const TSharedPtr<FJsonObject>& RootObj, TArray<FEdrathRestoredPlayerDetail>& OutDetails)
    {
        const TArray<TSharedPtr<FJsonValue>>* DetailsArray = nullptr;
        if (!RootObj.IsValid() || !RootObj->TryGetArrayField(TEXT("player_details"), DetailsArray) || !DetailsArray)
        {
            return;
        }
        for (const TSharedPtr<FJsonValue>& Val : *DetailsArray)
        {
            const TSharedPtr<FJsonObject> DetailObj = Val.IsValid() ? Val->AsObject() : nullptr;
            if (DetailObj.IsValid())
            {
                FEdrathRestoredPlayerDetail Detail;
                DetailObj->TryGetStringField(TEXT("detail_key"), Detail.DetailKey);
                DetailObj->TryGetStringField(TEXT("detail_value"), Detail.DetailValue);
                DetailObj->TryGetStringField(TEXT("category"), Detail.Category);
                OutDetails.Add(Detail);
            }
        }
    }

    void ParseGraphEdgesFromRoot(
        const TSharedPtr<FJsonObject>& RootObj,
        const TCHAR* FieldName,
        bool bActiveOnly,
        TArray<FEdrathTemporalGraphEdge>& OutEdges)
    {
        const TArray<TSharedPtr<FJsonValue>>* EdgesArray = nullptr;
        if (!RootObj.IsValid() || !RootObj->TryGetArrayField(FieldName, EdgesArray) || !EdgesArray)
        {
            return;
        }
        for (const TSharedPtr<FJsonValue>& Val : *EdgesArray)
        {
            const TSharedPtr<FJsonObject> EdgeObj = Val.IsValid() ? Val->AsObject() : nullptr;
            if (!EdgeObj.IsValid())
            {
                continue;
            }
            int32 ValidTo = 0;
            const bool bHasValidTo = EdgeObj->TryGetNumberField(TEXT("valid_to_chapter"), ValidTo);
            if (bActiveOnly && bHasValidTo)
            {
                continue;
            }
            FEdrathTemporalGraphEdge Edge;
            EdgeObj->TryGetStringField(TEXT("subject"), Edge.Subject);
            EdgeObj->TryGetStringField(TEXT("predicate"), Edge.Predicate);
            EdgeObj->TryGetStringField(TEXT("object_value"), Edge.ObjectValue);
            EdgeObj->TryGetStringField(TEXT("fact_summary"), Edge.FactSummary);
            EdgeObj->TryGetStringField(TEXT("timeline_state"), Edge.TimelineState);
            EdgeObj->TryGetNumberField(TEXT("valid_from_chapter"), Edge.ValidFromChapter);
            if (bHasValidTo)
            {
                Edge.ValidToChapter = ValidTo;
            }
            double ConfVal = 1.0;
            EdgeObj->TryGetNumberField(TEXT("confidence"), ConfVal);
            Edge.Confidence = static_cast<float>(ConfVal);
            OutEdges.Add(Edge);
        }
    }
}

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
        ServiceBaseUrl = FEdrathNetworkUtils::NormalizeServiceBaseUrl(InBaseUrl);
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
    return FEdrathNetworkUtils::IsServiceUrlSafe(Url);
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
    return FEdrathNetworkUtils::CreateAuthenticatedJsonRequest(
        Verb, ServiceBaseUrl, RoutePath, ApiAuthToken, PlayerScopeToken, 10.0f);
}

bool UEdrathMemoryBridgeSubsystem::DispatchSyncOperationRequest(
    const FString& Verb,
    const FString& RoutePath,
    const FString& BodyJson,
    const FString& OperationName,
    const FString& IdempotencyKey)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || ActivePlayerId.IsEmpty())
    {
        return false;
    }

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(Verb, RoutePath);
    if (!IdempotencyKey.IsEmpty())
    {
        Request->SetHeader(TEXT("Idempotency-Key"), IdempotencyKey);
    }
    if (!BodyJson.IsEmpty())
    {
        Request->SetContentAsString(BodyJson);
    }

    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, OperationName](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, OperationName);
        });

    return Request->ProcessRequest();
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
    if (CharacterId.IsNone() || Utterance.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/turns"), *ActivePlayerId);
    return DispatchSyncOperationRequest(
        TEXT("POST"),
        Route,
        BuildTurnRequestJson(CharacterId, Speaker, Utterance, LoyaltyDelta, SuspicionDelta, Chapter, TimelineState),
        TEXT("RecordTurn"),
        IdempotencyKey);
}

bool UEdrathMemoryBridgeSubsystem::SyncWorldFactToCloudAsync(
    FGameplayTag FactTag,
    const FString& Statement,
    int32 MutationVersion,
    EEdrathRegion Region)
{
    if (!FactTag.IsValid() || Statement.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/world-facts"), *ActivePlayerId);
    return DispatchSyncOperationRequest(
        TEXT("PUT"),
        Route,
        BuildWorldFactRequestJson(FactTag, Statement, MutationVersion, Region),
        TEXT("SyncWorldFact"));
}

bool UEdrathMemoryBridgeSubsystem::SavePlayerDetailAsync(
    const FString& DetailKey,
    const FString& DetailValue,
    const FString& Category)
{
    if (DetailKey.IsEmpty() || DetailValue.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/player-details"), *ActivePlayerId);
    return DispatchSyncOperationRequest(
        TEXT("PUT"),
        Route,
        BuildPlayerDetailRequestJson(DetailKey, DetailValue, Category),
        TEXT("SavePlayerDetail"));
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
    if (Subject.IsEmpty() || Predicate.IsEmpty() || ObjectValue.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/graph-facts"), *ActivePlayerId);
    return DispatchSyncOperationRequest(
        TEXT("PUT"),
        Route,
        BuildTemporalGraphFactJson(Subject, Predicate, ObjectValue, FactSummary, Chapter, TimelineState, Confidence),
        TEXT("SyncTemporalGraphFact"));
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
    if (SnapshotJson.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/sync-snapshot"), *ActivePlayerId);
    return DispatchSyncOperationRequest(TEXT("POST"), Route, SnapshotJson, TEXT("SyncSaveSnapshot"));
}

bool UEdrathMemoryBridgeSubsystem::ExportCampaignMemoryAsync(bool bIncludeHistorical, int32 MaxTurns)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || ActivePlayerId.IsEmpty())
    {
        return false;
    }

    const int32 SafeMaxTurns = FMath::Clamp(MaxTurns, 1, 2000);
    const FString Route = FString::Printf(
        TEXT("/api/v1/memory/%s/export?include_historical=%s&max_turns=%d"),
        *ActivePlayerId,
        bIncludeHistorical ? TEXT("true") : TEXT("false"),
        SafeMaxTurns);

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("GET"), Route);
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
            const bool bSuccess = bConnectedSuccessfully && RespPtr.IsValid() && RespPtr->GetResponseCode() == 200;
            const FString Payload = bSuccess ? RespPtr->GetContentAsString() : FString();
            if (bSuccess)
            {
                WeakSelf->RestoreCampaignFromExportJson(Payload);
            }
            WeakSelf->OnCampaignExportReceived.Broadcast(bSuccess, Payload);
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::FetchPlayerMemorySummaryAsync()
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || ActivePlayerId.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/summary"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("GET"), Route);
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
            FEdrathPlayerMemorySummary Summary;
            bool bSuccess = false;
            if (bConnectedSuccessfully && RespPtr.IsValid() && RespPtr->GetResponseCode() == 200)
            {
                bSuccess = WeakSelf->ParsePlayerMemorySummaryJson(RespPtr->GetContentAsString(), Summary);
            }
            WeakSelf->OnPlayerMemorySummaryReceived.Broadcast(bSuccess, Summary);
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::FetchTimelineDiffAsync(
    int32 FromChapter,
    int32 ToChapter,
    const FString& TimelineStateFilter)
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || ActivePlayerId.IsEmpty())
    {
        return false;
    }

    const int32 SafeFrom = FMath::Clamp(FromChapter, 1, 1000);
    const int32 SafeTo = FMath::Clamp(ToChapter, 1, 1000);
    FString Route = FString::Printf(
        TEXT("/api/v1/memory/%s/timeline-diff?from_chapter=%d&to_chapter=%d"),
        *ActivePlayerId,
        SafeFrom,
        SafeTo);
    if (!TimelineStateFilter.IsEmpty())
    {
        Route += FString::Printf(TEXT("&timeline_state=%s"), *FGenericPlatformHttp::UrlEncode(TimelineStateFilter));
    }

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("GET"), Route);
    TWeakObjectPtr<UEdrathMemoryBridgeSubsystem> WeakSelf(this);
    PendingRequests.Add(Request);

    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, SafeFrom, SafeTo](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingRequests.Remove(ReqPtr);
            TArray<FEdrathTimelineDiffEntry> Entries;
            bool bSuccess = false;
            if (bConnectedSuccessfully && RespPtr.IsValid() && RespPtr->GetResponseCode() == 200)
            {
                bSuccess = WeakSelf->ParseTimelineDiffJson(RespPtr->GetContentAsString(), Entries);
            }
            WeakSelf->OnTimelineDiffReceived.Broadcast(SafeFrom, SafeTo, bSuccess, Entries);
        });

    return Request->ProcessRequest();
}

bool UEdrathMemoryBridgeSubsystem::ImportCampaignMemoryJsonAsync(const FString& CampaignJson, bool bReplaceExisting)
{
    if (CampaignJson.IsEmpty())
    {
        return false;
    }

    FString ImportBody = CampaignJson;
    if (CampaignJson.Contains(TEXT("exported_at")) || CampaignJson.Contains(TEXT("telemetry_events_count")))
    {
        ImportBody = BuildImportRequestJsonFromExport(CampaignJson, bReplaceExisting);
        if (ImportBody.IsEmpty())
        {
            return false;
        }
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s/import"), *ActivePlayerId);
    return DispatchSyncOperationRequest(TEXT("POST"), Route, ImportBody, TEXT("ImportCampaign"));
}

bool UEdrathMemoryBridgeSubsystem::WipeCloudSaveSlotAsync()
{
    if (!IsServiceUrlSafe(ServiceBaseUrl) || ActivePlayerId.IsEmpty())
    {
        return false;
    }

    const FString Route = FString::Printf(TEXT("/api/v1/memory/%s"), *ActivePlayerId);
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = CreateAuthenticatedRequest(TEXT("DELETE"), Route);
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
            if (bOk)
            {
                WeakSelf->CachedCharacterContexts.Empty();
            }
            WeakSelf->OnCloudSaveWiped.Broadcast(bOk, Code);
            WeakSelf->OnMemorySyncCompleted.Broadcast(bOk, Code, TEXT("WipeCloudSaveSlot"));
        });

    return Request->ProcessRequest();
}

FString UEdrathMemoryBridgeSubsystem::BuildImportRequestJsonFromExport(
    const FString& ExportJson,
    bool bReplaceExisting) const
{
    TSharedPtr<FJsonObject> SrcObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ExportJson);
    if (!FJsonSerializer::Deserialize(Reader, SrcObj) || !SrcObj.IsValid())
    {
        return FString();
    }

    TSharedRef<FJsonObject> OutObj = MakeShared<FJsonObject>();
    OutObj->SetBoolField(TEXT("replace_existing"), bReplaceExisting);

    TArray<TSharedPtr<FJsonValue>> SanitizedStates;
    const TArray<TSharedPtr<FJsonValue>>* SrcStates = nullptr;
    if (SrcObj->TryGetArrayField(TEXT("character_states"), SrcStates) && SrcStates)
    {
        for (const TSharedPtr<FJsonValue>& Val : *SrcStates)
        {
            const TSharedPtr<FJsonObject> Item = Val.IsValid() ? Val->AsObject() : nullptr;
            FString CharId;
            if (!Item.IsValid() || !Item->TryGetStringField(TEXT("character_id"), CharId))
            {
                continue;
            }
            TSharedRef<FJsonObject> Clean = MakeShared<FJsonObject>();
            Clean->SetStringField(TEXT("character_id"), CharId);
            double Loyalty = 50.0;
            double Suspicion = 10.0;
            FString Stance = TEXT("Neutral");
            FString Summary;
            Item->TryGetNumberField(TEXT("loyalty"), Loyalty);
            Item->TryGetNumberField(TEXT("suspicion"), Suspicion);
            Item->TryGetStringField(TEXT("emotional_stance"), Stance);
            Item->TryGetStringField(TEXT("rolling_summary"), Summary);
            Clean->SetNumberField(TEXT("loyalty"), FMath::Clamp(Loyalty, 0.0, 100.0));
            Clean->SetNumberField(TEXT("suspicion"), FMath::Clamp(Suspicion, 0.0, 100.0));
            Clean->SetStringField(TEXT("emotional_stance"), Stance);
            Clean->SetStringField(TEXT("rolling_summary"), Summary);
            SanitizedStates.Add(MakeShared<FJsonValueObject>(Clean));
        }
    }
    OutObj->SetArrayField(TEXT("character_states"), SanitizedStates);

    TArray<TSharedPtr<FJsonValue>> SanitizedTurns;
    const TArray<TSharedPtr<FJsonValue>>* SrcTurns = nullptr;
    if (SrcObj->TryGetArrayField(TEXT("dialogue_turns"), SrcTurns) && SrcTurns)
    {
        for (const TSharedPtr<FJsonValue>& Val : *SrcTurns)
        {
            const TSharedPtr<FJsonObject> Item = Val.IsValid() ? Val->AsObject() : nullptr;
            FString CharId;
            FString Speaker;
            FString Utterance;
            if (!Item.IsValid() ||
                !Item->TryGetStringField(TEXT("character_id"), CharId) ||
                !Item->TryGetStringField(TEXT("speaker"), Speaker) ||
                !Item->TryGetStringField(TEXT("utterance"), Utterance))
            {
                continue;
            }
            TSharedRef<FJsonObject> Clean = MakeShared<FJsonObject>();
            Clean->SetStringField(TEXT("character_id"), CharId);
            Clean->SetStringField(TEXT("speaker"), Speaker);
            Clean->SetStringField(TEXT("utterance"), Utterance);
            double LD = 0.0;
            double SD = 0.0;
            Item->TryGetNumberField(TEXT("loyalty_delta"), LD);
            Item->TryGetNumberField(TEXT("suspicion_delta"), SD);
            Clean->SetNumberField(TEXT("loyalty_delta"), LD);
            Clean->SetNumberField(TEXT("suspicion_delta"), SD);
            SanitizedTurns.Add(MakeShared<FJsonValueObject>(Clean));
        }
    }
    OutObj->SetArrayField(TEXT("dialogue_turns"), SanitizedTurns);

    TArray<FEdrathRestoredWorldFact> ParsedFacts;
    ParseWorldFactsFromRoot(SrcObj, ParsedFacts);
    TArray<TSharedPtr<FJsonValue>> SanitizedFacts;
    for (const FEdrathRestoredWorldFact& Fact : ParsedFacts)
    {
        TSharedRef<FJsonObject> Clean = MakeShared<FJsonObject>();
        Clean->SetStringField(TEXT("fact_tag"), Fact.FactTag);
        Clean->SetStringField(TEXT("statement"), Fact.Statement);
        Clean->SetNumberField(TEXT("mutation_version"), FMath::Max(1, Fact.MutationVersion));
        Clean->SetStringField(TEXT("region"), Fact.Region.IsEmpty() ? TEXT("Veyl") : Fact.Region);
        SanitizedFacts.Add(MakeShared<FJsonValueObject>(Clean));
    }
    OutObj->SetArrayField(TEXT("world_facts"), SanitizedFacts);

    TArray<FEdrathRestoredPlayerDetail> ParsedDetails;
    ParsePlayerDetailsFromRoot(SrcObj, ParsedDetails);
    TArray<TSharedPtr<FJsonValue>> SanitizedDetails;
    for (const FEdrathRestoredPlayerDetail& Detail : ParsedDetails)
    {
        TSharedRef<FJsonObject> Clean = MakeShared<FJsonObject>();
        Clean->SetStringField(TEXT("detail_key"), Detail.DetailKey);
        Clean->SetStringField(TEXT("detail_value"), Detail.DetailValue);
        Clean->SetStringField(TEXT("category"), Detail.Category.IsEmpty() ? TEXT("PlayerProfile") : Detail.Category);
        SanitizedDetails.Add(MakeShared<FJsonValueObject>(Clean));
    }
    OutObj->SetArrayField(TEXT("player_details"), SanitizedDetails);

    TArray<FEdrathTemporalGraphEdge> ParsedEdges;
    ParseGraphEdgesFromRoot(SrcObj, TEXT("temporal_graph_edges"), false, ParsedEdges);
    TArray<TSharedPtr<FJsonValue>> SanitizedEdges;
    for (const FEdrathTemporalGraphEdge& Edge : ParsedEdges)
    {
        TSharedRef<FJsonObject> Clean = MakeShared<FJsonObject>();
        Clean->SetStringField(TEXT("subject"), Edge.Subject);
        Clean->SetStringField(TEXT("predicate"), Edge.Predicate);
        Clean->SetStringField(TEXT("object_value"), Edge.ObjectValue);
        Clean->SetStringField(TEXT("fact_summary"), Edge.FactSummary);
        Clean->SetStringField(TEXT("timeline_state"), Edge.TimelineState.IsEmpty() ? TEXT("PresentTimeline") : Edge.TimelineState);
        Clean->SetNumberField(TEXT("valid_from_chapter"), FMath::Max(1, Edge.ValidFromChapter));
        if (Edge.ValidToChapter > 0)
        {
            Clean->SetNumberField(TEXT("valid_to_chapter"), Edge.ValidToChapter);
        }
        else
        {
            Clean->SetField(TEXT("valid_to_chapter"), MakeShared<FJsonValueNull>());
        }
        Clean->SetNumberField(TEXT("confidence"), FMath::Clamp(Edge.Confidence, 0.0f, 1.0f));
        SanitizedEdges.Add(MakeShared<FJsonValueObject>(Clean));
    }
    OutObj->SetArrayField(TEXT("temporal_graph_edges"), SanitizedEdges);

    FString OutputJson;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
    FJsonSerializer::Serialize(OutObj, Writer);
    return OutputJson;
}

int32 UEdrathMemoryBridgeSubsystem::RestoreCampaignFromExportJson(const FString& ExportJson)
{
    TSharedPtr<FJsonObject> RootObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ExportJson);
    if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
    {
        return 0;
    }

    FString ParsedPlayerId;
    const TArray<TSharedPtr<FJsonValue>>* StatesArray = nullptr;
    if (!RootObj->TryGetStringField(TEXT("player_id"), ParsedPlayerId) ||
        !RootObj->TryGetArrayField(TEXT("character_states"), StatesArray) ||
        !StatesArray)
    {
        return 0;
    }

    TArray<FEdrathRestoredWorldFact> SharedFacts;
    ParseWorldFactsFromRoot(RootObj, SharedFacts);
    TArray<FEdrathRestoredPlayerDetail> SharedDetails;
    ParsePlayerDetailsFromRoot(RootObj, SharedDetails);
    TArray<FEdrathTemporalGraphEdge> ActiveEdges;
    ParseGraphEdgesFromRoot(RootObj, TEXT("temporal_graph_edges"), true, ActiveEdges);

    TMap<FName, TArray<FEdrathRestoredDialogueTurn>> TurnsByChar;
    const TArray<TSharedPtr<FJsonValue>>* TurnsArray = nullptr;
    if (RootObj->TryGetArrayField(TEXT("dialogue_turns"), TurnsArray) && TurnsArray)
    {
        for (const TSharedPtr<FJsonValue>& Val : *TurnsArray)
        {
            const TSharedPtr<FJsonObject> TurnObj = Val.IsValid() ? Val->AsObject() : nullptr;
            FString CharIdStr;
            if (TurnObj.IsValid() && TurnObj->TryGetStringField(TEXT("character_id"), CharIdStr))
            {
                FEdrathRestoredDialogueTurn Turn;
                ParseTurnObject(TurnObj, Turn);
                TurnsByChar.FindOrAdd(FName(*CharIdStr)).Add(Turn);
            }
        }
    }

    UEdrathNarrativeSubsystem* Narrative = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UEdrathNarrativeSubsystem>()
        : nullptr;

    int32 RestoredCount = 0;
    for (const TSharedPtr<FJsonValue>& Val : *StatesArray)
    {
        const TSharedPtr<FJsonObject> StateObj = Val.IsValid() ? Val->AsObject() : nullptr;
        FString CharIdStr;
        if (!StateObj.IsValid() || !StateObj->TryGetStringField(TEXT("character_id"), CharIdStr))
        {
            continue;
        }

        FEdrathRestoredMemoryContext Context;
        Context.PlayerId = ParsedPlayerId;
        Context.CharacterId = FName(*CharIdStr);
        double LoyaltyVal = 50.0;
        double SuspicionVal = 10.0;
        StateObj->TryGetNumberField(TEXT("loyalty"), LoyaltyVal);
        StateObj->TryGetNumberField(TEXT("suspicion"), SuspicionVal);
        StateObj->TryGetStringField(TEXT("emotional_stance"), Context.EmotionalStance);
        StateObj->TryGetStringField(TEXT("rolling_summary"), Context.RollingSummary);
        Context.Loyalty = static_cast<float>(LoyaltyVal);
        Context.Suspicion = static_cast<float>(SuspicionVal);
        if (const TArray<FEdrathRestoredDialogueTurn>* CharTurns = TurnsByChar.Find(Context.CharacterId))
        {
            Context.RecentTurns = *CharTurns;
        }
        Context.WorldFacts = SharedFacts;
        Context.PlayerDetails = SharedDetails;
        Context.ActiveGraphEdges = ActiveEdges;

        CachedCharacterContexts.Add(Context.CharacterId, Context);
        if (Narrative)
        {
            Narrative->ApplyRestoredCloudMemory(Context);
        }
        ++RestoredCount;
    }

    return RestoredCount;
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
                ParseTurnObject(TurnObj, Turn);
                OutContext.RecentTurns.Add(Turn);
            }
        }
    }

    ParseWorldFactsFromRoot(RootObj, OutContext.WorldFacts);
    ParsePlayerDetailsFromRoot(RootObj, OutContext.PlayerDetails);
    ParseGraphEdgesFromRoot(RootObj, TEXT("active_graph_edges"), false, OutContext.ActiveGraphEdges);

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

bool UEdrathMemoryBridgeSubsystem::ParsePlayerMemorySummaryJson(
    const FString& JsonPayload,
    FEdrathPlayerMemorySummary& OutSummary) const
{
    OutSummary = FEdrathPlayerMemorySummary();

    TSharedPtr<FJsonObject> RootObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonPayload);
    if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
    {
        return false;
    }

    if (!RootObj->TryGetStringField(TEXT("player_id"), OutSummary.PlayerId))
    {
        return false;
    }

    RootObj->TryGetNumberField(TEXT("character_states_count"), OutSummary.CharacterStatesCount);
    RootObj->TryGetNumberField(TEXT("dialogue_turns_count"), OutSummary.DialogueTurnsCount);
    RootObj->TryGetNumberField(TEXT("world_facts_count"), OutSummary.WorldFactsCount);
    RootObj->TryGetNumberField(TEXT("player_details_count"), OutSummary.PlayerDetailsCount);
    RootObj->TryGetNumberField(TEXT("active_graph_edges_count"), OutSummary.ActiveGraphEdgesCount);
    RootObj->TryGetNumberField(TEXT("historical_graph_edges_count"), OutSummary.HistoricalGraphEdgesCount);
    RootObj->TryGetNumberField(TEXT("telemetry_events_count"), OutSummary.TelemetryEventsCount);
    RootObj->TryGetNumberField(TEXT("wipe_epoch"), OutSummary.WipeEpoch);
    return true;
}

bool UEdrathMemoryBridgeSubsystem::ParseTimelineDiffJson(
    const FString& JsonPayload,
    TArray<FEdrathTimelineDiffEntry>& OutEntries) const
{
    OutEntries.Reset();

    TSharedPtr<FJsonObject> RootObj;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonPayload);
    if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
    {
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* ItemsArray = nullptr;
    if (!RootObj->TryGetArrayField(TEXT("items"), ItemsArray) || !ItemsArray)
    {
        return false;
    }

    for (const TSharedPtr<FJsonValue>& Val : *ItemsArray)
    {
        const TSharedPtr<FJsonObject> ItemObj = Val.IsValid() ? Val->AsObject() : nullptr;
        if (!ItemObj.IsValid())
        {
            continue;
        }

        FEdrathTimelineDiffEntry Entry;
        ItemObj->TryGetStringField(TEXT("subject"), Entry.Subject);
        ItemObj->TryGetStringField(TEXT("predicate"), Entry.Predicate);
        ItemObj->TryGetStringField(TEXT("timeline_state"), Entry.TimelineState);
        ItemObj->TryGetStringField(TEXT("change_type"), Entry.ChangeType);
        ItemObj->TryGetStringField(TEXT("before_object"), Entry.BeforeObject);
        ItemObj->TryGetStringField(TEXT("after_object"), Entry.AfterObject);
        ItemObj->TryGetStringField(TEXT("before_summary"), Entry.BeforeSummary);
        ItemObj->TryGetStringField(TEXT("after_summary"), Entry.AfterSummary);
        OutEntries.Add(Entry);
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
