#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATDBaseWeapon.generated.h"

// Типы патронов
UENUM(BlueprintType)
enum class EAmmoType : uint8
{
    EAT_Pistol  UMETA(DisplayName = "Pistol Ammo"),
    EAT_Rifle   UMETA(DisplayName = "Rifle Ammo"),
    EAT_Shotgun UMETA(DisplayName = "Shotgun Ammo")
};

UCLASS(Abstract)
class TOPDOWNONLINE_API ATDBaseWeapon : public AActor
{
    GENERATED_BODY()

public:
    ATDBaseWeapon();

    // Переопределение для работы сетевых переменных
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void Fire(const FVector& TargetPoint);

    UPROPERTY(EditDefaultsOnly, Category = "Weapon Stats")
    EAmmoType AmmoType = EAmmoType::EAT_Pistol;

    UPROPERTY(EditDefaultsOnly, Category = "Weapon Stats")
    float Damage = 20.f;

    UPROPERTY(EditDefaultsOnly, Category = "Weapon Stats")
    int32 MaxAmmo = 12;

    UPROPERTY(EditDefaultsOnly, Category = "Weapon Stats")
    float ReloadTime = 1.5f;

    UPROPERTY(EditDefaultsOnly, Category = "Weapon Stats")
    float FireRange = 5000.f;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    class USkeletalMeshComponent* Mesh;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    class USceneComponent* MuzzleLocation;

protected:
    UFUNCTION(Server, Reliable, WithValidation)
    void Server_HandleFire(FVector TargetPoint);

    UFUNCTION(NetMulticast, Unreliable)
    void Multicast_PlayFireEffects(FVector ActualEndPoint);

    void HandleHit(const FHitResult& Hit, const FVector& ShootDir);
};