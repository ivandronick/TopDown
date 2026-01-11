#include "TDCharacter.h"
#include "ATDBaseWeapon.h"
#include "TDAmmoComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TDHealthComponent.h"

ATDCharacter::ATDCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritYaw = false;
	SpringArm->bInheritRoll = false;

	SpringArm->TargetArmLength = 900.f;
	SpringArm->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 3.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	AmmoComponent = CreateDefaultSubobject<UTDAmmoComponent>(TEXT("AmmoComponent"));

	GetCharacterMovement()->bOrientRotationToMovement = false;
	bUseControllerRotationYaw = false;
	HealthComponent = CreateDefaultSubobject<UTDHealthComponent>(TEXT("HealthComponent"));
	InventoryComponent = CreateDefaultSubobject<UTDInventoryComponent>(TEXT("InventoryComponent"));
}

void ATDCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &ATDCharacter::OnCharacterDeath);
	}

	// Настройки прыжка (быстрый и резкий)
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->JumpZVelocity = 600.f;
		GetCharacterMovement()->GravityScale = 2.5f;
		GetCharacterMovement()->AirControl = 0.35f;
	}

	if (HasAuthority() && DefaultWeaponClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = GetInstigator();

		CurrentWeapon = GetWorld()->SpawnActor<ATDBaseWeapon>(DefaultWeaponClass, GetActorLocation(), GetActorRotation(), SpawnParams);
		if (CurrentWeapon)
		{
			CurrentWeapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName("WeaponSocket"));
			AmmoComponent->CurrentClipAmmo = CurrentWeapon->MaxAmmo;
		}
	}
}

void ATDCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDCharacter, CurrentWeapon);
	DOREPLIFETIME(ATDCharacter, TargetRotation);
	DOREPLIFETIME(ATDCharacter, bCanDash);
}

void ATDCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ПОВОРОТ К МЫШИ
	if (IsLocallyControlled())
	{
		APlayerController* PC = Cast<APlayerController>(GetController());
		if (PC)
		{
			FHitResult Hit;
			if (PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
			{
				FVector CursorLoc = Hit.ImpactPoint;
				FVector MyLoc = GetActorLocation();
				FVector TargetDir = CursorLoc - MyLoc;
				TargetDir.Z = 0.f;

				if (TargetDir.SizeSquared() > 100.f)
				{
					FRotator NewRot = TargetDir.Rotation();
					SetActorRotation(FMath::RInterpTo(GetActorRotation(), NewRot, DeltaTime, RotationSpeed));
					Server_SetRotation(NewRot);
				}
			}
		}
		// УБРАНО: Никаких манипуляций с SpringArm->SetRelativeLocation, чтобы не ломать рывок
	}
	else
	{
		FRotator SmoothedRot = FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, RotationSpeed);
		SetActorRotation(SmoothedRot);
	}
}

// --- СТРЕЛЬБА И ПЕРЕЗАРЯДКА ---

void ATDCharacter::StartFire()
{
	FVector TargetPoint;
	// Берем точку, куда смотрит игрок (через курсор)
	if (GetLookTarget(TargetPoint))
	{
		if (CurrentWeapon)
		{
			// Просто командуем оружию стрелять, передавая цель
			CurrentWeapon->Fire(TargetPoint);
		}
	}
}
void ATDCharacter::StartReload()
{
	if (!CurrentWeapon || !AmmoComponent) return;
	if (AmmoComponent->CanReload(CurrentWeapon->AmmoType, CurrentWeapon->MaxAmmo))
	{
		if (!HasAuthority()) AmmoComponent->bIsReloading = true;
		Server_Reload();
	}
}

bool ATDCharacter::Server_Reload_Validate() { return true; }
void ATDCharacter::Server_Reload_Implementation()
{
	if (!CurrentWeapon || !AmmoComponent->CanReload(CurrentWeapon->AmmoType, CurrentWeapon->MaxAmmo)) return;
	AmmoComponent->StartReload(CurrentWeapon->ReloadTime, CurrentWeapon->AmmoType, CurrentWeapon->MaxAmmo);
}

