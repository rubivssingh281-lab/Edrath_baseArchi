#include "World/DyingSoldierActor.h"
#include "World/Act1PreAlphaSliceDirector.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Narrative/EdrathNarrativeSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Core/EdrathGameplayTags.h"

ADyingSoldierActor::ADyingSoldierActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    SoldierMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SoldierMesh"));
    SoldierMesh->SetupAttachment(RootComponent);
    SoldierMesh->SetCollisionProfileName(TEXT("BlockAll"));

    InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
    InteractionSphere->SetupAttachment(RootComponent);
    InteractionSphere->InitSphereRadius(250.0f);
    InteractionSphere->SetCollisionProfileName(TEXT("Trigger"));

    EvidenceTag = EdrathGameplayTags::NarrativeDyingSoldier;
    bHasTriggeredDialogue = false;
}

void ADyingSoldierActor::BeginPlay()
{
    Super::BeginPlay();

    if (InteractionSphere)
    {
        InteractionSphere->OnComponentBeginOverlap.AddDynamic(this, &ADyingSoldierActor::HandleSphereOverlap);
    }

    if (!BoundDirector.IsValid() && GetWorld())
    {
        AActor* FoundDirector = UGameplayStatics::GetActorOfClass(GetWorld(), AAct1PreAlphaSliceDirector::StaticClass());
        if (FoundDirector)
        {
            BindToDirector(Cast<AAct1PreAlphaSliceDirector>(FoundDirector));
        }
    }
}

void ADyingSoldierActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (InteractionSphere)
    {
        InteractionSphere->OnComponentBeginOverlap.RemoveDynamic(this, &ADyingSoldierActor::HandleSphereOverlap);
    }
    Super::EndPlay(EndPlayReason);
}

void ADyingSoldierActor::HandleSphereOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (OtherActor && OtherActor != this && !bHasTriggeredDialogue)
    {
        APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
        if (OtherActor == PlayerPawn)
        {
            TriggerDialogue(OtherActor);
        }
    }
}

bool ADyingSoldierActor::TriggerDialogue(AActor* Interactor)
{
    if (bHasTriggeredDialogue)
    {
        return false;
    }

    bHasTriggeredDialogue = true;
    OnDyingSoldierInteracted.Broadcast(Interactor, SpokenDialogue);

    if (BoundDirector.IsValid())
    {
        BoundDirector->RegisterDyingSoldierDialogueTriggered();
    }

    if (UEdrathNarrativeSubsystem* NarrativeSys = GetNarrativeSubsystem())
    {
        const FText EvidenceDesc = FText::FromString(
            TEXT("A dying soldier on the ancient battlefield called Kael by an unfamiliar name and pleaded: 'Do not let my daughter be born.'"));
        NarrativeSys->AddOrMutateEvidence(EvidenceTag, EvidenceDesc, true);
    }

    return true;
}

void ADyingSoldierActor::BindToDirector(AAct1PreAlphaSliceDirector* InDirector)
{
    BoundDirector = InDirector;
}

UEdrathNarrativeSubsystem* ADyingSoldierActor::GetNarrativeSubsystem() const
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

bool ADyingSoldierActor::CanInteract_Implementation(AActor* Interactor) const
{
    return Interactor != nullptr && !bHasTriggeredDialogue;
}

FText ADyingSoldierActor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
    if (bHasTriggeredDialogue)
    {
        return NSLOCTEXT("Edrath", "DyingSoldierSilent", "He has drawn his final breath");
    }
    return NSLOCTEXT("Edrath", "DyingSoldierPrompt", "[E] Hear Final Plea");
}

FText ADyingSoldierActor::GetInteractionTargetName_Implementation() const
{
    return NSLOCTEXT("Edrath", "DyingSoldierName", "Mortally Wounded Soldier");
}

bool ADyingSoldierActor::ExecuteInteraction_Implementation(AActor* Interactor)
{
    if (!CanInteract_Implementation(Interactor))
    {
        return false;
    }
    return TriggerDialogue(Interactor);
}
