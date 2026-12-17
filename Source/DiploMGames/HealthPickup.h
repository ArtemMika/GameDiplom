// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickup.h"
#include "HealthPickup.generated.h"

UCLASS()
class DIPLOMGAMES_API AHealthPickup : public APickup
{
    GENERATED_BODY()

public:
    // Сколько здоровья восстанавливает
    UPROPERTY(EditAnywhere, Config, Category = "Health")
    float HealAmount = 25.0f;

protected:
    virtual bool OnPickup(AShooterCharacter* Character) override;
};