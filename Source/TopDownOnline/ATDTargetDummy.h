#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATDTargetDummy.generated.h"

UCLASS()
class TOPDOWNONLINE_API ATDTargetDummy : public AActor
{
	GENERATED_BODY()

public:
	ATDTargetDummy();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	class UStaticMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	class UTDHealthComponent* HealthComponent;

	UPROPERTY(EditAnywhere, Category = "Loot")
	TSubclassOf<class ATDPickupItem> LootClass;

	UPROPERTY(EditAnywhere, Category = "Loot")
	int32 AmmoAmountToDrop = 30; // Это число теперь будет передаваться

	UFUNCTION()
	void HandleDeath();

	void SpawnLoot();
};