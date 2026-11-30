// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponBase.h"
#include "Character/FPSCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
}

void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();

	CurrentAmmo = MaxMagazineAmmo;

	if (!GetOwner())
	{
		SetWeaponState(false);
	}
}

void AWeaponBase::Interact_Implementation(AFPSCharacter* Interactor)
{
	if (!Interactor || bIsEquipped) return;
	Interactor->EquipWeapon(this);
}
FText AWeaponBase::GetInteractPromptText_Implementation() const
{
	return FText::Format(FText::FromString(TEXT("[E] {0} Pickup")), WeaponDisplayName);
}

void AWeaponBase::SetWeaponState(bool bEquipped)
{
	bIsEquipped = bEquipped;

	if (bIsEquipped)
	{
		WeaponMesh->SetSimulatePhysics(false);
		WeaponMesh->SetEnableGravity(false);
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WeaponMesh->SetCastShadow(false);
	}
	else
	{
		WeaponMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		WeaponMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		WeaponMesh->SetSimulatePhysics(true);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCastShadow(true);
	}
}

void AWeaponBase::EquipToCharacter(AFPSCharacter* NewOwnerCharacter)
{
	if (!NewOwnerCharacter || !NewOwnerCharacter->GetMesh1P()) return;

	SetOwner(NewOwnerCharacter);
	SetInstigator(NewOwnerCharacter);
	SetWeaponState(true);

	FAttachmentTransformRules AttachRules(EAttachmentRule::SnapToTarget, true);
	AttachToComponent(NewOwnerCharacter->GetMesh1P(), AttachRules, AttachSocketName);
}

void AWeaponBase::DropWeapon()
{
	// 주의: 몽타주 중단은 Owner가 살아 있을 때(SetOwner(nullptr) 이전)에 해야 한다.
	StopFire();
	CancelReload();
	CancelEquip();
	SetActorHiddenInGame(false);

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetOwner(nullptr);
	SetInstigator(nullptr);
	SetWeaponState(false);

	if (WeaponMesh)
	{
		WeaponMesh->AddImpulse(GetActorForwardVector() * 200.f, NAME_None, true);
	}
}

void AWeaponBase::SetWeaponActive(bool bActive)
{
	SetActorHiddenInGame(!bActive);

	if (bActive)
	{
		StartEquip();
	}
	else
	{
		StopFire();
		CancelReload();
		CancelEquip();
	}
}

void AWeaponBase::StartFire()
{
	Fire();
}

void AWeaponBase::StopFire()
{}

void AWeaponBase::Fire()
{}



float AWeaponBase::PlayActionMontage(const FWeaponActionMontage& Action)
{
	float Duration = 0.f;
	const float Rate = FMath::Max(Action.PlayRate, 0.01f);

	// 1) 1인칭 팔 몽타주
	if (Action.ArmsMontage)
	{
		if (AFPSCharacter* OwnerChar = Cast<AFPSCharacter>(GetOwner()))
		{
			if (USkeletalMeshComponent* ArmsMesh = OwnerChar->GetMesh1P())
			{
				if (UAnimInstance* ArmsAnim = ArmsMesh->GetAnimInstance())
				{
					// Montage_Play의 반환값은 PlayRate가 적용되지 않은 원본 길이이므로 직접 나눈다.
					const float Length = ArmsAnim->Montage_Play(Action.ArmsMontage, Rate);
					if (Length > 0.f)
					{
						Duration = Length / Rate;
						if (!Action.StartSection.IsNone())
						{
							ArmsAnim->Montage_JumpToSection(Action.StartSection, Action.ArmsMontage);
						}
					}
				}
			}
		}
	}

	// 2) 무기 자체 몽타주 (WeaponMesh에 AnimInstance가 있어야 재생됨)
	if (Action.WeaponMontage && WeaponMesh)
	{
		if (UAnimInstance* WeaponAnim = WeaponMesh->GetAnimInstance())
		{
			const float Length = WeaponAnim->Montage_Play(Action.WeaponMontage, Rate);
			if (Length > 0.f)
			{
				if (!Action.StartSection.IsNone())
				{
					WeaponAnim->Montage_JumpToSection(Action.StartSection, Action.WeaponMontage);
				}
				// 팔 몽타주가 없을 때만 무기 몽타주 길이를 기준 시간으로 사용
				if (Duration <= 0.f)
				{
					Duration = Length / Rate;
				}
			}
		}
	}

	return Duration;
}

