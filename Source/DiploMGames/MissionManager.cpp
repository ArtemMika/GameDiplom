// Fill out your copyright notice in the Description page of Project Settings.

#include "MissionManager.h"
#include "GameplayConfig.h"
#include "EnemySpawner.h"
#include "EnemySpawnPoint.h"
#include "EnemyBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

AMissionManager::AMissionManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AMissionManager::BeginPlay()
{
    Super::BeginPlay();

    // ===== Параметры из DefaultGame.ini [Mission] =====
    // По ТЗ в ini выносим тайминги: общий лимит сессии и удержание эвакуации.
    const FGameplayConfig& Cfg = GameConfig::Get();
    EvacHoldTime = Cfg.EvacuationHoldTime;
    TimeLimit = Cfg.ObjectiveTimeLimit;

    // Цели и очки — константы класса (в ТЗ их нет в ini)
    ShieldsRequired = 3;
    KeycardsRequired = 2;
    ScorePerShield = 100.f;
    ScorePerKeycard = 50.f;

    TimeLeft = TimeLimit;

    GetWorldTimerManager().SetTimer(MissionTimerHandle, this, &AMissionManager::TickMissionTimer, 1.f, true);

    OnMissionTimeUpdated.Broadcast(TimeLeft);

    UE_LOG(LogTemp, Log, TEXT("[Mission] TimeLimit=%.0fs"), TimeLimit);

    UE_LOG(LogTemp, Log, TEXT("[Mission] Shields=%d Keycards=%d Evac=%.1fs ScorePerKill=%.0f"),
        ShieldsRequired, KeycardsRequired, EvacHoldTime, ScorePerKill);

    UE_LOG(LogTemp, Log, TEXT("[Mission] Manager %s BeginPlay"), *GetName());

    UpdateMissionText();
}

AMissionManager* AMissionManager::Get(const UObject* WorldContext)
{
    if (const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull) : nullptr)
    {
        for (TActorIterator<AMissionManager> It(World); It; ++It)
        {
            return *It;
        }
    }
    return nullptr;
}

// ---------- Переходы фаз ----------

void AMissionManager::NotifyLiftDiscovered()
{
    if (Phase != EMissionPhase::PowerOff) return;

    Phase = EMissionPhase::PowerOn;
    SetSpawnersActive(true); // логово оживает

    UpdateMissionText();
    UE_LOG(LogTemp, Warning, TEXT("[Mission] Lift discovered -> PowerOn, spawners ON"));
}

void AMissionManager::NotifyShieldActivated()
{
    if (Phase != EMissionPhase::PowerOn || ShieldsActivated >= ShieldsRequired) return;

    ++ShieldsActivated;
    AddScore(FMath::RoundToInt(ScorePerShield));
    OnShieldActivated.Broadcast(ShieldsActivated, ShieldsRequired);

    UE_LOG(LogTemp, Warning, TEXT("[Mission] Shield %d/%d"), ShieldsActivated, ShieldsRequired);

    if (ShieldsActivated >= ShieldsRequired)
    {
        Phase = EMissionPhase::Keycards;
    }

    UpdateMissionText();
}

void AMissionManager::NotifyKeycardCollected()
{
    if (Phase != EMissionPhase::Keycards || KeycardsCollected >= KeycardsRequired) return;

    ++KeycardsCollected;
    AddScore(FMath::RoundToInt(ScorePerKeycard));
    OnKeycardCollected.Broadcast(KeycardsCollected, KeycardsRequired);

    UE_LOG(LogTemp, Warning, TEXT("[Mission] Keycard %d/%d"), KeycardsCollected, KeycardsRequired);

    if (KeycardsCollected >= KeycardsRequired)
    {
        StartFinale();
    }
    else
    {
        UpdateMissionText();
    }
}

