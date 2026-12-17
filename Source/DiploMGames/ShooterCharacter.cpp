// Fill out your copyright notice in the Description page of Project Settings.

#include "ShooterCharacter.h"
#include "GameplayConfig.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "TimerManager.h"
#include "Animation/AnimMontage.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Blueprint/UserWidget.h"
#include "EnemyBase.h"
#include "DamageCameraShake.h"

AShooterCharacter::AShooterCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    CameraBoom->TargetArmLength = 220.f;
    CameraBoom->SocketOffset = FVector(0.f, 55.f, 60.f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 12.f;

    BaseCameraBoomLength = 220.f; // запоминаем базовое отдаление камеры

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);

    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AShooterCharacter::BeginPlay()
{
    Super::BeginPlay();

    // ===== Конфиг из DefaultGame.ini =====
    const FGameplayConfig& Cfg = GameConfig::Get();

    // Выносливость: параметры из [Stamina]
    MaxStamina = Cfg.MaxStamina;
    StaminaDrainRate = Cfg.SprintDrainPerSecond;
    StaminaRegenRate = Cfg.RegenPerSecond;

    // Тряска камеры: параметры из [Effects]
    DamageShakeThreshold = Cfg.ScreenShakeDamageThreshold;
    DamageShakeDuration = Cfg.ScreenShakeDuration;
    DamageShakeIntensity = Cfg.ScreenShakeIntensity;

    // Стартуем с полным баком и синхронизируем кэш для HUD
    Stamina = MaxStamina;
    LastStaminaValue = Stamina;

    if (const APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
            ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }

    // === Создание перекрестия ===
    if (CrosshairWidgetClass)
    {
        CrosshairWidget = CreateWidget<UUserWidget>(GetWorld(), CrosshairWidgetClass);
        if (CrosshairWidget)
        {
            CrosshairWidget->AddToViewport();
            CrosshairWidget->SetVisibility(ESlateVisibility::Hidden); // появляется только в прицеле
        }
    }
}

void AShooterCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // ===== Выносливость: расход и восстановление =====
    const float Now = GetWorld()->GetTimeSeconds();

    if (bIsSprinting && Stamina > 0.0f)
    {
        Stamina = FMath::Max(Stamina - StaminaDrainRate * DeltaTime, 0.0f);
        LastStaminaDrainTime = Now;

        if (Stamina <= 0.0f)
        {
            // Выносливость кончилась — принудительный сброс спринта
            bIsSprinting = false;
            bStaminaDepleted = true;
            GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
            StopFire(); // очередь глохнет вместе со спринтом
        }
    }
    else if (Stamina < MaxStamina)
    {
        // Восстановление только после паузы StaminaRegenDelay
        if (Now - LastStaminaDrainTime >= StaminaRegenDelay)
        {
            Stamina = FMath::Min(Stamina + StaminaRegenRate * DeltaTime, MaxStamina);

            if (bStaminaDepleted && Stamina >= StaminaMinToSprint)
            {
                bStaminaDepleted = false; // спринт снова доступен
            }
        }
    }

    // ===== Событие для HUD: шлём только при реальном изменении =====
    if (!FMath::IsNearlyEqual(Stamina, LastStaminaValue))
    {
        LastStaminaValue = Stamina;
        OnStaminaChanged.Broadcast();
    }
}

void AShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AShooterCharacter::Move);
        EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AShooterCharacter::Look);
        EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
        EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
        EIC->BindAction(SprintAction, ETriggerEvent::Started, this, &AShooterCharacter::StartSprint);
        EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &AShooterCharacter::StopSprint);

        // Стрельба: Started — начало (выстрел/запуск очереди), Completed — стоп
        EIC->BindAction(FireAction, ETriggerEvent::Started, this, &AShooterCharacter::StartFire);
        EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &AShooterCharacter::StopFire);

        // Переключение режима стрельбы
        EIC->BindAction(FireModeAction, ETriggerEvent::Started, this, &AShooterCharacter::ToggleFireMode);

        // Прицеливание: ПКМ зажата — ADS включён, отпущена — выключен
        EIC->BindAction(AimAction, ETriggerEvent::Started, this, &AShooterCharacter::StartAim);
        EIC->BindAction(AimAction, ETriggerEvent::Completed, this, &AShooterCharacter::StopAim);
    }
}

void AShooterCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    const FRotator YawRotation(0.f, GetControlRotation().Yaw, 0.f);

    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Axis.Y);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Axis.X);
}

void AShooterCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X);
    AddControllerPitchInput(Axis.Y);
}

void AShooterCharacter::StartSprint()
{
    // На пустом баке спринт не включается
    if (bStaminaDepleted) return;

    // Спринт приоритетнее прицела: выходим из прицела
    if (bIsAiming)
    {
        StopAim();
    }

    // Спринт прерывает начатую перезарядку
    if (bIsReloading)
    {
        GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
        bIsReloading = false;
    }

    bIsSprinting = true;
    GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AShooterCharacter::StopSprint()
{
    // Пауза регенерации отсчитывается от конца спринта
    bIsSprinting = false;

    // Если в прицеле — скорость не трогаем (её задал StartAim)
    if (!bIsAiming)
    {
        GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    }
    LastStaminaDrainTime = GetWorld()->GetTimeSeconds();
}

// ===== Прицеливание (ADS) =====

void AShooterCharacter::StartAim()
{
    if (bIsDead || bIsAiming) return;

    // На спринте прицеливание не включаем — спринт приоритетнее
    if (bIsSprinting) return;

    bIsAiming = true;

    // Персонаж поворачивается вслед за камерой — дуло всегда прямо перед собой
    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;

    // Медленный шаг в прицеле + приближение камеры
    GetCharacterMovement()->MaxWalkSpeed = AimWalkSpeed;
    CameraBoom->TargetArmLength = AimCameraBoomLength;

    // Перезарядка прерывается в прицеле — то же правило, что и у бега
    if (bIsReloading)
    {
        GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
        bIsReloading = false;
    }

    SetCrosshairVisible(true);   // перекрестие появляется
    OnAimChanged.Broadcast();    // HUD показывает перекрестие
}

void AShooterCharacter::StopAim()
{
    if (!bIsAiming) return;

    bIsAiming = false;

    // Возврат к обычному поведению: поворот к направлению бега
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;

    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    CameraBoom->TargetArmLength = BaseCameraBoomLength;

    StopFire(); // очередь глохнет вместе с прицелом

    SetCrosshairVisible(false);  // перекрестие исчезает
    OnAimChanged.Broadcast();    // HUD прячет перекрестие
}

// ===== Огневые режимы =====

void AShooterCharacter::StartFire()
{
    // Стрельба разрешена ТОЛЬКО в прицеле
    if (!bIsAiming || bIsSprinting || bIsReloading) return;

    // В воздухе не стреляем
    if (GetCharacterMovement()->IsFalling()) return;

    bIsFiring = true;
    FireShot(); // первый выстрел сразу в обоих режимах

    if (FireMode == EFireMode::Auto)
    {
        GetWorldTimerManager().SetTimer(
            FireTimerHandle,
            this,
            &AShooterCharacter::FireShot,
            FireRate,
            true);
    }
}

void AShooterCharacter::StopFire()
{
    bIsFiring = false;
    GetWorldTimerManager().ClearTimer(FireTimerHandle);
}

// Поиск компонента с сокетом дула: скелетный меш оружия, статический меш,
// оружие как отдельный актор, фолбэк — сокет на скелете персонажа
static USceneComponent* FindMuzzleComponent(AShooterCharacter* Owner,
    FName WeaponSocketName, FName CharacterSocketName, FName& OutSocket)
{
    // Шаг 1: компоненты, прикреплённые к мешу персонажа
    const TArray<USceneComponent*>& Attached = Owner->GetMesh()->GetAttachChildren();

    for (USceneComponent* Child : Attached)
    {
        if (!Child)
        {
            continue;
        }

        // Скелетный меш оружия как компонент
        if (USkeletalMeshComponent* Skel = Cast<USkeletalMeshComponent>(Child))
        {
            if (Skel->DoesSocketExist(WeaponSocketName))
            {
                OutSocket = WeaponSocketName;
                return Skel;
            }
            continue;
        }

        // Статический меш оружия как компонент
        if (UStaticMeshComponent* Stat = Cast<UStaticMeshComponent>(Child))
        {
            if (Stat->DoesSocketExist(WeaponSocketName))
            {
                OutSocket = WeaponSocketName;
                return Stat;
            }
            continue;
        }

        // Оружие как отдельный актор, прикреплённый к сокету руки
        AActor* WeaponActor = Child->GetOwner();
        if (WeaponActor && WeaponActor != Owner)
        {
            TArray<USkeletalMeshComponent*> SkelComps;
            WeaponActor->GetComponents<USkeletalMeshComponent>(SkelComps);
            for (USkeletalMeshComponent* C : SkelComps)
            {
                if (C && C->DoesSocketExist(WeaponSocketName))
                {
                    OutSocket = WeaponSocketName;
                    return C;
                }
            }

            TArray<UStaticMeshComponent*> StatComps;
            WeaponActor->GetComponents<UStaticMeshComponent>(StatComps);
            for (UStaticMeshComponent* C : StatComps)
            {
                if (C && C->DoesSocketExist(WeaponSocketName))
                {
                    OutSocket = WeaponSocketName;
                    return C;
                }
            }
        }
    }

    // Шаг 2: фолбэк — сокет на скелете самого персонажа
    if (Owner->GetMesh()->DoesSocketExist(CharacterSocketName))
    {
        OutSocket = CharacterSocketName;
        return Owner->GetMesh();
    }

    return nullptr;
}

void AShooterCharacter::FireShot()
{
    // В воздухе очередь не продолжаем — оружие опущено, стрелять некуда.
    // Проверка ДО TryFire: патрон в прыжке не тратится
    if (GetCharacterMovement()->IsFalling())
    {
        GetWorldTimerManager().ClearTimer(FireTimerHandle);
        return;
    }

    if (!TryFire())
    {
        // Пустой магазин или перезарядка — очередь останавливаем
        GetWorldTimerManager().ClearTimer(FireTimerHandle);
        return;
    }

    // Лазер, гильзы — в BP через событие OnShotFired
    OnShotFired.Broadcast();

    // === Трассировка выстрела: из камеры через перекрестие ===
    if (FollowCamera)
    {
        const FVector CameraLoc = FollowCamera->GetComponentLocation();
        const FRotator CameraRot = FollowCamera->GetComponentRotation();
        const FVector TraceEnd = CameraLoc + CameraRot.Vector() * ShotRange;

        FHitResult Hit;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(this); // сам персонаж не в счёт

        const bool bHit = GetWorld()->LineTraceSingleByChannel(
            Hit,
            CameraLoc,
            TraceEnd,
            ECC_Pawn,   // коллизия зомби — Pawn
            Params);

        if (bHit && Hit.GetActor())
        {
            // Урон через движок: сработает TakeDamage у зомби —
            // он запомнит стрелявшего (агро) и получит урон
            if (AEnemyBase* Enemy = Cast<AEnemyBase>(Hit.GetActor()))
            {
                UGameplayStatics::ApplyDamage(Enemy, ShotDamage, GetController(), this, nullptr);
            }

            // Позиция попадания — для крови/эффектов в BP
            OnEnemyHit.Broadcast(Hit.ImpactPoint, Hit.GetActor());
        }
    }

    // === Точка дула ===
    FName MuzzleSocket = NAME_None;
    USceneComponent* MuzzleComp = FindMuzzleComponent(this, WeaponMuzzleSocketName, MuzzleSocketName, MuzzleSocket);

    if (!MuzzleComp)
    {
        return; // точки дула нет совсем — эффект и звук пропускаем
    }

    // === Вспышка у дула: стандартный спавн, масштаб — у возвращённого компонента ===
    if (MuzzleFlashEffect)
    {
        UNiagaraComponent* FlashComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
            MuzzleFlashEffect,
            MuzzleComp,
            MuzzleSocket,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::SnapToTarget,
            true);

        if (FlashComp)
        {
            FlashComp->SetWorldScale3D(FVector(MuzzleFlashScale));
        }
    }

    // === Звук выстрела: один семпл + рандомный pitch ===
    if (GunShotSounds.Num() > 0)
    {
        // Выбираем индекс, отличный от прошлого (если звуков больше одного)
        int32 NewIndex = FMath::RandRange(0, GunShotSounds.Num() - 1);
        if (GunShotSounds.Num() > 1)
        {
            while (NewIndex == LastSoundIndex)
            {
                NewIndex = FMath::RandRange(0, GunShotSounds.Num() - 1);
            }
        }
        LastSoundIndex = NewIndex;

        if (USoundBase* ShotSound = GunShotSounds[NewIndex])
        {
            // Точка дула — та же, где играет вспышка
            const FVector MuzzleLoc = MuzzleComp->GetSocketLocation(MuzzleSocket);
            const float Pitch = FMath::FRandRange(PitchJitterMin, PitchJitterMax);

            UGameplayStatics::PlaySoundAtLocation(
                this,
                ShotSound,
                MuzzleLoc,
                ShotVolume,
                Pitch);
        }
    }
    MakeNoise(1.0f, this, GetActorLocation(), 2500.f);
}

