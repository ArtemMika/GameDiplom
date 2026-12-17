// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySpawnPoint.generated.h"

// Точка появления зомби. Раскладывается по карте как BP_EnemyMarker,
// спавнер в BeginPlay сам собирает все такие акторы со сцены.
UCLASS()
class DIPLOMGAMES_API AEnemySpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AEnemySpawnPoint();
};