#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TDInventoryTypes.h"
#include "TDInventorySlotWidget.generated.h"

UCLASS()
class TOPDOWNONLINE_API UTDInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	void RefreshSlot(FInventorySlot SlotData);

	virtual void RefreshSlot_Implementation(FInventorySlot SlotData);

	UPROPERTY(BlueprintReadWrite, Category = "Inventory UI", meta = (ExposeOnSpawn = "true"))
	int32 SlotIndex;

	UPROPERTY(BlueprintReadWrite, Category = "Inventory UI", meta = (ExposeOnSpawn = "true"))
	bool bIsWeaponSlot;

protected:
	UPROPERTY(meta = (BindWidget))
	class UImage* ItemIcon;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* QuantityText;
};