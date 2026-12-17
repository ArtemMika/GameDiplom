// Fill out your copyright notice in the Description page of Project Settings.

#include "EnemySpawner.h"
#include "GameplayConfig.h"
#include "EnemySpawnPoint.h"
#include "EnemyBase.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

AEnemySpawner::AEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	// ===== Интервал между волнами из DefaultGame.ini [EnemySpawner] =====
	// В ТЗ параметр называется SpawnInterval и означает паузу между волнами,
	// поэтому читаем его в TimeBetweenWaves (в классе это пауза между волнами).
	const FGameplayConfig& Cfg = GameConfig::Get();
	TimeBetweenWaves = Cfg.SpawnInterval;

	// Автостарт убран: спавн активируется MissionManager через StartSpawning()
}

void AEnemySpawner::StartSpawning()
{
	if (bSpawningActive) return;

	bSpawningActive = true;

	if (SpawnPoints.Num() == 0 && !bPointsCollected)
	{
		for (TActorIterator<AEnemySpawnPoint> It(GetWorld()); It; ++It)
		{
			SpawnPoints.Add(*It);
		}
		bPointsCollected = true;
	}

	if (SpawnPoints.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: точки спавна не найдены — поставь BP_EnemyMarker на карту"));
		bSpawningActive = false;
		return;
	}

	if (EnemyClasses.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: не задан ни один класс зомби в EnemyClasses"));
		bSpawningActive = false;
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("EnemySpawner %s: start, wave interval=%.1fs"), *GetName(), TimeBetweenWaves);

	StartNextWave();
}

void AEnemySpawner::StopSpawning()
{
	bSpawningActive = false;

	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
	PendingSpawns = 0;
}

void AEnemySpawner::SetFinaleMode(bool bNewFinale)
{
	if (bFinaleMode == bNewFinale) return;
	bFinaleMode = bNewFinale;

	if (bFinaleMode && bSpawningActive)
	{
		GetWorldTimerManager().ClearTimer(WaveTimerHandle);
		if (PendingSpawns <= 0)
		{
			StartNextWave();
		}
	}
}

TSubclassOf<AEnemyBase> AEnemySpawner::GetRandomEnemyClass() const
{
	if (EnemyClasses.Num() == 0) return nullptr;
	return EnemyClasses[FMath::RandRange(0, EnemyClasses.Num() - 1)];
}

void AEnemySpawner::StartNextWave()
{
	if (!bSpawningActive) return;

	if (MaxWaves > 0 && CurrentWave >= MaxWaves) return;

	++CurrentWave;
	const int32 WaveSize = ZombiesPerWave + (CurrentWave - 1) * WaveIncrement;
	PendingSpawns = WaveSize;

	OnWaveStarted.Broadcast(CurrentWave);

	GetWorldTimerManager().SetTimer(
		SpawnTimerHandle,
		this,
		&AEnemySpawner::TickSpawn,
		SpawnInterval,
		true);
}

void AEnemySpawner::TickSpawn()
{
	if (!bSpawningActive)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
		return;
	}

	if (PendingSpawns <= 0)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimerHandle);

		if (bFinaleMode)
		{
			StartNextWave();
			return;
		}

		GetWorldTimerManager().SetTimer(
			WaveTimerHandle,
			this,
			&AEnemySpawner::StartNextWave,
			TimeBetweenWaves,
			false);
		return;
	}

	if (CountAliveEnemies() >= MaxAliveCount)
	{
		return;
	}

	if (TSubclassOf<AEnemyBase> EnemyClass = EnemyClasses[FMath::RandRange(0, EnemyClasses.Num() - 1)])
	{
		if (AEnemySpawnPoint* Point = PickSpawnPoint())
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (APawn* Player = PC->GetPawn())
				{
					const float Dist = FVector::Dist(Point->GetActorLocation(), Player->GetActorLocation());
					if (Dist < PlayerClearRadius)
					{
						return;
					}
				}
			}

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride =
				ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			AEnemyBase* Enemy = GetWorld()->SpawnActor<AEnemyBase>(
				EnemyClass,
				Point->GetActorLocation(),
				Point->GetActorRotation(),
				Params);

			if (Enemy)
			{
				Enemy->PatrolPoints = PatrolRoute;
				--PendingSpawns;
			}
		}
	}
}

int32 AEnemySpawner::CountAliveEnemies() const
{
	int32 Count = 0;
	for (TActorIterator<AEnemyBase> It(GetWorld()); It; ++It)
	{
		++Count;
	}
	return Count;
}

AEnemySpawnPoint* AEnemySpawner::PickSpawnPoint() const
{
	if (SpawnPoints.Num() == 0) return nullptr;

	// В финале спавним только рядом с игроком, чтобы толпа не вылезала по всей карте
	if (bFinaleMode)
	{
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (const APawn* Player = PC->GetPawn())
			{
				TArray<AEnemySpawnPoint*> Near;
				for (AEnemySpawnPoint* Point : SpawnPoints)
				{
					if (Point &&
						FVector::Dist(Point->GetActorLocation(), Player->GetActorLocation()) <= FinalePointRadius)
					{
						Near.Add(Point);
					}
				}

				if (Near.Num() > 0)
				{
					return Near[FMath::RandRange(0, Near.Num() - 1)];
				}
				// Рядом маркеров нет — упадём на общий выбор ниже (лучше далёкий зомби, чем никакой)
			}
		}
	}

	const int32 Index = FMath::RandRange(0, SpawnPoints.Num() - 1);
	return SpawnPoints[Index];
}