#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ZombieAttack.generated.h"

UCLASS()
class DIPLOMGAMES_API UBTTask_ZombieAttack : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_ZombieAttack();

    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
    virtual uint16 GetInstanceMemorySize() const override;

    virtual FString GetStaticDescription() const override
    {
        return TEXT("ZombieAttack: plays attack montage, applies damage at hit moment");
    }

    /** Ключ чёрной доски с целью */
    UPROPERTY(EditAnywhere, Category = "Attack")
    FName TargetActorKeyName = TEXT("TargetActor");

    /** Урон одного удара */
    UPROPERTY(EditAnywhere, Category = "Attack")
    float Damage = 10.f;

    /** Дальность атаки */
    UPROPERTY(EditAnywhere, Category = "Attack")
    float MaxAttackRange = 220.f;

    /** Монтаж атаки (AM_ZombieAttack) */
    UPROPERTY(EditAnywhere, Category = "Attack")
    TObjectPtr<UAnimMontage> AttackMontage;

    /** Доля длительности монтажа, в момент которой наносится урон (0.32 ≈ 37-й кадр из 114) */
    UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float HitTimeFraction = 0.32f;

private:
    struct FZombieAttackMemory
    {
        float TimeElapsed = 0.f;
        float HitDelay = 0.f;
        bool bDamageApplied = false;
    };
};