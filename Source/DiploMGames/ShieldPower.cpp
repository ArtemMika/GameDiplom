#include "ShieldPower.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MissionManager.h"
#include "ShooterCharacter.h"

AShieldPower::AShieldPower()
{
    PrimaryActorTick.bCanEverTick = false;

    ShieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShieldMesh"));
    RootComponent = ShieldMesh;

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    TriggerBox->SetupAttachment(RootComponent);
    TriggerBox->InitBoxExtent(FVector(120.f, 120.f, 150.f)); // зона активации ~2.4х2.4х3 м
    TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
    // Только пawnы пересекают зону — стены и зомби не сработают
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AShieldPower::BeginPlay()
{
    Super::BeginPlay();
    TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AShieldPower::OnTriggerBegin);
}

void AShieldPower::OnTriggerBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    if (bActivated || !OtherActor) return;

    // Активировать может только игрок
    if (!OtherActor->IsA(AShooterCharacter::StaticClass())) return;

    // Щит засчитывается только в фазе «запустите щиты» — раньше не тратим
    AMissionManager* Manager = AMissionManager::Get(this);
    if (!Manager || Manager->GetPhase() != EMissionPhase::PowerOn) return;

    bActivated = true;

    // Визуальный фидбек: перекрашиваем щит
    if (ActivatedMaterial && ShieldMesh)
    {
        ShieldMesh->SetMaterial(0, ActivatedMaterial);
    }

    Manager->NotifyShieldActivated();
    UE_LOG(LogTemp, Log, TEXT("[Shield] Activated"));
}