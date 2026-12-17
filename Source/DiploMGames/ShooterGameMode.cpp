// Fill out your copyright notice in the Description page of Project Settings.

#include "ShooterGameMode.h"
#include "ShooterConfig.h"

DEFINE_LOG_CATEGORY_STATIC(LogShooterGameMode, Log, All);

AShooterGameMode::AShooterGameMode()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AShooterGameMode::BeginPlay()
{
    Super::BeginPlay();

    const float StaminaMax = ShooterConfig::GetFloat(TEXT("StaminaMax"), 100.f);
    UE_LOG(LogShooterGameMode, Warning, TEXT("[Config] StaminaMax = %.1f"), StaminaMax);
}