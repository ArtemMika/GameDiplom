#include "BTS_ZombieSight.h"
#include "Engine/Engine.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "DrawDebugHelpers.h"

UBTS_ZombieSight::UBTS_ZombieSight()
{
    bNotifyTick = true;
    Interval = 0.4f;
    RandomDeviation = 0.f;
}

uint16 UBTS_ZombieSight::GetInstanceMemorySize() const
{
    return sizeof(FZombieSightMemory);
}

void UBTS_ZombieSight::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
    AAIController* AIC = OwnerComp.GetAIOwner();
    if (!BB || !AIC) return;

    APawn* Zombie = AIC->GetPawn();
    APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    if (!Zombie || !Player) return;

    FZombieSightMemory* Mem = CastInstanceNodeMemory<FZombieSightMemory>(NodeMemory);
    const float Now = GetWorld()->GetTimeSeconds();

    const FVector Start = Zombie->GetActorLocation();
    const FVector End = Player->GetActorLocation();

    const float DistSq = FVector::DistSquared(Start, End);
    const bool bClose = DistSq <= FMath::Square(CloseDetectDistance);

    bool bCanSee = false;

    if (bClose)
    {
        // Вплотную — зомби "чувствует" игрока даже без прямой видимости.
        bCanSee = true;
    }
    else if (DistSq <= FMath::Square(SightRadius))
    {
        FHitResult Hit;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(Zombie);

        const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
        bCanSee = bHit && Hit.GetActor() == Player;
    }

    if (bCanSee)
    {
        // Запоминаем направление движения игрока
        if (Mem->PrevSeenPos.SizeSquared() > 1.f)
        {
            const FVector Move = End - Mem->PrevSeenPos;
            if (Move.SizeSquared() > 25.f)
            {
                Mem->LastDir = Move.GetSafeNormal();
            }
        }
        Mem->PrevSeenPos = End;
        Mem->LastSeenTime = Now;
        Mem->bLostHandled = false;

        FVector NavPoint = End;
        if (const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
        {
            FNavLocation Projected;
            if (NavSys->ProjectPointToNavigation(End, Projected, FVector(100.f, 100.f, 200.f)))
            {
                NavPoint = Projected.Location;
            }
        }

        BB->SetValueAsObject(TargetActorKeyName, Player);
        BB->SetValueAsVector(LastSeenLocationKeyName, NavPoint);
        BB->SetValueAsBool(CanSeePlayerKeyName, true);

        DrawDebugSphere(GetWorld(), NavPoint, 40.f, 12, bClose ? FColor::Red : FColor::Blue, false, 1.f);
    }
    else
    {
        BB->ClearValue(CanSeePlayerKeyName);

        // Момент потери: точка ВПЕРЁД по направлению ухода игрока + диагностика пути
        if (!Mem->bLostHandled && Mem->LastSeenTime > 0.f)
        {
            const FVector SearchPoint = Mem->PrevSeenPos + Mem->LastDir * OvershootDistance;

            FVector NavPoint = Mem->PrevSeenPos;
            if (const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
            {
                FNavLocation Projected;
                if (NavSys->ProjectPointToNavigation(SearchPoint, Projected, FVector(100.f, 100.f, 200.f)))
                {
                    NavPoint = Projected.Location;
                }

                // Диагностика: есть ли путь от зомби до точки памяти
                if (const ANavigationData* NavData = NavSys->GetNavDataForProps(Zombie->GetNavAgentPropertiesRef()))
                {
                    FNavLocation StartLoc;
                    if (NavSys->ProjectPointToNavigation(Zombie->GetActorLocation(), StartLoc, FVector(500.f, 500.f, 1000.f)))
                    {
                        FPathFindingQuery Query(Zombie, *NavData, StartLoc, FNavLocation(NavPoint));
                        const bool bPathOk = NavSys->TestPathSync(Query);
                        UE_LOG(LogTemp, Warning, TEXT("SightDiag: PATH %s  Start(%.0f %.0f) -> Goal(%.0f %.0f)"),
                            bPathOk ? TEXT("OK") : TEXT("FAIL"),
                            StartLoc.Location.X, StartLoc.Location.Y, NavPoint.X, NavPoint.Y);
                    }
                    else
                    {
                        UE_LOG(LogTemp, Warning, TEXT("SightDiag: START not on navmesh"));
                    }
                }
            }

            BB->SetValueAsVector(LastSeenLocationKeyName, NavPoint);
            DrawDebugSphere(GetWorld(), NavPoint, 40.f, 12, FColor::Orange, false, 1.f);
            Mem->bLostHandled = true;
        }

        // Чистим цель только если зомби реально видел её и память истекла.
        // Без проверки LastSeenTime > 0 условие срабатывало сразу для цели,
        if (Mem->LastSeenTime > 0.f && Now - Mem->LastSeenTime > MemoryTime)
        {
            BB->ClearValue(TargetActorKeyName);
            BB->ClearValue(LastSeenLocationKeyName);
            Mem->LastSeenTime = 0.f;
            Mem->bLostHandled = true;
            Mem->PrevSeenPos = FVector::ZeroVector;
        }
    }

    // Отладка: что на экране и сколько осталось памяти
    const float TimeLeft = FMath::Max(0.f, MemoryTime - (Now - Mem->LastSeenTime));
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(1, 2.0f, FColor::Yellow,
            FString::Printf(TEXT("See:%d  LastSeen:%.1f  Now:%.1f  Left:%.1f"),
                bCanSee ? 1 : 0, Mem->LastSeenTime, Now, TimeLeft));

        const FVector Tgt = BB->GetValueAsVector(LastSeenLocationKeyName);
        const float DistToLast = FVector::Dist(Zombie->GetActorLocation(), Tgt);
        GEngine->AddOnScreenDebugMessage(3, 2.f, FColor::Orange,
            FString::Printf(TEXT("ToLastSeen: %.0f"), DistToLast));
    }
}