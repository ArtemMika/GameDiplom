#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvacZone.generated.h"

class UBoxComponent;

/** Зона эвакуации у лифта: докладывает менеджеру о входе/выходе игрока */
UCLASS()
class DIPLOMGAMES_API AEvacZone : public AActor
{
    GENERATED_BODY()

public:
    AEvacZone();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(EditAnywhere, Category = "Evac")
    UBoxComponent* Trigger;

    UFUNCTION()
    void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
        bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};