void AWeaponBase::StopActionMontage(const FWeaponActionMontage& Action, float BlendOutTime)
{
	if (Action.ArmsMontage)
	{
		if (AFPSCharacter* OwnerChar = Cast<AFPSCharacter>(GetOwner()))
		{
			if (USkeletalMeshComponent* ArmsMesh = OwnerChar->GetMesh1P())
			{
				if (UAnimInstance* ArmsAnim = ArmsMesh->GetAnimInstance())
				{
					ArmsAnim->Montage_Stop(BlendOutTime, Action.ArmsMontage);
				}
			}
		}
	}

	if (Action.WeaponMontage && WeaponMesh)
	{
		if (UAnimInstance* WeaponAnim = WeaponMesh->GetAnimInstance())
		{
			WeaponAnim->Montage_Stop(BlendOutTime, Action.WeaponMontage);
		}
	}
}

/** --------------------------------- Equip */
void AWeaponBase::StartEquip()
{
	CancelEquip();

	float Duration = EquipDuration;
	if (WeaponAnimData)
	{
		const float MontageDuration = PlayActionMontage(WeaponAnimData->EquipMontage);
		if (MontageDuration > 0.f)
		{
			Duration = MontageDuration;
		}
	}

	if (Duration > 0.f)
	{
		bIsEquipping = true;
		GetWorldTimerManager().SetTimer(EquipTimerHandle, this, &AWeaponBase::FinishEquip, Duration, false);
	}
}

void AWeaponBase::CancelEquip()
{
	if (bIsEquipping)
	{
		GetWorldTimerManager().ClearTimer(EquipTimerHandle);
		bIsEquipping = false;
	}

	if (WeaponAnimData)
	{
		StopActionMontage(WeaponAnimData->EquipMontage);
	}
}

void AWeaponBase::FinishEquip()
{
	bIsEquipping = false;
}

void AWeaponBase::Reload()
{
	if (!bIsEquipped || bIsReloading || bIsEquipping || CurrentAmmo >= MaxMagazineAmmo || ReserveAmmo <= 0)
	{
		return;
	}

	StopFire();
	bIsReloading = true;

	float Duration = 0.f;
	if (WeaponAnimData)
	{
		Duration = PlayActionMontage(WeaponAnimData->ReloadMontage);
	}
	if (Duration <= 0.f)
	{
		Duration = ReloadDuration;
	}

	GetWorldTimerManager().SetTimer(ReloadTimerHandle, this, &AWeaponBase::FinishReload, Duration, false);
}

void AWeaponBase::CancelReload()
{
	if (bIsReloading)
	{
		GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
		bIsReloading = false;

		// 무기 교체/드롭 시 몽타주가 계속 재생되는 문제 방지
		if (WeaponAnimData)
		{
			StopActionMontage(WeaponAnimData->ReloadMontage);
		}
	}
}

void AWeaponBase::FinishReload()
{
	bIsReloading = false;

	const int32 NeededAmmo = MaxMagazineAmmo - CurrentAmmo;
	const int32 AmmoToReload = FMath::Min(NeededAmmo, ReserveAmmo);

	CurrentAmmo += AmmoToReload;
	ReserveAmmo -= AmmoToReload;
}
/** ------------------Shoot */
bool AWeaponBase::PerformLineTrace(float Range, FHitResult& OutHit, FVector& OutShotDirection)
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn) return false;

	AController* OwnerController = OwnerPawn->GetController();
	if (!OwnerController) return false;

	FVector EyeLocation;
	FRotator EyeRotation;
	OwnerController->GetPlayerViewPoint(EyeLocation, EyeRotation);

	OutShotDirection = EyeRotation.Vector();
	FVector TraceEnd = EyeLocation + (OutShotDirection * Range);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(OwnerPawn);
	QueryParams.bTraceComplex = true;

	return GetWorld()->LineTraceSingleByChannel(
		OutHit,
		EyeLocation,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);
}

void AWeaponBase::PlayFireEffects(const FHitResult& HitResult, bool bHit)
{
	if (MuzzleFlashEffect && WeaponMesh)
	{
		UGameplayStatics::SpawnEmitterAttached(MuzzleFlashEffect, WeaponMesh, MuzzleSocketName);
	}

	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}

	if (bHit && ImpactEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(),
			ImpactEffect,
			HitResult.ImpactPoint,
			HitResult.ImpactNormal.Rotation()
		);
	}
}