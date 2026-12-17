// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShooterCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UUserWidget;
class UAnimMontage;
class UNiagaraSystem;
class USoundBase;

/** Режим стрельбы: одиночный / автоматический */
UENUM(BlueprintType)
enum class EFireMode : uint8
{
    Single,
    Auto
};

// Делегат игрока — именован отдельно от FOnHealthChanged в EnemyBase.h,
// иначе UHT сгенерирует два одноимённых класса и компиляция упадёт.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStaminaChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAmmoChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerHealthChanged, float, NewHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAimChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShotFired);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnemyHit, FVector, HitLocation, AActor*, HitActor);

UCLASS()
class DIPLOMGAMES_API AShooterCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AShooterCharacter();

    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    // Нанесение урона игроку: минус HP, тряска камеры, смерть.
    // Вызывается из TakeDamage. HitDirection — направление удара для монтажа смерти
    void ApplyDamage(float DamageAmount, const FVector& HitDirection);

    // Смерть: стоп движения, монтаж по направлению удара, событие OnDeath в BP
    void Die(const FVector& HitDirection);

    // ===== События для HUD и BP =====

    UPROPERTY(BlueprintAssignable, Category = "Shooter") FOnStaminaChanged       OnStaminaChanged;
    UPROPERTY(BlueprintAssignable, Category = "Shooter") FOnAmmoChanged          OnAmmoChanged;
    UPROPERTY(BlueprintAssignable, Category = "Shooter") FOnPlayerHealthChanged  OnHealthChanged;
    UPROPERTY(BlueprintAssignable, Category = "Shooter") FOnAimChanged           OnAimChanged;
    UPROPERTY(BlueprintAssignable, Category = "Shooter") FOnShotFired            OnShotFired;
    UPROPERTY(BlueprintAssignable, Category = "Shooter") FOnEnemyHit             OnEnemyHit;

    /** Вызывается при смерти — в BP показываем экран Game Over */
    UFUNCTION(BlueprintImplementableEvent, Category = "Shooter")
    void OnDeath();

    /** Восстановление здоровья; false — если мёртв или здоровье полное */
    UFUNCTION(BlueprintCallable, Category = "Shooter")
    bool Heal(float Amount);

    /** Шаги: вызывается Anim Notify из анимаций */
    UFUNCTION(BlueprintCallable, Category = "Shooter")
    void PlayFootstep();

    UFUNCTION(BlueprintCallable, Category = "Shooter")
    void SetCrosshairVisible(bool bVisible);

    /** Перезарядка: звук, таймер, полный магазин. Вызывается из BP по клавише R */
    UFUNCTION(BlueprintCallable, Category = "Shooter")
    void Reload();

    /** Текущий режим стрельбы для HUD */
    UFUNCTION(BlueprintCallable, Category = "Shooter")
    EFireMode GetFireMode() const;

    /** В прицеле ли персонаж — для анимации оружия */
    UFUNCTION(BlueprintCallable, Category = "Shooter")
    bool IsAiming() const;

