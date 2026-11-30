// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapon/WeaponBase.h"
#include "Rifle.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTFPS_API ARifle : public AWeaponBase
{
	GENERATED_BODY()
public:
	ARifle();

	virtual void StartFire() override;
	virtual void StopFire() override;
	virtual void Fire() override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Stats")
	float FireRate = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Stats")
	float Damage = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Stats")
	float MaxRange = 8000.f;

private:
	FTimerHandle AutoFireTimerHandle;
	float LastFireTime = -10.f;
};
