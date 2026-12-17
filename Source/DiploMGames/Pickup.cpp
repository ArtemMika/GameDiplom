// Fill out your copyright notice in the Description page of Project Settings.

#include "Pickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ShooterCharacter.h"

APickup::APickup()
{
    PrimaryActorTick.bCanEverTick = false;

    Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
    Sphere->InitSphereRadius(60.0f);
    Sphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    RootComponent = Sphere;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(Sphere);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APickup::BeginPlay()
{
    Super::BeginPlay();

    Sphere->OnComponentBeginOverlap.AddDynamic(this, &APickup::OnOverlap);
}

void APickup::OnOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    AShooterCharacter* Character = Cast<AShooterCharacter>(OtherActor);
    if (Character == nullptr)
    {
        return;
    }

    // Подбор сработал — прячем предмет и, если настроено, планируем респавн
    if (OnPickup(Character))
    {
        SetActorHiddenInGame(true);
        Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        if (RespawnTime > 0.0f)
        {
            GetWorldTimerManager().SetTimer(
                RespawnTimerHandle, this, &APickup::Respawn, RespawnTime, false);
        }
        else
        {
            Destroy();
        }
    }
}

void APickup::Respawn()
{
    SetActorHiddenInGame(false);
    Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}