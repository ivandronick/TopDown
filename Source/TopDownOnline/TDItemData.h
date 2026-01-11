#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TDInventoryTypes.h"
#include "TDItemData.generated.h"

UCLASS(BlueprintType)
class TOPDOWNONLINE_API UTDItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FText ItemName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	UTexture2D* ItemIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Logic")
	EItemType ItemType = EItemType::EIT_Empty;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Logic")
	int32 MaxStackSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<AActor> WeaponClass;
};