// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class AShooterCharacter;

UCLASS()
class DIPLOMGAMES_API APickup : public AActor
{
    GENERATED_BODY()

public:
    APickup();

protected:
    virtual void BeginPlay() override;

    // Коллизия: фиксируем вход в зону подбора
    UFUNCTION()
    void OnOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

    // Коллизия — настраивается в BP
    UPROPERTY(VisibleAnywhere, Category = "Pickup")
    USphereComponent* Sphere;

    // Визуал — меш назначается в BP
    UPROPERTY(VisibleAnywhere, Category = "Pickup")
    UStaticMeshComponent* Mesh;

    // Пауза между подборами, сек (0 — не респавнится)
    UPROPERTY(EditAnywhere, Config, Category = "Pickup")
    float RespawnTime = 0.0f;

    // Что делать при подборе игроком. Возвращает true, если подобрано.
    virtual bool OnPickup(AShooterCharacter* Character) { return false; }

private:
    FTimerHandle RespawnTimerHandle;

    void Respawn();
};