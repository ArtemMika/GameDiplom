// Fill out your copyright notice in the Description page of Project Settings.

#include "EnemyBase.h"
#include "GameplayConfig.h"
#include "ShooterCharacter.h"

#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AEnemyBase::AEnemyBase()
{
	// Врагу Tick не нужен - всё движение делает AI Controller
	PrimaryActorTick.bCanEverTick = false;

	// Камера игрока не должна цепляться за зомби: спринг-арм перестанет
	// дёргаться и прижиматься, когда зомби стоит вплотную
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// ===== ИИ: перцепция =====
	AIPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));

	// Зрение: сектор 120 градусов спереди, радиус 15 м
	UAISenseConfig_Sight* SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1500.f;                 // видит на ~15 м
	SightConfig->LoseSightRadius = 1800.f;             // дальше этого — теряет из виду
	SightConfig->PeripheralVisionAngleDegrees = 60.f;  // ±60°, сектор 120° спереди (в 5.7 — Degrees)
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true; // игрок считается нейтралом
	SightConfig->SetMaxAge(5.f);                       // помнит цель 5 сек после потери

	// Слух: слышит выстрелы на ~25 м
	UAISenseConfig_Hearing* HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2500.f;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;

	AIPerception->ConfigureSense(*SightConfig);
	AIPerception->ConfigureSense(*HearingConfig);
	AIPerception->SetDominantSense(UAISense_Sight::StaticClass());
	AIPerception->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemyBase::OnPerceptionUpdated);
}

void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	// ===== Множители усиленного врага из DefaultGame.ini [Enemy.Enhanced] =====
	// Применяются только если враг помечен как усиленный (bIsEnhanced).
	if (bIsEnhanced)
	{
		const FGameplayConfig& Cfg = GameConfig::Get();

		MaxHealth *= Cfg.EnhancedHealthMultiplier;
		AttackDamage *= Cfg.EnhancedDamageMultiplier;
		ChaseSpeed *= Cfg.EnhancedSpeedMultiplier;

		UE_LOG(LogTemp, Log, TEXT("[Enemy] Enhanced: HP=%.0f Damage=%.0f ChaseSpeed=%.0f"),
			MaxHealth, AttackDamage, ChaseSpeed);
	}

	Health = MaxHealth;
}

float AEnemyBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (Health <= 0.f)
	{
		return 0.f; // мёртвых не трогаем
	}

	// Запоминаем стрелявшего как цель — работает издалека, без зоны зрения
	AActor* Aggressor = EventInstigator ? EventInstigator->GetPawn() : DamageCauser;

	// Сигнальный вывод: показывает, что код живой и кто нанёс урон
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(10, 2.f, FColor::Yellow,
			FString::Printf(TEXT("TakeDamage! Aggressor=%s"),
				Aggressor ? *Aggressor->GetName() : TEXT("None")));
	}

	if (Aggressor)
	{
		SetTarget(Aggressor, true); // урон = агро, зомби идёт в ветку погони
	}

	ApplyDamageToEnemy(DamageAmount);
	return DamageAmount;
}

void AEnemyBase::ApplyDamageToEnemy(float DamageAmount)
{
	if (Health <= 0.f)
	{
		return; // уже мёртв — не срабатываем повторно
	}

	Health = FMath::Max(Health - DamageAmount, 0.f);
	OnHealthChanged.Broadcast();

	if (Health <= 0.f)
	{
		HandleDeath();
	}
}

void AEnemyBase::PerformAttack()
{
	if (Health <= 0.f)
	{
		return;
	}

	// Кулдаун: повторные вызовы игнорируем
	if (GetWorld()->GetTimerManager().IsTimerActive(CooldownHandle))
	{
		return;
	}

	// Цель берём из Blackboard — она там уже есть во время погони/атаки
	AAIController* AIC = Cast<AAIController>(GetController());
	UBlackboardComponent* BB = AIC ? AIC->GetBlackboardComponent() : nullptr;
	AActor* Target = BB ? Cast<AActor>(BB->GetValueAsObject(TEXT("TargetActor"))) : nullptr;
	if (!Target)
	{
		return;
	}

	PendingTarget = Target;

	// Поворачиваемся к цели, чтобы удар шёл в её сторону
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	if (ToTarget.SizeSquared() > 1.f)
	{
		SetActorRotation(ToTarget.Rotation());
	}

	// Сама анимация удара
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		if (AttackMontage)
		{
			Anim->Montage_Play(AttackMontage);
		}
	}

	// Кулдаун стартует сразу, урон — чуть позже (момент "касания")
	GetWorld()->GetTimerManager().SetTimer(CooldownHandle, AttackCooldown, false);
	GetWorld()->GetTimerManager().SetTimer(HitDelayHandle, this, &AEnemyBase::ApplyHitDamage, HitDelay, false);
}

void AEnemyBase::ApplyHitDamage()
{
	AActor* Target = PendingTarget.Get();
	PendingTarget = nullptr;
	if (!Target)
	{
		return;
	}

	// Если игрок успел отбежать — удар в воздух
	const float Dist = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	if (Dist > AttackReach)
	{
		return;
	}

	UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, nullptr);
}

void AEnemyBase::HandleDeath()
{
	// Гасим ИИ: дерево поведения останавливается, движение — тоже
	if (AAIController* AIC = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIC->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Dead"));
		}
		AIC->StopMovement();
	}

	// Тело больше не ловит урон и не толкает игрока
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();

	// Анимация смерти
	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		if (DeathMontage)
		{
			Anim->Montage_Play(DeathMontage);
		}
	}

	// Убираем труп, когда монтаж доиграл
	const float Delay = FMath::Max(DeathMontage ? DeathMontage->GetPlayLength() - 0.3f : 2.5f, 0.5f);
	GetWorld()->GetTimerManager().SetTimer(DeathCleanupHandle, this, &AEnemyBase::FinalizeDeath, FMath::Max(Delay, 1.f), false);
}

void AEnemyBase::FinalizeDeath()
{
	Destroy();
}

void AEnemyBase::OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	// Цель — только игрок: других зомби перцепция игнорирует
	if (!Actor || !Actor->IsA(AShooterCharacter::StaticClass()))
	{
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		// Засекли игрока (увидели или услышали шум)
		SetTarget(Actor, true);
	}
	else
	{
		// Потеряли из виду — TargetActor не чистим,
		// чтобы зомби ещё пару секунд бежал к последней точке
		SetTarget(nullptr, false);
	}
}

void AEnemyBase::SetTarget(AActor* Target, bool bCanSee)
{
	if (Health <= 0.f)
	{
		return; // мёртвому цель не нужна
	}

	AAIController* AIC = Cast<AAIController>(GetController());
	if (!AIC)
	{
		return;
	}

	UBlackboardComponent* BB = AIC->GetBlackboardComponent();
	if (!BB)
	{
		return;
	}

	if (Target)
	{
		BB->SetValueAsObject(TEXT("TargetActor"), Target);
		// Точка, к которой бежать, когда цель потеряна из виду
		BB->SetValueAsVector(TEXT("LastSeenLocation"), Target->GetActorLocation());
	}
	BB->SetValueAsBool(TEXT("CanSeePlayer"), bCanSee);
}

void AEnemyBase::ForceAggro(AActor* NewTarget)
{
	if (NewTarget)
	{
		SetTarget(NewTarget, true);
	}
}