#pragma once
#include "CoreMinimal.h"

namespace ShooterConfig
{
    constexpr const TCHAR* Section = TEXT("ShooterGameplay");

    inline float GetFloat(const FString& Key, float DefaultValue = 0.f)
    {
        float Value = DefaultValue;
        GConfig->GetFloat(Section, *Key, Value, GGameIni);
        return Value;
    }

    inline int32 GetInt(const FString& Key, int32 DefaultValue = 0)
    {
        int32 Value = DefaultValue;
        GConfig->GetInt(Section, *Key, Value, GGameIni);
        return Value;
    }
}
