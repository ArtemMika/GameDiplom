#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShieldPower.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Распределительный щит: игрок входит в зону — питание активируется */
UCLASS()
class DIPLOMGAMES_API AShieldPower : public AActor
{
    GENERATED_BODY()

public:
    AShieldPower();

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void OnTriggerBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
        bool bFromSweep, const FHitResult& SweepResult);

    UPROPERTY(VisibleAnywhere, Category = "Components")
    UStaticMeshComponent* ShieldMesh;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    UBoxComponent* TriggerBox;

    UPROPERTY(EditAnywhere, Category = "Mission")
    UMaterialInterface* ActivatedMaterial;

    UPROPERTY(EditAnywhere, Category = "Mission")
    float ScoreBonus = 0.f; // пока 0, очки считает менеджер

private:
    bool bActivated = false;
};