protected:
    virtual void BeginPlay() override;

    // ===== Ввод =====

    UFUNCTION() void Move(const FInputActionValue& Value);
    UFUNCTION() void Look(const FInputActionValue& Value);

    UFUNCTION() void StartSprint();
    UFUNCTION() void StopSprint();

    UFUNCTION() void StartFire();
    UFUNCTION() void StopFire();
    UFUNCTION() void ToggleFireMode();

    UFUNCTION() void StartAim();
    UFUNCTION() void StopAim();

    // ===== Оружие =====

    void FireShot();
    bool TryFire();
    void FinishReload();

    // ===== Эффекты =====

    // Тряска камеры при получении урона (параметры из DefaultGame.ini [Effects])
    void TriggerDamageShake();

    // ===== Компоненты =====

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    USpringArmComponent* CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    UCameraComponent* FollowCamera;

    float BaseCameraBoomLength = 220.f; // базовое отдаление камеры (запоминается в конструкторе)

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ADS")
    float AimCameraBoomLength = 150.f;  // приближение камеры в прицеле

    // ===== Ввод (Enhanced Input) =====

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputMappingContext* DefaultMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* MoveAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* LookAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* JumpAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* SprintAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* FireAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* FireModeAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* AimAction;

    // ===== Скорости =====

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float WalkSpeed = 400.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
    float SprintSpeed = 800.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|ADS")
    float AimWalkSpeed = 250.f; // медленный шаг в прицеле

    // ===== Здоровье =====

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
    float MaxHealth = 100.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Health")
    float Health = 100.0f;

    bool bIsDead = false;

    /** Монтажи смерти: фронтальные (рандом), спина, право, лево — по направлению удара */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death")
    TArray<UAnimMontage*> DeathMontages_Front;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death")
    UAnimMontage* DeathMontage_Back = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death")
    UAnimMontage* DeathMontage_Right = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death")
    UAnimMontage* DeathMontage_Left = nullptr;

    // ===== Выносливость =====
    // Базовые значения переопределяются из DefaultGame.ini [Stamina] в BeginPlay

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
    float MaxStamina = 100.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Stamina")
    float Stamina = 100.0f;

    // Расход и восстановление — из ini [Stamina]
    float StaminaDrainRate = 20.0f;
    float StaminaRegenRate = 15.0f;

    // Пауза перед восстановлением после спринта, сек
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
    float StaminaRegenDelay = 2.0f;

    // Минимум для повторного включения спринта после опустошения бака
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
    float StaminaMinToSprint = 25.0f;

    float LastStaminaDrainTime = -1000.0f;
    float LastStaminaValue = 100.0f;
    bool bIsSprinting = false;
    bool bStaminaDepleted = false;

    // ===== Оружие =====

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    EFireMode FireMode = EFireMode::Auto;

    /** Пауза между выстрелами в автоматическом режиме, сек */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    float FireRate = 0.12f;

    UPROPERTY(BlueprintReadOnly, Category = "Weapon")
    int32 Ammo = 30;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    int32 MaxAmmo = 30;

    /** Урон за один выстрел */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    float ShotDamage = 25.0f;

    /** Дальность трассировки выстрела */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    float ShotRange = 5000.0f;

    bool bIsFiring = false;
    bool bIsReloading = false;

    /** В прицеле ли персонаж — читается ABP_Rifle напрямую */
    UPROPERTY(BlueprintReadOnly, Category = "Shooter")
    bool bIsAiming = false;

    FTimerHandle FireTimerHandle;
    FTimerHandle ReloadTimerHandle;

    // Сокет дула: сначала ищем на меше оружия, потом фолбэк на персонаже
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|FX")
    FName WeaponMuzzleSocketName = TEXT("Muzzle");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|FX")
    FName MuzzleSocketName = TEXT("Muzzle_Weapon");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|FX")
    UNiagaraSystem* MuzzleFlashEffect = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|FX")
    float MuzzleFlashScale = 1.0f;

    /** Звуки выстрела: случайный, отличный от прошлого */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Audio")
    TArray<USoundBase*> GunShotSounds;

    int32 LastSoundIndex = -1;

    /** Разброс pitch выстрела */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Audio")
    float PitchJitterMin = 0.95f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Audio")
    float PitchJitterMax = 1.05f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Audio")
    float ShotVolume = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Audio")
    USoundBase* ReloadSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Audio")
    float ReloadTime = 1.5f;

    // ===== Шаги =====

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Footsteps")
    TArray<USoundBase*> FootstepSounds;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio|Footsteps")
    float FootstepVolume = 1.0f;

    // ===== Перекрестие =====

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
    TSubclassOf<UUserWidget> CrosshairWidgetClass;

    UPROPERTY()
    UUserWidget* CrosshairWidget = nullptr;

    // ===== Эффекты: тряска камеры =====
    // Значения переопределяются из DefaultGame.ini [Effects] в BeginPlay

    float DamageShakeThreshold = 15.0f; // порог урона
    float DamageShakeDuration = 0.35f; // длительность, сек
    float DamageShakeIntensity = 2.0f;  // амплитуда (градусы)
};