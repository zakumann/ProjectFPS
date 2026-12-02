// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Character/FPSCharacter.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "DrawDebugHelpers.h"

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	RootComponent = MeshComp;

    // 1인칭 무기 렌더링 및 충돌 최적화
    MeshComp->SetOnlyOwnerSee(true);
    MeshComp->bCastDynamicShadow = false;
    MeshComp->CastShadow = false;
    MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // 숨겨진(비장착) 무기는 포즈 갱신을 건너뛴다
    MeshComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}

void AWeaponBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopFire();
    Super::EndPlay(EndPlayReason);
}

void AWeaponBase::InitializeWeapon(UWeaponDataAsset* InData)
{
    if (!InData)
    {
        UE_LOG(LogTemp, Warning, TEXT("AWeaponBase::InitializeWeapon - InData is null"));
        return;
    }

    WeaponData = InData;
    CurrentAmmo = WeaponData->MaxAmmo;

    if (WeaponData->WeaponMesh)
    {
        MeshComp->SetSkeletalMesh(WeaponData->WeaponMesh);
    }

    OnAmmoChanged.Broadcast(CurrentAmmo, WeaponData->MaxAmmo);
}

void AWeaponBase::SetEquipped(bool bInEquipped)
{
    bIsEquipped = bInEquipped;
    SetActorHiddenInGame(!bInEquipped);

    if (!bInEquipped)
    {
        StopFire();
    }
}


void AWeaponBase::StartFire()
{
    UWorld* World = GetWorld();
    if (!World || !WeaponData || !bIsEquipped || CurrentAmmo <= 0) return;

    const float Interval = WeaponData->FireInterval;
    const float Now = World->GetTimeSeconds();

    // 마지막 발사 이후 남은 쿨다운 (연타로 쿨다운을 우회하지 못하도록)
    float Remaining = FMath::Max(LastFireTime + Interval - Now, 0.0f);

    if (WeaponData->FireMode == EFireMode::Auto)
    {
        // 쿨다운이 끝나 있으면 첫 발은 즉시 발사 (타이머를 기다리지 않는다)
        if (Remaining <= 0.0f)
        {
            HandleFire();
            Remaining = Interval;
        }

        // 첫 발로 탄이 소진됐다면 타이머를 걸지 않는다
        if (CurrentAmmo > 0)
        {
            GetWorldTimerManager().SetTimer(FireTimerHandle, this, &AWeaponBase::HandleFire, Interval, true, Remaining);
        }
    }
    else // Single
    {
        if (Remaining <= 0.0f)
        {
            HandleFire();
        }
    }
}

void AWeaponBase::StopFire()
{
    // 월드 정리 중에는 TimerManager 접근이 불가능할 수 있다
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(FireTimerHandle);
    }
}

void AWeaponBase::HandleFire()
{
    if (!WeaponData || !bIsEquipped || CurrentAmmo <= 0)
    {
        StopFire();
        return;
    }

    --CurrentAmmo;
    LastFireTime = GetWorld()->GetTimeSeconds();

    FireShot();
    PlayFireEffects();

    OnAmmoChanged.Broadcast(CurrentAmmo, WeaponData->MaxAmmo);

    // 마지막 탄을 쏘면 자동 사격 타이머 정지 (TODO: 빈 총 사운드 / 자동 재장전)
    if (CurrentAmmo <= 0)
    {
        StopFire();
    }
}

void AWeaponBase::FireShot()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    AController* OwnerController = OwnerPawn ? OwnerPawn->GetController() : nullptr;
    if (!OwnerController) return;

    FVector EyeLocation;
    FRotator EyeRotation;
    OwnerController->GetPlayerViewPoint(EyeLocation, EyeRotation);

    const FVector BaseDirection = EyeRotation.Vector();
    const float HalfAngleRad = FMath::DegreesToRadians(WeaponData->SpreadAngle);
    const int32 NumPellets = FMath::Max(1, WeaponData->PelletCount);

    for (int32 i = 0; i < NumPellets; ++i)
    {
        const FVector ShotDirection = (HalfAngleRad > 0.0f)
            ? FMath::VRandCone(BaseDirection, HalfAngleRad)
            : BaseDirection;

        PerformLineTrace(EyeLocation, ShotDirection, OwnerController);
    }
}

void AWeaponBase::PerformLineTrace(const FVector& StartLocation, const FVector& ShotDirection, AController* InstigatorController)
{
    UWorld* World = GetWorld();
    if (!World) return;

    const FVector EndLocation = StartLocation + (ShotDirection * WeaponData->Range);

    FCollisionQueryParams QueryParams(TEXT("WeaponTrace"), /*bTraceComplex=*/ false, GetOwner());
    QueryParams.AddIgnoredActor(this);

    FHitResult HitResult;
    const bool bHit = World->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, TraceChannel, QueryParams);

#if ENABLE_DRAW_DEBUG
    if (bDrawDebugTrace)
    {
        const FVector TraceEndPoint = bHit ? HitResult.ImpactPoint : EndLocation;
        DrawDebugLine(World, StartLocation, TraceEndPoint, FColor::Red, false, 1.5f, 0, 1.0f);
        if (bHit)
        {
            DrawDebugSphere(World, HitResult.ImpactPoint, 8.0f, 8, FColor::Yellow, false, 1.5f);
        }
    }
#endif

    if (bHit)
    {
        if (AActor* HitActor = HitResult.GetActor())
        {
            UGameplayStatics::ApplyPointDamage(
                HitActor,
                WeaponData->Damage,
                ShotDirection,
                HitResult,
                InstigatorController,
                this,
                UDamageType::StaticClass()
            );
        }
    }
}

void AWeaponBase::PlayFireEffects()
{
    if (WeaponData->FireMontage)
    {
        if (const AFPSCharacter* OwnerCharacter = Cast<AFPSCharacter>(GetOwner()))
        {
            if (USkeletalMeshComponent* Arms = OwnerCharacter->GetMesh1P())
            {
                if (UAnimInstance* ArmsAnim = Arms->GetAnimInstance())
                {
                    ArmsAnim->Montage_Play(WeaponData->FireMontage);
                }
            }
        }
    }

    if (WeaponData->FireSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, WeaponData->FireSound, MeshComp->GetComponentLocation());
    }
}

