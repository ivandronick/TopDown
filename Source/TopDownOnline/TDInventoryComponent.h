#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TDInventoryTypes.h"
#include "TDInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryUpdated);

UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TOPDOWNONLINE_API UTDInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTDInventoryComponent();

protected:
	virtual void BeginPlay() override;

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_Inventory, BlueprintReadOnly, Category = "Inventory") //тт
	TArray<FInventorySlot> MainInventory;

	UPROPERTY(ReplicatedUsing = OnRep_Inventory, BlueprintReadOnly, Category = "Inventory")
	TArray<FInventorySlot> WeaponSlots;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryUpdated OnInventoryUpdated;

	UFUNCTION()
	void OnRep_Inventory();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Inventory")
	void Server_MoveItem(int32 FromIndex, bool bFromWeaponSlot, int32 ToIndex, bool bToWeaponSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(UTDItemData* Data, int32 Amount);

private:
	void InitializeInventory();
};