// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Perception/AIPerceptionComponent.h"
#include "EnemyBase.generated.h"

class UAnimMontage;

// Событие "здоровье изменилось" — объявляем ДО класса
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHealthChanged);

UCLASS(Config = Game)
class DIPLOMGAMES_API AEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyBase();

	UPROPERTY(BlueprintAssignable, Category = "Enemy")
	FOnHealthChanged OnHealthChanged;

	// ===== Здоровье и урон =====

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy")
	float MaxHealth = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Enemy")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy")
	float AttackDamage = 10.0f;

	// ===== Усиленный враг =====

	// true — к этому врагу применяются множители из DefaultGame.ini
	// [Enemy.Enhanced]: HealthMultiplier, DamageMultiplier, SpeedMultiplier.
	// Включается у усиленного наследника (в C++ или в Details его BP).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Enhanced")
	bool bIsEnhanced = false;

	// Применение урона по врагу
	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void ApplyDamageToEnemy(float DamageAmount);

	// Перехват урона от движка: запоминаем, кто стрелял, и делаем его целью
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	// ===== Скорости =====

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy")
	float PatrolSpeed = 250.0f;  // скорость патруля

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy")
	float ChaseSpeed = 450.0f;   // скорость погони

	/** Точки патруля; порядок в массиве = порядок обхода */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Patrol")
	TArray<AActor*> PatrolPoints;

	// ===== ИИ: перцепция =====

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAIPerceptionComponent* AIPerception;

	// ===== Атака =====

	/** Монтаж атаки (замах + удар); играется при PerformAttack */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Attack")
	UAnimMontage* AttackMontage = nullptr;

	/** Пауза между атаками, сек */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy|Attack")
	float AttackCooldown = 1.2f;

	/** Задержка урона после старта монтажа (момент касания руки), сек */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy|Attack")
	float HitDelay = 0.25f;

	/** Дальность, на которой урон ещё засчитывается в момент удара */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Config, Category = "Enemy|Attack")
	float AttackReach = 180.0f;

	/** Монтаж смерти; играется при Health <= 0 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Attack")
	UAnimMontage* DeathMontage = nullptr;

	/** Запускает атаку: монтаж + отложенный урон. Повторные вызовы в кулдауне игнорируются */
	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void PerformAttack();

	/** Принудительное агро на цель (финальная волна) */
	UFUNCTION(BlueprintCallable, Category = "AI")
	void ForceAggro(AActor* NewTarget);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnPerceptionUpdated(AActor* Actor, struct FAIStimulus Stimulus);

	// Нанесение урона — вызывается таймером через HitDelay
	void ApplyHitDamage();

	// Смерть: стоп ИИ, монтаж смерти, уборка трупа
	void HandleDeath();
	void FinalizeDeath();

	// Запись цели в чёрную доску: кто стрелял / кого видим
	void SetTarget(AActor* Target, bool bCanSee);

	FTimerHandle CooldownHandle;
	FTimerHandle HitDelayHandle;
	FTimerHandle DeathCleanupHandle;
	TWeakObjectPtr<AActor> PendingTarget;
};