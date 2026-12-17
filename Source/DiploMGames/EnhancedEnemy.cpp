#include "EnhancedEnemy.h"
#include "GameplayConfig.h"

AEnhancedEnemy::AEnhancedEnemy()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AEnhancedEnemy::BeginPlay()
{
    Super::BeginPlay();

    // Множители из ini: секция [Enemy.Enhanced]
    const FGameplayConfig& Cfg = GameConfig::Get();

    MaxHealth *= Cfg.EnhancedHealthMultiplier;
    Health = MaxHealth;

    AttackDamage *= Cfg.EnhancedDamageMultiplier;

    PatrolSpeed *= Cfg.EnhancedSpeedMultiplier;
    ChaseSpeed *= Cfg.EnhancedSpeedMultiplier;
}