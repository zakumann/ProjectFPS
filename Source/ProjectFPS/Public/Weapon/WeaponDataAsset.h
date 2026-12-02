// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Weapon/WeaponTypes.h"
#include "WeaponDataAsset.generated.h"

class AWeaponBase;
class USkeletalMesh;
class UAnimMontage;
class USoundBase;


UCLASS(BlueprintType)
class PROJECTFPS_API UWeaponDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---------------- Info
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Info")
	FText WeaponName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Info")
	EWeaponType WeaponType = EWeaponType::AssaultRifle;

	// ---------------- Slot
	/** 배정될 슬롯 번호 (0 ~ WeaponConst::NumSlots-1) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Slot", meta = (ClampMin = "0", ClampMax = "3"))
	int32 TargetSlotIndex = 0;

	// ---------------- Visual
	/** 스폰할 무기 액터 클래스. 비워두면 AWeaponBase 가 사용된다. (특수 무기는 서브클래스로 확장) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TSubclassOf<AWeaponBase> WeaponClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<USkeletalMesh> WeaponMesh;

	/** 1인칭 팔(Mesh1P)에 부착할 소켓 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
	FName AttachSocketName = TEXT("WeaponSocket");

	// ---------------- Animation / Audio
	/** 발사 시 1인칭 팔(Mesh1P)에서 재생할 몽타주 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> FireMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> FireSound;

	// ---------------- Combat
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	EFireMode FireMode = EFireMode::Single;

	/** 펠릿(탄 1발) 당 데미지. 산탄총은 PelletCount 만큼 곱해져 들어간다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float Damage = 20.0f;

	/** 발사 간격(초). 0 이하이면 타이머가 동작하지 않으므로 반드시 양수여야 한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.01", Units = "s"))
	float FireInterval = 0.2f;

	/** 트레이스 최대 거리 (cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1.0", Units = "cm"))
	float Range = 10000.0f;

	/** 탄창 크기 (재장전 시스템 도입 전까지는 총 탄약으로 사용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1"))
	int32 MaxAmmo = 30;

	/** 1회 발사 시 동시에 나가는 탄 수 (소총류 = 1, 산탄총 = 8 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1"))
	int32 PelletCount = 1;

	/** 탄퍼짐 반각(도). 0이면 정확히 조준 방향으로 발사 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", ClampMax = "45.0", Units = "Degrees"))
	float SpreadAngle = 0.0f;
};
