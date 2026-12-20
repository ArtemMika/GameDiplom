#pragma once

#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"

struct FGameplayConfig
{
    // ===== [Stamina] — выносливость игрока =====
    float MaxStamina = 100.0f;          // бак
    float SprintDrainPerSecond = 20.0f; // расход в спринте
    float RegenPerSecond = 15.0f;       // восстановление

    // ===== [Mission] — тайминги миссии =====
    float ObjectiveTimeLimit = 300.0f;   // лимит сессии, сек
    float EvacuationHoldTime = 15.0f;    // удержание зоны эвакуации, сек
    float KeycardSpawnInterval = 15.0f;  // период проверки спавнера ключ-карт, сек
    float KeycardTTL = 30.0f;            // время жизни ключ-карты на уровне, сек
    float KeycardRespawnDelay = 5.0f;    // задержка респауна карты после исчезновения/подбора, сек

    // ===== [EnemySpawner] — интервал между волнами, сек =====
    float SpawnInterval = 20.0f;

    // ===== [Enemy.Enhanced] — множители усиленного зомби =====
    float EnhancedHealthMultiplier = 2.0f;
    float EnhancedDamageMultiplier = 1.5f;
    float EnhancedSpeedMultiplier = 1.1f;

    // ===== [Effects] — тряска камеры при получении урона =====
    float ScreenShakeDamageThreshold = 15.0f; // порог урона
    float ScreenShakeDuration = 0.35f;        // длительность, сек
    float ScreenShakeIntensity = 2.0f;        // амплитуда (градусы)
};

namespace GameConfig
{
    inline const FGameplayConfig& Get()
    {
        static FGameplayConfig Cfg;
        static bool bLoaded = false;

        if (!bLoaded)
        {
            bLoaded = true;

            // [Stamina]
            GConfig->GetFloat(TEXT("Stamina"), TEXT("MaxStamina"), Cfg.MaxStamina, GGameIni);
            GConfig->GetFloat(TEXT("Stamina"), TEXT("SprintDrainPerSecond"), Cfg.SprintDrainPerSecond, GGameIni);
            GConfig->GetFloat(TEXT("Stamina"), TEXT("RegenPerSecond"), Cfg.RegenPerSecond, GGameIni);

            // [Mission]
            GConfig->GetFloat(TEXT("Mission"), TEXT("ObjectiveTimeLimit"), Cfg.ObjectiveTimeLimit, GGameIni);
            GConfig->GetFloat(TEXT("Mission"), TEXT("EvacuationHoldTime"), Cfg.EvacuationHoldTime, GGameIni);
            GConfig->GetFloat(TEXT("Mission"), TEXT("KeycardSpawnInterval"), Cfg.KeycardSpawnInterval, GGameIni);
            GConfig->GetFloat(TEXT("Mission"), TEXT("KeycardTTL"), Cfg.KeycardTTL, GGameIni);
            GConfig->GetFloat(TEXT("Mission"), TEXT("KeycardRespawnDelay"), Cfg.KeycardRespawnDelay, GGameIni);

            // [EnemySpawner]
            GConfig->GetFloat(TEXT("EnemySpawner"), TEXT("SpawnInterval"), Cfg.SpawnInterval, GGameIni);

            // [Enemy.Enhanced]
            GConfig->GetFloat(TEXT("Enemy.Enhanced"), TEXT("HealthMultiplier"), Cfg.EnhancedHealthMultiplier, GGameIni);
            GConfig->GetFloat(TEXT("Enemy.Enhanced"), TEXT("DamageMultiplier"), Cfg.EnhancedDamageMultiplier, GGameIni);
            GConfig->GetFloat(TEXT("Enemy.Enhanced"), TEXT("SpeedMultiplier"), Cfg.EnhancedSpeedMultiplier, GGameIni);

            // [Effects]
            GConfig->GetFloat(TEXT("Effects"), TEXT("ScreenShakeDamageThreshold"), Cfg.ScreenShakeDamageThreshold, GGameIni);
            GConfig->GetFloat(TEXT("Effects"), TEXT("ScreenShakeDuration"), Cfg.ScreenShakeDuration, GGameIni);
            GConfig->GetFloat(TEXT("Effects"), TEXT("ScreenShakeIntensity"), Cfg.ScreenShakeIntensity, GGameIni);
        }

        return Cfg;
    }
}