#pragma once

#include "CoreMinimal.h"
#include "TDInventoryTypes.generated.h"

UENUM(BlueprintType)
enum class EItemType : uint8
{
	EIT_Empty      UMETA(DisplayName = "Empty"),
	EIT_Ammo       UMETA(DisplayName = "Ammo"),
	EIT_Weapon     UMETA(DisplayName = "Weapon"),
	EIT_Consumable UMETA(DisplayName = "Consumable")
};

USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UTDItemData* ItemData = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Quantity = 0;

	bool IsEmpty() const { return ItemData == nullptr || Quantity <= 0; }
};