// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySpawner.generated.h"

class AEnemySpawnPoint;
class AEnemyBase;

UCLASS()
class DIPLOMGAMES_API AEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	AEnemySpawner();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void StopSpawning();

	UFUNCTION(BlueprintPure, Category = "Spawner")
	bool IsSpawningActive() const { return bSpawningActive; }

	UFUNCTION(BlueprintPure, Category = "Spawner")
	int32 GetCurrentWave() const { return CurrentWave; }

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWaveStarted, int32, WaveNumber);
	UPROPERTY(BlueprintAssignable, Category = "Spawner")
	FOnWaveStarted OnWaveStarted;

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void SetFinaleMode(bool bNewFinale);

	/** Случайный класс врага из настроенных — для спавна вне спавнера */
	UFUNCTION(BlueprintPure, Category = "Spawner")
	TSubclassOf<AEnemyBase> GetRandomEnemyClass() const;

protected:
	UPROPERTY(EditAnywhere, Category = "Spawner")
	TArray<TSubclassOf<AEnemyBase>> EnemyClasses;

	UPROPERTY(EditAnywhere, Category = "Spawner")
	TArray<AEnemySpawnPoint*> SpawnPoints;

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	int32 ZombiesPerWave = 5;

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	int32 WaveIncrement = 2;

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	float TimeBetweenWaves = 20.0f; // переопределяется из ini [EnemySpawner] SpawnInterval

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	int32 MaxWaves = 0;

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	float SpawnInterval = 1.0f; // темп спавна внутри волны — в ini не выносим

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	int32 MaxAliveCount = 12;

	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Wave")
	float PlayerClearRadius = 1000.f;

	// В финале спавнить только рядом с игроком: точки ближе этого радиуса
	UPROPERTY(EditAnywhere, Config, Category = "Spawner|Finale")
	float FinalePointRadius = 2500.f;

	UPROPERTY(EditAnywhere, Category = "Spawner")
	TArray<AActor*> PatrolRoute;

private:
	void StartNextWave();
	void TickSpawn();
	int32 CountAliveEnemies() const;
	AEnemySpawnPoint* PickSpawnPoint() const;

	FTimerHandle WaveTimerHandle;
	FTimerHandle SpawnTimerHandle;

	int32 CurrentWave = 0;
	int32 PendingSpawns = 0;
	bool bSpawningActive = false;
	bool bPointsCollected = false;
	bool bFinaleMode = false;
};