// --- ФИКСИРОВАННЫЙ РЫВОК ---

void ATDCharacter::Dash()
{
	if (!bCanDash) return;

	FVector DashDir = GetLastMovementInputVector();

	// УСЛОВИЕ: Если игрок не нажимает кнопки движения, рывок не срабатывает
	if (DashDir.IsNearlyZero())
	{
		return;
	}

	Server_Dash(DashDir);
}

bool ATDCharacter::Server_Dash_Validate(FVector InDirection) { return true; }

void ATDCharacter::Server_Dash_Implementation(FVector InDirection)
{
	if (!bCanDash) return;

	bCanDash = false;
	// Реплицируем состояние на клиенты через Multicast или просто выполняем на сервере/клиенте
	PerformDash(InDirection);

	FTimerHandle DashHandle;
	GetWorldTimerManager().SetTimer(DashHandle, this, &ATDCharacter::ResetDash, DashCooldown, false);
}

void ATDCharacter::PerformDash(FVector InDirection)
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp) return;

	// 1. Включаем режим полета, чтобы убрать трение земли (Friction)
	// Это сделает расстояние рывка идентичным в воздухе и на земле
	MoveComp->SetMovementMode(MOVE_Flying);

	// 2. Рассчитываем скорость. Дистанция / Время = Скорость.
	FVector DashVelocity = InDirection * (DashDistance / DashDuration);

	// 3. Устанавливаем скорость напрямую для максимальной точности
	MoveComp->Velocity = DashVelocity;

	// 4. Запускаем таймер остановки
	FTimerHandle StopDashTimer;
	GetWorldTimerManager().SetTimer(StopDashTimer, this, &ATDCharacter::StopDashing, DashDuration, false);
}

void ATDCharacter::StopDashing()
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (MoveComp)
	{
		// Возвращаем обычную физику (гравитация снова работает)
		MoveComp->SetMovementMode(MOVE_Falling);

		// Резко тормозим, чтобы не было "скольжения" после рывка
		MoveComp->Velocity = FVector::ZeroVector;
	}
}

void ATDCharacter::ResetDash() { bCanDash = true; }

// --- ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ---

void ATDCharacter::AddAmmo(EAmmoType Type, int32 Quantity)
{
	if (HasAuthority() && AmmoComponent) AmmoComponent->AddAmmo(Type, Quantity);
}

void ATDCharacter::GetAmmoUI(int32& OutCurrentAmmo, int32& OutMaxAmmoInClip, int32& OutTotalInventoryAmmo)
{
	OutCurrentAmmo = 0; OutMaxAmmoInClip = 0; OutTotalInventoryAmmo = 0;
	if (CurrentWeapon && AmmoComponent)
	{
		OutCurrentAmmo = AmmoComponent->CurrentClipAmmo;
		OutMaxAmmoInClip = CurrentWeapon->MaxAmmo;
		for (const FAmmoInventoryItem& Item : AmmoComponent->AmmoInventory)
		{
			if (Item.AmmoType == CurrentWeapon->AmmoType) { OutTotalInventoryAmmo = Item.Amount; break; }
		}
	}
}

bool ATDCharacter::GetLookTarget(FVector& OutTarget)
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return false;
	FVector Loc, Dir;
	if (PC->DeprojectMousePositionToWorld(Loc, Dir))
	{
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Loc, Loc + (Dir * 10000.f), ECC_Visibility))
		{
			OutTarget = Hit.ImpactPoint; return true;
		}
	}
	return false;
}

void ATDCharacter::Server_SetRotation_Implementation(FRotator NewRotation) { TargetRotation = NewRotation; }

void ATDCharacter::OnCharacterDeath()
{
	// Отключаем ввод и коллизию
	DetachFromControllerPendingDestroy();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Включаем Ragdoll (физику трупа)
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);

	// Удаляем персонажа через 5 секунд
	SetLifeSpan(5.0f);

	if (CurrentWeapon) CurrentWeapon->Destroy();
}