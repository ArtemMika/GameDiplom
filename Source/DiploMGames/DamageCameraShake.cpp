#include "DamageCameraShake.h"
#include "GameplayConfig.h"
#include "Shakes/PerlinNoiseCameraShakePattern.h"

UDamageCameraShake::UDamageCameraShake()
{
    // Тестовая тряска: масштаб вызова 10, поэтому амплитуды такие большие
    OscillationDuration = 0.35f;
    OscillationBlendInTime = 0.02f;
    OscillationBlendOutTime = 0.15f;

    // Вращение — основа тряски при уроне
    RotOscillation.Pitch.Amplitude = 3.0f;   // было 10.0f
    RotOscillation.Yaw.Amplitude = 3.0f;   // было 10.0f
    RotOscillation.Roll.Amplitude = 1.5f;   // было 5.0f

    // Чуть ускоряем частоту, чтобы тряска ощущалась резкой, как от удара
    RotOscillation.Pitch.Frequency = 6.0f;   // было 4.0f
    RotOscillation.Yaw.Frequency = 6.0f;   // было 4.0f
    RotOscillation.Roll.Frequency = 6.0f;   // было 4.0f
}