#include "Core/EdrathTelemetrySubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
    FString SerializeJsonObject(const TSharedRef<FJsonObject>& JsonObj)
    {
        FString OutStr;
        const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutStr);
        FJsonSerializer::Serialize(JsonObj, Writer);
        return OutStr;
    }
}

void UEdrathTelemetrySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    CurrentSessionId = FGuid::NewGuid();
    PendingHttpRequests.Empty();
    RecordBreadcrumb(TEXT("Lifecycle"), TEXT("Telemetry subsystem initialized with new session."));
}

void UEdrathTelemetrySubsystem::Deinitialize()
{
    for (TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>& Req : PendingHttpRequests)
    {
        if (Req.IsValid())
        {
            Req->OnProcessRequestComplete().Unbind();
            Req->CancelRequest();
        }
    }
    PendingHttpRequests.Empty();
    RecordBreadcrumb(TEXT("Lifecycle"), TEXT("Telemetry subsystem shutting down."));
    ClearQueue();
    Super::Deinitialize();
}

FString UEdrathTelemetrySubsystem::EventTypeToWireName(ETelemetryEventType Type)
{
    switch (Type)
    {
        case ETelemetryEventType::NarrativeChoice:  return TEXT("NarrativeChoice");
        case ETelemetryEventType::MemoryMutation:   return TEXT("MemoryMutation");
        case ETelemetryEventType::ClockInstability: return TEXT("ClockInstability");
        case ETelemetryEventType::EndingReached:    return TEXT("EndingReached");
        case ETelemetryEventType::CrashBreadcrumb:
        default:                                    return TEXT("CrashBreadcrumb");
    }
}

