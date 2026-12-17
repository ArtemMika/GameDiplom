#include "BTTask_ZombieAttack.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"

UBTTask_ZombieAttack::UBTTask_ZombieAttack()
{
    NodeName = TEXT("Zombie Attack");

    // Таск латентный: ждём момент удара в TickTask
    bNotifyTick = true;
    bNotifyTaskFinished = true;
}

uint16 UBTTask_ZombieAttack::GetInstanceMemorySize() const
{
    return sizeof(FZombieAttackMemory);
}

EBTNodeResult::Type UBTTask_ZombieAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    FZombieAttackMemory* Memory = CastInstanceNodeMemory<FZombieAttackMemory>(NodeMemory);
    Memory->TimeElapsed = 0.f;
    Memory->bDamageApplied = false;

    const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Blackboard) return EBTNodeResult::Failed;

    AAIController* AIController = OwnerComp.GetAIOwner();
    APawn* SelfPawn = AIController ? AIController->GetPawn() : nullptr;
    AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKeyName));

    if (!SelfPawn || !Target) return EBTNodeResult::Failed;

    const float Dist = FVector::Dist(SelfPawn->GetActorLocation(), Target->GetActorLocation());
    if (Dist > MaxAttackRange) return EBTNodeResult::Failed;

    FVector Dir = Target->GetActorLocation() - SelfPawn->GetActorLocation();
    Dir.Z = 0.f;
    if (Dir.SizeSquared() > KINDA_SMALL_NUMBER)
    {
        SelfPawn->SetActorRotation(Dir.Rotation());
    }

    // Повернуться к цели, остановиться и запустить монтаж атаки
    ACharacter* Zombie = Cast<ACharacter>(SelfPawn);
    if (Zombie)
    {
        if (UCharacterMovementComponent* MoveComp = Zombie->GetCharacterMovement())
        {
            MoveComp->StopMovementImmediately();
        }
    }

    if (Zombie && AttackMontage)
    {
        if (UAnimInstance* AnimInstance = Zombie->GetMesh()->GetAnimInstance())
        {
            const float Duration = AnimInstance->Montage_Play(AttackMontage);
            if (Duration > 0.f)
            {
                Memory->HitDelay = Duration * HitTimeFraction;
                return EBTNodeResult::InProgress; // ждём в TickTask
            }
        }
    }

    // Страховка: если монтажа нет или не запустился — бьём сразу, как раньше
    UGameplayStatics::ApplyDamage(Target, Damage, AIController, SelfPawn, nullptr);
    return EBTNodeResult::Succeeded;
}

void UBTTask_ZombieAttack::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    FZombieAttackMemory* Memory = CastInstanceNodeMemory<FZombieAttackMemory>(NodeMemory);
    Memory->TimeElapsed += DeltaSeconds;

    if (Memory->TimeElapsed >= Memory->HitDelay && !Memory->bDamageApplied)
    {
        Memory->bDamageApplied = true;

        AAIController* AIController = OwnerComp.GetAIOwner();
        APawn* SelfPawn = AIController ? AIController->GetPawn() : nullptr;
        AActor* Target = Cast<AActor>(OwnerComp.GetBlackboardComponent()->GetValueAsObject(TargetActorKeyName));

        if (SelfPawn && Target)
        {
            const float Dist = FVector::Dist(SelfPawn->GetActorLocation(), Target->GetActorLocation());
            if (Dist <= MaxAttackRange * 1.5f) // не бьём, если игрок успел убежать
            {
                UGameplayStatics::ApplyDamage(Target, Damage, AIController, SelfPawn, nullptr);
            }
        }

        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
    }
}

void UBTTask_ZombieAttack::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
    Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
    // если таск прервали (игрок убежал, дерево перезапустилось) — ничего досыгать не нужно
}