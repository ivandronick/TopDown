#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ATDBaseWeapon.h" 
#include "TDAmmoComponent.generated.h"

USTRUCT(BlueprintType)
struct FAmmoInventoryItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EAmmoType AmmoType = EAmmoType::EAT_Pistol;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 0;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TOPDOWNONLINE_API UTDAmmoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDAmmoComponent();

protected:
	virtual void BeginPlay() override;

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ammo")
	int32 CurrentClipAmmo;

	// ВАЖНО: Добавили ReplicatedUsing = OnRep_AmmoInventory
	UPROPERTY(ReplicatedUsing = OnRep_AmmoInventory, BlueprintReadOnly, Category = "Ammo")
	TArray<FAmmoInventoryItem> AmmoInventory;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ammo")
	bool bIsReloading = false;

	void ConsumeAmmo();
	void AddAmmo(EAmmoType Type, int32 Amount);

	bool CanReload(EAmmoType Type, int32 MaxClip);
	void StartReload(float ReloadTime, EAmmoType Type, int32 MaxClip);

	// Функция, которая сработает на клиенте при обновлении инвентаря
	UFUNCTION()
	void OnRep_AmmoInventory();

private:
	UFUNCTION()
	void FinishReload(EAmmoType Type, int32 MaxClip);

	FTimerHandle ReloadTimerHandle;

	int32 GetAmmoAmount(EAmmoType Type) const;
};