void UEdrathTelemetrySubsystem::ConfigureTelemetryService(
    const FString& InBaseUrl,
    const FString& InPlayerId,
    const FString& InApiToken,
    const FString& InPlayerScopeToken)
{
    if (IsTelemetryUrlSafe(InBaseUrl))
    {
        TelemetryBaseUrl = InBaseUrl;
        while (TelemetryBaseUrl.EndsWith(TEXT("/")))
        {
            TelemetryBaseUrl.LeftChopInline(1);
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
    PlayerScopeToken = InPlayerScopeToken;
}

bool UEdrathTelemetrySubsystem::IsTelemetryUrlSafe(const FString& Url) const
{
    const bool bValidScheme = Url.StartsWith(TEXT("http://")) || Url.StartsWith(TEXT("https://"));
    if (!bValidScheme)
    {
        return false;
    }
    if (Url.Contains(TEXT("169.254.169.254")) || Url.Contains(TEXT("metadata.google.internal")))
    {
        return false;
    }
    return true;
}

void UEdrathTelemetrySubsystem::RecordBreadcrumb(const FString& Category, const FString& Message)
{
    FEdrathCrashBreadcrumb Breadcrumb;
    Breadcrumb.Category = Category;
    Breadcrumb.Message = Message;
    Breadcrumb.TimestampSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

    if (BreadcrumbRingBuffer.Num() >= MaxBreadcrumbCapacity)
    {
        BreadcrumbRingBuffer.RemoveAt(0);
    }
    BreadcrumbRingBuffer.Add(Breadcrumb);
}

void UEdrathTelemetrySubsystem::EnqueueEvent(ETelemetryEventType Type, const FString& Name, const FString& Payload)
{
    if (EventQueue.Num() >= MaxQueueCapacity)
    {
        // Drop oldest event to avoid memory growth under network disconnections
        EventQueue.RemoveAt(0);
    }

    FEdrathTelemetryEvent Event;
    Event.EventType = Type;
    Event.EventName = Name;
    Event.PayloadJson = Payload;
    Event.TimestampSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    Event.SessionId = CurrentSessionId;

    EventQueue.Add(Event);
}

void UEdrathTelemetrySubsystem::RecordNarrativeChoice(FGameplayTag QuestTag, const FString& ChoiceKey)
{
    TSharedRef<FJsonObject> PayloadObj = MakeShared<FJsonObject>();
    PayloadObj->SetStringField(TEXT("quest"), QuestTag.IsValid() ? QuestTag.ToString() : TEXT("None"));
    PayloadObj->SetStringField(TEXT("choice"), ChoiceKey);
    EnqueueEvent(ETelemetryEventType::NarrativeChoice, TEXT("NarrativeChoice"), SerializeJsonObject(PayloadObj));
    RecordBreadcrumb(TEXT("Narrative"), FString::Printf(TEXT("Choice %s on %s"), *ChoiceKey, *QuestTag.ToString()));
}

void UEdrathTelemetrySubsystem::RecordMemoryMutation(FGuid NpcId, FGameplayTag MemoryTag, int32 MutationVersion)
{
    TSharedRef<FJsonObject> PayloadObj = MakeShared<FJsonObject>();
    PayloadObj->SetStringField(TEXT("npc_id"), NpcId.ToString(EGuidFormats::DigitsWithHyphens));
    PayloadObj->SetStringField(TEXT("memory_tag"), MemoryTag.IsValid() ? MemoryTag.ToString() : TEXT("None"));
    PayloadObj->SetNumberField(TEXT("version"), MutationVersion);
    EnqueueEvent(ETelemetryEventType::MemoryMutation, TEXT("MemoryMutation"), SerializeJsonObject(PayloadObj));
    RecordBreadcrumb(TEXT("Memory"), FString::Printf(TEXT("Mutated memory %s (v%d)"), *MemoryTag.ToString(), MutationVersion));
}

void UEdrathTelemetrySubsystem::RecordClockInstabilityEvent(EEdrathRegion Region, float InstabilityAmount, const FVector& Epicenter)
{
    TSharedRef<FJsonObject> PayloadObj = MakeShared<FJsonObject>();
    PayloadObj->SetNumberField(TEXT("region"), static_cast<int32>(static_cast<uint8>(Region)));
    PayloadObj->SetNumberField(TEXT("amount"), InstabilityAmount);
    PayloadObj->SetNumberField(TEXT("x"), Epicenter.X);
    PayloadObj->SetNumberField(TEXT("y"), Epicenter.Y);
    PayloadObj->SetNumberField(TEXT("z"), Epicenter.Z);
    EnqueueEvent(ETelemetryEventType::ClockInstability, TEXT("ClockInstability"), SerializeJsonObject(PayloadObj));
}

void UEdrathTelemetrySubsystem::RecordEndingSelection(EEdrathEndingType ChosenEnding)
{
    TSharedRef<FJsonObject> PayloadObj = MakeShared<FJsonObject>();
    PayloadObj->SetNumberField(TEXT("ending"), static_cast<int32>(static_cast<uint8>(ChosenEnding)));
    EnqueueEvent(ETelemetryEventType::EndingReached, TEXT("EndingReached"), SerializeJsonObject(PayloadObj));
    RecordBreadcrumb(TEXT("Ending"), FString::Printf(TEXT("Ending %d selected"), static_cast<uint8>(ChosenEnding)));
}

FString UEdrathTelemetrySubsystem::FlushAndSerializeTelemetryBatch()
{
    const int32 Count = EventQueue.Num();
    int32 ActiveChapter = 1;
    if (UGameInstance* GI = GetGameInstance())
    {
        if (const UEdrathNarrativeSubsystem* Narrative = GI->GetSubsystem<UEdrathNarrativeSubsystem>())
        {
            ActiveChapter = FMath::Max(1, Narrative->ActiveNarrativeChapter);
        }
    }

    TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
    RootObj->SetStringField(TEXT("session_id"), CurrentSessionId.ToString(EGuidFormats::DigitsWithHyphens));
    RootObj->SetNumberField(TEXT("chapter"), ActiveChapter);

    TArray<TSharedPtr<FJsonValue>> EventsArr;
    EventsArr.Reserve(Count);
    for (const FEdrathTelemetryEvent& Ev : EventQueue)
    {
        TSharedRef<FJsonObject> EvObj = MakeShared<FJsonObject>();
        EvObj->SetStringField(TEXT("event_type"), EventTypeToWireName(Ev.EventType));
        EvObj->SetStringField(TEXT("event_name"), Ev.EventName);

        TSharedPtr<FJsonObject> ParsedPayload;
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Ev.PayloadJson);
        if (!FJsonSerializer::Deserialize(Reader, ParsedPayload) || !ParsedPayload.IsValid())
        {
            ParsedPayload = MakeShared<FJsonObject>();
        }
        EvObj->SetObjectField(TEXT("payload"), ParsedPayload);
        EvObj->SetNumberField(TEXT("timestamp_seconds"), FMath::Max(0.0f, Ev.TimestampSeconds));
        EventsArr.Add(MakeShared<FJsonValueObject>(EvObj));
    }
    RootObj->SetArrayField(TEXT("events"), EventsArr);

    ClearQueue();
    OnTelemetryBatchDispatched.Broadcast(Count);
    return SerializeJsonObject(RootObj);
}

bool UEdrathTelemetrySubsystem::DispatchTelemetryBatchAsync()
{
    const int32 QueuedCount = EventQueue.Num();
    if (QueuedCount == 0 || !IsTelemetryUrlSafe(TelemetryBaseUrl) || ActivePlayerId.IsEmpty())
    {
        return false;
    }

    const FString BodyJson = FlushAndSerializeTelemetryBatch();
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(FString::Printf(TEXT("%s/api/v1/telemetry/%s/batches"), *TelemetryBaseUrl, *ActivePlayerId));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetHeader(TEXT("X-API-Key"), ApiAuthToken);
    if (!PlayerScopeToken.IsEmpty())
    {
        Request->SetHeader(TEXT("X-Player-Token"), PlayerScopeToken);
    }
    Request->SetTimeout(10.0f);
    Request->SetContentAsString(BodyJson);

    TWeakObjectPtr<UEdrathTelemetrySubsystem> WeakSelf(this);
    PendingHttpRequests.Add(Request);
    Request->OnProcessRequestComplete().BindLambda(
        [WeakSelf, QueuedCount](FHttpRequestPtr ReqPtr, FHttpResponsePtr RespPtr, bool bConnectedSuccessfully)
        {
            if (!WeakSelf.IsValid())
            {
                return;
            }
            WeakSelf->PendingHttpRequests.Remove(ReqPtr);
            const int32 Code = RespPtr.IsValid() ? RespPtr->GetResponseCode() : 0;
            const bool bOk = bConnectedSuccessfully && (Code >= 200 && Code < 300);
            WeakSelf->OnTelemetryHttpCompleted.Broadcast(bOk, Code, QueuedCount);
        });

    return Request->ProcessRequest();
}

void UEdrathTelemetrySubsystem::ClearQueue()
{
    EventQueue.Empty();
}
