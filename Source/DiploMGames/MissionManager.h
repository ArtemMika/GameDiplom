// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyBase.h"
#include "MissionManager.generated.h"

/** Фазы миссии */
UENUM(BlueprintType)
enum class EMissionPhase : uint8
{
    PowerOff,    // старт: «Найдите лифт», спавнер выключен
    PowerOn,     // лифт найден: «Запустите щиты» 0/3, спавнер активен
    Keycards,    // щиты включены: «Найдите ключ-карты» 0/2
    Finale,      // карты собраны: волна + бегите к лифту
    Evacuation,  // игрок в зоне лифта: отсчёт удержания
    Done,
    Failed
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShieldActivated, int32, Current, int32, Required);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKeycardCollected, int32, Current, int32, Required);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreChanged, int32, NewScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEvacProgress, float, SecondsHeld, float, TotalRequired);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMissionComplete);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMissionFailed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMissionTimeUpdated, float, RemainingSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionUpdated, const FString&, MissionText, const FString&, ProgressText);

class AEnemySpawner;
class AEnemySpawnPoint;

UCLASS()
class DIPLOMGAMES_API AMissionManager : public AActor
{
    GENERATED_BODY()

public:
    AMissionManager();

    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnShieldActivated  OnShieldActivated;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnKeycardCollected OnKeycardCollected;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnScoreChanged     OnScoreChanged;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnEvacProgress     OnEvacProgress;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnMissionComplete  OnMissionComplete;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnMissionFailed    OnMissionFailed;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnMissionTimeUpdated OnMissionTimeUpdated;
    UPROPERTY(BlueprintAssignable, Category = "Mission") FOnMissionUpdated   OnMissionUpdated;

    // Очки за победу в стычке (константа, в ini не выносим)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
    float ScorePerKill = 25.f;

    // Спавнеры логова — назначаются на уровне
    UPROPERTY(EditAnywhere, Category = "Mission")
    TArray<AEnemySpawner*> ZombieSpawners;

    // Размер первой волны финала (сколько зомби спавним разом)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Finale")
    int32 FinaleWaveSize = 15;

    // Радиус вокруг игрока для резервного спавна (когда точек на карте нет)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Finale")
    float FinaleSpawnRadius = 1500.f;

    // Минимальная дистанция от игрока до точки резервного спавна волны
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Finale")
    float FinaleMinSpawnDist = 300.f;

    // Класс усиленного врага для финальной волны
    // Если не назначен — волна спавнится обычными врагами из спавнера
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Finale")
    TSubclassOf<AEnemyBase> EnhancedEnemyClass;

    // Доклад об убийстве врага
    UFUNCTION(BlueprintCallable, Category = "Mission")
    void NotifyKillConfirmed(int32 Points);

    UFUNCTION(BlueprintCallable, Category = "Mission") void NotifyShieldActivated();
    UFUNCTION(BlueprintCallable, Category = "Mission") void NotifyKeycardCollected();
    UFUNCTION(BlueprintCallable, Category = "Mission") void AddScore(int32 Points);
    UFUNCTION(BlueprintCallable, Category = "Mission") void FailMission();

    /** Игрок подошёл к лифту — запуск щитов и спавнера */
    UFUNCTION(BlueprintCallable, Category = "Mission")
    void NotifyLiftDiscovered();

    /** Финальная волна: усиленный спавн + агро всех зомби */
    UFUNCTION(BlueprintCallable, Category = "Mission")
    void StartFinale();

    UFUNCTION(BlueprintPure, Category = "Mission") float GetTimeLeft() const { return TimeLeft; }
    UFUNCTION(BlueprintPure, Category = "Mission") EMissionPhase GetPhase() const { return Phase; }
    UFUNCTION(BlueprintPure, Category = "Mission") int32 GetScore() const { return Score; }

    UFUNCTION(BlueprintCallable, Category = "Mission") void NotifyEvacEnter(AActor* Who);
    UFUNCTION(BlueprintCallable, Category = "Mission") void NotifyEvacExit(AActor* Who);

    UFUNCTION(BlueprintPure, Category = "Mission") float GetEvacProgress() const
    {
        return EvacHoldTime > 0.f ? EvacHoldProgress / EvacHoldTime : 0.f;
    }

    // Поиск менеджера из любого актора (в том числе из блюпринтов)
    UFUNCTION(BlueprintPure, Category = "Mission", meta = (WorldContext = "WorldContext"))
    static AMissionManager* Get(const UObject* WorldContext);

protected:
    virtual void BeginPlay() override;

private:
    void CompleteMission();
    void UpdateMissionText();
    void SetSpawnersActive(bool bActive);

    // Спавн первой массовой волны финала: по точкам на уровне
    void SpawnFinaleWave();

    // Резервный спавн волны вокруг игрока (когда на карте нет точек спавна)
    void SpawnFinaleWaveAroundPlayer(APawn* Player);

    EMissionPhase Phase = EMissionPhase::PowerOff;
    int32 ShieldsActivated = 0;
    int32 KeycardsCollected = 0;
    int32 Score = 0;
    float EvacHoldProgress = 0.f;

    // Цели и очки — константы (в ini не выносим, ТЗ этого не требует)
    int32 ShieldsRequired = 3;
    int32 KeycardsRequired = 2;
    float ScorePerShield = 100.f;
    float ScorePerKeycard = 50.f;

    // Тайминги — из ini [Mission]
    float EvacHoldTime = 15.f;

    FTimerHandle EvacTimerHandle;
    bool bPlayerInEvacZone = false;

    void TickEvacHold();

    // Таймер миссии — из ini [Mission]
    float TimeLimit = 300.f;
    float TimeLeft = 0.f;
    FTimerHandle MissionTimerHandle;

    void TickMissionTimer();
};