void AMissionManager::StartFinale()
{
    if (Phase != EMissionPhase::Keycards) return;

    Phase = EMissionPhase::Finale;

    UE_LOG(LogTemp, Warning, TEXT("[Mission] FINALE started! Spawning initial wave..."));

    // 1. Сразу спавним первую большую волну
    SpawnFinaleWave();

    // 2. Все живые зомби — на игрока
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        if (APawn* Player = PC->GetPawn())
        {
            for (TActorIterator<AEnemyBase> It(GetWorld()); It; ++It)
            {
                It->ForceAggro(Player);
            }
        }
    }

    // 3. Спавнеры в усиленный режим: поток без пауз между волнами
    for (AEnemySpawner* Spawner : ZombieSpawners)
    {
        if (Spawner)
        {
            Spawner->SetFinaleMode(true);
        }
    }

    UpdateMissionText();
}

void AMissionManager::SpawnFinaleWave()
{
    UWorld* World = GetWorld();
    if (!World) return;

    // 1. Собираем все точки спавна с уровня (SP_Stair1 и остальные AEnemySpawnPoint)
    TArray<AEnemySpawnPoint*> FinaleSpawnPoints;
    for (TActorIterator<AEnemySpawnPoint> It(World); It; ++It)
    {
        if (*It)
        {
            FinaleSpawnPoints.Add(*It);
        }
    }

    // Игрок нужен для агро и для fallback-спавна
    APawn* Player = nullptr;
    if (APlayerController* PC = World->GetFirstPlayerController())
    {
        Player = PC->GetPawn();
    }

    // 2. Точек нет — откат на спавн вокруг игрока
    if (FinaleSpawnPoints.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale: no spawn points on level, fallback to around-player spawn"));

        if (!Player)
        {
            UE_LOG(LogTemp, Error, TEXT("[Mission] Finale wave: no player and no spawn points, abort"));
            return;
        }

        SpawnFinaleWaveAroundPlayer(Player);
        return;
    }

    // 3. Класс усиленного врага, иначе — обычный из спавнера
    TSubclassOf<AEnemyBase> EnemyClass;
    if (EnhancedEnemyClass)
    {
        EnemyClass = EnhancedEnemyClass;
        UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale wave: using EnhancedEnemyClass (%s)"), *EnemyClass->GetName());
    }
    else
    {
        for (AEnemySpawner* Spawner : ZombieSpawners)
        {
            if (Spawner)
            {
                EnemyClass = Spawner->GetRandomEnemyClass();
                if (EnemyClass) break;
            }
        }

        if (EnemyClass)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale wave: EnhancedEnemyClass not set, fallback to %s"), *EnemyClass->GetName());
        }
    }

    if (!EnemyClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[Mission] No EnemyClass found in spawners!"));
        return;
    }

    // 4. Спавним по точкам по кругу: точка 1, точка 2, ..., снова точка 1
    int32 SpawnedCount = 0;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    for (int32 i = 0; i < FinaleWaveSize; ++i)
    {
        AEnemySpawnPoint* Point = FinaleSpawnPoints[i % FinaleSpawnPoints.Num()];
        if (!Point)
        {
            continue;
        }

        // Случайный сдвиг 50-150, чтобы 15 зомби не родились стопкой в одной точке
        const float Angle = FMath::FRandRange(0.f, 2.f * PI);
        const float Dist = FMath::FRandRange(50.f, 150.f);
        const FVector SpawnLocation = Point->GetActorLocation() +
            FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.f);

        AEnemyBase* Enemy = World->SpawnActor<AEnemyBase>(
            EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);

        if (Enemy)
        {
            if (Player)
            {
                Enemy->ForceAggro(Player);
            }
            ++SpawnedCount;
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale wave complete: %d/%d zombies spawned from %d points"),
        SpawnedCount, FinaleWaveSize, FinaleSpawnPoints.Num());
}

