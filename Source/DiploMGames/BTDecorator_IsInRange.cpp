#include "BTDecorator_IsInRange.h"
#include "AIController.h"
#include "BehaviorTree/BTDecorator.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTDecorator_IsInRange::UBTDecorator_IsInRange()
{
    NodeName = TEXT("In Range");
}

bool UBTDecorator_IsInRange::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
    const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Blackboard) return false;

    const APawn* SelfPawn = OwnerComp.GetAIOwner() ? OwnerComp.GetAIOwner()->GetPawn() : nullptr;
    AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKeyName));

    if (!SelfPawn || !TargetActor) return false;

    float Dist = FVector::Dist(SelfPawn->GetActorLocation(), TargetActor->GetActorLocation());
    return Dist <= Range;
}

FString UBTDecorator_IsInRange::GetStaticDescription() const
{
    return FString::Printf(TEXT("%s: TargetActor within %.0f units"), *Super::GetStaticDescription(), Range);
}