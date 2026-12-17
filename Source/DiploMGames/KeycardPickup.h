#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KeycardPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/** Подбираемая ключ-карта. лежит на уровне, пока не подберут */
UCLASS()
class DIPLOMGAMES_API AKeycardPickup : public AActor
{
    GENERATED_BODY()

public:
    AKeycardPickup();

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void OnTriggerBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
        bool bFromSweep, const FHitResult& SweepResult);

    UPROPERTY(VisibleAnywhere, Category = "Components")
    USphereComponent* Sphere;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    UStaticMeshComponent* CardMesh;
};