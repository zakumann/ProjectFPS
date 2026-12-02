// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponManagerComponent.h"
#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Weapon/WeaponTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

// Sets default values for this component's properties
UWeaponManagerComponent::UWeaponManagerComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}

void UWeaponManagerComponent::Initialize(USkeletalMeshComponent* InAttachParent)
{
	if (bInitialized) return;
	bInitialized = true;

	AttachParent = InAttachParent;
	WeaponSlots.SetNum(WeaponConst::NumSlots);

	for (UWeaponDataAsset* Data : DefaultWeapons)
	{
		GiveWeapon(Data);
	}

	// 가장 먼저 유효한 슬롯(0번 우선) 자동 장착
	for (int32 i = 0; i < WeaponSlots.Num(); ++i)
	{
		if (WeaponSlots[i])
		{
			EquipSlot(i);
			break;
		}
	}
}

bool UWeaponManagerComponent::GiveWeapon(UWeaponDataAsset* WeaponData)
{
	UWorld* World = GetWorld();
	if (!World || !WeaponData || !AttachParent)
	{
		UE_LOG(LogTemp, Warning, TEXT("GiveWeapon failed: invalid world / data / attach parent"));
		return false;
	}

	const int32 SlotIdx = WeaponData->TargetSlotIndex;
	if (!WeaponSlots.IsValidIndex(SlotIdx))
	{
		UE_LOG(LogTemp, Warning, TEXT("GiveWeapon failed: %s has invalid TargetSlotIndex (%d)"), *GetNameSafe(WeaponData), SlotIdx);
		return false;
	}

	// 같은 슬롯에 이미 무기가 있다면 제거 후 교체
	const bool bReplacingCurrent = (CurrentSlotIndex == SlotIdx);
	if (AWeaponBase* OldWeapon = WeaponSlots[SlotIdx])
	{
		UE_LOG(LogTemp, Log, TEXT("GiveWeapon: slot %d replaced (%s -> %s)"), SlotIdx, *GetNameSafe(OldWeapon->GetWeaponData()), *GetNameSafe(WeaponData));

		OldWeapon->StopFire();
		if (bReplacingCurrent)
		{
			CurrentWeapon = nullptr;
			CurrentSlotIndex = INDEX_NONE;
		}
		OldWeapon->Destroy();
		WeaponSlots[SlotIdx] = nullptr;
	}

	TSubclassOf<AWeaponBase> WeaponClass = WeaponData->WeaponClass;
	if (!WeaponClass)
	{
		WeaponClass = AWeaponBase::StaticClass();
	}

	// Deferred 스폰: BeginPlay 시점에 이미 데이터가 세팅되어 있도록 한다
	AWeaponBase* NewWeapon = World->SpawnActorDeferred<AWeaponBase>(
		WeaponClass,
		FTransform::Identity,
		GetOwner(),
		Cast<APawn>(GetOwner()),
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);
	if (!NewWeapon) return false;

	NewWeapon->InitializeWeapon(WeaponData);
	NewWeapon->FinishSpawning(FTransform::Identity);

	// 3인칭 GetMesh()가 아닌 1인칭 팔(Mesh1P)의 소켓에 부착
	NewWeapon->AttachToComponent(
		AttachParent,
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		WeaponData->AttachSocketName
	);

	// 지급 직후에는 비장착(숨김) 상태
	NewWeapon->SetEquipped(false);
	WeaponSlots[SlotIdx] = NewWeapon;

	// 들고 있던 슬롯을 교체한 경우 새 무기를 바로 이어서 장착
	if (bReplacingCurrent)
	{
		EquipSlot(SlotIdx);
	}

	return true;
}

bool UWeaponManagerComponent::EquipSlot(int32 SlotIndex)
{
	if (!WeaponSlots.IsValidIndex(SlotIndex)) return false;

	AWeaponBase* NewWeapon = WeaponSlots[SlotIndex];
	if (!NewWeapon || NewWeapon == CurrentWeapon) return false;

	if (CurrentWeapon)
	{
		CurrentWeapon->SetEquipped(false); // 내부에서 StopFire 호출
	}

	CurrentWeapon = NewWeapon;
	CurrentSlotIndex = SlotIndex;
	CurrentWeapon->SetEquipped(true);

	OnWeaponChanged.Broadcast(CurrentWeapon, CurrentSlotIndex);
	return true;
}

void UWeaponManagerComponent::StartFire()
{
	if (CurrentWeapon)
	{
		CurrentWeapon->StartFire();
	}
}

void UWeaponManagerComponent::StopFire()
{
	if (CurrentWeapon)
	{
		CurrentWeapon->StopFire();
	}
}

void UWeaponManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 캐릭터가 사라질 때 무기 액터가 남지 않도록 명시적으로 정리
	for (AWeaponBase* Weapon : WeaponSlots)
	{
		if (IsValid(Weapon))
		{
			Weapon->StopFire();
			Weapon->Destroy();
		}
	}
	WeaponSlots.Empty();
	CurrentWeapon = nullptr;
	CurrentSlotIndex = INDEX_NONE;

	Super::EndPlay(EndPlayReason);
}




// Called when the game starts
void UWeaponManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UWeaponManagerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