void AShooterCharacter::ToggleFireMode()
{
    FireMode = (FireMode == EFireMode::Single) ? EFireMode::Auto : EFireMode::Single;
}

// ===== Боезапас =====

bool AShooterCharacter::TryFire()
{
    // Стрельба разрешена только в прицеле, не на спринте и не при перезарядке
    if (!bIsAiming || bIsSprinting || bIsReloading)
    {
        return false;
    }

    if (Ammo <= 0)
    {
        // Автоперезарядка при пустом магазине (резерв бесконечный)
        Reload();
        return false;
    }

    --Ammo;
    OnAmmoChanged.Broadcast();
    return true;
}

void AShooterCharacter::Reload()
{
    // Перезарядка недоступна на спринте и в прицеле
    if (bIsSprinting || bIsReloading || Ammo == MaxAmmo)
    {
        return;
    }

    bIsReloading = true;

    // === Звук перезарядки в момент старта ===
    if (ReloadSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, GetActorLocation());
    }

    GetWorldTimerManager().SetTimer(
        ReloadTimerHandle,
        this,
        &AShooterCharacter::FinishReload,
        ReloadTime,
        false);
}

void AShooterCharacter::FinishReload()
{
    Ammo = MaxAmmo;
    bIsReloading = false;
    OnAmmoChanged.Broadcast();
}

