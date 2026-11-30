// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/FPSCharacter.h"
#include "Interface/InteractableInterface.h"
#include "Weapon/WeaponBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Controller.h"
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

	GetMesh()->SetVisibility(false);
	GetMesh()->SetHiddenInGame(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GetCharacterMovement()->MaxWalkSpeed = DefaultSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->bCanWalkOffLedgesWhenCrouching = true; // Can fall ledge even doing Crouching
	GetCharacterMovement()->SetCrouchedHalfHeight(48.f);
}

// Called when the game starts or when spawned
void AFPSCharacter::BeginPlay()
{
	Super::BeginPlay();

	// EnhancedInput -> Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (FirstPersonMappingContext)
			{
				Subsystem->AddMappingContext(FirstPersonMappingContext, 0);
			}
		}
	}
}

// Called every frame
void AFPSCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (Mesh1P)
	{
		const float TargetZ = bIsCrouched ? CrouchEyeHeight : DefaultEyeHeight;
		FVector CurrentLocation = FirstPersonCameraComponent->GetRelativeLocation();

		if (!FMath::IsNearlyEqual(CurrentLocation.Z, TargetZ, 0.01f))
		{
			CurrentLocation.Z = FMath::FInterpTo(CurrentLocation.Z, TargetZ, DeltaTime, CrouchInterpSpeed);
			FirstPersonCameraComponent->SetRelativeLocation(CurrentLocation);
		}
	}

	CheckForInteractable();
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
		// Interact
		EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &AFPSCharacter::Interact);
		// FireWeapon
		EIC->BindAction(FireAction, ETriggerEvent::Started, this, &AFPSCharacter::StartFireWeapon);
		EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &AFPSCharacter::StopFireWeapon);
		// Reload
		EIC->BindAction(ReloadAction, ETriggerEvent::Started, this, &AFPSCharacter::ReloadWeapon);
		// Slot 1
		EIC->BindAction(EquipSlot1Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot1);
		// Slot 2
		EIC->BindAction(EquipSlot2Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot2);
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

void AFPSCharacter::CheckForInteractable()
{
	if (!Controller) return;

	FVector EyeLocation;
	FRotator EyeRotation;
	Controller->GetPlayerViewPoint(EyeLocation, EyeRotation);

	FVector TraceEnd = EyeLocation + (EyeRotation.Vector() * InteractionDistance);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	if (CurrentWeapon)
	{
		QueryParams.AddIgnoredActor(CurrentWeapon);
	}

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, EyeLocation, TraceEnd, ECC_Visibility, QueryParams);

	if (bHit && HitResult.GetActor() && HitResult.GetActor()->Implements<UInteractableInterface>())
	{
		FocusedInteractableActor = HitResult.GetActor();
	}
	else
	{
		FocusedInteractableActor = nullptr;
	}
}

void AFPSCharacter::Interact()
{
	if (FocusedInteractableActor && FocusedInteractableActor->Implements<UInteractableInterface>())
	{
		IInteractableInterface::Execute_Interact(FocusedInteractableActor, this);
	}
}

void AFPSCharacter::StartFireWeapon()
{
	if (CurrentWeapon) CurrentWeapon->StartFire();
}

void AFPSCharacter::StopFireWeapon()
{
	if (CurrentWeapon) CurrentWeapon->StopFire();
}

void AFPSCharacter::ReloadWeapon()
{
	if (CurrentWeapon) CurrentWeapon->Reload();
}

void AFPSCharacter::EquipWeapon(AWeaponBase* NewWeapon)
{
	if (!NewWeapon || WeaponInventory.Contains(NewWeapon)) return;

	NewWeapon->EquipToCharacter(this);

	if (WeaponInventory.Num() < MaxWeaponSlots)
	{
		const int32 NewIndex = WeaponInventory.Add(NewWeapon);
		SwitchWeaponSlot(NewIndex);
	}
	else if (WeaponInventory.IsValidIndex(CurrentWeaponIndex))
	{
		AWeaponBase* OldWeapon = WeaponInventory[CurrentWeaponIndex];
		if (OldWeapon)
		{
			OldWeapon->DropWeapon();
		}
		WeaponInventory[CurrentWeaponIndex] = NewWeapon;
		CurrentWeapon = NewWeapon;
		CurrentWeapon->SetWeaponActive(true);
	}
}

void AFPSCharacter::EquipSlot1() { SwitchWeaponSlot(0); }
void AFPSCharacter::EquipSlot2() { SwitchWeaponSlot(1); }

void AFPSCharacter::SwitchWeaponSlot(int32 SlotIndex)
{
	if (!WeaponInventory.IsValidIndex(SlotIndex) || SlotIndex == CurrentWeaponIndex) return;

	if (CurrentWeapon)
	{
		CurrentWeapon->SetWeaponActive(false);
	}

	CurrentWeaponIndex = SlotIndex;
	CurrentWeapon = WeaponInventory[CurrentWeaponIndex];

	if (CurrentWeapon)
	{
		CurrentWeapon->SetWeaponActive(true);
	}
}

