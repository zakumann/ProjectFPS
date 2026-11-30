// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/Pistol.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"

APistol::APistol()
{
	WeaponType = EWeaponType::Pistol;
	WeaponDisplayName = FText::FromString(TEXT("Pistol"));
	AttachSocketName = FName("PistolSocket_R");
	MuzzleSocketName = FName("Muzzle");
	LeftHandSocketName = FName("LeftHandSocket");
}

void APistol::Fire()
{
	if (bIsReloading) return;

	const float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime - LastFireTime < FireRate) return;
	LastFireTime = CurrentTime;

	if (CurrentAmmo <= 0)
	{
		if (EmptyFireSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, EmptyFireSound, GetActorLocation());
		}
		return;
	}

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
	UE_LOG(LogTemp, Log, TEXT("Pistol Fire!"));
}
