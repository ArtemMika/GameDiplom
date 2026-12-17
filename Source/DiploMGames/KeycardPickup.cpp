#include "KeycardPickup.h"
#include "GameplayConfig.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MissionManager.h"
#include "ShooterCharacter.h"

AKeycardPickup::AKeycardPickup()
{
    PrimaryActorTick.bCanEverTick = false;

    Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
    RootComponent = Sphere;
    Sphere->InitSphereRadius(80.f);
    Sphere->SetCollisionProfileName(TEXT("Trigger"));
    Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
    Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    CardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CardMesh"));
    CardMesh->SetupAttachment(RootComponent);
    CardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // меш не мешает коллизии
}

void AKeycardPickup::BeginPlay()
{
    Super::BeginPlay();

    // Время жизни карты на уровне — из ini [Mission] KeycardTTL
    SetLifeSpan(GameConfig::Get().KeycardTTL);

    UE_LOG(LogTemp, Warning, TEXT("[Keycard] Born: %s, owner=%s, t=%.1fs"),
        *GetName(),
        GetOwner() ? *GetOwner()->GetName() : TEXT("none"),
        GetWorld()->GetTimeSeconds());

    Sphere->OnComponentBeginOverlap.AddDynamic(this, &AKeycardPickup::OnTriggerBegin);
}

void AKeycardPickup::OnTriggerBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    if (!OtherActor || !OtherActor->IsA(AShooterCharacter::StaticClass())) return;

    // Карта подбирается только в фазе «найдите ключ-карты» — раньше не тратим
    AMissionManager* Manager = AMissionManager::Get(this);
    if (!Manager || Manager->GetPhase() != EMissionPhase::Keycards) return;

    UE_LOG(LogTemp, Log, TEXT("[Keycard] Picked up"));

    Manager->NotifyKeycardCollected();

    Destroy();
}