void AMissionManager::SpawnFinaleWaveAroundPlayer(APawn* Player)
{
    UWorld* World = GetWorld();
    if (!World || !Player) return;

    const FVector SpawnCenter = Player->GetActorLocation();

    // Финальная волна: усиленный враг, если назначен; иначе — обычный из спавнера
    TSubclassOf<AEnemyBase> EnemyClass;
    if (EnhancedEnemyClass)
    {
        EnemyClass = EnhancedEnemyClass;
        UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale wave: using EnhancedEnemyClass (%s)"), *EnemyClass->GetName());
    }
    else
    {
        for (AEnemySpawner* Spawner : ZombieSpawners)
        {
            if (Spawner)
            {
                EnemyClass = Spawner->GetRandomEnemyClass();
                if (EnemyClass) break;
            }
        }

        if (EnemyClass)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale wave: EnhancedEnemyClass not set, fallback to %s"), *EnemyClass->GetName());
        }
    }

    if (!EnemyClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[Mission] No EnemyClass found in spawners!"));
        return;
    }

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    QueryParams.AddIgnoredActor(Player);

    int32 SpawnedCount = 0;

    for (int32 i = 0; i < FinaleWaveSize; ++i)
    {
        // Случайная точка в горизонтальной плоскости вокруг центра
        const float Angle = FMath::FRandRange(0.f, 2.f * PI);
        const float Radius = FMath::FRandRange(FinaleMinSpawnDist, FinaleSpawnRadius);
        const FVector Offset(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);

        FVector SpawnLocation = SpawnCenter + Offset;

        // Опускаем точку на пол, чтобы зомби не висел в воздухе и не был в стене
        FHitResult Hit;
        const FVector TraceStart = SpawnLocation + FVector(0.f, 0.f, 500.f);
        const FVector TraceEnd = SpawnLocation - FVector(0.f, 0.f, 1000.f);

        if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams))
        {
            SpawnLocation = Hit.Location + FVector(0.f, 0.f, 50.f);
        }
        else
        {
            continue; // не нашли пол — пропускаем точку
        }

        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride =
            ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

        AEnemyBase* Enemy = World->SpawnActor<AEnemyBase>(
            EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);

        if (Enemy)
        {
            Enemy->ForceAggro(Player);
            ++SpawnedCount;
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("[Mission] Finale wave complete: %d/%d zombies spawned (around player)"),
        SpawnedCount, FinaleWaveSize);
}

void AMissionManager::SetSpawnersActive(bool bActive)
{
    for (AEnemySpawner* Spawner : ZombieSpawners)
    {
        if (Spawner)
        {
            if (bActive) Spawner->StartSpawning();
            else         Spawner->StopSpawning();
        }
    }
}

// ---------- Текст задания ----------

void AMissionManager::UpdateMissionText()
{
    FString MissionText;
    FString ProgressText;

    switch (Phase)
    {
    case EMissionPhase::PowerOff:
        MissionText = TEXT("Найдите лифт");
        break;
    case EMissionPhase::PowerOn:
        MissionText = TEXT("Нет питания — запустите щиты");
        ProgressText = FString::FromInt(ShieldsActivated) + TEXT("/") + FString::FromInt(ShieldsRequired);
        break;
    case EMissionPhase::Keycards:
        MissionText = TEXT("Найдите ключ-карты от лифта");
        ProgressText = FString::FromInt(KeycardsCollected) + TEXT("/") + FString::FromInt(KeycardsRequired);
        break;
    case EMissionPhase::Finale:
        MissionText = TEXT("Ключи готовы! Бегите к лифту!");
        break;
    case EMissionPhase::Evacuation:
        MissionText = TEXT("Держитесь в зоне эвакуации!");
        ProgressText = TEXT("");
        break;
    case EMissionPhase::Done:
        MissionText = TEXT("Миссия выполнена!");
        ProgressText = TEXT("");
        break;
    case EMissionPhase::Failed:
        MissionText = TEXT("Миссия провалена!");
        ProgressText = TEXT("");
        break;
    default:
        break;
    }

    OnMissionUpdated.Broadcast(MissionText, ProgressText);
}

// ---------- Очки и финал миссии ----------

void AMissionManager::AddScore(int32 Points)
{
    Score += Points;
    OnScoreChanged.Broadcast(Score);
}

