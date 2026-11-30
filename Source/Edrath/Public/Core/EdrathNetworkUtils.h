#pragma once

#include "CoreMinimal.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"

/**
 * FEdrathNetworkUtils
 * Shared SSRF defense, base-URL normalization, and authenticated GZip-enabled JSON
 * HTTP request construction shared across UEdrathMemoryBridgeSubsystem & UEdrathTelemetrySubsystem.
 */
struct FEdrathNetworkUtils
{
    static bool IsServiceUrlSafe(const FString& Url)
    {
        if (Url.IsEmpty() || Url.Contains(TEXT(" ")) || Url.Contains(TEXT("\r")) || Url.Contains(TEXT("\n")))
        {
            return false;
        }

        const bool bValidScheme = Url.StartsWith(TEXT("http://")) || Url.StartsWith(TEXT("https://"));
        if (!bValidScheme)
        {
            return false;
        }

        // Reject embedded userinfo credentials and known SSRF cloud metadata / wildcard targets
        const int32 SchemeEndIdx = Url.Find(TEXT("://")) + 3;
        const FString AuthorityAndPath = Url.Mid(SchemeEndIdx);
        const int32 SlashIdx = AuthorityAndPath.Find(TEXT("/"));
        const FString Authority = (SlashIdx != INDEX_NONE) ? AuthorityAndPath.Left(SlashIdx) : AuthorityAndPath;
        if (Authority.Contains(TEXT("@")))
        {
            return false;
        }

        if (Authority.Contains(TEXT("169.254.")) ||
            Authority.Contains(TEXT("metadata.google.internal"), ESearchCase::IgnoreCase) ||
            Authority.StartsWith(TEXT("0.0.0.0")) ||
            Authority.StartsWith(TEXT("[::]")))
        {
            return false;
        }

        return true;
    }

    static FString NormalizeServiceBaseUrl(FString InUrl)
    {
        InUrl.TrimStartAndEndInline();
        while (InUrl.EndsWith(TEXT("/")))
        {
            InUrl.LeftChopInline(1);
        }
        return InUrl;
    }

    static TSharedRef<IHttpRequest, ESPMode::ThreadSafe> CreateAuthenticatedJsonRequest(
        const FString& Verb,
        const FString& BaseUrl,
        const FString& RoutePath,
        const FString& ApiAuthToken,
        const FString& PlayerScopeToken,
        float TimeoutSeconds = 10.0f)
    {
        TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
        Request->SetURL(FString::Printf(TEXT("%s%s"), *BaseUrl, *RoutePath));
        Request->SetVerb(Verb);
        Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
        Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
        Request->SetHeader(TEXT("Accept-Encoding"), TEXT("gzip"));
        Request->SetHeader(TEXT("X-API-Key"), ApiAuthToken);
        if (!PlayerScopeToken.IsEmpty())
        {
            Request->SetHeader(TEXT("X-Player-Token"), PlayerScopeToken);
        }
        Request->SetTimeout(TimeoutSeconds);
        return Request;
    }
};
