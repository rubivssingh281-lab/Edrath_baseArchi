#include "UI/MemoryDialogueWidget.h"
#include "Components/TextBlock.h"
#include "Components/PanelWidget.h"
#include "Engine/GameInstance.h"

void UMemoryDialogueWidget::DisplayDialogue(
    const FText& InSpeakerName,
    const FText& InDialogueText,
    const TArray<FText>& InChoices)
{
    CurrentSpeaker = InSpeakerName;
    CurrentDialogueText = InDialogueText;
    CurrentChoices = InChoices;
    bIsActive = true;

    if (SpeakerNameLabel)
    {
        SpeakerNameLabel->SetText(InSpeakerName);
    }

    if (DialogueBodyLabel)
    {
        DialogueBodyLabel->SetText(InDialogueText);
    }

    if (ChoicesContainer)
    {
        ChoicesContainer->ClearChildren();
        for (int32 i = 0; i < InChoices.Num(); ++i)
        {
            OnPopulateChoiceButton(i, InChoices[i]);
        }
    }

    SetVisibility(ESlateVisibility::Visible);
}

void UMemoryDialogueWidget::SetDialogueSessionContext(
    FName InCharacterId,
    int32 InChapter,
    const FString& InTimelineState,
    bool bInSyncChoicesToMemoryApi)
{
    BoundCharacterId = InCharacterId;
    BoundChapter = FMath::Max(1, InChapter);
    BoundTimelineState = InTimelineState.IsEmpty() ? TEXT("PresentTimeline") : InTimelineState;
    bSyncChoicesToMemoryApi = bInSyncChoicesToMemoryApi;
}

void UMemoryDialogueWidget::PopulateFromRestoredMemory(
    const FEdrathRestoredMemoryContext& RestoredContext,
    const FText& OpeningPrompt,
    const TArray<FText>& InChoices)
{
    BoundCharacterId = RestoredContext.CharacterId;

    TArray<FString> Segments;
    if (!RestoredContext.RollingSummary.IsEmpty())
    {
        Segments.Add(FString::Printf(TEXT("[Memory] %s"), *RestoredContext.RollingSummary));
    }
    if (RestoredContext.ActiveGraphEdges.Num() > 0)
    {
        const FEdrathTemporalGraphEdge& LeadEdge = RestoredContext.ActiveGraphEdges[0];
        Segments.Add(FString::Printf(TEXT("[Canon Ch.%d] %s"), LeadEdge.ValidFromChapter, *LeadEdge.FactSummary));
    }
    if (!OpeningPrompt.IsEmpty())
    {
        Segments.Add(OpeningPrompt.ToString());
    }

    const FText ResolvedSpeaker = RestoredContext.CharacterId.IsNone()
        ? CurrentSpeaker
        : FText::FromName(RestoredContext.CharacterId);
    const FText EnrichedBody = FText::FromString(FString::Join(Segments, TEXT("\n\n")));
    DisplayDialogue(ResolvedSpeaker, EnrichedBody, InChoices);
}

bool UMemoryDialogueWidget::ChooseOption(int32 ChoiceIndex)
{
    if (!bIsActive || !CurrentChoices.IsValidIndex(ChoiceIndex))
    {
        return false;
    }

    ++SelectedChoiceCount;
    LastSelectedChoiceText = CurrentChoices[ChoiceIndex];

    if (bSyncChoicesToMemoryApi && !BoundCharacterId.IsNone())
    {
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
            {
                MemoryBridge->RecordCharacterConversationTurnAsync(
                    BoundCharacterId,
                    TEXT("Kael"),
                    CurrentChoices[ChoiceIndex].ToString(),
                    0.0f,
                    0.0f,
                    TEXT(""),
                    BoundChapter,
                    BoundTimelineState);
            }
        }
    }

    OnChoiceSelected.Broadcast(ChoiceIndex);
    return true;
}

void UMemoryDialogueWidget::Dismiss()
{
    bIsActive = false;
    CurrentSpeaker = FText::GetEmpty();
    CurrentDialogueText = FText::GetEmpty();
    CurrentChoices.Empty();
    BoundCharacterId = NAME_None;
    bSyncChoicesToMemoryApi = false;
    SelectedChoiceCount = 0;
    LastSelectedChoiceText = FText::GetEmpty();

    SetVisibility(ESlateVisibility::Collapsed);
    OnDialogueClosed.Broadcast();
}
