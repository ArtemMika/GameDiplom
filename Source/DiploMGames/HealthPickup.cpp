// Fill out your copyright notice in the Description page of Project Settings.

#include "HealthPickup.h"
#include "ShooterCharacter.h"

bool AHealthPickup::OnPickup(AShooterCharacter* Character)
{
    // Логика «нужно ли подбирать» живёт у персонажа:
    // если мёртв или здоров — пикап не тратим
    return Character->Heal(HealAmount);
}