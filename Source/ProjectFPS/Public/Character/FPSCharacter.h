// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FPSCharacter.generated.h"

class UInputMappingContext;
class UInputAction;
class UCameraComponent;
class USkeletalMeshComponent;
class AWeaponBase;
class UWeaponDataAsset;
class UWeaponManagerComponent;
struct FInputActionValue;

UCLASS()
class PROJECTFPS_API AFPSCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AFPSCharacter();

	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSprinting() const { return bIsSprinting; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	USkeletalMeshComponent* GetMesh1P() const { return Mesh1P; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	UWeaponManagerComponent* GetWeaponManager() const { return WeaponManager; }

	/** AnimInstance 등에서 현재 무기 정보를 읽기 위한 편의 Getter (WeaponManager 에 위임) */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	AWeaponBase* GetCurrentWeapon() const;

	/** WeaponManager 에 위임하는 편의 함수 */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void GiveWeaponFromData(UWeaponDataAsset* NewWeaponData);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void EquipSlot(int32 SlotIndex);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** 컨트롤러가 바뀔 때(리스폰 포함) 입력 매핑 컨텍스트를 등록 */
	virtual void NotifyControllerChanged() override;

	// ============== Components
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCameraComponent;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Mesh")
	TObjectPtr<USkeletalMeshComponent> Mesh1P;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponManagerComponent> WeaponManager;

	// ============== Enhanced Input
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputMappingContext> FirstPersonMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> SprintAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> Slot1Action;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> Slot2Action;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> Slot3Action;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EnhancedInput")
	TObjectPtr<UInputAction> Slot4Action;

	// ============== Move Speed
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float DefaultSpeed = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float SprintSpeed = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float CrouchSpeed = 300.f;

	/** Crouch Camera Interp*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Crouch")
	float DefaultEyeHeight = 64.0f; // When stand(Default)

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Crouch")
	float CrouchEyeHeight = 32.0f; // When crouch

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|Crouch")
	float CrouchInterpSpeed = 10.0f; // Smooth camera movement

	bool bIsSprinting = false;

	/** Move and Handler*/
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();

	/** Fire and Slots */
	void OnFireStarted();
	void OnFireCompleted();
	void OnSelectSlot1() { EquipSlot(0); }
	void OnSelectSlot2() { EquipSlot(1); }
	void OnSelectSlot3() { EquipSlot(2); }
	void OnSelectSlot4() { EquipSlot(3); }
};
