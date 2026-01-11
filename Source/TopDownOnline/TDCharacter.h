#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ATDBaseWeapon.h"
#include "TDAmmoComponent.h"
#include "TDInventoryComponent.h"
#include "TDCharacter.generated.h"

class UTDHealthComponent;

UCLASS()
class TOPDOWNONLINE_API ATDCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATDCharacter();

	virtual void Tick(float DeltaTime) override;

	// Основные команды игрока
	void StartFire();
	void StartReload();

	UFUNCTION(BlueprintCallable, Category = "Dash")
	void Dash();

	// Инвентарь
	void AddAmmo(EAmmoType Type, int32 Quantity);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSubclassOf<class ATDBaseWeapon> DefaultWeaponClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UTDAmmoComponent* AmmoComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UTDInventoryComponent* InventoryComponent;

	// Хп
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UTDHealthComponent* HealthComponent;

	// Функция для обработки смерти
	UFUNCTION()
	void OnCharacterDeath();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Камера
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	class USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	class UCameraComponent* Camera;

	// Смещение камеры за направлением движения (то, что вызывало ошибку)
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraLeadDistance = 40.f;

	FVector CurrentCameraVisualOffset = FVector::ZeroVector;

	UPROPERTY(Replicated)
	FRotator TargetRotation;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float RotationSpeed = 15.0f;

	UPROPERTY(Replicated)
	class ATDBaseWeapon* CurrentWeapon;

	// Сетевые функции перезарядки
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_Reload();

	// Сетевые функции поворота
	UFUNCTION(Server, Unreliable)
	void Server_SetRotation(FRotator NewRotation);

	// Логика Dash (Рывок)
	UPROPERTY(EditAnywhere, Category = "Dash")
	float DashDistance = 600.f;

	UPROPERTY(EditAnywhere, Category = "Dash")
	float DashDuration = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Dash")
	float DashCooldown = 1.0f;

	UPROPERTY(Replicated)
	bool bCanDash = true;

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_Dash(FVector InDirection);

	void PerformDash(FVector InDirection);
	void StopDashing();
	void ResetDash();

public:
	// UI
	UFUNCTION(BlueprintPure, Category = "UI")
	void GetAmmoUI(int32& OutCurrentAmmo, int32& OutMaxAmmoInClip, int32& OutTotalInventoryAmmo);

	bool GetLookTarget(FVector& OutTarget);
};