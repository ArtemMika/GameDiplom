// Fill out your copyright notice in the Description page of Project Settings.

#include "HealthComponent.h"
#include "GameFramework/Actor.h"

UHealthComponent::UHealthComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
    Super::BeginPlay();

    CurrentHealth = MaxHealth;

    AActor* Owner = GetOwner();
    if (Owner)
    {
        Owner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::OnTakeAnyDamage);
    }
}

void UHealthComponent::Heal(float Amount)
{
    if (bIsDead || Amount <= 0.0f) return;

    const float OldHealth = CurrentHealth;
    CurrentHealth = FMath::Min(CurrentHealth + Amount, MaxHealth);

    if (!FMath::IsNearlyEqual(OldHealth, CurrentHealth))
    {
        OnHealthChanged.Broadcast(this, CurrentHealth,
            CurrentHealth - OldHealth, nullptr);
    }
}

void UHealthComponent::OnTakeAnyDamage(AActor* DamagedActor, float Damage,
    const UDamageType* DamageType, AController* InstigatedBy,
    AActor* DamageCauser)
{
    // Мёртвый урон не получает повторно
    if (bIsDead || Damage <= 0.0f)
    {
        return;
    }

    const float OldHealth = CurrentHealth;
    CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0.0f, MaxHealth);

    if (!FMath::IsNearlyEqual(OldHealth, CurrentHealth))
    {
        OnHealthChanged.Broadcast(this, CurrentHealth,
            CurrentHealth - OldHealth, DamageType);
    }

    if (CurrentHealth <= 0.0f)
    {
        bIsDead = true;
        OnDeath.Broadcast(this);
    }
}