#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTDecorator_IsInRange.generated.h"

UCLASS()
class DIPLOMGAMES_API UBTDecorator_IsInRange : public UBTDecorator
{
    GENERATED_BODY()

public:
    UBTDecorator_IsInRange();

    virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
    virtual FString GetStaticDescription() const override;

    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FName TargetActorKeyName = TEXT("TargetActor");

    UPROPERTY(EditAnywhere, Category = "Range")
    float Range = 200.f;
};