void AMissionManager::CompleteMission()
{
    if (Phase == EMissionPhase::Done) return;
    Phase = EMissionPhase::Done;

    // Останавливаем спавнер — миссия окончена
    SetSpawnersActive(false);

    UpdateMissionText();

    UE_LOG(LogTemp, Log, TEXT("[Mission] COMPLETE. Score=%d"), Score);
    OnMissionComplete.Broadcast();
}

void AMissionManager::FailMission()
{
    if (Phase == EMissionPhase::Done || Phase == EMissionPhase::Failed) return;
    Phase = EMissionPhase::Failed;

    // Останавливаем спавнер и отсчёт удержания
    SetSpawnersActive(false);
    GetWorldTimerManager().ClearTimer(EvacTimerHandle);

    UpdateMissionText();

    OnMissionFailed.Broadcast();
}

void AMissionManager::NotifyKillConfirmed(int32 Points)
{
    AddScore(Points);
    UE_LOG(LogTemp, Log, TEXT("[Mission] Kill confirmed, +%d, Score=%d"), Points, Score);
}

// ---------- Зона эвакуации ----------

void AMissionManager::NotifyEvacEnter(AActor* Who)
{
    // Первое посещение зоны лифта = «лифт найден»
    if (Phase == EMissionPhase::PowerOff)
    {
        NotifyLiftDiscovered();
        return; // удержание начнётся позже, в финале
    }

    if (Phase == EMissionPhase::Finale)
    {
        Phase = EMissionPhase::Evacuation;
        UpdateMissionText();
    }

    if (Phase != EMissionPhase::Evacuation)
    {
        UE_LOG(LogTemp, Log, TEXT("[Mission] Evac enter ignored: phase %d"), static_cast<int32>(Phase));
        return;
    }

    if (bPlayerInEvacZone) return;

    bPlayerInEvacZone = true;
    EvacHoldProgress = 0.f;
    UE_LOG(LogTemp, Warning, TEXT("[Mission] Evac: hold started (%.0fs required)"), EvacHoldTime);

    // Бар мгновенно встаёт на ноль
    OnEvacProgress.Broadcast(0.f, EvacHoldTime);

    GetWorldTimerManager().SetTimer(EvacTimerHandle, this, &AMissionManager::TickEvacHold, 1.f, true);
}

void AMissionManager::NotifyEvacExit(AActor* Who)
{
    if (!bPlayerInEvacZone) return;

    bPlayerInEvacZone = false;
    GetWorldTimerManager().ClearTimer(EvacTimerHandle);
    EvacHoldProgress = 0.f;
    OnEvacProgress.Broadcast(0.f, EvacHoldTime);
    UE_LOG(LogTemp, Warning, TEXT("[Mission] Evac: hold RESET, need full %.0fs again"), EvacHoldTime);
}

void AMissionManager::TickEvacHold()
{
    EvacHoldProgress += 1.f;
    OnEvacProgress.Broadcast(EvacHoldProgress, EvacHoldTime);
    UE_LOG(LogTemp, Log, TEXT("[Mission] Evac hold: %.0f / %.0fs"), EvacHoldProgress, EvacHoldTime);

    if (EvacHoldProgress >= EvacHoldTime)
    {
        GetWorldTimerManager().ClearTimer(EvacTimerHandle);
        CompleteMission();
    }
}

// ---------- Таймер миссии ----------

void AMissionManager::TickMissionTimer()
{
    // После завершения/провала миссии отсчёт не идёт
    if (Phase == EMissionPhase::Done || Phase == EMissionPhase::Failed)
    {
        GetWorldTimerManager().ClearTimer(MissionTimerHandle);
        return;
    }

    TimeLeft = FMath::Max(TimeLeft - 1.f, 0.f);
    OnMissionTimeUpdated.Broadcast(TimeLeft);

    if (TimeLeft <= 0.f)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Mission] Time is up!"));
        FailMission();
    }
}