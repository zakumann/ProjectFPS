// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/FPSCharacter.h"
#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Weapon/WeaponManagerComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

// Sets default values
AFPSCharacter::AFPSCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>("FirstPersonCamera");
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(0.f, 0.f, DefaultEyeHeight));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;	// Mouse rotation

	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>("FirstPersonArmsMesh");
	Mesh1P->SetupAttachment(FirstPersonCameraComponent);
	Mesh1P->SetOnlyOwnerSee(true);           // 본인(플레이어) 화면에만 렌더링
	Mesh1P->bCastDynamicShadow = false;      // 1인칭 팔의 어색한 그림자 제거
	Mesh1P->CastShadow = false;
	Mesh1P->SetCollisionEnabled(ECollisionEnabled::NoCollision); // 벽 뚫림/밀림 방지
	// 카메라 기준 기본 위치/회전 오프셋 (에디터 뷰포트에서 사용하는 팔 에셋에 맞춰 미세 조정)
	Mesh1P->SetRelativeLocation(FVector(0.f, 0.f, -155.f));
	Mesh1P->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	WeaponManager = CreateDefaultSubobject<UWeaponManagerComponent>("WeaponManager");

	GetMesh()->SetVisibility(false);
	GetMesh()->SetHiddenInGame(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GetCharacterMovement()->MaxWalkSpeed = DefaultSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->bCanWalkOffLedgesWhenCrouching = true; // Can fall ledge even doing Crouching
	GetCharacterMovement()->SetCrouchedHalfHeight(48.f);
}

void AFPSCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// BeginPlay 시점엔 Controller 가 아직 없을 수 있으므로(특히 리스폰) 여기서 등록한다
	if (const APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (FirstPersonMappingContext)
			{
				Subsystem->AddMappingContext(FirstPersonMappingContext, 0);
			}
		}
	}
}


// Called when the game starts or when spawned
void AFPSCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 무기 슬롯 초기화 + 기본 무기 지급 + 자동 장착은 WeaponManager 가 처리
	WeaponManager->Initialize(Mesh1P);
}

// Called every frame
void AFPSCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (FirstPersonCameraComponent)
	{
		const float TargetZ = bIsCrouched ? CrouchEyeHeight : DefaultEyeHeight;
		FVector CurrentLocation = FirstPersonCameraComponent->GetRelativeLocation();

		if (!FMath::IsNearlyEqual(CurrentLocation.Z, TargetZ, 0.01f))
		{
			CurrentLocation.Z = FMath::FInterpTo(CurrentLocation.Z, TargetZ, DeltaTime, CrouchInterpSpeed);
			FirstPersonCameraComponent->SetRelativeLocation(CurrentLocation);
		}
	}
}

// Called to bind functionality to input
void AFPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Move
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFPSCharacter::Move);
		// Look
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFPSCharacter::Look);
		// Jump
		EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		// Sprint
		EIC->BindAction(SprintAction, ETriggerEvent::Started, this, &AFPSCharacter::StartSprint);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &AFPSCharacter::StopSprint);
		// Crouch
		EIC->BindAction(CrouchAction, ETriggerEvent::Started, this, &AFPSCharacter::ToggleCrouch);

		// Fire
		EIC->BindAction(FireAction, ETriggerEvent::Started, this, &AFPSCharacter::OnFireStarted);
		EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &AFPSCharacter::OnFireCompleted);

		// Equip Slots
		if (Slot1Action) EIC->BindAction(Slot1Action, ETriggerEvent::Started, this, &AFPSCharacter::OnSelectSlot1);
		if (Slot2Action) EIC->BindAction(Slot2Action, ETriggerEvent::Started, this, &AFPSCharacter::OnSelectSlot2);
		if (Slot3Action) EIC->BindAction(Slot3Action, ETriggerEvent::Started, this, &AFPSCharacter::OnSelectSlot3);
		if (Slot4Action) EIC->BindAction(Slot4Action, ETriggerEvent::Started, this, &AFPSCharacter::OnSelectSlot4);
	}
}

void AFPSCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AFPSCharacter::Look(const FInputActionValue & Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AFPSCharacter::StartSprint()
{
	if (bIsCrouched) return;

	bIsSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}
void AFPSCharacter::StopSprint()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = DefaultSpeed;
}
void AFPSCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		StopSprint();
		Crouch();
	}
	
}

void AFPSCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	FVector Loc = FirstPersonCameraComponent->GetRelativeLocation();
	Loc.Z += HalfHeightAdjust;   // 캡슐이 내려간 만큼 상쇄 → Tick 보간이 연속적으로 이어짐
	FirstPersonCameraComponent->SetRelativeLocation(Loc);
}
void AFPSCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	FVector Loc = FirstPersonCameraComponent->GetRelativeLocation();
	Loc.Z -= HalfHeightAdjust;
	FirstPersonCameraComponent->SetRelativeLocation(Loc);
}

// ============== Weapon (WeaponManager 위임)

AWeaponBase* AFPSCharacter::GetCurrentWeapon() const
{
	return WeaponManager ? WeaponManager->GetCurrentWeapon() : nullptr;
}

void AFPSCharacter::GiveWeaponFromData(UWeaponDataAsset* NewWeaponData)
{
	if (WeaponManager)
	{
		WeaponManager->GiveWeapon(NewWeaponData);
	}
}

void AFPSCharacter::EquipSlot(int32 SlotIndex)
{
	if (WeaponManager)
	{
		WeaponManager->EquipSlot(SlotIndex);
	}
}

void AFPSCharacter::OnFireStarted()
{
	// Stop running when start fire
	if (bIsSprinting)
	{
		StopSprint();
	}

	if (WeaponManager)
	{
		WeaponManager->StartFire();
	}
}

void AFPSCharacter::OnFireCompleted()
{
	if (WeaponManager)
	{
		WeaponManager->StopFire();
	}
}