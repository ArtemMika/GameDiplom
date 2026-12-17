#pragma once

#include "CoreMinimal.h"
#include "EnemyBase.h"
#include "EnhancedEnemy.generated.h"

UCLASS()
class DIPLOMGAMES_API AEnhancedEnemy : public AEnemyBase
{
    GENERATED_BODY()

public:
    AEnhancedEnemy();

protected:
    virtual void BeginPlay() override;
};