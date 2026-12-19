#include "Character/AshenNPCCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Narrative/EdrathMemoryBridgeSubsystem.h"
#include "Narrative/EdrathNarrativeSubsystem.h"

AAshenNPCCharacter::AAshenNPCCharacter()
{
    PrimaryActorTick.bCanEverTick = false;

    InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
    if (InteractionSphere)
    {
        InteractionSphere->SetupAttachment(RootComponent);
        InteractionSphere->InitSphereRadius(180.0f);
        InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));
    }

    ActiveMemoryDescription = InitialMemoryDescription;
}

void AAshenNPCCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Dwellers in the Ashen Expanse cast zero shadows
    if (USkeletalMeshComponent* CharacterMesh = GetMesh())
    {
        CharacterMesh->SetCastShadow(false);
        CharacterMesh->bCastDynamicShadow = false;
    }

    if (!LivingNpcId.IsValid())
    {
        LivingNpcId = FGuid::NewGuid();
    }

    ActiveMemoryDescription = InitialMemoryDescription;

    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        NarrativeSys->RegisterLivingNpcMemory(LivingNpcId, InitialMemoryDescription);
        NarrativeSys->OnLivingNpcMemoryMutated.AddUniqueDynamic(this, &AAshenNPCCharacter::HandleLivingNpcMemoryMutated);
    }
}

void AAshenNPCCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        NarrativeSys->OnLivingNpcMemoryMutated.RemoveDynamic(this, &AAshenNPCCharacter::HandleLivingNpcMemoryMutated);
    }

    Super::EndPlay(EndPlayReason);
}

void AAshenNPCCharacter::HandleLivingNpcMemoryMutated(FGuid MutatedNpcId, FText NewMemoryDescription)
{
    if (MutatedNpcId == LivingNpcId)
    {
        ActiveMemoryDescription = MoveTemp(NewMemoryDescription);
        ++MemoryRewriteCount;
        OnAshenMemoryRewritten.Broadcast(this, ActiveMemoryDescription, MemoryRewriteCount);
    }
}

void AAshenNPCCharacter::RewriteLivingMemory(const FText& NewMemoryDescription, bool bSyncToCloud)
{
    if (!LivingNpcId.IsValid())
    {
        LivingNpcId = FGuid::NewGuid();
    }

    const int32 PrevCount = MemoryRewriteCount;
    ActiveMemoryDescription = NewMemoryDescription;
    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        NarrativeSys->MutateLivingNpcMemory(LivingNpcId, NewMemoryDescription);

        if (bSyncToCloud || NarrativeSys->bAutoSyncNarrativeToMemoryApi)
        {
            if (const UWorld* World = GetWorld())
            {
                if (UGameInstance* GI = World->GetGameInstance())
                {
                    if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
                    {
                        MemoryBridge->SyncTemporalGraphFactAsync(
                            CharacterIdentifier.ToString(),
                            TEXT("ASHEN_IDENTITY"),
                            NewMemoryDescription.ToString().Left(120),
                            NewMemoryDescription.ToString(),
                            NarrativeSys->ActiveNarrativeChapter,
                            TEXT("PresentTimeline"),
                            1.0f);
                    }
                }
            }
        }
    }

    if (MemoryRewriteCount == PrevCount)
    {
        ++MemoryRewriteCount;
        OnAshenMemoryRewritten.Broadcast(this, ActiveMemoryDescription, MemoryRewriteCount);
    }
}

void AAshenNPCCharacter::RestoreOriginalLivingMemory()
{
    ActiveMemoryDescription = InitialMemoryDescription;
    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        NarrativeSys->MutateLivingNpcMemory(LivingNpcId, InitialMemoryDescription);
    }
}

FText AAshenNPCCharacter::GetCurrentLivingMemory() const
{
    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        const FText Stored = NarrativeSys->GetLivingNpcMemory(LivingNpcId);
        if (!Stored.IsEmpty())
        {
            return Stored;
        }
    }
    return ActiveMemoryDescription.IsEmpty() ? InitialMemoryDescription : ActiveMemoryDescription;
}

bool AAshenNPCCharacter::CanInteract_Implementation(AActor* Interactor) const
{
    return IsValid(Interactor);
}

FText AAshenNPCCharacter::GetInteractionPrompt_Implementation(AActor*) const
{
    return FText::Format(
        NSLOCTEXT("EdrathInteraction", "SpeakAshenPrompt", "[E] Question Shadowless Witness ({0})"),
        FText::FromName(CharacterIdentifier));
}

FText AAshenNPCCharacter::GetInteractionTargetName_Implementation() const
{
    return FText::FromName(CharacterIdentifier);
}

bool AAshenNPCCharacter::ExecuteInteraction_Implementation(AActor* Interactor)
{
    const FText MemoryLine = GetCurrentLivingMemory();
    ActiveMemoryDescription = MemoryLine;
    OnAshenNpcSpoken.Broadcast(this, Interactor, MemoryLine);

    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        if (NarrativeSys->bAutoSyncNarrativeToMemoryApi)
        {
            if (const UWorld* World = GetWorld())
            {
                if (UGameInstance* GI = World->GetGameInstance())
                {
                    if (UEdrathMemoryBridgeSubsystem* MemoryBridge = GI->GetSubsystem<UEdrathMemoryBridgeSubsystem>())
                    {
                        MemoryBridge->RecordCharacterConversationTurnAsync(
                            CharacterIdentifier,
                            CharacterIdentifier.ToString(),
                            MemoryLine.ToString(),
                            0.0f,
                            0.0f,
                            TEXT(""),
                            NarrativeSys->ActiveNarrativeChapter,
                            TEXT("PresentTimeline"));
                    }
                }
            }
        }
    }

    return true;
}

UEdrathNarrativeSubsystem* AAshenNPCCharacter::GetNarrativeSubsystem() const
{
    if (const UWorld* World = GetWorld())
    {
        if (UGameInstance* GI = World->GetGameInstance())
        {
            return GI->GetSubsystem<UEdrathNarrativeSubsystem>();
        }
    }
    return nullptr;
}