// ===== Шаги =====

void AShooterCharacter::PlayFootstep()
{
    if (bIsDead) return;

    if (FootstepSounds.Num() == 0) return;

    const int32 Index = FMath::RandRange(0, FootstepSounds.Num() - 1);
    if (USoundBase* StepSound = FootstepSounds[Index])
    {
        const float Pitch = FMath::FRandRange(0.92f, 1.08f); // лёгкая вариативность
        UGameplayStatics::PlaySoundAtLocation(
            this,
            StepSound,
            GetActorLocation(),
            FootstepVolume,
            Pitch);
    }
}

// ===== Перекрестие =====

void AShooterCharacter::SetCrosshairVisible(bool bVisible)
{
    if (CrosshairWidget)
    {
        CrosshairWidget->SetVisibility(
            bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
    }
}

// ===== Геттеры для Blueprint =====

EFireMode AShooterCharacter::GetFireMode() const
{
    return FireMode;
}

bool AShooterCharacter::IsAiming() const
{
    return bIsAiming;
}

// ===== Здоровье и смерть =====

void AShooterCharacter::ApplyDamage(float DamageAmount, const FVector& HitDirection)
{
    if (bIsDead) return;

    // --- ВРЕМЕННО: хардкод порога для теста ---
    const float TestThreshold = 1.0f;
    // -----------------------------------------

    UE_LOG(LogTemp, Warning, TEXT("[Shake] ApplyDamage called: dmg=%.1f, health=%.1f"),
        DamageAmount, Health);

    if (DamageAmount >= TestThreshold)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Shake] TRIGGERED: shaking camera"));
        TriggerDamageShake();
    }

    Health = FMath::Clamp(Health - DamageAmount, 0.0f, MaxHealth);
    OnHealthChanged.Broadcast(Health);

    if (Health <= 0.0f)
    {
        Die(HitDirection);
    }
}

float AShooterCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (bIsDead) return 0.f;

    // Направление удара: от атакующего к игроку —
    // по нему выберется анимация смерти
    FVector HitDirection = FVector::ZeroVector;
    if (DamageCauser)
    {
        HitDirection = DamageCauser->GetActorLocation() - GetActorLocation();
        HitDirection.Z = 0.f;
    }

    ApplyDamage(DamageAmount, HitDirection);
    return DamageAmount;
}

void AShooterCharacter::Die(const FVector& HitDirection)
{
    if (bIsDead) return;
    bIsDead = true;

    // Выход из прицела при смерти
    if (bIsAiming)
    {
        bIsAiming = false;
        SetCrosshairVisible(false); // перекрестие гаснет
        OnAimChanged.Broadcast();
    }

    StopFire();

    // Гасим движение первым делом — персонаж замирает на месте
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();

    // Выбор анимации по направлению удара
    FVector Dir = HitDirection.GetSafeNormal();
    if (Dir.IsZero())
    {
        Dir = GetActorForwardVector(); // смерть без удара — дефолт
    }

    UAnimMontage* Selected = nullptr;
    const float ForwardDot = FVector::DotProduct(Dir, GetActorForwardVector());
    const float RightDot = FVector::DotProduct(Dir, GetActorRightVector());

    if (ForwardDot > 0.7f) // удар в лицо — рандом из фронтальных
    {
        if (DeathMontages_Front.Num() > 0)
        {
            Selected = DeathMontages_Front[FMath::RandRange(0, DeathMontages_Front.Num() - 1)];
        }
    }
    else if (ForwardDot < -0.7f) // удар в спину
    {
        Selected = DeathMontage_Back;
    }
    else if (RightDot > 0.7f) // удар справа
    {
        Selected = DeathMontage_Right;
    }
    else if (RightDot < -0.7f) // удар слева
    {
        Selected = DeathMontage_Left;
    }
    else // диагональ — фронтальная как нейтральная
    {
        if (DeathMontages_Front.Num() > 0)
        {
            Selected = DeathMontages_Front[FMath::RandRange(0, DeathMontages_Front.Num() - 1)];
        }
    }

    if (Selected)
    {
        PlayAnimMontage(Selected);
    }

    // Сообщаем BP: смерть наступила — там показываем экран
    OnDeath();
}

bool AShooterCharacter::Heal(float Amount)
{
    if (bIsDead || Health >= MaxHealth)
    {
        return false;
    }

    Health = FMath::Min(Health + Amount, MaxHealth);
    OnHealthChanged.Broadcast(Health); // HUD обновится сам
    return true;
}

// ===== Тряска камеры при уроне =====

void AShooterCharacter::TriggerDamageShake()
{
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->PlayerCameraManager)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Shake] NO PC or CameraManager! Controller=%s"),
            *GetNameSafe(GetController()));
        return;
    }

    UCameraShakeBase* Inst = PC->PlayerCameraManager->StartCameraShake(
        UDamageCameraShake::StaticClass(),
        1.0f);

    // Диагностика: читаем ИТОГОВЫЙ поворот камеры на следующем кадре
    TWeakObjectPtr<APlayerCameraManager> CMWeak = PC->PlayerCameraManager;
    GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([CMWeak]()
        {
            if (APlayerCameraManager* CM = CMWeak.Get())
            {
                FVector CamLoc; FRotator CamRot;
                CM->GetCameraViewPoint(CamLoc, CamRot);
                UE_LOG(LogTemp, Warning, TEXT("[Shake] FINAL rot=%s"), *CamRot.ToString());
            }
        }));

    UE_LOG(LogTemp, Warning, TEXT("[Shake] started=%s (legacy)"), *GetNameSafe(Inst));
}