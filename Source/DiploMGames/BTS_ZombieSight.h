#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTS_ZombieSight.generated.h"

UCLASS()
class DIPLOMGAMES_API UBTS_ZombieSight : public UBTService
{
    GENERATED_BODY()

public:
    UBTS_ZombieSight();

    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    virtual uint16 GetInstanceMemorySize() const override;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName TargetActorKeyName = TEXT("TargetActor");

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName CanSeePlayerKeyName = TEXT("CanSeePlayer");

    UPROPERTY(EditAnywhere, Category = "Sight")
    float SightRadius = 2500.f;

    UPROPERTY(EditAnywhere, Category = "Sight")
    float MemoryTime = 5.f;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName LastSeenLocationKeyName = TEXT("LastSeenLocation");

    UPROPERTY(EditAnywhere, Category = "Sight")
    float OvershootDistance = 1000.f;

    /** Ближняя зона: игрок вплотную считается обнаруженным даже без прямой видимости */
    UPROPERTY(EditAnywhere, Category = "Sight")
    float CloseDetectDistance = 300.f;

    struct FZombieSightMemory
    {
        float LastSeenTime = 0.f;
        FVector PrevSeenPos = FVector::ZeroVector;
        FVector LastDir = FVector::ZeroVector;
        bool bLostHandled = true;
    };

protected:
};