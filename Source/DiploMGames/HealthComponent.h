// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnHealthChangedSignature,
    UHealthComponent*, HealthComponent,
    float, NewHealth,
    float, DeltaHealth,
    const UDamageType*, DamageType);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathSignature, UHealthComponent*, HealthComponent);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class DIPLOMGAMES_API UHealthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHealthComponent();

    UPROPERTY(Config, EditDefaultsOnly, BlueprintReadWrite, Category = "Health")
    float MaxHealth = 100.0f;

    UPROPERTY(BlueprintAssignable, Category = "Health")
    FOnHealthChangedSignature OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "Health")
    FOnDeathSignature OnDeath;

    UFUNCTION(BlueprintCallable, Category = "Health")
    float GetHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetMaxHealth() const { return MaxHealth; }

    // Лечение (аптечка): не поднимает выше MaxHealth, не работает на мёртвом
    UFUNCTION(BlueprintCallable, Category = "Health")
    void Heal(float Amount);

    UFUNCTION(BlueprintPure, Category = "Health")
    bool IsDead() const { return bIsDead; }

protected:
    virtual void BeginPlay() override;

private:
    float CurrentHealth = 0.0f;
    bool bIsDead = false;

    UFUNCTION()
    void OnTakeAnyDamage(AActor* DamagedActor, float Damage,
        const UDamageType* DamageType, AController* InstigatedBy,
        AActor* DamageCauser);
};