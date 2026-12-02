// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponTypes.generated.h"

namespace WeaponConst
{
	/**
	 * 무기 슬롯 개수.
	 * WeaponDataAsset::TargetSlotIndex 의 ClampMax(= NumSlots - 1) 메타값과 함께 수정할 것.
	 */
	constexpr int32 NumSlots = 4;
}

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Pistol = 0 UMETA(DisplayName = "Pistol"),
	Shotgun = 1 UMETA(DisplayName = "Shotgun"),
	SMG = 2 UMETA(DisplayName = "SMG"),
	AssaultRifle = 3 UMETA(DisplayName = "AssaultRifle")
};

/** 발사 "방식". 산탄 여부는 PelletCount / SpreadAngle 로 표현한다. */
UENUM(BlueprintType)
enum class EFireMode : uint8
{
	Single = 0 UMETA(DisplayName = "Single (Semi-Auto)"),
	Auto = 1 UMETA(DisplayName = "Auto")
};

/**
 * 
 */
class PROJECTFPS_API WeaponTypes
{

};
