#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATDBaseWeapon.h"
#include "ATDPickupItem.generated.h"

class ATDCharacter;

UENUM(BlueprintType)
enum class ELootMode : uint8
{
	Global     UMETA(DisplayName = "Global"),
	Instanced  UMETA(DisplayName = "Instanced"),
	Targeted   UMETA(DisplayName = "Targeted")
};

UENUM(BlueprintType)
enum class EPickupItemMode : uint8
{
	Normal     UMETA(DisplayName = "Normal"),
	Rare       UMETA(DisplayName = "Rare"),
	Epic       UMETA(DisplayName = "Epic")
};

UCLASS()
class TOPDOWNONLINE_API ATDPickupItem : public AActor
{
	GENERATED_BODY()

public:
	ATDPickupItem();
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot Settings")
	int32 Amount = 20;

	void SetAmount(int32 NewAmount) { Amount = NewAmount; }

protected:
	virtual void BeginPlay() override;
	virtual void OnRep_Owner() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class USphereComponent* CollisionSphere;

	// Сфера для активации тика (оптимизация)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class USphereComponent* MagnetSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class UStaticMeshComponent* ItemMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Loot Settings")
	ELootMode LootMode = ELootMode::Global;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot Settings")
	EAmmoType AmmoType = EAmmoType::EAT_Pistol;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot Settings")
	float AttractionRadius = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot Settings")
	float MagnetSpeed = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	EPickupItemMode ItemMode;

	UPROPERTY(VisibleAnywhere, Category = "Effects")
	class UNiagaraComponent* PickupEffectComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	class UNiagaraSystem* RareEffectTemplate;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	class UNiagaraSystem* EpicEffectTemplate;

	UFUNCTION(Server, Reliable)
	void Server_TryPickup(ATDCharacter* Picker);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_ApplyEffect();

	void GiveAmmoToPlayer(ATDCharacter* Target);

	UFUNCTION(NetMulticast, Unreliable)
	void NM_RestoreVisibility();

private:
	UFUNCTION()
	void OnMagnetBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnMagnetEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	int32 PlayersInRange = 0;
};