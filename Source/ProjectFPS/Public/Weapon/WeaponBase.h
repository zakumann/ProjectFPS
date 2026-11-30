// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/InteractableInterface.h"
#include "Weapon/WeaponTypes.h"
#include "WeaponBase.generated.h"

class USkeletalMeshComponent;
class UParticleSystem;
class USoundBase;
class AFPSCharacter;

UCLASS()
class PROJECTFPS_API AWeaponBase : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();

	/** IInteractableInterface */
	virtual void Interact_Implementation(AFPSCharacter* Interactor) override;
	virtual FText GetInteractPromptText_Implementation() const override;

	/** Weapon attach, dettach, slot activate*/
	virtual void EquipToCharacter(AFPSCharacter* NewOwnerCharacter);
	virtual void DropWeapon();
	virtual void SetWeaponActive(bool bActive);

	/** Fire/ Reload interface */
	virtual void StartFire();
	virtual void StopFire();
	virtual void Fire();
	virtual void Reload();
	virtual void CancelReload();

	/** Getter functions */

	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }
	FORCEINLINE FName GetAttachSocketName() const { return AttachSocketName; }
	FORCEINLINE FName GetLeftHandSocketName() const { return LeftHandSocketName; }
	FORCEINLINE EWeaponType GetWeaponType() const { return WeaponType; }
	FORCEINLINE UWeaponAnimData* GetWeaponAnimData() const { return WeaponAnimData; }

	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	bool IsReloading() const { return bIsReloading; }

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	bool IsEquipping() const { return bIsEquipping; }

	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetCurrentAmmo() const { return CurrentAmmo; }

	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetMaxMagazineAmmo() const { return MaxMagazineAmmo; }

	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetReserveAmmo() const { return ReserveAmmo; }

protected:
	virtual void BeginPlay() override;
	virtual void FinishReload();
	virtual void FinishEquip();

	void SetWeaponState(bool bEquipped);
	bool PerformLineTrace(float Range, FHitResult& OutHit, FVector& OutShotDirection);
	void PlayFireEffects(const FHitResult& HitResult, bool bHit);

	/** 장착 몽타주 시작/취소 */
	void StartEquip();
	void CancelEquip();

	/**
	 * 데이터에 정의된 액션 몽타주(팔 + 무기)를 재생하고, 재생 시간(초)을 반환한다.
	 * 재생할 몽타주가 없으면 0을 반환한다.
	 */
	float PlayActionMontage(const FWeaponActionMontage& Action);

	/** 재생 중인 액션 몽타주를 중단한다 (무기 교체/드롭 시 호출) */
	void StopActionMontage(const FWeaponActionMontage& Action, float BlendOutTime = 0.1f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|UI")
	FText WeaponDisplayName = FText::FromString(TEXT("Weapon"));

	/** 소켓 설정 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName AttachSocketName = FName("WeaponSocket_R");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName MuzzleSocketName = FName("Muzzle");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName LeftHandSocketName = FName("LeftHandSocket");

	/** 애니메이션 및 타입 설정 (포즈 + Fire/Reload/Equip 몽타주는 모두 이 데이터 에셋에서 읽는다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	EWeaponType WeaponType = EWeaponType::Unarmed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UWeaponAnimData> WeaponAnimData;

	/** 이펙트 및 사운드 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Effects")
	TObjectPtr<UParticleSystem> MuzzleFlashEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Effects")
	TObjectPtr<UParticleSystem> ImpactEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Effects")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Effects")
	TObjectPtr<USoundBase> EmptyFireSound;

	/** 탄약 설정 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Ammo")
	int32 MaxMagazineAmmo = 15;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category = "Weapon|Ammo")
	int32 CurrentAmmo = 15;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Ammo")
	int32 ReserveAmmo = 60;

	/** 재장전 몽타주가 없을 때 사용하는 대체 시간 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Ammo")
	float ReloadDuration = 1.8f;

	/** 장착 몽타주가 없을 때 사용하는 대체 잠금 시간 (0이면 즉시 사용 가능) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Weapon|Animation")
	float EquipDuration = 0.f;

	bool bIsEquipped = false;
	bool bIsReloading = false;
	bool bIsEquipping = false;
	FTimerHandle ReloadTimerHandle;
	FTimerHandle EquipTimerHandle;
};
