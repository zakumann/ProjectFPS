// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Weapon/WeaponDataAsset.h"
#include "WeaponBase.generated.h"

class USkeletalMeshComponent;
class UWeaponDataAsset;
class AController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAmmoChanged, int32, CurrentAmmo, int32, MaxAmmo);

UCLASS()
class PROJECTFPS_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();

	/** 스폰 직후(FinishSpawning 이전) 한 번 호출. SpawnActorDeferred 와 함께 사용한다. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void InitializeWeapon(UWeaponDataAsset* InData);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StartFire();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StopFire();

	/** 장착 상태 변경. 해제 시 숨김 + 사격 중지 */
	void SetEquipped(bool bInEquipped);

	UFUNCTION(BlueprintPure, Category = "Weapon")
	UWeaponDataAsset* GetWeaponData() const { return WeaponData; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetCurrentAmmo() const { return CurrentAmmo; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	USkeletalMeshComponent* GetMeshComp() const { return MeshComp; }

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnAmmoChanged OnAmmoChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> MeshComp;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UWeaponDataAsset> WeaponData;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	int32 CurrentAmmo = 0;

	/** 사격 트레이스 채널. 전용 채널(Weapon)을 만들었다면 여기서 교체 */
	UPROPERTY(EditDefaultsOnly, Category = "Trace")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** 디버그 라인/구 표시 (ENABLE_DRAW_DEBUG 빌드에서만 동작) */
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDrawDebugTrace = true;

	void HandleFire();
	void FireShot();
	void PerformLineTrace(const FVector& StartLocation, const FVector& ShotDirection, AController* InstigatorController);
	void PlayFireEffects();

private:
	FTimerHandle FireTimerHandle;
	float LastFireTime = -1000.0f;
	bool bIsEquipped = false;
};
