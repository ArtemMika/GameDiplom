#pragma once

#include "CoreMinimal.h"
#include "Shakes/LegacyCameraShake.h"
#include "DamageCameraShake.generated.h"

UCLASS()
class DIPLOMGAMES_API UDamageCameraShake : public ULegacyCameraShake
{
    GENERATED_BODY()

public:
    UDamageCameraShake();
};