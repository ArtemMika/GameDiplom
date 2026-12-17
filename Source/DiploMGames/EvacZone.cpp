// Fill out your copyright notice in the Description page of Project Settings.

#include "EvacZone.h"
#include "Components/BoxComponent.h"
#include "MissionManager.h"
#include "ShooterCharacter.h"

AEvacZone::AEvacZone()
{
    PrimaryActorTick.bCanEverTick = false;

    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
    RootComponent = Trigger;
    Trigger->SetBoxExtent(FVector(150.f, 150.f, 120.f));
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AEvacZone::BeginPlay()
{
    Super::BeginPlay();

    Trigger->OnComponentBeginOverlap.AddDynamic(this, &AEvacZone::OnOverlapBegin);
    Trigger->OnComponentEndOverlap.AddDynamic(this, &AEvacZone::OnOverlapEnd);
}

void AEvacZone::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    if (!OtherActor || !OtherActor->IsA(AShooterCharacter::StaticClass())) return;

    if (AMissionManager* Manager = AMissionManager::Get(this))
    {
        Manager->NotifyEvacEnter(OtherActor);
    }
}

void AEvacZone::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    if (!OtherActor || !OtherActor->IsA(AShooterCharacter::StaticClass())) return;

    if (AMissionManager* Manager = AMissionManager::Get(this))
    {
        Manager->NotifyEvacExit(OtherActor);
    }
}