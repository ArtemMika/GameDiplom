#include "KeycardSpawner.h"
#include "GameplayConfig.h"
#include "KeycardPickup.h"
#include "MissionManager.h"
#include "Components/SceneComponent.h"

AKeycardSpawner::AKeycardSpawner()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AKeycardSpawner::BeginPlay()
{
    Super::BeginPlay();

    // Период проверки — из ini [Mission] KeycardSpawnInterval
    const float Interval = GameConfig::Get().KeycardSpawnInterval;
    GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &AKeycardSpawner::TickSpawn, Interval, true, 5.f);
}

void AKeycardSpawner::TickSpawn()
{
    if (!KeycardClass) return;

    AMissionManager* Manager = AMissionManager::Get(this);
    if (!Manager) return;

    // Спавним в фазах «включите питание» и «найдите ключ-карты»
    const EMissionPhase Phase = Manager->GetPhase();
    if (Phase != EMissionPhase::PowerOn && Phase != EMissionPhase::Keycards) return;

    // Своя карта ещё лежит на уровне — новую не создаём
    if (IsValid(ActiveCard.Get())) return;

    // Не спавним карту, если игрок стоит прямо на точке спавна
    const APawn* Player = GetWorld()->GetFirstPlayerController()
        ? GetWorld()->GetFirstPlayerController()->GetPawn()
        : nullptr;
    if (Player && FVector::Dist(GetActorLocation(), Player->GetActorLocation()) < 300.f)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Keycard] Spawner %s, player too close, skip"), *GetName());
        return;
    }

    AKeycardPickup* Card = GetWorld()->SpawnActor<AKeycardPickup>(
        KeycardClass, GetActorLocation(), GetActorRotation());

    if (Card)
    {
        ActiveCard = Card;
        // Реагируем на исчезновение карты сразу, а не ждём ближайший тик
        Card->OnDestroyed.AddUniqueDynamic(this, &AKeycardSpawner::OnCardDestroyed);
        UE_LOG(LogTemp, Log, TEXT("[Keycard] Spawned by %s"), *GetName());
    }
}

void AKeycardSpawner::OnCardDestroyed(AActor* DestroyedActor)
{
    if (ActiveCard.Get() != DestroyedActor) return;
    ActiveCard = nullptr;

    // Задержка респауна — из ini [Mission] KeycardRespawnDelay
    const float RespawnDelay = GameConfig::Get().KeycardRespawnDelay;
    GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &AKeycardSpawner::TickSpawn, RespawnDelay, false);

    UE_LOG(LogTemp, Log, TEXT("[Keycard] Card destroyed, respawn in %.1f s"), RespawnDelay);
}