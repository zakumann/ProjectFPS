// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponManagerComponent.generated.h"

class AWeaponBase;
class UWeaponDataAsset;
class USkeletalMeshComponent;

/** 장착 무기가 바뀔 때 (HUD / UI 갱신용) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWeaponChanged, AWeaponBase*, NewWeapon, int32, SlotIndex);

UCLASS( ClassGroup=(Weapon), meta=(BlueprintSpawnableComponent) )
class PROJECTFPS_API UWeaponManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UWeaponManagerComponent();
	/**
	 * 캐릭터 BeginPlay 에서 한 번 호출. 슬롯을 만들고 DefaultWeapons 를 지급한 뒤
	 * 가장 먼저 유효한 슬롯을 자동 장착한다.
	 * @param InAttachParent 무기를 부착할 메시 (1인칭 팔 Mesh1P)
	 */
	void Initialize(USkeletalMeshComponent* InAttachParent);

	/** 무기 지급. 같은 슬롯에 무기가 있으면 교체한다. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool GiveWeapon(UWeaponDataAsset* WeaponData);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool EquipSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StartFire();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StopFire();

	UFUNCTION(BlueprintPure, Category = "Weapon")
	AWeaponBase* GetCurrentWeapon() const { return CurrentWeapon; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetCurrentSlotIndex() const { return CurrentSlotIndex; }

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnWeaponChanged OnWeaponChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 게임 시작 시 지급할 무기 목록 */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TArray<TObjectPtr<UWeaponDataAsset>> DefaultWeapons;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon")
	TArray<TObjectPtr<AWeaponBase>> WeaponSlots;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<AWeaponBase> CurrentWeapon;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> AttachParent;

	int32 CurrentSlotIndex = INDEX_NONE;
	bool bInitialized = false;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
