// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponTypes.generated.h"

class UAnimSequence;
class UBlendSpace;
class UAnimMontage;

/** 무기 종류 구분 열거형 (추후 Shotgun, Sniper 등 자유롭게 추가) */
UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Unarmed		UMETA(DisplayName = "Unarmed"),
	Pistol		UMETA(DisplayName = "Pistol"),
	Rifle		UMETA(DisplayName = "Rifle")
	// 추후: Shotgun, LMG
};

USTRUCT(BlueprintType)
struct PROJECTFPS_API FWeaponActionMontage
{
	GENERATED_BODY()

	/** 1인칭 팔 메시(FirstPersonArmsMesh)에서 재생할 몽타주 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> ArmsMontage = nullptr;

	/** 무기 스켈레탈 메시에서 재생할 몽타주 (슬라이드, 탄창 등. 없으면 비워둠) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> WeaponMontage = nullptr;

	/** 재생 속도 (1.0 = 원본). 재장전 시간 조절 등에 사용 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Montage", meta = (ClampMin = "0.01"))
	float PlayRate = 1.f;

	/** 시작 섹션 (NAME_None이면 처음부터). 샷건 쉘 단위 재장전 등 섹션 분할용 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Montage")
	FName StartSection = NAME_None;

	bool HasAnyMontage() const { return ArmsMontage != nullptr || WeaponMontage != nullptr; }
};

/** 무기별 애니메이션 세트 데이터 에셋 */
UCLASS(BlueprintType)
class PROJECTFPS_API UWeaponAnimData : public UDataAsset
{
	GENERATED_BODY()

public:
	/** ---- 포즈용 애니메이션 (ABP에서 사용) ---- */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Pose")
	TObjectPtr<UAnimSequence> IdleAnim = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Pose")
	TObjectPtr<UBlendSpace> WalkRunBlendSpace = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Pose")
	TObjectPtr<UAnimSequence> JumpLoopAnim = nullptr;

	/** ---- 액션 몽타주 (WeaponBase에서 사용) ---- */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Montage")
	FWeaponActionMontage FireMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Montage")
	FWeaponActionMontage ReloadMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Montage")
	FWeaponActionMontage EquipMontage;
};