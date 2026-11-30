// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/Rifle.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"

ARifle::ARifle()
{
	WeaponType = EWeaponType::Rifle;
	WeaponDisplayName = FText::FromString(TEXT("Rifle"));
	AttachSocketName = FName("WeaponSocket_R");
	MuzzleSocketName = FName("Muzzle");
	LeftHandSocketName = FName("LeftHandSocket");

	MaxMagazineAmmo = 30;
	CurrentAmmo = 30;
	ReserveAmmo = 120;
}

void ARifle::StartFire()
{
	const float FirstDelay = FMath::Max(LastFireTime + FireRate - GetWorld()->GetTimeSeconds(), 0.0f);
	GetWorldTimerManager().SetTimer(AutoFireTimerHandle, this, &ARifle::Fire, FireRate, true, FirstDelay);
}

void ARifle::StopFire()
{
	GetWorldTimerManager().ClearTimer(AutoFireTimerHandle);
}

void ARifle::Fire()
{
	if (bIsReloading)
	{
		StopFire();
		return;
	}

	if (CurrentAmmo <= 0)
	{
		if (EmptyFireSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, EmptyFireSound, GetActorLocation());
		}
		StopFire();
		return;
	}

	LastFireTime = GetWorld()->GetTimeSeconds();
	CurrentAmmo--;

	FHitResult HitResult;
	FVector ShotDirection;
	bool bHit = PerformLineTrace(MaxRange, HitResult, ShotDirection);

	if (bHit && HitResult.GetActor())
	{
		APawn* OwnerPawn = Cast<APawn>(GetOwner());
		AController* InstigatorController = OwnerPawn ? OwnerPawn->GetController() : nullptr;

		UGameplayStatics::ApplyPointDamage(
			HitResult.GetActor(),
			Damage,
			ShotDirection,
			HitResult,
			InstigatorController,
			this,
			UDamageType::StaticClass()
		);
	}

	PlayFireEffects(HitResult, bHit);
}

