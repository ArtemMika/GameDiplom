#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KeycardSpawner.generated.h" // всегда последняя строка инклюдов

class USceneComponent;
class AKeycardPickup;

UCLASS()
class DIPLOMGAMES_API AKeycardSpawner : public AActor
{
    GENERATED_BODY()

public:
    AKeycardSpawner();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Keycard")
    TSubclassOf<AKeycardPickup> KeycardClass;

private:
    FTimerHandle SpawnTimerHandle;
    FTimerHandle RespawnTimerHandle;
    TWeakObjectPtr<AKeycardPickup> ActiveCard; // слабая ссылка: после подбора сама обнулится

    UFUNCTION()
    void TickSpawn();

    UFUNCTION()
    void OnCardDestroyed(AActor* DestroyedActor);
};